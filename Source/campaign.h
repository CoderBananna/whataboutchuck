// Flight Deck 6.3. The DOS configuration holds both preferences and the
// mission ledger. Swap only those settings at the activity menu. Do not
// touch the help-used latch, objective evaluation or aircraft state.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
namespace campaign {
using Byte=uint8_t;
using Book=std::array<Byte,50>;
static constexpr unsigned flags[]={0xe46b,0xe46c,0xe46d,0xe46a,0xb2,0xb1,0xf1cb};
static constexpr int journal=0xef50;
static constexpr char filename[]="HIST47.DAT";
static constexpr char backup[]="HIST47.BAK";
static constexpr Byte signature[]={'H','4','7','C','Y','A','C',1};
static bool active=false,leaving=false,saveError=false,invalid=false,loaded=false,recovered=false;
static int base=-1,ignored=0;
static Book ordinary{},career{};
static std::array<Byte,7> before{};
static int completed(){return int(std::count(career.begin(),career.end(),3));}
static bool sane(const Book& b){
 return std::all_of(b.begin(),b.end(),[](Byte c){return c<=3;});
}
static bool signatureOK(const Byte* d){
 return d&&!memcmp(d+0x46e6,"campaign",9)&&!memcmp(d+0x46f0,"yeager.cfg",11)&&
        !memcmp(d+0x2f68,"scenario.bin",13)&&!memcmp(d+0x2f75,"free.s",7);
}
static Byte* data(bool scan=false){
 auto* r=static_cast<Byte*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
 if(!r||retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)<0xa0000)return nullptr;
 if(base>=0&&signatureOK(r+base))return r+base;
 if(scan)for(int i=0x10000;i<=0x90000;i+=16)if(signatureOK(r+i)){base=i;return r+i;}
 return nullptr;
}
static bool valid(const Byte* d){
 // DOS switches are joystick=1, keyboard=2, mouse=3, mouse2=4.
 if(!signatureOK(d)||d[0xe45c]<1||d[0xe45c]>4||d[0xf1cb]>15)return false;
 for(auto a:flags)if(a!=0xf1cb&&d[a]>1)return false;
 for(int i=0;i<50;i++)if(d[journal+i]>3)return false;
 return true;
}
static int missionRow(int row){
 auto* d=data();if(!d||row<0||row>2||d[0x2a0e]>=3)return -1;
 int index=d[0xba0a]+256*d[0xba0b]+row;
 if(index>=d[0xba0e]+256*d[0xba0f])return -1;
 // The menu filters the 164-byte records to the chosen theatre.
 unsigned ptr=(d[0xba12]+256u*d[0xba13])*16+d[0xba10]+256u*d[0xba11]+164u*index;
 if(ptr<0x10000||ptr>=0x9ffff)return -1;
 auto* r=d-base+ptr;
 return r[0]<50&&r[1]==d[0x2a0e]?int(r[0]):-1;
}
static bool accessible(int id){
 if(id<0||id>=50)return false;
 if(!active)return true;
 return career[id]>=2||(id>0&&career[id-1]>=2);
}
static uint32_t check(const Book& b){
 uint32_t sum=2166136261u;for(Byte value:b)sum=(sum^value)*16777619u;
 return sum;
}
static bool read(const char* path,Book& dst){
 std::ifstream file(path,std::ios::binary);Byte key[8];Book b{};uint32_t sum=0;
 if(!file.read((char*)key,sizeof key)||memcmp(key,signature,sizeof key)||
    !file.read((char*)b.data(),b.size())||!file.read((char*)&sum,4)||
    file.peek()!=EOF||!sane(b)||sum!=check(b))return false;
 dst=b;return true;
}
static bool save(const Book& b){
 if(!sane(b))return false;
 // A previous power loss can leave a staging file in the pilot folder.
 const auto name="H47-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount())+".tmp";
 const char* temp=name.c_str();
 HANDLE f=CreateFileA(temp,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 auto wr=[&](const void* p,DWORD n){DWORD k=0;return WriteFile(f,p,n,&k,nullptr)&&k==n;};
 uint32_t sum=check(b);bool ok=wr(signature,sizeof signature)&&wr(b.data(),DWORD(b.size()))&&wr(&sum,4)&&FlushFileBuffers(f);
 CloseHandle(f);
 Book next{},old{};
 if(ok)ok=read(temp,next)&&next==b;
 if(ok&&read(filename,old)&&old!=b)ok=CopyFileA(filename,backup,FALSE)!=0;
 if(ok)ok=MoveFileExA(temp,filename,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
 if(!ok)DeleteFileA(temp);
 return ok;
}
static void initialise(const Byte* d){
 if(loaded)return;
 loaded=true;
 if(read(filename,career))return;
 if(read(backup,career)){recovered=true;return;}
 if(GetFileAttributesA(filename)!=INVALID_FILE_ATTRIBUTES||GetFileAttributesA(backup)!=INVALID_FILE_ATTRIBUTES){
  invalid=true;return;
 }
 // DOS initialises two slots per theatre. CAMPAIGN on the command line
 // repeats this step on every launch, so it must only happen for a new book.
 career.fill(0);for(int j:{0,17,33})career[j]=career[j+1]=2;
 if(valid(d)&&std::any_of(d+journal,d+journal+50,[](Byte v){return v<2;}))
  std::copy_n(d+journal,50,career.begin()); // continue an existing DOS campaign
}
static void restrictHelp(Byte* d){
 if(d[0xe46b]||d[0xe46c]||d[0xe46a]||!d[0xb2]||d[0xb1]||d[0xf1cb]||
   (d[0xe45c]==1&&d[0xe46d]))ignored=130;
 d[0xe46b]=d[0xe46c]=d[0xe46a]=d[0xb1]=d[0xf1cb]=0;
 if(d[0xe45c]==1)d[0xe46d]=0;
 d[0xb2]=1; // positive blackout simulation toggle
}
static bool begin(){
 if(active)return true;
 Byte* d=data(true);if(!valid(d))return false;
 initialise(d);
 if(invalid)return false;
 if(!save(career)){saveError=true;return false;}
 recovered=saveError=false;
 std::copy_n(d+journal,50,ordinary.begin());
 for(int i=0;i<7;i++)before[i]=d[flags[i]];
 std::copy(career.begin(),career.end(),d+journal);
 restrictHelp(d);ignored=0;active=true;leaving=false;
 return true;
}
static void commit(Byte* d){
 if(!active||!valid(d))return;
 Book b;std::copy_n(d+journal,50,b.begin());
 if(b==career)return;
 // A normal debrief changes only the selected record. A repeat of an
 // already successful mission must not erase a previously earned mark.
 unsigned id=d[0xee2e]+256u*d[0xee2f];
 if(id>=50)return;
 for(int i=0;i<50;i++)if(b[i]!=career[i]&&unsigned(i)!=id)return;
 if(b[id]<career[id]){d[journal+id]=career[id];return;}
 career=b;saveError=!save(career);
}
static void leave(Byte* d){
 if(!active||!signatureOK(d))return;
 commit(d);
 if(saveError)saveError=!save(career);
 std::copy(ordinary.begin(),ordinary.end(),d+journal);
 for(int i=0;i<7;i++)d[flags[i]]=before[i];
 active=false;leaving=false;ignored=0;
}
static void tick(){
 if(ignored)--ignored;
 if(!active)return;
 auto d=data();if(!valid(d))return;
 restrictHelp(d);commit(d);
}
static bool blocks(unsigned k){
 if(!active)return false;
 bool ctrl=held.count(RETROK_LCTRL)||held.count(RETROK_RCTRL);
 bool shift=held.count(RETROK_LSHIFT)||held.count(RETROK_RSHIFT);
 bool block=(shift&&k>=RETROK_1&&k<=RETROK_4)||
   (ctrl&&(k==RETROK_i||k==RETROK_u||k==RETROK_l||k==RETROK_b||k==RETROK_t))||k==RETROK_F11;
 if(ctrl&&k==RETROK_e){auto d=data();block=!d||d[0xe45c]==1;}
 if(block)ignored=130;
 return block;
}
static constexpr uint16_t watch[]={0x03ac,0x0b99};
static void observe(const uint8_t* ram,const uint16_t* r){
 if(!active||base<0||16*r[2]!=base||r[0]>0x9000)return;
 const auto* code=ram+16*r[0]+r[1];
 if(r[1]==0x03ac&&r[2]-r[0]==0x3b48&&!memcmp(code,"\x80\x3e\x6b\xe4\x00",5)){
  if(auto d=data())restrictHelp(d); // before the DOS help test
 }
 if(r[1]==0x0b99&&r[2]-r[0]==0x192c&&code[0]==0x9a&&code[1]==0x2f&&code[2]==4)
  leave(data()); // restore ordinary settings before DOS writes YEAGER.CFG
}
}


