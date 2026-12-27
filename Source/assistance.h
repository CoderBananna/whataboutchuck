// Flight Deck assistance panels. Live geometry and text, one texture shared by both eyes.
// GPL-2.0-or-later
#pragma once
namespace assistance {
using C=uint32_t;
using V=vc::Point;
using Board=briefing::Canvas;
constexpr C rim=0x81f2da,ink=0xf3f6e9,gold=0xffbd5b,navy=0x0b1822,sea=0x173342;
static std::vector<vc::Face> parts;
static int mask=0;static int pointAt=-100;
static bool paused=false;
static void border(Board& v,int x,int y,const std::string& title){
 v.box(x,y,72,70,navy);v.box(x,y,72,1,rim);
 v.box(x+1,y+1,70,10,sea);v.label(x+3,y+2,66,title,ink,23,true);
}
static void line(Board& b,int x,int y,int dx,int dy,C c,int size=2){
 auto pen=CreatePen(PS_SOLID,size,Board::rgb(c));auto old=SelectObject(b.dc,pen);
 MoveToEx(b.dc,x,y,nullptr);LineTo(b.dc,x+dx,y+dy);SelectObject(b.dc,old);DeleteObject(pen);
}
static void envelope(Board& v,const C* raw,int x,int y,const std::string& digits){
 border(v,x,y,"ENVELOPE");v.label(x+2,y+60,68,digits,gold,24,true,true);
 // Trace the two boundaries of the live operating area. The game supplies
 // the shape, the indicated speed/height point and the current g curve.
 float l[48]{},r[48]{},px=0,py=0;int n=0;
 for(int j=0;j<48;j++){
  int lo=64,hi=-1,red=0;
  for(int i=0;i<64;i++){
   unsigned c=raw[(y+11+j)*320+x+4+i]&0xffffff;
   if(c==0xff5555)red=i+1;
   if(c==0x00aa00||c==0x55ff55){lo=std::min(lo,i);hi=i;}
   if(c==0xffffff){px+=i+.5f;py+=j+.5f;++n;}
  }
  l[j]=hi<0?red:lo;r[j]=hi<0?red:hi+1;
 }
 // Both the crosshair and its guide use the same centroid. Keep that
 // sample for the entire dark part of the simulator's blink cycle.
 static float prevX=0,prevY=0;
 if(n){prevX=px/n;prevY=py/n;pointAt=pilot::clockFrame;}
 bool show=pilot::clockFrame>=pointAt&&pilot::clockFrame-pointAt<48;
 int markerX=int(4*prevX),markerY=int(4*prevY);
 GdiFlush();
 auto blend=[](const float* a,int i){
  auto get=[&](int j){return a[std::clamp(j,0,47)];};
  auto p=[&](int j){return .25f*(get(j-1)+2*get(j)+get(j+1));};
  float z=(i-1.5f)*.25f;int k=int(std::floor(z));return p(k)+(p(k+1)-p(k))*(z-k);
 };
 for(int j=0;j<192;++j){
  auto row=v.image+(4*(y+11)+j)*1280+4*(x+4);
  float a=4*blend(l,j),b=4*blend(r,j);
  for(int i=0;i<256;i++){
   C shade=i<a?0x793c3e:i>=b?0x1c5267:0x217753;
   if(j%48==0||i%64==0)shade+=0x0b1011;
   if(b-a>1&&(std::abs(i-a)<1.2f||std::abs(i-b)<1.2f))shade=0x74deb5;
   if(show&&i==markerX&&j>markerY)shade=0xefd581;
   row[i]=shade;
  }
 }
 if(show){
  int left=4*(x+4),top=4*(y+11),u=left+markerX,w=top+markerY;
  int saved=SaveDC(v.dc);
  if(saved)IntersectClipRect(v.dc,left,top,left+256,top+192);
  line(v,u-10,w,21,0,navy,5);line(v,u,w-10,0,21,navy,5);
  line(v,u-9,w,19,0,0xffed8e,4);line(v,u,w-9,0,19,0xffed8e,4);
  if(saved)RestoreDC(v.dc,saved);
 }
}
static V minus(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V unit(V a){float s=1/std::sqrt(std::max(1.e-8f,dot(a,a)));return {a.x*s,a.y*s,a.z*s};}
// The DOS MiG-17 has two colours for each zero-thickness wing. Its
// opposite faces start at different vertices, so triangle fans can split
// a non-planar wing along different diagonals. Resolve the whole polygon
// from the target camera first. Keep ordinary one-sided faces visible.
static bool reverseLoop(const std::vector<V>& a,const std::vector<V>& b){
 if(a.size()!=b.size())return false;
 auto same=[](V p,V q){return p.x==q.x&&p.y==q.y&&p.z==q.z;};
 for(size_t k=0;k<b.size();++k)if(same(a[0],b[k])){
  size_t i=1;
  while(i<a.size()&&same(a[i],b[(k+b.size()-i)%b.size()]))++i;
  if(i==a.size())return true;
 }
 return false;
}
struct PreviewSide {int next=-1;bool hidden=false;};
static std::vector<PreviewSide> previewSides(const vc::Scene& scene,const vc::Track& track,V ahead){
 std::array<int,256> head;head.fill(-1);
 std::vector<PreviewSide> links(track.end-track.first);
 for(unsigned j=track.first;j<track.end;++j){
  const auto& f=scene.faces[j];const auto& p=f.points;
  if(p.size()<3||f.alpha<150)continue;
  // An order-independent bucket keeps the search small on multi-wheel
  // aeroplanes. Only an exact reversed loop can suppress a polygon.
  unsigned key=unsigned(p.size());
  for(const auto& v:p){
   uint32_t bits;std::memcpy(&bits,&v.x,sizeof bits);
   key+=bits*0x9e3779b9u;
  }
  auto& first=head[key>>24];
  for(int k=first;k>=0;k=links[k-track.first].next){
   const auto& other=scene.faces[k].points;
   if(!reverseLoop(p,other))continue;
   V normal{};
   for(unsigned i=2;i<p.size();++i){
    auto n=cross(minus(p[i-1],p[0]),minus(p[i],p[0]));
    normal.x+=n.x;normal.y+=n.y;normal.z+=n.z;
   }
   links[(dot(normal,ahead)>0?unsigned(k):j)-track.first].hidden=true;
   break;
  }
  links[j-track.first].next=first;first=int(j);
 }
 return links;
}
// Orthographic preview, same UVs and untinted paint source as the flight mesh.
static const C* paintAtlas=nullptr;
static C samplePaint(const vc::Face& f,unsigned k,float u,float t){
 if(!paintAtlas||f.texture<10||f.texture>27)return f.rgb;
 const auto& a=f.points[0];const auto& b=f.points[k-1];const auto& c=f.points[k];
 int slot=f.texture-10;
 float x=std::clamp((a.u+(b.u-a.u)*u+(c.u-a.u)*t)*(512.f/320.f)-.5f,0.f,510.999f);
 float y=std::clamp((a.v+(b.v-a.v)*u+(c.v-a.v)*t)*(512.f/200.f)-.5f,0.f,510.999f);
 auto p=paintAtlas+(slot/vc::skinCols*512+int(y))*vc::skinW+slot%vc::skinCols*512+int(x);
 float shade=.345f+.655f*std::max({f.rgb>>16&255u,f.rgb>>8&255u,f.rgb&255u})/255.f;
 auto value=[&](int i,int channel){return float(p[i]>>channel&255);};
 auto sample=[&](int channel){
  auto row=[&](int i){return value(i,channel)+(value(i+1,channel)-value(i,channel))*(x-int(x));};
  return row(0)+(row(vc::skinW)-row(0))*(y-int(y));
 };
 float alpha=sample(24)/255.f;
 C result=0;
 for(int q:{0,8,16})result|=C(std::clamp(.5f+alpha*shade*sample(q)+(1-alpha)*float(f.rgb>>q&255u),0.f,255.f))<<q;
 return result;
}
static bool model(Board& v,int x,int y,int feet){
 // Never substitute a formation neighbour for a missing selected track.
 // The original silhouette is a better fallback than a guess by distance.
 const auto& a=traffic::scene();
 const auto* pick=cue::track(&a,cue::live.selected);
 if(!pick||feet<=0||pick->id==impact::state.ownID||
    pick->end<=pick->first||pick->end>a.faces.size())return false;
 bool aircraft=false;
 for(unsigned i=0;i<fragments::state.count;++i)
  if(fragments::state.previous[i].id==pick->id){aircraft=true;break;}
 if(!aircraft)return false;
 V to=minus(pick->centre,impact::state.ownAt);
 if(dot(to,to)<1.e-6f)return false;
 V ahead=unit(to);
 V reference=std::abs(ahead.y)>.99999f?V{0,0,1}:V{0,1,0};
 V right=unit(cross(reference,ahead)),up=unit(cross(ahead,right));
 V center=minus(pick->centre,{a.east,a.height,a.north});
 auto cam=[&](V p){return V{p.x*a.eastDir.x+p.y*a.up.x+p.z*a.northDir.x,p.x*a.eastDir.y+p.y*a.up.y+p.z*a.northDir.y,p.x*a.eastDir.z+p.y*a.up.z+p.z*a.northDir.z};};
 center=cam(center);ahead=cam(ahead);up=cam(up);right=cam(right);
 auto loc=[&](V p){V w=minus(p,center);return V{dot(w,right),-dot(w,up),dot(w,ahead)};};
 float sx=.1f,sy=.1f;
 for(unsigned j=pick->first;j<pick->end;j++)for(auto p:a.faces[j].points){
  V r=loc(p);sx=std::max(sx,std::abs(r.x));sy=std::max(sy,std::abs(r.y));
 }
 float scale=std::min(115.f/sx,53.f/sy);
 auto project=[&](V p){V r=loc(p);return V{128+r.x*scale,56+r.y*scale/1.2f,r.z};};
 // At low detail one two-sided wing and a tail line can be the entire
 // aircraft. Only fall back if the view actually has no drawable area.
 bool covered=false;
 const auto sides=previewSides(a,*pick,ahead);
 std::array<float,256*112> depth;depth.fill(1e8f);
 GdiFlush();
 for(unsigned j=pick->first;j<pick->end;j++){
  const auto& f=a.faces[j];if(f.points.size()<3||f.alpha<150||sides[j-pick->first].hidden)continue;
  auto a0=project(f.points.front());
  for(unsigned k=2;k<f.points.size();++k){
   auto b=project(f.points[k-1]),c=project(f.points[k]);
   auto e=minus(b,a0),g=minus(c,a0);float det=e.x*g.y-e.y*g.x;
   if(std::abs(det)<.01f)continue;
   for(int h=std::max(0,int(std::min({a0.y,b.y,c.y})));h<=std::min(111,int(std::max({a0.y,b.y,c.y})));h++){
    for(int w=std::max(0,int(std::min({a0.x,b.x,c.x})));w<=std::min(255,int(std::max({a0.x,b.x,c.x})));w++){
     float u=((w+.5f-a0.x)*g.y-(h+.5f-a0.y)*g.x)/det,t=((h+.5f-a0.y)*e.x-(w+.5f-a0.x)*e.y)/det;
     if(u<0||t<0||u+t>1)continue;
     float z=a0.z+e.z*u+g.z*t;
     if(z<depth[h*256+w]){
      covered=true;
      depth[h*256+w]=z;v.image[(4*y+h)*1280+x*4+w]=samplePaint(f,k,u,t);
     }
    }
   }
  }
 }
 return covered;
}
static std::string target(Board& v,const C* raw,int x,int y){
 std::string name,action,clock,speed,range;
 for(auto& t:cue::lines()){
  if(t.object||t.x<x||t.x>=x+72||t.y<y||t.y>=y+70)continue;
  if(t.ip==0xe538)name=t.text;
  else if(t.ip==0x9fda)speed=t.text;
  else if(t.ip==0xa071)range=t.text;
  else if(t.y>y+30&&t.y<y+53)clock=t.text;
  else if(t.y>y+10&&t.y<=y+30)action=t.text;
 }
 v.box(x,y,72,70,navy);
 int sky=0,land=0;
 for(int j=0;j<48;j++)for(int i=0;i<64;++i){
  C c=raw[(y+11+j)*320+x+4+i]&0xffffff;
  sky+=c==0x008ee7;land+=c==0x71b600;
 }
 int h=std::clamp(int(28.f*sky/std::max(1,sky+land)),0,28);
 v.box(x+4,y+19,64,h,0x638fa7);v.box(x+4,y+19+h,64,28-h,0x6f7b43);
 if(h>0&&h<28)v.box(x+4,y+18+h,64,1,0xc2d1bb);
 int feet=std::atoi(range.c_str());
 if(!model(v,x+4,y+19,feet)){
  // Keep the reported aspect for a type that has no usable live mesh.
  // Reconstruct a closed silhouette from the view rather than inventing a heading.
  std::vector<POINT> outline,back;
  for(int i=0;i<64;i++){
   int a=36,b=0;
   for(int j=14;j<33;j++){
    C c=raw[(y+11+j)*320+x+4+i]&0xffffff;
    if(c!=0x008ee7&&c!=0x71b600&&c!=0xffffff){a=std::min(j,a);b=j;}
   }
   if(b){outline.push_back({4*(x+4+i),4*(y+10+a)});back.push_back({4*(x+4+i),4*(y+11+b)});}
  }
  outline.insert(outline.end(),back.rbegin(),back.rend());
  if(outline.size()>3){auto br=SelectObject(v.dc,GetStockObject(DC_BRUSH));SetDCBrushColor(v.dc,Board::rgb(0x283643));Polygon(v.dc,outline.data(),int(outline.size()));SelectObject(v.dc,br);}
 }
 v.label(x+3,y+11,66,action.empty()&&name.empty()?"NO CONTACT":action,rim,21,true,true);
 v.label(x+3,y+49,66,clock,ink,21,true,true);
 v.label(x+3,y+59,31,speed,ink,22,true);v.label(x+36,y+59,33,range,gold,22,true,true);
 for(int i=0;i<3;i++){
  bool lit=false;
  for(int k=0;k<4;++k)for(int j=61;j<68;++j)lit|=(raw[(y+j)*320+x+4+i*4+k]&0xffffff)==0xffffff;
  if(lit)v.box(x+4+3*i,y+56,2,1,gold);
 }
 return name;
}
#include "advice.h"
static void gripBar(Board& v,int x,int y,int id,C tone,const std::string& auxiliary={}){
 static const char* name[]={"MAP","ENVELOPE","TARGET","CHUCK YEAGER"};
 bool hot=false,restore=false;
 for(auto& user:aidboard::users){
  if(user.hot==id){hot=true;restore|=user.reset;}
 }
 const bool moving=aidboard::held(id);
 C bg=moving?tone:hot?0x365368:sea,fg=moving?navy:ink,trim=moving?navy:tone;
 v.box(x,y,72,11,bg);v.box(x,y,72,1,tone);
 for(int i=0;i<2;i++)for(int j=0;j<3;j++)v.box(x+3+2*i,y+3+2*j,1,1,trim);
 v.label(x+9,y+2,auxiliary.empty()?52:24,name[id],fg,24,true);
 if(!auxiliary.empty())v.label(x+33,y+2,28,auxiliary,trim,22,true,true);
 if(restore)v.box(x+61,y+1,11,10,tone);
 const C icon=restore?navy:fg;int a=(x+66)*4,b=(y+6)*4;
 line(v,a+8,b+8,-14,0,icon,3);line(v,a+8,b+8,0,-14,icon,3);
 line(v,a+8,b-6,-16,0,icon,3);line(v,a-8,b-6,6,-6,icon,3);
 line(v,a-8,b-6,6,6,icon,3);
 v.box(x,y+11,1,59,sea);v.box(x+71,y+11,1,59,sea);v.box(x,y+69,72,1,sea);
}
static void place(float x,float y,float w,float h,int u,int v,int tw,int th,int alpha){
 auto point=[&](float a,float b){
  return aidboard::screenPoint(x+a*w,y+b*h,u+.16f+a*(tw-.32f),v+.16f+b*(th-.32f));
 };
 parts.push_back({{point(0,0),point(1,0),point(1,1),point(0,1)},0xffffff,30,alpha});
}
static void prepare(visor::Frame& f){
 mask=0;parts.clear();
 if(!f.source||(!f.seat&&!f.exterior)){aidboard::renderMask(0);return;}
 aidboard::align(f);
 static Board v,atlas;if(!v.image||!v.dc||!atlas.image||!atlas.dc)return;
 // Decode at the original VGA positions. A separate atlas prevents an
 // instrument from erasing another when the original editor stacks them.
 auto tile=[&](int id,int x,int y,C tone,const std::string& detail={}){
  gripBar(v,x,y,id,tone,detail);
  BitBlt(atlas.dc,4*(4+80*id),16,288,280,v.dc,x*4,y*4,SRCCOPY);
  mask|=1<<id;
 };
 // The inset has its own double-buffered display list. Its title text may
 // arrive a frame later, particularly on the way back from the F9 chart.
 if(briefing::inset.visible){
  GdiFlush();
  if(briefing::drawInset(v.image,1280,800)){
   auto& box=briefing::inset;
   tile(0,box.x,box.y,rim,std::to_string(box.zoom)+"x");
  }
 }
 for(auto& t:cue::lines()){
  int x=0,y=t.y-3;
  if(t.ip==0xe672&&!(mask&8)){
   x=t.x-12;if(x<0||x>248||y<0||y>130)continue;
   tile(3,x,y,advisor(v,x,y));
  }else if(t.ip==0xe2e5&&!(mask&2)){
   x=t.x-20;if(x<0||x>248||y<0||y>130)continue;
   std::string info;
   for(auto& row:cue::lines())if(row.ip==0xe337)info=row.text;
   envelope(v,f.source,x,y,info);tile(1,x,y,0x8dcff9);
  }else if(t.ip==0xe503&&!(mask&4)){
   x=t.x-4;if(x<0||x>248||y<0||y>130)continue;
   tile(2,x,y,gold,target(v,f.source,x,y));
  }
 }
 if(!(mask&2))pointAt=-100;
 aidboard::renderMask(mask);
 for(int i:aidboard::order)if(mask&(1<<i)){
  auto p=aidboard::layout[i];
  place(p.x,p.y,aidboard::width,aidboard::height,4+i*80,4,72,70,aidboard::held(i)?244:226);
 }
 if(paused){
  atlas.box(124,180,72,12,navy);atlas.box(124,180,1,12,gold);
  atlas.label(125,182,70,"PAUSED  /  ANY KEY",gold,23,true,true);
  place(124,180,72,12,124,180,72,12,254);
 }
 if(!paused&&campaign::active&&(campaign::ignored>0||campaign::saveError)){
  atlas.box(97,165,126,12,navy);atlas.box(97,165,1,12,gold);
  atlas.label(99,167,122,campaign::saveError?"CAMPAIGN SAVE FAILED":"CAMPAIGN  /  HELP RESTRICTED",gold,22,true,true);
  place(97,165,126,12,97,165,126,12,249);
 }
 if(!parts.empty()){GdiFlush();f.insets=&parts;f.cards=atlas.image;}
}
}

