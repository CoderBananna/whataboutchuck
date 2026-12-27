// Flight Deck | GPL-2.0-or-later. Called from station.h inside apron.
// The panel, desktop pointer and tracked controllers share one projection.
namespace pick {
inline float width(){return hasXR?3.55f:3.89f;}
inline float top(){return hasXR?1.48f:1.66f;}
constexpr float depth=2.46f;
using Choice=briefing::Choice;
using Action=briefing::Action;
static int hover=-1;
static struct Pending {
 bool active=false;
 Choice choice{};
 int limit=0,next=0,lastX=-100,lastY=-100,repeats=0;
} pending;
// Deliver an actual DOS mouse click. Input is sampled once per retro_run,
// even when the desktop renderer skips a card update. Never click blind,
// repeat a press, or let virtual deltas leak into the player's flight stick.
struct Pointer {
 int dx=0,dy=0,waitUntil=0,pressFor=0,settle=0,px=0,py=0;
 void abort(){*this={};briefing::parkPointer=false;}
 bool busy()const{return pressFor||settle;}
 bool aim(int frame,const Choice& q,int x,int y){
  if(busy()||frame<waitUntil)return false;
  // The detected arrow starts one pixel inside the actual hotspot.
  // Move to the interior, then check the game has drawn it there.
  briefing::parkPointer=true;
  if(x>=q.x+4&&x<q.x+q.w-2&&y>=q.y+4&&y<q.y+q.h-2){
   px=x;py=y;pressFor=3;
   return true;
  }
  if(x<0){dx=-900;dy=-900;} // clipped arrow, recover at top left
  else {dx=2*(q.x+(q.y>=164?7:q.w/2)+1-x);dy=3*(q.y+q.h/2+1-y);}
  waitUntil=frame+5;
  return false;
 }
 void poll(int *m){
  if(!focus){abort();return;}
  if(!dx&&!dy&&!busy())return;
  m[0]=dx;m[1]=dy;m[2]=0;dx=dy=0;
  if(pressFor){
   m[2]=1;
   if(!--pressFor)settle=7;
  }else if(settle){
   // Give the game two full polls to release before parking clear of
   // the next caption. A parked pointer must not hide its first letters.
   if(settle==5&&(inRoom||setupRoom)){
    m[0]=2*(290-px);m[1]=3*(180-py);
   }
   --settle;
  }
 }
};
static Pointer direct;
static bool available(){
 return focus&&!inRoom&&setupRoom&&!cinema&&!returning&&!briefing::choices.empty();
}
static bool inside(const Choice& q,float x,float y){
 return x>=q.x&&x<q.x+q.w&&y>=q.y&&y<q.y+q.h;
}
static int hit(V o,V d,float* extent=nullptr){
 if(!available()||d.z<=.01f||o.z>=depth)return -1;
 float t=(depth-o.z)/d.z;
 V p=add(o,mul(d,t));
 float x=160+320*p.x/width(),y=200*(top()-p.y)/(.75f*width());
 for(size_t i=0;i<briefing::choices.size();i++)if(inside(briefing::choices[i],x,y)){
  if(briefing::choices[i].kind==Action::Locked)return -1;
  if(extent)*extent=t;
  return int(i);
 }
 return -1;
}
static void cancel(){pending={};hover=-1;if(!direct.busy())direct.abort();}
static void choose(int i){
 if(direct.busy()||!available()||i<0||size_t(i)>=briefing::choices.size())return;
 pending={};hover=-1;
 auto& q=briefing::choices[i];
 switch(q.kind){
  case Action::Glare:vc::sunGlare=!vc::sunGlare;dirty=true;return;
  case Action::SamPass:vc::samPass=!vc::samPass;dirty=true;return;
  case Action::Prev:pulse(RETROK_PAGEUP);return;
  case Action::Next:pulse(RETROK_PAGEDOWN);return;
  case Action::Exit:
  case Action::Confirm:
   pulse(q.kind==Action::Exit?RETROK_ESCAPE:RETROK_RETURN);
   // A first key during a spoken introduction can dismiss the speech
   // instead of taking the displayed button. Only retry if DOS then
   // shows its pointer on the same, still-live briefing.
   if(briefing::state!="Briefing"||briefing::mouseX>=0)return;
   pending.next=pilot::clockFrame+12;
   break;
  case Action::Tactics:{
   const unsigned keys[]={RETROK_LEFT,RETROK_RIGHT,RETROK_UP,RETROK_DOWN};
   if(q.id>=0&&q.id<4)pulse(keys[q.id]);
   return;
  }
  case Action::Locked:return;
  default:break;
 }
 pending.active=true;pending.choice=q;
 pending.limit=pilot::clockFrame+175;
}
static int period(){
 if(available())for(size_t i=0;i<briefing::choices.size();i++)
  if(briefing::choices[i].text==".")return int(i);
 return -1;
}
// Recheck the actual selection after every key. Never send Return because
// we expect a row to be highlighted, or Space to a stale cursor position.
static void step(int frame){
 if(!pending.active)return;
 if(!available()||frame>=pending.limit){cancel();return;}
 if(heldKey||frame<pending.next)return;
 const auto& want=pending.choice;
 const Choice* current=nullptr;const Choice* target=nullptr;
 for(auto& q:briefing::choices){
  if(q.kind==want.kind&&q.id==want.id&&q.text==want.text&&q.x==want.x&&q.y==want.y)target=&q;
  if(q.on&&q.y<164)current=&q;
 }
 if(!target){cancel();return;}
 if(target->kind==Action::Exit||target->kind==Action::Confirm){
  if(briefing::state!="Briefing"){cancel();return;}
  if(briefing::mouseX<0)return;
  pulse(target->kind==Action::Exit?RETROK_ESCAPE:RETROK_RETURN);
  cancel();return;
 }
 if(target->kind==Action::Create){
  if(direct.aim(frame,*target,briefing::mouseX,briefing::mouseY))cancel();
  return;
 }
 if(target->on){pulse(RETROK_RETURN);cancel();return;}
 if(target->kind==Action::Mission||target->kind==Action::Conflict){
  // Read the new selection before sending Return. This also guards the
  // transition from a short final page and rapid successive clicks.
  if(current&&current->y==pending.lastY){
   if(++pending.repeats>3){cancel();return;}
  }else pending.repeats=0;
  pending.lastY=current?current->y:-1;
  pulse(!current?RETROK_HOME:current->y<target->y?RETROK_DOWN:RETROK_UP);
  pending.next=frame+12;
  return;
 }
 if(inside(*target,briefing::mouseX,briefing::mouseY)){pulse(RETROK_SPACE);cancel();return;}
 if(target->y<164&&current){
  if(current->x==pending.lastX&&current->y==pending.lastY){
   if(++pending.repeats>2){cancel();return;}
  }else pending.repeats=0;
  pending.lastX=current->x;pending.lastY=current->y;
  if(std::abs(target->y-current->y)>5)pulse(target->y>current->y?RETROK_DOWN:RETROK_UP);
  else pulse(target->x>current->x?RETROK_RIGHT:RETROK_LEFT);
 }else pulse(RETROK_TAB);
 pending.next=frame+9;
}
static void highlight(C* out){
 static std::string last;
 if(last!=briefing::state){last=briefing::state;hover=-1;}
 if(!available()||hover<0||size_t(hover)>=briefing::choices.size())return;
 const auto& q=briefing::choices[hover];
 if(q.kind==Action::Locked)return;
 for(int y=4*(q.y+q.h)-4;y<4*(q.y+q.h);++y)
  if(y>=0&&y<800)std::fill(out+y*1280+std::clamp(4*q.x,0,1280),
      out+y*1280+std::clamp(4*(q.x+q.w),0,1280),0x81f2dau);
}
}
