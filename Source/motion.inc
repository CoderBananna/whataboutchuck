// Rotate and translate the view through the two most recent positions.
// Only the world is interpolated. The pilot has the latest tracked pose.
struct Basis {
 Point east,up,north;
 float x,y,z;
};
static double now(){
 using namespace std::chrono;
 return duration<double>(steady_clock::now().time_since_epoch()).count();
}
struct Motion {
 Basis from{},to{};
 double timestamp=0,span=0,period=.031;
 unsigned changes=0;
 static Point mix(Point a,Point b,float t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};}
 Basis sample(double t)const{
  if(span<=0||t>=timestamp+span)return to;
  float k=std::clamp(float((t-timestamp)/span),0.f,1.f);
  return {mix(from.east,to.east,k),mix(from.up,to.up,k),mix(from.north,to.north,k),
          from.x+(to.x-from.x)*k,from.y+(to.y-from.y)*k,from.z+(to.z-from.z)*k};
 }
 void set(const Basis& current,bool reset,double t){
  double elapsed=t-timestamp;
  auto dot=[](Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto same=[](Point a,Point b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
  if(!reset&&current.x==to.x&&current.y==to.y&&current.z==to.z&&
      same(current.east,to.east)&&same(current.north,to.north)&&same(current.up,to.up))return;
  // When a packet is early, start from the last curve at the current
  // instant. On a gap stop at the last known state, never fly on blind.
  auto last=sample(t);
  if(reset||elapsed>.18||std::fabs(current.y-to.y)>90||
     std::fabs(current.x-to.x)>180||std::fabs(current.z-to.z)>180||
     dot(to.north,current.north)<.85f||dot(to.up,current.up)<.85f){
   span=0;period=.031;last=current;
  }else{
   if(elapsed>.009)period+=.24*(std::clamp(elapsed,.014,.089)-period);
   span=std::clamp(period+.008,.024,.083);
  }
  ++changes;timestamp=t;from=last;to=current;
 }
 Eye world(Eye eye,double stamp) const {
  if(span<=0||stamp>=timestamp+span)return eye;
  float f=std::clamp(float(1-(stamp-timestamp)/span),0.f,1.f);
  auto dot=[](Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;};
  auto v=[&](float a,float b,float c){
   return Point{a*to.east.x+b*to.up.x+c*to.north.x,a*to.east.y+b*to.up.y+c*to.north.y,
                a*to.east.z+b*to.up.z+c*to.north.z};
  };
  auto rotate=[&](Point p){
   Point a=v(dot(from.east,p),dot(from.up,p),dot(from.north,p));
   return Point{p.x+f*(a.x-p.x),p.y+f*(a.y-p.y),p.z+f*(a.z-p.z)};
  };
  auto unit=[&](Point a){float n=1/std::sqrt(std::max(.000001f,dot(a,a)));return Point{a.x*n,a.y*n,a.z*n};};
  auto cross=[](Point a,Point b){return Point{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
  eye.forward=unit(rotate(eye.forward));eye.right=unit(cross(rotate(eye.up),eye.forward));eye.up=cross(eye.forward,eye.right);
  auto d=v(from.x-to.x,from.y-to.y,from.z-to.z);
  auto p=rotate(eye.origin);eye.origin={p.x+f*d.x,p.y+f*d.y,p.z+f*d.z};
  return eye;
 }
};
static Eye snapView(Eye eye,Pose pose){
 auto turn=[&](Point a){
  float y=std::cos(pose.pitch)*a.y+std::sin(pose.pitch)*a.z,z=std::cos(pose.pitch)*a.z-std::sin(pose.pitch)*a.y;
  return Point{a.x*std::cos(pose.yaw)+z*std::sin(pose.yaw),y,z*std::cos(pose.yaw)-a.x*std::sin(pose.yaw)};
 };
 auto p=turn(eye.origin);eye.origin={p.x+pose.x,p.y+pose.y,p.z+pose.z};
 eye.up=turn(eye.up);eye.right=turn(eye.right);eye.forward=turn(eye.forward);
 return eye;
}

