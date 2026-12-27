// Hangar 47. Shared geometry, map and inspection stations. GPL-2.0-or-later.
#pragma once
#include "showplanes.h"
#include <chrono>
namespace apron {
using V=vc::Point;using List=std::vector<vc::Face>;using C=uint32_t;
constexpr float pi=3.14159265f;
static List hall,bay,live,airframe[7],hatch;
static List *dst=&hall;
static V add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static V mul(V a,float k){return {a.x*k,a.y*k,a.z*k};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V unit(V a){return mul(a,1.f/std::sqrt(.0000001f+dot(a,a)));}
static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V turn(V p,float a){return {std::cos(a)*p.x+std::sin(a)*p.z,p.y,std::cos(a)*p.z-std::sin(a)*p.x,p.u,p.v};}
static C tint(C c,float k){
 auto ch=[&](int i){return std::min(255u,unsigned(float((c>>i)&255)*k))<<i;};
 return ch(16)|ch(8)|ch(0);
}
static void polygon(std::initializer_list<V> points,C colour,int tex=0,int alpha=255){
 dst->push_back({std::vector<V>(points),colour,tex,alpha});
}
static void box(V o,float x,float y,float z,C c,int tex=0){
 x*=.5f;y*=.5f;z*=.5f;
 V a=add(o,{-x,-y,-z}),b=add(o,{x,-y,-z}),d=add(o,{-x,y,-z}),e=add(o,{x,y,-z});
 V l={0,0,z*2};V f=add(a,l),g=add(b,l),h=add(d,l),i=add(e,l);
 polygon({a,b,e,d},c,tex);polygon({f,h,i,g},tint(c,.89f),tex);
 polygon({d,e,i,h},tint(c,1.19f),tex);polygon({a,f,g,b},tint(c,.56f),tex);
 polygon({a,d,h,f},tint(c,.71f),tex);polygon({b,g,i,e},tint(c,.84f),tex);
}
static void tube(V a,V b,float r,C colour,int steps=8,float endRadius=-1){
 V w=unit(sub(b,a)),u=unit(cross(w,std::abs(w.y)>.92f?V{1,0,0}:V{0,1,0})),v=cross(w,u);
 auto at=[&](float i){float t=i*2*pi/steps;return add(mul(u,cosf(t)),mul(v,sinf(t)));};
 for(int i=0;i<steps;i++){
  auto q=at(i),s=at(i+1);
  V h=add(a,mul(q,r)),j=add(a,mul(s,r)),k=add(b,mul(s,endRadius<0?r:endRadius)),m=add(b,mul(q,endRadius<0?r:endRadius));
  polygon({h,j,k,m},tint(colour,.83f+.34f*dot(q,{.42f,.83f,-.32f})));
  polygon({a,h,j},tint(colour,.8f));polygon({b,k,m},colour);
 }
}
static void ball(V o,V dims,C c,int n=12){
 auto at=[&](int i,int j){
  float t=i*2*pi/n,a=pi*(float(j)/(n/2)-.5f);
  return V{cosf(t)*cosf(a),sinf(a),sinf(t)*cosf(a)};
 };
 auto pt=[&](V p){return add(o,{p.x*dims.x,p.y*dims.y,p.z*dims.z});};
 for(int j=0;j<n/2;j++)for(int i=0;i<n;i++){
  auto q=at(i,j);
  polygon({pt(q),pt(at(i+1,j)),pt(at(i+1,j+1)),pt(at(i,j+1))},tint(c,.8f+.36f*dot(q,{.4f,.64f,-.63f})));
 }
}
static void decal(float x,float y,float z,float w,float h,int a,int b,int c,int d,int tex=1){
 float u=(a+.5f)/4.f,v=(b+.5f)/4.f,r=(c-.5f)/4.f,s=(d-.5f)/4.f;
 polygon({{x,y,z,u,v},{x+w,y,z,r,v},{x+w,y-h,z,r,s},{x,y-h,z,u,s}},0xffffff,tex);
}
static void paste(const List& list,V offset,float a,float pitch=0){
 for(auto& f:list){
  dst->push_back(f);
  for(auto& v:dst->back().points){
   float y=v.y*cosf(pitch)-v.z*sinf(pitch);
   v.z=v.y*sinf(pitch)+v.z*cosf(pitch);v.y=y;v=turn(v,a);
   v.x+=offset.x;v.y+=offset.y;v.z+=offset.z;
  }
 }
}
constexpr int ids[]={51,90,86,15,4,21,1};
constexpr V parks[]={{3.2f,0,11.7f},{-11,0,14.5f},{15.4f,0,19},{-19.2f,0,26},{-.5f,0,30},{10.8f,0,34}};
constexpr float yaw[]={.65f,-.64f,.94f,-.75f,.15f,.45f};
static void shadow(V p,float rx,float rz){
 for(int q=0;q<3;q++){
  float k=1-q*.21f;
  for(int i=0;i<24;i++){
   auto s=[&](int n){float a=n*pi/12;return V{p.x+rx*k*cosf(a),p.y+.014f+q*.001f,p.z+rz*k*sinf(a)};};
   polygon({{p.x,p.y+.015f,p.z},s(i),s(i+1)},0x080f1a,0,54);
  }
 }
}
static void reel(V p,float r,float a){
 for(float d:{.017f,-.017f}){
  tube(add(p,{0,0,d+.003f}),add(p,{0,0,d}),r,0x989b93,20);
  for(int i=0;i<6;i++){
   float t=a+pi*i/3;
   V h=add(p,{r*.63f*cosf(t),r*.63f*sinf(t),d-.003f});
   tube(h,add(h,{0,0,-.002f}),r*.245f,0x242124,8);
  }
 }
 tube(add(p,{0,0,.03f}),add(p,{0,0,-.032f}),r*.17f,0xcfa96a);
}
static void init(){
 if(!hall.empty())return;
 dst=&hall;hall.reserve(39000);
 for(int i=0;i<7;i++)showplanes::build(airframe[i],ids[i]);showplanes::hatch(hatch);
 // Apron, expansion joints and painted aircraft stands
 box({0,-.09f,14},67,.18f,80,0x63676a,7);
 box({0,-.14f,310},1600,.22f,520,0xc6a27b);
 for(int i=-7;i<=7;i++)box({i*4.f,.002f,16},.016f,.003f,76,0x383939);
 for(int i=-5;i<=12;i++)box({0,.002f,i*4.f},61,.003f,.017f,0x383939);
 for(int i=-3;i<=3;i++){
  float x=i*10.f;
  box({x+.7f,.005f,23},.092f,.006f,49,0xebae43);
  for(int j=0;j<10;j++)box({x+.47f,.006f,j*5.f},.053f,.007f,2.6f,0xefdab0);
 }
 size_t parked=hall.size();
 for(int j=0;j<6;j++){
  paste(airframe[j],parks[j],yaw[j]);
  shadow(parks[j],j==4?8:6,3.6f);
  shadow(parks[j],1.9f,j==4?8:5);
 }
 size_t shell=hall.size();
 // Riveted steel shell and lattice trusses, with the doors open to the dry lake
 for(float side:{-1.f,1.f}){
  float x=side*28;
  box({x,3,11},.36f,6,66,0x596665);
  box({x,11.8f,11},.38f,4.8f,66,0x27343b);
  for(int j=-4;j<=9;j++){
   float z=j*5.f-1;
   box({x,7.6f,z},.12f,3.4f,5,0xedd1a6,8);
   for(int k=0;k<5;k++)box({x-side*.1f,7.6f,z+k-2.5f},.19f,3.4f,.04f,0x344756);
   box({x-side*.1f,7.4f,z},.19f,.045f,5,0x344756);
   box({x-side*.26f,6.5f,z},.36f,13,.48f,0x283743);
   box({x-side*.27f,.57f,z},.44f,1.14f,.6f,0xbd7730);
   tube({x-side*.3f,8,z},{x-side*4,12,z},.16f,0x2a383e,4);
  }
  box({side*23,6.3f,43},10,12.6f,.52f,0x4f5c5b);
  for(int j=0;j<40;j++)box({side*(18+j*.25f),6.15f,42.65f},.045f,12.3f,.23f,0x344649);
 }
 box({0,13.1f,11},56,1.1f,66,0x24313e);
 box({0,6.5f,-21},56,13,.5f,0x415861);
 box({0,11.8f,43},56,2.5f,.8f,0x363f48);
 for(int j=-3;j<=7;j++){
  float z=j*6.f;
  for(float y:{10.55f,12.34f})box({0,y,z},56,.22f,.22f,0x26303a);
  for(int k=-14;k<14;k++)tube({k*2.f,k%2?12.34f:10.55f,z},{2*k+2.f,k%2?10.55f:12.34f,z},.11f,0x485563,4);
  for(float x:{-18.f,-6.f,6.f,18.f}){
   tube({x,10.6f,z},{x,9.8f,z},.036f,0x282932);
   tube({x,9.8f,z},{x,9.42f,z},.19f,0x212d37,10,.66f);
   tube({x,9.43f,z},{x,9.375f,z},.58f,0xffe0a1,10);
  }
 }
 for(int i=-26;i<=26;i++){
  float z=150+25*cosf(2.35f*i),x=i*12.f;
  polygon({{x-29,0,z},{x+13,8+6*sinf(i*2.8f),z},{x+30,0,z}},i%2?0x9b7f76:0xa38f86);
 }
 decal(-4.4f,10.29f,40.1f,8.8f,1.63f,576,0,1272,120);
 // The same hangar cleared for walkarounds, with chocks and stores out
 // against the wall. An orbit never has to pass through the next aircraft.
 bay.insert(bay.end(),hall.begin(),hall.begin()+parked);
 bay.insert(bay.end(),hall.begin()+shell,hall.end());
 dst=&bay;
 for(int i=0;i<14;i++){
  float x=(i%2?1:-1)*(21.1f+i%3),z=-7.f+3.17f*i;
  box({x,.68f,z},2.16f,1.36f,1.6f,i%2?0x425042:0x695039);
  for(float s:{-.86f,.86f})box({x+s,.7f,z},.084f,1.46f,1.66f,0xb59362);
 }
 dst=&hall;
 tube({-.01f,10.5f,40.1f},{-.01f,10.23f,40.1f},.09f,0x3c4347);
 // Service trolley, spares, safety bollards and floor equipment
 for(int j=0;j<10;j++){
  float x=j%2?8.5f:-6.6f,z=6+j*3.f;
  box({x,.52f,z},1.27f,.88f,.65f,j%2?0x962f22:0x4b614c);
  box({x,1,z},1.36f,.09f,.72f,0x27292c);
  for(int k=0;k<4;k++)box({x,.3f+.18f*k,z-.336f},.85f,.035f,.023f,0xbbb8a7);
  for(float k:{-.46f,.46f})tube({x+k,.13f,z-.24f},{x+k,.13f,z-.36f},.127f,0x12191b);
 }
 for(int j=0;j<13;j++){
  float x=(j%2?1:-1)*(10.5f+(j%3)*2),z=4.2f+j*2.72f;
  tube({x,.01f,z},{x,.98f,z},.37f,0x394c4e,14);
  for(float y:{.05f,.31f,.63f,.96f})tube({x,y,z},{x,y+.03f,z},.381f,0x19222b,14);
 }
 // Map table and mission bench
 for(int n=0;n<2;n++){
  float x=n?.83f:-.12f;
  box({x,.85f,1.87f},.93f,.09f,.81f,0x804e31,9);
  for(float u:{-.4f,.4f})for(float v:{-.31f,.31f})box({x+u,.42f,1.87f+v},.055f,.84f,.055f,0x494742);
  box({x,.71f,1.86f},.856f,.16f,.69f,0x584131);
  box({x,.735f,1.49f},.23f,.038f,.046f,0xb39965);
 }
 box({-.12f,.902f,1.85f},.794f,.01f,.62f,0xd8bc80);
 for(int j=-3;j<4;j++){
  box({-.12f+.09f*j,.909f,1.85f},.004f,.003f,.567f,0x986f44);
  box({-.12f,.91f,1.85f+.087f*j},.746f,.003f,.004f,0x986f44);
 }
 V prev={-.41f,.92f,1.88f};
 for(int j=0;j<7;j++){
  V p={-.36f+j*.091f,.921f,1.85f+.16f*sinf(j*1.7f)};
  tube(prev,p,.006f,0xae422b,5);tube(p,add(p,{0,.048f,0}),.008f,0x494020,4);
  ball(add(p,{0,.05f,0}),{.021f,.021f,.021f},j%2?0x9f2419:0x1c394f,6);prev=p;
 }
 box({.83f,.902f,1.88f},.802f,.01f,.62f,0x285981);
 // Bench-top wind tunnel model
 box({.84f,.922f,1.81f},.35f,.03f,.19f,0x283748);
 tube({.84f,.93f,1.81f},{.84f,1.07f,1.81f},.015f,0xa17f43);
 for(auto f:airframe[0]){
  if(f.alpha!=255)continue;
  for(auto& p:f.points){p=add(turn(mul(p,.043f),.53f),{.84f,1.044f,1.81f});}
  f.rgb=tint(0xbab7a3,.6f+.4f*((f.rgb&255)/255.f));dst->push_back(std::move(f));
 }
 size_t projector=hall.size();
 // Cinema projector and magazine
 box({1.82f,.46f,2.05f},.74f,.92f,.65f,0x263a41);
 box({1.82f,1.146f,2.05f},.43f,.45f,.35f,0x333938);
 tube({1.82f,1.19f,1.88f},{1.82f,1.19f,1.68f},.092f,0x14191d,14);
 tube({1.82f,1.19f,1.68f},{1.82f,1.19f,1.67f},.071f,0xd1aa66,14);
 tube({1.82f,1.26f,2.08f},{2.012f,1.49f,2.08f},.017f,0xb79868);
 tube({1.82f,1.26f,2.08f},{1.64f,1.49f,2.08f},.017f,0xb79868);
 reel({2.01f,1.49f,2.025f},.155f,.45f);
 for(int i=0;i<3;i++)tube({1.52f,.94f+i*.025f,1.93f},{1.52f,.96f+i*.025f,1.93f},.12f,0x927b55);
 for(size_t i=projector;i<hall.size();i++)for(auto& v:hall[i].points){v.x-=.11f;v.z+=.41f;}
 // Practical station signs
 for(int i=0;i<2;i++){
  float x=-.12f+.95f*i;
  decal(x-.367f,.814f,1.443f,.73f,.125f,579,134+i*93,1095,216+i*93);
 }
}
}

