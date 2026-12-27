// Visible stores for the English DOS release. Read-only, GPL-2.0-or-later.
#pragma once
#include "ordnance.h"
#include <filesystem>
#include <fstream>
#include <map>
#include "flighttext.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
namespace rack {
using V=vc::Point;
using Faces=std::vector<vc::Face>;
using ordnance::Sidewinder;
using ordnance::Sparrow;
using ordnance::Atoll;
constexpr float unit=.3048f/256;
constexpr int launchIP=0x1cfd;
inline unsigned word(const uint8_t* p){return p[0]+256u*p[1];}
inline int32_t i32(const uint8_t* p){int32_t a;std::memcpy(&a,p,4);return a;}
inline V minus(V p,V q){return {p.x-q.x,p.y-q.y,p.z-q.z};}
inline V add(V p,V q,float k=1){return {p.x+k*q.x,p.y+k*q.y,p.z+k*q.z};}
inline V mix(V a,V b,float k){return add(a,minus(b,a),k);}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V relative(const uint8_t* p,const uint8_t* o){
 auto axis=[&](int k){return float(int64_t(i32(p+k))-i32(o+k))*unit;};
 return {axis(6),axis(10),axis(14)};
}
struct Attitude {
 V right,up,forward;
 explicit Attitude(const uint8_t* p){
  constexpr float step=3.14159265359f/1440;
  float y=step*int16_t(word(p+18)),t=step*int16_t(word(p+20)),r=step*int16_t(word(p+22));
  float c=std::cos(y),s=std::sin(y),ct=std::cos(t),st=std::sin(t),cr=std::cos(r),sr=std::sin(r);
  right={c*cr-s*st*sr,-ct*sr,s*cr+c*st*sr};
  up={c*sr+s*st*cr,ct*cr,s*sr-c*st*cr};
  forward={-s*ct,st,c*ct};
 }
 V orient(V p)const{return add(add(add({},right,p.x),up,p.y),forward,p.z);}
};
// Stations alternate port and starboard. The second pair are the
// inboard rails (or the rear fuselage wells on the Phantom).
struct Station {V centre;float drop;};
inline Station mount(int kind,int slot,bool seat){
 const float side=(slot&1)?1.f:-1.f;
 const bool second=slot>=2;
 if(kind==Sidewinder){
  float x=side*(second?2.91f:3.51f);
  if(seat)return {{x,-1.554f,-1.79f},.515f};
  return {{x,-.715f,-1.91f},.51f};
 }
 if(kind==Sparrow){
  if(seat)return {{side*.36f,-1.32f,second?-5.68f:-1.61f},.40f};
  return {{side*.70f,-.505f,second?-4.05f:-.04f},.325f};
 }
 float x=side*(second?1.52f:2.60f);
 if(seat)return {{x,second?-1.248f:-1.274f,second?-1.93f:-3.59f},.390f};
 return {{x,second?-.55f:-.63f,second?1.13f:-.69f},.46f};
}
inline float perMetre(int model){return model==4?84.f/5.85f:47.f/3.58f;}
struct Bank {
 unsigned loaded=0,reserved=0,ready[4]{};
 unsigned visible()const{return loaded&~reserved;}
 void sync(unsigned n,unsigned tick){
  n=std::min(n,4u);
  // Keep the actual gaps after mixed-weapon launches. Reconstruct from
  // quantity only on first sight, resupply or a missed event.
  for(int i=0;i<4;i++)if((reserved&(1u<<i))&&int32_t(tick-ready[i])>=0)reserved&=~(1u<<i);
  auto count=[](unsigned v){int n=0;for(;v;v&=v-1)++n;return unsigned(n);};
  if(count(loaded)!=n){loaded=(15u<<(4-n))&15u;reserved=0;}
 }
 int release(int side,unsigned tick,bool unlimited){
  int at=-1;
  for(int delta:{0,1})for(int j=0;j<2&&at<0;j++){
   int i=2*j+(side^delta);if(visible()&(1u<<i))at=i;
  }
  if(at<0)return -1;
  if(unlimited){reserved|=1u<<at;ready[at]=tick+256;}else loaded&=~(1u<<at);
  return at;
 }
};
struct Shot {
 unsigned handle=0,weapon=0,tick=0,entry=0;
 int kind=-1,slot=-1;
 float z0=0;
 V nozzleOffset{}; // relative to the rendered missile centre, in world metres
};
struct State {
 int model=-1;unsigned own=0,tick=0,segment=0;
 Bank bank[3]{};
 std::array<Shot,30> shots{};
 unsigned serial=0;
 Shot latest{};
 bool seat=false;
 int airborne=0;
 V shown{};
 float distance=0,blend=0;
 unsigned packed()const{
  return unsigned(model+1)<<12|bank[0].visible()|bank[1].visible()<<4|bank[2].visible()<<8;
 }
};
static State state;
#include "filmstores.h"
struct Load {unsigned actor=0; Bank banks[3]{};};
static std::array<Load,64> manifests{};
static unsigned loaded=0;
static Load passengerSeat{};
static unsigned playbackFlags=0;
inline int weapon(unsigned ptr){return ptr==0x1494?Sidewinder:ptr==0x1466?Sparrow:ptr==0x14c2?Atoll:-1;}
inline bool live(const uint8_t* d,unsigned seg){
 unsigned p=word(d+0xc0),model=word(d+0xc31a);
 return seg>0&&seg<=0x9000&&seg==word(d+0xc2)&&p>0&&p<=0xffe8&&(model==4||model==5);
}
static bool inventory(const uint8_t* d,unsigned seg){
 if(!live(d,seg)){state={};return false;}
 unsigned own=word(d+0xc0),tick=unsigned(i32(d+0xf0d2));
 int model=int(word(d+0xc31a));
 if(own!=state.own||model!=state.model||seg!=state.segment||tick-state.tick>2048){
  state={};state.own=own;state.segment=seg;state.model=model;
 }
 state.tick=tick;
 auto list=cue::readStores(d);
 if(!list.active())return false;
 for(int i=0;i<list.number;i++){
  auto& b=list.ammo[i];
  int k=weapon(word(d+0xed24+2*i));
  if(k>=0&&b.left<=4&&b.label==(k==Sidewinder?"AIM9":k==Sparrow?"AIM7":"K-13"))
    state.bank[k].sync(b.left,tick);
 }
 return true;
}
// Save accepted discharges. The DOS projectile model alone is ambiguous
// between a fighter and ground fire. Keep the shooter handle and mesh.
// This observer is independent of ammunition decrement and sound options.
struct Discharge {
 unsigned source=0,tick=0,weapon=0,key=0;
 int bank=-1;
 V direction{};
};
static std::array<Discharge,96> notices{};
static unsigned gunSerial=0;
static void observeBullet(const uint8_t* d,const uint8_t* objects,unsigned h,unsigned w,unsigned src,unsigned entry){
 if(!src||src>0xffd2||!h||h>0xffe8||word(objects+h)!=0x4fc0||w<0x1158||w>0x1438||
    (w-0x1158)%46||word(d+w+16)!=0x4fc0)return;
 const auto shooter=objects+src;
 if(word(shooter+26)!=src)return;
 const bool own=src==word(d+0xc0);
 unsigned type=word(shooter+24);
 int bank=-1;
 if(own){
  if(word(d+0xed1e)!=w)return;
  bank=int(word(d+0xed2a));
 }else{
  if(type<0x1500||type>0x3000||word(d+type)!=word(shooter))return;
  for(int i=0;i<4;i++)if(word(d+type+14+i*2)==w){bank=i;break;}
 }
 if(bank<0||bank>=4)return;
 const unsigned source=(word(shooter)<<16)|src,tick=unsigned(i32(d+0xf0d2));
 unsigned key=(entry<<16)|h;
 for(const auto& n:notices)if(n.source==source&&n.tick==tick&&n.key==key)return;
 auto axis=Attitude(shooter);auto dir=Attitude(objects+h).forward;
 notices[gunSerial++%notices.size()]={source,tick,w,key,bank,
     {dot(dir,axis.right),dot(dir,axis.up),dot(dir,axis.forward)}};
}
// Called at the original allocator after it has assigned the shooter,
// model and launch side, before the optional ammunition decrement.
static void fired(const uint8_t* ram,const uint16_t* r){
 if(!ram||!r||r[1]!=launchIP||r[2]>0x9000||r[2]-r[0]!=0x3b48)return;
 constexpr uint8_t sig[]={0xff,0x75,2,0xb8,0x30,0xc3,0x50,0x9a,0xb4,0x42};
 if(std::memcmp(ram+16u*r[0]+launchIP,sig,sizeof sig))return;
 const uint8_t* d=ram+16u*r[2];
 unsigned seg=word(d+0x94),entry=r[11];
 if(!seg||seg>0x9000||entry<0xb16a||entry>0xb479||(0xb479-entry)%27)return;
 auto rec=d+entry;
 unsigned w=word(rec),h=word(rec+2);
 if(w==r[10]&&r[3]==seg&&r[7]==h&&h&&h<=0xffe8&&word(ram+16u*seg+h)==0x4fc0){
  observeBullet(d,ram+16u*seg,h,w,word(rec+6),entry);
  return;
 }
 if(!live(d,seg))return;
 int k=weapon(w);
 if(k<0||w!=r[10]||word(rec+6)!=word(d+0xc0)||!h||h>0xffe8||
    r[3]!=seg||r[7]!=h||word(ram+16u*seg+h)!=0x74ae||!inventory(d,seg))return;
 int slot=state.bank[k].release(d[0xdf0]==255?0:1,state.tick,d[0xe46c]!=0);
 if(slot<0)return;
 auto obj=ram+16u*seg;
 auto& shot=state.shots[(0xb479-entry)/27];
 shot={h,w,state.tick,entry,k,slot,dot(relative(obj+h,obj+state.own),Attitude(obj+state.own).forward)};
 state.latest=shot;++state.serial;
}
static void refresh(const uint8_t* d,const uint8_t* objects,unsigned seg,bool full,bool lost=false){
 loaded=0;passengerSeat={};playbackFlags=0;cargo::matches=cargo::unknown=cargo::others=0;
 const unsigned tick=unsigned(i32(d+0xf0d2));
 if(full){inventory(d,seg);cargo::begin(tick);}else state={};
 auto accept=[&](unsigned h){
  if(!h||h>0xffd2||loaded==manifests.size())return;
  const auto* q=objects+h;
  unsigned md=word(q);
  const bool pilot=h==word(d+0xc0);
  if(!md||(!pilot&&md!=0x5ab2&&md!=0x8770))return;
  if(full&&pilot){
    unsigned mask=state.model>=0?(state.packed()&4095):0;
    if(state.model>=0||lost)cargo::record(tick,(md<<16)|h,q,mask|0x1000|(lost?0x2000:0));
    return;
  }
  if(pilot&&md!=0x5ab2&&md!=0x8770){
   Bank unused[3]{};
   if(!cargo::live.empty()||!cargo::review.empty())cargo::find(tick,(md<<16)|h,q,unused,true,&playbackFlags);
   return;
  }
  auto& m=manifests[loaded];m={};m.actor=(md<<16)|h;
  if(!full){
    if(cargo::find(tick,m.actor,q,m.banks,pilot,pilot?&playbackFlags:nullptr)){
      if(pilot)passengerSeat=m;
      ++loaded;
    }
    return;
  }
  unsigned type=word(q+24);
  if(type<0x1500||type>0x3000||word(d+type)!=md||word(q+26)!=h)return;
  unsigned mask=0;bool valid=false;
  for(unsigned i=0;i<4;i++){
   int k=weapon(word(d+type+14+2*i));
   if(k<0||q[42+i]>d[type+22+i]||!d[type+22+i])continue;
   // The AI may have eight rounds per kind. Show at most the four
   // modelled stations. Its record gives quantity, not release side.
   m.banks[k].sync(q[42+i],tick);mask|=m.banks[k].visible()<<(4*k);valid=true;
  }
  if(valid){cargo::record(tick,m.actor,q,mask);++loaded;++cargo::others;}
 };
 if(word(d+0xc2)==seg)accept(word(d+0xc0));
 unsigned map=word(d+0xe820);
 if(map&&map<=0xfff2){
  unsigned h=word(d+map+12);
  for(int i=0;h&&h<=0xffe8&&i<2048;i++){
   if((objects[h+2]&1)&&h!=word(d+0xc0))accept(h);
   h=word(objects+h+4);
  }
 }
 if(state.model<0)return;
 state.seat=!(objects[state.own+2]&1);
 for(auto& s:state.shots)if(s.handle){
  auto p=d+s.entry;
  if(word(p)!=s.weapon||word(p+2)!=s.handle||word(p+6)!=state.own||word(objects+s.handle)!=0x74ae)s={};
 }
}
static Shot* lookup(unsigned handle){
 for(auto& s:state.shots)if(s.handle==handle)return &s;
 return nullptr;
}
// 'map' accepts metres in the pilot's airframe, with the origin at the
// eyepoint for the cockpit and at the DOS model centre for an exterior.
template<class Transform> inline void fitBanks(Faces& out,int model,bool seat,bool coarse,const Transform& map,const Bank* banks){
 auto type=[&](int kind){
  for(int i=0;i<4;i++){
   auto m=mount(kind,i,seat);
   auto local=[&](V p){return map(add(m.centre,p));};
   if(kind==Sidewinder&&i<2){
    auto mid=mix(m.centre,mount(kind,i+2,seat).centre,.5f);
    ordnance::pylon(out,[&](V p){return map(add(mid,p));},m.drop,coarse);
   }
   ordnance::rail(out,kind,local,m.drop,coarse,seat);
   if(banks[kind].visible()&(1u<<i))ordnance::missile(out,kind,local,0.f,coarse);
  }
 };
 if(model==4){type(Sidewinder);type(Sparrow);}
 if(model==5)type(Atoll);
}
template<class Transform> inline void fit(Faces& out,int model,bool seat,bool coarse,const Transform& map){
 if(state.model==model)fitBanks(out,model,seat,coarse,map,state.bank);
}
template<class Transform> inline void fitRemote(Faces& out,int model,unsigned actor,bool coarse,const Transform& map){
 if(!actor)return;
 for(unsigned i=0;i<loaded;++i)if(manifests[i].actor==actor){
  fitBanks(out,model,false,coarse,map,manifests[i].banks);break;
 }
}
// One mesh for the active projectile, from its original mount into the
// simulation's normal flight path. The original object remains untouched.
// Account for the different scales of the DOS model and the pilot view.
template<class Camera>
static void flying(vc::Scene& out,Shot& shot,const uint8_t* obj,const Camera& camera,
                   unsigned key){
 const auto* own=obj+state.own;
 const auto* body=obj+shot.handle;
 const bool seat=state.seat;
 const float age=(state.tick-shot.tick)/256.f;
 const auto mountPoint=mount(shot.kind,shot.slot,seat);
 const float scale=seat?1.f:.3048f*perMetre(state.model);
 Attitude jet(own),missile(body);
 V rel=relative(body,own);
 const float run=std::max(0.f,dot(rel,jet.forward)-shot.z0);
 // The DOS launch points are game-scale offsets, up to 48 feet off
 // centre on a Sparrow. Leave the rail before correcting that offset.
 // On a wing rail, keep the weapon parallel until the tail clears
 // the nose. The outer rails can be metres from the DOS spawn point.
 // A second clock bound handles tight turns when projected run stalls.
 auto ease=[](float f){f=std::clamp(f,0.f,1.f);return f*f*(3-2*f);};
 const float clear=shot.kind==Sparrow?3.f:std::max(10.f,scale*(2.f-mountPoint.centre.z));
 float weight=std::max(ease((run-clear)/90.f),ease((age-.52f)/.34f));
 V p=mountPoint.centre;
 if(shot.kind==Sparrow)p.y-=std::min(.76f,age*3.8f);
 V offset=add(jet.orient(p),jet.forward,run/scale);
 V delta=mix(add({},offset,scale),rel,weight);
 auto axis=[&](int k){return float(int64_t(i32(own+6+4*k))-camera.world[k])*unit;};
 V centre=add({axis(0),axis(1),axis(2)},delta);
 auto offsetAt=[&](V v){return add({},mix(jet.orient(v),missile.orient(v),weight),scale);};
 shot.nozzleOffset=offsetAt({0,0,-ordnance::detail::halfLength(shot.kind)});
 auto convert=[&](V v){
  V world=add(centre,offsetAt(v));
  return camera.project(world.x,world.y,world.z);
 };
 unsigned first=unsigned(out.faces.size());
 float burn=(body[3]&128)?std::min(1.f,.35f+age*10):0.f;
 ordnance::missile(out.faces,shot.kind,convert,burn,dot(centre,centre)>scale*scale*170.f*170.f);
 // The near end uses the cockpit lens on desktop. The two VR eyes
 // always retain the projection supplied by the headset.
 if(seat&&dot(centre,centre)<100.f*100.f)for(size_t i=first;i<out.faces.size();++i){
  auto& face=out.faces[i];face.texture=face.texture==7?36:35;
 }
 V origin={i32(own+6)*unit,i32(own+10)*unit,i32(own+14)*unit};
 out.tracks.push_back({key,first,unsigned(out.faces.size()),add(origin,delta),seat&&age<.10f});
 state.airborne++;
 if(shot.handle==state.latest.handle){state.shown=convert({});state.distance=run;state.blend=weight;}
}
} // namespace rack
