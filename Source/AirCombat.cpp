// Air Combat host based on the Flight Deck scenery host, Windows x64. GPL-2.0-or-later.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include "libretro.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <array>
#include <cstdarg>
#include <map>
#include <set>
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <cstdint>
static bool duelCapture=false,duelTap=false;
static int duelAmmo=-1;
#include "controls.h"
#include "audio.h"
#include "soundbank.h"
#include <SDL2/SDL_syswm.h>
#undef near
#undef far
#include "cockpits.h"
#ifdef VECTOR_PASS
#include "vector.h"
#ifdef NEW_GROUND
#include "terrain.h"
#endif
#ifdef NEW_GAUGES
#include "gauges.h"
#include "replay.h"
#ifdef NEW_ATTITUDE
#include "attitude.h"
#endif
#ifdef NEW_LETTERS
#include "lettering.h"
#endif
#endif
#endif
static bool usingStick,focus=true,test,enhanced=true,dirty=true;
static std::map<std::string,std::string> opts;
static std::set<unsigned> held;
static retro_keyboard_event_t key;
static std::string cwd;
static bool displayError=false,nativeScreen=false,virtualAxis=false;
static int16_t virtualX=0,virtualY=0;
static SDL_Window* flightWindow=nullptr;
static bool stop=false, captured=false;
static int mouse[8], w=0, h=0, fw=0, fh=0;
static std::vector<uint32_t> pixels;
static SDL_AudioDeviceID sound=0;
static bool emitAudio=true;
static unsigned batches=0;
static uint64_t pcm=14695981039346656037ull;
static unsigned nonzero=0;
static bool detailed=false;
static void RETRO_CALLCONV note(enum retro_log_level level, const char* fmt, ...){
 if(level<RETRO_LOG_WARN)return;
 va_list a;va_start(a,fmt);std::vfprintf(stderr,fmt,a);va_end(a);
}
static bool RETRO_CALLCONV env(unsigned cmd,void *p){
 switch(cmd){
 case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:((retro_log_callback*)p)->log=note;return true;
 case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
 case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
 case RETRO_ENVIRONMENT_GET_CORE_ASSETS_DIRECTORY:*(const char**)p=cwd.c_str();return true;
 case RETRO_ENVIRONMENT_SET_KEYBOARD_CALLBACK:key=((retro_keyboard_callback*)p)->callback;return true;
 case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:return *(retro_pixel_format*)p==RETRO_PIXEL_FORMAT_XRGB8888;
 case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:*(unsigned*)p=0;return true;
 case RETRO_ENVIRONMENT_SET_VARIABLES:{
  for(auto q=(retro_variable*)p;q->key;q++){
   std::string v(q->value);auto i=v.find("; ");if(i==std::string::npos)continue;
   v=v.substr(i+2);opts[q->key]=v.substr(0,v.find('|'));
  }return true;}
 case RETRO_ENVIRONMENT_GET_VARIABLE:{
  auto q=(retro_variable*)p;auto a=opts.find(q->key);if(a==opts.end())return false;
  q->value=a->second.c_str();
  if(usingStick && !std::strcmp(q->key,"dosbox_core_joystick_force_2axis"))q->value="true";
  if(usingStick && !std::strcmp(q->key,"dosbox_core_timed"))q->value="false";
  return true;}
 case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:*(bool*)p=false;return true;
 case RETRO_ENVIRONMENT_GET_CAN_DUPE:*(bool*)p=true;return true;
 case RETRO_ENVIRONMENT_SET_GEOMETRY:
 case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
 case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
 case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
 case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:return true;
 case RETRO_ENVIRONMENT_SHUTDOWN:stop=true;return true;
 default:return false;
 }
}
static void RETRO_CALLCONV video(const void* data,unsigned x,unsigned y,size_t stride){
 if(!data||x>2048||y>2048||!x||!y||stride<x*4)return;
 fw=x;fh=y;pixels.resize(x*y);
 for(unsigned i=0;i<y;i++)std::memcpy(&pixels[i*x],(const char*)data+i*stride,x*4);
}
static size_t RETRO_CALLCONV audio(const int16_t* data,size_t n){
 if(n)++batches;
 if(detailed)for(size_t j=0;j<2*n;++j){
  pcm=(pcm^uint16_t(data[j]))*1099511628211ull;
  if(data[j])++nonzero;
 }
 data=soundbank::mix(data,n);
 if(sound&&n&&emitAudio)playback::stream.push(data,n);
 return n;
}
static void RETRO_CALLCONV sample(int16_t a,int16_t b){int16_t v[2]={a,b};audio(v,1);}
static void RETRO_CALLCONV poll(){}
static int16_t RETRO_CALLCONV state(unsigned port,unsigned device,unsigned idx,unsigned id){
 if(usingStick && port<2 && device==RETRO_DEVICE_ANALOG && idx==0 && id<2)return virtualAxis?(id?virtualY:virtualX):controls::axis(id);
 if(usingStick && port<2 && device==RETRO_DEVICE_JOYPAD) {
  if(id==RETRO_DEVICE_ID_JOYPAD_B)return !duelCapture&&controls::button(0);
  if(id==RETRO_DEVICE_ID_JOYPAD_A)return controls::button(1);
 }
 if(duelCapture&&device==RETRO_DEVICE_MOUSE&&id==RETRO_DEVICE_ID_MOUSE_LEFT)return 0;
 if(port==0 && device==RETRO_DEVICE_MOUSE && id<8)return (int16_t)mouse[id];
 return device==RETRO_DEVICE_KEYBOARD&&held.count(id);
}
static unsigned translate(SDL_Keycode k){
 if(k>0 && k<128)return (unsigned)k;
 if(k>=SDLK_F1&&k<=SDLK_F12)return RETROK_F1+k-SDLK_F1;
 if(k>=SDLK_KP_1&&k<=SDLK_KP_9)return RETROK_KP1+k-SDLK_KP_1;
 switch(k){
#define KEY(a) case SDLK_##a:return RETROK_##a
 KEY(UP);KEY(DOWN);KEY(LEFT);KEY(RIGHT);KEY(INSERT);KEY(HOME);KEY(END);KEY(PAGEUP);KEY(PAGEDOWN);
 KEY(LALT);KEY(RALT);KEY(LCTRL);KEY(RCTRL);KEY(LSHIFT);KEY(RSHIFT);KEY(PAUSE);KEY(CAPSLOCK);
 KEY(KP_DIVIDE);KEY(KP_ENTER);KEY(KP_MINUS);KEY(KP_PLUS);KEY(KP_MULTIPLY);KEY(KP_PERIOD);
#undef KEY
 case SDLK_KP_0:return RETROK_KP0;
 default:return 0;
 }
}
static std::set<unsigned> physical, mapped,virtualKeys;
#ifdef WORLD3
// Arrow keys in menus are distinct from the DOS keypad flight controls.
// Retain the original binding through a view change until key-up.
static unsigned arrowMap[4]{};
static bool useFlightKeys();
#endif
#ifdef WORLD3
#include "campaign.h"
static bool bootInput(unsigned,bool);
namespace apron {static bool extraScale(bool);}
#endif
static bool pauseRequest=false;
static void sendKey(unsigned k,bool down,bool pad=false,bool touch=false){
#ifdef WORLD3
 if(down&&!touch&&(k==RETROK_EQUALS||k==RETROK_MINUS||k==RETROK_KP_PLUS||k==RETROK_KP_MINUS)&&
    apron::extraScale(k==RETROK_EQUALS||k==RETROK_KP_PLUS))return;
 if(bootInput(k,down)||(down&&campaign::blocks(k)))return;
 if(!pad&&!touch&&k>=RETROK_UP&&k<=RETROK_LEFT){
  unsigned& heldCode=arrowMap[k-RETROK_UP];
  if(down&&!heldCode&&useFlightKeys()){
   constexpr unsigned codes[]={RETROK_KP8,RETROK_KP2,RETROK_KP6,RETROK_KP4};
   heldCode=codes[k-RETROK_UP];
  }
  if(heldCode)k=heldCode;
  if(!down)heldCode=0;
 }
#endif
 auto &group=touch?virtualKeys:pad?mapped:physical;
 if(duelCapture&&k==RETROK_SPACE&&down&&!group.count(k))duelTap=true;
 if(down)group.insert(k);else group.erase(k);
 bool now=physical.count(k)||mapped.count(k)||virtualKeys.count(k);
 if(duelCapture&&k==RETROK_SPACE&&now)return;
 if(now==bool(held.count(k)))return;
 if(now)held.insert(k);else held.erase(k);
 if(now&&k==RETROK_p&&(held.count(RETROK_LCTRL)||held.count(RETROK_RCTRL)))pauseRequest=true;
 key(now,k,0,0);
}
static void release(){
 physical.clear();mapped.clear();virtualKeys.clear();duelTap=false;
#ifdef WORLD3
 std::fill_n(arrowMap,4,0u);
#endif
 for(auto k:held)key(false,k,0,0);
 held.clear();std::fill_n(mouse,8,0);
 if(captured)SDL_SetRelativeMouseMode(SDL_FALSE);
 captured=false;
}
static bool grab=false;
static int style=2;
static int nfields=0,ndials=0,artPixels=0,horizonDrawn=0,wordsDrawn=0;
#ifdef WORLD3
#include "briefing.h"
#include "quiz.h"
static bool bootInput(unsigned k,bool down){return quiz::session.block(k,down);}
#include "virtual.h"
#include "station.h"
#include "departure.h"
static bool useFlightKeys(){
 return formation::flight::armed&&!usingStick&&!touch::flightMouse&&pilot::active&&
  !pilot::passenger&&!apron::inRoom&&!apron::projecting()&&!world::movie&&
  !held.count(RETROK_LCTRL)&&!held.count(RETROK_RCTRL)&&!held.count(RETROK_LALT)&&!held.count(RETROK_RALT)&&
  !held.count(RETROK_LSHIFT)&&!held.count(RETROK_RSHIFT);
}
#endif
static const char* viewName(){return style==1?"Upscaled":style==2?"Redrawn":style==3?"Photo cockpit":"3D cockpit";}
static void nextStyle(){style=style%4+1;enhanced=true;grab=true;dirty=true;}
static void toggleGraphics(){grab=true;enhanced=!enhanced;dirty=true;}
static void events(){
 mouse[0]=mouse[1]=0;SDL_Event e;
 while(SDL_PollEvent(&e)){
#ifdef WORLD3
  if(!focus&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEWHEEL||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP))continue;
  if((e.type==SDL_KEYDOWN||e.type==SDL_KEYUP)&&
     quiz::session.skipAgain(translate(e.key.keysym.sym),e.type==SDL_KEYDOWN))continue;
  if(apron::event(e)||pilot::event(e))continue;
#endif
#ifdef WORLD3
  if(quiz::session.busy()&&(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)){
   if(e.type==SDL_MOUSEBUTTONDOWN)quiz::session.block(RETROK_SPACE,true);
   continue;
  }
#endif
  controls::event(e);switch(e.type){
  case SDL_QUIT:stop=true;break;
  case SDL_WINDOWEVENT:
   if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){focus=false;release();controls::poll(false);}
   if(e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED)focus=true;
   if(e.window.event==SDL_WINDOWEVENT_CLOSE)stop=true;
   break;
  case SDL_KEYDOWN:case SDL_KEYUP:{
   auto sym=e.key.keysym.sym;
   if(e.key.repeat)break;
   bool down=e.type==SDL_KEYDOWN;
   if(sym==SDLK_RETURN && (e.key.keysym.mod&KMOD_ALT)){
    auto win=SDL_GetWindowFromID(e.key.windowID);
    if(down&&win){SDL_SetWindowFullscreen(win,(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN)?0:SDL_WINDOW_FULLSCREEN_DESKTOP);dirty=true;}
    break;
   }
   #ifdef WORLD3
   if(apron::enabled&&(sym==SDLK_F11||sym==SDLK_F12))break;
#endif
   if(sym==SDLK_F11){if(down)nextStyle();break;}
   if(sym==SDLK_F12){if(down)toggleGraphics();break;}
   if(sym==SDLK_F10 && (e.key.keysym.mod&KMOD_CTRL)){
#ifdef WORLD3
    pilot::releaseLook();touch::cancel();
#endif
    release();break;
   }
   if(sym==SDLK_F4 && (e.key.keysym.mod&KMOD_ALT)){stop=true;break;}
   unsigned k=translate(sym);if(!k)break;
   
   sendKey(k,down);break;}
  case SDL_MOUSEMOTION:
   if(captured){mouse[0]+=e.motion.xrel;mouse[1]+=e.motion.yrel;}break;
  case SDL_MOUSEBUTTONDOWN:case SDL_MOUSEBUTTONUP:
   if(!captured){
    if(e.type==SDL_MOUSEBUTTONDOWN)captured=SDL_SetRelativeMouseMode(SDL_TRUE)==0;
    break;
   }
   if(e.button.button==SDL_BUTTON_LEFT)mouse[2]=e.type==SDL_MOUSEBUTTONDOWN;
   if(e.button.button==SDL_BUTTON_RIGHT)mouse[3]=e.type==SDL_MOUSEBUTTONDOWN;
   break;
  }
 }
}
static int error(const char* why){std::fprintf(stderr,"%s   %s\n",why,SDL_GetError());if(!test)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Flight Deck",why,nullptr);SDL_Quit();return 1;}


// Apply Scale2x twice. Every decision uses neighbours in the input frame.
// The emulated VGA image remains intact, including when F12 is pressed.
static void doubleImage(const uint32_t* src,uint32_t* dst,int width,int height){
 for(int y=0;y<height;y++){
  auto row=src+width*y,above=y?row-width:row,below=y+1<height?row+width:row;
  for(int x=0;x<width;x++){
   auto b=above[x],e=row[x],d=x?row[x-1]:e,f=x+1<width?row[x+1]:e,g=below[x];
   auto p=dst+2*(x+2*y*width),q=p+2*width;
   if(b!=g && d!=f){
    p[0]=b==d?d:e;p[1]=b==f?f:e;
    q[0]=d==g?d:e;q[1]=g==f?f:e;
   }else p[0]=p[1]=q[0]=q[1]=e;
  }
 }
}
static std::vector<uint32_t> intermediate,scaled;
static bool geometry=false;
static int renderHD(){
#if defined(WORLD3) && defined(NEW_GAUGES)
 // Some DOS ticks change the world or pilot controls before the next VGA
 // update. Reuse textures only after checking both VGA and the unrounded
 // instrument sample. Still submit current camera, hands, controls and map.
 struct PanelCache {
  std::vector<uint32_t> vga;
  unsigned readings=0;
  int plane=-1,pixels=0,hands=0,attitude=0,labels=0;
  bool live=false;
 };
 static PanelCache cache;
 if(fw==320&&fh==200&&style==4&&enhanced&&!inGallery()&&(pilot::descent(scaled)||pilot::impactView(pixels.data(),scaled))){
  cache.live=false;return 0;
 }
 // Film supplies a world camera, not a live instrument panel. Use a clean,
 // unpowered plate instead of importing the last flight's readings.
 if(pilot::passenger&&pilot::valid()&&style==4&&enhanced){
  cache.live=false;
  cockpit::chosen=world::moviePlane;
  auto& p=cockpit::all[cockpit::chosen].base;
  if(p.size()==64000){
   intermediate.resize(640*400);scaled.resize(1280*800);
   doubleImage(p.data(),intermediate.data(),320,200);
   doubleImage(intermediate.data(),scaled.data(),640,400);
   cockpit::gallery=true;
   artPixels=cockpit::compose(p.data(),scaled.data(),3,false,true);
   ndials=gaugePass(p.data(),scaled.data(),320,200);
   cockpit::gallery=false;
   if(pilot::draw(p.data(),scaled.data(),true))return 0;
  }
 }
 const bool reusable=nativeScreen&&fw==320&&fh==200&&enhanced&&style==4&&
                     !pilot::stereo&&!grab&&!inGallery();
 static unsigned reused=0;
 bool low=reusable&&cache.live&&sound&&playback::stream.deferPicture(1)&&reused==0;
 if(reusable&&cache.live&&((cache.readings==airgauges::updates&&cache.vga==pixels)||
      (low&&cockpit::identify(pixels.data())==cache.plane))){
  cockpit::chosen=cache.plane;
  if(pilot::virtualSeat()&&pilot::draw(pixels.data(),scaled.data(),true,true)){
   ++reused;artPixels=cache.pixels;ndials=cache.hands;horizonDrawn=cache.attitude;wordsDrawn=cache.labels;
   return 0;
  }
 }
 cache.live=false;reused=0;
#endif
 intermediate.resize(fw*fh*4);scaled.resize(fw*fh*16);
 const uint32_t* source=pixels.data();
#ifdef VECTOR_PASS
 if(!inGallery()&&style>1&&fw==320&&fh==200)source=cockpit::align(source);
#endif
 doubleImage(source,intermediate.data(),fw,fh);
 doubleImage(intermediate.data(),scaled.data(),fw*2,fh*2);
#ifdef VECTOR_PASS
 if(fw==320&&fh==200){
  int n=0;
  const uint32_t* raw=source;
  auto output=scaled.data();
  if(!inGallery())cockpit::chosen=cockpit::identify(raw);
  if(style==4&&!inGallery()&&cockpit::chosen<0&&pilot::valid()&&pilot::clockFrame==pilot::lastUpdate&&
     !world::movie&&!world::fullCamera&&impact::state.cockpit&&unsigned(impact::state.slot)<6&&impact::state.last==pilot::clockFrame)
   cockpit::chosen=impact::state.slot;
#ifdef NEW_GROUND
  bool hdWorld=false,seat3=false;
#ifdef WORLD3
  seat3=pilot::virtualSeat();
  if(style>1&&!seat3&&cockpitId())hdWorld=pilot::draw(raw,output,false);
  static int lastOutside=-100;
  if(style>1&&geometry&&!cockpitId()&&pilot::longRange&&pilot::valid()){
    const bool outside=lettering::exterior(raw)||(style==4&&pilot::clockFrame-pilot::lastUpdate<5&&world::fullCamera&&!world::movie);
    if(outside)lastOutside=pilot::clockFrame;
    if(outside||(pilot::clockFrame-lastOutside<=4&&lettering::partialSeat(raw)))
      hdWorld=pilot::draw(raw,output,false);
  }
#endif
  if(style>1&&!inGallery()&&!hdWorld&&!seat3)nfields=terrainPass(raw,output,fw,fh);
#endif
  if(style>1&&geometry&&!inGallery()&&!seat3&&!hdWorld)n=vectorPass(raw,output,fw,fh);
  if(style>1&&cockpitId()){
    artPixels=cockpit::compose(raw,output,std::min(style,3),hdWorld,seat3);
#ifdef NEW_GAUGES
    ndials=gaugePass(raw,output,fw,fh);
#ifdef NEW_ATTITUDE
    if(!inGallery())horizonDrawn=attitudePass(raw,output,fw,fh);
#endif
#endif
  }
#ifdef NEW_LETTERS
  if(style>1&&!inGallery()&&!seat3&&!pilot::exterior)wordsDrawn=letteringPass(raw,output,fw,fh);
#endif
#ifdef WORLD3
#ifdef NEW_LETTERS
  if(seat3&&!inGallery()&&lettering::ready())lettering::readouts(raw,output);
#endif
  if(seat3&&pilot::draw(raw,output,true)){
    wordsDrawn=cue::labelCount;
  }

#ifdef NEW_GAUGES
  if(reusable&&seat3&&pilot::active){
   cache.vga=pixels;cache.readings=airgauges::updates;cache.plane=cockpit::chosen;
   cache.pixels=artPixels;cache.hands=ndials;cache.attitude=horizonDrawn;cache.labels=wordsDrawn;
   cache.live=true;
  }
#endif
#endif
  return n;
 }
#endif
 return 0;
}

// Last switch and gallery previews are outside the DOS mount. Record the
// current frame in RAM, then do all file I/O after emulation has finished.
static std::vector<uint32_t> comparison;
static void rememberFrame(){
 if(fw!=320||fh!=200||scaled.size()!=1024000)return;
 comparison.assign(pixels.begin(),pixels.end());
 comparison.insert(comparison.end(),scaled.begin(),scaled.end());
}
static bool savePair(const char* filename){
 if(comparison.empty())return false;
 std::ofstream f(filename,std::ios::binary|std::ios::trunc);
 f.write(reinterpret_cast<const char*>(comparison.data()),comparison.size()*4);
 f.close();return bool(f);
}
// Offsets correspond to the seven hash-verified files in Disks.txt. Pictures
// have a 16 byte header, a little-endian size, then a 4K ring of LZSS data.
static int gallery(int which){
 std::vector<uint8_t> idx;
 if(!cockpit::plate(which,pixels,idx))return 2;
 cockpit::gallery=true;cockpit::chosen=which-1;
 if(which>0){
  const auto& pan=cockpit::all[which-1];
  for(int i=0;i<64000;++i)if(!pan.solid[i]){
   const int y=i/320;
   pixels[i]=cockpit::blend(0x2e6a99,0xc1def0,std::min(252,2*y));
  }
 }
 fw=320;fh=200;renderHD();rememberFrame();return savePair("../Gallery.bin")?0:5;
}

static void bitmap(const std::string& name,uint32_t* data,int x,int y){
 auto s=SDL_CreateRGBSurfaceWithFormatFrom(data,x,y,32,x*4,SDL_PIXELFORMAT_XRGB8888);
 if(s){SDL_SaveBMP(s,name.c_str());SDL_FreeSurface(s);}
}
#include "adlib.h"
int main(int argc,char** argv){
 auto flag=[&](const char* name){for(int i=1;i<argc;i++)if(!strcmp(name,argv[i]))return true;return false;};
 auto arg=[&](const char* name,int fallback){for(int i=1;i+1<argc;i++)if(!strcmp(name,argv[i]))return atoi(argv[i+1]);return fallback;};
 if(flag("--audio-list")){soundbank::catalog();return 0;}
 if(argc==7&&!std::strcmp(argv[1],"--preview")){
  // Previews are output only in a launcher-created temporary folder.
  const std::string file=argv[6];
  if(file.compare(0,8,"Preview_")||file.size()<48||file.size()>150||
     file.find_first_not_of("0123456789abcdef",8)!=40||file.compare(40,1,"/")||
     file.find_first_not_of("0123456789",41)!=file.size()-4||file.substr(file.size()-4)!=".wav")return 3;
  if(!std::strcmp(argv[2],"retail")){
   for(auto& speech:soundbank::gus::speech)if(!std::strcmp(argv[3],speech.stem))
    return soundbank::preview("retail",argv[3],0,false,argv[6]);
   return audition::preview(argv[3],std::clamp(std::atoi(argv[4]),0,100),std::atoi(argv[5])!=0,argv[6]);
  }
  return soundbank::preview(argv[2],argv[3],std::clamp(std::atoi(argv[4]),0,100),std::atoi(argv[5])!=0,argv[6]);
 }
 style=std::clamp(arg("--style",2),1,4);
#ifdef WORLD3
 apron::enabled=(flag("--hangar")||flag("--tour"))&&!flag("--classic")&&style==4;
 apron::preview=flag("--tour");
 cue::targets=!flag("--no-labels");
 const bool skipQuiz=flag("--skip-quiz");
 fragments::traceTrails=flag("--trace");
 fragments::guns::trace=flag("--trace");
 vc::samPass=flag("--sam-pass");
 world::ruins::enabled=style==4&&!flag("--classic")&&flag("--destruction");
 world::ruins::trace=flag("--trace");
 vc::sunGlare=!flag("--no-sun-glare");
 scenery::enabled=!flag("--plain-scenery");
 vc::periodGrid=flag("--reference-grid");
 traffic::groundshade::enhanced=!flag("--period-shadows");
 if(skipQuiz){quiz::session.phase=quiz::Boot;quiz::session.hangar=apron::enabled;}
 apron::hasXR=flag("--xr")&&!flag("--verify");
 visor::wantXR(apron::hasXR);
 touch::flightMouse=flag("--mouse");
 int rate=std::clamp(arg("--hz",120),60,120);
 headset::requestHz(rate==120||rate==90?rate:0);
 pilot::longRange=apron::enabled||!flag("--short-range");pilot::stereo=flag("--stereo");
#endif
 if(!flag("--devices")&&!flag("--monitor"))cockpit::init(arg("--gallery",-1),style);
 if(flag("--gallery"))return gallery(arg("--gallery",0));
 bool monitor=flag("--monitor"),list=flag("--devices");
 test=flag("--verify");detailed=test&&flag("--parity");usingStick=flag("--stick")||monitor;
 enhanced=!flag("--classic");geometry=flag("--geometry")||apron::enabled;
 int pace=test?arg("--pace-from",0):0;
 bool liveTest=pace>0;
 if(test){if(!liveTest)SDL_setenv("SDL_VIDEODRIVER","dummy",1);SDL_setenv("SDL_AUDIODRIVER","dummy",1);}
 SDL_SetMainReady();
 SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
 if(SDL_Init(SDL_INIT_TIMER|((monitor||list)?0:SDL_INIT_VIDEO))!=0)return error("Video initialisation failed.");
 if(usingStick||list){
  if(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)!=0)return error("The controller service could not start.");
  if(list){std::printf("%s",controls::list().c_str());fflush(stdout);SDL_Quit();return 0;}
  controls::open(true,arg("--device",-1),flag("--assist"),arg("--zone",0),flag("--invert"));
  if(monitor){
   SDL_Event e;
   while(true){
    while(SDL_PollEvent(&e))controls::event(e);
    controls::poll(true);
    if(std::printf("%d %d %d %d %d %d %d\n",int(controls::connected()),controls::axis(0),controls::axis(1),int(controls::button(0)),int(controls::button(1)),controls::rawAxis(0),controls::rawAxis(1))<0||fflush(stdout))break;
    SDL_Delay(33);
   }
   controls::close();SDL_Quit();return 0;
  }
  if(!test&&!controls::connected())return error("Connect your controller or choose Keyboard in Flight Deck.");
 }
#ifdef WORLD3
 auto option=[&](const char* key)->const char*{for(int i=1;i+1<argc;++i)if(!strcmp(argv[i],key))return argv[i+1];return nullptr;};
 if(flag("--formation")&&(!apron::enabled||!option("--formation")||
    !formation::flight::begin(option("--formation"),option("--formation-ip"),arg("--formation-port",47547),
     std::getenv("FLIGHT_DECK_ROOM"),test&&flag("--trace"))))
    return error("Formation flight could not start. Check the local address, UDP port and room code.");
#endif
 int width=std::clamp(arg("--width",1024),640,3840);
 SDL_Rect area{};
 if(!test&&SDL_GetDisplayUsableBounds(0,&area)==0)width=std::min({width,area.w-30,(area.h-60)*4/3});
 int height=width*3/4;
 auto win=SDL_CreateWindow("Air Combat  |  Flight Deck",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,width,height,SDL_WINDOW_RESIZABLE|(test?SDL_WINDOW_HIDDEN:0));
 if(!win)return error("The flight window could not open.");
 if(!test&&flag("--full"))SDL_SetWindowFullscreen(win,SDL_WINDOW_FULLSCREEN_DESKTOP);
 flightWindow=win;
 // Keep both texture sizes resident. Changing presentation never resets
 // the renderer, the audio queue or the emulator.
 struct Surface { SDL_Texture* texture=nullptr; int x=0,y=0; } surfaces[2];
 cwd=std::filesystem::current_path().u8string();
 std::string conf=cwd+"\\AIR.conf";
 if(!std::filesystem::is_regular_file("AIR.conf"))return error("Start Air Combat through Flight Deck.");
 retro_set_environment(env);retro_set_video_refresh(video);retro_set_audio_sample(sample);retro_set_audio_sample_batch(audio);
 retro_set_input_poll(poll);retro_set_input_state(state);retro_init();
 retro_game_info file={conf.c_str(),nullptr,0,nullptr};
 if(!retro_load_game(&file)||!key){retro_deinit();return error("DOSBox could not load AIR.conf.");}
#ifdef VECTOR_PASS
 if(geometry){
  vectorReset();
#ifdef NEW_SKIN
  liveryStart(flag("--livery"));
#endif
  retro_yclip_set(vectorObserve);
 }
#ifdef NEW_GROUND
 terrainStart();
#ifdef WORLD3
 pilot::start(flag("--livery"));
#endif
#endif
#ifdef NEW_GAUGES
 gaugeStart();
#endif
#endif
 // The original joystick probe tries the second DOS port first. Mirror the
 // selected stick to both ports so an idle emulated port cannot win.
 if(usingStick){retro_set_controller_port_device(0,517);retro_set_controller_port_device(1,517);controls::keys([](int k,bool d){sendKey(k,d,true);});}
 retro_system_av_info av{};retro_get_system_av_info(&av);
 soundbank::init(int(av.timing.sample_rate),flag("--native-audio"),flag("--mix-trace"),test&&flag("--record-pcm"),arg("--speech",100),arg("--effects",85),flag("--gus-audio"),!flag("--no-chuck"));
 double fps=av.timing.fps>20?av.timing.fps:70.086;
 if((!test||liveTest)&&!flag("--compat")){
  SDL_SysWMinfo info{};SDL_VERSION(&info.version);
  if(SDL_GetWindowWMInfo(win,&info)&&info.subsystem==SDL_SYSWM_WINDOWS)
   nativeScreen=visor::openWindow(info.info.win.window,rate,liveTest&&flag("--compare-pixels"));
 }
 auto renderer=nativeScreen?nullptr:SDL_CreateRenderer(win,-1,test?SDL_RENDERER_SOFTWARE:0);
 if(!renderer&&!nativeScreen)return error("No compatible display driver.");
 if(renderer)SDL_RenderSetLogicalSize(renderer,1024,768);
 if(nativeScreen)visor::prepareFlat();
 if(apron::enabled)apron::initRoom();
 if(!test||liveTest)if(auto f=std::fopen("../Flight timing.log","w")){
  std::fprintf(f,"Flight Deck 7.6.0 | %s | target %d Hz | %s\n",nativeScreen?"Direct3D 11":"SDL compatibility",rate,liveTest?"hidden replay and dummy audio":"live");std::fclose(f);
 }
 if((!test||liveTest)&&SDL_InitSubSystem(SDL_INIT_AUDIO)==0){
  SDL_AudioSpec a{};a.freq=(int)av.timing.sample_rate;a.format=AUDIO_S16SYS;a.channels=2;a.samples=512;a.callback=playback::Output::feed;a.userdata=&playback::stream;
  if(a.freq>0)sound=SDL_OpenAudioDevice(nullptr,0,&a,nullptr,0);
  if(sound){
   playback::stream.configure(a.freq,a.samples);
   if(!test)SDL_PauseAudioDevice(sound,0);
  }
 }
 int limit=arg("--verify",700),snap=arg("--shots",0),startCapture=arg("--from-frame",0);
 const bool reel=liveTest&&flag("--reel"); // Hidden-window QA only.
 const bool sharedClock=formation::flight::online();
 unsigned reserve=0;
 std::multimap<int,std::pair<int,int>> script;
 std::ofstream log;
 if(test){
  std::ifstream f("keys.txt");int frame,k,down;
  while(f>>frame>>k>>down)script.emplace(frame,std::make_pair(k,down));
  log.open("flight.csv");log<<"frame,width,height,vga,mode,faces,audio,observed,style,panel,fields,dials,artPixels,attitude,labels,view3,land3,air3"<<(detailed?",pcm,nonzero,ram":"")<<"\n";
 }
 double frequency=double(SDL_GetPerformanceFrequency()),next=SDL_GetPerformanceCounter();
 const bool keepReadings=flag("--record");
 int frame=0,faces=0;
 emitAudio=!liveTest;

 auto& queue=playback::stream;
#ifdef WORLD3
 // The optional test path consumes only recorded head movements in the private test profile.
 std::map<int,visor::Pose> path;
 std::multimap<int,SDL_Event> clicks;
 bool trace=flag("--trace")&&test;
 std::ofstream readings;
 if(trace){
  readings.open("pilot.csv");
  readings<<"frame,view,plane,roll,pitch,throttle,rudder,flaps,gear,brake,hit,hover,camera,buffered,missiles,smoke,bullets,player,terrain,menu,selected,station,labels,holes,pipper,targetInfo,windows,marks,fullCamera,slot\n";
 }
 if(test){
  std::ifstream gestures("pointer.txt");int at,event,x,y,dx,dy;
  while(gestures>>at>>event>>x>>y>>dx>>dy){
   SDL_Event e{};
   if(event==9){e.type=SDL_MOUSEWHEEL;e.wheel.y=dy;}
   else if(!event){e.type=SDL_MOUSEMOTION;e.motion.x=x;e.motion.y=y;e.motion.xrel=dx;e.motion.yrel=dy;}
   else {e.type=event>0?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;e.button.button=std::abs(event);e.button.x=x;e.button.y=y;}
   clicks.emplace(at,e);
  }
 }
 if(test){
  std::ifstream file("views.txt");int at;float x,y,h,v,z;
  while(file>>at>>x>>y>>h>>v>>z)
   path[at]={x*.01745329252f,y*.01745329252f,h,v,z};
 }
#endif
 while(!stop&&(!test||frame<limit)){
  events();controls::poll(focus);if(stop)break;
  ++frame;
  if(liveTest&&frame==pace){
   next=SDL_GetPerformanceCounter();emitAudio=true;
   if(sound)SDL_PauseAudioDevice(sound,0);
  }
  const bool paced=!test||(liveTest&&frame>=pace);
  if(sound&&paced&&queue.full()){
   auto wait=SDL_GetTicks();
   while(queue.full()&&SDL_GetAudioDeviceStatus(sound)==SDL_AUDIO_PLAYING&&SDL_GetTicks()-wait<40)SDL_Delay(2);
  }
  if(test){
   auto range=script.equal_range(frame);
   for(auto i=range.first;i!=range.second;i++){
    auto [k,down]=i->second;
#ifdef WORLD3
    if((k==RETROK_c||(formation::flight::enabled()&&(k==RETROK_3||k==RETROK_LEFT||k==RETROK_RIGHT||k==RETROK_RETURN))||k==RETROK_2||k==RETROK_4||k==RETROK_5)&&apron::inRoom&&apron::enabled){
     SDL_Event e{};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.sym=k==RETROK_LEFT?SDLK_LEFT:k==RETROK_RIGHT?SDLK_RIGHT:k==RETROK_RETURN?SDLK_RETURN:k==RETROK_c?SDLK_c:SDLK_0+k-RETROK_0;SDL_PushEvent(&e);events();
    }else
#endif
    if(k==RETROK_ESCAPE||k==RETROK_TAB||k==RETROK_PERIOD||k==RETROK_KP_PERIOD||(k>=RETROK_F1&&k<=RETROK_F12)){
     SDL_Event e{};e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.sym=k==RETROK_ESCAPE?SDLK_ESCAPE:k==RETROK_TAB?SDLK_TAB:k==RETROK_PERIOD?SDLK_PERIOD:k==RETROK_KP_PERIOD?SDLK_KP_PERIOD:SDLK_F1+(k-RETROK_F1);
     SDL_PushEvent(&e);events();
    }else sendKey(k,down!=0);
   }
  }
#ifdef WORLD3
  apron::wheelStep();
  pilot::clockFrame=frame;
  if(pauseRequest){
   if(apron::enabled&&(pilot::active||pilot::exterior)&&!pilot::passenger&&!impact::crashed())
    pilot::pauseAt=frame;
   pauseRequest=false;
  }
  pilot::cameraStep();
  cue::sync(frame,!bailout::live()&&!campaign::active&&apron::enabled&&focus&&(pilot::active||pilot::exterior)&&!pilot::passenger&&!impact::crashed());
  if(test){
   auto clicksNow=clicks.equal_range(frame);
   for(auto i=clicksNow.first;i!=clicksNow.second;++i)if(!apron::event(i->second))pilot::event(i->second);
  }
  touch::update(!bailout::live()&&(pilot::active||pilot::exterior)&&!impact::crashed()&&!pilot::passenger&&style==4&&enhanced&&focus,pilot::snap,pilot::exterior);
  if(!pilot::active&&pilot::haveFlags&&pilot::valid()){
   auto &p=touch::actual;
   p.flaps+=std::clamp(float(pilot::lastFlaps)-p.flaps,-.037f,.037f);
  }
  touch::inputs();
  if(formation::flight::duel){
   auto hand=headset::hands().hand[1];
   bool fire=duelTap||physical.count(RETROK_SPACE)||mapped.count(RETROK_SPACE)||virtualKeys.count(RETROK_SPACE)||
             (usingStick&&controls::button(0))||(touch::flightMouse&&mouse[2])||(hand.tracked&&hand.trigger);
   formation::flight::match::inputs(fire&&(focus||test)&&!apron::inRoom&&!pilot::passenger&&!world::movie);
   duelTap=false;
  }
  if(test&&path.count(frame))pilot::pose=path[frame];
#endif
  soundbank::frame=frame;
#ifdef WORLD3
  int physicalMouse[3]={mouse[0],mouse[1],mouse[2]};
  apron::pick::direct.poll(mouse);
  if(trace&&apron::enabled){
   static std::ofstream report("buttons.csv");
   if(report.tellp()==0)report<<"frame,menu,dx,dy,down,navKey,mx,my,buttons\n";
   static std::string prior;
   std::string values=apron::inRoom?"Hangar":briefing::state;
   values+=','+std::to_string(mouse[0])+','+std::to_string(mouse[1])+','+std::to_string(mouse[2])+','+std::to_string(apron::heldKey)+','+std::to_string(briefing::mouseX)+','+std::to_string(briefing::mouseY)+",\"";
   if(!apron::inRoom)for(auto &q:briefing::choices)values+=std::to_string(q.x+q.w/2)+"/"+std::to_string(q.y+q.h/2)+(q.on?"*":"-")+q.text+" | ";
   values+='"';
   if(values!=prior||mouse[2]){report<<frame<<','<<values<<'\n';prior=values;}
  }
#endif
  retro_run();
#ifdef WORLD3
  std::copy_n(physicalMouse,3,mouse);
  campaign::tick();
  formation::flight::idle(frame);
  // DOS closes an auto-save at the end of a sortie. Check again on
  // return to the hangar, including exits with no recorder dialogue.
  {
   static bool wasFlying=false,wasRoom=false;
   const bool air=impact::recent();
   if((wasFlying&&!air)||(!wasRoom&&apron::inRoom))rack::cargo::check();
   wasFlying=air;wasRoom=apron::inRoom;
  }
  if(trace&&!traffic::scene().shadows.empty()){
   static std::ofstream masks("shadows.csv");
   if(masks.tellp()==0)masks<<"frame,slot,tile,x,y,z,width,cos,sin,cameraHeight\n";
   auto& a=traffic::scene();
   for(auto& v:a.shadows)masks<<frame<<','<<(v.id&65535)<<','<<v.tile<<','<<v.at.x<<','<<v.at.y<<','<<v.at.z<<','<<v.width<<','<<v.cosine<<','<<v.sine<<','<<a.height<<'\n';
  }
  if(trace&&bailout::flight.handle){
   static std::ofstream chute("descent.csv");
   if(chute.tellp()==0)chute<<"frame,step,open,ft,view,live,blackout,crash\n";
   auto& p=bailout::flight;
   chute<<frame<<','<<p.step<<','<<p.open<<','<<world::scene().height/.3048f<<','<<touch::viewKey<<','<<bailout::live()<<','<<impact::state.blackout<<','<<impact::crashed()<<'\n';
  }
  if(trace&&world::scene().valid){
   static std::ofstream samLog("sam-effects.csv");
   if(samLog.tellp()==0)samLog<<"frame,enabled,tick,sites,launches,site,rail,age_s,east_m,height_m,north_m,trail_faces,game_missiles,burst_s\n";
   const auto& s=traffic::samfx::state;
   const auto& r=s.rounds[0];int ribbons=0;
   for(auto& face:traffic::scene().faces)if(face.texture==37)++ribbons;
   samLog<<frame<<','<<vc::samPass<<','<<s.tick<<','<<world::batteries.size()<<','<<s.launches<<','
         <<(s.count?r.site:0)<<','<<(s.count?r.rail:-1)<<','<<(s.count?(s.tick-r.tick)/256.f:0)<<','
         <<r.at.x<<','<<r.at.y<<','<<r.at.z<<','<<ribbons<<','<<traffic::counts().missiles<<','<<(s.count?r.burstAt():0)<<'\n';
  }
  if(trace&&rack::state.model>=4){
   static std::ofstream launches("rails.csv");
   if(launches.tellp()==0)launches<<"frame,time,model,seat,AIM9,AIM7,K13,count,object,kind,rail,airborne,run,blend,x,y,z\n";
   auto& a=rack::state;
   launches<<frame<<','<<a.tick<<','<<a.model<<','<<a.seat;
   for(auto& b:a.bank)launches<<','<<b.visible();
   launches<<','<<a.serial<<','<<a.latest.handle<<','<<a.latest.kind<<','<<a.latest.slot<<','<<a.airborne<<','<<a.distance<<','<<a.blend<<','<<a.shown.x<<','<<a.shown.y<<','<<a.shown.z<<'\n';
  }
  if(test&&flag("--trace")&&cue::live.stores.active()&&(pilot::active||pilot::exterior)){
   static std::ofstream storeLog("stores.csv");
   if(storeLog.tellp()==0)storeLog<<"frame,model,selected,unlimited,bank1,n1,bank2,n2,bank3,n3,original,hud\n";
   auto& spare=cue::live.stores;
   storeLog<<frame<<','<<cue::live.slot<<','<<spare.bank+1<<','<<spare.unlimited;
   for(auto& w:spare.ammo)storeLog<<','<<w.label<<','<<w.left;
   std::string message;for(auto& w:cue::live.rows)if(w.ip==0xc022)message=w.text;
   storeLog<<','<<message<<','<<(message.empty()?message:spare.hud(message))<<'\n';
  }
  if(test&&flag("--trace")&&campaign::active){
   static std::ofstream report("campaign.csv");
   if(auto m=campaign::data()){
    if(report.tellp()==0)report<<"frame,theatre,scenario,input,invincible,ammo,aim,landing,blackout,info,windows,helpUsed,result,mark,aces,saveError,ignored\n";
    unsigned id=m[0xee2e]+256u*m[0xee2f];
    report<<frame<<','<<int(m[0x2a0e])<<','<<id<<','<<int(m[0xe45c]);
    for(int j:campaign::flags)report<<','<<int(m[j]);
    report<<','<<int(m[0xe46e])<<','<<int(m[0xbc31])<<','<<(id<50?int(m[campaign::journal+id]):-1)<<','<<campaign::completed()<<','<<campaign::saveError<<','<<campaign::ignored<<'\n';
   }
  }
#endif
#ifdef NEW_GAUGES
  if(keepReadings)replay::sample(frame);
#endif
  if(stop)break;
#ifdef WORLD3
  auto& startup=quiz::session;
  if(skipQuiz){
   startup.tick(frame);
   if(trace&&frame<=1100){
    static std::ofstream bootCheck("startup.csv");
    if(bootCheck.tellp()==0)bootCheck<<"frame,phase,covered,advance,key\n";
    bootCheck<<frame<<','<<int(startup.phase)<<','<<startup.cover()<<','<<startup.advance<<','<<startup.key<<'\n';
   }
   if(startup.phase==quiz::Failed){
    if(!test)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Flight Deck","Startup could not read the aircraft question. Check the imported game files or enable Show startup quiz.",nullptr);
    displayError=true;break;
   }
  }
  bool inHangar=apron::enabled&&apron::update(pixels.data(),frame);
  if(apron::enabled){
   using Page=apron::projector::Page;
   static Page prior=Page::Off;
   static std::string name;
   const Page page=apron::projector::page;
   if(page==Page::Load&&fw==320&&fh==200){
    name.clear();
    for(const auto& r:briefing::read(pixels.data(),false,false))
     if(r.y==57&&r.x>=110&&r.x<210&&r.ink==briefing::jade)name+=r.text;
    for(char& c:name)if(c>='a'&&c<='z')c-=32;
   }
   if(prior==Page::Load&&page==Page::Deck)rack::cargo::load(name);
   if(prior==Page::Save&&page!=prior)rack::cargo::check();
   prior=page;
  }
  if(startup.phase==quiz::MenuLoad&&(inHangar||
     (!apron::enabled&&fw==320&&fh==200&&apron::detect(pixels.data())))){
   startup.phase=quiz::Done;startup.entered=frame;
  }
  bool answering=startup.cover();
  pilot::checkPause(apron::enabled&&!inHangar&&fw==320&&fh==200&&!world::movie&&!impact::crashed());
  pilot::passenger=apron::returning&&world::movie&&fw==320&&fh==200&&film::detect(pixels.data())==film::Forward;
#endif
  // While the seat is active, prioritise publishing scene samples even
  // under audio pressure. The display thread can use the previous dials.
  bool recover=paced&&sound&&!grab&&queue.deferPicture(frame);
#ifdef WORLD3
  if(recover&&nativeScreen&&(pilot::active||pilot::exterior)&&style==4&&enhanced)recover=false;
#endif
  if(recover)++queue.skipped;
  if(!recover){
  assistance::mask=0;
  nfields=ndials=artPixels=horizonDrawn=wordsDrawn=0;cockpit::chosen=-1;
#ifdef WORLD3
  cue::hitCount=cue::labelCount=0;cue::hasRing=false;
  pilot::exterior=false;pilot::shown=pilot::landFaces=pilot::airFaces=0;
  pilot::active=false;
#endif
  if(fw&&fh){
   int mul=(enhanced&&fw<=800&&fh<=600)?4:1;
   bool showing=false;
#ifdef WORLD3
   if(apron::enabled&&!grab){
    const bool vga=fw==320&&fh==200;
    faces=0;
    if(!inHangar&&vga&&(impact::crashed()||(!briefing::isMap(pixels.data())&&(pilot::valid()||impact::state.blackout>0)))){
     faces=renderHD();
    }
    if(!pilot::shown){
     scaled.resize(1280*800);
     apron::presentation(vga&&!answering?pixels.data():nullptr,scaled.data(),nativeScreen,inHangar,frame);
     if(answering)apron::bootTitle=true;
     pilot::shown=3;showing=true;pilot::releaseLook();touch::cancel();
    }else apron::bootTitle=false;
   }else
#endif
   faces=mul==4?renderHD():0;
   if(answering&&!apron::enabled){
    if(mul==4)std::fill(scaled.begin(),scaled.end(),0);
    else {scaled.assign(1280*800,0);showing=true;}
   }
   if(grab){
    if(fw==320&&fh==200){
     if(mul!=4)renderHD();
     rememberFrame();
    }
    grab=false;
   }
   const int imageW=showing?1280:fw*mul,imageH=showing?800:fh*mul;
   uint32_t* data=(showing||mul==4)?scaled.data():pixels.data();
#ifdef WORLD3
   if(!showing&&!pilot::exterior&&(!pilot::active||!enhanced)){
    pilot::releaseLook();touch::cancel();visor::flat(data,fw*mul,fh*mul);
   }
#endif
   if(nativeScreen){
    if(!visor::windowOK()){displayError=true;break;}
    visor::present(data,imageW,imageH,showing||((pilot::active||pilot::exterior)&&enhanced&&!pilot::stereo),
      reel&&frame>=pace&&frame>=startCapture?-1:
      liveTest&&frame>=pace&&snap>0&&frame>=startCapture&&frame%snap==0?frame:0);
   }else{
   auto &surface=surfaces[mul==4];
   auto &texture=surface.texture;
   w=imageW;h=imageH;
   if(surface.x!=w||surface.y!=h){
    if(texture)SDL_DestroyTexture(texture);
    surface.x=w;surface.y=h;
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STREAMING,w,h);
    if(!texture){displayError=true;break;}
    SDL_SetTextureScaleMode(texture,mul==4?SDL_ScaleModeLinear:SDL_ScaleModeNearest);
   }
   if(SDL_UpdateTexture(texture,nullptr,data,w*4)!=0){displayError=true;break;}
   if(!test||(snap>0&&frame>=startCapture&&frame%snap==0)){
    SDL_RenderClear(renderer);
    if(SDL_RenderCopy(renderer,texture,nullptr,nullptr)!=0){displayError=true;break;}
    if(test&&flag("--output")){
     // Inspect the actual aspect-corrected renderer output before presenting.
     std::vector<uint32_t> display(width*height);
     if(SDL_RenderReadPixels(renderer,nullptr,SDL_PIXELFORMAT_XRGB8888,display.data(),width*4))return 2;
     bitmap("display"+std::to_string(frame)+".bmp",display.data(),width,height);
    }
    SDL_RenderPresent(renderer);
    if(test&&!flag("--display-only")){
     bitmap("vga"+std::to_string(frame)+".bmp",pixels.data(),fw,fh);
     bitmap("view"+std::to_string(frame)+".bmp",data,w,h);
    }
   }
   }
  }
  }
#ifdef WORLD3
  {
   static int lastPlane=0;
   if(pilot::active&&cockpit::chosen>=0)lastPlane=cockpit::chosen;
   auto& a=touch::actual;
   auto p=airgauges::pilotState();
   const auto& counts=traffic::counts();
   bool flying=!bailout::live()&&(pilot::active||pilot::exterior)&&!pilot::passenger&&(impact::state.blackout==0||impact::state.peripheral>0);
   if(soundbank::active||soundbank::wingman)soundbank::sync(campaign::data(true),static_cast<const uint8_t*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)));
   soundbank::update(flying?lastPlane:-1,p.valid?p.throttle:a.throttle,p.valid?p.gear:a.gear>.5f,
                     p.valid?p.flaps:a.flaps>.5f,counts.bullets,counts.missiles,impact::crashed());
  }
