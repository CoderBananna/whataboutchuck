// Seat interaction. The sole output is ordinary pilot input. GPL-2.0-or-later.
#pragma once
#include "fleet.h"
#include "headset.h"
#include "aidboard.h"
namespace touch {
using V=vc::Point;
using A=fleet::Action;
struct Settings{float roll=0,pitch=0,throttle=1,rudder=0,flaps=0,gear=0,brake=0,pull=0;};
static Settings actual;
static int plane=0;
static int viewKey=1;
static bool flightMouse=false;
static SDL_Cursor* pointer=nullptr;
static void cursor(bool active){
 if(test)return;
 static bool showing=false;
 if(active==showing)return;
 if(active&&!pointer)pointer=SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_HAND);
 SDL_SetCursor(active&&pointer?pointer:SDL_GetDefaultCursor());showing=active;
}
static std::array<bool,6> intercepted{};
static V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V advance(V a,V b,float t){return {a.x+b.x*t,a.y+b.y*t,a.z+b.z*t};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V normal(V a){float k=1/std::sqrt(std::max(1e-9f,dot(a,a)));return {a.x*k,a.y*k,a.z*k};}
static V turn(V a,float yaw,float pitch){
 float y=std::cos(pitch)*a.y+std::sin(pitch)*a.z,z=std::cos(pitch)*a.z-std::sin(pitch)*a.y;
 return {a.x*std::cos(yaw)+z*std::sin(yaw),y,z*std::cos(yaw)-a.x*std::sin(yaw)};
}
struct Ray {V o,d;};
static fleet::Target target(A a){
 auto& p=actual;return fleet::target(plane,a,p.roll,p.pitch,p.throttle,p.rudder,p.flaps,p.gear,p.brake);
}
struct Pick {A action=fleet::Count;float depth=1.5f;int side=0;};
static Pick aim(Ray ray){
 Pick best;
 for(int i=0;i<int(fleet::Count);i++){
  auto t=target(A(i));
  for(int n=0;n<(i==fleet::Rudder?2:1);n++){
   V c=t.centre;float radius=t.radius;
   if(i==fleet::Rudder){c.x+=n?.151f:-.151f;radius=.115f;}
   V v=sub(c,ray.o);
   float distance=dot(v,ray.d);
   if(distance<=0||distance>best.depth)continue;
   float off=dot(v,v)-distance*distance;
   if(off<radius*radius)best={A(i),distance,n?1:-1};
  }
 }
 // Three short auxiliary switches on the lower panel share the DOS
 // commands with the full-size levers. Test against the nearer object first.
 for(int i=0;i<3;i++){
  auto toggle=fleet::auxiliary(i);auto v=sub(toggle.centre,ray.o);
  float d=dot(v,ray.d);
  if(d>0&&d<best.depth&&dot(v,v)-d*d<toggle.radius*toggle.radius)
   best={i==0?fleet::Gear:i==1?fleet::Flaps:fleet::Brake,d,0};
 }
 return best;
}
struct Grip{
 bool down=false,bailed=false;Pick hold;V start{};float x=0,z=0,throttle=1;
 bool has(A a)const{return down&&hold.action==a;}
 void drop(){*this=Grip{};}
};
static Grip grips[3]; // left controller, right controller, mouse
static std::array<visor::Pointer,2> pointers;
static std::map<unsigned,int> taps;
static int lastStep=-1;
static void press(unsigned key){
 if(taps.count(key))return;
 sendKey(key,true,false,true);taps[key]=4;
}
static void throttleStep(float t){
 int step=std::clamp(int(std::round(t*4)),0,4);
 if((plane==4||plane==21)&&t>1.12f)step=5;
 if(step==lastStep)return;
 lastStep=step;press('1'+step);
}
static void begin(Grip& g,Ray ray,Pick hit){
 g.down=true;g.hold=hit;g.start=advance(ray.o,ray.d,hit.depth);
 g.throttle=std::clamp(actual.throttle,0.f,1.f);
 if(hit.action==fleet::Gear)press('g');
 if(hit.action==fleet::Flaps)press('f');
 if(hit.action==fleet::Brake)press('b');
 if(hit.action==fleet::Rudder)g.x=float(hit.side);
 if(hit.action==fleet::Throttle)lastStep=-1;
}
static void ejectPull(Grip& g,float distance){
 if(!g.has(fleet::Eject)||g.bailed)return;
 actual.pull=std::clamp(distance/.105f,0.f,1.f);
 if(actual.pull>=1.f){
  g.bailed=true;
  press(RETROK_LSHIFT);press(RETROK_e);
 }
}
static void drag(Grip& g,Ray ray){
 V delta=sub(advance(ray.o,ray.d,g.hold.depth),g.start);
 if(g.has(fleet::Eject))ejectPull(g,delta.y-.35f*delta.z);
 if(g.has(fleet::Stick)){
  g.x=std::clamp(delta.x/.115f,-1.f,1.f);
  g.z=std::clamp((delta.z+.55f*delta.y)/.115f,-1.f,1.f);
 }
 if(g.has(fleet::Throttle))throttleStep(g.throttle+(delta.z+.42f*delta.y)/.205f);
 if(g.has(fleet::Rudder)&&std::abs(delta.x)>.06f)g.x=delta.x>0?1.f:-1.f;
}
static int hover=-1;
static bool owns=false,enabled=false;
static void cancel(){
 aidboard::cancel();
 if(grips[2].down)SDL_CaptureMouse(SDL_FALSE);
 for(auto& g:grips)g.drop();
 for(auto k:taps)sendKey(k.first,false,false,true);
 taps.clear();
 for(auto k:std::set<unsigned>(virtualKeys))sendKey(k,false,false,true);
 virtualAxis=false;owns=false;hover=-1;actual.pull=0;
 for(auto& p:pointers)p={};
 if(enabled)headset::enableHands(false);
 enabled=false;
}
static void update(bool active,const visor::Pose& seatSnap,bool outside=false){
 if(!active){cancel();cursor(false);return;}
 const auto snap=outside?visor::Pose{}:seatSnap;
 if(outside){
  if(grips[2].down)SDL_CaptureMouse(SDL_FALSE);
  for(auto& grip:grips)grip.drop();
  hover=-1;
 }
 cursor(hover>=0||grips[2].down||aidboard::hovering());
 if(!enabled){enabled=true;headset::enableHands(true);}
 for(auto it=taps.begin();it!=taps.end();){
  if(--it->second<=0){sendKey(it->first,false,false,true);it=taps.erase(it);}else ++it;
 }
 auto hands=headset::hands();
 if(duelCapture)hands.hand[1].trigger=false; // Grip still operates the stick while the trigger fires.
 for(int i=0;i<2;i++){
  auto& h=hands.hand[i];auto &g=grips[i];pointers[i]={};
  if(!h.tracked){g.drop();aidboard::drop(i);continue;}
  Ray ray{turn(h.origin,snap.yaw,snap.pitch),turn(h.direction,snap.yaw,snap.pitch)};
  ray.o=advance(ray.o,{snap.x,snap.y,snap.z},1);
  float distance=0;
  if(!g.down&&aidboard::hand(i,h,distance)){
   pointers[i]={ray.o,advance(ray.o,ray.d,distance),distance>0,true,h.trigger||h.grip};
   continue;
  }
  if(outside){
   if(aidboard::visible)pointers[i]={ray.o,advance(ray.o,ray.d,aidboard::depth),true,false,false};
   continue;
  }
  auto hit=aim(ray);
  if(h.trigger||h.grip){
   if(!g.down){
    if(hit.action!=fleet::Count&&grips[1-i].has(hit.action))hit={};
    begin(g,ray,hit);if(hit.action!=fleet::Count)headset::haptic(i);
   }else drag(g,ray);
  }else g.drop();
  auto target=g.down?g.hold:hit;
  pointers[i]={ray.o,advance(ray.o,ray.d,target.depth),true,target.action!=fleet::Count,g.down};
 }
 if(!grips[0].has(fleet::Eject)&&!grips[1].has(fleet::Eject)&&!grips[2].has(fleet::Eject))actual.pull=0;
 // The original flight stick has two axes and coordinates yaw.
 // Pedals can help steer, but cannot take pitch away from a live stick.
 float rx=usingStick?controls::axis(0)/32768.f:0.f;
 float ry=usingStick?-controls::axis(1)/32768.f:0.f;
 float pedal=0;owns=false;
 for(auto &g:grips){
  if(g.has(fleet::Stick)){rx=g.x;ry=g.z;owns=true;}
  if(g.has(fleet::Rudder)){pedal=g.x;owns=true;}
 }
 rx=std::clamp(rx+pedal*(1.f-std::abs(rx)),-1.f,1.f);
 virtualAxis=usingStick&&owns;
 virtualX=short(rx*32767);virtualY=short(-ry*32767);
 auto command=[&](unsigned k,bool down){if(bool(virtualKeys.count(k))!=down)sendKey(k,down,false,true);};
 command(RETROK_KP4,!usingStick&&rx<-.15f);command(RETROK_KP6,!usingStick&&rx>.15f);
 command(RETROK_KP8,!usingStick&&ry>.15f);command(RETROK_KP2,!usingStick&&ry<-.15f);
}
static Ray screen(const visor::Pose& p,float x,float y){
 return {{p.x,p.y,p.z},normal(turn({(x-160.5f)/200,(67.5f-y)/166.667f,1},p.yaw,p.pitch))};
}
static bool mouseEvent(const SDL_Event& e,const visor::Pose& pose,bool outside=false){
 auto &g=grips[2];bool motion=e.type==SDL_MOUSEMOTION;
 if(!motion&&e.type!=SDL_MOUSEBUTTONDOWN&&e.type!=SDL_MOUSEBUTTONUP)return false;
 if(!motion&&e.button.button!=SDL_BUTTON_LEFT)return false;
 if(captured){hover=-1;cursor(false);return false;}
 float x=motion?e.motion.x:e.button.x,y=motion?e.motion.y:e.button.y;
 int w=1024,h=768;
 if(nativeScreen&&flightWindow)SDL_GetWindowSize(flightWindow,&w,&h);
 float scale=std::max(.01f,std::min(w/320.f,h/240.f));
 float sx=160+(x-.5f*w)/scale,sy=100+(y-.5f*h)/(1.2f*scale);
 Ray ray=outside?Ray{{},normal({(sx-aidboard::cx)/aidboard::fx,(aidboard::cy-sy)/aidboard::fy,1})}:screen(pose,sx,sy);
 if(!g.down&&aidboard::mouse(e,ray.o,ray.d)){hover=-1;cursor(true);return true;}
 if(outside)return false;
 Pick hit=aim(ray);int next=hit.action==fleet::Count?-1:int(hit.action);
 if(next!=hover){hover=next;dirty=true;cursor(hover>=0);}
 if(e.type==SDL_MOUSEBUTTONDOWN){
  if(flightMouse&&hit.action==fleet::Count)return false;
  if(hit.action!=fleet::Count){begin(g,ray,hit);SDL_CaptureMouse(SDL_TRUE);}
  return true;
 }
 if(e.type==SDL_MOUSEBUTTONUP){
  if(g.down)SDL_CaptureMouse(SDL_FALSE);
  g.drop();return true;
 }
 if(g.down){
  if(g.has(fleet::Eject)){g.z=std::max(0.f,g.z-e.motion.yrel*.00125f);ejectPull(g,g.z);}
  if(g.has(fleet::Stick)){g.x=std::clamp(g.x+e.motion.xrel/90.f,-1.f,1.f);g.z=std::clamp(g.z-e.motion.yrel/90.f,-1.f,1.f);}
  if(g.has(fleet::Rudder))drag(g,ray);
  if(g.has(fleet::Throttle)){g.throttle=std::clamp(g.throttle-e.motion.yrel/140.f,0.f,1.25f);throttleStep(g.throttle);}
  return true;
 }
 return false;
}
static const char* label(){
 if(aidboard::hovering())return "Drag title to move   /   Shift+Home to reset";
 static const char* labels[]={"Drag stick","Drag throttle","Hold pedal","Toggle flaps","Toggle gear","Toggle brakes","Pull up to eject"};
 return (hover>=0&&hover<fleet::Count)?labels[hover]:"";
}
static void inputs(){
 auto& p=actual;
 float x=usingStick?(virtualAxis?virtualX:controls::axis(0))/32768.f:0;
 float y=usingStick?-(virtualAxis?virtualY:controls::axis(1))/32768.f:0;
 auto down=[](int a,int b){return !held.count(RETROK_LCTRL)&&!held.count(RETROK_RCTRL)&&(held.count(a)||held.count(b));};
 if(down(RETROK_LEFT,RETROK_KP4)||down(RETROK_KP1,RETROK_KP7))x=-1;
 if(down(RETROK_RIGHT,RETROK_KP6)||down(RETROK_KP3,RETROK_KP9))x=1;
 if(down(RETROK_UP,RETROK_KP8)||down(RETROK_KP7,RETROK_KP9))y=1;
 if(down(RETROK_DOWN,RETROK_KP2)||down(RETROK_KP1,RETROK_KP3))y=-1;
 if(flightMouse&&captured){x=std::clamp(p.roll*.79f+::mouse[0]*.055f,-1.f,1.f);y=std::clamp(p.pitch*.79f-::mouse[1]*.055f,-1.f,1.f);}
 p.roll=x;p.pitch=y;p.rudder=x*.6f;
 for(auto& g:grips)if(g.has(fleet::Rudder))p.rudder=g.x;
 traffic::controls(p.roll,p.pitch,p.rudder,p.flaps);
}
}

