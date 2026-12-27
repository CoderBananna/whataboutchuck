// Flight Deck. Read-only bridge to the English VGA game's sound mixer.
// Included inside namespace soundbank. GPL-2.0-or-later.
#pragma once
namespace cockpitAudio {
enum Switch : unsigned { Master=1, Engine=2, Threat=4, Stall=8, Lock=16 };
enum Tone { Quiet, Approach, Stalled, Search, Inbound, RadarSeek, RadarLock, HeatSeek, HeatLock };
static constexpr const char* names[]={"quiet","stall approach","stall","radar threat",
 "incoming missile","radar search","radar lock","infrared search","infrared lock"};
struct Inputs {
 unsigned switches=31;
 bool valid=false,burner=false,target=false;
 int engine=-1,targetModel=-1,pitch=0,gain=0;
 float power=0;
 Tone tone=Quiet;
};
static unsigned word(const uint8_t* p){return unsigned(p[0])+(unsigned(p[1])<<8);}
// The caller has checked the campaign/scenario signature of this DS.
static Inputs read(const uint8_t* d,const uint8_t* ram){
 Inputs v;
 if(!d)return v;
 v.valid=true;
 v.switches=d[0xe483]&31;
 if(!(v.switches&Master))return v;
 // Read the original dispatcher's *result* after it applies priority,
 // camera, equipment, weapon and damage checks. Its two RWR warnings
 // share one effect number but use different pitch and speed arguments.
 unsigned code=word(d+0xbb34);
 if((v.switches&Stall)&&(code==30||code==31))v.tone=code==30?Approach:Stalled;
 if((v.switches&Threat)&&code==17){
  auto pitch=word(d+0xbb30),pace=word(d+0xbb32);
  if(pitch==60&&pace==50)v.tone=Search;
  if(pitch==92&&pace==100)v.tone=Inbound;
 }
 if(v.switches&Lock){
  if(code==14)v.tone=RadarSeek;
  if(code==15)v.tone=RadarLock;
  if(code==16)v.tone=HeatSeek;
  if(code==33)v.tone=HeatLock;
 }
 if(!(v.switches&Engine))return v;
 auto engine=word(d+0xbb2e);
 if(engine>4&&engine!=19)return v;  // 19 temporarily borrows the FM engine slot
 v.engine=int(engine);
 v.pitch=std::clamp(int(word(d+0xbb2c)),0,470);
 v.gain=std::clamp(int(word(d+0xbb3a)),0,63);
 v.power=std::min(1.f,word(d+0xf035)*.01f);
 v.target=(d[0xf12a]&0xc0)==0x80;
 if(!v.target){
  v.burner=(d[0xf0bc]&1)!=0&&d[0xc31a]>=4&&d[0xc31a]<=5;
  return v;
 }
 // F8 uses the selected object, never the seeker. Match the six resident
 // aircraft by name. Paged opponents use their engine family (6/7).
 v.power=.75f; // the target sound branch supplies DX=75 to its pitch calculation
 auto segment=word(d+0x94),offset=word(d+0xbe);
 if(!ram||!offset||offset>65512||segment<0x1000||segment>0x9000)return v;
 auto object=ram+16*segment+offset;
 unsigned model=word(object);
 if(!(object[2]&1)||!model||model>0xffd4)return v;
 v.targetModel=engine>=3?6:7;
 auto name=word(d+model+34);
 if(!name||name>0xfff8||word(d+model+20)==0xce34)return v;
 for(int i=0;i<int(std::size(specific));i++)
  if(!std::strncmp(reinterpret_cast<const char*>(d+name),specific[i].name.c_str(),7))
   v.targetModel=i<6?i:i+2; // 6 and 7 are reserved for unnamed families
 return v;
}

// FM and engine live on one DOS bus. Re-voice the selected warning in
// the replacement bank, keeping its start, changes and stop tied to DOS.
// Periods and envelopes below are measured approximations of the driver.
struct Annunciator {
 Tone selected=Quiet;
 float age=0,phase=0,gain=0,hz=0;
 void select(Tone tone){
  if(selected==tone)return;
  selected=tone;age=0;
 }
 float sample(float dt){
  if(selected==Quiet&&gain==0)return 0;
  float period=0,on=0;
  switch(selected){
   case Approach:hz=111;period=.178f;on=.086f;break;
   case Stalled:hz=126;break;
   case Search:hz=948;period=.378f;on=.183f;break;
   case Inbound:hz=1479;period=.129f;on=.058f;break;
   case RadarSeek:hz=538;period=.199f;on=.127f;break;
   case RadarLock:hz=710;break;
   case HeatSeek:hz=607;break;
   case HeatLock:hz=801;break;
   case Quiet:break;
  }
  bool live=selected!=Quiet&&(!period||age<on);
  gain=std::clamp(gain+(live?330.f:-240.f)*dt,0.f,1.f);
  age+=dt;if(period&&age>=period)age-=period;
  phase+=hz*dt;if(phase>=1)phase-=1;
  // Rounded triangle with an extra harmonic to carry through engine noise.
  auto wave=[](float p){return 1.f-4.f*std::abs(p-.5f);};
  return gain*(.19f*wave(phase)+.058f*wave(phase*2-(phase>=.5f)));
 }
};
}
