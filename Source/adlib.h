// Original DOS sound auditions • Flight Deck • GPL-2.0-or-later.
// A private DOSBox instance hosts the disk owner's actual ADLDRIVE and
// YEAGADL resources. The small DOS client below contains no song or FM data.
#pragma once
namespace audition {
extern "C" const unsigned char client_start[],client_end[];
asm(R"(
.section .rdata,"dr"
.globl client_start,client_end
.code16
client_start:
 jmp 1f
 .space 14
1:
 mov %cs,%ax
 add $0x21,%ax
 mov %ax,0x10e
 mov $0x12,%ax
 call driver
 mov $8,%ax
 call driver
 mov $0x36,%al
 out %al,$0x43
 mov $0x33,%al
 out %al,$0x40
 mov $0x12,%al
 out %al,$0x40
 movw 0x102,%ax
 cmp $22,%ax
 jne 2f
 mov %cs,%dx
 add $0x320,%dx
 mov %dx,0x106
2:
 call driver

3:
 xor %ah,%ah
 int $0x1a
 mov %dx,%si
4:
 sti
 hlt
 xor %ah,%ah
 int $0x1a
 cmp %si,%dx
 je 4b
 mov $6,%ax
 call driver
 decw 0x10a
 jnz 3b
 mov $8,%ax
 call driver
 mov $0x36,%al
 out %al,$0x43
 xor %al,%al
 out %al,$0x40
 out %al,$0x40
 mov $0x4c00,%ax
 int $0x21
driver:
 pushf
 pushw 0x108
 pushw 0x106
 pushw 0x104
 push %ax
 lcall *0x10c
 add $8,%sp
 popf
 ret
client_end:
.code64
.text
)");
static bool resource(std::vector<uint8_t>& com,unsigned pos,unsigned offset,int length,unsigned crc,int size){
 std::ifstream file("1b.lib",std::ios::binary);
 std::vector<uint8_t> data(length);
 if(!file.seekg(offset).read((char*)data.data(),length))return false;
 uint32_t c=~0u;
 for(uint8_t x:data){
  c^=x;
  for(int k=0;k<8;k++)c=(c>>1)^((c&1)?0xedb88320:0);
 }
 if(~c!=crc||size+pos>com.size())return false;
 std::array<uint8_t,4096> ring{};
 auto emit=[&,n=0u](uint8_t value)mutable{ring[(4078+n++)&4095]=value;com[pos++]=value;};
 int n=4,end=int(pos)+size;
 while(int(pos)<end&&n<length){
  unsigned f=data[n++];
  for(unsigned flag=1;flag<=128&&int(pos)<end;flag*=2){
   if(n>=length)return false;
   int x=data[n++];
   if(f&flag)emit(x);
   else{
    if(n>=length)return false;
    int y=data[n++];
    for(int j=0;j<3+(y&15)&&int(pos)<end;j++)emit(ring[(x+(y&240)*16+j)&4095]);
   }
  }
 }
 return int(pos)==end;
}
static std::vector<int16_t> recording;
static size_t RETRO_CALLCONV store(const int16_t* data,size_t n){
 if(n>0)recording.insert(recording.end(),data,data+2*n);
 return n;
}
static void RETRO_CALLCONV one(int16_t l,int16_t r){recording.push_back(l);recording.push_back(r);}
static void RETRO_CALLCONV ignore(const void*,unsigned,unsigned,size_t){}
static int preview(std::string id,int power,bool burner,const char* path){
 int model=-1,voice=-1,pitch=5,volume=61,seconds=3;
 const bool song=id=="title";
 for(int k=0;k<int(std::size(soundbank::specific));k++)
  if(id==soundbank::specific[k].name)model=k<6?k:k+2;
 if(song){voice=0;pitch=0;seconds=52;}
 else if(model>=0){
  bool prop=soundbank::piston(model);
  voice=prop?3:burner?1:0;
  pitch=prop?145+power:60+2*power;
  volume=prop?63:55;
 }else{
  for(const auto& e:soundbank::entries)if(id==e.key)voice=e.id;
  if(voice<0)return 2;
  if(voice==12)volume=76;
  if(voice==17){pitch=id=="inbound"?92:60;volume=id=="inbound"?100:50;}
 }
 // The client uses the same driver commands, pitch and volume arguments as
 // the calls at file image 29A2E/29A5E and the 1233h PIT divisor at 2D02C.
 namespace fs=std::filesystem;
 fs::path out=fs::absolute(path),tmp=out.parent_path()/(out.stem().string()+"_dos");
 std::vector<uint8_t> com(0x7900);
 if(client_end-client_start>256||client_start[0]!=0xeb)return 2;
 std::copy(client_start,client_end,com.begin());
 auto put=[&](int i,int value){com[i]=value&255;com[i+1]=value>>8;};
 put(2,song?22:0);put(4,voice);put(6,pitch);put(8,volume);put(10,seconds*256);
 if(!resource(com,0x100,10774,6509,0xfb8da6e2u,0x2da5)||
    (song&&!resource(com,0x3100,33009,10927,0xa6dc9a78u,0x4735)))return 2;
 if(!fs::create_directory(tmp))return 3;
 fs::current_path(tmp);fs::create_directory("soundfonts");
 if(!std::ofstream("LISTEN.COM",std::ios::binary).write((char*)com.data(),com.size()))return 3;
 std::ofstream("audio.conf")<<"[cpu]\ncore=normal\ncycles=fixed 8000\n[midi]\nmididevice=none\n[joystick]\njoysticktype=none\n[autoexec]\n@echo off\nmount c .\nc:\nlisten\nexit\n";
 cwd=tmp.u8string();auto conf=cwd+"\\audio.conf";
 retro_set_environment(env);retro_set_video_refresh(ignore);retro_set_audio_sample(one);retro_set_audio_sample_batch(store);
 retro_set_input_poll(poll);retro_set_input_state(state);retro_init();
 retro_game_info file={conf.c_str(),nullptr,0,nullptr};
 if(!retro_load_game(&file)){retro_deinit();return 2;}
 retro_system_av_info av{};retro_get_system_av_info(&av);
 int hz=int(av.timing.sample_rate);
 for(int j=0;!stop&&j<(seconds+4)*80;j++)retro_run();
 retro_unload_game();retro_deinit();
 if(hz<=0||recording.empty())return 2;
 unsigned start=0,end=unsigned(recording.size());
 while(start<end&&std::abs(int(recording[start]))<20)start++;
 if(start==end)return 2;
 while(end>start&&std::abs(int(recording[end-1]))<20)end--;
 start=start>unsigned(hz/50)?(start-hz/50)&~1u:0;
 end=std::min(unsigned(recording.size()),(end+hz/10+1)&~1u);
 if(!song)end=std::min(end,(start+unsigned(hz*(voice==9?.7:voice==12?1:voice==19?2:6)))&~1u);
 int fade=std::min(hz/40,int((end-start)/2));
 for(int i=0;i<fade;i++)for(int k=1;k<=2;k++)recording[end-2*i-k]=int(recording[end-2*i-k])*i/fade;
 soundbank::rate=hz;
 fs::current_path(out.parent_path());
 return soundbank::writeWave(out.filename().string().c_str(),{recording.begin()+start,recording.begin()+end});
}
}


