// Flight Deck moveable displays. Coordinates are in a 320 by 200 logical viewport.
// Input and layout live entirely on the host thread. GPL-2.0-or-later.
#pragma once
namespace aidboard {
using V=vc::Point;
struct Pos {float x=0,y=0;};
constexpr float width=60,height=52,bar=height*11/70,depth=2.45f;
constexpr std::array<Pos,4> initial={{{4,126},{4,71},{256,126},{256,71}}};
static std::array<Pos,4> layout=initial;
static std::array<int,4> order={{0,1,2,3}};
struct Drag {
 int hot=-1,held=-1;
 bool consuming=false,reset=false;
 Pos grab{};
};
static Drag users[3]; // left and right hands, desktop
static bool loaded=false;
static int visible=0;
static float fx=200,fy=166.667f,cx=160.5f,cy=67.5f;
static visor::Pose base;
static const char* file="ASSIST.INI";
static void read(){
 if(loaded)return;
 loaded=true;
 std::ifstream input(file);
 std::string tag;
 if(!(input>>tag)||tag!="FlightDeck.Assist.1")return;
 auto candidate=initial;
 for(auto& p:candidate){
  int x,y;
  if(!(input>>x>>y)||x<1||y<1||x>319-width||y>199-height)return;
  p={float(x),float(y)};
 }
 layout=candidate;
}
static void write(){
 // The working directory is the current player's writable game profile.
 // Ignore a read-only profile and leave an unrelated file alone.
 {std::ifstream old(file);std::string tag;
  if(old&&(!(old>>tag)||tag!="FlightDeck.Assist.1"))return;}
 std::ofstream out(file);
 if(out){
  out<<"FlightDeck.Assist.1\n";
  for(auto p:layout)out<<int(p.x+.5f)<<' '<<int(p.y+.5f)<<'\n';
 }
}
static void drop(int i,bool save=true){
 auto& a=users[i];
 if(a.held>=0&&save)write();
 if(i==2&&a.consuming&&!test)SDL_CaptureMouse(SDL_FALSE);
 a={};
}
static void cancel(){
 for(int i=0;i<3;++i)drop(i);
 visible=0;
}
static void reset(){
 for(int i=0;i<3;++i)drop(i,false);
 layout=initial;order={{0,1,2,3}};loaded=true;dirty=true;write();
}
static void align(const visor::Frame& f){
 read();base=f.seat?f.snap:visor::Pose{};
 fx=f.seat?200:f.ground->fx;fy=f.seat?166.667f:f.ground->fy;
 cx=f.seat?160.5f:f.ground->cx;cy=f.seat?67.5f:f.ground->cy;
}
static V screenPoint(float x,float y,float u,float v){
 float xx=depth*(x-cx)/fx,yy=depth*(cy-y)/fy;
 float c=std::cos(base.pitch),s=std::sin(base.pitch);
 float ty=c*yy+s*depth,tz=c*depth-s*yy;
 c=std::cos(base.yaw);s=std::sin(base.yaw);
 return {base.x+c*xx+s*tz,base.y+ty,base.z+c*tz-s*xx,u,v};
}
static V local(V p){
 float c=std::cos(base.yaw),s=std::sin(base.yaw);
 float x=c*p.x-s*p.z,z=c*p.z+s*p.x;
 c=std::cos(base.pitch);s=std::sin(base.pitch);
 return {x,c*p.y-s*z,c*z+s*p.y};
}
static Pos project(V o,V d,float& length){
 if(o.z>=depth||d.z<.01f){length=0;return {-1,-1};}
 length=(depth-o.z)/d.z;
 return {cx+(o.x+d.x*length)*fx/depth,cy-(o.y+d.y*length)*fy/depth};
}
static bool held(int id){
 for(auto& a:users)if(a.held==id)return true;
 return false;
}
static int hit(Pos p){
 for(int j=3;j>=0;j--){
  int k=order[j];const auto& q=layout[k];
  if((visible&(1<<k))&&p.x>=q.x&&p.y>=q.y&&p.x<q.x+width&&p.y<q.y+height)return k;
 }
 return -1;
}
// A blocked press is owned until release, including a click on the body.
// Never pass a drag through to the stick, a switch or the ejection handle.
static bool input(int user,Pos p,bool pressed,bool released,bool canDrag){
 auto& a=users[user];
 bool was=a.consuming;
 if(released&&was)drop(user);
 a.hot=hit(p);a.reset=false;
 if(a.hot>=0){
  auto q=layout[a.hot];Pos d{p.x-q.x,p.y-q.y};
  a.reset=d.y<bar&&d.x>width-9;
  if(pressed&&!a.consuming){
   a.consuming=true;
   if(user==2&&!test)SDL_CaptureMouse(SDL_TRUE);
   if(!held(a.hot)){
    auto it=std::find(order.begin(),order.end(),a.hot);
    std::rotate(it,it+1,order.end());
    if(a.reset){layout[a.hot]=initial[a.hot];write();}
    else if(canDrag&&(user<2||d.y<bar)){a.held=a.hot;a.grab=d;}
   }
   if(user<2)headset::haptic(user);
  }
 }
 if(a.held>=0&&p.x!=-1){
  layout[a.held]={std::clamp(p.x-a.grab.x,1.f,319-width),std::clamp(p.y-a.grab.y,1.f,199-height)};
  a.reset=false;
 }
 if(a.hot>=0||a.consuming||was){dirty=true;return true;}
 return false;
}
static bool hand(int user,const headset::Hand& h,float& distance){
 if(!h.tracked){drop(user);return false;}
 // The tracking pose is already relative to the snap, before frame.snap.
 Pos p=project(h.origin,h.direction,distance);
 return input(user,p,h.grip||h.trigger,!h.grip&&!h.trigger,h.grip);
}
static bool hovering(){
 auto& m=users[2];
 return m.consuming||(m.hot>=0&&(visible&(1<<m.hot)));
}
static bool dragging(){return users[2].consuming;}
static bool mouse(const SDL_Event& e,V o,V d){
 if(!visible&&!dragging())return false;
 o=local({o.x-base.x,o.y-base.y,o.z-base.z});
 float t;
 Pos p=project(o,local(d),t);
 return input(2,p,e.type==SDL_MOUSEBUTTONDOWN,e.type==SDL_MOUSEBUTTONUP,true);
}
static void renderMask(int value){
 visible=value;
 for(auto& a:users)if(a.hot>=0&&!(value&(1<<a.hot)))a.hot=-1;
}
}
