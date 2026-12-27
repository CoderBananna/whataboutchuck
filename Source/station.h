// The activity menu stays live underneath the hangar. Select its highlighted
// row through mouse or keyboard input, without changing menu memory.
#pragma once
#include "apron.h"
#include "studio.h"
namespace apron{
static bool enabled=false,inRoom=false,preview=false,hasXR=false,started=false,cinema=false;
static bool setupRoom=false,bootTitle=false;
static bool testFlight=false;
static bool& launching=studio_detail::pending;
static int launchAge=0,specWait=0,specLast=-1,specSteady=0;
static int strip=-1;
static film::Mode mode=film::None;
static bool projecting(){return cinema||setupRoom;}
static bool disableRoom=false,returning=false,holding=false,inspecting=false;
static int picked=0,target=-1,delay=0,hover=-1,index=0,stage=0,age=0,confirm=0,keyTime=0,heldKey=0,selected=-1;
static int readyAt=0,attempt=0,notice=0,waitingSeat=0;
static int heat=-1,atlasRevision=0;
static visor::Pose cam;static float orbit=.56f,distance=11.6f,tilt=.306f;
static double boot=0,sceneStart=0,clock=0;
static std::vector<C> art,portrait;
// Preserve the eight existing numbered shortcuts. C is a second route
// through the historic menu, with its own campaign ledger.
static constexpr int order[]={0,8,1,2,3,4,5,6,7};
static int position(int n){for(int i=0;i<9;i++)if(order[i]==n)return i;return 0;}
static int campaignNotice=0;
static constexpr float left=-2.203f,top=2.60f,depth=2.70f,bw=1.36f,bh=2.12f;
static double now(){using namespace std::chrono;return duration<double>(steady_clock::now().time_since_epoch()).count();}
static bool detect(const C* p){
 auto c=[&](int x,int y){return p[y*320+x]&0xffffff;};
 // Panel trim, portrait background, dark horizontal dividers and
 // paired desktop rails persist while the game fades up.
 int n=0;
 for(int i:{14,39,66,122,135}){
  n+=c(i,49)==0xffffba;n+=c(i,55)==0;n+=c(i,57)==0xffffff;n+=c(i,167)==0x494949;
 }
 if(n<15||c(310,0)!=0)return false;
 // Conflict Selection has the same trim but three deeper buttons.
 int rails=0;for(int x:{20,73,121})for(int y:{89,107,125,143,161})rails+=c(x,y)==0;
 if(rails<9)return false;
 for(int i=0;i<5;i++){
  int yes=0;
  for(int x:{15,16,17,136,137,138})yes+=c(x,82+18*i)==0xaadbd3;
  if(yes>=2){picked=i;return true;}
 }
 picked=-1;return true;
}
static void pulse(unsigned k){
 if(heldKey)sendKey(heldKey,false,true);
 heldKey=k;keyTime=4;sendKey(k,true,true);
}
static void stopKey(){if(heldKey)sendKey(heldKey,false,true);heldKey=keyTime=0;}
#include "missionpick.h"
namespace projector { static void cancel();static void releaseDrag(); }
static void clear(){
 projector::cancel();
 pick::cancel();
 if(inRoom)headset::enableHands(false);
 inRoom=false;hover=-1;holding=false;target=-1;delay=0;stage=0;testFlight=launching=false;stopKey();
}
static void initRoom(){
 init();if(portrait.empty())readPanelImage("Hangar","title",portrait,1280,800);
}
static void atlas(){
 int state=(strip+2)*10000000+int(setupRoom)*1000000+(hover+2)*100000+(target+2)*10000+index*1000+int(holding)*100+stage*10+int(cinema);
 if(notice)state+=200000000;
 if(heat==state)return;
 heat=state;++atlasRevision;
 BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=1280;
 b.bmiHeader.biHeight=-800;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
 void *address=nullptr;
 HDC dc=CreateCompatibleDC(nullptr);auto dib=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&address,nullptr,0);
 if(!dc||!dib||!address){if(dib)DeleteObject(dib);if(dc)DeleteDC(dc);art.assign(1280*800,0x1b2933);return;}
 auto old=SelectObject(dc,dib);SetBkMode(dc,TRANSPARENT);
 auto col=[](C c){return RGB(c>>16,(c>>8)&255,c&255);};
 auto rect=[&](int x,int y,int w,int h,C c){
  RECT q={x,y,x+w,y+h};auto brush=CreateSolidBrush(col(c));FillRect(dc,&q,brush);DeleteObject(brush);
 };
 auto text=[&](int x,int y,int h,const wchar_t* s,C colour,int weight=600,bool mono=false){
  auto f=CreateFontW(-h,0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,
      ANTIALIASED_QUALITY,DEFAULT_PITCH,mono?L"Consolas":L"Segoe UI");
  auto prev=SelectObject(dc,f);SetTextColor(dc,col(colour));TextOutW(dc,x,y,s,int(std::wcslen(s)));SelectObject(dc,prev);DeleteObject(f);
 };
 rect(0,0,1280,800,0x10202b);rect(0,0,534,8,0xffb34c);
 text(32,27,27,L"FLIGHT DECK   /   HANGAR 47",0xffba5a,700,true);
 text(32,70,25,L"CHUCK YEAGER’S",0x9dd6cd,700,true);
 text(29,93,62,L"AIR COMBAT",0xf7f1dc,900);
 const wchar_t* rows[]={L"Historic missions",L"Create mission",formation::flight::duel?L"Mustang duel":formation::flight::enabled()?L"Formation flight":L"Test flight",L"Last mission",holding?L"Load projector":L"Review film",L"Inspect aircraft",L"Title screen",L"Exit",L"Historic campaign"};
 for(int row=0;row<9;row++){
  int i=order[row],y=178+60*row;bool on=i==(hover>=0?hover:target);
  rect(22,y,490,54,on?0xf0b14c:i==8?0x164953:0x213747);if(on||i==8)rect(22,y,7,54,on?0xffde85:0x78e0ce);
  wchar_t n[6]={L'0',wchar_t('1'+i),0};
  text(39,y+12,25,i==8?L" C":n,on?0x4e3722:0x91bfc7,600,true);
  text(101,y+6,30,rows[i],on?0x132232:0xf2f4ed,700);
  if(i==8){wchar_t score[18];swprintf(score,18,L"%02d/50",campaign::completed());text(423,y+14,23,score,on?0x132232:0x91e9d7,700,true);}
 }
 if(campaign::invalid||campaign::saveError||campaignNotice)
  text(27,741,21,campaign::invalid?L"CHECK CAMPAIGN FILE   HIST47.DAT":campaign::saveError?L"CAMPAIGN SAVE FAILED   CHECK DISK":L"CAMPAIGN UNAVAILABLE",0xffb96d,700,true);
 else if(hover==8){
  text(28,726,21,campaign::recovered?L"BACKUP FOUND    /   RESUME":campaign::completed()==50?L"ALL 50 ACE MARKS EARNED":L"ACE MARKS     /     AUTO SAVE",0xffc374,700,true);
  text(28,754,20,L"Scoring aids switch off for this flight",0xb8dad6,600);
 }else text(32,743,23,notice?L"NO LAST MISSION AVAILABLE":holding?L"REEL IN HAND    /    CLICK LENS":L"ESC  EXIT       HOME  CENTRE",0xaacacb,600,true);
 rect(576,0,700,120,0xf0c671);text(608,9,82,L"HANGAR    47",0x272b2a,900);
 const wchar_t* labels[]={L"01   HISTORIC MISSIONS",L"02   CREATE MISSION",holding?L"05   LOAD PROJECTOR":L"05   PICK UP REEL"};
 for(int i=0;i<3;i++){
  rect(576,134+i*93,520,82,0x172128);rect(578,134+i*93,7,82,0xffbe71);
  text(608,149+i*93,36,labels[i],0xffe6b8,700,true);
 }
 rect(575,710,700,90,0x0e202b);
 const wchar_t* buttons[]={L"LEFT",L"UP",L"DOWN",L"RIGHT",L"ESC",L"ENTER",cinema?L"SEAT":L"SPACE"};
 for(int i=0;i<7;i++){
  int x=575+100*i;rect(x+2,715,96,79,i==strip?0xeeb34e:0x233443);
  text(x+50-int(std::wcslen(buttons[i]))*8,740,27,buttons[i],i==strip?0x10202b:0xffd99f,700,true);
 }
 GdiFlush();art.assign((C*)address,(C*)address+1280*800);
 SelectObject(dc,old);DeleteObject(dib);DeleteDC(dc);
}
static bool arrows[2]{},down[2]{},worldMouse=false,orbiting=false;
static V pointOnScreen(float x,float y){
 return unit({(x-160)/178.f,(100-y)/148.33f,1});
}
static V rayCamera(V p){
 return turn({p.x,p.y*cosf(cam.pitch)+p.z*sinf(cam.pitch),p.z*cosf(cam.pitch)-p.y*sinf(cam.pitch)},cam.yaw);
}
static int aim(V o,V d,float* depthHit=nullptr){
 if(stage==1)return 9;
 if(stage==2)return studioHit(o,d,testFlight,depthHit);
 if(d.z<.01f)return -1;
 auto hit=add(o,mul(d,(depth-o.z)/d.z));
 float x=(hit.x-left)/bw,y=(top-hit.y)/bh;
 if(x>=0&&x<=1&&y>=0&&y<=1){
  int row=int((y*800-178)/60);
  if(depthHit)*depthHit=(depth-o.z)/d.z;
  return y*800>=178&&row>=0&&row<9?order[row]:-1;
 }
 float best=1e5;int which=-1;
 auto test=[&](V c,float radius,int id){
  auto a=sub(c,o);float t=dot(a,d);
  if(t<=0||t>=best||dot(a,a)-t*t>=radius*radius)return;
  best=t;which=id;
 };
 test({-.12f,.86f,1.82f},.4f,0);test({.83f,.91f,1.8f},.4f,1);
 test({1.69f,1.23f,2.39f},.44f,4);test({1.33f,1.14f,2.16f},.18f,4);
 test({3.2f,2,11.7f},2.15f,2);
 if(depthHit&&which>=0)*depthHit=best;
 return which;
}
static void studioHome(){
 orbit=.56f;tilt=.306f;distance=index==4?16.2f:index==5?13.2f:11.6f;
}
static void choose(int item){
 if(item<0)return;
 if(item==9&&!launching){
  stage=0;sceneStart=clock;holding=orbiting=testFlight=false;hover=-1;return;
 }
 if(target!=-1||launching)return;
 if(campaign::active&&item!=8)campaign::leave(campaign::data());
 if(stage==2){
  if(item==7||item==8){
   if(formation::flight::duel&&testFlight)return;
   const int n=testFlight?6:studio_detail::studies;index=(index+(item==7?n-1:1))%n;studioHome();
  }else if(item==10&&testFlight){
   // Keep the selected model on the stage until the cockpit replaces it.
   formation::flight::select(true);
   target=2;delay=confirm=launchAge=specWait=specSteady=0;specLast=-1;
   launching=true;orbiting=false;hover=10;
  }
  return;
 }
 if(item==2||item==5){
  stage=2;testFlight=item==2;index=0;studioHome();holding=orbiting=false;hover=-1;return;
 }
 if(item==6){stage=1;sceneStart=clock;holding=false;hover=-1;return;}
 if(item==7){SDL_Event quit{};quit.type=SDL_QUIT;SDL_PushEvent(&quit);return;}
 if(item==8){
  if(!campaign::begin()){campaignNotice=160;heat=-1;return;}
  heat=-1;holding=false;target=0;hover=8;delay=confirm=0;return;
 }
 if(item==4&&!holding){holding=true;hover=4;return;}
 holding=false;target=item;delay=0;confirm=0;
}
static void swapSeat(){
 projector::releaseDrag();
 if(returning){cinema=true;returning=false;strip=-1;return;}
 if(!cinema||mode==film::None)return;
 waitingSeat=22;if(mode!=film::Forward)pulse(RETROK_F1);
 pilot::centre();cinema=false;returning=true;strip=-1;
}
static int button(V o,V d){
 if(d.z<=.01f)return -1;
 auto p=add(o,mul(d,(1.685f-o.z)/d.z));
 if(p.y>-.835f||p.y< -1.106f||std::abs(p.x)>=1.2f)return -1;
 return int((p.x+1.2f)*(7.f/2.4f));
}
static void push(int which){
 if(which==4&&setupRoom&&!cinema&&!inRoom&&briefing::finishPage){pulse(RETROK_RETURN);return;}
 if(which==6&&cinema){swapSeat();return;}
 static unsigned keys[]={RETROK_LEFT,RETROK_UP,RETROK_DOWN,RETROK_RIGHT,RETROK_ESCAPE,RETROK_RETURN,RETROK_SPACE};
 if(which>=0&&which<7)pulse(keys[which]);
}
#include "projector.h"
static int wheelQueue=0,wheelWait=0;
static unsigned wheelKey=0;
static bool onChart(){
 return enhanced&&focus&&briefing::map()&&briefing::nav::view.active&&!inRoom&&!projecting();
}
static bool extraScale(bool zoomIn){
 using namespace briefing::nav;
 if(!onChart())return false;
 if(zoomIn&&view.zoom>=32){browse.extra=std::min(2,browse.extra+1);return true;}
 if(!zoomIn&&browse.extra){--browse.extra;return true;}
 return false;
}
static void wheelStep(){
 if(!onChart()){wheelQueue=wheelWait=0;briefing::nav::browse.dragging=false;}
 if(wheelWait>0)--wheelWait;
 if(wheelKey&&wheelWait<5){sendKey(wheelKey,false,false,true);wheelKey=0;}
 if(!wheelQueue||wheelWait)return;
 bool plus=wheelQueue>0;
 wheelQueue+=plus?-1:1;wheelWait=11;
 if(!extraScale(plus)){
  wheelKey=plus?RETROK_EQUALS:RETROK_MINUS;
  sendKey(wheelKey,true,false,true);
 }
}
static bool event(const SDL_Event& e){
 if(!enabled)return false;
 auto sym=(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP)?e.key.keysym.sym:SDLK_UNKNOWN;
 if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
  projector::cancel();pick::direct.abort();pick::cancel();stopKey();holding=false;orbiting=false;if(!launching)target=-1;hover=-1;
  if(inRoom||projecting())headset::enableHands(false);
  return false;
 }
 if(!inRoom&&focus&&projector::event(e))return true;
 if(onChart()){
  using namespace briefing::nav;
  if(sym==SDLK_HOME){if(e.type==SDL_KEYDOWN)browse={};return true;}
  if(e.type==SDL_MOUSEWHEEL){
   int n=e.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-e.wheel.y:e.wheel.y;
   wheelQueue=std::clamp(wheelQueue+n,-6,6);return true;
  }
  if((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.button==SDL_BUTTON_LEFT){
   browse.dragging=e.type==SDL_MOUSEBUTTONDOWN;return true;
  }
  if(e.type==SDL_MOUSEMOTION&&browse.dragging){
   int w=1024,h=768;if(flightWindow)SDL_GetWindowSize(flightWindow,&w,&h);
   float f=std::max(.001f,std::min(w/320.f,h/240.f));
   browse.pan(e.motion.xrel/f,e.motion.yrel/(1.2f*f));return true;
  }
 }
 if(focus&&!inRoom&&enhanced&&!cinema){
  if(formation::flight::armed&&sym==SDLK_n&&(e.key.keysym.mod&KMOD_ALT)){
   if(e.type==SDL_KEYDOWN&&!e.key.repeat)formation::flight::display=!formation::flight::display;
   return true;
  }
  bool menu=briefing::state=="Flight menu";
  if((sym==SDLK_g||sym==SDLK_j)&&(e.key.keysym.mod&KMOD_ALT)&&(menu||pilot::active||pilot::exterior)){
   if(e.type==SDL_KEYDOWN&&!e.key.repeat){
    bool& option=sym==SDLK_j?vc::samPass:vc::sunGlare;
    option=!option;dirty=true;
   }
   return true;
  }

 }
 if(!inRoom&&focus&&setupRoom&&!cinema&&briefing::finishPage&&sym==SDLK_ESCAPE){
  if(e.type==SDL_KEYDOWN&&!e.key.repeat)push(4);
  return true;
 }
 if(bootTitle&&!inRoom&&focus&&enhanced&&style==4&&!briefing::quiz()&&
    (e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)){
  if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT)pulse(RETROK_SPACE);
  return true;
 }
 if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
  bool pressed=e.type==SDL_KEYDOWN&&!e.key.repeat;
  if(sym==SDLK_PERIOD||sym==SDLK_KP_PERIOD){
   int i=pick::period();
   if(i>=0){if(pressed)pick::choose(i);return true;}
  }
  if(pressed){pick::cancel();briefing::parkPointer=false;}
  if((cinema||returning)&&!inRoom&&sym==SDLK_TAB){if(pressed)swapSeat();return true;}
  if(!inRoom||!focus||e.key.keysym.mod&(KMOD_ALT|KMOD_CTRL))return false;
  if(sym==SDLK_F11||sym==SDLK_F12)return false;
  if(sym==SDLK_HOME){if(pressed){visor::centreXR();studioHome();}return true;}
  if(sym==SDLK_ESCAPE){
   if(pressed){if(stage||holding)choose(9);else hover=7;}
   return true;
  }
  if(stage==1){if(pressed)choose(9);return true;}
  if(stage==2){
   if(pressed){
    if(sym==SDLK_LEFT)choose(7);if(sym==SDLK_RIGHT)choose(8);
    if(sym==SDLK_RETURN||sym==SDLK_SPACE)choose(testFlight?10:9);
   }return true;
  }
  if(sym>=SDLK_1&&sym<=SDLK_8){if(pressed)choose(sym-SDLK_1);return true;}
  if(sym==SDLK_c||sym==SDLK_9){if(pressed)choose(8);return true;}
  if(sym==SDLK_x){if(pressed)choose(6);return true;}
  if(sym==SDLK_UP||sym==SDLK_DOWN||sym==SDLK_RETURN||sym==SDLK_SPACE){
   if(pressed){
    if(sym==SDLK_UP||sym==SDLK_DOWN)hover=order[(position(hover)+(sym==SDLK_DOWN?1:8))%9];
    else choose(hover<0?0:hover);
   }return true;
  }
 }
 if((!inRoom&&!projecting())||!focus)return false;
 if(e.type==SDL_MOUSEWHEEL){if(launching)return true;distance=std::clamp(distance-e.wheel.y*.83f,5.8f,21.f);return true;}
 if(e.type!=SDL_MOUSEMOTION&&e.type!=SDL_MOUSEBUTTONDOWN&&e.type!=SDL_MOUSEBUTTONUP)return false;
 bool move=e.type==SDL_MOUSEMOTION;
 int w=1024,h=768;if(nativeScreen&&flightWindow)SDL_GetWindowSize(flightWindow,&w,&h);
 float factor=std::max(.001f,std::min(w/320.f,h/240.f));
 float x=160+((move?e.motion.x:e.button.x)-w*.5f)/factor;
 float y=100+((move?e.motion.y:e.button.y)-h*.5f)/(1.2f*factor);
 V ray=pointOnScreen(x,y);
 if(!inRoom){
  strip=button({},ray);
  pick::hover=strip<0?pick::hit({},ray):-1;
  if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
   if(pick::hover>=0)pick::choose(pick::hover);
   else if(strip>=0){pick::cancel();push(strip);}
  }
  return true;
 }
 if(stage==2){
  if(launching)return true;
  if(move&&orbiting){orbit+=e.motion.xrel*.008f;tilt=std::clamp(tilt+e.motion.yrel*.005f,-.045f,.64f);}
  hover=aim({},ray);
 }else hover=aim({cam.x,cam.y,cam.z},rayCamera(ray));
 if(!move&&e.button.button==SDL_BUTTON_LEFT){
  if(e.type==SDL_MOUSEBUTTONDOWN){
   if(stage==2&&hover<0)orbiting=true;
   else choose(hover);
  }else orbiting=false;
 }
 return true;
}
// Read only the dark ink in four independent strips of the DOS nameplate.
// The order includes all 14 cards. A cursor over one strip is harmless.
static int specification(const C* p){
 static constexpr C marks[][4]={
  {0xbf1ddbdbu,0x918b7edeu,0x2b7ab4fbu,0x1b1c43cfu},
  {0x8d6c79b6u,0xab1694eeu,0xdf544802u,0x00000000u},
  {0x2c596decu,0x80add4b7u,0x45a5e96du,0x96909510u},
  {0x2c596decu,0x80add4b7u,0x7104323au,0x00000000u},
  {0x2c596decu,0x80add4b7u,0x8250f3fcu,0xe56c1b86u},
  {0x2c596decu,0x80add4b7u,0xe62d84a7u,0x90ac0ecbu},
  {0xc823a832u,0xdba5e0f9u,0x00000000u,0x00000000u},
  {0xbf1ddbdbu,0x4ecf5dbau,0x556931fau,0x6a2f40a3u},
  {0x45e95bffu,0x7512aa8fu,0x0fcfc7e9u,0xfd32c8f2u},
  {0x45e95bffu,0x7512aa8fu,0xffaa2409u,0x79a11189u},
  {0x85858447u,0x69cc1c13u,0xe003cf49u,0xc26d9890u},
  {0xf5d6813du,0xb401ae72u,0x72014addu,0x70221ddbu},
  {0x45e95bffu,0x7512aa8fu,0xeecd8075u,0x9b73fd28u},
  {0xf5d6813du,0xd26c3130u,0xf6da53f9u,0x00000000u}};
 C stripInk[4]{};
 for(int y=38;y<=44;y++)for(int x=13;x<209;x++){
  C& v=stripInk[(x-13)/49];v=v*33u+((p[y*320+x]&0xffffff)==0x555555);
 }
 int match=-1;
 for(int i=0;i<14;i++){
  int score=0;for(int j=0;j<4;j++)score+=stripInk[j]==marks[i][j];
  if(score==4)return i;
  if(score==3)match=match==-1?i:-2;
 }
 return match>=0?match:-1;
}
static void syncTest(const C* raw){
 constexpr int slot[]={0,1,7,8,10,12};
 int card=specification(raw);
 if(specLast!=card){specSteady=0;specLast=card;}
 if(specWait>0)--specWait;
 if(card<0||++specSteady<5||specWait>0||heldKey)return;
 int steps=(slot[index]-card+14)%14;
 if(!steps){pulse(RETROK_RETURN);specWait=120;}
 else{pulse(steps<=7?RETROK_RIGHT:RETROK_LEFT);specWait=30;}
}
// The brightest cyan pixels on the two arrowheads identify the current row.
// Wait for the game to acknowledge a move before sending the next one.
static bool update(const C* raw,int frame){
 if(!enabled)return false;
 if(heldKey&&--keyTime<=0)stopKey();
 if(!enhanced||style!=4||fw!=320||fh!=200){
  projector::releaseDrag();
  if(inRoom)clear();
  if(projecting()||returning)headset::enableHands(false);
  cinema=returning=setupRoom=false;return false;
 }
 bool mainMenu=detect(raw);
 if(campaign::active&&!mainMenu)campaign::leaving=true;
 if(mainMenu&&campaign::active&&campaign::leaving){campaign::leave(campaign::data());heat=-1;}
 if(launching){
  bool flying=!mainMenu&&cockpit::identify(cockpit::align(raw))>=0;
  if(flying||(focus&&++launchAge>840)){
   clear();setupRoom=!flying&&!mainMenu;cinema=returning=false;
   if(flying)return false;
  }else if(!mainMenu){
   if(focus)syncTest(raw);
   return true;
  }
 }
 if(!mainMenu){
  if(inRoom)clear();
  if(picked<0||++age>38)disableRoom=false;
  mode=film::detect(raw);
  projector::update(raw,frame);
  if(returning){
   if(mode==film::Forward)waitingSeat=0;
   else if(--waitingSeat<=0){cinema=true;returning=false;}
  }
  if(mode!=film::None&&!returning){cinema=true;setupRoom=false;}
  if(!world::movie&&(projecting()||returning||(hasXR&&started))){
   bool flightView=(impact::state.blackout>0&&impact::recent())||(!briefing::isMap(raw)&&(cockpit::identify(cockpit::align(raw))>=0||lettering::exterior(raw)));
   if(flightView){
    if(projecting()||returning)headset::enableHands(false);
    cinema=setupRoom=returning=false;
   }else if(hasXR&&started&&!cinema&&!returning)setupRoom=true;
  }
  if(hasXR&&focus&&(projecting()||returning||bootTitle)){
   headset::enableHands(true);
   auto hands=headset::hands();
   for(int i=0;i<2;i++){
    auto &h=hands.hand[i];
    if(!h.tracked){
     if(projector::drag.owner==i)projector::releaseDrag();
     down[i]=false;arrows[i]=false;continue;
    }
    bool held=h.trigger||h.grip;
    if(!held)arrows[i]=true;
    bool pressed=arrows[i]&&held&&!down[i];
    if(projector::handMotion(i,h,pressed)){
     if(pressed&&projector::drag.owner==i)headset::haptic(i);
     down[i]=held;continue;
    }
    int b=button(h.origin,h.direction);
    int j=b<0?projector::hit(h.origin,h.direction):-1;
    if(j>=0)projector::hover=j;
    int selection=b<0&&j<0?pick::hit(h.origin,h.direction):-1;
    if(selection>=0)pick::hover=selection;
    if(b>=0)strip=b;
    if(pressed){
     if(bootTitle&&!briefing::quiz())pulse(RETROK_SPACE);
     else if(returning&&h.grip)swapSeat();
     else if(j>=0)projector::choose(j);
     else if(selection>=0)pick::choose(selection);
     else if(!returning&&b>=0){pick::cancel();push(b);}
     headset::haptic(i);
    }
    down[i]=held;
   }
  }
  return false;
 }
 if(pick::pending.active)pick::cancel();
 if(disableRoom)return false;
 clock=test?frame/70.086:now();
 age=0;
 if(!inRoom){
  campaign::initialise(campaign::data(true));heat=-1;
  if(captured)release();
  projector::cancel();initRoom();readyAt=frame+(started?12:118);notice=attempt=0;inRoom=true;cinema=returning=setupRoom=false;strip=-1;hover=0;target=-1;delay=0;
  stage=0;sceneStart=clock;
  formation::flight::select(false);
  if(!started&&formation::flight::enabled())choose(2);
  started=true;
 }
 if(stage==1&&clock-sceneStart>12){stage=0;hover=0;}
 if(hasXR&&focus){
  headset::enableHands(true);
  auto hands=headset::hands();
  for(int i=0;i<2;i++){
   auto &h=hands.hand[i];
   if(!h.tracked){down[i]=false;arrows[i]=false;continue;}
   bool held=h.trigger||h.grip;
   if(!held)arrows[i]=true;
   int pick=stage==2?aim(h.origin,h.direction):aim(add({cam.x,cam.y,cam.z},rayCamera(h.origin)),rayCamera(h.direction));
   if(pick>=0)hover=pick;
   if(pick>=0&&arrows[i]&&held&&!down[i]){choose(pick);headset::haptic(i);}
   down[i]=held;
  }
 }
 if(notice)--notice;
 if(campaignNotice&&!--campaignNotice)heat=-1;
 if(attempt&&--attempt==0&&picked==0){notice=160;setupRoom=false;}
 if(focus&&target>=0&&frame>=readyAt&&--delay<=0){
  if(target==1){
   int x,y;briefing::locatePointer(raw,x,y);
   if(pick::direct.aim(frame,{12,93,129,14,false,"Create mission"},x,y)){
    target=-1;hover=-1;setupRoom=true;cinema=false;
   }else if(++confirm>80){target=-1;hover=-1;pick::direct.abort();}
  }
  else if(confirm++>16){if(campaign::active)campaign::leave(campaign::data());target=-1;hover=-1;if(launching){launching=false;stage=0;testFlight=false;}}
  else if(picked==target){pulse(RETROK_RETURN);attempt=target==3?34:0;cinema=target==4;setupRoom=!launching&&!cinema;target=-1;hover=launching?10:-1;}
  else{pulse(picked<0||picked>target?RETROK_UP:RETROK_DOWN);delay=25;}
 }
 return true;
}
}

