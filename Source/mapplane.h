// Flight Deck 6.7 • aircraft sprites. Inside briefing::nav. GPL-2.0-or-later.
// Project the six hangar models from above once per type. Keeping a sprite
// avoids redrawing thousands of triangles at each heading and every zoom.
struct Planform {
 static constexpr int size=256;
 std::array<std::vector<C>,5> levels;
 static C filter(C a,C b,float k){
  // Colour channels are premultiplied, including at the transparent edge.
  return blend(a,b,k)|(blend(a>>24,b>>24,k)<<24);
 }
 void build(int slot){
  constexpr int ids[]={51,90,86,15,4,21};
  std::vector<vc::Face> faces;
  showplanes::workshop::Model plane(faces,ids[slot]);
  plane.design();plane.body();plane.hood();plane.fin();
  auto noseStart=faces.size();plane.nose();
  // A parked propeller viewed edge-on would give the spinner an odd
  // one-sided spike at map scale. Keep the hub and omit its blade strips.
  if(plane.prop)faces.erase(std::remove_if(faces.begin()+noseStart,faces.end(),[](const vc::Face& f){
   return f.points.size()==4&&(f.rgb==0x24272b||f.rgb==0x434949||f.rgb==showplanes::workshop::ochre);
  }),faces.end());
  for(float side:{-1.f,1.f}){plane.surfaces(side,false);plane.surfaces(side,true);}
  // Undo the nose-up stance of the two parked taildraggers. The visible
  // upper surface is the highest sample along the aircraft's vertical axis.
  float q=plane.slope,c=1.f/std::sqrt(1+q*q),front=100.f,back=-100.f;
  for(auto& f:faces)for(auto& p:f.points){
   float y=p.y-plane.height,z=p.z;
   p.z=(z-q*y)*c;p.y=(y+q*z)*c;
   front=std::min(front,p.z);back=std::max(back,p.z);
  }
  float scale=214.f/std::max(2*plane.wing.span,back-front);
  auto project=[&](vc::Point p){return vc::Point{128+p.x*scale,128+(p.z-(front+back)*.5f)*scale,p.y};};
  auto& pixels=levels[0];pixels.resize(size*size);
  std::vector<float> depth(size*size,-100.f);
  for(auto& f:faces)if(f.points.size()>=3){
   auto a=project(f.points[0]);
   for(size_t k=2;k<f.points.size();k++){
    auto b=project(f.points[k-1]),e=project(f.points[k]);
    float u=b.x-a.x,v=b.y-a.y,w=e.x-a.x,h=e.y-a.y,det=u*h-v*w;
    if(std::abs(det)<.001f)continue;
    int left=std::max(0,int(std::min({a.x,b.x,e.x}))),right=std::min(size-1,int(std::max({a.x,b.x,e.x})));
    int top=std::max(0,int(std::min({a.y,b.y,e.y}))),bottom=std::min(size-1,int(std::max({a.y,b.y,e.y})));
    for(int j=top;j<=bottom;j++)for(int i=left;i<=right;i++){
     float x=i+.5f-a.x,y=j+.5f-a.y;
     float s=(x*h-y*w)/det,t=(u*y-v*x)/det;
     if(s<0||t<0||s+t>1)continue;
     float z=a.z+s*(b.z-a.z)+t*(e.z-a.z);
     int n=j*size+i;
     if(z>=depth[n]){depth[n]=z;pixels[n]=0xff000000u|f.rgb;}
    }
   }
  }

  // Gold and dark keylines hold against pale fields, blue water and menu
  // lettering. The first and last rows remain transparent padding.
  for(int i=0;i<size*size;i++)depth[i]=pixels[i]?0.f:1000.f;
  for(int step:{1,-1})for(int a=size+1;a<size*(size-1)-1;a++){
   int i=step>0?a:size*size-1-a;
   depth[i]=std::min({depth[i],1+depth[i-step],1+depth[i-size*step],
                      1.414f+depth[i-size*step+1],1.414f+depth[i-size*step-1]});
  }
  for(int i=0;i<size*size;i++)if(!pixels[i]&&depth[i]<=17){
   C edge=depth[i]<=2||depth[i]>11?navy:0xffda79;
   pixels[i]=0xff000000u|edge;
  }
  for(int l=1,n=size/2;l<int(levels.size());++l,n/=2){
   levels[l].resize(n*n);
   for(int j=0;j<n;j++)for(int i=0;i<n;i++){
    auto p=levels[l-1].data()+j*n*4+i*2;
    levels[l][j*n+i]=filter(filter(p[0],p[1],.5f),filter(p[n*2],p[n*2+1],.5f),.5f);
   }
  }
 }
 void draw(Plot& s,float x,float y,float heading,bool inset)const{
  const float span=inset?7.7f:19.8f;
  // A 320 x 200 cockpit is displayed at 4:3. Correct the pixel aspect
  // before rotating, keeping the same proportions at all headings.
  float sx=span*s.sx,sy=span*s.sy/1.2f;
  int l=std::clamp(int(std::round(std::log2(size/std::max(1.f,sx)))),0,int(levels.size())-1);
  int n=size>>l;
  float a=heading*float(pi/180),ca=std::cos(a),sa=std::sin(a);
  float cx=x*s.sx,cy=y*s.sy;
  float half=.5f*(std::abs(ca)+std::abs(sa));
  int top=std::max(0,int(cy-sy*half)),bottom=std::min(s.h-1,int(cy+sy*half));
  int left=std::max(0,int(cx-sx*half)),right=std::min(s.w-1,int(cx+sx*half));
  for(int j=top;j<=bottom;j++)for(int i=left;i<=right;i++){
   float u=(i+.5f-cx)*n/sx,v=(j+.5f-cy)*n/sy;
   float px=n*.5f-.5f+u*ca+v*sa,py=n*.5f-.5f+v*ca-u*sa;
   if(px<0||py<0||px>=n-1||py>=n-1)continue;
   auto p=levels[l].data()+int(py)*n+int(px);
   float k=px-int(px);
   C ink=filter(filter(p[0],p[1],k),filter(p[n],p[n+1],k),py-int(py));
   if(!ink)continue;
   C& out=s.image[j*s.w+i];
   out=(ink&0xffffff)+blend(out,0,(ink>>24)/255.f);
  }
 }
};
inline void ownship(Plot& s,int slot,float x,float y,float heading,bool inset){
 static std::array<Planform,6> sprite;
 if(unsigned(slot)>=sprite.size()){
  // No valid fighter slot, for instance between scenes.
  s.disk(x,y,1.65f,navy);s.disk(x,y,1.1f,inset?cream:gold);
  return;
 }
 auto& p=sprite[slot];
 if(p.levels.front().empty())p.build(slot);
 p.draw(s,x,y,heading,inset);
}
