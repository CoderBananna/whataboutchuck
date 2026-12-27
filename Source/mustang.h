// Air Combat • Pilot's view, North American P-51. GPL-2.0-or-later.
// Metres about the pilot's eye. X starboard, Y up, Z towards the propeller.
// The exterior skin and instrument plate remain material references. They are
// sampled by the renderer and never copied into the mesh or the DOS program.
#pragma once
#include "scene3.h"
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <cstddef>
#include <utility>

namespace mustang {
namespace cabin {
using V=vc::Point;
using C=uint32_t;
using Faces=std::vector<vc::Face>;
constexpr float pi=3.14159265f;
constexpr C steel=0x7e837f, ink=0x161b1c, bright=0xcec4ac, olive=0x626337, brass=0xba8d4f;
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V v,float a){return {v.x*a,v.y*a,v.z*a};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V v){return v*(1.f/std::sqrt(std::max(.000000001f,dot(v,v))));}
inline V mix(V a,V b,float k){return a+(b-a)*k;}
inline C lit(C rgb,float f){
 auto t=[=](int n){return unsigned(std::clamp(f*((rgb>>n)&255),0.f,255.f))<<n;};
 return t(16)|t(8)|t(0);
}
inline V uv(V p,float u,float v){p.u=u;p.v=v;return p;}
// Back-project points from the centre view. This is only used to register
// the windscreen, sight and deck to the existing artwork.
inline V px(float u,float v,float z){return {(u-160.5f)*z*.005f,(67.5f-v)*z*.006f,z,u,v};}

struct Model {
 Faces& f;
 void poly(std::initializer_list<V> p,C c,int tex=0,int a=255){
  f.push_back({std::vector<V>(p),c,tex,a});
 }
 void quad(V a,V b,V c,V d,C colour,int tex=0,int alpha=255){poly({a,b,c,d},colour,tex,alpha);}
 // The four quadrants contain olive paint, crinkle enamel, alloy and hide.
 // Set UVs explicitly. Shallow surfaces take a smaller crop to keep the
 // grain scale consistent between panel surrounds, rails and toggles.
 enum Surface {flat,alloy,paint,hide,patina,rubber};
 int id=51;
 bool jet()const{return id!=51&&id!=90;}
 C trim()const{
  switch(id){case 90:return 0x6c7378;case 86:return 0x85909b;case 15:return 0x989c97;
   case 4:return 0x606573;case 21:return 0x58b4b3;default:return 0x777655;}
 }
 void finish(V a,V b,V c,V d,C colour,Surface m){
  if(m==flat){quad(a,b,c,d,colour);return;}
  if(m==alloy && !jet() && id==51 && ((colour>>8)&255)>(colour&255)*1.42f)m=paint;
  if(m==alloy && jet() && ((colour>>8)&255)>(colour&255)*1.42f){
   float brightness=.42f+.7f*((colour>>8)&255)/127.f;
   colour=lit(trim(),brightness);
  }
  const float l=(m==rubber||m==patina||m==hide)?160:0,t=(m==alloy||m==hide)?100:0;
  float w=std::clamp(330.f*std::sqrt(dot(b-a,b-a)),6.f,155.f);
  float h=std::clamp(207.f*std::sqrt(dot(d-a,d-a)),4.f,96.f);
  float u=l+2+(156-w)*(.5f+.44f*std::sin(19*a.z+11*b.y));
  float v=t+2+(96-h)*(.5f+.44f*std::sin(17*b.x+13*c.z));
  if(m==patina)colour=lit(colour,2.65f);
  else if(m==alloy)colour=lit(colour,1.42f);
  else if(m==paint)colour=lit(colour,2.15f);
  quad(uv(a,u,v),uv(b,u+w,v),uv(c,u+w,v+h),uv(d,u,v+h),colour,6);
 }
 void block(V mid,float w,float h,float d,C c,Surface m=flat){
  V x{w*.5f,0,0},y{0,h*.5f,0},z{0,0,d*.5f};
  V a=mid-x-y-z,b=a+x*2,e=a+y*2,k=b+y*2,j=z*2;
  finish(e,k,b,a,lit(c,.88f),m);finish(k+j,e+j,a+j,b+j,lit(c,.62f),m);
  finish(e+j,k+j,k,e,lit(c,1.22f),m);finish(a,b,b+j,a+j,lit(c,.31f),m);
  finish(e,e+j,a+j,a,lit(c,.73f),m);finish(k+j,k,b,b+j,lit(c,.6f),m);
 }
 // Turned, tapered components. The highlight follows a common light source.
 void rod(V a,V b,float r,C c,int n=8,float tip=-1,bool cap=true){
  V d=unit(b-a),x=unit(cross(d,std::abs(d.y)<.84f?V{0,1,0}:V{1,0,0})),y=cross(d,x);
  if(tip<0)tip=r;
  V s=x;
  for(int i=1;i<=n;i++){
   float t=2*pi*i/n;V p=x*std::cos(t)+y*std::sin(t);
   float k=dot((s+p)*.5f,V{-.42f,.83f,-.36f});
   float spec=std::max(0.f,k);
   float gain=.77f+.41f*k+.74f*std::pow(spec,12.f);
   quad(a+s*r,b+s*tip,b+p*tip,a+p*r,lit(c,gain));
   s=p;
  }
  if(cap){
   vc::Face start,end;
   start.rgb=lit(c,.77f);end.rgb=lit(c,1.07f);
   for(int i=0;i<n;i++){
    float t=2*pi*i/n;V p=x*std::cos(t)+y*std::sin(t);
    start.points.push_back(a+p*r);end.points.push_back(b+p*tip);
   }
   f.push_back(std::move(start));f.push_back(std::move(end));
  }
 }
 void ball(V a,float r,C c,int n=12,int m=7){
  auto normal=[](float t,float y){return V{std::cos(t)*std::cos(y),std::sin(y),std::sin(t)*std::cos(y)};};
  for(int j=0;j<m;j++){
   float y0=pi*(j/float(m)-.5f),y1=y0+pi/m;
   for(int i=0;i<n;i++){
    float t0=2*pi*i/n,t1=t0+2*pi/n;
    V A=normal(t0,y0),B=normal(t1,y0),D=normal(t0,y1),E=normal(t1,y1);
    V N=normal((t0+t1)*.5f,(y0+y1)*.5f);
    float k=dot(N,V{-.43f,.84f,-.33f}),g=std::max(0.f,dot(N,V{-.27f,.56f,-.784f}));
    float q=std::pow(g,16.f);C col=lit(c,.74f+.5f*k+.42f*q);
    col+=lit(0xffffff-col,.85f*q*q);
    if(!j)poly({a+A*r,a+D*r,a+E*r},col);
    else if(j==m-1)poly({a+A*r,a+D*r,a+B*r},col);
    else quad(a+A*r,a+B*r,a+E*r,a+D*r,col);
   }
  }
 }
 // Projected faces can sit at different depths without changing ANY readout
 // in the straight-ahead view. The side faces have their own material.
 void slab(float l,float t,float r,float b,float z,float back,int tex,C c=0xffffff,C sides=0x3a3b35){
  V a=px(l,t,z),d=px(l,b,z),e=px(r,t,z),g=px(r,b,z),k{0,0,back-z};
  quad(a,e,g,d,c,tex);quad(a,e,e+k,a+k,lit(sides,1.4f));
  quad(d,g,g+k,d+k,lit(sides,.45f));quad(a,d,d+k,a+k,sides);
  quad(e,g,g+k,e+k,lit(sides,.73f));quad(a+k,e+k,g+k,d+k,sides);
 }
 void instrument(float u,float v,float rx,float ry,float z){
  z=.655f-(.655f-z)*.29f;
  V centre=px(u,v,z);
  int n=36;
  auto circle=[&](int i,float scale,float offset){
   float t=2*pi*i/n;
   V a=px(u+rx*std::cos(t)*scale,v+ry*std::sin(t)*scale,z);
   a.z+=offset;return a;
  };
  for(int i=0;i<n;i++){
   V a=circle(i,1,0),b=circle(i+1,1,0);
   // The oil and VSI faces can extend below the last row of the DOS plate.
   // Finish the lower rim without sampling outside the texture.
   auto low=[](V p){return p.v>199.96f;};
   if(!low(a)&&!low(b))poly({centre,a,b},0xffffff,1);
   else {
    V ca=mix(centre,a,std::min(1.f,(199.96f-v)/(a.v-v)));
    V cb=mix(centre,b,std::min(1.f,(199.96f-v)/(b.v-v)));
    ca=uv(ca,160.5f+200*ca.x/z,67.5f-ca.y/(.006f*z));
    cb=uv(cb,160.5f+200*cb.x/z,67.5f-cb.y/(.006f*z));
    poly({centre,ca,cb},0xffffff,1);quad(ca,cb,b,a,0x080d10);
   }
   float k=.79f-.45f*std::sin(2*pi*(i+.5f)/n)-.13f*std::cos(2*pi*i/n);
   V x=circle(i,1.035f,-.0025f),y=circle(i+1,1.035f,-.0025f);
   quad(a,b,y,x,lit(0x8c8270,k));
   quad(x,y,circle(i+1,1.055f,.014f),circle(i,1.055f,.014f),lit(0x191b1c,k));
  }
 }
 // A machined screw with captive washer. The recess, dome and slot are
 // sampled from the same instrument-panel screw at several orientations.
 void screw(V c,V u,V v,float r){
  float x=151.1f,y=124.65f,radius=3.85f;
  switch(id){
   case 90:x=141.7f;y=19.6f;radius=2.24f;break;
   case 86:x=155;y=119.8f;radius=2.7f;break;
   case 15:x=159.7f;y=34.2f;radius=2.12f;break;
   case 4:x=101.2f;y=119.2f;radius=1.8f;break;
   case 21:x=140.3f;y=24.1f;radius=2.53f;break;
  }
  V n=unit(cross(u,v));
  auto rim=[&](int i,float k){
   float angle=i*pi/6,s=std::sin(angle)*k,t=std::cos(angle)*k;
   return uv(c+u*(t*r)+v*(s*r)+n*((1.f-k*k)*.22f*r),x+t*radius,y-s*radius);
  };
  for(int i=0;i<12;i++)poly({rim(0,0),rim(i,1),rim(i+1,1)},0xffffff,2);
 }
 void deck(){
  // An inset sheet, a cast backing for the sight and a lower switch panel.
  slab(0,143,320,200,.655f,.74f,1);
  slab(28,136,292,143,.655f,.74f,1);
  slab(58,125,262,136,.655f,.74f,2);
  slab(76,114,244,125,.655f,.74f,2);
  slab(105,102,215,114,.655f,.74f,2);
  // Hide the flat originals under opaque material. Without these plates a
  // sideways lean would reveal a second lever, button or gunsight.
  auto mask=[&](float x,float y,float r,float b,C c){
   finish(px(x,y,.653f),px(r,y,.653f),px(r,b,.653f),px(x,b,.653f),c,alloy);
  };
  mask(124,102,194,135,0x303026);
  mask(32,166.5f,49,183,0x39372a);
  mask(258,147,274.1f,162,0x3e3928);
  mask(264.2f,165.5f,288,189,0x3c3829);
  // Only the crests of two unused faces were painted below these dials.
  // A pair of blanking plates finishes the map where the VGA frame ends.
  for(float x:{141.f,210.f}){
   slab(x-14.4f,191.1f,x+14.4f,200.1f,.649f,.655f,0,0x373733,0x191c1c);
   finish(px(x-14,191.5f,.648f),px(x+14,191.5f,.648f),
          px(x+14,200,.648f),px(x-14,200,.648f),0x8c8473,patina);
   for(float d:{-11.f,11.f})screw(px(x+d,195.8f,.647f),{-1,0,0},{0,1,0},.0078f);
  }
  block({0,-.561f,.688f},1.026f,.086f,.069f,0x373732,alloy);
  block({0,-.680f,.681f},.88f,.19f,.088f,0x32352c,alloy);
  for(int i=0;i<2;i++){
   float side=i?1.f:-1.f;
   auto at=[&](float x,float y,float z){return px(i?320-x:x,y,z);};
   // Hand-stitched leather crash pad. Each section follows the silhouette
   // of the old plate, with physically rounded top and underside.
   constexpr float profile[][3]={{0,158,187},{12,150,179},{25,140,169},{38,131,157},
    {50,120,146},{61,113,136},{71,108,128},{82,104,124},{95,101,121},
    {106,99.8f,120},{116,99.3f,119.7f},{125,99.4f,119}};
   for(int j=1;j<12;j++){
    auto a=profile[j-1],b=profile[j];
    auto pad=[&](const float* p,float w,float extra){
     float z=.602f+p[0]*.00013f-.036f*std::sin(pi*w)+extra;
     return at(p[0],p[1]+w*(p[2]-p[1]),z);
    };
    for(int k=0;k<8;k++){
     float p=k*.125f,q=p+.125f;
     quad(pad(a,p,0),pad(b,p,0),pad(b,q,0),pad(a,q,0),0xffffff,2);
    }
    V u=pad(a,0,0),v=pad(b,0,0),r=pad(a,1,0),s=pad(b,1,0);
    V t=at(a[0],a[1]+.5f,.655f),h=at(b[0],b[1]+.5f,.655f);
    finish(u,v,h,t,0xc5b6a8,hide);
    finish(r,s,at(b[0],b[2],.66f),at(a[0],a[2],.66f),0x58412e,hide);
    // Padded coaming and the sloped metal turtledeck below the windscreen.
    V l{t.x,t.y-.052f,.991f},m{h.x,h.y-.052f,.991f};
    finish(t,h,m,l,0x45493d,alloy);
    quad(l,m,m-V{0,.48f,0},l-V{0,.48f,0},ink);
   }
   // The padding curls down to meet the longerons at either side.
   V a=at(0,158,.602f),b=at(0,187,.602f);
   finish(a,b,{side*.456f,-.465f,.44f},{side*.456f,-.36f,.44f},0xe4c69e,hide);
  }
  for(int i=0;i<3;i++)slab(63+i*19,179.9f,79.8f+i*19,199.6f,.646f,.658f,1,0xffffff,0x1c1b19);
  slab(134.6f,134.95f,184.1f,142.f,.626f,.656f,1);
  // 3D mountings project from the gallery plate.
  // The three projecting knobs retain the grain and specular highlights
  // of the painted controls. Radial rings give each one a curved face.
  auto knob=[&](float x,float y,float w,float h,float z,float depth){
   auto shell=[&](int i,float r){
    float t=i*pi/12;
    return px(x+w*std::cos(t)*r,y+h*std::sin(t)*r,z-depth*std::sqrt(std::max(0.f,1-r*r)));
   };
   for(int i=0;i<24;i++){
    poly({shell(0,0),shell(i,.25f),shell(i+1,.25f)},0xffffff,2);
    for(int j=1;j<4;j++){
     float q=j*.25f,r=q+.25f;
     quad(shell(i,q),shell(i+1,q),shell(i+1,r),shell(i,r),0xffffff,2);
    }
    V a=shell(i,1),b=shell(i+1,1);
    V back{0,0,.012f};
    if(x<100)back={.002f,0,.002f};
    finish(a,b,b+back,a+back,lit(x<100?0x6d2720:0x302e2c,1.f-.5f*std::sin(i*pi/12)),alloy);
   }
  };
  rod(px(24,185,.652f),px(37,176,.557f),.009f,steel,12);
  knob(40.8f,175,8.2f,8.3f,.557f,.021f);
  rod(px(266,154,.649f),px(266,154,.603f),.014f,0x3c3934,20);
  knob(265.4f,154.8f,8.2f,7.6f,.604f,.015f);
  rod(px(275,179,.648f),px(274,179,.59f),.024f,0x373836,24);
  knob(274.7f,179,10.8f,11.1f,.591f,.021f);
 }

