// Flight Deck 6.2 • read-only navigation displays for the English edition.
// GPL-2.0-or-later
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
#include <cstdio>
#include <cstring>
#include "world.h"
#include "showplanes.h"
bool readPanelImage(const std::string&,const std::string&,std::vector<uint32_t>&,int,int);
namespace briefing {
// All coordinates and widths in the public data below are in VGA units.
// These addresses belong to two distinct views. E6A6 samples the F9 chart
// after the DOS camera is clamped. CDA4 receives individual Shift+1 blips
// after the game's visibility, range, refresh and altitude tests.
constexpr uint16_t watch[]={0xe6a6,0xe849,0xe590,0xe1b3,0xce89,0xcda4,0xcde2,0x498c};
struct Dot {int x=0,y=0,r=1;uint32_t rgb=0;};
struct Inset {
 int x=0,y=0,w=0,h=0,zoom=0;
 bool visible=false;
 std::vector<Dot> dots;
 Dot own;
 int slot=-1;
};
inline Inset inset;
namespace nav {inline Inset pending;}
namespace nav {
using C=uint32_t;
constexpr C navy=0x0b1822,petrol=0x173342,cream=0xf3f6e9,turquoise=0x81f2da,gold=0xffbd5b,
            muted=0xa0bcc5,edge=0x395968,land=0x173b40;
constexpr double pi=3.14159265358979323846;
inline int word(const uint8_t* p){return p[0]+p[1]*256;}
inline int32_t coord(const uint8_t* p){return int32_t(uint32_t(word(p))|(uint32_t(word(p+2))<<16));}
struct Pt {float x,y;};
struct Stroke {Pt from,to;bool river;};
struct Waypoint {Pt p;int number;std::string label;bool current;};
struct Vertex {Pt p;float h;};
struct Triangle {Vertex a,b,c;};
struct Chart {
 bool active=false,info=false;
 unsigned serial=0;
 int zoom=0,step=0;
 double east=0,north=0,sx=0,sy=0;
 Pt own{};
 int slot=-1;
 float heading=0;
 std::vector<Stroke> lines,strips;
 std::vector<Pt> airports;
 std::vector<Triangle> hills;
 std::vector<Waypoint> symbols;
 Pt project(double x,double z)const{
  return {float(159.5+(x-east)*sx),float(99.5+(north-z)*sy)};
 }
};
inline Chart view,next;
// Panning is local to the chart. The live F9 view, not this offset,
// remains the simulation's camera and supplies the normal six zoom levels.
struct Browse {
 double dx=0,dz=0;
 bool dragging=false;
 int extra=0;
 void pan(double x,double y){
  if(!view.active||view.sx<=0||view.sy<=0)return;
  dx=std::clamp(dx-x/view.sx,-3.e8,3.e8);
  dz=std::clamp(dz+y/view.sy,-3.e8,3.e8);
 }
};
inline Browse browse;
inline bool live=false;
// The chart contains roads and rivers. The original active cell lists carry
// a second useful layer: relief, runways and aerodrome positions. Read their
// rotation and scale in the same units as the flight scene and project the
// native library vertices. There are no generated hills or invented names.
inline void ground(Chart& m,const uint8_t* ram,const uint8_t* d){
 if(!world::loaded)return;
 int map=word(d+0xe820);if(!map||map>65504)return;
 int pool=word(d+0xe840),cells=word(d+map+14);
 if(!pool||pool>0x9000||!cells||cells>0x9000||word(d+map+10)!=pool)return;
 int w=word(d+map+4),h=word(d+map+6),base=word(d+map+8);
 if(!w||!h||w>32||h>32||base+4*w*h>65536)return;
 std::array<uint8_t,8192> seen{};
 auto table=ram+pool*16;
 int total=0;
 for(int c=0;c<w*h;++c){
  for(int k=word(ram+16*cells+base+4*c);k&&k<=65512;k=word(table+k+4)){
   if(++total>4096)return;
   if(seen[k>>3]&(1<<(k&7)))break;
   seen[k>>3]|=1<<(k&7);
   auto obj=table+k;if(!(obj[2]&1))continue;
   int id=word(obj);
   if(id!=0x4d00&&id!=0x9e6c&&id!=0x8e22&&id!=0x8ef6)continue;
   auto x=coord(obj+6),z=coord(obj+14);
   Pt centre=m.project(x,z);
   if(centre.x<-360||centre.x>680||centre.y<-360||centre.y>560)continue;
   if(id==0x4d00){m.airports.push_back(centre);continue;}
   auto model=world::findModel(id);
   if(!model||d[id+12]>6)continue;
   auto& points=model->vertices[0];
   if(points.size()>32||points.empty())continue;
   double yaw=(obj[2]&2)?0:int16_t(word(obj+18))*pi/1440.;
   double scale=1<<d[id+12],co=std::cos(yaw)*scale*256,si=std::sin(yaw)*scale*256;
   Vertex p[32];int size=0;
   for(auto& a:points){
    p[size++]={m.project(x+co*a.x-si*a.z,z+si*a.x+co*a.z),float(a.y*scale)};
   }
   if(id==0x9e6c){
    if(size>=4){
     auto mid=[&](int i,int j){return Pt{(p[i].p.x+p[j].p.x)*.5f,(p[i].p.y+p[j].p.y)*.5f};};
     m.strips.push_back({mid(0,1),mid(2,3),false});
    }
    continue;
   }
   int off=word(d+id+20),seg=word(d+id+38);
   if(seg>0x9000)continue;
   if(seg)off=word(d+id+36);
   auto b=seg?ram+seg*16:d;
   if(!off||off>0xffc0||b[off+1]!=size||b[off]>32)continue;
   int n=b[off];off+=14;
   for(int i=0;i<n&&off<0xffc0;i++){
    auto rec=b+off;
    if((rec[0]&7)==1){off+=7;continue;}
    if((rec[0]&7)!=0||rec[6]>24||rec[6]<3)break;
    auto ix=rec+7;
    for(int j=2;j<rec[6];++j){
     if(ix[0]>=size||ix[j-1]>=size||ix[j]>=size)break;
     auto a=p[ix[0]],b=p[ix[j-1]],c=p[ix[j]];
     if(a.h>0||b.h>0||c.h>0)m.hills.push_back({a,b,c});
    }
    off+=7+rec[6];
   }
  }
 }
}
inline void begin(const uint8_t* ram,const uint8_t* d){
 auto& m=next;
 m.active=false;
 int n=word(d+0xf134),table=word(d+0x2f88)*16;
 int own=word(d+0xc2)*16+word(d+0xc0);
 int shift=word(d+0xe836),mag=word(d+0xd8a0);
 if(word(d+0xc320)!=12||n<=0||n>400||table<0x1000||table+10*n>0xa0000||
    own<0x1000||own+20>0xa0000||shift<6||shift>9||mag<7||mag>12||
    word(d+0xe634)!=159||word(d+0xe636)!=99)return;
 // The DOS projector uses the high words of the real coordinates and
 // scales them by 5 / 2^(10 - E836). Keep the fraction before rasterising.
 m.east=coord(d+0xe822);m.north=coord(d+0xe82a);
 m.sx=m.sy=5.0/(65536*(1<<(10-shift)));
 if(d[0x676])m.sx*=coord(d+0x672)/65536.0;
 else if(d[0x677])m.sy*=coord(d+0x66e)/65536.0;
 if(!(m.sx>0&&m.sy>0&&m.sx<.001&&m.sy<.001))return;
 if(!view.active)browse={};
 if(mag!=12)browse.extra=0;
 m.east+=browse.dx;m.north+=browse.dz;
 m.sx*=1<<browse.extra;m.sy*=1<<browse.extra;
 m.slot=d[0xc31a]; // Pilot slot, independent of the selected target.
 m.own=m.project(coord(ram+own+6),coord(ram+own+14));
 m.heading=float((2880-word(ram+own+18)%2880)%2880)/8;
 m.info=d[0xb0]!=0;
 m.zoom=1<<(mag-7+browse.extra);m.step=shift;
 m.lines.clear();m.symbols.clear();m.strips.clear();m.airports.clear();m.hills.clear();ground(m,ram,d);
 for(int i=0;i<n;++i){
  const auto p=ram+table+10*i;
  int kind=p[0];if(kind!=0&&kind!=2)continue;
  // The game's own chart index contains one midpoint and one bearing
  // per road or water section. Bearings are stored in two-degree steps.
  double theta=p[1]*(pi/90),half=word(d+0x2f8a+2*kind);
  double dx=std::round(-half*std::sin(theta))*256;
  double dz=std::round(half*std::cos(theta))*256;
  double x=coord(p+2),z=coord(p+6);
  Pt a=m.project(x+dx,z+dz),b=m.project(x-dx,z-dz);
  if(std::max(a.x,b.x)<-3||std::min(a.x,b.x)>323||std::max(a.y,b.y)<-3||std::min(a.y,b.y)>203)continue;
  m.lines.push_back({a,b,kind==2});
 }
 m.active=true;m.serial=view.serial+1;
}
inline void waypoint(const uint8_t* ram,const uint8_t* d,const uint16_t* r){
 // The game has resolved the destination, including any moving target,
 // and checked the map bounds by the time it issues the marker.
 unsigned sp=unsigned(r[4])*16+r[12];
 if(!next.active||sp<22||sp>0xa0000)return;
 auto frame=ram+sp;
 int k=word(frame-2);
 if(k>=word(d+0xef90)||k>=32)return;
 Pt p=next.project(coord(frame-22),coord(frame-14));
 const auto s=d+0xb571+44*k;
 std::string text;
 for(int j=0;j<30&&s[j]>=32&&s[j]<127;++j)text+=char(s[j]);
 next.symbols.push_back({p,k+1,text,k==word(d+0xef92)});
}
}
inline void observe(const uint8_t* ram,const uint16_t* r,const uint32_t* palette){
 using namespace nav;
 if(!ram||!r||r[2]>=0x9000)return;
 int bank=r[2]-r[0];
 if(bank!=0x2bb9&&bank!=0x3b48)return;
 auto d=ram+r[2]*16;
 if(bank==0x2bb9){
  live=true;
  if(r[1]==0xe6a6)begin(ram,d);
  else if(r[1]==0xe849)waypoint(ram,d,r);
  else if(r[1]==0xe590&&next.active){std::swap(next,view);next.active=false;}
  else if(r[1]==0x498c&&word(d+0xc320)!=12)view.active=false;
  if(!(d[0xf1cb]&4))inset.visible=false;
  return;
 }
 if(r[1]==0xe1b3){if(!(d[0xf1cb]&4))inset.visible=false;return;}
 if(word(d+0x3259)!=0xca16||d[0x3256]!=1)return;
 if(r[1]==0xce89){
  // CDA4 runs once for each visible return. Reuse the previous display
  // list's storage without limiting the number of simultaneous contacts.
  pending.dots.clear();pending.visible=false;pending.w=0;
  int x=word(d+0x3236),y=word(d+0x3238),mag=word(d+0x3234);
  if(x<4||x>252||y<11||y>141||word(d+0x323a)!=64||word(d+0x323c)!=48||mag<8||mag>11)return;
  pending.x=x-4;pending.y=y-11;pending.w=72;pending.h=70;pending.zoom=1<<(11-mag);
 }else if(r[1]==0xcda4&&pending.w&&palette){
  pending.dots.push_back({word(d+0x3261),word(d+0x3263),r[7]?2:1,palette[r[6]&255]&0xffffffu});
 }else if(r[1]==0xcde2&&pending.w){
  pending.slot=d[0xc31a];
  pending.own={word(d+0x323e),word(d+0x3240),1,0xffffff};
  pending.visible=true;std::swap(inset,pending);pending.w=0;
 }
}

namespace nav {
inline C blend(C a,C b,float k){
 if(k<=0)return a;
 if(k>=1)return b;
 auto f=unsigned(k*256),g=256-f;
 return ((((a&0xff00ff)*g+(b&0xff00ff)*f)&0xff00ff00)|
         (((a&0xff00)*g+(b&0xff00)*f)&0xff0000))>>8;
}
// The lines and contours are rasterised in destination pixels. GDI provides
// type at the same resolution. Logical units keep scale with the viewport.
struct Plot {
 HDC dc=nullptr;HBITMAP bits=nullptr;HGDIOBJ old=nullptr;
 C* image=nullptr;int w=0,h=0;float sx=0,sy=0;
 void close(){
  if(old)SelectObject(dc,old);
  if(bits)DeleteObject(bits);
  if(dc)DeleteDC(dc);
  old=nullptr;bits=nullptr;dc=nullptr;image=nullptr;
 }
 ~Plot(){close();}
 bool init(int width,int height,int logicalW,int logicalH){
  if(width<1||height<1||width>8192||height>8192)return false;
  if(!image||width!=w||height!=h){
   close();w=width;h=height;dc=CreateCompatibleDC(nullptr);if(!dc)return false;
   BITMAPINFO b{};auto& header=b.bmiHeader;header.biSize=sizeof header;
   header.biWidth=w;header.biHeight=-h;header.biPlanes=1;header.biBitCount=32;
   bits=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&image,nullptr,0);
   if(!bits||!image){close();return false;}
   old=SelectObject(dc,bits);SetBkMode(dc,TRANSPARENT);
  }
  sx=float(w)/logicalW;sy=float(h)/logicalH;return true;
 }
 void rect(float x,float y,float width,float height,C c){
  int l=std::max(0,int(std::round(x*sx))),r=std::min(w,int(std::round((x+width)*sx)));
  int t=std::max(0,int(std::round(y*sy))),b=std::min(h,int(std::round((y+height)*sy)));
  if(l>=r)return;
  for(int j=t;j<b;j++)std::fill(image+j*w+l,image+j*w+r,c);
 }
 void line(float x1,float y1,float x2,float y2,float width,C c){
  x1*=sx;y1*=sy;x2*=sx;y2*=sy;
  float dx=x2-x1,dy=y2-y1,r=std::max(.5f,width*.25f*(sx+sy));
  float den=dx*dx+dy*dy,inv=den>0?1.f/den:0.f;
  int lo=std::max(0,int(std::min(y1,y2)-r-1)),hi=std::min(h-1,int(std::max(y1,y2)+r+1));
  float mag=r+.6f,limit=mag*mag;
  float slope=std::abs(dy)>.01f?dx/dy:0;
  for(int j=lo;j<=hi;++j){
   float py=j+.5f-y1,left=std::min(x1,x2)-mag,right=std::max(x1,x2)+mag;
   if(std::abs(dy)>2){
    float at=x1+py*slope,margin=mag*(std::abs(slope)+1);
    left=std::max(left,at-margin);right=std::min(right,at+margin);
   }
   int a=std::max(0,int(left)),b=std::min(w-1,int(right));
   for(int i=a;i<=b;++i){
    float px=i+.5f-x1,t=std::clamp((px*dx+py*dy)*inv,0.f,1.f);
    float x=px-dx*t,y=py-dy*t,d=x*x+y*y;
    if(d>limit)continue;
    C& v=image[j*w+i];v=blend(v,c,r+.5f-std::sqrt(d));
   }
  }
 }
 void disk(float x,float y,float r,C c){line(x,y,x,y,2*r,c);}
 void ring(float x,float y,float r,float width,C c){
  Pt a{x+r,y};for(int j=1;j<=48;++j){
   Pt b{x+r*float(std::cos(j*pi/24)),y+r*float(std::sin(j*pi/24))};
   line(a.x,a.y,b.x,b.y,width,c);a=b;
  }
 }
 void relief(const Triangle& tr){
  auto a=tr.a,b=tr.b,c=tr.c;
  float x=a.p.x*sx,y=a.p.y*sy;
  float bx=(b.p.x-a.p.x)*sx,by=(b.p.y-a.p.y)*sy,cx=(c.p.x-a.p.x)*sx,cy=(c.p.y-a.p.y)*sy;
  float det=bx*cy-by*cx;if(std::abs(det)<.2f)return;
  int x0=std::max(0,int(x+std::min({0.f,bx,cx}))),x1=std::min(w-1,int(x+std::max({0.f,bx,cx})));
  int y0=std::max(0,int(y+std::min({0.f,by,cy}))),y1=std::min(h-1,int(y+std::max({0.f,by,cy})));
  if(x0>x1||y0>y1)return;
  float dx=((b.h-a.h)*cy-(c.h-a.h)*by)/det;
  float dy=((c.h-a.h)*bx-(b.h-a.h)*cx)/det;
  float grad=std::sqrt(dx*dx+dy*dy);
  float sun=std::clamp(.52f+.32f*(dx+dy)/(grad+1.f),0.f,1.f);
  auto body=blend(0x193432,0x6d8d6c,sun);
  float interval=grad>95?1000.f:grad>35?500.f:250.f;
  for(int j=y0;j<=y1;++j)for(int i=x0;i<=x1;++i){
   float fx=i+.5f-x,fy=j+.5f-y;
   float u=(fx*cy-fy*cx)/det,v=(fy*bx-fx*by)/det;
   if(u<0||v<0||u+v>1)continue;
   float elevation=a.h+dx*fx+dy*fy;
   float iso=elevation/interval;
   float edge=std::abs(iso-std::round(iso))*interval/(grad+1.f);
   C base=blend(land,body,.48f+elevation/4200.f);
   image[j*w+i]=blend(base,0x99bea0,.26f*std::clamp(1.25f-edge,0.f,1.f));
  }
 }
 void text(float x,float y,float span,const std::string& label,float size,C c,bool centre=false,int weight=600){
  if(label.empty()||span<=0)return;
  auto font=CreateFontW(-int(.5f+size*sy),0,0,0,weight,0,0,0,ANSI_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,
    ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
  auto saved=SelectObject(dc,font);SetTextColor(dc,RGB(c>>16,c>>8,c));
  SIZE extent{};GetTextExtentPoint32A(dc,label.c_str(),int(label.size()),&extent);
  float scale=std::min(1.f,sx*span/std::max<LONG>(extent.cx,1));
  int start=int(x*sx+.5f+(centre?(span*sx-extent.cx*scale)*.5f:0));
  int top=int(y*sy-extent.cy*.5f+.5f);
  if(scale<1){
   int n=SaveDC(dc);SetGraphicsMode(dc,GM_ADVANCED);
   XFORM xf{scale,0,0,1,float(start),float(top)};SetWorldTransform(dc,&xf);
   TextOutA(dc,0,0,label.c_str(),int(label.size()));RestoreDC(dc,n);
  }else TextOutA(dc,start,top,label.c_str(),int(label.size()));
  SelectObject(dc,saved);DeleteObject(font);
 }
};
#include "mapplane.h"
}
inline bool drawInset(uint32_t* dst,int width,int height){
 using namespace nav;
 auto& m=inset;
 if(!dst||!m.visible||m.w!=72||m.h!=70||width<320||height<200||width>8192||height>8192)return false;
 static Plot s;
 int ax=(m.x*width+160)/320,ay=(m.y*height+100)/200;
 int w=((m.x+m.w)*width+160)/320-ax,h=((m.y+m.h)*height+100)/200-ay;
 if(ax<0||ay<0||ax+w>width||ay+h>height||!s.init(w,h,m.w,m.h))return false;
 s.rect(0,0,72,70,navy);s.rect(0,0,72,9.5f,petrol);s.rect(0,0,1,9.5f,gold);
 s.rect(3.5f,10.5f,65,49,edge);s.rect(4,11,64,48,0x091c25);
 s.line(36,11,36,59,.25f,petrol);s.line(4,35,68,35,.25f,petrol);
 for(float r:{9.f,18.f})s.ring(36,35,r,.3f,0x20434b);
 for(int j=0;j<=6;j++){s.rect(4+j*10.5f,11,.3f,1.25f,edge);s.rect(4+j*10.5f,57.75f,.3f,1.25f,edge);}
 for(auto& q:m.dots){
  float x=q.x-m.x+.5f,y=q.y-m.y+.5f;
  C ink=q.rgb==0xaa0000?0xdd3744:q.rgb==0xff5555?0xff8877:q.rgb==0xaa?0x3375dc:
        q.rgb==0x5555ff?0x83c8ff:q.rgb==0x555555?0x9aa9ad:q.rgb;
  s.line(x,y,x+q.r-1,y,1.85f,navy);
  s.line(x,y,x+q.r-1,y,1.18f,ink);
 }
 // Keep the ownship legible over a coincident return, even if it flashes.
 float px=m.own.x-m.x+.5f,py=m.own.y-m.y+.5f;
 // The small scope already rotates contacts into heading-up coordinates.
 ownship(s,m.slot,px,py,0,true);
 s.text(4,4.75f,40,"MAP",5.5f,cream);
 s.text(50,4.75f,18,"x"+std::to_string(m.zoom),5.6f,gold,true);
 s.text(4,64.5f,64,"HEAD UP     ,  /  .     RANGE",4.35f,turquoise,true);
 GdiFlush();
 for(int y=0;y<h;++y)std::copy_n(s.image+y*w,w,dst+(ay+y)*width+ax);
 return true;
}

namespace nav {
#include "charttiles.h"
struct Readout {std::string altitude,speed,load,power,climb,weapon;};
inline bool draw(C* dest,int width,int height,const Readout& hud){
 auto& m=view;
 if(!dest||!m.active||width<320||height<200)return false;
 static Plot s;
 if(!s.init(width,height,320,200))return false;
 static TileArt art;
 art.base(s,m);
 for(auto& t:m.hills)s.relief(t);
 const float miX=float(m.sx*5280*256),miY=float(m.sy*5280*256);
 const int miles=miX>33?1:miX>18?2:5;
 const int divisor=miX>132?4:miX>66?2:1;
 float gridX=miX*miles,gridY=miY*miles;
 Pt origin=m.project(0,0);
 for(float x=std::fmod(origin.x,gridX);x<320;x+=gridX)s.line(x,0,x,200,.23f,0x284c4e);
 for(float y=std::fmod(origin.y,gridY);y<200;y+=gridY)s.line(0,y,320,y,.23f,0x284c4e);
 for(auto& a:m.strips)art.apron(s,a);
 // Draw water first, then the road network with a narrow dark keyline.
 for(int k=0;k<4;++k){
  C colours[]={0x102a38,0x5abada,0x162c28,0xe6d5ab};
  float widths[]={2.f,1.22f,1.18f,.61f};
  for(auto& a:m.lines)if(a.river==(k<2))s.line(a.from.x,a.from.y,a.to.x,a.to.y,widths[k],colours[k]);
 }
 for(auto& a:m.strips)art.runway(s,a);
 // Airport centres are not additional runways. A site without a runway
 // in the active list receives just a small apron symbol.
 for(auto p:m.airports){
  bool paired=false;
  for(auto& a:m.strips)if(std::hypot(p.x-.5f*(a.from.x+a.to.x),p.y-.5f*(a.from.y+a.to.y))<miX*1.4f){paired=true;break;}
  if(paired)continue;
  s.rect(p.x-2.7f,p.y-2,5.4f,4,navy);
  s.rect(p.x-1.9f,p.y-1.4f,3.8f,.8f,turquoise);
  s.rect(p.x-1.9f,p.y+.5f,3.8f,.8f,cream);
 }
 struct Label {float x,y,span;std::string text;C colour;};
 std::vector<Label> labels;
 for(auto& a:m.symbols){
  auto x=a.p.x,y=a.p.y;
  C ink=a.current?gold:cream;
  s.disk(x,y,4.2f,navy);s.disk(x,y,3.55f,ink);
  labels.push_back({x-3,y-.15f,6,std::to_string(a.number),navy});
  if(!a.label.empty()){
   float w=std::min(94.f,7.f+3.5f*a.label.size());
   float xx=x+w+6>319?x-5-w:x+5;
   s.rect(xx,y-4.1f,w,8.2f,navy);
   labels.push_back({xx+1,y-.25f,w-2,a.label,cream});
  }
 }
 // The map is north-up. The lower ruler uses actual ground distance
 // computed from the active scale, even at the two limits of map zoom.
 s.rect(0,0,320,10,navy);s.rect(0,0,1.2f,10,gold);
 s.rect(0,189.5f,320,10.5f,navy);
 float shift=(inset.visible&&inset.y<10)?80.f:0.f;
 s.line(8+shift,2.3f,shift+6,7.4f,.74f,cream);s.line(8+shift,2.3f,shift+10,7.4f,.74f,cream);
 s.line(8+shift,2.3f,shift+8,7.5f,.72f,cream);
 float end=7+gridX/divisor;
 s.line(7,196,end,196,.58f,cream);
 for(int k=0;k<=miles;k++)s.line(7+k*miX/divisor,k&&k<miles?194.5f:193,7+k*miX/divisor,196,.52f,cream);
 s.text(12+shift,4.85f,9,"N",5.5f,cream);
 s.text(23+shift,4.85f,90,"F9     NAVIGATION",5.3f,turquoise);
 s.text(end+3,194.6f,23,divisor==4?"1/4 MI":divisor==2?"1/2 MI":std::to_string(miles)+" MI",5.1f,cream);
 s.text(86,194.6f,112,"Wheel  /  + -     Drag to pan     Home",4.85f,muted,true);
 s.text(241,194.6f,75,"F1    Return to cockpit",5.25f,cream,true);
 s.text(197,194.6f,39,"ZOOM    x"+std::to_string(m.zoom),5.2f,gold,true);
 if(m.info){
  char label[28];std::snprintf(label,sizeof label,"HDG    %03d\xb0",int(m.heading));
  s.text(109,4.85f,42,label,5.25f,gold,true);
  s.text(160,4.85f,53,hud.altitude,5.25f,cream,true);
  s.text(215,4.85f,49,hud.speed,5.25f,cream,true);
  s.text(270,4.85f,42,hud.load,5.25f,cream,true);
 }
 for(auto& l:labels)s.text(l.x,l.y,l.span,l.text,5.7f,l.colour,true,700);
 GdiFlush();
 // Keep the aircraft on top of the route and waypoint lettering. The DOS
 // blink timer is deliberately ignored, even while the pilot is turning.
 if(m.own.x<5||m.own.x>315||m.own.y<15||m.own.y>184){
  float x=m.own.x-160,y=m.own.y-100;
  float t=std::min(154.f/std::max(.001f,std::abs(x)),83.f/std::max(.001f,std::abs(y)));
  float len=std::hypot(x,y);x/=len;y/=len;
  for(int k=0;k<2;k++)for(float sign:{-1.f,1.f}){
   float u=160+x*len*t,v=100+y*len*t;
   s.line(u,v,u-4*x+3*y*sign,v-4*y-3*x*sign,k?.9f:1.8f,k?gold:navy);
  }
 }else{
  ownship(s,m.slot,m.own.x,m.own.y,m.heading,false);
 }
 if(m.info){
  if(!hud.weapon.empty()){s.rect(0,181,48,8,navy);s.text(3,184.8f,42,hud.weapon,5.f,muted);}
  if(!hud.power.empty()||!hud.climb.empty()){
   GdiFlush();s.rect(225,181,95,8,navy);
   s.text(227,184.8f,44,hud.power,5.f,muted,true);s.text(274,184.8f,44,hud.climb,5.f,muted,true);
  }
 }
 GdiFlush();std::copy_n(s.image,width*height,dest);
 if(inset.visible)drawInset(dest,width,height);
 return true;
}
}
}

