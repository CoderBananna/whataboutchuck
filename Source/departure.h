// Flight Deck title, operations board, studio and projection screen.
#pragma once
namespace apron {
static V local(V v,const visor::Pose& b){
 V a=turn({v.x,v.y*cosf(b.pitch)+v.z*sinf(b.pitch),v.z*cosf(b.pitch)-v.y*sinf(b.pitch)},b.yaw);
 a.x+=b.x;a.y+=b.y;a.z+=b.z;a.u=v.u;a.v=v.v;return a;
}
static void carry(size_t first,const visor::Pose& base){
 for(size_t i=first;i<live.size();i++)for(auto& p:live[i].points)p=local(p,base);
}
static void signs(float x,float y,float z,float w,float h,int l,int t,int r,int b){
 auto k=live.size();decal(x,y,z,w,h,l,t,r,b);carry(k,cam);
}
static int set=0;
static float fade=0;
static bool card=false;
// Render the world through the recorded projection, without passing the
// DOS movie picture on to either the monitor or the headset.
static void filmGate(C* out){
 if(!world::movie||!world::scene().valid||!film::active(mode))return;
 static std::vector<C> reel(1280*800);
 static std::vector<vc::Face> empty;
 visor::Frame f{&world::scene(),&traffic::scene(),&empty,nullptr,nullptr,
                pilot::skin.empty()?nullptr:pilot::skin.data(),0,false,false,false};
 if(!visor::display(f,{},reel.data()))return;
 for(int y=film::top*4;y<=(film::bottom*4+3);++y){
  int i=y*1280+film::left*4;std::copy_n(reel.data()+i,film::width*4,out+i);
 }
}
static void scene(){
 dst=&live;live.clear();set=0;fade=0;float t=float(clock-sceneStart);
 if(!inRoom&&card){
  set=3;cam={0,0,0,1.68f,-12};
  float w=pick::width(),h=w*.75f,y=1.68f+pick::top();
  box({0,y-.5f*h,-9.45f},w+.16f,h+.16f,.15f,0x101517);
  decal(-.5f*w,y,cam.z+pick::depth,w,h,0,0,1280,800,2);
  signs(-1.2f,-.835f,1.685f,2.4f,.271f,577,710,1270,799);
 }else if(!inRoom||stage==1){
  set=2;cam={0,0,0,1.68f,0};float w=hasXR?3.55f:4.424f;
  decal(-w*.5f,1.68f+w*.375f,2.46f,w,w*.75f,0,0,1280,800,2);
 }else if(stage==2){
  set=4;heat=-1;
  studio(live,cam,art,atlasRevision,index,orbit,tilt,distance,testFlight,hover,hasXR);
 }else{
  cam={0,-.091f,0,1.68f,0};
  box({left+bw*.5f,top-bh*.5f,depth+.029f},bw+.043f,bh+.05f,.046f,0x111b20);
  decal(left,top,depth,bw,bh,0,0,534,800);
  if(holding){
   V pos={1.53f,1.49f,2.435f};
   if(hasXR)for(auto& h:headset::hands().hand)if(h.tracked){pos=local(add(h.origin,mul(h.direction,.28f)),cam);break;}
   reel(pos,.157f,t*1.5f);
  }
  else reel({1.332f,1.126f,2.171f},.143f,0);
  if(holding||hover==4)signs(.59f,-.294f,1.12f,.39f,.061f,579,320,1095,402);
  for(int i=0;i<64;i++){
   float f=i*4.913f;
   V p={4.4f+4.8f*sinf(f+t*.071f),1.86f+1.97f*sinf(f*5+t*.157f),4.1f+1.7f*cosf(f*3+t*.069f)};
   polygon({p,add(p,{.008f,0,0}),add(p,{0,.008f,0})},0xffebbe,0,91);
  }
  if(hover>=0&&hover<=4){
   int s=hover==4?2:hover;
   if(hover<2||hover==4)box({-.12f+.95f*s,.832f,1.44f},.726f,.014f,.025f,0xffc362);
  }
 }
 if(set!=2&&set!=4){
  // Sleeves follow the breeze that stirs the dust in the door.
  V p={-4.8f,5.7f,53};
  tube({p.x,0,p.z},p,.06f,0x7f7467);
  for(int i=0;i<8;i++){
   float gust=sinf(t*3.6f-i*.55f);
   V q=add(p,{.268f+.044f*sinf(t*.91f),-.051f+.055f*gust,.122f*sinf(t*1.4f+i*.11f)});
   tube(p,q,.27f-i*.021f,i%2?0xe2c98c:0xbe4223,10,.249f-i*.021f);p=q;
  }
 }
 if(hasXR&&set!=2){
  auto hands=headset::hands();
  for(auto& h:hands.hand)if(h.tracked){
   auto p=local(h.origin,cam),d=rayCamera(h.direction);
   float depthHit=2;int selectedRay=!inRoom?button(h.origin,h.direction):stage==2?aim(h.origin,h.direction,&depthHit):aim(p,d,&depthHit);
   if(!inRoom&&selectedRay<0)selectedRay=projector::hit(h.origin,h.direction,&depthHit);
   if(!inRoom&&selectedRay<0)selectedRay=pick::hit(h.origin,h.direction,&depthHit);
   polygon({p,add(p,mul(d,std::clamp(depthHit,.24f,4.f)))},selectedRay>=0?0xffb843:0x8ee2ec);
  }
 }
}
static bool render(uint32_t* dst,bool defer){
 if(!(inRoom&&stage==2))atlas();
 scene();
 return visor::hangar(hall,live,art,portrait,atlasRevision,cam,set,fade,dst,defer);
}
static void presentation(const C* raw,C* out,bool defer,bool room,int tick){
 static std::vector<C> last;
 static int lastAt=-200;
 clock=test?tick/70.086:now();
 card=bootTitle=false;
 if(room){lastAt=-200;}
 else if(raw&&projector::draw(raw,out)){card=true;last.assign(out,out+1280*800);lastAt=tick;}
 else if(raw&&briefing::draw(raw,out)&&!briefing::logo()){
  card=true;
  if(briefing::map()&&!hasXR){lastAt=-200;visor::flat(out,1280,800);return;}
  if(film::screen(raw))filmGate(out);
  last.assign(out,out+1280*800);lastAt=tick;
  pick::step(tick);pick::highlight(out);
 }else if(started&&!last.empty()&&tick-lastAt<55){
  pick::cancel();
  std::copy(last.begin(),last.end(),out);card=true;
 }
 if(!room&&card&&!cinema)setupRoom=true;
 if(!room&&!card){
  bootTitle=!started;
  // A black transition after flight must never reveal the VGA back buffer.
  if(started){
   std::fill_n(out,1280*800,0u);visor::flat(out,1280,800);return;
  }
 }
 if(!render(out,defer)){
  if(!card){
   if(!started&&portrait.size()==1280*800)std::copy(portrait.begin(),portrait.end(),out);
   else std::fill_n(out,1280*800,0u);
  }
  visor::flat(out,1280,800);
 }
}
}