 void sight(){
  // Optical body and removable ammunition box. The centre rectangle is the
  // live sight display. It remains attached to the instrument, not the glass.
  block({-.002f,-.158f,.6f},.174f,.086f,.107f,0x31332c,alloy);
  slab(127.7f,94.5f,192.1f,132.9f,.499f,.565f,2,0xffffff,0x23221b);
  slab(131.8f,115.2f,187.7f,132.7f,.491f,.58f,2);
  slab(125.5f,104.5f,194,114.5f,.487f,.567f,2);
  slab(132.6f,94.5f,186.8f,108.6f,.481f,.57f,2);
  slab(135,96,183,112,.477f,.493f,1);
  slab(131.5f,88.8f,188.5f,94.6f,.493f,.569f,2);
  for(float s:{-1.f,1.f}){
   V a{.079f*s,-.157f,.515f};
   rod(a,a+V{.017f*s,0,0},.014f,0x524a37,14);
   rod(a+V{.016f*s,0,0},a+V{.023f*s,0,0},.011f,0x322e25,12);
   if(s<0)slab(123,114.6f,132.6f,131,.492f,.523f,2);
   else slab(186.9f,114.6f,196.5f,131,.492f,.523f,2);
   rod({s*.071f,-.144f,.501f},{s*.071f,-.077f,.507f},.006f,steel);
   rod({s*.064f,-.193f,.565f},{s*.064f,-.249f,.646f},.007f,0x525857);
  }
  // Slab of tinted glass with bevelled edges and two steel clamps.
  V a=px(124.8f,48.3f,.439f),b=px(194.6f,48.3f,.439f);
  V c=px(187.4f,91.8f,.51f),d=px(131.7f,91.8f,.51f);
  V e{0,.0035f,.006f};
  quad(a,b,c,d,0x99f5ec,0,21);
  quad(a,b,b+e,a+e,0xccfffc,0,142);
  quad(a,d,d+e,a+e,0x53afa9,0,155);
  quad(b,c,c+e,b+e,0x50aaa4,0,163);
  rod(a,b,.0016f,0xa5e4dc,6);rod(a,d,.0024f,0x549f9b,7);rod(b,c,.0024f,0x488885,7);
  for(auto p:{c,d})block(p+V{0,-.004f,.001f},.013f,.024f,.022f,0x4d4c46,alloy);
  quad(mix(a,b,.075f),mix(a,b,.22f),mix(d,c,.33f),mix(d,c,.305f),0xdeffff,0,12);
 }
 void windshield(){
  // Compound arch and the two raked mullions. Each arch has a plated face,
  // side flanges, a weather seal and a return on the outside of the aircraft.
  auto rib=[&](V a,V b,V c,V d,float depth){
   V k{0,0,depth};
   quad(a,b,c,d,0xffffff,2);
   finish(a,b,b+k,a+k,0x5e5950,alloy);
   finish(d,c,c+k,d+k,0x464641,alloy);
   quad(a+k,b+k,c+k,d+k,0x575951);
   rod(d+k,c+k,.0036f,0x121a1c,5,-1,false);
  };
  rib(px(82,18.8f,.594f),px(238,18.8f,.594f),px(238,28.6f,.594f),px(82,28.6f,.594f),.033f);
  for(int i=0;i<2;i++){
   auto pt=[&](float u,float v,float z){return px(i?320-u:u,v,z);};
   constexpr float arch[][5]={{82,18.8f,82,28.6f,.594f},{76,20.9f,77,29.9f,.588f},
    {70,25.4f,73,34.7f,.579f},{60,35,63.8f,45.5f,.574f},
    {49,48.8f,54.5f,58.6f,.566f},{38,65,44.6f,73.6f,.563f},
    {28.8f,80,35.8f,88.8f,.564f},{20.5f,95.5f,28,104.7f,.565f},
    {12.4f,111,20.5f,120,.569f},{5,127,15.5f,132.9f,.573f},
    {.1f,137.2f,10.7f,143.8f,.578f}};
   for(int j=1;j<11;j++){
    auto a=arch[j-1],b=arch[j];
    rib(pt(a[0],a[1],a[4]),pt(b[0],b[1],b[4]),pt(b[2],b[3],b[4]),pt(a[2],a[3],a[4]),.03f);
   }
   auto mullion=[&](float k,bool inner){return pt((inner?81.2f:69.9f)+12.8f*k,30+76*k,.613f+.324f*k);};
   for(int j=0;j<10;j++){
    float p=.1f*j,q=p+.1f;
    rib(mullion(p,false),mullion(q,false),mullion(q,true),mullion(p,true),.039f);
   }
   V a=mullion(0,false),b=mullion(1,false),c=pt(11,138,.578f);
   quad(a,b,c,pt(53,59,.566f),0x9bcced,0,10);
   rod(b,c,.014f,0x494d47,9);rod(b+V{0,.011f,0},c+V{0,.011f,0},.004f,steel,7);
   block(c+V{0,-.029f,0},.055f,.058f,.07f,0x6b674c,alloy);
  }
  quad(px(81,27,.628f),px(239,27,.628f),px(226,104,.94f),px(94,104,.94f),0xbbe1e6,0,8);
 }