#endif
  if(test){
   if(trace){
    auto& p=touch::actual;
    static std::ofstream sys("systems.csv");
    if(sys.tellp()==0)sys<<"frame,sun,detail,simple,blend,blasts,grid,shadows,black,red,periphery,remote,matched,unknown,records,loaded,view,time,zoom,height,brake,film,tracks,flares,chaff,canopy,pilots,filmMask,passenger,clouds,wingLoss\n";
    const auto& a=traffic::scene();const auto& w=world::scene();auto& j=impact::state;
    sys<<frame<<','<<a.sun<<','<<w.detail<<','<<a.simple<<','<<w.blendHorizon<<','<<a.blasts<<','<<w.referenceGrid<<','<<a.shadows.size()<<','<<j.blackout<<','<<j.redout<<','<<j.peripheral<<','<<rack::cargo::others<<','<<rack::cargo::matches<<','<<rack::cargo::unknown<<','<<rack::cargo::live.size()<<','<<rack::cargo::review.size()<<','<<int(apron::mode)<<','<<apron::projector::elapsed<<','<<apron::projector::zoom<<','<<w.height<<','<<traffic::surface::speedBrake.amount<<','<<world::movie<<','<<a.tracks.size()<<','<<traffic::counts().flares<<','<<traffic::counts().chaff<<','<<traffic::counts().canopies<<','<<traffic::counts().jumpers<<','<<rack::playbackFlags<<','<<pilot::passenger<<','<<w.cloudSwitch<<','<<traffic::separation.lost<<'\n';
    readings<<frame<<','<<pilot::shown<<','<<cockpitId()<<','<<p.roll<<','<<p.pitch<<','<<p.throttle<<','<<p.rudder<<','<<p.flaps<<','<<p.gear<<','<<p.brake<<','<<int(touch::grips[2].hold.action)<<','<<touch::hover<<','<<touch::viewKey<<','<<queue.buffered()<<','<<traffic::counts().missiles<<','<<traffic::counts().smoke<<','<<traffic::counts().bullets<<','<<int(traffic::counts().player)<<','<<world::scene().terrainRevision<<','<<int(inHangar)<<','<<apron::picked<<','<<apron::hover<<','<<cue::labelCount<<','<<cue::hitCount<<','<<int(cue::hasRing)<<','<<cue::info<<','<<assistance::mask<<','<<cue::live.marks.size()<<','<<world::fullCamera<<','<<impact::state.slot<<'\n';
   }
   uint32_t hash=0x811c9dc5u;
   for(auto c:pixels)hash=(hash^c)*16777619u;
   log<<frame<<','<<fw<<','<<fh<<','<<hash<<','<<(enhanced?1:0)<<','<<faces<<','<<batches
#ifdef VECTOR_PASS
    <<','<<airvector::produced
#else
    <<','<<0
#endif
    <<','<<style<<','<<cockpitId()<<','<<nfields<<','<<ndials<<','<<artPixels<<','<<horizonDrawn<<','<<wordsDrawn;
#ifdef WORLD3
   log<<','<<pilot::shown<<','<<pilot::landFaces<<','<<pilot::airFaces;
#else
   log<<",0,0,0";
#endif
   if(detailed){
    uint32_t ram=0x811c9dc5u;
    const auto ptr=(const uint8_t*)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
    if(ptr&&retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)>=0xa0000)
      for(unsigned n=0x10000;n<0xa0000;n++)ram=(ram^ptr[n])*16777619u;
    log<<','<<pcm<<','<<nonzero<<','<<ram;
   }
   log<<'\n';
  }
  if(dirty||frame%35==1){
   retro_get_system_av_info(&av);if(av.timing.fps>=30&&av.timing.fps<150)fps=av.timing.fps;
   char title[220];std::snprintf(title,sizeof(title),"Air Combat   |   %s   |   F12 original   |   F11 style   |   %s",enhanced?viewName():"Original VGA",captured?"Ctrl+F10 releases mouse":pilot::active&&!touch::flightMouse?"F6 controls":"Click to capture mouse");
#ifdef WORLD3
   std::string info=std::string(title)+"   |   "+visor::state();
   if(apron::enabled)info=apron::inRoom?"Air Combat   |   Flight Deck   |   Enter selects   |   Esc returns":"Air Combat   |   Flight Deck   |   Ctrl+F10 releases mouse";
   if(apron::enabled){
    info+="   |   ";info+=visor::state();
    if(campaign::active)info+=campaign::saveError?"   |   Campaign could not save":"   |   Historic campaign   |   Help restricted";
    else if(bailout::live())info+="   |   F5 canopy   F6 harness";
    else if(pilot::active||pilot::exterior)info+=cue::targets?"   |   F11 labels on":"   |   F11 labels off";
   }
   if(apron::cinema||pilot::passenger)info+="   |   Tab  Film / passenger";
   else if(pilot::active&&enhanced)info+="   |   Right-drag look   Home centre";
   if((touch::hover>=0||aidboard::hovering())&&(pilot::active||pilot::exterior))info=std::string(touch::label())+"   |   "+info;
   if(formation::flight::enabled())info=std::string(formation::flight::label())+"   |   "+info;
   SDL_SetWindowTitle(win,info.c_str());
#else
   SDL_SetWindowTitle(win,title);
#endif
   dirty=false;
  }
  if(paced){
   next+=(frequency/fps)*(sound?queue.clockScale():1.);double dt=(next-SDL_GetPerformanceCounter())/frequency;
   if(sound&&sharedClock&&queue.ready.load()){
    // Two game instances can miss several callback periods together. Keep
    // the normal prefill and grow the recovery margin only after a low.
    // No mixer samples are discarded. Neither the DOS cycles nor the
    // presenter rate follow a packet arrival.
    const auto depth=queue.buffered();
    if(depth<queue.period*3)
     reserve=std::min(3*queue.period,reserve+queue.period);
    const auto target=queue.prime+reserve;
    if(dt>0&&depth<target){
     const double seconds=double(target-depth)/queue.rate;
     const double advance=std::min({dt,.006,seconds*.36});
     next-=frequency*advance;dt-=advance;
    }
   }else if(sound&&queue.behind()&&dt>0){
    double advance=std::min(dt,queue.buffered()<queue.prime*2/3?.006:.002);next-=frequency*advance;dt-=advance;
   }
   if(dt>.001)SDL_Delay(Uint32(dt*1000));
   if(dt < -.15)next=SDL_GetPerformanceCounter()-frequency*(sound?.045:0.);

  }
 }
