// Air Combat Flight Deck. Optional startup exercise for the English DOS edition.
// GPL-2.0-or-later. Include below sendKey() in the host, after briefing.h.
#pragma once
#include "briefing.h"

namespace quiz {
// Aircraft figures from the project's Startup quiz reference. These are the
// numbers printed in that edition, including the two shared Messerschmitt
// values. A blank means the aircraft has no question for that measurement.
inline std::string lookup(const std::string& prompt){
 static constexpr const char* measures[]={
  "wingspan in feet",
  "length in feet",
  "height in feet",
  "maximum speed in mph",
  "climb rate in feet/min",
  "ceiling in feet",
  "weight in lbs",
  "range in miles",
  "loaded weight in lbs"
 };
 struct Record{const char* type;const char* figure[9];};
 static constexpr Record table[]={
  {"P-47D",{"40.8","36.1","14.2","428","2800","43000","","",""}},
  {"P-51D",{"37.0","","13.7","437","3475","41900","7125","",""}},
  {"FW-190A-8",{"34.5","29.0","","408","2350","37400","7055","",""}},
  {"Me-109E",{"32.4","","7.5","390","3100","38000","4330","",""}},
  {"Me-110B",{"32.4","28.3","","349","2255","32800","4330","",""}},
  {"Me-163B",{"30.6","","9.0","596","16400","54000","4191","",""}},
  {"Me-262",{"41.0","","12.6","540","3940","37565","8820","",""}},
  {"B-17E",{"103.8","73.8","","317","","35000","31150","1100",""}},
  {"F-86E",{"37.0","","14.0","679","4760","47000","10555","",""}},
  {"MiG-15",{"33.1","36.3","","668","10500","51000","8820","",""}},
  {"Yak-9",{"32.8","","8.8","368","2400","32800","7055","",""}},
  {"B-29C",{"141.3","","27.8","357","","36000","","3250","135000"}},
  {"F-4E",{"38.4","62.8","","1386","61400","71000","28000","",""}},
  {"F-105D",{"34.9","","19.8","1226","34500","48500","27500","",""}},
  {"MiG-21MF",{"23.5","48.0","","1285","36090","59050","11464","",""}},
  {"MiG-17F",{"31.0","","11.0","711","12795","54460","9040","",""}},
  {"B-52",{"185.0","157.6","","665","","55000","480000","9000",""}},
 };
 constexpr char intro[]="What is the ";
 constexpr char divider[]=" of the ";
 if(prompt.compare(0,sizeof intro-1,intro)||prompt.back()!='?')return {};
 auto k=prompt.find(divider,sizeof intro-1);
 if(k==std::string::npos||k+sizeof divider>=prompt.size())return {};
 std::string metric=prompt.substr(sizeof intro-1,k-(sizeof intro-1));
 std::string name=prompt.substr(k+sizeof divider-1,prompt.size()-k-sizeof divider);
 for(const auto& a:table)if(name==a.type){
  for(int col=0;col<9;++col)if(metric==measures[col])return a.figure[col];
 }
 return {};
}

// The host owns input from boot until the intro has finished. Observe
// the question string and the text field directly, before any VGA fade.
// Only the normal keyboard handler supplies an answer. No game writes.
enum Phase {Off,Boot,Field,Titles,Done,Failed,MenuLoad};
struct Session {
 Phase phase=Off;
 bool advance=false,writing=false;
 int frame=0,next=0,releaseAt=0,entered=0;
 unsigned key=0,field=0;
 std::string answer;
 int lastSkip=-500;
 bool hangar=false;
 bool busy()const{return phase==Boot||phase==Field||phase==Titles||phase==MenuLoad;}
 bool settling()const{return phase==Done&&frame-lastSkip<15&&frame-entered<65;}
 bool skipAgain(unsigned k,bool down){
  if(!settling()||!(k==RETROK_SPACE||k==RETROK_ESCAPE||k==RETROK_RETURN))return false;
  if(down)lastSkip=frame;
  return true;
 }
 bool cover()const{return phase==Boot||phase==Field||phase==Failed||(phase==MenuLoad&&hangar)||(phase==Titles&&(hangar||frame-entered<8));}
 bool block(unsigned k,bool down){
  if(writing)return false;
  if(!busy())return skipAgain(k,down);
  if(down&&k!=RETROK_LSHIFT&&k!=RETROK_RSHIFT&&k!=RETROK_LALT&&k!=RETROK_RALT&&
     k!=RETROK_LCTRL&&k!=RETROK_RCTRL){advance=true;lastSkip=frame;}
  return true;
 }
 void stroke(unsigned k){
  writing=true;
  if(key)sendKey(key,false,true);
  if(k)sendKey(k,true,true);
  key=k;releaseAt=frame+2;next=frame+5;writing=false;
 }
 void tick(int now){
  frame=now;
  if(key&&(now>=releaseAt||phase==Done||phase==Failed||phase==MenuLoad)){int due=next;stroke(0);next=due;}
  if(!busy()||key)return;
  if(phase==MenuLoad){
   if(frame-entered>480){phase=Done;entered=frame;}
   return;
  }
  if(phase==Titles){
   if((advance||(hangar&&frame-entered>=155))&&frame>=next){stroke(RETROK_SPACE);next=frame+24;}
   return;
  }
  if(frame-entered>620){phase=Failed;return;}
  if(phase!=Field||frame<next||!field)return;
  auto* base=static_cast<const unsigned char*>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
  if(!base||retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)<field+8)return;
  auto* text=reinterpret_cast<const char*>(base+field);
  auto end=static_cast<const char*>(std::memchr(text,0,8));
  if(!end)return;
  size_t n=size_t(end-text);
  // Focus loss or a delayed keyboard poll cannot
  // advance the cursor. The next key follows the actual input length.
  if(n>answer.size()||std::memcmp(text,answer.data(),n))stroke(RETROK_BACKSPACE);
  else stroke(n==answer.size()?unsigned(RETROK_RETURN):unsigned(answer[n]));
 }
};
static Session session;
static constexpr uint16_t watch[]={0x0df3,0x0e0b,0x08d0,0x11f2};
static void observe(const uint8_t* ram,const uint16_t* r){
 auto& s=session;
 if(!s.busy()||s.phase==MenuLoad||!ram||!r||r[0]>0x9000||r[2]>0x9000)return;
 const auto* instruction=ram+16u*r[0]+r[1];
 if(r[2]-r[0]==0x1788&&r[12]>=0x54&&r[4]<=0x9000){
  unsigned address=16u*r[4]+r[12]-0x54;
  if(r[1]==0xdf3&&!std::memcmp(instruction,"\xb0\x46\x50\x8d\x5e\xac\xb8\xa0",8)){
   const auto* label=reinterpret_cast<const char*>(ram+address);
   auto end=static_cast<const char*>(std::memchr(label,0,82));
   if(end)s.answer=lookup(std::string(label,end));
  }
  if(r[1]==0xe0b&&!std::memcmp(instruction,"\x8d\x5e\xac\xe8\xea\xfe\x8d\x45",8)){
   if(s.answer.empty()){s.phase=Failed;return;}
   s.field=address;s.phase=Field;s.entered=s.frame;s.next=s.frame+6;
  }
 }
 if(r[2]-r[0]!=0x1788)return;
 if(r[1]==0x8d0&&!std::memcmp(instruction,"\x55\x8b\xec\x83\xec\x16\x81\x3e",8)){
  s.phase=Titles;s.entered=s.frame;s.next=s.frame+10;
 }
 if(r[1]==0x11f2&&!std::memcmp(instruction,"\x55\x8b\xec\x83\xec\x04\x57\x56",8)){s.phase=MenuLoad;s.entered=s.frame;}
}
} // namespace quiz
