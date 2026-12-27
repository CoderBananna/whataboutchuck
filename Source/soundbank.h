// Flight Deck sound bank. GPL-2.0-or-later.
// The emulation thread owns the bank. SDL's device callback only consumes
// completed stereo frames from playback::stream, even during a scene change.
#pragma once
#include <cmath>
#include <memory>
#include <filesystem>
#include <fstream>
#include <cstring>
#include "synth.h"
#include "gravis_music.h"
extern "C" void retro_flight_gain(unsigned bus,int percent);
extern "C" void retro_flight_sample(void (*)(const unsigned char*,unsigned,unsigned));
namespace soundbank {
static void observe(const unsigned char* start,unsigned size,unsigned freq);
using PCM=std::vector<float>;
static int rate=0,plane=-1,frame=0,mask=0,channel=-1;
static float throttle=0;
static bool native=false,active=false,gravis=false,wingman=false;
static int advicePriority=0;
static uint64_t mixedSamples=0;
static FILE* logFile=nullptr;
static FILE* tap=nullptr;
static deckfx::Synth synth;
struct Clip {
 std::string name;
 PCM data;
 std::array<unsigned char,64> first{};
 bool custom=false;
 unsigned originalSize=0;
};
struct Player {
 const PCM* clip=nullptr; double cursor=0;
 void play(const PCM& data){clip=data.empty()?nullptr:&data;cursor=0;}
 float next(double speed=1,bool loop=false,size_t restart=0){
  if(!clip)return 0;
  const auto& b=*clip;
  size_t i=size_t(cursor),j=i+1<b.size()?i+1:loop?restart:i;
  float x=b[i]+(b[j]-b[i])*float(cursor-i);
  cursor+=speed;
  if(cursor>=b.size()){
   if(loop)cursor=restart+std::fmod(cursor-restart,double(b.size()-restart));
   else clip=nullptr;
  }
  return x;
 }
};
static Clip fx[]={{"guns"},{"missile"},{"gear"},{"flaps"},{"crash"},{"prop"},{"jet"},
                  {"damage"},{"decoy"},{"boom"},{"touchdown"},{"click"},{"blast"}};
static Clip specific[]={{"p51"},{"fw190"},{"f86"},{"mig15"},{"f4"},{"mig21"},
 {"b17"},{"b29"},{"b52"},{"f105"},{"l5"},{"me109"},{"me110"},{"me163"},{"me262"},
 {"mig17"},{"p47"},{"yak9"}};
static bool piston(int model){
 return model==0||model==1||model==6||model==8||model==9||
        (model>=12&&model<=14)||model==18||model==19;
}
static int type(int id){return id<6?id:id<8?-1:id-2;}
static std::vector<Clip> voices;
static Player speaking,one[11],loop;
static float spool=0,level=0;
static int voiceLevel=100,effectLevel=100;
static void record(const char* type,const char* label,int v){
 if(logFile){fprintf(logFile,"%d,%s,%s,%d\n",frame,type,label,v);fflush(logFile);}
}
#include "flightaudio.h"
static cockpitAudio::Inputs panel;
static cockpitAudio::Annunciator signal;
static float masterGain=1,burnerGain=0;
static bool burner=false;
static bool convert(const Uint8* raw,int n,SDL_AudioFormat type,int channels,int hz,PCM& data){
 if(!raw||n<=0||channels<1||channels>2||hz<4000||hz>192000||n>32*1024*1024)return false;
 int block=channels*(SDL_AUDIO_BITSIZE(type)/8);
 if(block<1||n%block||n/block>hz*60)return false;
 auto* stream=SDL_NewAudioStream(type,channels,hz,AUDIO_F32SYS,1,rate);
 if(!stream)return false;
 int bytes=0;
 if(!SDL_AudioStreamPut(stream,raw,n)&&!SDL_AudioStreamFlush(stream))bytes=SDL_AudioStreamAvailable(stream);
 if(bytes>0&&bytes%4==0){
  data.resize(bytes/4);
  if(SDL_AudioStreamGet(stream,data.data(),bytes)!=bytes)data.clear();
  for(float& f:data)f=std::isfinite(f)?std::clamp(f,-1.f,1.f):0.f;
 }
 SDL_FreeAudioStream(stream);return data.size()>=16;
}
static void overrideWav(Clip& c){
 auto file="../Sounds/"+c.name+".wav";
 std::error_code ec;auto size=std::filesystem::file_size(file,ec);if(ec)return;
 SDL_AudioSpec spec{};Uint8* raw=nullptr;Uint32 n=0;PCM b;
 if(size<=33554432&&SDL_LoadWAV(file.c_str(),&spec,&raw,&n)){
  if(convert(raw,int(n),spec.format,spec.channels,spec.freq,b)){
   c.data.swap(b);c.custom=true;
  }
  SDL_FreeWAV(raw);
 }
 record(c.custom?"loaded":"rejected",c.name.c_str(),int(c.data.size()));
}
#include "gravis_bank.h"
static void sync(const uint8_t* d,const uint8_t* ram){
 auto next=cockpitAudio::read(d,ram);
 if(next.switches!=panel.switches){
  record("system","switches",next.switches);
  if(!(next.switches&cockpitAudio::Master)){
   for(auto& player:one)player={};
   synth.stopEffects();speaking={};advicePriority=0;gus::silence();
  }
 }
 panel=next;
}
static void originalVoices(bool custom=true){
 std::ifstream f("4a.lib",std::ios::binary|std::ios::ate);if(!f||f.tellg()<25||f.tellg()>16777216)return;
 std::vector<unsigned char> lib(size_t(f.tellg()));f.seekg(0);
 if(!f.read((char*)lib.data(),lib.size())||std::memcmp(lib.data(),"EALIB",5))return;
 auto word=[&](size_t i){return int(lib[i])+256*lib[i+1];};
 const int count=word(5);
 if(count<1||count>256||lib.size()<25u+count*18u)return;
 for(int i=0;i<count;++i){
  size_t a=7+i*18;
  std::string name((char*)lib.data()+a,13);name.resize(std::strlen(name.c_str()));
  if(name.size()<5||name.substr(name.size()-4)!=".SND")continue;
  name.resize(name.size()-4);
  if(name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_")!=std::string::npos)continue;
  size_t p=word(a+14)+65536ull*word(a+16);
  if(p+72>lib.size())continue;
  int n=lib[p+4]*256+lib[p+5],hz=lib[p+6]*256+lib[p+7];
  if(n<64||p+8+n>lib.size())continue;
  Clip c{name};c.originalSize=n;std::memcpy(c.first.data(),lib.data()+p+8,64);
  if(custom)overrideWav(c);
  if(native&&!c.custom&&!convert(&lib[p+8],n,AUDIO_U8,1,hz,c.data))c.data.clear();
  voices.push_back(std::move(c));
 }
}
static void init(int hz,bool enable,bool trace,bool capture,int voice,int effects,bool useGus=false,bool spoken=true){
 if(hz<8000||hz>192000)return;
 rate=hz;native=enable;voiceLevel=std::clamp(voice,0,100);effectLevel=std::clamp(effects,0,100);
 if(trace){logFile=fopen("../Sound.csv","w");if(logFile)fprintf(logFile,"tick,event,clip,value\n");}
 if(capture)tap=fopen("../Sound.s16","wb");
 if(useGus){
  gravis=gus::load();native=true;
  record("bank","Gravis",gravis);
  if(gravis)for(int i=0;i<3;++i){
   if(!gus::loadSong(i,gus::scores[i]))gus::scores[i].clear();
   record("score",gus::scoreNames[i],int(gus::scores[i].size()/2));
  }
 }
 // The extra speech is independent of the effect bank. In DOS mode
 // leave both the original music and effects buses alone.
 wingman=spoken&&voiceLevel>0&&(gravis||gus::bank(1,gus::wave,27,0x11));
 if(wingman&&!gravis)for(int i:{24,25})
  if(!gus::bank(i,gus::line+i-11,1,0x63))record("missing",gus::speech[i-11].stem,i);
 record("bank","wingman",wingman);
 originalVoices();record("bank","speech",int(voices.size()));record("output","Hz",rate);
 for(int i=0;i<int(std::size(fx));i++){overrideWav(fx[i]);if(fx[i].custom)mask|=1<<i;}
 for(auto& c:specific){overrideWav(c);active|=c.custom;}
 active|=native||mask!=0;
 if(active)synth.start(rate);
 retro_flight_gain(0,voiceLevel);retro_flight_sample(observe);
}
static void observe(const unsigned char* start,unsigned size,unsigned freq){
 if(!rate)return;
 if(logFile){
  char id[32];snprintf(id,sizeof(id),"%02x%02x%02x%02x at %u",start[0],start[1],start[2],start[3],freq);
  record("DMA",id,int(size));
 }
 static unsigned remaining=0;
 for(auto& c:voices)if(!std::memcmp(start,c.first.data(),64)){
  remaining=size<c.originalSize?c.originalSize-size:0;
  auto* alt=gravis&&!c.custom?gus::byName(c.name):nullptr;
  const char* source=c.name.c_str();
  if(alt&&gus::pending>=0&&frame-gus::pendingAt<120&&!gus::line[gus::pending].data.empty()){
   alt=&gus::line[gus::pending];source=gus::speech[gus::pending].stem;
  }
  gus::pending=-1;
  bool use=alt&&!alt->data.empty();
  bool take=use||!c.data.empty();speaking={};advicePriority=0;
  retro_flight_gain(0,take?0:voiceLevel);
  if(take)speaking.play(use?alt->data:c.data);
  record(c.custom?"replacement":use?"GUS voice":take?"sample":"original",source,use?int(alt->hz):int(freq));return;
 }
 if(remaining){remaining-=std::min(remaining,size);return;}
 retro_flight_gain(0,voiceLevel);record("unmatched","SB",int(size));
}
#include "audioevents.h"
// Original audio has no DOS event for network fire. Add a short non-tonal
// report on that path. Native and GUS pilots use their selected effect pack.
static int duelTail=0;
static float duelGain=0;
static void dogfight(bool gun,bool incoming,bool damaged,bool hit,bool kill){
 if(!rate||!(panel.switches&cockpitAudio::Master))return;
 if(active){
  if(gun||incoming)trigger(0,gun?1.f:.35f);
  if(damaged)trigger(5);
  if(kill)trigger(10);
 }else{
  duelTail=int(rate*(kill?.36f:damaged?.12f:.068f));
  duelGain=kill?.52f:damaged?.41f:gun?.30f:incoming?.11f:.07f;
  record("duel",kill?"blast":damaged?"damage":hit?"strike":"guns",0);
 }
}
static void update(int id,float power,bool gear,bool flaps,int guns,int missiles,bool crash){
 if(!rate||!active)return;
 static bool g=false,f=false,hit=false;static int lastRocket=0,gunAt=-100,drop=0;
 static int airframe=-1;
 if(id>=6)id=-1;
 // A missing visual sample may hold the last airframe, never a mute or a lock.
 if(id>=0){airframe=id;drop=0;}
 else if(airframe>=0&&!crash&&++drop<7)id=airframe;
 else airframe=-1;
 const bool impact=crash&&!hit;
 hit=crash;
 const bool master=(panel.switches&cockpitAudio::Master)!=0;
 if(impact&&master&&(!gravis||frame-lastBlast>18))trigger(4);
 if(crash)id=-1;
 const bool flight=id>=0;
 const auto tone=flight?panel.tone:cockpitAudio::Quiet;
 setTone(tone);
 if(flight&&panel.valid){
  if(panel.engine<0)id=-1;
  else if(panel.target)id=panel.targetModel;
  power=panel.power;
 }
 bool motor=panel.valid&&panel.engine>=0&&panel.engine<=4;
 setMotor(id,power,panel.burner&&(id==4||id==5),
          motor?panel.pitch:-1,motor?panel.gain:-1);
 static bool monitoring=false;
 if(flight&&master&&!dispatchSeen){
  if(!monitoring){g=gear;f=flaps;lastRocket=missiles;}
  if(guns>0&&frame-gunAt>=7){trigger(0);gunAt=frame;}
  if(missiles>lastRocket)trigger(1);
  if(gear!=g)trigger(2);
  if(flaps!=f)trigger(3);
  lastRocket=missiles;g=gear;f=flaps;throttle=std::clamp(power,0.f,1.f);
 }
 monitoring=flight&&master;
 buses(flight||crash||synth.crashTail()||one[4].clip||(gravis&&(!gus::scores[0].empty()||gus::track>=0)));
}
static const int16_t* mix(const int16_t* input,size_t n){
 static std::vector<int16_t> output;
 if(!rate||!n)return input;
 mixedSamples+=n;
 if(active||speaking.clip||duelTail){
  output.resize(n*2);
  for(size_t i=0;i<n;i++){
   float x=0,side=0;
   if(active){
    const bool use=channel>=0&&type(channel)>=0&&specific[type(channel)].custom;
    int model=plane<6?plane:piston(plane)?0:plane==11?4:plane==17?5:2;
    if(gravis)x=gus::effects(signal.selected,side);
    else x=synth.next(model,throttle,mask|(use?96:0),burner)+signal.sample(1.f/rate);
    for(auto& player:one)x+=player.next();
    spool+=(throttle-spool)*std::min(1.f,10.f/rate);
    level+=std::clamp(float(plane>=0)-level,-23.f/rate,23.f/rate);
    burnerGain+=(float(burner)-burnerGain)*std::min(1.f,18.f/rate);
    if(level>0&&loop.clip){
     if(sampleEngine){
      pitch+=(targetPitch-pitch)*std::min(1.f,30.f/rate);
      loudness+=(targetVolume-loudness)*std::min(1.f,25.f/rate);
      x+=level*loudness*.58f*loop.next(pitch,true,loopStart);
     }else x+=level*(.26f+.37f*spool+.12f*burnerGain)*loop.next(.74+.40*spool,true);
    }
    masterGain=std::clamp(masterGain+((panel.switches&cockpitAudio::Master)?1.f:-1.f)*250.f/rate,0.f,1.f);
   }
   if(duelTail>0){
    static uint32_t noise=13;static float low=0;
    noise=noise*1664525u+1013904223u;
    low+=.27f*(float(noise>>16)/32768.f-1.f-low);
    x+=low*duelGain*std::min(1.f,duelTail*80.f/rate);
    duelGain*=1.f-20.f/rate;--duelTail;
   }
   float a=(x*(effectLevel*.0075f)+speaking.next()*(voiceLevel*.009f))*32767.f;
   float music[2]={};
   side*=32767.f*effectLevel*.0075f;
   if(gravis)gus::music(music[0],music[1],speaking.clip!=nullptr);
   for(int j=0;j<2;j++)output[i*2+j]=int16_t(std::clamp(
     (input[i*2+j]+a+(j?side:-side)+music[j]*(effectLevel*.01f))*masterGain,-32768.f,32767.f));
  }
  input=output.data();
 }
 if(tap)fwrite(input,4,n,tap);
 return input;
}
#include "audioexplorer.h"
static void close(){
 retro_flight_sample(nullptr);
 for(unsigned i=0;i<3;i++)retro_flight_gain(i,100);
 if(logFile)fclose(logFile);
 if(tap)fclose(tap);
 rate=0;
}
}

