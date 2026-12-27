// Flight Deck. Native text recognition and drawing for the English edition.
// GPL-2.0-or-later. No image pixels from the input go into the output.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <cmath>
#include "showplanes.h"
#include "chart.h"
namespace briefing {
using U=uint32_t;
using Text=std::string;
constexpr U jade=0x1c5d55,mint=0xaadbd3,white=0xffffff,grey=0x555555,red=0xff5555;
// Visible actions in the card's 320 by 200 coordinates, in scan order.
// "on" is the action taken by Enter. Tab moves the pointer independently.
enum class Action { Create, Conflict, Mission, Prev, Next, Exit, Confirm, Pointer, Locked, Tactics, Glare, SamPass };
struct Choice {int x,y,w,h;bool on;Text text;Action kind=Action::Create;int id=-1;};
inline std::vector<Choice> choices;
inline bool finishPage=false;
inline int mouseX=-1,mouseY=-1;
inline bool parkPointer=false;
static Text state;
inline bool quiz(){return state=="Aircraft question";}
inline bool logo(){return state=="Opening titles";}
inline const char* menu(){return state.c_str();}
inline bool map(){return state=="Map";}
inline bool isMap(const U* p){
 if(!p)return false;
 for(int x=0;x<320;x+=11)if(p[199*320+x]&0xffffff)return false;
 if(nav::live&&!nav::view.active)return false;
 if(nav::view.active){
  // The flight menu draws a continuous highlight across the top edge.
  // Test Flight adds Location and changes the spacing on the row below.
  int bar=0;
  for(int x=0;x<319;x+=7)bar+=(p[x]&0xffffff)==white;
  if(bar>36)return false;
  int ink=0;
  for(int y=100;y<181;y+=10)for(int x=3;x<320;x+=16)ink+=((p[y*320+x]&0xffffff)==0x71b600);
  if(ink<=140)return false;
  for(int y=99;y<190;y++)for(int x=0;x<320;++x)if((p[y*320+x]&0xffffff)==0x8a8a8a)return false;
  return true;
 }
 int green=0,other=0;
 for(int y=21;y<183;y+=7)for(int x=2;x<320;x+=7){
  auto c=p[y*320+x]&0xffffff;
  green+=c==0x71b600;
  other+=c!=0x71b600&&c!=0xaaaaaa&&c!=0xaa&&c!=white&&c!=grey&&c!=0;
 }
 if(green<900||other>13)return false;
 // A downhill view can fill the whole frame with the same green. Check
 // the north-up chart's cartographic ink as well as the ground colour.
 for(int i=0;i<199*320;++i){
  U c=p[i]&0xffffff;
  if(c==0x0000aa||c==0xaaaaaa)return true;
 }
 return false;
}
// The two proportional faces and the 4x6 status face are DeluxeFont
// resources in this particular English disk set. Validate the expanded
// sizes, pitch and glyph bounds before indexing their bitmap strips.
struct Letter{unsigned char c,w;unsigned char col[12];};
struct Font {
 int h,space;
 Letter ace{};
 std::vector<Letter> glyphs[256];
 bool load(int face){
  std::ifstream file(face?"2a.lib":"1b.lib",std::ios::binary);
  file.seekg(face==0?493:face==1?1614:907);
  U size=0;if(!file.read((char*)&size,4)||size!=(face==0?1356:face==1?1164:952))return false;
  unsigned char b[1356]={},ring[4096]={};
  unsigned n=0;
  auto add=[&](unsigned char k){ring[(4078+n)&4095]=k;b[n++]=k;};
  while(n<size){
   int flags=file.get();if(flags<0)return false;
   for(int j=1;j<256&&n<size;j*=2){
    int x=file.get();if(x<0)return false;
    if(j&flags)add(x);
    else{
     int y=file.get();if(y<0)return false;
     for(int z=0;z<3+(y&15)&&n<size;++z)add(ring[(x+16*(y&240)+z)&4095]);
    }
   }
  }
  int pitch=b[34];h=b[36];space=face==1?2:4;
  if(std::memcmp(b,"[DeluxeFont]",12)||556+pitch*h!=int(size)||h!=(face==2?6:8))return false;
  auto offset=[&](int i){return b[42+2*i]+256*b[43+2*i];};
  for(int c=22;c<127;c++){
   if(c<32&&(face!=0||c!=22))continue;
   int begin=offset(c),end=offset(c+1);
   if(begin>=end||end-begin>12||end>pitch*8)continue;
   Letter g{};g.c=c;
   for(int x=begin;x<end;x++){
    int v=0;for(int y=0;y<h;y++)v|=((b[556+y*pitch+x/8]>>(7-x%8))&1)<<y;
    if(v||g.w)g.col[g.w++]=v;
   }
   if(g.w<2)continue;
   if(c==22){ace=g;continue;}
   if(face==1&&c=='b')g.col[0]|=1;
   glyphs[g.col[0]].push_back(g);
  }
  for(auto& list:glyphs)std::stable_sort(list.begin(),list.end(),[](auto& a,auto& b){return a.w>b.w;});
  return true;
 }
};
static Font fonts[3];
static bool setup(){
 static const bool ready=[](){
  for(int i=0;i<3;++i)if(!fonts[i].load(i))return false;
  return true;
 }();
 return ready;
}
// DOS draws one to three full stops (2x2 ink each) below the date.
// Its Ace's Challenge tick is glyph 22 in the same DeluxeFont strip.
// Both come from the original menu, independent of the pilot's settings.
inline int missionPips(const U* p,int y){
 int n=0;
 for(int x:{235,232,229}){
  int ink=0;
  for(int j=0;j<2;++j)for(int i=0;i<2;++i)ink+=(p[(y+25+j)*320+x+i]&0xffffff)==jade;
  n+=ink>=3;
 }
 return n;
}
inline bool missionAce(const U* p,int y){
 auto& g=fonts[0].ace;
 if(g.w<5)return false;
 for(int x=0;x<g.w;++x){
  unsigned mask=0;
  for(int j=0;j<8;++j)mask|=unsigned((p[(y-1+j)*320+196+x]&0xffffff)==jade)<<j;
  if(mask!=g.col[x])return false;
 }
 return true;
}
inline bool helpUsed(const U* p){
 // The stock square occupies exactly 4 by 4 pixels in the last
 // few columns. Require a matching grey surround to exclude the pointer.
 for(int y=3;y<=8;++y)for(int x=310;x<=315;++x){
  U expected=(x==310||x==315||y==3||y==8)?0xaaaaaa:0;
  if((p[320*y+x]&0xffffff)!=expected)return false;
 }
 return true;
}
struct Run{int x,y,w,font,score;U ink;Text text;};
// For each baseline keep a moving strip of column masks. Look up all
// glyphs starting with the observed mask, longest first. Spacing, colour,
// and the position of screen furniture are separate from the text itself.
static void scan(std::vector<Run>& all,const U* p,U ink,int f,int top=0){
 auto& font=fonts[f];int height=font.h;
 unsigned char col[336]{};
 for(int y=0;y<height-1;y++)for(int x=0;x<320;x++)col[x]|=(((p[(top+y)*320+x]&0xffffff)==ink)<<(y+1));
 for(int y=top;y<=200-height;++y){
  for(int x=0;x<320;++x)
   col[x]=(col[x]>>1)|(((p[(y+height-1)*320+x]&0xffffff)==ink)<<(height-1));
  int x=0;
  while(x<320){
   if(!col[x]||col[x]==255){++x;continue;}
   int a=x,b=x,count=0,letters=0;
   Text s;
   while(x<320){
    int gap=0;
    while(x<320&&!col[x]&&gap<font.space+3){++x;++gap;}
    const Letter* hit=nullptr;
    for(auto&g:font.glyphs[col[x]])if(!std::memcmp(g.col,col+x,g.w)){hit=&g;break;}
    if(!hit)break;
    if(!s.empty()&&gap>=font.space)s+=' ';
    x+=hit->w;b=x;
    int c=hit->c;
    if(c=='0' && ((!s.empty()&&s.back()>='A'&&s.back()<='Z'&&s.back()!='F')||(!s.empty()&&s.back()>='a')))c='O';
    s+=char(c);
    letters+=((c>='A'&&c<='Z')||(c>='a'&&c<='z'));
    count+=((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z'));
   }
   if(b==a){x++;continue;}
   if(s.size()==1&&(s[0]=='0'||s[0]=='1'||s[0]=='2'||s[0]=='3'||s[0]=='4'||s[0]=='5'||s[0]=='6'||s[0]=='7'||s[0]=='8'||s[0]=='9'||s[0]=='?'))count=2;
   if((count==1&&(y==47||y==57||y==103))||count>=2||(count>=1&&b-a>=7)||s=="---"||s=="..."||s=="."||s=="?"||s=="P"){
    for(int j=0;j<int(s.size());++j)if(s[j]=='0'&&((j==0||s[j-1]<'0'||s[j-1]>'9')&&j+1<(int)s.size()&&s[j+1]>='A'&&s[j+1]<='z'))s[j]='O';
    all.push_back({a,y,b-a,f,count*16+letters*3+b-a,ink,s});
   }
  }
 }
}
static std::vector<Run> read(const U* p,bool question,bool film){
 std::vector<Run> all,kept;
 if(!setup())return kept;
 for(U c:{jade,mint,grey,white,red}){
  if(question&&c!=jade)continue;
  if(film&&c!=white&&c!=red)continue;
  if(!film&&c==red)continue;
  for(int f=0;f<3;f++){
   if(question&&f>0)continue;
   if(film&&f!=2)continue;
   if(f==2&&c!=grey&&c!=jade&&!film)continue;
   scan(all,p,c,f,film?139:0);
  }
 }
 std::sort(all.begin(),all.end(),[](auto&a,auto&b){return a.score>b.score;});
 for(auto& r:all){
  if(!question&&r.text=="."&&r.ink!=white&&r.ink!=grey)continue;
  if(r.text=="."&&r.font!=0)continue;
  if(r.font!=0 && r.text=="P")continue;
  if(r.text.rfind("WING LOADING (LBS/FT",0)==0)r.text="WING LOADING (lb/ft\xb2)";
  if(r.y==38&&r.text=="`Emil\"")r.text="\"Emil\"";
  bool overlap=false;
  for(auto& k:kept)if(r.x<k.x+k.w-1 && r.x+r.w-1>k.x && std::abs(r.y-k.y)<6){overlap=true;break;}
  if(!overlap)kept.push_back(r);
 }
 std::sort(kept.begin(),kept.end(),[](auto&a,auto&b){return a.y<b.y||(a.y==b.y&&a.x<b.x);});
 return kept;
}

// GDI draws into an independent 32-bit surface. Coordinates below are in
// game units so that buttons remain aligned with the unmodified hit areas.
constexpr U bg=0x0b1722, paper=0xe5eef0,quiet=0x94afbd,amber=0xffbc61,cyan=0x7ed8d6,plate=0x132a39,rule=0x254052;
struct Canvas {
 HDC dc{};
 HBITMAP bits{};
 HGDIOBJ prev{};
 U* image{};
 static COLORREF rgb(U c){return RGB(c>>16,c>>8,c);}
 Canvas(){
  dc=CreateCompatibleDC(nullptr);
  BITMAPINFO b{};auto& h=b.bmiHeader;h.biSize=sizeof h;h.biWidth=1280;h.biHeight=-800;h.biPlanes=1;h.biBitCount=32;
  bits=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&image,nullptr,0);
  if(bits&&dc){prev=SelectObject(dc,bits);SetBkMode(dc,TRANSPARENT);}
 }
 ~Canvas(){if(prev)SelectObject(dc,prev);if(bits)DeleteObject(bits);if(dc)DeleteDC(dc);}
 void box(int x,int y,int w,int h,U c){
  RECT rect{4*x,4*y,4*(x+w),4*(y+h)};
  SetDCBrushColor(dc,rgb(c));FillRect(dc,&rect,(HBRUSH)GetStockObject(DC_BRUSH));
 }
 void label(int x,int y,int w,const Text& s,U c,int size=30,bool bold=true,bool centre=false){
  if(s.empty()||w<=0)return;
  auto f=CreateFontW(-size,0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  auto last=SelectObject(dc,f);
  SetTextColor(dc,rgb(c));SIZE n{};
  GetTextExtentPoint32A(dc,s.data(),int(s.size()),&n);
  int width=std::min(int(n.cx),4*w);
  int left=4*x+(centre?(4*w-width)/2:0),top=y*4+14-n.cy/2;
  if(n.cx>width && width>0){
   int saved=SaveDC(dc);
   SetGraphicsMode(dc,GM_ADVANCED);XFORM transform{float(width)/n.cx,0,0,1,float(left),float(top)};
   SetWorldTransform(dc,&transform);TextOutA(dc,0,0,s.data(),int(s.size()));RestoreDC(dc,saved);
  }else TextOutA(dc,left,top,s.data(),int(s.size()));
  SelectObject(dc,last);DeleteObject(f);
 }
 void pointer(int x,int y){
  HBRUSH brush=CreateSolidBrush(rgb(paper));
  HPEN pen=CreatePen(PS_SOLID,3,rgb(bg));auto savedBrush=SelectObject(dc,brush),savedPen=SelectObject(dc,pen);
  POINT p[]={{0,0},{0,35},{10,27},{17,41},{24,37},{16,24},{29,24}};
  for(auto& a:p){a.x+=4*x;a.y+=4*y;}
  Polygon(dc,p,7);SelectObject(dc,savedPen);SelectObject(dc,savedBrush);DeleteObject(pen);DeleteObject(brush);
 }
 void button(int x,int y,int w,int h,const Text& s,bool active,int size=29){
  box(x,y,w,h,active?amber:rule);
  if(!active)box(x,y,w,h-1,plate);
  label(x+2,y+(h-7)/2,w-4,s,active?bg:paper,size,true,true);
 }
};
// The cards and the inspection table share the same geometry. DOS uses
// short and long designations, with different punctuation between pages.
static int model(const Text& name){
 using namespace showplanes::workshop;
 static constexpr std::pair<const char*,int> types[]={
  {"P51",51},{"FW190",90},{"F86",86},{"MIG15",15},{"F4",4},{"MIG21",21},
  {"ME109",Emil},{"BF109",Emil},{"ME110",Zerstorer},{"BF110",Zerstorer},
  {"ME163",Komet},{"ME262",Schwalbe},{"P47",Jug},{"B17",Fortress},{"YAK9",Yak},
  {"B29",Superfortress},{"MIG17",Fresco},{"F105",Thud},{"B52",Buff},{"L5",Sentinel}};
 Text key;
 for(char c:name)if(c!='-'&&c!=' '&&c!='.')key+=c>='a'&&c<='z'?char(c-32):c;
 for(auto& type:types)if(key.find(type.first)!=Text::npos)return type.second;
 return 0;
}
static void profile(Canvas& v,int id,int x,int y,int w,int h,bool oblique=false,bool reverse=false){
 if(id<=0||id>262)return;
 using namespace vc;
 static std::vector<Face> planes[263];
 auto& faces=planes[id];
 if(faces.empty())showplanes::build(faces,id);
 float angle=oblique?.73f:0.f,tilt=oblique?.36f:0.f;
 if(reverse)angle=3.14159265f-angle;
 float ca=std::cos(angle),sa=std::sin(angle),cp=std::cos(tilt),sp=std::sin(tilt);
 auto rotate=[&](Point p){
  float z=p.x*ca-p.z*sa;
  return Point{p.z*ca+p.x*sa,z*sp-p.y*cp,z*cp+p.y*sp};
 };
 float x0=1000,y0=1000,x1=-1000,y1=-1000;
 for(auto& f:faces)for(auto a:f.points){
  auto p=rotate(a);x0=std::min(x0,p.x);y0=std::min(y0,p.y);x1=std::max(x1,p.x);y1=std::max(y1,p.y);
 }
 if(x0>=x1||y0>=y1)return;
 // Compensate for the 320x200 image being presented at 4:3.
 float s=std::min(4*w/(x1-x0),4.8f*h/(y1-y0));
 auto project=[&](Point a){
  auto p=rotate(a);
  p.x=w*2+(p.x-(x0+x1)*.5f)*s;
  p.y=h*2+(p.y-(y0+y1)*.5f)*s/1.2f;
  return p;
 };
 std::vector<float> depth(w*h*16,-10000.f);
 GdiFlush();
 for(auto& f:faces)if(f.points.size()>=3){
  auto a=project(f.points[0]);
  for(unsigned n=2;n<f.points.size();n++){
   auto b=project(f.points[n-1]),c=project(f.points[n]);
   float bx=b.x-a.x,by=b.y-a.y,cx=c.x-a.x,cy=c.y-a.y,d=bx*cy-by*cx;
   if(std::abs(d)<.01f)continue;
   int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(4*w-1,int(std::max({a.x,b.x,c.x})));
   int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(4*h-1,int(std::max({a.y,b.y,c.y})));
   for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
    float u=((i+.5f-a.x)*cy-(j+.5f-a.y)*cx)/d,t=((j+.5f-a.y)*bx-(i+.5f-a.x)*by)/d;
    if(u<0||t<0||u+t>1)continue;
    auto& prior=depth[j*w*4+i];
    float z=a.z+u*(b.z-a.z)+t*(c.z-a.z);
    if(z>=prior){prior=z;v.image[(4*y+j)*1280+4*x+i]=f.rgb;}
   }
  }
 }
}
// A margin of the historic briefing card is reserved for the player's
// aircraft and the first two other types explicitly mentioned in the text.
// No guess about allegiance, objectives or quantity is needed.
static void recognition(Canvas& v,const std::vector<Run>& lines){
 struct Subject {int id;const char* name;};
 constexpr Subject tags[]={{51,"P-51D"},{90,"Fw 190"},{86,"F-86E"},{15,"MiG-15"},{4,"F-4E"},{21,"MiG-21"},
   {109,"Me-109E"},{110,"Me-110B"},{163,"Me-163B"},{262,"Me-262"},{47,"P-47D"},{17,"B-17E"},
   {9,"Yak-9"},{29,"B-29"},{117,"MiG-17F"},{105,"F-105D"},{52,"B-52"},{5,"L-5"}};
 int ids[3]={},count=0;
 for(auto& r:lines){
  if(r.x+r.w>249&&r.y>=32&&r.y<165)return;
  if(r.y==42&&r.x<76&&r.font==2&&model(r.text))ids[0]=model(r.text);
 }
 if(!ids[0])return;
 count=1;
 for(auto& r:lines)if(r.y>48&&r.y<166&&r.font==1){
  Text token;
  auto accept=[&](){
   int id=model(token);token.clear();
   if(id&&count<3&&id!=ids[0]&&id!=ids[1])ids[count++]=id;
  };
  for(char ch:r.text){
   if(ch==' '||ch==','||ch=='/'||ch=='.')accept();
   else token+=ch;
  }
  accept();
 }
 for(int j=0;j<count;j++){
  int y=34+j*44;
  v.box(251,y,59,41,plate);v.box(251,y,1,41,j?rule:amber);
  profile(v,ids[j],254,y+3,53,25,true);
  for(auto& tag:tags)if(tag.id==ids[j])
   v.label(252,y+31,57,j?Text(tag.name):Text("YOU   /   ")+tag.name,j?paper:amber,21,true,true);
 }
}
// Trace connected 1-pixel cartographic strokes into paths, then remove
// sub-pixel stair steps. Retain bends, forks and the intersections between
// roads and rivers. Each segment is measured in the 320x200 coordinate space.
static void chart(Canvas& v,const U* p){
 constexpr U land=0x163631,yellow=0xffff55;
 v.box(0,0,320,200,land);
 std::vector<int> roads,rivers,marker;
 for(int i=0;i<320*199;++i)switch(p[i]&0xffffff){
  case 0xaaaaaa:roads.push_back(i);break;
  case 0x0000aa:rivers.push_back(i);break;
  case grey:marker.push_back(i);break;
 }
 auto paths=[&](const std::vector<int>& set,U colour,int width){
  auto pen=CreatePen(PS_SOLID,width,Canvas::rgb(colour));auto old=SelectObject(v.dc,pen);
  std::vector<uint8_t> graph(320*200,0);
  constexpr int offset[]={1,321,320,319,-1,-321,-320,-319};
  auto same=[&](int x,int y,U ink){return unsigned(x)<320&&unsigned(y)<199&&(p[320*y+x]&0xffffff)==ink;};
  for(int i:set){
   int x=i%320,y=i/320;U ink=p[i]&0xffffff;
   for(int d=0;d<4;++d){
    int a=d==3?-1:d==2?0:1,b=d==0?0:1;
    if(!same(x+a,y+b,ink))continue;
    if(a&&b&&(same(x+a,y,ink)||same(x,y+b,ink)))continue;
    graph[i]|=1<<d;graph[i+offset[d]]|=1<<(d+4);
   }
  }
  std::vector<POINT> line,path;line.reserve(320);path.reserve(128);
  auto simplify=[&](auto&& recurse,int lo,int hi)->void{
   auto a=line[lo],b=line[hi];
   double dx=b.x-a.x,dy=b.y-a.y,limit=9*(dx*dx+dy*dy);
   int best=0;
   for(int j=lo+1;j<hi;++j){
    double z=(line[j].x-a.x)*dy-(line[j].y-a.y)*dx;
    if(z*z>limit){best=j;limit=z*z;}
   }
   if(best&&best-lo>0&&hi-best>0){recurse(recurse,lo,best);recurse(recurse,best,hi);}
   else path.push_back(b);
  };
  for(int pass=0;pass<2;++pass)for(int start:set){
   if(!graph[start]||(!pass&&(graph[start]&(graph[start]-1))))continue;
   while(graph[start]){
    int i=start;
    line.clear();path.clear();
    for(;;){
     line.push_back({4*(i%320)+2,4*(i/320)+2});
     if(!graph[i])break;
     int d=0;while(!(graph[i]&(1<<d)))++d;
     graph[i]^=1<<d;
     i+=offset[d];graph[i]^=1<<(d^4);
     if(graph[i]&(graph[i]-1)){line.push_back({4*(i%320)+2,4*(i/320)+2});break;}
    }
    path.push_back(line.front());
    for(int j=0;j+1<int(line.size());j+=256)simplify(simplify,j,std::min(j+256,int(line.size())-1));
    Polyline(v.dc,path.data(),int(path.size()));
   }
  }
  SelectObject(v.dc,old);DeleteObject(pen);
 };
 paths(roads,0x91a794,3);paths(rivers,0x4caec8,6);
 std::vector<Run> item;
 scan(item,p,yellow,2);scan(item,p,white,2);
 v.box(2,2,100,10,bg);v.label(5,3,94,"F9   MAP       + / -   Zoom       F1   Cockpit",quiet,20);
 if(marker.size()>=5&&marker.size()<70){
  // The aircraft marker blinks in the game. Its centre and longest ray
  // determine position and orientation even with Flight Info switched off.
  int pivot=marker.front(),score=0;
  for(int i:marker){
   int n=0;for(int j:marker)if(std::abs(i%320-j%320)<=1&&std::abs(i/320-j/320)<=1)++n;
   if(n>score){score=n;pivot=i;}
  }
  int x=pivot%320,y=pivot/320;float dx=0,dy=-1,longest=0;
  for(int i:marker){
   float a=x-i%320,b=y-i/320,len=a*a+b*b;
   if(len>longest){longest=len;dx=a;dy=b;}
  }
  float norm=4/std::sqrt(std::max(1.f,longest));dx*=norm;dy*=norm;
  auto point=[&](float a,float b){return POINT{LONG(x*4+2+a*dx-b*dy),LONG(y*4+2+a*dy+b*dx)};};
  POINT shape[]={point(7,0),point(2,1),point(-.5f,6),point(-2,6),point(0,1),point(-5,1),
     point(-6,3),point(-7,3),point(-6,0),point(-7,-3),point(-6,-3),point(-5,-1),
     point(0,-1),point(-2,-6),point(-.5f,-6),point(2,-1)};
  HPEN pen=CreatePen(PS_SOLID,3,Canvas::rgb(bg));auto old=SelectObject(v.dc,pen);
  auto brush=CreateSolidBrush(Canvas::rgb(amber));auto saved=SelectObject(v.dc,brush);
  Polygon(v.dc,shape,16);SelectObject(v.dc,saved);SelectObject(v.dc,old);DeleteObject(brush);DeleteObject(pen);
 }
 for(auto& r:item){
  if(r.text=="."||r.text=="...")continue;
  if(r.ink==white){
   v.box(r.x-11,r.y-1,9,8,amber);v.box(r.x-2,r.y-1,r.w+7,8,bg);
   if(r.text=="Home Base")v.label(r.x-11,r.y-1,9,"1",bg,24,true,true);
   v.label(r.x,r.y-1,r.w+5,r.text,paper,24);
  }else if(r.y==1&&r.x>132&&r.x<166){
   v.box(147,0,26,10,bg);v.label(147,1,26,r.text+"\xb0",amber,26,true,true);
  }else if(r.y==12&&r.x>120&&r.x<176){
   v.box(138,10,44,10,bg);v.label(138,11,44,r.text,paper,24,true,true);
  }else if(r.x>=270||r.y>180){
   int x=r.x>=270?272:0;
   v.box(x,r.y-1,48,6,bg);v.label(x+2,r.y-1,44,r.text,paper,20,true,true);
  }
 }
}
inline bool drawMap(const U* src,U* dest,int w,int h){
 if(!src||!dest||!setup()||!nav::view.active)return false;
 nav::Readout hud;
 if(nav::view.info){
  std::vector<Run> fields;
  scan(fields,src,0xffff55,2);
  for(auto& f:fields){
   if(f.text==".")continue;
   if(f.x>=270){
    if(f.y==1)hud.altitude=f.text;
    if(f.y==7)hud.speed=f.text;
    if(f.y==13)hud.load=f.text;
    if(f.y==187)hud.power=f.text;
    if(f.y==193)hud.climb=f.text;
   }else if(f.x<20&&f.y==193)hud.weapon=f.text;
  }
 }
 return nav::draw(dest,w,h,hud);
}
// Call on the host thread with a complete 320x200 XRGB image. On success
// out receives a new 1280x800 XRGB image. On failure it remains untouched.
// The cache stores the recognition input separately from the GDI surface.
inline void locatePointer(const U* p,int& mx,int& my){
 mx=my=-1;
 auto at=[&](int x,int y){return p[y*320+x]&0xffffffu;};
 // The game pointer is an eight-pixel bright edge, with a dark outline and
 // a growing grey triangle. Detect it independently of the page underneath.
 for(int y=1;y<=193&&mx<0;++y)for(int x=1;x<313;++x){
  if(at(x,y)!=white||at(x-1,y)!=0||at(x+1,y)!=0||at(x,y-1)!=0)continue;
  bool match=true;
  for(int j=1;j<7&&match;++j)match=at(x,y+j)==white&&at(x-1,y+j)==0&&
    at(x+j,y+j)==0xaaaaaa&&at(x+j+1,y+j)==0;
  if(match){mx=x;my=y;break;}
 }
}
inline bool draw(const U* p,U* out){
 static std::vector<Choice> priorChoices;
 static int cachedX=-1,cachedY=-1;
 static bool wasFinish=false;
 state.clear();finishPage=false;choices.clear();mouseX=mouseY=-1;
 if(!p||!out)return false;
 const bool mapping=isMap(p);
 if(mapping&&drawMap(p,out,1280,800)){state="Map";return true;}
 int a=0,b=0,j=0,filmstrip=0,title=0;
 for(int i=0;i<64000;++i){
  const U k=p[i]&0xffffff;
  a+=k==0xaaaaaa || k==0xbababa;b+=!k;j+=k==jade;title+=i>=320*41&&i<320*92&&i%320>=92&&i%320<119&&k!=0&&(k>>16)>((k>>8)&255)*3;
 }
 auto at=[&](int x,int y){return x<0||x>=320||y<0||y>=200?0:p[320*y+x]&0xffffff;};
 for(int x=40;x<288;x+=16)filmstrip+=(at(x,7)==0x3c3c59)+(at(x,135)==0x9292b6);
 bool film=filmstrip>=27&&a<2500,question=b>54000&&j>50,titles=b>48000&&title>900;
 if(!question&&!titles&&!film&&!mapping&&a<650)return false;
 static Canvas v;
 if(!v.prev)return false;
 static Text previous;
 static std::array<U,64000> last;
 bool changed=false;
#ifdef WORLD3
 static bool priorCampaign=false,priorGlare=false,priorSam=false;
 changed=campaign::active!=priorCampaign||priorGlare!=vc::sunGlare||priorSam!=vc::samPass;
 priorGlare=vc::sunGlare;priorCampaign=campaign::active;priorSam=vc::samPass;
#endif
 if(!changed&&!previous.empty()&&!std::memcmp(p,last.data(),sizeof last)){
  state=previous;finishPage=wasFinish;choices=priorChoices;mouseX=cachedX;mouseY=cachedY;std::copy_n(v.image,1280*800,out);return true;
 }
 if(mapping){
  if(!setup())return false;
  state="Map";wasFinish=false;priorChoices.clear();cachedX=cachedY=-1;chart(v,p);GdiFlush();
  std::copy_n(v.image,1280*800,out);std::copy_n(p,64000,last.begin());previous=state;return true;
 }
 int mx=-1,my=-1;
 if(!question&&!titles)locatePointer(p,mx,my);
 auto text=titles?std::vector<Run>():read(p,question,film);
 bool flight=false,custom=false,history=false,main=false,files=false,stats=false;
 bool save=false,about=false,test=false,tactics=false,credits=false,debrief=false;
 bool activity=false,fly=false;
 auto has=[&](const char* label){for(auto& r:text)if(r.text==label)return true;return false;};
 save=has("Save film as:");
 credits=has("Programmer")||has("Technical Director");
 about=has("CHUCK YEAGER'S AIR COMBAT");
 test=has("ARMAMENT:")||has("3D VIEW:")||has("SIDE VIEW:");
 tactics=has("THRUST/WEIGHT:")||has("MAX SPEED (MPH):");
 debrief=has("Stats")&&has("Done");
 activity=has("CHOOSE ACTIVITY");fly=has("Fly");
 int count=0;
 for(auto& r:text){
  if(r.y==2&&(r.text=="System"||r.text=="Graphics"))flight=true;
  if(r.text=="LOAD FILE"||r.text=="SAVE FILE")files=true;
  if(r.text=="CHOOSE ACTIVITY"||r.text=="CONFLICT SELECTION")main=true;
  if(r.text=="MISSION SELECTION")history=true;
  if(r.text.find("STATS")!=Text::npos)stats=true;
  if(r.y==42&&r.x==16)custom=true;
  if(r.score>42&&r.text!="..."&&r.text!=".")count++;
 }
 if(!titles&&!question&&!film&&!count)return false;
 if(save)state="Save film";
 else if(credits)state="Credits";
 else if(about)state="About";
 else if(test)state="Test flight";
 else if(tactics)state="Tactics";
 else if(debrief)state="Debrief";
 else if(titles)state="Opening titles";
 else if(question)state="Aircraft question";
 else if(film)state="Film playback";
 else if(files)state="Film files";
 else if(flight)state="Flight menu";
 else if(main)state=activity?"Choose activity":"Choose conflict";
 else if(custom)state="Create mission";
 else if(stats)state="Mission results";
 else if(history)state="Mission selection";
 else state="Briefing";
 const bool detail=state=="Briefing"&&has("Tactics");
 if(detail||history||(main&&!activity)||tactics){mouseX=mx;mouseY=my;}
 finishPage=(stats||debrief)&&!custom&&has("Done");
 v.box(0,0,320,200,bg);
 if(!flight&&!film&&!credits){
  v.box(10,10,2,6,amber);v.label(15,9,118,"FLIGHT DECK     /     AIR COMBAT",quiet,21);
  if(!files)v.box(10,20,300,1,plate);
#ifdef WORLD3
  if(campaign::active){
   v.box(9,8,119,11,plate);
   v.label(11,9,115,campaign::saveError?"CAMPAIGN SAVE FAILED":"CAMPAIGN   /   "+std::to_string(campaign::completed())+" OF 50 ACES",amber,23,true);
  }
#endif
  if(custom||history||detail||tactics)
   v.label(129,9,183,"CLICK   Select        ENTER   Confirm        ESC   Back",quiet,22);
  else if(stats||debrief||test)
   v.label(129,9,183,finishPage?"TAB   Move pointer      SPACE   Click      ENTER / ESC   Done":"TAB   Move pointer        SPACE   Click        ENTER   Confirm",quiet,22);
 }
 if(titles){
  v.label(0,65,320,"ELECTRONIC ARTS   /   1991",amber,27,true,true);
  v.label(0,87,320,"Chuck Yeager's",paper,60,true,true);
  v.label(0,108,320,"AIR COMBAT",paper,78,true,true);
 }else if(question){
  v.label(0,129,320,"Type your answer from the manual and press Enter.",quiet,26,false,true);
  v.label(0,56,320,"AIRCRAFT QUESTION",amber,25,true,true);
  v.box(104,101,112,16,plate);v.box(104,116,112,1,cyan);
  for(auto& r:text)if(r.y<99)v.label(8,r.y-9,304,r.text,paper,37,true,true);
   else v.label(r.x,105,r.w+1,r.text,cyan,33);
  for(int x=95;x<222;x++)if(at(x,104)==white){v.box(x,105,1,8,cyan);break;}
 }else{
  if(credits){
   v.label(16,22,108,"AIR COMBAT",paper,55);
   v.label(16,41,108,"ORIGINAL TEAM   /   1991",amber,24);
   v.button(271,182,43,14,"OK",true);
  }
  if(save){
   v.box(116,43,88,16,plate);
   v.label(40,72,240,"Enter a filename and press Enter. Esc cancels.",quiet,26,false,true);
   for(int i=120;i<204;i++)if(at(i,47)==white&&at(i,54)==white){v.box(i,47,1,8,amber);break;}
  }
  if(about){v.label(126,57,15,"\xa9",paper,30,true,true);v.label(0,82,320,"Press Enter to return to the flight.",quiet,26,false,true);}
  if(main){
   v.label(167,79,139,"Chuck Yeager's",quiet,36);
   v.label(167,94,139,"AIR COMBAT",paper,60);
   v.label(167,113,139,activity?"Use the arrows and Enter to choose.":"Click a conflict or use arrows and Enter.",cyan,24,false);
   if(!activity){
    const char* conflicts[]={"World War II","Korea","Vietnam"};
    for(int i=0;i<3;++i){
     int row=88+30*i;
     bool on=at(12,row)==0||at(13,row)==0x494949||at(30,row)==0x797979;
     choices.push_back({12,row-7,130,14,on,conflicts[i],Action::Conflict,i});
    }
    choices.push_back({6,171,44,14,false,"Exit",Action::Exit});
   }
  }
  auto unavailable=[&](int x,int w,const char *s){
   v.label(x,174,w,s,0x617783,27,true,true);
  };
  if(custom){
   mouseX=mx;mouseY=my;
   // A solitary full stop is a real choice between groups of aircraft.
   // Detect the paired bevels first, so the same glyph in the scenery
   // does not become a button. The bottom and top edges are complementary,
   // allowing for the DOS pointer covering one end of either edge.
   bool stopButton=false;
   for(int y=75;y<=149;y++){
    for(int x=21;x<240;){
     U hi=at(x,y);
     if(hi!=white&&hi!=0x494949){++x;continue;}
     U lo=hi==white?0x494949:white;
     int left=x,both=0;
     while(x<240&&(at(x,y)==hi||at(x,y+12)==lo)){
      both+=at(x,y)==hi&&at(x,y+12)==lo;++x;
     }
     int width=x-left;
     if(width<25||both<width-12)continue;
     bool on=hi!=white;
     Text label;
     for(auto& r:text)if(r.y==y+3&&r.x>=left&&r.x<x&&r.font==0){
      if(!label.empty())label+=" ";
      label+=r.text;
     }
     if(mx>=left-8&&mx<x&&my>=y-10&&my<y+13)
      for(auto& old:priorChoices)if(old.y==y&&std::abs(old.x-left)<=1&&std::abs(old.w-width)<=1)
       label=old.text;
     if(left==110&&(width==41||width==42)){
      width=42;
      if(y==102)label=".";
      if(y==117)label="and";
     }
     if(label=="mediocr"&&left==97&&y==102)label="mediocre";
     if(label.empty())continue;
     choices.push_back({left,y,width,13,on,label});
     v.button(left,y,width,13,label=="."?"":label,on);
     if(label=="."){
      // Use a larger, centred stop and explain the punctuation below.
      int cx=left*4+width*2,cy=y*4+26;
      auto brush=CreateSolidBrush(Canvas::rgb(on?bg:paper));
      auto saved=SelectObject(v.dc,brush),pen=SelectObject(v.dc,GetStockObject(NULL_PEN));
      Ellipse(v.dc,cx-7,cy-7,cx+7,cy+7);
      SelectObject(v.dc,pen);SelectObject(v.dc,saved);DeleteObject(brush);
      stopButton=true;
     }
    }
   }
   if(stopButton){
    v.label(20,137,222,"Choose the full stop to end the list.",cyan,26,true,true);
    v.label(20,147,222,"Choose \"and\" to add more aircraft.",quiet,24,false,true);
   }
   auto action=[&](int x,int w,const char* name,bool enabled,bool on){
    // During direct picking the game's own pointer can cover part of
    // Back Up or Done. Keep a known live button only under that pointer.
    if(!enabled&&parkPointer&&mx>=x-7&&mx<x+w&&my>=160&&my<184)
     for(auto& q:priorChoices)if(q.x==x&&q.y==171&&q.text==name){enabled=true;break;}
    if(!enabled){unavailable(x,w,name);return;}
    choices.push_back({x,171,w,13,on,name});v.button(x,171,w,13,name,on);
   };
   action(11,132,"Back Up",has("Back Up"),false);
   action(159,42,"Exit",true,false);
   action(207,42,"Done",has("Done"),has("Done"));
  }
  if(stats||debrief){
   if(!has("Debrief"))unavailable(11,88,"Debrief");
   if(!has("Stats"))unavailable(106,88,"Stats");
  }
  if(stats)for(int y:{82,134})v.box(15,y,225,1,plate);
  if(history){
   // Tabbing to Tactics leaves the DOS pointer over the Next Page
   // caption on return. Read the page number independently of that ink.
   bool prev=has("Previous Page"),next=has("Next Page");
   for(auto& r:text)if(r.y<47&&r.x>=190){
    int n,total;
    if(std::sscanf(r.text.c_str(),"PAGE %d OF %d",&n,&total)==2&&n>=1&&n<=total&&total<=50){
     prev=n>1;next=n<total;break;
    }
   }
   auto page=[&](int x,const char *caption,Action action,bool enabled){
    if(!enabled){unavailable(x+1,89,caption);return;}
    choices.push_back({x,171,91,14,false,caption,action});
    v.button(x+1,171,89,13,caption,false);
   };
   page(10,"Previous Page",Action::Prev,prev);
   page(106,"Next Page",Action::Next,next);
   v.button(207,171,42,13,"Exit",false);
   choices.push_back({205,171,45,14,false,"Exit",Action::Exit});
  }
  if(detail){
   recognition(v,text);
   choices.push_back({10,171,81,14,false,"Difficulty",Action::Pointer});
   choices.push_back({95,171,57,14,false,"Tactics",Action::Pointer});
   choices.push_back({156,171,44,14,false,"Exit",Action::Exit});
   choices.push_back({206,171,44,14,true,"OK",Action::Confirm});
  }
  if(test){
   v.button(11,171,32,13,"Prev",false,24);
   v.button(49,171,32,13,"Next",false,24);
   if(!fly)unavailable(207,41,"Fly");
   v.box(11,61,135,65,plate);
   int id=0;for(auto& r:text)if(r.y==38&&model(r.text))id=model(r.text);
   if(id)profile(v,id,32,65,108,50,has("3D VIEW:"));
   else{
    v.label(32,86,98,"AIRCRAFT DATA",cyan,32,true,true);
    v.label(32,99,98,fly?"Available to fly":"Display aircraft",quiet,22,false,true);
   }
  }
  if(tactics){
   int xpos[]={11,55,109,153};
   const char *dirs[]={"Left","Right","Up","Down"};
   for(int i=0;i<4;i++){
    choices.push_back({xpos[i],171,38,13,false,dirs[i],Action::Tactics,i});
    v.button(xpos[i],171,38,13,dirs[i],false,24);
   }
   choices.push_back({207,171,42,13,false,"Back",Action::Exit});
   v.button(207,171,42,13,"Back",false,24);
   for(auto& r:text)if(r.y==37&&r.font==0){
    const bool left=r.x<128;
    int x=left?10:150;
    v.box(x,33,121,52,plate);
    v.label(x+3,35,115,r.text,amber,30,true,true);
    v.label(x+3,45,115,left?"LEFT / RIGHT":"UP / DOWN",quiet,19,false,true);
    profile(v,model(r.text),x+4,53,113,30,false,left);
   }
   for(int y=89;y<=117;y+=7){
    if(at(131,y+2)==jade)v.label(131,y,10,"<",amber,24,true,true);
    if(at(154,y+2)==jade)v.label(147,y,10,">",amber,24,true,true);
   }
  }
  if(custom)v.label(14,28,200,"CREATE MISSION",amber,23);
  if(history)for(int y:{51,89,127}){
   int row=(y-51)/38,id=row;
   // The last page may contain a single record. DOS still draws its
   // empty recesses, but there is no national insignia or date there.
   int edge=0;
   for(int i=21;i<=45;++i)edge+=at(i,y+3)==0||at(i,y+3)==0xebebeb;
   if(edge<10&&!missionPips(p,y))continue;
   bool open=true,ace=missionAce(p,y);
#ifdef WORLD3
   id=campaign::missionRow(row);
   if(campaign::active){
    if(id<0)continue;
    open=campaign::accessible(id);ace|=campaign::career[id]==3;
   }
#endif
   bool chosen=at(21,y+3)==0||at(22,y+4)==0x494949;
   choices.push_back({15,y-3,290,34,chosen,"Mission "+std::to_string(row+1),open?Action::Mission:Action::Locked,id});
   v.box(15,y-3,230,34,plate);v.box(15,y-3,2,34,chosen?amber:rule);
   v.label(18,y+9,33,std::to_string(1+(y-51)/38),chosen?amber:quiet,42,true,true);
   int count=missionPips(p,y);
   {
    const char* rating[]={"","Easy","Moderate","Hard"};
    v.box(248,y-3,57,34,plate);
    for(int i=0;i<3;++i)v.box(253+i*6,y+3,4,4,i<count?amber:rule);
    v.label(253,y+10,48,rating[count],paper,26);
    if(ace){
     auto pen=CreatePen(PS_SOLID,5,Canvas::rgb(cyan));
     auto previous=SelectObject(v.dc,pen);
     int top=4*(y+21);
     POINT tick[]={{1012,top+8},{1019,top+15},{1033,top}};
     Polyline(v.dc,tick,3);SelectObject(v.dc,previous);DeleteObject(pen);
     v.label(260,y+19,41,"ACE",cyan,23);
    }else v.label(253,y+19,48,open?"Available":"Locked",open?cyan:amber,23);
   }
  }
  if(film){
   v.box(31,7,258,129,plate);
   v.label(213,141,85,"BRT      CTR      CLR",quiet,20);
   // The software pointer can hide the text of the button under it.
   // These six controls have fixed positions on every film deck.
   v.button(265,165,36,10,"LOAD",false,22);
   v.button(265,176,36,10,"SAVE",false,22);
   v.button(265,187,36,10,"EXIT",false,22);
   v.button(213,168,18,10,"IN",false,22);
   v.button(213,179,18,10,"OUT",false,22);
   v.button(142,183,59,10,"NEXT TARGET",false,22);
   v.box(100,144,66,1,rule);
   int end=0;for(int x=101;x<165;x++)if(at(x,143)==red||at(x,144)==red)end=x;
   if(end)v.box(100,144,end-99,1,amber);
   v.label(32,68,256,"REVIEW FILM",quiet,35,true,true);
   int i=0;
   for(auto s:{"Stop","Slow","Play",">>"}){v.button(43+15*i++,163,14,10,s,false,18);}
   i=0;for(auto s:{"<<<","<<","-1","+1",">>",">>>"})v.button(27+15*i++,177,14,10,s,false,19);
  }
  if(files){
   bool filmName=false;for(auto& f:text)if(f.y==57)filmName=true;
   if(!filmName)v.label(108,57,104,"No reel selected",quiet,26,true,true);
   v.label(15,121,290,filmName?"Use the up and down arrows to choose a reel.":"Save a film from the flight menu to review it here.",quiet,26,false,true);
   v.label(15,134,290,filmName?"Enter loads the film. Esc returns.":"Press Esc to return.",paper,26,false,true);
   v.button(138,35,44,14,"Up",false);v.button(138,71,44,14,"Down",false);}
  if(flight){
   v.box(0,0,320,12,plate);
   v.label(229,2,40,"ESC  Back",quiet,22,true,true);
   #ifdef WORLD3
   choices.push_back({6,181,68,14,false,"Sun glare",Action::Glare});
   v.box(6,181,68,14,plate);v.box(6,181,1,14,vc::sunGlare?cyan:quiet);
   v.label(8,184,64,vc::sunGlare?"Sun glare   ON    Alt+G":"Sun glare   OFF    Alt+G",vc::sunGlare?cyan:quiet,22,true,true);
   choices.push_back({78,181,139,14,false,"SAM launches",Action::SamPass});
   v.box(78,181,139,14,plate);v.box(78,181,1,14,vc::samPass?cyan:quiet);
   v.label(80,184,135,vc::samPass?"Vietnam SAMs  (visual only)   ON    Alt+J":"Vietnam SAMs  (visual only)   OFF    Alt+J",vc::samPass?cyan:quiet,22,true,true);
   if(campaign::active){
    v.box(221,181,95,14,plate);v.box(221,181,1,14,amber);
    v.label(224,184,90,"Campaign   /   Help restricted",amber,22,true,true);
    if(!helpUsed(p))v.label(268,2,50,"Campaign",cyan,22,true,true);
   }
#endif
   if(helpUsed(p)){
    v.box(275,4,4,4,amber);
    v.label(282,2,36,"Help used",amber,22);
   }
  }
  int first=320;
  if(flight)for(auto& r:text)if(r.y==15)first=std::min(first,r.x);
  for(auto& r:text){
   int x=r.x,y=r.y,w=r.w;
   if(tactics&&y==37&&r.font==0)continue;
   if((history||tactics)&&y>=164)continue;
   if(custom&&y>=75&&r.font==0)continue;
   if(r.text=="."||(!custom&&r.text=="...")||(flight&&r.font!=0))continue;
   if(film&&y<139)continue;
   if(film&&y>=165&&y<191&&!(r.ink==red&&y==171))continue;
   bool on=r.ink==mint||r.ink==white;
   if(!on&&!flight&&r.font==0&&y>55){
    int centre=x+w/2;
    for(int k=centre-x+2;k<85&&!on;++k)for(int delta=-2;delta<=2&&!on;++delta){
     int l=centre-k,h=centre+k+delta;
     on=at(l-2,y+3)==white&&at(h+2,y+3)==0x494949&&at(l+2,y+3)==r.ink&&at(h-2,y+3)==r.ink&&at(l,y+3)==r.ink&&at(l,y+2)==r.ink&&at(l,y+4)==r.ink&&at(l+1,y+3)==r.ink&&at(l-1,y+3)!=r.ink&&
        at(h,y+3)==r.ink&&at(h,y+2)==r.ink&&at(h,y+4)==r.ink&&at(h-1,y+3)==r.ink&&at(h+1,y+3)!=r.ink;
    }
   }
   bool heading=(y<=44||(main&&y==62))&&!flight&&!film&&r.font==0;
   if(heading){v.label(x-3,y,w+6,r.text,amber,32,true,true);continue;}
   if(flight){
    if(on)v.box(x-2,y-1,w+3,10,amber);
    if(first==83&&x==83&&(y==92||y==103))v.label(121,y,10,">",cyan,27,true,true);
    if(y>=15&&x<=first+1&&at(first-8,y+4)==r.ink){
     v.box(first-8,y+1,6,6,cyan);v.box(first-6,y+3,2,2,bg);
    }
    v.label(x,y,w+2,r.text,on?bg:paper,29);
   }else if(film){
    if(y==171)v.button(138,169,67,10,r.text,true,21);
    else v.label(x,y,w+2,r.text,r.ink==red?amber:quiet,21);
   }else if(main&&y<170)v.button(12,y-3,130,14,r.text,on);
   else if(files&&y==57)v.button(112,53,94,15,r.text,true);
   else if(save||about)v.label(x,y,w+1,r.text,paper,30);
   else if(r.font==0&&y>48&&(!history||y>161)&&r.text!="..."){
    if(y==174){
     int l=x,h=x+w-1;
     while(l>0&&at(l,177)!=white&&x-l<80)--l;
     while(h<254&&at(h,177)!=0x494949&&h-(x+w)<80)++h;
     if(l>0&&h<254&&h-l>=w&&h-l<140){v.button(l,171,h-l+1,13,r.text,on);continue;}
    }
    int width=custom&&y<164?(w<40?43:w+5):w+8;
    v.button(x+(w-width)/2,y-3,width,13,r.text,on);
   }else v.label(x,y,w+1,r.text,r.font==2?(test||tactics?paper:quiet):r.font==0?cyan:stats&&x>120?cyan:paper,r.font==2?23:29,r.font!=1);
  }
 }
 if(mx>=0&&!(custom&&parkPointer))v.pointer(mx,my);
 wasFinish=finishPage;priorChoices=choices;cachedX=mouseX;cachedY=mouseY;
 GdiFlush();std::copy_n(v.image,1280*800,out);std::copy_n(p,64000,last.begin());previous=state;return true;
}
}
