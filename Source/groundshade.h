// Aircraft silhouettes in ground coordinates. GPL-2.0-or-later.
// Included inside traffic. The library meshes are only unpacked in memory.
#pragma once
namespace groundshade {
using Mask=std::vector<uint32_t>;
static constexpr int side=256,span=side*4;
static std::shared_ptr<const Mask> atlas;
static float size[16]{};
static bool enhanced=true;
static void clearDynamic();
static void reset(){
 clearDynamic();
 atlas.reset();std::fill_n(size,16,0.f);
}
// Scan convert the original overlapping polygons as a union at 4x
// resolution. Average once. Drawing each face with alpha would make
// the overlap of the wing and the fuselage darker than either part.
static float prepare(int tile,const std::vector<vc::Face>& faces){
 constexpr int n=side*4;
 float radius=0;
 for(auto& f:faces)for(auto& v:f.points)
  radius=std::max(radius,std::max(std::abs(v.x),std::abs(v.z)));
 if(!(radius>.1f&&radius<500.f))return 0;
 const float width=radius*(2.f*side/(side-28));
 const float density=n/width;
 std::vector<uint8_t> ink(n*n);
 for(auto& f:faces){
  const auto& p=f.points;
  if(p.size()<3||p.size()>128)continue;
  for(int row=0;row<n;row++){
   float edges[128];int count=0;
   const float z=(row+.5f-n*.5f)/density;
   auto prev=p.back();
   for(const auto &v:p){
    if((v.z>z)!=(prev.z>z)){
     float x=prev.x+(v.x-prev.x)*((z-prev.z)/(v.z-prev.z));
     edges[count++]=n*.5f+x*density;
    }
    prev=v;
   }
   std::sort(edges,edges+count);
   for(int i=1;i<count;i+=2){
    int lo=std::clamp(int(edges[i-1]+.5f),0,n);
    int hi=std::clamp(int(edges[i]+.5f),0,n);
    std::fill(ink.begin()+n*row+lo,ink.begin()+n*row+hi,uint8_t(1));
   }
  }
 }
 // Earlier frames can still be on the presentation thread or in OpenXR.
 auto next=atlas?std::make_shared<Mask>(*atlas):std::make_shared<Mask>(span*span,0);
 for(int y=0;y<side;y++)for(int x=0;x<side;x++){
  unsigned sum=0;
  for(int r=0;r<4;r++)for(int c=0;c<4;c++)sum+=ink[(4*y+r)*n+4*x+c];
  (*next)[((tile/4)*side+y)*span+(tile%4)*side+x]=((sum*255+8)/16)*0x01010101u;
 }
 atlas=std::move(next);return width;
}
static void record(vc::Scene& scene,const uint8_t* ram,const uint8_t* d,const uint8_t* objects,
                   const uint8_t* q,int tile,unsigned md){
 if(unsigned(tile)>=16)return;
 if(!size[tile])size[tile]=prepare(tile,shadowsource::shape(d,md,ram));
 if(size[tile]<=0)return;
 constexpr float units=.3048f/256;
 const float angle=shortValue(q+18)*(3.14159265359f/1440);
 const unsigned key=(md<<16)|unsigned(q-objects);
 const vc::Point at={position(q+6)*units,position(q+10)*units,position(q+14)*units};
 scene.shadowMap=atlas;
 scene.shadows.push_back({key,at,std::cos(angle),std::sin(angle),size[tile],tile});
 // A zero-length track uses the same time curve as the aircraft, even
 // when the pilot is in the cockpit and the exterior mesh is hidden.
 scene.tracks.push_back({key,0,0,at});
}

// Enhanced mode projects the actual rendered faces on to horizontal map
// axes. This preserves bank, pitch, the visible undercarriage and stores.
// Never alter an atlas that another frame or a headset can still read.
namespace dynamic {
constexpr int cells=32,edge=128,res=edge*2;
static std::shared_ptr<Mask> bitmap;
struct Cached {
 uint32_t id=0,appearance=0;
 float width=0;
};
static Cached prior[cells];
static int slot=0;
static void start(){slot=0;}
static void finish(vc::Scene& scene){
 if(slot)scene.shadowMap=bitmap;
}
// Use scanline spans over each polygon's bounding box. Adjacent and
// overlapping parts share a single binary mask before downsampling.
static void cover(uint8_t* ink,const vc::Point* points,int n,float scale){
 float low=points[0].z,high=low;
 for(int i=1;i<n;i++){low=std::min(low,points[i].z);high=std::max(high,points[i].z);}
 const auto index=[&](float x){return std::clamp(int(res*.5f+x*scale+.5f),0,res);};
 const int end=index(high);
 for(int y=index(low);y<end;y++){
  float z=(y+.5f-res*.5f)/scale;
  int xs[128],count=0;
  auto a=points[n-1];
  for(int j=0;j<n;j++){
   auto b=points[j];
   if((a.z>z)!=(b.z>z))xs[count++]=index(a.x+(b.x-a.x)*((z-a.z)/(b.z-a.z)));
   a=b;
  }
  std::sort(xs,xs+count);
  for(int i=1;i<count;i+=2)std::fill(ink+y*res+xs[i-1],ink+y*res+xs[i],uint8_t(1));
 }
}
template<class Project>
static bool stamp(vc::Scene& scene,unsigned key,vc::Point at,unsigned signature,
                  const std::vector<vc::Face>& faces,size_t first,Project project){
 if(slot>=cells||first>=faces.size())return false;
 Cached& prev=prior[slot];
 if(prev.id!=key||prev.appearance!=signature){
  float radius=0;
  auto draw=[&](uint8_t* ink,float scale){
   for(size_t k=first;k<faces.size();++k){
    const auto& face=faces[k];
    const int count=int(face.points.size());
    // EJECTSH is a 128-alpha outline. Original propeller discs use 120.
    if(count<3||count>128||face.alpha<128||face.texture==7)continue;
    vc::Point points[128];
    for(int i=0;i<count;i++){
     auto p=project(face.points[i]);
     if(!std::isfinite(p.x)||!std::isfinite(p.z))return false;
     if(!ink)radius=std::max(radius,std::max(std::abs(p.x),std::abs(p.z)));
     else points[i]=p;
    }
    if(ink)cover(ink,points,count,scale);
   }
   return true;
  };
  if(!draw(nullptr,0)||radius<.05f||radius>500.f)return false;
  const float width=(2.f*edge/(edge-16))*radius;
  static thread_local uint8_t ink[res*res];
  std::fill_n(ink,res*res,uint8_t(0));
  if(!draw(ink,res/width))return false;
  if(!bitmap)bitmap=std::make_shared<Mask>(span*span,0);
  else if(bitmap.use_count()>1)bitmap=std::make_shared<Mask>(*bitmap);
  for(int y=0;y<edge;y++){
   auto row=bitmap->data()+((slot/8)*edge+y)*span+(slot%8)*edge;
   for(int x=0;x<edge;x++){
    auto src=ink+2*y*res+2*x;
    const int sum=src[0]+src[1]+src[res]+src[res+1];
    row[x]=((sum*255+2)/4)*0x01010101u;
   }
  }
  prev={key,signature,width};
 }
 scene.shadows.push_back({key,at,1,0,prev.width,16+slot++});
 return true;
}
static void aircraft(vc::Scene& scene,unsigned key,const uint8_t* q,size_t first,float gear){
 constexpr float m=.3048f/256;
 const vc::Point at={position(q+6)*m,position(q+10)*m,position(q+14)*m};
 unsigned shape=unsigned(scene.faces.size()-first);
 // Cache by airframe rather than camera. Identical views from a second
 // eye or a panning camera reuse the same atlas without texture uploads.
 auto mix=[&](unsigned n){shape=shape*16777619u^n;};
 for(int j=18;j<=22;j+=2)mix(word(q+j));
 mix(unsigned(gear*100));
 if(key==pilotGear.key){
  mix(unsigned(surface::speedBrake.amount*100));
  for(float k:{command.roll,command.pitch,command.rudder,command.flaps})mix(unsigned(int(k*100)));
 }
 auto project=[&](vc::Point p){
  auto dot=[&](vc::Point a){return p.x*a.x+p.y*a.y+p.z*a.z;};
  return vc::Point{dot(scene.eastDir)+(scene.east-at.x),0,dot(scene.northDir)+(scene.north-at.z)};
 };
 stamp(scene,key,at,shape,scene.faces,first,project);
}
static void jumper(vc::Scene& scene,const uint8_t* ram,const uint8_t* d,const uint8_t* objects,const uint8_t* q){
 constexpr float m=.3048f/256;
 const vc::Point at={position(q+6)*m,position(q+10)*m,position(q+14)*m};
 const unsigned key=(0x599eu<<16)|unsigned(q-objects);
 const float angle=shortValue(q+18)*(3.14159265359f/1440),c=std::cos(angle),s=std::sin(angle);
 auto project=[&](vc::Point p){return vc::Point{p.x*c-p.z*s,0,p.z*c+p.x*s};};
 if(stamp(scene,key,at,word(q+18),shadowsource::shape(d,0x599e,ram),0,project))
  scene.tracks.push_back({key,0,0,at});
}
} // namespace dynamic
static void clearDynamic(){
 dynamic::bitmap.reset();
 std::fill_n(dynamic::prior,dynamic::cells,dynamic::Cached{});
 dynamic::start();
}
}

