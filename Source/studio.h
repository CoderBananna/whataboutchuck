// Air Combat Flight Deck. Seamless inspection stage. GPL-2.0-or-later.
#pragma once
#include "apron.h"
#include <cwchar>

namespace apron {
namespace studio_detail {
constexpr C white=0xf3f5f7,ink=0x142937,quiet=0x455e6f,hot=0xbf4723;
constexpr float front=1.74f,focal=712.f;
static bool pending=false;
// Keep the seven original hangar models and the six DOS test slots in
// their existing order. Additional studies load only on first inspection.
constexpr int studies=7+int(sizeof(showplanes::workshop::historic)/sizeof(int));
static const List& displayModel(int which){
 if(which<7)return airframe[which];
 static List extra[studies-7];
 auto& model=extra[which-7];
 if(model.empty())showplanes::build(model,showplanes::workshop::historic[which-7]);
 return model;
}
constexpr int sw=896,sh=460,shadowY=325;
struct Button {int id,x,y,w,h;};
static constexpr Button buttons[]={{7,50,835,114,81},{8,176,835,114,81},{9,952,835,278,81},{10,688,835,248,81}};
static C blendColour(C a,C b,float k){
 auto q=[&](int i){return unsigned(((a>>i)&255)*(1-k)+((b>>i)&255)*k+.5f)<<i;};
 return q(0)|q(8)|q(16);
}
static V worldPoint(V p,const visor::Pose& camera){
 auto v=turn({p.x,p.y*cosf(camera.pitch)+p.z*sinf(camera.pitch),p.z*cosf(camera.pitch)-p.y*sinf(camera.pitch)},camera.yaw);
 v.x+=camera.x;v.y+=camera.y;v.z+=camera.z;v.u=p.u;v.v=p.v;return v;
}
struct Floor {
 std::vector<C> pixels;
 float halfX=0,halfZ=0;
 List mirror;
 int index=-1;
 // Box filters approximate the broad penumbra of a large softbox.
 static void blur(std::vector<float>& buf,int rx,int ry){
  std::vector<float> work(sw*sh,0);
  for(int pass=0;pass<3;pass++){
   for(int y=0;y<sh;y++){
    float s=0;
    for(int x=-rx;x<sw;x++){
     if(x+rx<sw)s+=buf[y*sw+x+rx];
     if(x>rx)s-=buf[y*sw+x-rx-1];
     if(x>=0)work[y*sw+x]=s/(2*rx+1);
    }
   }
   for(int x=0;x<sw;x++){
    float s=0;
    for(int y=-ry;y<sh;y++){
     if(y+ry<sh)s+=work[(y+ry)*sw+x];
     if(y>ry)s-=work[(y-ry-1)*sw+x];
     if(y>=0)buf[y*sw+x]=s/(2*ry+1);
    }
   }
  }
 }
 void build(int which,const List& plane){
  if(which==index)return;
  index=which;
  halfX=9;halfZ=index==4?14.8f:index==5?12.f:9.4f;
  if(which>=7)for(const auto& f:plane)for(auto v:f.points){
   halfX=std::max(halfX,1.24f*std::abs(v.x+.29f*v.y)+.7f);
   halfZ=std::max(halfZ,1.26f*std::abs(v.z+.21f*v.y)+.7f);
  }
  mirror.clear();mirror.reserve(plane.size());
  std::vector<float> projected(sw*sh),contacts(sw*sh);
  auto xy=[&](V v){return V{(.5f+(v.x+.29f*v.y)/(2*halfX))*sw,(.5f+(v.z+.21f*v.y)/(2*halfZ))*sh,0};};
  auto stamp=[&](V a,V b,V c){
   float x=b.x-a.x,y=b.y-a.y,u=c.x-a.x,v=c.y-a.y,d=x*v-y*u;
   if(std::abs(d)<.0001f)return;
   int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(sw-1,int(std::max({a.x,b.x,c.x})));
   int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(sh-1,int(std::max({a.y,b.y,c.y})));
   for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
    float s=i+.5f-a.x,t=j+.5f-a.y,m=(s*v-t*u)/d,n=(t*x-s*y)/d;
    if(m>=0&&n>=0&&m+n<=1)projected[sw*j+i]=1;
   }
  };
  for(auto& f:plane){
   const auto& p=f.points;
   float height=0;
   for(auto v:p){
    height+=v.y;
    if(v.y<.086f){
     V a=xy(v);
     int x=int(a.x),y=int(a.y);
     if(x>=0&&x<sw&&y>=0&&y<sh)contacts[y*sw+x]=1;
    }
   }
   for(size_t i=2;i<p.size();++i)stamp(xy(p[0]),xy(p[i-1]),xy(p[i]));
   height/=float(p.size());
   float strength=.50f*std::exp(-2.07f*height/(which>=7?std::max(1.f,halfX/15.f):1.f));
   if(strength<.016f)continue;
   mirror.push_back(f);auto& reflected=mirror.back();
   reflected.alpha=255;reflected.texture=8;reflected.rgb=blendColour(white,f.rgb,strength);
   for(auto& v:reflected.points)v.y=-v.y-.003f;
  }
  auto wide=projected;
  blur(projected,15,std::max(3,int(8*9.4f/halfZ)));blur(wide,40,std::max(8,int(21*9.4f/halfZ)));
  blur(contacts,7,std::max(2,int(4*9.4f/halfZ)));
  pixels.resize(sw*sh);
  for(int i=0;i<sw*sh;i++){
   float f=.127f*projected[i]+.21f*wide[i]+std::min(.69f,(86.f/halfZ)*contacts[i]);
   pixels[i]=blendColour(white,0x223746,std::clamp(f,0.f,.92f));
  }
 }
 void draw(List& out){
  out.insert(out.end(),mirror.begin(),mirror.end());
  float u=.25f,v=(shadowY+1)*.25f,r=(sw-1)*.25f,b=(shadowY+sh-1)*.25f;
  out.push_back({{{-halfX,0,-halfZ,u,v},{halfX,0,-halfZ,r,v},{halfX,0,halfZ,r,b},{-halfX,0,halfZ,u,b}},0xffffff,1,178});
 }
};
static Floor floorArt;
// Small fasteners around the cowling pick up the light as the model turns.
// Use the polygon facets themselves so the fasteners follow the panel seams.
static void trim(List& out,int index){
 showplanes::workshop::Model m{out,ids[index]};m.design();
 for(size_t i=1;i+1<m.rings.size();i++){
  auto ring=m.rings[i],next=m.rings[i+1];
  if(ring.w<.33f||(index==6&&i>=5&&i<=8))continue;
  float dz=.033f/(next.z-ring.z);
  for(int j=-2;j<14;++j){
   V a=m.circumference(ring,j,.005f),b=m.circumference(ring,j+1,.005f);
   V c=m.circumference(next,j,.005f),d=m.circumference(next,j+1,.005f);
   V u=mul(unit(sub(b,a)),.008f),v=mul(unit(sub(c,a)),.008f);
   V p=mul(add(add(a,b),mul(sub(add(c,d),add(a,b)),dz)),.5f);
   out.push_back({{sub(p,u),add(p,v),add(p,u),sub(p,v)},0x475363,8,139});
  }
 }
 if(index<=1){
  float z=m.rings.front().z;
  for(float s:{-1.f,1.f}){
   for(int i=0;i<6;++i){
    V a=m.flank(s,z+.71f+i*.067f,-.218f),b=m.flank(s,z+.69f+i*.067f,-.342f);
    V t{0,0,.022f};out.push_back({{a,add(a,t),add(b,t),b},0x262e33,0,255});
   }
  }
 }
}
static void finish(List& out,size_t start,V eye){
 for(size_t n=start;n<out.size();++n){
  auto& f=out[n];
  if(f.points.size()<3||f.texture)continue;
  bool glass=f.alpha<255;
  int r=(f.rgb>>16)&255,g=(f.rgb>>8)&255,b=f.rgb&255;
  bool metal=std::min({r,g,b})>99&&std::max({r,g,b})-std::min({r,g,b})<36;
  if(!glass&&!metal)continue;
  V p=f.points[0],a=f.points[1],b2=f.points[2];
  V norm=unit(cross(sub(a,p),sub(b2,p)));
  V view=unit(sub(eye,mul(add(p,b2),.5f)));
  V rfl=sub(mul(norm,2*dot(norm,view)),view);
  float high=std::max(0.f,std::max(dot(rfl,{.37f,.915f,-.161f}),dot(rfl,{-.813f,.576f,.084f})));
  high*=high;high*=high;high*=high;
  if(glass){
   float sheen=std::clamp((rfl.y-.08f)*.62f+.43f*high,0.f,.91f);
   f.rgb=blendColour(0x305465,0xdaeff8,sheen);f.alpha=int(155+62*sheen);
  }else f.rgb=blendColour(f.rgb,0xfbfdff,.33f*high);
 }
}


// Separate header and controls share a 1280 x 800 atlas with the soft shadow.
// The button rectangles are reused by both the desktop and tracked rays.
static void plates(std::vector<C>& pix,int& revision,int which,bool flight,int hover,bool xr){
 static int last=-1,stamp=-1;
 int state=int(pending)*100000+which*1000+int(flight)*100+int(xr)*20+hover+1;
 if(last==state&&stamp==revision&&pix.size()==1280*800)return;
 last=state;stamp=++revision;
 BITMAPINFO b{};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=1280;b.bmiHeader.biHeight=-800;
 b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;b.bmiHeader.biCompression=BI_RGB;
 void* address=nullptr;HDC dc=CreateCompatibleDC(nullptr);
 HBITMAP dib=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&address,nullptr,0);
 if(!dc||!dib||!address){if(dib)DeleteObject(dib);if(dc)DeleteDC(dc);pix.assign(1280*800,white);last=-1;return;}
 auto saved=SelectObject(dc,dib);SetBkMode(dc,TRANSPARENT);
 auto colour=[](C c){return RGB((c>>16)&255,(c>>8)&255,c&255);};
 auto rect=[&](int x,int y,int w,int h,C c){
  RECT r={x,y,x+w,y+h};auto brush=CreateSolidBrush(colour(c));FillRect(dc,&r,brush);DeleteObject(brush);
 };
 auto text=[&](int x,int y,int size,const wchar_t* label,C c,int weight=600,bool mono=false,int align=0){
  auto font=CreateFontW(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,mono?L"Consolas":L"Segoe UI");
  auto old=SelectObject(dc,font);int n=int(std::wcslen(label));SIZE ext{};GetTextExtentPoint32W(dc,label,n,&ext);
  SetTextColor(dc,colour(c));TextOutW(dc,x-align*ext.cx/2,y,label,n);SelectObject(dc,old);DeleteObject(font);
 };
 rect(0,0,1280,800,white);
 struct Study{const wchar_t *name,*maker,*feature,*group;};
 static constexpr Study info[]={
  {L"P-51 Mustang",L"NORTH AMERICAN",L"Four-blade propeller",L"WORLD WAR II"},
  {L"Fw 190",L"FOCKE-WULF",L"Radial engine",L"WORLD WAR II"},
  {L"F-86 Sabre",L"NORTH AMERICAN",L"Swept wings",L"KOREA"},
  {L"MiG-15",L"MIKOYAN-GUREVICH",L"High tailplane",L"KOREA"},
  {L"F-4 Phantom II",L"MCDONNELL",L"Twin turbojets",L"VIETNAM"},
  {L"MiG-21",L"MIKOYAN-GUREVICH",L"Delta wing",L"VIETNAM"},
  {L"Bell X-1",L"BELL AIRCRAFT",L"Rocket plane",L"EXPERIMENTAL"},
  {L"Me-109E Emil",L"MESSERSCHMITT",L"Braced tailplane",L"WORLD WAR II"},
  {L"Me-110B",L"MESSERSCHMITT",L"Twin fins",L"WORLD WAR II"},
  {L"Me-163B Komet",L"MESSERSCHMITT",L"Rocket interceptor",L"WORLD WAR II"},
  {L"Me-262",L"MESSERSCHMITT",L"Underwing turbojets",L"WORLD WAR II"},
  {L"P-47D Thunderbolt",L"REPUBLIC",L"Radial engine",L"WORLD WAR II"},
  {L"B-17E Flying Fortress",L"BOEING",L"Four radial engines",L"WORLD WAR II"},
  {L"Yak-9",L"YAKOVLEV",L"Inline engine",L"KOREA"},
  {L"B-29 Superfortress",L"BOEING",L"Glazed nose",L"KOREA"},
  {L"MiG-17F Fresco",L"MIKOYAN-GUREVICH",L"Wing fences",L"VIETNAM"},
  {L"F-105D Thunderchief",L"REPUBLIC",L"Wing-root intakes",L"VIETNAM"},
  {L"B-52 Stratofortress",L"BOEING",L"Eight turbojets",L"VIETNAM"},
  {L"L-5 Sentinel",L"STINSON",L"Braced high wing",L"LIAISON"}};
 static_assert(sizeof(info)/sizeof(info[0])==studies);
 auto& spec=info[which];
 rect(51,38,49,6,hot);
 text(117,25,24,flight?L"TEST FLIGHT":L"AIRCRAFT STUDY",hot,700,true);
 text(47,49,59,spec.name,ink,700);
 text(1230,25,24,spec.group,quiet,600,true,2);
 text(1230,59,32,spec.feature,ink,600,false,2);
 text(51,129,21,spec.maker,quiet,600,true);
 rect(50,172,1180,2,0xb7c5ce);
 for(auto button:buttons){
  if(button.id==10&&!flight)continue;
  int x=button.x,y=button.y-640,w=button.w,h=button.h;
  bool active=pending?button.id==10:button.id==hover;
  C bg=active?hot:button.id==10?ink:0xdfe7ed,fg=(active||button.id==10)?0xffffff:ink;
  if(pending&&button.id!=10)fg=0x8b9ca8;
  rect(x,y,w,h,bg);
  if(button.id==7||button.id==8){
   int k=button.id==7?-1:1;
   int m=x+w/2,n=y+h/2;
   auto pen=CreatePen(PS_SOLID,4,colour(fg));auto prev=SelectObject(dc,pen);
   MoveToEx(dc,m-18*k,n,nullptr);LineTo(dc,m+18*k,n);
   MoveToEx(dc,m+5*k,n-13,nullptr);LineTo(dc,m+18*k,n);LineTo(dc,m+5*k,n+13);
   SelectObject(dc,prev);DeleteObject(pen);
  }else text(x+w/2,y+21,28,button.id==9?L"Back to hangar":pending?L"Starting...":L"Test flight",fg,650,false,1);
 }
 wchar_t page[12];std::swprintf(page,12,L"%02d / %02d",which+1,flight?6:studies);
 text(320,197,28,page,ink,700,true);
 text(320,239,22,pending?L"Preparing test flight":xr?L"Point and select":L"Drag to turn   /   Wheel to zoom",quiet,500);
 GdiFlush();pix.assign((C*)address,(C*)address+1280*800);
 SelectObject(dc,saved);DeleteObject(dib);DeleteDC(dc);
 for(int y=0;y<sh;y++)std::copy_n(floorArt.pixels.data()+y*sw,sw,pix.data()+(y+shadowY)*1280);
}
static void card(List& out,const visor::Pose& p,int x,int y,int w,int h,int uvY){
 auto pt=[&](float i,float j){
  return worldPoint({(x+i-640)*front/focal,(480-y-j)*front/focal,front,(x+i)*.25f,(uvY+j)*.25f},p);
 };
 out.push_back({{pt(0,0),pt(float(w),0),pt(float(w),float(h)),pt(0,float(h))},0xffffff,1,255});
}
} // namespace studio_detail
static int studioHit(V origin,V direction,bool flight,float* depthHit=nullptr){
 using namespace studio_detail;
 if(direction.z<=.001f)return -1;
 float d=(front-origin.z)/direction.z;
 if(d<=0)return -1;
 float x=640+(origin.x+d*direction.x)*focal/front;
 float y=480-(origin.y+d*direction.y)*focal/front;
 if(depthHit)*depthHit=d;
 for(auto b:buttons)if((flight||b.id!=10)&&x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h)return b.id;
 return -1;
}
static void studio(List& actors,visor::Pose& pose,std::vector<C>& atlas,int& revision,int index,float orbit,float tilt,float distance,bool flight,int hover,bool xr){
 using namespace studio_detail;
 index=std::clamp(index,0,flight?5:studies-1);
 const List& model=displayModel(index);
 if(model.empty())return;
 // Perspective fit gives the nose and wings equal clearance at the initial zoom.
 float az=orbit,el=std::clamp(tilt,-.045f,.92f);
 V forward=turn({0,-sinf(el),cosf(el)},-az),right=turn({1,0,0},-az),up=cross(forward,right);
 float xmin=100,xmax=-100,ymin=100,ymax=-100;
 for(const auto& f:model)for(V p:f.points){
  float x=dot(p,right),y=dot(p,up),z=dot(p,forward);
  xmin=std::min(xmin,x+.72f*z);xmax=std::max(xmax,x-.72f*z);
  ymin=std::min(ymin,y+.403f*z);ymax=std::max(ymax,y-.403f*z);
 }
 float reference=index==4?16.2f:index==5?13.2f:11.6f;
 float d=std::max((xmax-xmin)/1.44f,(ymax-ymin)/.806f)*distance/reference;
 V centre=add(mul(right,(xmin+xmax)*.5f),mul(up,(ymin+ymax)*.5f));
 V eye=sub(centre,mul(forward,d));eye.y=std::max(.33f,eye.y);
 pose={-az,-el,eye.x,eye.y,eye.z};
 floorArt.build(index,model);plates(atlas,revision,index,flight,hover,xr);
 actors.reserve(actors.size()+model.size()+floorArt.mirror.size()+hatch.size()+3);
 floorArt.draw(actors);
 size_t first=actors.size();
 actors.insert(actors.end(),model.begin(),model.end());
 if(index==6)actors.insert(actors.end(),hatch.begin(),hatch.end());
 finish(actors,first,eye);
 if(index<7)trim(actors,index);
 card(actors,pose,0,0,1280,156,0);
 card(actors,pose,0,802,1280,158,162);
}
} // namespace apron
