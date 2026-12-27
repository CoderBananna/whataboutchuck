// Flight Deck. Native flight recorder desk. GPL-2.0-or-later.
// Included in namespace apron after the key and passenger-seat helpers.
#pragma once
namespace projector {
using Canvas=briefing::Canvas;
using Text=std::string;
constexpr C navy=0x091722,panel=0x142939,well=0x203b4c,white=0xf0f5ed,
 muted=0x9ab9c8,amber=0xffbb58,cyan=0x71ded2,edge=0x2c4758;
enum class Page {Off,Load,Save,Deck};
enum Action {
 Load=1,Save,Leave,Accept,Previous,Next,Erase,Inside,Outside,
 Forward,Rear,Left,Right,Up,Down,Track,Reverse,Target,Chase,
 Tower,Orbit,Box,Missile,Cycle,Seat,Heading,Position,
 Start,BackFive,BackFrame,Stop,Slow,Play,Fast,Advance,AheadFive,End,
 PanL,PanU,PanD,PanR,Reset,Less,More,Picture
};
struct Key {int x,y,w,h;Action id;const char* title;};
constexpr Key browser[]={
 {73,103,38,19,Previous,"Prev"},{113,103,94,19,Accept,"Load film"},{209,103,38,19,Next,"Next"},
 {127,144,66,16,Leave,"Back"}
};
constexpr Key saveAs[]={
 {62,105,61,18,Erase,"Backspace"},{126,105,68,18,Accept,"Save film"},{197,105,61,18,Leave,"Cancel"}
};
constexpr Key desk[]={
 {211,3,33,12,Load,"Load"},{246,3,33,12,Save,"Save"},{281,3,33,12,Leave,"Exit"},
 {6,18,218,108,Picture,""},
 {230,29,41,13,Inside,"Pilot"},{273,29,41,13,Outside,"External"},
 {230,45,41,13,Forward,"Forward"},{273,45,41,13,Rear,"Rear"},
 {230,60,41,13,Left,"Left"},{273,60,41,13,Right,"Right"},
 {230,75,41,13,Up,"Up"},{273,75,41,13,Down,"Down"},
 {230,91,41,13,Track,"To target"},{273,91,41,13,Reverse,"To pilot"},
 {230,106,41,13,Target,"Target seat"},{273,106,41,13,Chase,"Chase"},
 {230,121,41,13,Tower,"Fly-by"},{273,121,41,13,Orbit,"Orbit"},
 {230,136,41,13,Box,"Box"},{273,136,41,13,Missile,"Missile"},
 {230,154,84,17,Cycle,"Next target"},
 {230,175,84,18,Seat,"Passenger seat"},
 {6,146,20,20,Start,"Start"},{28,146,20,20,BackFive,"-5 s"},
 {50,146,20,20,BackFrame,"-1"},{72,146,20,20,Stop,"Stop"},
 {94,146,20,20,Slow,"Slow"},{116,146,20,20,Play,"Play"},
 {138,146,20,20,Fast,"Fast"},{160,146,20,20,Advance,"+1"},
 {182,146,20,20,AheadFive,"+5 s"},{204,146,20,20,End,"End"},
 {6,176,16,17,PanL,"<"},{24,176,16,17,PanU,"^"},{42,176,16,17,PanD,"v"},{60,176,16,17,PanR,">"},
 {78,176,37,17,Reset,"Reset"},{121,176,20,17,Less,"-"},{163,176,20,17,More,"+"}
};
constexpr Key boxKeys[]={{230,154,41,17,Heading,"Heading"},{273,154,41,17,Position,"Position"}};
static Page page=Page::Off;
static int hover=-1,modifier=0,countdown=0,selected=0,litUntil=0;
static int pending=0,expiry=0,nextPulse=0;
static int clockTick=0;
static Action pace=Play;
static bool external=false,running=false,review=false,emptyList=false;
// One pointer owns the picture until release, even outside its border.
constexpr int mouseOwner=2;
struct Drag {
 int owner=-1;
 float x=0,y=0,dx=0,dy=0;
};
static Drag drag;
static void releaseDrag(){drag={};}
static int missileRequest=-1000;
static Text filename,elapsed,zoom;
static visor::Pose look{};
static film::Mode shot=film::None;
static void releaseModifier(){
 if(modifier)sendKey(unsigned(modifier),false,true);
 modifier=countdown=0;
}
static void cancel(){
 releaseModifier();page=Page::Off;hover=-1;pending=selected=0;
 releaseDrag();missileRequest=-1000;external=running=emptyList=false;look={};shot=film::None;pace=Play;
 filename.clear();elapsed.clear();zoom.clear();
}
static Page classify(const C* p){
 if(!film::gate(p))return Page::Off;
 auto at=[&](int x,int y){return film::pixel(p,x,y);};
 // The loader and the name entry have different bevels and dimensions.
 auto shell=[&](int l,int r,int b){
  int score=0;
  for(int x=l+6;x<r-3;x+=19)score+=(at(x,17)==0xffffff)+(at(x,b)==0x555555);
  for(int y=21;y<b-3;y+=11)score+=(at(l,y)==0xffffff)+(at(r,y)==0x555555);
  return score>=24;
 };
 if(shell(88,231,113))return Page::Load;
 if(shell(50,268,75))return Page::Save;
 if(!film::screen(p))return Page::Off;
 return Page::Deck;
}
template<class F> static void each(F f){
 if(page==Page::Load){for(auto& b:browser)f(b);return;}
 if(page==Page::Save){for(auto& b:saveAs)f(b);return;}
 if(page!=Page::Deck)return;
 for(auto& b:desk)if(b.id!=Cycle||shot!=film::Box)f(b);
 if(shot==film::Box)for(auto& b:boxKeys)f(b);
}
static bool screenPoint(V origin,V direction,float& x,float& y,float& t){
 if(page==Page::Off||inRoom||returning||direction.z<=.01f||origin.z>=pick::depth)return false;
 t=(pick::depth-origin.z)/direction.z;
 auto p=add(origin,mul(direction,t));
 x=160+320*p.x/pick::width();y=200*(pick::top()-p.y)/(.75f*pick::width());
 return std::isfinite(x)&&std::isfinite(y)&&t>0&&std::isfinite(t);
}
static int hit(V origin,V direction,float* extent=nullptr){
 float x,y,t;
 if(!screenPoint(origin,direction,x,y,t))return -1;
 int match=-1;
 each([&](const Key& k){if(x>=k.x&&x<k.x+k.w&&y>=k.y&&y<k.y+k.h)match=int(k.id);});
 if(match>=0&&extent)*extent=t;
 return match;
}
static void chord(unsigned key,int mod=0){
 releaseModifier();
 if(mod){modifier=mod;countdown=4;sendKey(unsigned(modifier),true,true);}
 pulse(key);
}
static void angle(int key){
 if(shot==film::Box){chord(key,RETROK_LCTRL);return;}
 constexpr float step=pi/12;
 if(key==RETROK_LEFT)look.yaw-=step;
 if(key==RETROK_RIGHT)look.yaw+=step;
 if(key==RETROK_UP)look.pitch+=step;
 if(key==RETROK_DOWN)look.pitch-=step;
}
static void orbitBy(float dx,float dy){
 // Deltas use the same square display pixels for mouse and controller.
 if(shot==film::Box){
  // Accumulate slow motions. Avoid sending repeated taps from hand tremor.
  drag.dx+=dx;drag.dy+=dy;
  if(!heldKey&&std::max(std::abs(drag.dx),std::abs(drag.dy))>=3.f){
   angle(std::abs(drag.dx)>std::abs(drag.dy)?(drag.dx<0?RETROK_LEFT:RETROK_RIGHT):(drag.dy>0?RETROK_DOWN:RETROK_UP));
   drag.dx=drag.dy=0;
  }
 }else{
  look.yaw=std::remainder(look.yaw+dx*.017f,2*pi);
  look.pitch=std::remainder(look.pitch-dy*.017f,2*pi);
 }
}
static bool handMotion(int i,const headset::Hand& hand,bool pressed){
 if(drag.owner>=0&&drag.owner!=i)return true;
 if(drag.owner<0&&(!pressed||!hand.grip||hit(hand.origin,hand.direction)!=Picture))return false;
 float x,y,t;
 if(!hand.tracked||!hand.grip||!focus||page!=Page::Deck||shot==film::None||
    !screenPoint(hand.origin,hand.direction,x,y,t)||x< -160||x>480||y< -100||y>300){
  releaseDrag();return true;
 }
 if(drag.owner<0){drag.owner=i;hover=Picture;strip=-1;}
 else orbitBy(x-drag.x,(y-drag.y)*1.2f);
 drag.x=x;drag.y=y;
 return true;
}
static void choose(int id){
 if(page==Page::Off||inRoom||returning||id<1)return;
 auto action=Action(id);pending=0;
 if(action==Leave){chord(RETROK_ESCAPE);return;}
 if(page!=Page::Deck){
  if(page==Page::Load&&emptyList)return;
  if(action==Previous)chord(RETROK_UP);
  if(action==Next)chord(RETROK_DOWN);
  if(action==Erase)chord(RETROK_BACKSPACE);
  if(action==Accept)chord(RETROK_RETURN);
  return;
 }
 if(action==Picture)return;
 selected=id;litUntil=clockTick+12;
 if(action==Load){if(review)chord(RETROK_l);return;}
 if(action>=Slow&&action<=Fast)pace=action;
 if(action==Save){chord(RETROK_s);return;}
 if(action==Seat){look={};swapSeat();return;}
 if(action==Inside||action==Outside){
  external=action==Outside;
  int k=shot>=film::Forward&&shot<=film::Down?shot-film::Forward:
        shot>=film::OutsideForward&&shot<=film::OutsideDown?shot-film::OutsideForward:0;
  action=Action(Forward+k);
 }
 if(action>=Forward&&action<=Down){
  look={};chord(RETROK_F1+action-Forward,external?RETROK_LSHIFT:0);return;
 }
 if(action==Cycle){
  action=shot==film::TargetToPlane?Reverse:shot==film::TargetSeat?Target:shot==film::OutsideTarget?Chase:Track;
 }
 if(action>=Track&&action<=Missile){
  constexpr int keys[]={RETROK_F7,RETROK_F8,RETROK_F7,RETROK_F8,RETROK_F10,RETROK_F9,RETROK_F9,RETROK_F10};
  if(action==Missile)missileRequest=clockTick;
  look={};chord(keys[action-Track],action==Target||action==Chase||action==Orbit||action==Missile?RETROK_LSHIFT:0);
  return;
 }
 switch(action){
  case Start:chord(RETROK_HOME);break;
  case End:chord(RETROK_END);break;
  case Stop:chord(RETROK_UP);break;
  case Slow:chord(RETROK_LEFT);break;
  case Play:chord(RETROK_RIGHT);break;
  case Fast:chord(RETROK_PAGEDOWN);break;
  case BackFive:case BackFrame:case Advance:case AheadFive:
   pending=action==BackFive?54:action==BackFrame?69:action==Advance?84:99;
   expiry=clockTick+150;nextPulse=clockTick;break;
  case PanL:angle(RETROK_LEFT);break;
  case PanU:angle(RETROK_UP);break;
  case PanD:angle(RETROK_DOWN);break;
  case PanR:angle(RETROK_RIGHT);break;
  case Reset:look={};if(shot==film::Box)chord(RETROK_F9);break;
  case Less:chord(RETROK_MINUS);break;
  case More:chord(RETROK_EQUALS);break;
  case Heading:chord(RETROK_h);break;
  case Position:chord(RETROK_p);break;
  default:break;
 }
}
static void captureBox();
static void update(const C* raw,int frame){
 clockTick=frame;
 if(modifier&&--countdown<=0)releaseModifier();
 Page current=classify(raw);
 if(current==Page::Off){
  if(!film::gate(raw))review=false;
  if(page!=Page::Off)cancel();return;
 }
 if(page!=current){
  hover=-1;pending=selected=0;releaseDrag();missileRequest=-1000;look={};page=current;
  filename.clear();elapsed.clear();zoom.clear();
  // Only the main-menu recorder opens its file selector on entry.
  // A mid-flight save gives that film a name but cannot unlock Load.
  if(page==Page::Load){review=true;pace=Play;}
 }
 if(page!=Page::Deck)return;
 if(shot!=mode){
  releaseDrag();look={};shot=mode;missileRequest=-1000;
  if(shot>=film::Forward&&shot<=film::Down)external=false;
  if(shot>=film::OutsideForward&&shot<=film::OutsideDown)external=true;
 }
 running=film::playing(raw);
 if(shot==film::Box)captureBox();
 if(!focus||returning||(drag.owner>=0&&drag.owner<mouseOwner&&!hasXR))releaseDrag();
 if(!focus||returning||frame>=expiry)pending=0;
 if(pending&&frame>=nextPulse&&!heldKey){
  // The four position keys are DOS pointer buttons. Visit the original
  // hotspots via Tab. Click only after reading back the expected arrow.
  bool ok=true;
  for(int j=0;j<=6;++j)ok=ok&&film::pixel(raw,pending,186+j)==0xffffff&&film::pixel(raw,pending-1,186+j)==0;
  if(ok){pulse(RETROK_SPACE);pending=0;}
  else{pulse(RETROK_TAB);nextPulse=frame+6;}
 }
}
static bool event(const SDL_Event& e){
 if(page==Page::Off||returning||inRoom||!focus)return false;
 if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
  auto code=e.key.keysym.sym;
  if(page==Page::Deck&&code==SDLK_SPACE){
   if(e.type==SDL_KEYDOWN&&!e.key.repeat)choose(running?Stop:Play);
   return true;
  }
  if(e.type==SDL_KEYDOWN&&!e.key.repeat){
   pending=0;
   if(code==SDLK_RIGHT)pace=Play;
   if(code==SDLK_LEFT)pace=Slow;
   if(code==SDLK_PAGEDOWN)pace=Fast;
   if((code>=SDLK_F1&&code<=SDLK_F10)||code==SDLK_TAB){
    look={};releaseDrag();
    missileRequest=(code==SDLK_F10&&(e.key.keysym.mod&KMOD_SHIFT))?clockTick:-1000;
   }
  }
  return false;
 }
 if(e.type==SDL_MOUSEWHEEL){
  if(e.wheel.y)choose(page==Page::Deck?(e.wheel.y>0?More:Less):(e.wheel.y>0?Previous:Next));
  return true;
 }
 bool move=e.type==SDL_MOUSEMOTION;
 if(!move&&e.type!=SDL_MOUSEBUTTONDOWN&&e.type!=SDL_MOUSEBUTTONUP)return false;
 int w=1024,h=768;if(nativeScreen&&flightWindow)SDL_GetWindowSize(flightWindow,&w,&h);
 float f=std::max(.001f,std::min(w/320.f,h/240.f));
 float x=160+((move?e.motion.x:e.button.x)-w*.5f)/f,y=100+((move?e.motion.y:e.button.y)-h*.5f)/(1.2f*f);
 auto ray=pointOnScreen(x,y);
 if(drag.owner>=0){
  if(drag.owner==mouseOwner){
   if(move)orbitBy(e.motion.xrel/f,e.motion.yrel/f);
   else if(e.type==SDL_MOUSEBUTTONUP&&e.button.button==SDL_BUTTON_LEFT)releaseDrag();
  }
  return true;
 }
 hover=hit({},ray);
 if(button({},ray)>=0||hover<0)return false;
 strip=-1;
 if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
  if(hover==Picture&&shot!=film::None)drag.owner=mouseOwner;else choose(hover);
 }
 return true;
}
static const char* label(film::Mode m){
 switch(m){
  case film::Forward:return "Forward";case film::Back:return "Rear";
  case film::Left:return "Left";case film::Right:return "Right";
  case film::Up:return "Up";case film::Down:return "Down";
  case film::OutsideForward:return "External forward";case film::OutsideBack:return "External rear";
  case film::OutsideLeft:return "External left";case film::OutsideRight:return "External right";
  case film::OutsideUp:return "External above";case film::OutsideDown:return "External below";
  case film::PlaneToTarget:return "Pilot to target";case film::TargetToPlane:return "Target to pilot";
  case film::TargetSeat:return "Target cockpit";case film::OutsideTarget:return "Outside target";
  case film::Box:return "Box view";case film::FlyBy:return "Fly-by";case film::Circling:return "Orbit";
   case film::Missile:return traffic::counts().missiles?"Missile":"Missile (no track)";
  default:return "Recorder";
 }
}
static bool on(Action id){
 if(page!=Page::Deck)return id==Accept;
 if(id==Inside)return !external;
 if(id==Outside)return external;
 if(id==Stop)return !running;
 if(id>=Slow&&id<=Fast)return running&&id==pace;
 if(id>=Forward&&id<=Down){
  return int(shot)==int(external?film::OutsideForward:film::Forward)+id-Forward;
 }
 if(id>=Track&&id<=Missile){
  constexpr film::Mode code[]={film::PlaneToTarget,film::TargetToPlane,film::TargetSeat,
   film::OutsideTarget,film::FlyBy,film::Circling,film::Box,film::Missile};
  return code[id-Track]==shot;
 }
 return false;
}
static void controls(Canvas& c,bool empty=false){
 each([&](const Key& b){
  if(b.id==Picture)return;
  bool disabled=(empty&&b.id!=Leave)||(b.id==Load&&!review);
  bool picked=!disabled&&(hover==b.id||((selected==b.id)&&clockTick<litUntil));
  bool active=!disabled&&on(b.id);
  auto bg=disabled?panel:picked?amber:active?cyan:well;
  auto ink=picked||active?navy:disabled?muted:white;
  c.box(b.x,b.y,b.w,b.h,bg);
  int x=b.x+b.w/2,y=b.y+b.h/2;
  if(b.id>=PanL&&b.id<=PanR){
   int dx=b.id==PanL?-1:b.id==PanR?1:0,dy=b.id==PanU?-1:b.id==PanD?1:0;
   auto pen=CreatePen(PS_SOLID,5,Canvas::rgb(ink));auto old=SelectObject(c.dc,pen);
   MoveToEx(c.dc,x*4-dx*14,y*4-dy*14,nullptr);LineTo(c.dc,x*4+dx*14,y*4+dy*14);
   MoveToEx(c.dc,x*4-dy*12,y*4+dx*12,nullptr);LineTo(c.dc,x*4+dx*14,y*4+dy*14);LineTo(c.dc,x*4+dy*12,y*4-dx*12);
   SelectObject(c.dc,old);DeleteObject(pen);
  }else if(b.id>=Start&&b.id<=End){
   const bool rev=b.id<=BackFrame;
   int dir=rev?-1:1;
   auto triangle=[&](int ax,int size){
    POINT pts[]={{4*ax-dir*size/2,4*(y-4)-size/2},{4*ax-dir*size/2,4*(y-4)+size/2},{4*ax+dir*size/2,4*(y-4)}};
    auto brush=CreateSolidBrush(Canvas::rgb(ink));auto old=SelectObject(c.dc,brush);
    auto pen=SelectObject(c.dc,GetStockObject(NULL_PEN));Polygon(c.dc,pts,3);SelectObject(c.dc,pen);SelectObject(c.dc,old);DeleteObject(brush);
   };
   if(b.id==Stop)c.box(x-3,y-7,6,6,ink);
   else if(b.id==Fast||b.id==Slow||b.id==BackFive||b.id==AheadFive){
    if(b.id==Slow){c.box(x-4,y-7,1,6,ink);triangle(x+1,21);}
    else{triangle(x-2,16);triangle(x+2,16);}
   }else{
    triangle(x,b.id==Play?25:20);
    if(b.id!=Play)c.box(x+3*dir,y-7,1,6,ink);
   }
   c.label(b.x+2,b.y+10,b.w-4,b.title,ink,21,true,true);
  }else c.label(b.x+1,y-3,b.w-2,b.title,ink,(b.id==More||b.id==Less)?34:24,true,true);
 });
}
// The DOS Box view draws its frame AND raised shadows with palette index 1.
// Read its live camera and recorder list together on the game thread. This
// keeps coincident aircraft, impacts and shadows independent at every zoom.
namespace tactical {
enum Kind {Own,Friendly,Hostile,Shot,Blast,Ground,Raised};
struct Key {C ink;const char* name;int x;};
constexpr Key key[]={
 {white,"You",6},{0x72c9ff,"Ally / pilot",28},{0xff6857,"Hostile",65},
 {0xffe960,"Fire",96},{0xff94e1,"Blast",116},{0x84909a,"Ground shadow",140},{0x457aff,"Raised shadow",184}
};
struct Mark {POINT p;Kind kind;};
struct Frame {
 POINT corner[8]{};
 std::vector<Mark> marks;
 bool valid=false;
 void read(const uint8_t* d,const uint8_t* objects){
  valid=false;marks.clear();
  if(!d||!objects)return;
  using traffic::word;
  using traffic::position;
  const int shift=int16_t(word(d+0xc2dc))+int(d[0x4ba8]);
  const int radius=position(d+0xc296),halfHeight=position(d+0xc2be);
  if(shift<0||shift>16||radius<=0||halfHeight<=0||
     (int64_t(radius)<<shift)!=49152000||(int64_t(halfHeight)<<shift)!=28672000)return;
  const double scale=double(1u<<shift);
  const double cx=position(d+0xc2b2),cy=position(d+0xc2b6),cz=position(d+0xc2ba);
  auto project=[&](double x,double y,double z){
   auto axis=[&](int i){
    auto r=d+0xc2ca+6*i;
    return position(d+0x4baa+4*i)+scale/16384.*
      (x*int16_t(word(r))+y*int16_t(word(r+2))+z*int16_t(word(r+4)));
   };
   const double focal=256./std::max(1.,axis(2));
   return POINT{LONG(std::lround(460+std::clamp(axis(0)*focal,-512.,512.)*872/256)),
                LONG(std::lround(288-std::clamp(axis(1)*focal,-512.,512.)*432/127))};
  };
  for(int i=0;i<8;i++)
   corner[i]=project(i&1?radius:-radius,i&2?halfHeight:-halfHeight,i&4?radius:-radius);
  const unsigned player=word(d+0xc38a);
  // The recorder's own list includes parachutists as well as aircraft.
  auto aircraft=[&](unsigned type){
   for(unsigned j=0x499a;j<0x49ca;j+=2){
    unsigned entry=word(d+j);
    if(!entry)return false;
    if(type==entry)return true;
   }
   return false;
  };
  unsigned visited=0;
  for(unsigned q=word(d+0x96);q;){
   if(q>0xffee||++visited>4096)return;
   const auto* record=objects+q;
   const bool own=q==player;
   q=word(record+4);
   if(!(record[2]&1))continue;
   const double x=position(record+6)-cx,y=position(record+10)-cy,z=position(record+14)-cz;
   if(std::abs(x)>radius||std::abs(y)>halfHeight||std::abs(z)>radius)continue;
   const unsigned type=word(record);
   Kind kind;
   if(own)kind=Own;
   else if(type==0x4fc0||type==0x74ae)kind=Shot;
   else if(type==0x59ee)kind=Blast;
   else if(aircraft(type))kind=(record[3]&4)?Hostile:Friendly;
   else continue;
   if(kind==Own||kind==Friendly||kind==Hostile){
    const bool raised=cy>halfHeight;
    marks.push_back({project(x,raised?-halfHeight:-cy,z),raised?Raised:Ground});
   }
   marks.push_back({project(x,y,z),kind});
  }
  valid=true;
 }
};
static Frame plot;
}
static void captureBox(){
 const auto* d=campaign::data(true);
 const unsigned seg=d?traffic::word(d+0x94):0;
 const auto* ram=static_cast<const uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
 tactical::plot.read(d,ram&&seg>=0x1000&&seg<=0x9000?ram+16u*seg:nullptr);
}
static void boxPlot(Canvas& c){
 using namespace tactical;
 c.box(6,18,218,108,0x08121b);
 if(!plot.valid){c.label(15,66,200,"Waiting for the box camera",muted,34,true,true);return;}
 const int state=SaveDC(c.dc);
 IntersectClipRect(c.dc,24,72,896,504);
 auto pen=CreatePen(PS_SOLID,3,Canvas::rgb(0x42657e));auto old=SelectObject(c.dc,pen);
 for(int i=0;i<8;++i)for(int bit=1;bit<=4;bit*=2)if(!(i&bit)){
  const auto a=plot.corner[i],b=plot.corner[i|bit];
  MoveToEx(c.dc,a.x,a.y,nullptr);LineTo(c.dc,b.x,b.y);
 }
 SelectObject(c.dc,old);DeleteObject(pen);
 SelectObject(c.dc,GetStockObject(DC_BRUSH));
 SelectObject(c.dc,GetStockObject(NULL_PEN));
 for(auto kind:{Ground,Raised,Friendly,Hostile,Own,Shot,Blast}){
  SetDCBrushColor(c.dc,Canvas::rgb(key[kind].ink));
  const int r=kind==Own?9:kind==Blast?8:kind==Shot?4:kind>=Ground?5:6;
  for(auto& m:plot.marks)if(m.kind==kind){
   const auto a=m.p;
   Ellipse(c.dc,a.x-r,a.y-r,a.x+r,a.y+r);
  }
 }
 RestoreDC(c.dc,state);
}
static void boxKey(Canvas& c){
 for(int i=0;i<7;++i){
  const auto& k=tactical::key[i];
  const int next=i==6?224:tactical::key[i+1].x;
  c.box(k.x,169,3,3,k.ink);
  c.label(k.x+5,167,next-k.x-7,k.name,white,21,false);
 }
}
static bool view(Canvas& c){
 if(!world::movie||!world::scene().valid||shot==film::None)return false;
 static std::vector<C> reel(1280*800);
 static std::vector<vc::Face> empty;
 visor::Frame f{&world::scene(),&traffic::scene(),&empty,nullptr,nullptr,
                pilot::skin.empty()?nullptr:pilot::skin.data(),0,false,false,false};
 if(!visor::display(f,look,reel.data()))return false;
 BITMAPINFO bm{};auto& h=bm.bmiHeader;
 h.biSize=sizeof h;h.biWidth=1280;h.biHeight=-800;h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
 SetStretchBltMode(c.dc,HALFTONE);SetBrushOrgEx(c.dc,0,0,nullptr);
 // GDI's source rectangle counts upwards from the bottom of this DIB.
 int startY=800-4*(film::bottom+1);
 return StretchDIBits(c.dc,24,72,872,432,4*film::left,startY,
   4*film::width,4*film::height,reel.data(),&bm,DIB_RGB_COLORS,SRCCOPY)>0;
}
static void deck(Canvas& c,const C* p){
 for(const auto& r:briefing::read(p,false,true)){
  if(r.y==141&&r.x==64&&r.text.size()==8)elapsed=r.text;
  if(r.y==157&&r.x>=268)filename=r.text;
  if(r.y==191&&r.x>=212&&r.x<227)zoom=r.text;
 }
 c.box(0,0,320,200,navy);
 c.box(6,4,2,9,amber);
 c.label(12,5,84,"FLIGHT RECORDER",white,34);
 c.label(100,5,102,filename.empty()?"Current mission":filename+".F",muted,26);
 c.box(5,17,220,110,edge);
 if(shot==film::Box)boxPlot(c);
 else if(!view(c))c.label(15,66,200,shot==film::None?"Load a saved film":"Waiting for the camera",muted,34,true,true);
 c.label(230,18,84,"CAMERA",amber,24);
 c.label(6,131,40,elapsed.empty()?"00:00.00":elapsed,white,30);
 c.box(49,134,99,2,edge);int end=99;
 for(int x=100;x<166;x++)if(film::pixel(p,x,143)==0xff5555||film::pixel(p,x,144)==0xff5555)end=x;
 if(end>=100)c.box(49,134,std::min(99,2+(end-100)*99/65),2,cyan);
 c.label(152,131,72,label(shot),cyan,24,true,true);
 const bool missed=shot!=film::Missile&&clockTick-missileRequest>=15&&clockTick-missileRequest<155;
 if(shot==film::Box&&!missed)boxKey(c);
 else{
  c.label(6,167,105,missed?"Missile view unavailable here":"Grip or drag to look around",missed?amber:muted,21,false);
  c.label(121,167,62,"ZOOM",muted,20,true,true);
 }
 c.label(141,181,22,(zoom.empty()?"1":zoom)+"x",white,23,true,true);
 c.label(186,181,38,!running?"Stopped":pace==Slow?"Slow":pace==Fast?"Fast":"Playing",running?cyan:muted,22,true,true);
 controls(c);
}
static void browserPage(Canvas& c,const C* p){
 const bool save=page==Page::Save;Text file;
 for(const auto& r:briefing::read(p,false,false))
  if((r.y==(save?47:57))&&r.x>=110&&r.x<210&&r.ink==briefing::jade)file+=r.text;
 emptyList=!save&&file.empty();
 if(!save)for(char& ch:file)if(ch>='a'&&ch<='z')ch-=32;
 c.box(0,0,320,200,navy);
 c.box(12,12,2,7,amber);c.label(18,12,170,"FLIGHT DECK    /    FLIGHT RECORDER",muted,24);
 c.box(12,24,296,1,well);
 c.label(12,42,296,save?"Save film":"Review film",white,49,true,true);
 c.label(12,60,296,save?"Enter a name of up to eight characters.":"Choose a recording",muted,27,false,true);
 c.box(73,75,174,21,panel);c.box(73,95,174,1,cyan);
 c.label(78,82,164,file.empty()?(save?"_":"No recordings found"):file+(save?"_":".F"),file.empty()?muted:cyan,36,true,true);
 controls(c,emptyList);
 c.label(19,131,282,save?"Enter saves the film. Esc cancels.":file.empty()?"Use P during a flight to record and save it.":"Use the arrow keys to choose a film. Enter loads it.",muted,24,false,true);
}
static bool draw(const C* p,C* out){
 if(page==Page::Off||inRoom||!p||!film::gate(p))return false;
 static Canvas c;if(!c.prev)return false;
 briefing::choices.clear();briefing::finishPage=false;
 briefing::state=page==Page::Load?"Film files":page==Page::Save?"Save film":"Film playback";
 if(page==Page::Deck)deck(c,p);else browserPage(c,p);
 GdiFlush();std::copy_n(c.image,1280*800,out);
 return true;
}
}
