// Flight Deck binocular flight readouts. GPL-2.0-or-later.
#pragma once
#include "headset.h"
#include <algorithm>
#include <cmath>

namespace headset {
// One plane in head space for the two eyes. Separate screen-space
// clamps can put the same number at two different apparent distances.
struct HudSpace {
 Eye eye[2];
 float side=.86f,top=.76f,bottom=.74f;
 float size()const{return std::min({.79f,side/.8f,top/.6f,bottom/.6f});}
 explicit HudSpace(const Eye views[2]){
  using vc::Point;
  auto dot=[](Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto sum=[](Point a,Point b,float s=1.f){return Point{a.x+s*b.x,a.y+s*b.y,a.z+s*b.z};};
  auto normal=[&](Point p){return sum({},p,1.f/std::sqrt(std::max(1.e-9f,dot(p,p))));};
  auto cross=[](Point a,Point b){return Point{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
  const auto z=normal(sum(views[0].forward,views[1].forward));
  const auto x=normal(cross(sum(views[0].up,views[1].up),z));
  const auto y=cross(z,x);
  auto local=[&](Point p){return Point{dot(p,x),dot(p,y),dot(p,z)};};
  for(int i=0;i<2;++i){
   const Eye& v=views[i];auto& e=eye[i];e=v;
   e.origin=local(sum({},sum(v.origin,views[1-i].origin,-1.f),.5f));
   e.right=local(v.right);e.up=local(v.up);e.forward=local(v.forward);
   // At a depth of 2.5 metres each frustum plane bounds a line.
   // Reserve the outer fifth for lens edges and rounded corners.
   // Reduce the rectangle until even its least visible corner fits.
   auto clip=[&](Point n){
    float& h=n.y<0?top:bottom;
    float ax=std::abs(n.x),ay=std::abs(n.y),w=ax*side,t=ay*h;
    float room=.8f*std::max(0.f,n.z-dot(n,e.origin)/2.5f);
    if(w+t<=room)return;
    if(t<room*.5f)side=(room-t)/ax;
    else if(w<room*.5f)h=(room-w)/ay;
    else {float fit=room/(w+t);side*=fit;h*=fit;}
   };
   clip(sum(e.right,e.forward,-v.leftTan));
   clip(sum(sum({},e.forward,v.rightTan),e.right,-1.f));
   clip(sum(e.up,e.forward,-v.downTan));
   clip(sum(sum({},e.forward,v.upTan),e.up,-1.f));
  }
 }
};
}
