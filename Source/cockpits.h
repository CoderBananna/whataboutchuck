// Air Combat cockpit plates and live layer selection, GPL-2.0-or-later.
#pragma once
#include <cmath>
#include <array>
#include <vector>
#include <string>
#include <fstream>
#include <cstdint>
#include <algorithm>
bool readPanelImage(const std::string&,const std::string&,std::vector<uint32_t>&,int,int);
namespace cockpit {
struct Dial {int x,y,r;};
struct Family {int id;const char* name;int end;std::vector<int> runs;std::vector<Dial> dials;};
#include "layout.inc"
constexpr int W=320,H=200,S=4;
static int chosen=-1;
static bool gallery=false;
static uint32_t blend(uint32_t c,uint32_t d,int a){
 if(a>=255)return d&0xffffff;
 if(a<=0)return c;
 int b=256-a;
 return ((((c&0xff00ff)*b+(d&0xff00ff)*a)>>8)&0xff00ff)|((((c&0x00ff00)*b+(d&0x00ff00)*a)>>8)&0x00ff00);
}
static bool same(uint32_t a,uint32_t b){
 return std::abs(int(a&255)-int(b&255))<=3 && std::abs(int((a>>8)&255)-int((b>>8)&255))<=3 && std::abs(int((a>>16)&255)-int((b>>16)&255))<=3;
}
static bool picture(const char* library,int offset,unsigned expected,
                    std::vector<uint32_t>& img,std::vector<uint8_t>& indexes){
 uint8_t pal[768]={},ring[4096]={};uint32_t size=0;
 std::ifstream p("1a.lib",std::ios::binary),pic(library,std::ios::binary);
 p.seekg(0x82dd);p.read((char*)pal,sizeof(pal));
 pic.seekg(offset+16);pic.read((char*)&size,4);
 if(!p||!pic||size!=expected)return false;
 int cursor=4078;
 auto put=[&](uint8_t v){
  ring[cursor]=v;cursor=(cursor+1)&4095;
  auto c=&pal[3*v];auto rgb=[](int i){return (i&63)*255/63;};
  img.push_back((rgb(c[0])<<16)|(rgb(c[1])<<8)|rgb(c[2]));
  indexes.push_back(v);
 };
 while(pic&&img.size()<size){
  int flags=pic.get();
  for(int bit=1;bit<256&&img.size()<size;bit<<=1){
   int a=pic.get();if(a<0)return false;
   if(flags&bit)put(uint8_t(a));
   else{
    int b=pic.get();if(b<0)return false;
    int offset=a+((b&240)<<4);
    for(int j=0;j<(b&15)+3&&img.size()<size;j++)put(ring[(offset+j)&4095]);
   }
  }
 }
 return img.size()==size;
}
static bool plate(int which,std::vector<uint32_t>& img,std::vector<uint8_t>& indexes){
 static const int offsets[]={0x41b27,0x1e5f8,0x24f27,0x2ab69,0x306a8,0x362b0,0x3c32a};
 return unsigned(which)<7&&picture(which?"2a.lib":"4a.lib",offsets[which],64000,img,indexes);
}
static bool inOval(int x,int y,int a,int b,double w,double h){
 double u=(x-a)/w,v=(y-b)/h;return u*u+v*v<=1;
}
// The game still supplies the values in these apertures. Protect them from
// the outside view. Instruments get an opaque backing before their live pass.
static bool dataWindow(int plane,int x,int y){
 auto box=[=](int a,int b,int c,int d){return x>=a&&x<=c&&y>=b&&y<=d;};
 auto disk=[=](int a,int b,int r){return inOval(x,y,a,b,r,r);};
 switch(plane){
 case 51:return box(135,135,183,141)||box(135,96,182,114)||disk(176,160,13)||disk(141,160,13);
 case 90:return box(98,119,136,125)||disk(122,148,14)||disk(229,186,11);
 case 86:return disk(201,179,13)||box(139,139,157,149);
 case 15:return disk(160,145,12)||box(54,149,94,158);
 case 4:return disk(160,125,13)||disk(161,157,12)||disk(230,149,10)||box(90,177,134,184)||box(54,163,67,177);
 case 21:return disk(107,158,13)||disk(177,175,18)||disk(210,162,10)||box(79,119,116,134)||disk(105,88,9)||disk(84,102,7);
 }
 return false;
}
static bool surface(int plane,int x,int y){
 auto box=[=](int a,int b,int c,int d){return x>=a&&x<=c&&y>=b&&y<=d;};
 switch(plane){
 case 51:return box(61,179,116,199);
 case 90:return box(173,174,211,198);
 case 86:return box(0,171,47,199)||box(55,159,71,199);
 case 15:return box(45,165,98,199);
 case 4:return box(22,166,51,199)||box(58,161,68,178);
 case 21:return box(196,125,242,139)||box(241,144,248,150);
 }
 return false;
}
struct Panel{
 std::vector<uint32_t> base,art,photo;
 std::vector<uint8_t> ink;
 std::vector<int> sample;
 std::array<uint8_t,64000> solid{},keep{},dial{},refresh{};
 std::array<int,64000> neighbour{};
 int style=0;
 void load(int n){
  if(!plate(n+1,base,ink))return;
  const auto& f=planes[n];auto &runs=f.runs;
  for(size_t j=0;j<runs.size();j+=2)for(int i=runs[j];i<runs[j+1];i++)solid[i]=1;
  for(int i=25600;i<64000;i++)solid[i]=ink[i]!=9||i>=f.end*320;
  for(int i=0;i<64000;i++){
   int x=i%W,y=i/W;
   keep[i]=dataWindow(f.id,x,y);
   for(auto d:f.dials)if(inOval(x,y,d.x,d.y,d.r*1.2+1,d.r+1)){dial[i]=1;break;}
   refresh[i]=dial[i]||keep[i]||surface(f.id,x,y);
   if(solid[i]&&!keep[i]&&!dial[i]&&base[i]!=0&&i%11==0)sample.push_back(i);
   // Exposed gaps between two slightly different canopy silhouettes.
   // Never touch the simulation, and never replace a genuinely open pixel.
   neighbour[i]=-1;
   if(!solid[i]||y>=142)continue;
   for(int r=1;r<=21&&neighbour[i]<0;r++){
    for(int k:{x>=r?i-r:-1,x+r<W?i+r:-1,i-W*r,i+W*r}){
     if(unsigned(k)<64000&&!solid[k]){neighbour[i]=k;break;}
    }
   }
  }
 }
};
static Panel all[6];
static void init(int galleryIndex=-1,int style=2){
 for(int a=0;a<6;a++){
  if(galleryIndex>=0&&galleryIndex!=a+1)continue;
  auto &p=all[a];p.load(a);
  readPanelImage("Redraw",planes[a].name,p.art,1280,800);
  if(galleryIndex<0||style==3)readPanelImage("Photo",planes[a].name,p.photo,1280,800);
 }
}
// At the sound barrier the game shakes the whole VGA page, including the
// static instrument panel and lettering. Match the plate at its actual row.
// This check only reads the page. The original comparison stays untouched.
static int locate(const uint32_t* frame,int offset){
 for(int a=0;a<6;a++){
  const auto& p=all[a];
  if(p.sample.size()<100)continue;
  int wrong=0,allowed=int(p.sample.size())/12;
  for(auto i:p.sample){
   int k=i+offset*W;
   int x=i%W,y=i/W;
   if(y<91&&((x>=3&&x<=79)||(x>=127&&x<=203)||(x>=243&&x<=319)))continue;
   if(unsigned(k)<W*H && !same(frame[k],p.base[i]) && ++wrong>allowed)break;
  }
  if(wrong<=allowed)return a;
 }
 return -1;
}
static const uint32_t* align(const uint32_t* frame){
 if(!frame || locate(frame,0)>=0)return frame;
 for(int shift:{-1,1,-2,2})if(locate(frame,shift)>=0){
  static std::array<uint32_t,W*H> upright;
  for(int y=0;y<H;++y)
   std::copy_n(frame+W*std::clamp(y+shift,0,H-1),W,upright.data()+y*W);
  return upright.data();
 }
 return frame;
}
static int identify(const uint32_t* frame){
 // Open menus, calibrations, blackouts, and scene transitions keep DOS pixels.
 int grey=0;
 for(int y=0;y<130;y+=2)for(int x=0;x<320;x+=3){
    // Help windows occupy the upper third of the DOS picture. Their grey
    // frames must not be mistaken for an open menu.
    if(y>=18&&y<=91&&((x>=4&&x<=77)||(x>=128&&x<=201)||(x>=244&&x<=317)))continue;
    grey+=((frame[320*y+x]&0xffffff)==0xaaaaaa);
   }
 if(grey>620)return -1;
 int menu=0;
 for(int x=0;x<320;x++){
  auto c=frame[5*320+x]&0xffffff;
  menu+=(c==0xaaaaaa||c==0x555555);
 }
 if(menu>142)return -1;
 return locate(frame,0);
}
static int compose(const uint32_t* src,uint32_t* dst,int style,bool complete=false,bool seat=false){
 if(unsigned(chosen)>=6)return 0;
 auto& p=all[chosen];
 const auto& layer=(style==3&&!p.photo.empty())?p.photo:p.art;
 p.style=style==3&&!p.photo.empty()?3:2;
 if(layer.empty()||p.base.empty())return 0;
 int ink=0;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  int i=x+W*y;
  // In the 3D view an upper instrument housing can extend beyond the
  // silhouette in the DOS page. Seal its edges before sampling the live
  // texture, including the filter footprint. A transparent texel there
  // must never carry the scenery that happened to be behind the glass.
  if(p.refresh[i] || (seat && y>=70 && (y<144 || !p.solid[i]))){
   // A transparent corner in an override must never uncover a VGA dial.
   // Sample the actual artwork and give clear areas a dark enamel backing.
   for(int j=0;j<4;++j){
    int k=(4*y+j)*1280+4*x;
    for(int l=k;l<k+4;++l)dst[l]=blend(0x10151a,layer[l],layer[l]>>24);
   }
   ++ink;
   continue;
  }
  uint32_t v=src[i]&0xffffff;
  // Protect all changed lamps, indicators, weapons, markings and screen text.
  const int id=planes[chosen].id;
  const bool levers=(id==86&&((x<48&&y>=174)||(x>=55&&x<70&&y>=159)))||
                    (id==15&&x>=45&&x<=97&&y>=167);
  if(p.solid[i]&&!same(v,p.base[i])&&!levers&&(y>=130||v==0xffff55||v==0xff5555||v==0xffff00))continue;
  if(!p.solid[i]&&(v==0xffff55||v==0xffffff||v==0xffff00||v==0xff5555||v==0xff0000||v==0x55ffff))continue;
  const int alt=p.neighbour[i];
  auto background=alt>=0?src[alt]&0xffffff:v;
  if(background==0xffff55||background==0xffffff)background=v;
  int edge=style==3?128:((id==51||id==90)?97:(id==21?97:id==86?117:104));
  const bool cut=!complete&&alt>=0&&y<edge&&p.solid[i];
  const bool fringe=!p.solid[i]&&x>0&&x<W-1&&y>0&&y<144&&
    (p.solid[i-1]||p.solid[i+1]||p.solid[i+W]||p.solid[i-W]);
  for(int j=0;j<4;j++){
   int k=(4*y+j)*1280+4*x;
   for(int l=k;l<k+4;l++){
    auto a=layer[l];int alpha=a>>24;
    if(style==3&&planes[chosen].id==90&&x>135&&x<184&&y>=54&&y<86)alpha=std::min(alpha,12);
    if(!complete&&fringe&&dst[l]!=v){
     for(int k:{i-1,i+1,i-W,i+W})if(p.solid[k]&&same(dst[l],p.base[k])){dst[l]=v;break;}
    }
    if(alpha>0){dst[l]=blend(cut?background:dst[l],a,alpha);++ink;}
    else if(cut)dst[l]=background;
   }
  }
 }
 return ink;
}
}
static int cockpitId(){return cockpit::chosen<0?0:cockpit::planes[cockpit::chosen].id;}
static bool inGallery(){return cockpit::gallery;}
