// Flight Deck. Stereo music and PCM from the owner's UltraSound discs.
// Included inside soundbank. The DOS program remains the event source.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
namespace gus {
struct Voice { const char* stem; int file; const char* cue; };
static constexpr Voice speech[]={
 {"WELCOME1",11,"Opening greeting"},{"GREAT1",12,"Opening greeting"},
 {"TAIL2",13,"Briefing group 2"},{"LUCK1",14,"Briefing groups 2 and 3"},
 {"SIX2",15,"Briefing group 2"},{"ODDS2",16,"Briefing group 3"},
 {"CONFID2",17,"Briefing group 3"},{"MILK1",18,"Briefing group 1"},
 {"SWEAT1",19,"Briefing group 1"},{"CINCH2",20,"Briefing group 1"},
 {"OVERCON2",21,"Briefing group 1"},{"GOOD2",22,"Debrief group 4"},
 {"FLYING4",23,"Debrief group 4"},{"ACCOMPLISHED",24,"Debrief group 4, GUS only"},
 {"CONGRAT1",25,"Debrief group 4"},{"AGAIN1",26,"Debrief groups 5 and 6"},
 {"NEXT1",27,"Debrief groups 5 and 6"},{"MAN1",28,"Briefing group 3 or debrief group 7"},
 {"SIM1",29,"Debrief group 6"},{"MISSION2",30,"Debrief groups 5 and 6"},
 {"MISS1",31,"Debrief group 7"},{"FAIR1",32,"Retail group 1, GUS group 7"},
 {"BRENT",0,"Hidden menu line"},{"CYNTHIA",0,"Hidden menu line"},
 {"MOM",0,"Hidden menu line"},{"PAUL",0,"Archive line, no verified caller"}
};
// Data offsets from retail DS:BCBA, immediately after the wingman's
// priority and cooldown checks. Patch notes 22..32 map to IDs 21h..2bh.
// "Missile coming" is a separate clip, not part of either response.
struct Callout { uint16_t offset; const char* name; };
static constexpr Callout callouts[]={
 {0x068,"Bandit at your six"},{0x085,"Low on fuel"},{0xffff,"Missile coming"},
 {0x0ba,"Fire chaff"},{0x0d6,"Kick out a flare"},{0x03a,"Bail out"},
 {0x13b,"Lower your landing gear"},{0x173,"Coming in too fast"},
 {0x22c,"Pull back on the stick"},{0x10d,"Ease up on the stick"},{0x1b1,"Drop flaps"}
};
static constexpr const char* labels[]={
 "Stall horn","Gun report","Double beep","Explosion","Countermeasure",
 "Radar lock","Radar tone","Missile","Hit","Weapon selector","Short thump",
 "Heat tone","Click","Jet loop","Actuator","Propeller loop"
};
struct Sample { PCM data; unsigned hz=0, loop=0; };
static Sample wave[27],line[22];
// Each of eight groups has five weighted choices in the GUS edition.
// Snapshot the game's random state at the corresponding retail call.
// Work on the local copy so a different voice never changes the mission.
static int pending=-1,pendingAt=-1;
static void prepare(unsigned group,unsigned state){
 static constexpr int choices[][5]={
  {11,12,11,12,11},{18,19,20,21,18},{13,14,15,13,14},{17,14,16,28,17},
  {22,23,24,25,24},{26,27,30,27,26},{29,30,27,26,30},{31,32,31,32,31}
 };
 pending=-1;
 if(group>=std::size(choices))return;
 for(int tries=0;tries<64;++tries){
  unsigned draw=0;
  for(int bit=0;bit<3;++bit){
   draw=draw*2+(state&1u);
   state=(state>>1)^((state&1u)?0xb400u:0u);
  }
  if(draw<5){
   pending=choices[group][draw]-11;
   pendingAt=frame;return;
  }
 }
}
using Bytes=std::vector<uint8_t>;
static unsigned dword(const uint8_t* b){
 return cockpitAudio::word(b)+(cockpitAudio::word(b+2)<<16);
}
static Bytes read(const std::string& name){
 std::ifstream f("../Gravis/"+name,std::ios::binary|std::ios::ate);
 if(!f||f.tellg()<14||f.tellg()>2000000)return {};
 Bytes data(size_t(f.tellg()));f.seekg(0);
 if(!f.read(reinterpret_cast<char*>(data.data()),data.size()))return {};
 return data;
}
static constexpr int instruments[]={0,1,3,4,5,6,7,8,9,10,11,12,13,29};
static bool bank(int number,Sample* dst,int count,int first){
 if(number==0&&count!=int(std::size(instruments)))return false;
 auto ext=std::to_string(number)+".TIM";
 auto meta=read("TIMB"+ext),pcm=read("WAVE"+ext);
 size_t head=6+8*count;
 for(auto p:{&meta,&pcm}){
  if(p->size()<head||dword(p->data())!=p->size()||
     cockpitAudio::word(p->data()+4)!=unsigned(count))return false;
 }
 // The two tables have independent relative offsets after their hex IDs.
 // Each SHDR supplies the exact length. The pad between waves isn't audio.
 for(int i=0;i<count;i++){
  char id[8];snprintf(id,sizeof(id),"%04x",number==0?instruments[i]:first+i);
  if(std::memcmp(meta.data()+6+i*4,id,4)||std::memcmp(pcm.data()+6+i*4,id,4))return false;
  size_t k=6+4*(count+i);
  size_t a=dword(meta.data()+k), b=dword(pcm.data()+k);
  if(meta.size()-head<56||a>meta.size()-head-56||b>pcm.size()-head)return false;
  auto info=meta.data()+head+a;
  if(std::memcmp(info+18,"SHDR",4))return false;
  unsigned n=dword(info+30),hz=cockpitAudio::word(info+44),start=dword(info+46);
  if(n<64||n>pcm.size()-head-b||start>n||hz<4000||hz>48000||n>hz*8||
     (count==1&&hz!=22050))return false;
  Sample sample;sample.hz=hz;
  if(!convert(pcm.data()+head+b,int(n),AUDIO_S8,1,int(hz),sample.data))return false;
  if(start<n)sample.loop=std::min(unsigned(sample.data.size()-1),unsigned(double(start)*rate/hz));
  dst[i]=std::move(sample);
 }
 return true;
}
struct Patch {
 float gain=1,pan=0;
 double speed=1;
};
static Patch patches[27],alternate;
static bool effectsBank(){
 if(!bank(1,wave,27,0x11))return false;
 auto raw=read("BANK0.PAT");
 if(raw.size()!=1132)return false;
 // Programs 128..143 are the percussion keys in the GUS port. Two
 // have the same missile recording, with opposite pans. Key 144 is
 // an unused third pitch. The wingman voices begin at program 150.
 for(int i=0;i<27;i++){
  int key=i<13?128+i:i==13?127:i==14?141:i==15?126:150+i-16;
  size_t p=192+20u*raw[key];
  if(p+20>raw.size()||raw[p+1]!=17+i)return false;
  auto patch=[&](size_t k){
   double hz=std::round(440.*std::exp2((int(raw[k+7])-32)/12.))+2*int8_t(raw[k+8]);
   float pan=(int(raw[k+9]>>3)-7.5f)/8;
   return Patch{raw[k+11]/127.f,pan,std::clamp(hz/wave[i].hz,.25,3.)};
  };
  patches[i]=patch(p);
  if(i==7){
   auto alt=192+20u*raw[142];
   if(alt+20>raw.size()||raw[alt+1]!=24)return false;
   alternate=patch(alt);
  }
 }
 return true;
}
static bool load(){
 if(!effectsBank())return false;
 for(int i=0;i<22;i++)
  if(!bank(i+11,line+i,1,0x63))record("missing",speech[i].stem,i+11);
 return true;
}
static const Sample* byName(const std::string& name){
 for(const auto& s:speech)if(s.file&&name==s.stem)return &line[s.file-11];
 return nullptr;
}
// A small voice pool permits overlapping one-shots without allocating or
// restarting a longer clip every time another gun discharges.
struct Slot { Player player; Patch patch; };
static std::array<Slot,12> poly;
static unsigned cursor=0;
static void hit(int sample,float gain=1,bool otherRail=false){
 if(sample<0||sample>=16)return;
 auto& slot=poly[cursor++%poly.size()];
 slot.player.play(wave[sample].data);
 slot.patch=otherRail&&sample==7?alternate:patches[sample];
 slot.patch.gain*=gain*.68f;
 record("GUS",labels[sample],sample+17);
}
static Player warning;
static int warningSlot=-1,gap=0;
static void silence(){
 poly={};warning={};warningSlot=-1;gap=0;
}
static void warn(cockpitAudio::Tone t){
 using namespace cockpitAudio;
 // The GUS dispatcher has no dedicated entry for full stall or IR
 // search. Keep these audible with the bank's horn / seeker sample.
 static constexpr int numbers[]={-1,0,0,6,6,6,5,11,11};
 warningSlot=numbers[t];warning={};gap=0;
}
static float effects(cockpitAudio::Tone t,float& side){
 float x=0;
 for(auto& item:poly)if(item.player.clip){
  float v=item.patch.gain*item.player.next(item.patch.speed);
  side+=item.patch.pan*v;
  x+=v;
 }
 if(warningSlot>=0&&t!=cockpitAudio::Quiet){
  if(!warning.clip&&gap<=0){
   warning.play(wave[warningSlot].data);
   gap=int(rate*(t==cockpitAudio::Search?.64f:t==cockpitAudio::Approach?.83f:
                 t==cockpitAudio::RadarSeek?.49f:t==cockpitAudio::HeatSeek?.32f:0.f));
  }
  if(gap>0)--gap;
  auto p=patches[warningSlot];
  x+=.40f*p.gain*warning.next(p.speed*(t==cockpitAudio::Inbound?1.38:1.0));
 }
 return x;
}
static constexpr const char* scoreNames[]={"TITLE","SCREENS","WIN"};
static std::vector<int16_t> scores[3];
static size_t loops[3]={};
static int track=-1;
static size_t pos=0;
static float musicLevel=0;
static bool loadSong(int id,std::vector<int16_t>& out){
 return gusmusic::render("../Gravis",scoreNames[id],rate,out,&loops[id])&&out.size()>=2&&(out.size()&1)==0;
}
static void score(int id){
 if(id>=0&&scores[id].empty())id=-1;
 if(track==id)return;
 track=id;pos=0;musicLevel=0;
 record("KMS",id<0?"stop":scoreNames[id],id);
}
static void music(float& left,float& right,bool duck){
 if(track<0)return;
 auto& song=scores[track];
 musicLevel+=((duck?.22f:.51f)-musicLevel)*std::min(1.f,22.f/rate);
 left+=musicLevel*song[pos++];right+=musicLevel*song[pos++];
 if(pos==song.size()){
  pos=loops[track]<song.size()/2?2*loops[track]:0;
  if(track==2)track=-1;
 }
}
}