#ifdef WORLD3
 formation::flight::finish();
 soundbank::close();
 touch::cancel();touch::cursor(false);if(touch::pointer)SDL_FreeCursor(touch::pointer);
 if(sound){SDL_PauseAudioDevice(sound,1);SDL_CloseAudioDevice(sound);sound=0;}
 if(!test||liveTest)if(auto f=std::fopen("../Flight timing.log","a")){
  if(formation::flight::enabled())std::fprintf(f,"Formation scenes %u, peak remote aircraft %u\n",formation::flight::scenes,formation::flight::peak);
  queue.report(f);std::fprintf(f,"XR %s\n",headset::diagnostics());std::fclose(f);
 }
 visor::shutdown();
#endif
 if(usingStick)controls::close();
 release();
#ifdef WORLD3
 if(rack::cargo::ready)rack::cargo::check();
#endif
 retro_unload_game();retro_deinit();
#ifdef NEW_GAUGES
 if(keepReadings)replay::save();
#endif
 if(!comparison.empty())savePair("../Comparison.bin");
 if(sound)SDL_CloseAudioDevice(sound);
 for(auto &s:surfaces)if(s.texture)SDL_DestroyTexture(s.texture);
 if(renderer)SDL_DestroyRenderer(renderer);SDL_DestroyWindow(win);SDL_Quit();
 return displayError||(test&&(!batches||!fw||!fh))?2:0;
}
