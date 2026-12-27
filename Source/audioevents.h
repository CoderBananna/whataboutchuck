// Live retail driver taps for Flight Deck. Included in soundbank.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
static bool dispatchSeen=false;
static int lastClick=-100,lastBlast=-100,lastActuation=-100;
static void trigger(int i,float gain=1,int overrideSample=-1,bool otherRail=false){
 // MIDI percussion program -> BANK0.PAT -> bank 1 record (zero based).
 // The native sound bank uses separate routines where the card reused a sample.
 static constexpr int samples[]={1,7,14,14,3,8,4,3,8,12,3};
 int file=i<5?i:i+2;
 if(fx[file].custom)one[i].play(fx[file].data);
 else if(gravis)gus::hit(overrideSample>=0?overrideSample:samples[i],gain,otherRail);
 else synth.trigger(i);
 record(fx[file].custom?"wav":gravis?"patch":"synth",fx[file].name.c_str(),plane);
}
static void click(){
 if(!gravis)return;
 bool fresh=frame-lastClick>10;
 lastClick=frame;
 if(fresh)trigger(9,.28f);
}
static void buses(bool mute){
 for(unsigned i=1;i<=2;i++)retro_flight_gain(i,mute?0:100);
}
static void onScore(int id){
 if(!gravis)return;
 gus::score(id);
 // Missing title data leaves the AdLib title available. In flight the
 // replacement bank alone owns the FM and PC speaker effects.
 buses(id!=0||gus::track==0);
}
static void announce(const uint8_t* d){
 if(!wingman)return;
 // BCB8 is the scheduled game tick. Both the accept callback and
 // every redraw of this card carry the same tick and message.
 const unsigned off=cockpitAudio::word(d+0xbcba);
 const uint32_t card=(cockpitAudio::word(d+0xbcb8)<<16)|off;
 static uint32_t previous=~0u;
 if(card==previous)return;
 previous=card;
 if(!(d[0xe483]&cockpitAudio::Master))return;
 int id=0,priority=2;
 const PCM* data=nullptr;const char* name=nullptr;
 if(off==0||off==0x200){
  // Positive feedback shares two recordings with the debrief.
  id=off?24:25;priority=1;
  data=&gus::line[id-11].data;name=gus::speech[id-11].stem;
 }else if(off!=0xffff){
  for(unsigned n=0;n<std::size(gus::callouts);++n)if(gus::callouts[n].offset==off){
   id=33+n;name=gus::callouts[n].name;data=&gus::wave[16+n].data;
   if(off==0x3a)priority=5;
   else if(off==0xba||off==0xd6)priority=4;
   else if(off==0x68||off==0x22c)priority=3;
   break;
  }
 }
 if(!data||data->empty()){record("card","text only",off);return;}
 // Never queue obsolete advice. A bailout can cut through any other
 // call. A second missile requiring a different response can interrupt.
 static uint64_t repeatAfter[44]={};
 if(mixedSamples<repeatAfter[id]||(speaking.clip&&
   (priority<advicePriority||(priority==advicePriority&&priority!=4))))return;
 repeatAfter[id]=mixedSamples+rate*3/2;
 advicePriority=priority;
 speaking.play(*data);record("wingman",name,id);
}
static constexpr uint16_t watch[]={0x21e,0x24e,0x326,0x33b,0x35d,0xea4d,0x161,0x1c4,0x302,0xfb3};
static void event(const uint8_t* ram,const uint16_t* r){
 if(!rate||(!active&&!wingman&&!logFile)||!ram||!r||r[0]>0x9000||r[2]>0x9000)return;
 const auto delta=int(r[2])-r[0];
 const auto ip=r[1];
 const auto* op=ram+16u*r[0]+ip;
 const auto* d=ram+16u*r[2];
 using cockpitAudio::word;
 if(delta==0x1c8c&&ip==0xe){
  // Also catch cards already visible when the event hook starts.
  if(wingman&&r[4]<=0x9000&&r[5]<=0xfff6&&word(ram+16u*r[4]+r[5])==0xe672&&
     word(d+0xbcbc)&&!std::memcmp(op,"\x55\x8b\xec\x8b\x5e\x0a\x80\x3f\x00",9))announce(d);
  return;
 }
 if(delta==0x1788&&ip==0xfb3&&gravis&&
    !std::memcmp(op,"\x55\x8b\xec\x83\xec\x04\x56\xbe\xaa\x35",10)){
  gus::prepare(r[6],word(d+0x7a8));return;
 }
 if(delta==0x3b48){
  if(ip==0xea4d&&!std::memcmp(op,"\xb0\x01\x8b\xe5\x5d\xcb",6))announce(d);
  if(!gravis)return;
  if(ip==0x161&&!std::memcmp(op,"\xc6\x06\x04\xee\x00\xa0\x0e\xf1",8))onScore(1);
  if(ip==0x1c4&&!std::memcmp(op,"\x83\x3e\xa0\xd8\x08\x7e\x06",7))onScore(-1);
  if(ip==0x302&&!std::memcmp(op,"\x80\x7e\xf4\x00\x74\x09\x80\x7e",8)){
   int threshold=(int16_t(word(d+0xf292))+1)/2;
   if(int16_t(word(d+0xf106))>=threshold)onScore(2);
  }
  return;
 }
 if(delta!=0x1255)return;
 // Gear, flaps and brakes borrow FM voice 19 with different end
 // times. The initiating helpers retain their identities, even during
 // quick reversals which extend a single timer rather than retrigger it.
 if(ip==0x326||ip==0x33b||ip==0x35d){
  if(std::memcmp(op,"\xa1\xd2\xf0\x8b\x16\xd4\xf0\x05",8))return;
  if(!active||!(d[0xe483]&1))return;
  lastActuation=frame;
  if(ip==0x35d)trigger(2);
  else if(ip==0x326)trigger(3);
  else trigger(3,.4f);
  return;
 }
 if((ip!=0x21e&&ip!=0x24e)||r[4]>0x9000||r[5]>0xfff8||
    std::memcmp(op,"\xff\x1e\x36\xbb\x83\xc4\x08\xeb\x01\xcf",10))return;
 auto* sp=ram+16u*r[4]+r[5];
 auto fn=word(sp),id=word(sp+2);
 if(fn==22){onScore(0);return;}
 if(fn==24){if(gus::track==0)onScore(-1);return;}
 if(fn==6)return;
 if(fn==0||fn==2||fn==4){
  record("DOS",fn==0?"start":fn==2?"stop":"change",int(id));
  dispatchSeen=true;
 }
 if(!active||fn!=0||!(d[0xe483]&1))return;
 switch(id){
 case 9:
  // Weapon selection and a menu confirmation share the AdLib effect.
  // Return IP 035A belongs to the selector. The card uses patch 137.
  if(r[5]<=0xfff2&&word(sp+12)==0x35a){
   if(gravis&&d[0xc31a]>=2)gus::hit(9,.4f);
   else if(!gravis)trigger(9);
  }else click();
  break;
 case 28:
  if(r[5]<=0xfff2&&word(sp+12)==0x400)trigger(5,.67f);
  else click();
  break;
 case 10:trigger(7,.8f);break;
 case 12:trigger(0);break;
 case 13:trigger(8,.65f);break;
 case 19:if(frame-lastActuation>25)trigger(2);break;
 case 20:trigger(5,.7f);break;
 case 21:case 22:
  lastBlast=frame;trigger(10,std::clamp(float(word(sp+6))/63.f,.15f,1.f));break;
 case 23:trigger(1,1,-1,d[0xdf0]!=0);break;
 case 32:trigger(6,.7f);break;
 }
}
static bool sampleEngine=false;
static unsigned loopStart=0;
static float pitch=0,targetPitch=0,loudness=0,targetVolume=0;
static void setMotor(int id,float power,bool reheat,int hzArg=-1,int volArg=-1){
 if(reheat!=burner){burner=reheat;record("engine","reheat",burner);}
 if(id!=plane){
  if(id>=0){
   const int slot=type(id);
   auto& c=slot>=0&&specific[slot].custom?specific[slot]:fx[piston(id)?5:6];
   bool prop=piston(id);
   sampleEngine=gravis&&!c.custom;
   loopStart=0;
   if(sampleEngine){
    auto& s=gus::wave[prop?15:13];loop.play(s.data);loopStart=s.loop;
   }else loop.play(c.data);
   channel=id;spool=std::clamp(power,0.f,1.f);
   record(c.custom?"loop":sampleEngine?"GUS engine":"engine",
          c.custom||slot<0?c.name.c_str():specific[slot].name.c_str(),id);
   if(plane>=0)level=0;
  }else record("stop","engine",plane);
  plane=id;
 }
 if(id<0)return;
 throttle=std::clamp(power,0.f,1.f);
 if(sampleEngine){
  // Retail routine 29C20 sets the pitch from speed and throttle.
  // In the explorer use a constant 300 mph to isolate throttle.
  bool prop=piston(id);
  int arg=hzArg>=0?hzArg:(prop?145+int(100*throttle):60+int(200*throttle));
  int amp=volArg>=0?volArg:(prop?63:55);
  targetPitch=(4000+34*arg+(burner?2000:0))/float(gus::wave[prop?15:13].hz);
  targetVolume=burner?1.f:std::clamp(amp/63.f,0.f,1.f);
  if(level==0){pitch=targetPitch;loudness=targetVolume;}
 }
}
static void setTone(cockpitAudio::Tone tone){
 if(signal.selected==tone)return;
 record("warning",cockpitAudio::names[tone],int(tone));signal.select(tone);
 if(gravis)gus::warn(tone);
}
