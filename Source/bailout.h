// Flight Deck. Track the pilot independently of the lost aircraft.
// GPL-2.0-or-later. The original simulation owns opening and touchdown.
#pragma once
#include "silk.h"
namespace bailout {
struct Flight {
 int last=-1000,step=-1,handle=0;
 unsigned tick=0,start=0,transition=0;
 bool onboard=false;
 float open=0,seconds=0;
};
static Flight flight;
static bool live(){
 return flight.onboard&&!world::movie&&(pilot::clockFrame-flight.last<28||assistance::paused);
}
// Called only for a confirmed new primary world sample. The pilot can
// outlive the player aircraft and can use any of the three jumper slots.
static void sample(const uint8_t* d){
 using traffic::word;
 using traffic::position;
 auto& f=flight;
 f.onboard=false;
 if(world::movie||d[0xc32f]!=1||d[0xc31a]>=6){f={};return;}
 unsigned seg=word(d+0xe840);
 if(!seg||seg>0x9000||word(d+0xc38c)!=seg)return;
 for(int i=0;i<3;++i){
  const auto* entry=d+0xbbd6-0x45*i;
  int who=word(entry+4),step=entry[0x42];
  if((entry[0]!=1&&!(entry[0]==0&&step==4&&f.handle==who&&f.step==4))||entry[1]!=1||!who||who>0xffe8||step>4)continue;
  unsigned tick=unsigned(position(d+0xf0d2));
  if(f.handle!=who||f.step>step||tick<f.tick||pilot::clockFrame-f.last>40){
   f={};f.handle=who;f.start=tick;
  }
  if(f.step!=step){f.transition=tick;f.step=step;}
  f.tick=tick;f.last=pilot::clockFrame;
  f.seconds=float(tick-f.start)/256.f;
  const float t=std::clamp(float(tick-f.transition)/240.f,0.f,1.f);
  float ease=t*t*(3.f-2.f*t);
  f.open=step<2?0:step==2?.34f*ease:step==3?.34f+.66f*ease:1.f;
  f.onboard=word(d+0xc38a)==who&&world::fullCamera;
  return;
 }
 f={};
}
} // namespace bailout
