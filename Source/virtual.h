// Flight Deck read-only game view and mouse controls. GPL-2.0-or-later.
#pragma once
#include "visor.h"
#include "combatsight.h"
#include "world.h"
#include "traffic.h"
#include "interact.h"
namespace pilot { static int clockFrame=0; }
#include "impact.h"
#include "assistance.h"
#include "bailout.h"
#include <iomanip>
#include "formation_session.h"
namespace pilot {
static visor::Pose pose,snap;
static std::vector<uint32_t> surface[6];
static int airframe=-1;
static auto saved=touch::Settings{};
static bool lastFlaps=false;
static bool haveFlags=false;
static bool passenger=false,exterior=false;
static bool looking=false,leaning=false,active=false,stereo=false,longRange=true;
static int lastPose=0,lastUpdate=0;
// Ctrl+P leaves the game picture in place and stops the world observer.
// Only extend the lifetime of that exact scene, never a crash or menu.
static int pauseAt=-1;
static void checkPause(bool flight){
 static std::vector<uint32_t> frozen;
 if(pauseAt<0)return;
 if(!flight||lastUpdate>pauseAt+10||(assistance::paused&&frozen!=pixels)){
  assistance::paused=false;pauseAt=-1;return;
 }
 if(!assistance::paused&&clockFrame-pauseAt>=16){
  frozen=pixels;assistance::paused=true;
 }
}
static int shown=0,landFaces=0,airFaces=0;
static std::vector<uint32_t> skin,stage;
static std::vector<vc::Face> cabin;
static size_t fixedParts;
static int update=0;
static void observe(const uint8_t* ram,const uint16_t* regs,const uint32_t* pal){
 soundbank::event(ram,regs);
 quiz::observe(ram,regs);
 campaign::observe(ram,regs);
 cue::observe(ram,regs,clockFrame,pal);
 briefing::observe(ram,regs,pal);
 terrainObserve(ram,regs,pal);
 auto colour=impact::observe(ram,regs,pal);
 world::observe(ram,regs,colour);
 int before=traffic::scene().serial;
 traffic::observe(ram,regs,colour);
 if(before!=traffic::scene().serial&&!world::movie){
  impact::decorate();
  if(world::ruins::enabled&&traffic::output.valid)world::ruins::append(traffic::output);
  formation::flight::scene(ram,regs,colour,clockFrame);
 }
 if(world::scene().serial!=lastPose){lastPose=world::scene().serial;lastUpdate=clockFrame;
  if(regs[2]<=0x9000)bailout::sample(ram+16u*regs[2]);
  if(bailout::live()){
   impact::state.hit=impact::state.cockpit=false;
   impact::state.blast=false;
  }
  // The exterior camera skips dial updates. The main picture still shares
  // the primary DOS data segment, including the selected flap position.
  if(regs[2]<=0x9000){lastFlaps=(ram[16u*regs[2]+0xf0bc]&2)!=0;haveFlags=true;}
 }
}
static void start(bool paint){
 world::load();traffic::load();
 for(int j=0;j<6;j++)readPanelImage("Materials",cockpit::planes[j].name,surface[j],1280,1280);
 static const uint16_t ips[]={0x498c,0x8af6,0xb132,0xb286,0x49b0};
 std::vector<uint16_t> all(std::begin(ips),std::end(ips));
 if(quiz::session.busy())for(auto i:quiz::watch)all.push_back(i);
 for(auto i:campaign::watch)all.push_back(i);
 for(auto i:cue::watch)all.push_back(i);
 for(auto i:briefing::watch)all.push_back(i);
 if(world::ruins::enabled)all.push_back(world::ruins::shotIP);
 for(auto i:world::watch)all.push_back(i);
 for(auto i:traffic::watch)all.push_back(i);
 for(auto i:soundbank::watch)all.push_back(i);
 retro_yterrain_watch(all.data(),unsigned(all.size()));retro_yterrain_set(observe);
 if(paint){
  skin.resize(vc::skinW*vc::skinH);
  const char* name[]={"p51","fw190","f86","mig15","f4","mig21","b17","b29","b52","f105","l5","me109","me110","me163","me262","mig17","p47","yak9"}; 
  static_assert(sizeof(name)/sizeof(*name)==vc::skinCols*vc::skinRows);
  for(int j=0;j<vc::skinCols*vc::skinRows;j++){
   std::vector<uint32_t> tmp;
   if(readPanelImage("Skins",name[j],tmp,512,512)){
    traffic::panels::painted[j]=true;
    for(int y=0;y<512;y++)std::memcpy(skin.data()+vc::skinW*(512*(j/vc::skinCols)+y)+512*(j%vc::skinCols),tmp.data()+512*y,512*4);
   }
  }
  assistance::paintAtlas=skin.data();
 }
}
static void releaseLook(){
 if((looking||leaning)&&!captured)SDL_SetRelativeMouseMode(SDL_FALSE);
 looking=leaning=false;
}
static void centre(){touch::hover=-1;pose={};snap={};touch::viewKey=1;visor::centreXR();}
static void look(int k){
 touch::hover=-1;snap={};touch::viewKey=k;
 if(k==2){snap.yaw=3.015f;snap.x=.16f;snap.y=.096f;}
 if(k==3||k==4){snap.yaw=(k==3?-1.f:1.f)*1.57079633f;snap.pitch=.105f;}
 if(k==5)snap.pitch=bailout::live()?1.48f:.785398f;
 if(k==6)snap.pitch=bailout::live()?-1.32f:-.785398f;
 pose=snap;
}
// The external and map cameras are DOS views. A native snap from outside
// first asks DOS for its forward camera, then applies the local head turn.
static int forwardPulse=0;
static void cameraStep(){
 if(forwardPulse&&--forwardPulse==0)sendKey(RETROK_F1,false,true);
}
static bool viewEvent(const SDL_Event& e){
 if(e.type!=SDL_KEYUP&&e.type!=SDL_KEYDOWN)return false;
 const int k=e.key.keysym.sym-SDLK_F1;
 if(unsigned(k)>=6)return false;
 bool& owned=touch::intercepted[k];
 if(e.type==SDL_KEYUP){bool eat=owned;owned=false;return eat;}
 if(owned)return true;
 if(!enhanced||style!=4||!focus||(e.key.keysym.mod&(KMOD_SHIFT|KMOD_ALT|KMOD_CTRL))||
    held.count(RETROK_RSHIFT)||held.count(RETROK_LSHIFT)||held.count(RETROK_F1+k))return false;
 if(bailout::live()){owned=true;look(k+1);dirty=true;return true;}
 if(!passenger&&k==0){look(1);dirty=true;return false;}
 const bool chart=!active&&!exterior&&fw==320&&fh==200&&pixels.size()>=64000&&briefing::isMap(pixels.data());
 if(!active&&((!exterior&&!chart)||world::movie||passenger))return false;
 if(e.key.repeat)return false;
 if(!active&&!forwardPulse){sendKey(RETROK_F1,true,true);forwardPulse=4;}
 owned=true;look(k+1);dirty=true;return true;
}
static bool event(const SDL_Event& e){
 if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
  releaseLook();touch::cancel();touch::intercepted.fill(false);
  if(forwardPulse){sendKey(RETROK_F1,false,true);forwardPulse=0;}
 }
 if(style==4&&enhanced&&(active||exterior)&&(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP)&&e.key.keysym.sym==SDLK_F11){
  if(campaign::active){campaign::ignored=130;return true;}
  if(e.type==SDL_KEYDOWN&&!e.key.repeat){cue::targets=!cue::targets;cue::requestInfo=cue::targets;dirty=true;}
  return true;
 }
 if(viewEvent(e))return true;
 if((active||exterior)&&!passenger&&focus&&enhanced&&style==4){
  if((e.type==SDL_KEYDOWN||e.type==SDL_KEYUP)&&e.key.keysym.sym==SDLK_HOME&&
     ((e.key.keysym.mod&KMOD_SHIFT)||held.count(RETROK_LSHIFT)||held.count(RETROK_RSHIFT))){
   if(e.type==SDL_KEYDOWN&&!e.key.repeat)aidboard::reset();
   return true;
  }
  if(exterior&&touch::mouseEvent(e,{},true))return true;
  if(aidboard::dragging()&&e.type==SDL_MOUSEBUTTONDOWN&&e.button.button!=SDL_BUTTON_LEFT)return true;
 }
 if(!active||!enhanced||style!=4){releaseLook();return false;}
 if((e.type==SDL_KEYUP||e.type==SDL_KEYDOWN)&&e.key.keysym.sym==SDLK_HOME&&!held.count(RETROK_HOME)){
  if(e.type==SDL_KEYDOWN&&!e.key.repeat)centre();
  return true;
 }
 if(!passenger&&!bailout::live()&&!looking&&!leaning&&touch::mouseEvent(e,pose))return true;
 if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){
  int k=e.button.button;
  if(k==SDL_BUTTON_MIDDLE||k==SDL_BUTTON_RIGHT){
   touch::hover=-1;
   bool down=e.type==SDL_MOUSEBUTTONDOWN;
   if(k==SDL_BUTTON_RIGHT){looking=down;if(!down)mouse[3]=0;}else leaning=down;
   if(!captured)SDL_SetRelativeMouseMode((looking||leaning)?SDL_TRUE:SDL_FALSE);
   return true;
  }
 }
 if(e.type==SDL_MOUSEWHEEL){
  touch::hover=-1;
  float wheel=e.wheel.preciseY!=0?e.wheel.preciseY:float(e.wheel.y);
  if(e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED)wheel=-wheel;
  pose.z=std::clamp(pose.z+wheel*.026f,-.12f,.22f);
  return true;
 }
 if(e.type==SDL_MOUSEMOTION&&(looking||leaning)){
  float x=e.motion.xrel,y=e.motion.yrel;
  if(leaning){
   pose.x=std::clamp(pose.x+x*.00069f,-.18f,.18f);pose.y=std::clamp(pose.y-y*.00069f,-.16f,.10f);
  }else{
   pose.yaw=std::remainder(pose.yaw+x*.0042f,6.2831853f);pose.pitch=std::clamp(pose.pitch-y*.0042f,-1.48f,1.48f);
  }
  return true;
 }
 return false;
}
static void controls(){
 const int id=cockpitId();
 static unsigned savedLoadout=0;
 static bool savedWings=true;
 const bool wings=passenger?!(rack::playbackFlags&0x2000):!traffic::separation.lost;
 const unsigned stores=!wings?0:passenger?rack::playbackFlags:rack::state.packed();
 bool change=airframe!=id||wings!=savedWings;
 if(change){
  if(airframe!=-1&&airframe!=id){pose={};snap={};touch::cancel();}
  touch::plane=airframe=id;
  savedWings=wings;
  cabin.clear();fleet::build(cabin,id,wings);fixedParts=cabin.size();
 }
 auto& p=touch::actual;
 auto data=airgauges::pilotState();
 if(!passenger&&data.valid){
  p.throttle=data.throttle;
  auto slew=[&](float a,bool on){float v=float(on);return change?v:a+std::clamp(v-a,-.037f,.037f);};
  p.flaps=slew(p.flaps,data.flaps);p.gear=slew(p.gear,data.gear);p.brake=slew(p.brake,data.brake);
 }
 if(!change&&savedLoadout==stores&&(std::abs(p.pull-saved.pull)+std::abs(p.roll-saved.roll)+std::abs(p.pitch-saved.pitch)+std::abs(p.rudder-saved.rudder)
   +std::abs(p.gear-saved.gear)+std::abs(p.flaps-saved.flaps)+std::abs(p.brake-saved.brake)
   +std::abs(p.throttle-saved.throttle))<.006f)return;
 cabin.resize(fixedParts);
 fleet::move(cabin,id,p.roll,p.pitch,p.throttle,p.rudder,p.flaps,p.gear,p.brake,passenger?0:p.pull,wings);
 if(wings&&(id==4||id==21)){
  const int model=id==4?4:5;
  auto convert=[](vc::Point v){return v;};
  if(!passenger)rack::fit(cabin,model,true,false,convert);
  else if((rack::passengerSeat.actor>>16)==(id==4?0x5ab2:0x8770))
   rack::fitBanks(cabin,model,true,false,convert,rack::passengerSeat.banks);
 }
 savedLoadout=stores;saved=p;++update;
}
static bool valid(){
 const auto &w=world::scene();
 return w.valid&&w.faces.size()>4&&(world::movie?passenger:(clockFrame-lastUpdate<28||assistance::paused))&&!inGallery();
}
static bool virtualSeat(){return style==4&&cockpitId()!=0&&valid();}
static bool draw(const uint32_t* raw,uint32_t* out,bool seat,bool reuse=false,float blackout=0){
 if((!valid()&&blackout<1)||(!seat&&!longRange))return false;
 const auto& w=world::scene();
 const auto& a=traffic::scene();
 int slot=std::max(0,cockpit::chosen);
 auto& pan=cockpit::all[slot];
 bool marks=false;
 if(seat){
  controls();
  for(int i=60;i<76;i++)for(int x=147;x<173;x++)marks|=((raw[i*320+x]&0xffffff)==0xffff55);
 }
 visor::Frame frame{&w,&a,&cabin,out,pan.photo.empty()?nullptr:pan.photo.data(),skin.empty()?nullptr:skin.data(),update,seat,marks,stereo,raw};
 frame.samePanel=reuse;frame.bullets=traffic::counts().bullets!=0;
 frame.blackout=blackout;
 if(seat&&impact::recent()&&!passenger){
  frame.redout=impact::state.redout;frame.peripheral=impact::state.peripheral;
 }
 frame.plane=slot;frame.materials=surface[slot].empty()?nullptr:surface[slot].data();
 frame.snap=seat?snap:visor::Pose{};frame.fixed=int(fixedParts);
 frame.pointers[0]=touch::pointers[0];frame.pointers[1]=touch::pointers[1];
 frame.exterior=!seat&&!cockpitId()&&style==4&&enhanced;
 frame.defer=(seat||frame.exterior)&&nativeScreen&&!grab&&!stereo;
 if(!passenger&&!impact::crashed()){cue::prepare(frame);formation::flight::overlay(frame);assistance::prepare(frame);}
 stage.resize(1280*800);
 if(!visor::display(frame,seat?pose:visor::Pose{},stage.data()))return false;
 shown=seat?2:1;landFaces=int(w.faces.size());airFaces=int(a.faces.size());
 if(seat){
  if(frame.defer){if(!reuse)std::fill_n(out,1280*800,0u);}else std::copy(stage.begin(),stage.end(),out);
  active=true;return true;
 }
 if(!cockpitId()){
  exterior=frame.exterior;
  if(frame.defer)std::fill_n(out,1280*800,0u);
  if(!frame.defer)std::copy(stage.begin(),stage.end(),out);
  return true;
 }
 auto& p=cockpit::all[cockpit::chosen];
 for(int y=0;y<150;y++)for(int x=0;x<320;x++){
  int i=320*y+x;
  if(p.solid[i]&&p.neighbour[i]<0)continue;
  if(p.solid[i]&&(p.keep[i]||p.dial[i]||y>=128))continue;
  uint32_t c=raw[i]&0xffffff;
  if(!p.solid[i]&&(c==0xffff55||c==0xff5555||c==0xff9e9e||c==0x55ffff||c==0xff0000))continue;
  if(p.solid[i]&&style==2&&y>=((cockpitId()==51||cockpitId()==90||cockpitId()==21)?97:(cockpitId()==86?117:104)))continue;
  for(int j=0;j<4;j++){
   int k=(4*y+j)*1280+4*x;
   std::memcpy(out+k,stage.data()+k,16);
  }
 }
 return true;
}
// A separate seat key invalidates both cockpit mesh caches. There is
// no VGA plate, fighter HUD or click target on a parachute harness.
static bool descent(std::vector<uint32_t>& out){
 if(!bailout::live()||!valid()||passenger)return false;
 auto& jumper=bailout::flight;
 static std::vector<vc::Face> harness;
 static unsigned time=0;
 static int revision=0;
 bool entering=airframe!=-2;
 if(entering){
  releaseLook();touch::cancel();pose=snap={};touch::viewKey=1;airframe=-2;
  touch::hover=-1;
 }
 if(entering||time!=jumper.tick){
  harness.clear();silk::build(harness,jumper.open,jumper.seconds);
  time=jumper.tick;revision=++update;
 }
 cockpit::chosen=-1;
 out.resize(1280*800);
 auto& w=world::scene();auto& a=traffic::scene();
 visor::Frame frame{&w,&a,&harness,out.data(),nullptr,skin.empty()?nullptr:skin.data(),revision,true,false,stereo};
 frame.snap=snap;frame.plane=6;frame.samePanel=!entering;
 frame.defer=nativeScreen&&!grab&&!stereo;
 frame.blackout=impact::recent()?impact::state.blackout:0.f;
 if(!visor::display(frame,pose,out.data()))return false;
 active=true;shown=4;landFaces=int(w.faces.size());airFaces=int(a.faces.size());
 return true;
}
// The VGA cockpit matcher relies on exact colours. A palette fade changes
// those colours while the world observer and cockpit identity are still live.
static bool impactView(const uint32_t* raw,std::vector<uint32_t>& out){
 auto& s=impact::state;
 // The source switches the panel one tick before its palette begins to fade.
 // A confirmed hit already owns this view, even at full brightness.
 if((s.blackout<=0&&s.redout<=0&&!s.hit)||world::movie||passenger||unsigned(s.slot)>=6||!world::scene().valid)return false;
 // The renderer can stop for a short interval while the VGA page is still
 // completely black. Keep the last 3D packet until a new page arrives.
 if(s.blackout<1?(!impact::recent()||!valid()):clockFrame-s.last>90)return false;
 if(s.firstBlack>=0&&clockFrame-s.firstBlack>3){
  // The mission summary can appear before the renderer's last pose expires.
  for(int i=0;i<64000;++i)if(raw[i]&0xffffff){
   s=impact::State{};return false;
  }
 }
 const bool seat=s.cockpit;
 if(!seat&&!traffic::counts().player&&!s.hit)return false;
 cockpit::chosen=seat?s.slot:-1;
 out.resize(1280*800);
 const bool reuse=seat&&airframe==cockpitId();
 if(seat&&!reuse){
  const auto& pan=cockpit::all[s.slot];
  const auto& panel=pan.photo.empty()?pan.art:pan.photo;
  if(panel.size()==out.size())std::copy(panel.begin(),panel.end(),out.begin());
  else std::fill(out.begin(),out.end(),0);
 }
 return draw(raw,out.data(),seat,reuse,s.blackout);
}
}
