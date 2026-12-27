// Flight Deck 6.6 • offline artwork. Inside briefing::nav. GPL-2.0-or-later.
// Only the simulator places the strips, water, roads, hills and pilot.
struct TileArt {
 struct Photo {
  std::array<std::vector<C>,7> levels;
  void open(const char* name){
   if(!::readPanelImage("Map",name,levels[0],1024,1024))return;
   for(int l=1;l<7;l++){
    int n=1024>>l;levels[l].resize(n*n);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
     auto p=levels[l-1].data()+4*y*n+2*x;
     levels[l][y*n+x]=blend(blend(p[0],p[1],.5f),blend(p[n*2],p[n*2+1],.5f),.5f);
    }
   }
  }
  int lod(double span)const{return std::clamp(int(std::round(std::log2(1024./std::max(1.,span)))),0,6);}
  C sample(int l,float u,float v)const{
   int n=1024>>l;
   float x=std::clamp(u*n-.5f,0.f,n-1.001f),y=std::clamp(v*n-.5f,0.f,n-1.001f);
   auto p=levels[l].data()+int(y)*n+int(x);
   return blend(blend(p[0],p[1],x-int(x)),blend(p[n],p[n+1],x-int(x)),y-int(y));
  }
 } field,strip;
 static constexpr int side=256;
 struct Tile {int x=0,y=0;uint64_t age=0;std::vector<C> pixels;};
 std::array<Tile,48> cache;
 uint64_t clock=0;
 double pitchX=0,pitchY=0;
 TileArt(){field.open("fields");strip.open("strip");}
 static float reflect(double p){double t=.5*p;return float(1-std::abs(2*(t-std::floor(t))-1));}
 const C* fetch(int tx,int ty){
  Tile* item=&cache[0];
  for(auto& entry:cache){
   if(entry.age&&entry.x==tx&&entry.y==ty){entry.age=++clock;return entry.pixels.data();}
   if(entry.age<item->age)item=&entry;
  }
  item->x=tx;item->y=ty;item->age=++clock;item->pixels.resize(side*side);
  int l=field.lod(std::min(pitchX,pitchY));
  float detail=std::clamp(float((pitchY-96)/1100),0.f,1.f);
  float u[side],v[side],a[side],b[side];
  for(int k=0;k<side;k++){
   double x=(tx*side+k+.5)/pitchX,y=(ty*side+k+.5)/pitchY;
   u[k]=reflect(x+.13);v[k]=reflect(y+.37);
   a[k]=reflect(x*.63+.41);b[k]=reflect(y*.63+.28);
  }
  for(int j=0;j<side;j++)for(int i=0;i<side;i++){
   auto colour=blend(field.sample(l,u[i],v[j]),field.sample(l,b[j],a[i]),.35f*(1-detail));
   item->pixels[j*side+i]=blend(0x0f3037,colour,.29f+.43f*detail);
  }
  return item->pixels.data();
 }
 void base(Plot& s,const Chart& m){
  if(field.levels[0].empty()){s.rect(0,0,320,200,land);return;}
  // Snap once per view. All tiles then share the same pixel boundaries.
  constexpr double extent=32768.*256;
  double dx=extent*m.sx*s.sx,dy=extent*m.sy*s.sy;
  if(dx!=pitchX||dy!=pitchY){
   for(auto& t:cache)t.age=0;
   pitchX=dx;pitchY=dy;
  }
  int left=int(std::round((m.east*m.sx-159.5)*s.sx));
  int top=int(std::round((-m.north*m.sy-99.5)*s.sy));
  int tx=int(std::floor(double(left)/side)),ty=int(std::floor(double(top)/side));
  for(int y=ty;y*side<top+s.h;y++)for(int x=tx;x*side<left+s.w;x++){
   int ox=x*side-left,oy=y*side-top;
   int start=std::max(0,-ox),end=std::min(side,s.w-ox);
   const C* pixels=fetch(x,y);
   for(int j=std::max(0,-oy);j<std::min(side,s.h-oy);j++)
    std::copy_n(pixels+j*side+start,end-start,s.image+(oy+j)*s.w+(ox+start));
  }
 }
 void apron(Plot& s,const Stroke& a){
  float x=(a.from.x+a.to.x)*.5f,y=(a.from.y+a.to.y)*.5f;
  float dx=a.to.x-a.from.x,dy=a.to.y-a.from.y,len=std::hypot(dx,dy);
  if(len<.001f)return;
  dx/=len;dy/=len;
  if(dy>0){dx=-dx;dy=-dy;}
  if(len<9||strip.levels[0].empty()){
   float r=std::max(2.6f,len*.5f);
   for(int i=0;i<2;i++){
    s.line(x-r*dx,y-r*dy,x+r*dx,y+r*dy,i?.85f:1.8f,i?cream:navy);
    s.line(x-dy*1.7f-dx*r*.57f,y+dx*1.7f-dy*r*.57f,x-dy*1.7f+dx*r*.57f,y+dx*1.7f+dy*r*.57f,i?.5f:1.15f,i?turquoise:navy);
   }
   return;
  }
  // The painted runway occupies 88% along its axis. Register it with
  // the pavement vertices rather than the two shorter centreline dots.
  int l=strip.lod(len*s.sy/.88);
  float size=len/.88f;
  float rx=size*(.51f*std::abs(dx)+.25f*std::abs(dy)),ry=size*(.51f*std::abs(dy)+.25f*std::abs(dx));
  for(int j=std::max(0,int((y-ry)*s.sy));j<std::min(s.h,int((y+ry)*s.sy)+1);j++)
   for(int i=std::max(0,int((x-rx)*s.sx));i<std::min(s.w,int((x+rx)*s.sx)+1);i++){
    float h=((i+.5f)/s.sx-x)/size,k=((j+.5f)/s.sy-y)/size;
    float u=-h*dy+k*dx,v=-h*dx-k*dy;
    if(u<-.145f||u>.245f||std::abs(v)>.5f)continue;
    float alpha=std::clamp(std::min((.5f-std::abs(v))*18.f,(.195f-std::abs(u-.05f))*12.f),0.f,1.f);
    C& px=s.image[j*s.w+i];px=blend(px,strip.sample(l,.499f+u,.5f+v),alpha);
   }
 }
 void runway(Plot& s,const Stroke& a){
  float dx=a.to.x-a.from.x,dy=a.to.y-a.from.y,len=std::hypot(dx,dy);
  if(len<9||strip.levels[0].empty())return;
  dx/=len;dy/=len;
  float half=std::max(.56f,len*28/1084);
  for(float sign:{-1.f,1.f}){
   float x=-dy*half*sign,y=dx*half*sign;
   s.line(a.from.x+x,a.from.y+y,a.to.x+x,a.to.y+y,.30f,0xf3e2bd);
  }
  for(float i:{.045f,.955f}){
   float x=a.from.x+dx*i*len,y=a.from.y+dy*i*len;
   s.line(x+dy*half,y-dx*half,x-dy*half,y+dx*half,.55f,cream);
  }
 }
};

