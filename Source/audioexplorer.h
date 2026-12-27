// Flight Deck. Offline renders run in a separate, short-lived process
// in Game/. They need neither an audio device nor an emulation session.
// Included in soundbank. SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
struct Entry {
 const char *key,*group,*name,*detail,*when;
 int id,patch,effect;
 cockpitAudio::Tone tone=cockpitAudio::Quiet;
};
static constexpr Entry entries[]={
 {"guns","Weapons","Guns","Short report per discharge","Gun or cannon fires",12,1,0},
 {"missile","Weapons","Missile launch","Rocket motor","A guided weapon leaves its rail",23,7,1},
 {"decoy","Weapons","Countermeasures","Shared chaff and flare cue","Successful dispenser release",32,4,6},
 {"selector","Weapons","Weapon selector","Jets use a dedicated GUS cue","Cycle the selected weapon",9,9,9},
 {"gear","Effects","Landing gear","Long actuator travel","Undercarriage changes position",19,14,2},
 {"flaps","Effects","Flaps","Short actuator travel","Flap control accepted",19,14,3},
 {"brake","Effects","Brake actuator","Shared hydraulic sound","Brake control accepted at speed or on ground",19,14,3},
 {"touchdown","Effects","Ground contact","Native tyre and strut effect","Terrain or landing contact helper",13,8,8},
 {"boom","Effects","Sonic boom","Double pressure pulse","Speed passes Mach 1 from below",10,3,7},
 {"damage","Effects","Hit","Strike on the airframe","Local or nearby impact",20,8,5},
 {"blast","Effects","Explosion","Distance and damage events","Explosion helper within its hearing range",21,3,10},
 {"crash","Effects","Crash","Heavy impact and debris","Aircraft loss or major impact",22,3,4},
 {"click","Effects","Button","Menu confirmation","Accepted input, with focus chatter suppressed",9,12,9},
 {"approach","Warnings","Approaching stall","Intermittent warning","Stall state 2",30,0,-1,cockpitAudio::Approach},
 {"stall","Warnings","Stalled","GUS shares the approach horn","Stall state 3",31,0,-1,cockpitAudio::Stalled},
 {"search","Warnings","Radar threat","Slower RWR warning","Radar tracking you",17,6,-1,cockpitAudio::Search},
 {"inbound","Warnings","Incoming missile","Faster RWR warning","Radar missile threat",17,6,-1,cockpitAudio::Inbound},
 {"radarseek","Warnings","Radar search","Seeker tone","Radar seeker searches",14,6,-1,cockpitAudio::RadarSeek},
 {"radarlock","Warnings","Radar lock","Acquisition tone","Radar seeker locks",15,5,-1,cockpitAudio::RadarLock},
 {"heatseek","Warnings","Infrared search","GUS shares the heat tone","Infrared seeker searches",16,11,-1,cockpitAudio::HeatSeek},
 {"heatlock","Warnings","Infrared lock","Acquisition tone","Infrared seeker locks",33,11,-1,cockpitAudio::HeatLock}
};
static constexpr const char* models[]={
 "P-51D Mustang","Fw 190","F-86 Sabre","MiG-15","F-4 Phantom","MiG-21 Fishbed",
 "B-17 Flying Fortress","B-29 Superfortress","B-52 Stratofortress","F-105 Thunderchief",
 "L-5 Sentinel","Me 109","Me 110","Me 163 Komet","Me 262","MiG-17","P-47 Thunderbolt","Yak-9"
};
static_assert(std::size(specific)==std::size(models));
static void catalog(){
 for(auto id:gus::instruments)
  std::printf("timbre%d\tInstruments\tTimbre %04X\tWAVE0.TIM, ID %04x\tgus\tRaw score instrument, recorded rate, one pass\n",id,id,id);
 for(int i=0;i<int(std::size(specific));++i){
  bool prop=piston(i<6?i:i+2);
  std::printf("%s\tEngines\t%s\t%s, DOS %s, GUS %s%s\tretail,native,gus\t%s\n",
    specific[i].name.c_str(),models[i],prop?"Piston":"Jet family",prop?"3/4":"0/1/2",
    prop?"0020":"001e",i==13?" (rocket approximation)":i>=6?" (shared engine family)":"",
    i<6?"Player or tracked aircraft, preview at 300 mph":"Tracked aircraft, preview at 300 mph");
 }
 for(auto& e:entries)
  std::printf("%s\t%s\t%s\tDOS %d, GUS %04x. %s\tretail,native,gus\t%s\n",
    e.key,e.group,e.name,e.id,e.patch+17,e.detail,e.when);
 for(auto& s:gus::speech){
  std::string detail=s.file==24?"GUS only":std::string(s.stem)+".SND";
  if(s.file)detail+=", WAVE"+std::to_string(s.file)+".TIM";
  std::printf("%s\tSpeech\t%s\t%s\t%s\t%s\n",s.stem,s.stem,detail.c_str(),
              !s.file?"retail":s.file==24?"gus":"retail,gus",s.cue);
 }
 for(int i=0;i<27;i++){
  bool voice=i>=16;
  std::printf("sample%d\t%s\t%s\tWAVE1.TIM, ID %04x\tgus\t%s\n",i+17,
   voice?"Speech":"Samples",voice?gus::callouts[i-16].name:gus::labels[i],i+17,
   i==18?"Archive cue, no confirmed call":voice?"Wingman advice":
   (i==2||i==10)?"Raw sample, no confirmed call":"Raw sample at its recorded rate");
 }
 std::printf("title\tMusic\tTitle\tYEAGADL.SNG (52 s preview)  /  TITLE.KMS\tretail,gus\tOpening sequence\n"
             "screens\tMusic\tMenu screens\tSCREENS.KMS\tgus\tActivity and mission menus\n"
             "win\tMusic\tVictory\tWIN.KMS\tgus\tResults after a qualifying sortie\n");
}
static int writeWave(const char* name,const std::vector<int16_t>& samples){
 if(samples.empty()||samples.size()>size_t(rate)*360)return 2;
 std::ofstream f(name,std::ios::binary|std::ios::trunc);
 if(!f)return 3;
 // The Windows host and its signed mixer samples are little endian.
 auto le=[&](uint32_t x,int bytes=4){for(int i=0;i<bytes;++i)f.put(char((x>>(8*i))&255));};
 uint32_t bytes=uint32_t(samples.size()*2);
 f.write("RIFF",4);le(36+bytes);f.write("WAVEfmt ",8);le(16);le(1,2);le(2,2);
 le(rate);le(rate*4);le(4,2);le(16,2);f.write("data",4);le(bytes);
 f.write(reinterpret_cast<const char*>(samples.data()),bytes);f.close();
 return f?0:3;
}
static int monoWave(const char* file,const PCM& pcm){
 std::vector<int16_t> stereo;
 stereo.reserve(pcm.size()*2);
 for(auto x:pcm){
  auto signedSample=int16_t(std::clamp(x,-1.f,1.f)*32767);
  stereo.push_back(signedSample);stereo.push_back(signedSample);
 }
 return writeWave(file,stereo);
}
static int preview(const char* bank,const char* key,int power,bool aft,const char* file){
 if(!bank||!key||!file||rate)return 2;
 std::string choice=bank,id=key;
 if(choice!="native"&&choice!="retail"&&choice!="gus")return 2;
 rate=44100;native=true;gravis=choice=="gus";
 if(choice=="retail"){
  originalVoices(false);
  for(auto& c:voices)if(c.name==id)return monoWave(file,c.data);
  return 2;
 }
 if(gravis){
  for(int i=0;i<int(std::size(gus::instruments));i++)if(id=="timbre"+std::to_string(gus::instruments[i])){
   gus::Sample raw[std::size(gus::instruments)];
   if(!gus::bank(0,raw,int(std::size(raw)),0))return 2;
   return monoWave(file,raw[i].data);
  }
  for(int i=0;i<3;++i)if(id==(i==0?"title":i==1?"screens":"win")){
   std::vector<int16_t> track;
   return gus::loadSong(i,track)?writeWave(file,track):2;
  }
  for(auto& s:gus::speech)if(s.file&&id==s.stem){
   gus::Sample item;
   return gus::bank(s.file,&item,1,0x63)?monoWave(file,item.data):2;
  }
  if(!gus::effectsBank())return 2;
  for(int i=0;i<27;++i)if(id=="sample"+std::to_string(i+17))return monoWave(file,gus::wave[i].data);
 }else synth.start(rate);
 int model=id=="prop"?6:id=="jet"?7:-1;
 for(int i=0;i<int(std::size(specific));i++)if(id==specific[i].name)model=i<6?i:i+2;
 const Entry* selected=nullptr;
 for(auto& e:entries)if(id==e.key||id=="fx"+std::to_string(e.id)){selected=&e;break;}
 if(model<0&&!selected)return 2;
 int frames=rate*3;
 if(model>=0)setMotor(model,std::clamp(power,0,100)*.01f,aft&&(model==4||model==5||model==11||model==17));
 else if(selected->effect<0)setTone(selected->tone);
 else{
  trigger(selected->effect,1,selected->patch);
  if(gravis)frames=int(gus::wave[selected->patch].data.size()/gus::patches[selected->patch].speed)+rate/20;
  else frames=selected->effect==0?rate/4:selected->effect==9?rate/6:rate*2;
 }
 active=true;
 std::vector<int16_t> stereo;
 stereo.reserve(2*frames);
 std::array<int16_t,1024> zero{};
 while(frames>0){
  int n=std::min(512,frames);
  auto data=mix(zero.data(),size_t(n));
  stereo.insert(stereo.end(),data,data+2*n);
  frames-=n;
 }
 // Fade only the tail of the audition to avoid a hard cut at the
 // three-second boundary. It is not part of the live engine loop.
 int fade=std::min(rate/64,int(stereo.size()/2));
 for(int i=0;i<fade;i++)for(int j=1;j<=2;++j){
  auto& s=stereo[stereo.size()-2*i-j];s=int16_t(int(s)*i/fade);
 }
 return writeWave(file,stereo);
}