 // Small painted stencils. Horizontal runs join into one quad.
 void stencil(V a,V right,V up,const char* message,float w,C c){
  auto glyph=[](char ch){
   switch(ch){
    case 'A':return 025755;case 'B':return 065656;case 'C':return 034443;
    case 'D':return 065556;case 'E':return 074647;case 'F':return 074644;
    case 'G':return 034553;case 'H':return 055755;case 'I':return 072227;case 'J':return 071152;
    case 'K':return 055655;case 'L':return 044447;case 'M':return 057555;
    case 'N':return 055755;case 'O':return 025552;case 'P':return 065644;
    case 'R':return 065655;case 'S':return 034216;case 'T':return 072222;
    case 'U':return 055557;case 'V':return 055552;case 'X':return 055255;
    case 'Y':return 055222;case '1':return 026227;case '0':return 025552;case '2':return 061247;case '4':return 055711;case '5':return 074616;case '6':return 034652;case '8':return 025252;case '9':return 025316;
    case '-':return 000700;default:return 0;
   }
  };
  V u=right*w,v=up*w;
  for(;*message;message++,a=a+u*4){
   unsigned k=glyph(*message);
   for(int j=0;j<5;j++,k>>=3){
    for(int i=0;i<3;i++)if(k&(4>>i)){
     int start=i;
     while(i<2&&(k&(2>>i)))++i;
     V p=a+u*start+v*j,b=p+u*(i-start+1);
     quad(p,b,b+v,p+v,c);
    }
   }
  }
 }
 void surround(){
  block({0,-1.12f,.089f},1.004f,.052f,1.596f,0x54533e,alloy);
  block({0,-.81f,.806f},1.01f,.672f,.06f,0x484f35,alloy);
  block({0,-.74f,-.735f},1.f,.871f,.072f,0x536039,alloy);
  for(float s:{-1.f,1.f}){
   // Layer the longerons, sliding canopy guide, stringers and cast brackets.
   block({.488f*s,-.718f,-.094f},.059f,.785f,1.266f,0x70753f,alloy);
   block({.452f*s,-.316f,-.105f},.075f,.057f,1.235f,0x747654,alloy);
   block({.48f*s,-.275f,-.092f},.056f,.038f,1.29f,0xa8aca1,alloy);
   block({.443f*s,-.287f,-.08f},.013f,.012f,1.18f,0x1c211e);
   rod({.421f*s,-.282f,-.68f},{.421f*s,-.282f,.511f},.0075f,0x939281,10);
   rod({.461f*s,-.306f,-.713f},{.461f*s,-.306f,.537f},.008f,0x232824,8);
   // Splay the forward cheeks away from the pilot. That keeps the Sabre
   // controls visible at the left edge of the original instrument plate.
   V u{.436f*s,-.293f,.497f},v{.541f*s,-.302f,.684f};
   V down{0,-.766f,0};
   finish(u,v,v+down,u+down,trim(),alloy);
   rod(u,v,.014f,0x66685c,8);
   for(int j=0;j<8;j++){
    float z=-.642f+.162f*j;
    block({.45f*s,-.674f,z},.036f,.698f,.036f,0x6a7041,alloy);
    V p{.412f*s,-.316f,z};
    screw(p+V{.002f*s,0,0},{0,0,s},{0,1,0},.0095f);
   }
   for(float y:{-.406f,-.708f,-.944f})
    block({.423f*s,y,-.11f},.028f,.025f,1.23f,0x616843,alloy);
   // Curved glazing and quarter lights follow the outside of the rails.
   auto hoop=[&](float t,float z,float r,float h){
    return V{s*std::cos(t)*r,-.267f+h*std::sin(t),z};
   };
   constexpr float sections[][3]={{.589f,.45f,.464f},{.403f,.474f,.518f},{.048f,.493f,.559f},
    {-.287f,.484f,.553f},{-.656f,.441f,.47f},{-1.037f,.343f,.337f},{-1.315f,.237f,.219f}};
   for(int j=0;j<10;j++){
    auto hoopAt=[&](int i,int a){auto v=sections[i];return hoop(.05f*pi*a,v[0],v[1],v[2]);};
    for(int i=1;i<7;i++)
     quad(hoopAt(i-1,j),hoopAt(i-1,j+1),hoopAt(i,j+1),hoopAt(i,j),0xd3ecf4,0,3+j/2);
    rod(hoopAt(6,j),hoopAt(6,j+1),.021f,0x716d58,7);
   }
   rod({s*.453f,-.27f,-.58f},{s*.24f,-.254f,-1.321f},.033f,0x596448,10);
   // Switch box, breakers, silk-screened legends and individual toggles.
   block({s*.347f,-.631f,.056f},.153f,.183f,.86f,0x353933,alloy);
   for(int j=0;j<4;j++){
    float z=-.295f+j*.208f;
    block({s*.345f,-.532f,z},.141f,.021f,.185f,0x2e312c,alloy);
    block({s*.345f,-.518f,z+.084f},.135f,.009f,.007f,0x8b8572);
    if(j>1)continue;
    for(float x:{-.059f,.059f})for(float dz:{-.078f,.066f})
     screw({s*.345f+x,-.521f,z+dz},{-1,0,0},{0,0,1},.0063f);
    for(int i=0;i<3;i++){
     V a{s*(.309f+.036f*i),-.521f,z};
     if(j%2==1){
      rod(a,a+V{0,.004f,0},.016f,0x747267,14);
      rod(a+V{0,.004f,0},a+V{0,.034f,0},.014f,0x222629,18,.013f);
      rod(a+V{0,.034f,0},a+V{0,.036f,0},.013f,0x404446,18,.011f);
      rod(a+V{0,.0361f,.003f},a+V{0,.0361f,.012f},.0015f,0xcbc0ac,4);
      for(int n=-4;n<=4;n++){
       float t=.5f*n;
       V d{std::sin(t),0,std::cos(t)};
       rod(a+d*.019f,a+d*(n%2?.022f:.026f),.0009f,0xc8bd9d,4,-1,false);
      }
     }else{
      rod(a,a+V{0,.007f,0},.0115f,steel,7);
      rod(a+V{0,.007f,0},a+V{0,.008f,0},.0074f,0x1e2021,8);
      rod(a+V{0,.006f,0},a+V{0,.033f,(i%2?-.012f:.012f)},.0037f,bright,9,.005f);
     }
    }
    const char* titles[]={s<0?"AUX":"RADIO",s<0?"FUEL":"LIGHTS"};
    stencil({s*.345f-.042f,-.5208f,z-.062f},{1,0,0},{0,0,1},titles[j],.0033f,0xc7bf9e);
   }
   for(int i=0;i<3;i++){
    float x=s*(.335f+i*.025f),y=-.758f-i*.027f;
    V a{x,y,-.527f},b{x,y,.34f},c{s*.37f,-.839f,.676f};
    rod(a,b,.011f,i==0?0x986440:ink,7);rod(b,c,.011f,i==0?0x986440:ink,7);
   }
   for(float offset:{-.063f,.063f})for(float dz:{.15f,.29f,.43f})
    screw({.151f*s+offset,-1.077f,dz},{-1,0,0},{0,0,1},.008f);
   block({.151f*s,-1.086f,.32f},.18f,.016f,.695f,0x7e715c,alloy);
   // The lower switch row is below the limit of the VGA instrument artwork.
   if(s<0)for(int j=0;j<6;j++){
    V a{(.119f+j*.052f)*s,-.666f,.638f};
    block(a+V{0,.029f,.001f},.042f,.006f,.006f,0xafad91);
    rod(a,a-V{0,0,.01f},.016f,steel,8);
    rod(a-V{0,0,.011f},a-V{0,(j%2?.009f:-.003f),.041f},.006f,0x1c2022,8,.009f);
   }
  }
  block({-.029f,-.676f,.633f},.128f,.066f,.008f,0x666661,patina);
  for(float x:{-.084f,.026f})screw({x,-.676f,.628f},{-1,0,0},{0,1,0},.005f);
  const char* label=id==51?"P-51D":id==90?"F 190":id==86?"F-86":id==15?"MIG15":id==4?"F-4":"MIG21";
  stencil({-.075f,-.689f,.628f},{1,0,0},{0,1,0},label,.0048f,0xcebd8d);
  // Quadrant with individual oil-black slots, stops and the three grips.
  block({-.344f,-.495f,.174f},.136f,.048f,.324f,0x373d3a,alloy);
  for(int i=0;i<3;i++){
   V a{-.301f-i*.042f,-.465f,.131f+i*.043f};
   V b=a+V{0,.116f-i*.017f,.06f-i*.038f};
   block({a.x,-.47f,.169f},.017f,.006f,.235f,0x0b1010);
   if(i==0||(jet()&&i==1))continue;
   rod(a,b,.008f,steel,8);
   ball(b,.021f,i==1?0x9a1912:0x344a70,10,5);
  }
  for(int i=0;i<15;i++)
   block({-.282f,-.47f,.056f+.016f*i},i%3?.009f:.017f,.003f,.002f,0xcbbb96);
  // Elevator trim wheel, latch, cable conduit and silver lever.
  rod({-.346f,-.558f,-.112f},{-.262f,-.558f,-.112f},.071f,ink,24);
  rod({-.262f,-.558f,-.112f},{-.255f,-.558f,-.112f},.051f,steel,16);
  rod({-.255f,-.558f,-.112f},{-.248f,-.558f,-.112f},.038f,ink,14);
  rod({-.252f,-.53f,-.123f},{-.216f,-.53f,-.123f},.01f,0x8b5e3b,9);

 }

 void rear(){
  // Bucket, armour plate, padded headrest and the equipment shelf aft.
  block({0,-.808f,-.154f},.503f,.096f,.456f,0x696039,alloy);
  block({0,-.759f,-.146f},.444f,.052f,.437f,0x675838,alloy);
  block({0,-.484f,-.33f},.46f,.614f,.053f,0x4b4c31,alloy);
  block({0,-.48f,-.283f},.393f,.453f,.065f,0x946e4a,alloy);
  block({0,-.195f,-.382f},.381f,.39f,.041f,0x675f44,alloy);
  // The cushion has a welt around its edge and a slightly convex face.
  auto pad=[](int i,float r,float z){
   float t=2*pi*i/32;
   auto rounded=[](float a){return std::copysign(std::sqrt(std::abs(a)),a);};
   float x=r*rounded(std::sin(t)),y=r*rounded(std::cos(t));
   return V{.143f*x,-.041f+.135f*y,z,240+64*x,150-42*y};
  };
  for(int i=0;i<32;i++){
   V a=pad(i,1,-.332f),b=pad(i+1,1,-.332f);
   V x=pad(i,.91f,-.291f),y=pad(i+1,.91f,-.291f);
   float k=.85f+.3f*std::cos((i+.5f)*pi/16);
   finish(a,b,pad(i+1,.95f,-.375f),pad(i,.95f,-.375f),lit(0x6e6151,k),hide);
   quad(a,b,y,x,lit(jet()?0x717986:0xdec29c,k),6);
   rod(x,y,.0024f,lit(0x6b412c,k),5,-1,false);
   poly({x,y,pad(0,0,-.277f)},jet()?0x626778:0xbca28a,6);
  }
  for(float x:{-.067f,.067f})for(float y:{-.095f,.012f})
   rod({x,y,-.293f},{x,y,-.28f},.008f,0x643d2d,10,.006f);
  for(float s:{-1.f,1.f}){
   for(float y:{-.032f,-.13f})screw({s*.169f,y,-.3608f},{1,0,0},{0,1,0},.009f);
   rod({s*.23f,-.766f,-.332f},{s*.233f,-.354f,-.327f},.022f,steel,8);
   block({.23f*s,-.716f,-.134f},.031f,.156f,.41f,0x555c40,alloy);
   rod({s*.176f,-.054f,-.378f},{s*.387f,-.36f,-.613f},.023f,0x646341,9);
   rod({s*.183f,-.137f,-.423f},{s*.265f,-.247f,-.975f},.018f,0x54593b,8);
   block({s*.1f,-.487f,-.243f},.059f,.48f,.014f,0x998458,alloy);
   block({s*.1f,-.493f,-.233f},.061f,.07f,.011f,0x92886a);
   block({s*.1f,-.493f,-.226f},.042f,.047f,.009f,0x37362d);
  }
  // Parallel radio cables run back along the equipment tray.
  for(float x:{.257f,.281f,.305f}){
   rod({x,-.194f,-.552f},{x,-.211f,-.936f},.009f,0x1c211f,7);
   rod({x,-.211f,-.936f},{.166f,-.189f,-1.f},.009f,0x1c211f,7);
  }
  for(float z:{-.61f,-.881f})block({.281f,-.204f,z},.09f,.016f,.016f,steel,alloy);
  block({0,-.292f,-.759f},.85f,.121f,.698f,0x4b4f38,alloy);
  block({0,-.149f,-.818f},.395f,.197f,.336f,0x242726,alloy);
  for(int i=0;i<13;i++)
   block({-.162f+i*.027f,-.05f,-.808f},.01f,.014f,.245f,0x393e3d);
 }
 void column(float x,float pitch){
  // A single pivot moves the entire grip. Input commands are normalised by
  // the host. A centred stick is used when no analogue motion is available.
  V a{0,-1.006f,.201f};
  V y=unit({std::clamp(x,-1.f,1.f)*.255f,1,-.21f*std::clamp(pitch,-1.f,1.f)});
  V z=unit(cross({1,0,0},y)),r=cross(y,z);
  V p=a+y*.429f-z*.057f;
  rod(a-y*.027f,a+y*.39f,.023f,0x535953,14,.017f);
  rod(a+y*.335f,p,.021f,0x363e3d,12);
  rod(p-y*.012f,p+y*.114f,.027f,ink,14,.03f);
  for(int i=0;i<8;i++)rod(p+y*(i*.013f),p+y*(i*.013f+.004f),.031f,0x282e2e,12,-1,false);
  V b=p+y*.139f;
  rod(b-r*.034f,b+r*.037f,.04f,0x313332,18);
  rod(b-r*.036f,b-r*.033f,.032f,steel,12);
  rod(b-z*.033f,b-z*.041f,.017f,steel,12);
  rod(b-z*.042f,b-z*.051f,.012f,0xb42115,12);
  rod(b+y*.009f+z*.034f,b-y*.063f+z*.053f,.008f,0xae3019,7);
 }
};
} // namespace cabin

} // namespace mustang
