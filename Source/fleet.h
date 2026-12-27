// Flight Deck. Cockpit and pilot-visible airframe assembly. GPL-2.0-or-later.
#pragma once
#include "mustang.h"
#include "undercarriage.h"

namespace fleet {
enum Action { Stick=0, Throttle, Rudder, Flaps, Gear, Brake, Eject, Count };
struct Target { vc::Point centre; float radius; };
namespace detail {
using namespace mustang::cabin;
struct Input {float roll,pitch,throttle,rudder,flap,gear,brake;};
inline Input commands(float r,float p,float t,float y,float f,float g,float b){
 auto axis=[](float a){return std::clamp(a,-1.f,1.f);};
 auto travel=[](float a){return std::clamp(a,0.f,1.f);};
 return {axis(r),axis(p),travel(t),axis(y),travel(f),travel(g),travel(b)};
}
inline Target handle(Action a,const Input& i){
 switch(a){
 case Stick:{
  V y=unit({i.roll*.255f,1,.21f*i.pitch}),z=unit(cross({1,0,0},y));
  return {V{0,-1.006f,.201f}+y*.568f-z*.057f,.082f};
 }
 case Throttle:return {{-.301f,-.349f,.066f+.205f*i.throttle},.072f};
 case Rudder:return {{0,-.965f,.597f},.238f};
 case Flaps:return {{.277f,-.425f,.486f-.108f*i.flap},.057f};
 case Gear:return {{-.269f,-.43f,.492f-.108f*i.gear},.062f};
 case Eject:return {{0,-.639f,.063f},.061f};
 case Brake:return {{.311f,-.367f,.23f-.108f*i.brake},.058f};
 default:return {{},0};
 }
}
} // namespace detail

// Targets and rendered grips are generated from the same travel curves.
// The rudder target spans both pedals, negative X left and positive X right.
inline Target target(int id,Action action,float roll=0,float pitch=0,float throttle=0,
                     float rudder=0,float flap=0,float gear=0,float brake=0){
 (void)id;
 return detail::handle(action,detail::commands(roll,pitch,throttle,rudder,flap,gear,brake));
}

inline Target auxiliary(int index){
 if(index<0||index>=3)return {{},0};
 return {{.077f+.083f*index,-.666f,.59f},.036f};
}

namespace detail {
// Approximate pilot-visible planforms in metres. Leading-edge sweep, taper,
// dihedral and tail heights differ between aircraft. Only the exterior
// surfaces visible through the canopy are modelled.
struct Shape {
 float span,root,tip,lead,sweep,height,rise;
 float tailZ,fin,tailWing,tailHeight,tailSweep;
 C upper,finPaint;
};
inline Shape shape(int id){
 switch(id){
 case 90:return {5.255f,2.97f,1.23f,2.10f,.87f,-1.05f,.53f,-5.27f,.80f,1.79f,-.18f,.65f,0x96a49c,0xa69e76};
 case 86:return {5.66f,3.38f,1.58f,1.06f,3.84f,-.96f,.36f,-7.55f,1.42f,2.02f,.12f,1.20f,0xd4d8de,0xc1a226};
 case 15:return {5.04f,3.24f,1.36f,1.19f,3.52f,-.64f,-.16f,-7.09f,1.49f,1.91f,.83f,1.05f,0xc3c7c9,0x98291d};
 case 4:return {5.85f,5.09f,1.17f,.85f,4.72f,-1.15f,.16f,-11.3f,1.52f,2.63f,-.36f,1.72f,0xa7a692,0x414839};
 case 21:return {3.58f,5.03f,.49f,.29f,5.71f,-.82f,-.091f,-9.54f,1.58f,1.88f,-.36f,1.66f,0xbdc6c4,0x91382b};
 default:return {5.64f,2.67f,1.16f,1.99f,.66f,-1.046f,.54f,-5.51f,.65f,1.89f,-.26f,.82f,0xbec8cf,0xa02c22};
 }
}
struct Aircraft:Model {
 Shape dims;
 explicit Aircraft(Faces& out,int which):Model{out,which},dims(shape(which)){}
 // Rodrigues rotation about a hinge line. Preserve texture coordinates.
 static V hinge(V p,V a,V b,float angle){
  V n=unit(b-a),v=p-a;
  float k=std::cos(angle),t=std::sin(angle);
  return uv(a+v*k+cross(n,v)*t+n*(dot(n,v)*(1-k)),p.u,p.v);
 }
 V skin(float side,float t,float q,float extra=0)const{
  float tip=std::max(0.f,(t-.933f)/.067f);tip=jet()?0:tip*tip;
  float chord=(dims.root+t*(dims.tip-dims.root))*(1-.55f*tip);
  float z=dims.lead-dims.sweep*t-.27f*tip-q*chord;
  float y=dims.height+t*dims.rise+(id==4?.82f*std::max(t-.625f,0.f):0);
  y+=chord*(.038f*std::sin(q*pi)+.015f*std::sin(q*2*pi)-.018f*q)*(jet()?.55f:1.f);
  return {side*dims.span*t,y+extra,z,160+side*t*158,3+194*q};
 }
 // Flight controls span the last quarter of the chord. Do not duplicate
 // trailing-edge geometry on the fixed airframe. Hinge boundaries coincide.
 static constexpr float split=.625f,joint=.757f,aileronEnd=.93f;
 void wing(float s){
  float start=.466f/dims.span;
  float station[]={start,.166f,.242f,.31f,.39f,.47f,.55f,split,.694f,.772f,.837f,.891f,aileronEnd,.956f,.98f,1.f};
  constexpr float section[]={0,.03f,.09f,.17f,.28f,.39f,.49f,.59f,.69f,joint,.87f,1};
  for(int i=1;i<16;i++){
   float a=station[i-1],b=station[i];
   bool movable=i>1&&b<=aileronEnd;
   for(int j=1;j<(movable?10:12);j++){
    float q=section[j-1],p=section[j];
    float k=.98f+.094f*std::sin(2*pi*(q+.2f))+.034f*std::cos(19*a+8*p);
    C paint=lit(dims.upper,k);int tex=4;
    if(i==2&&s<0&&j>=5){paint=0x353b3b;tex=0;}
    if(!jet()&&i>=14){paint=id==51?0xaf2d21:0xcfa542;tex=0;}
    quad(skin(s,a,q),skin(s,b,q),skin(s,b,p),skin(s,a,p),paint,tex);
    if(j==4||j==7||j==9)
     quad(skin(s,a,p-.003f,.002f),skin(s,b,p-.003f,.002f),skin(s,b,p,.002f),skin(s,a,p,.002f),j==9?0x29343a:0x727d81);
    if(i%3==0||i==7||i==13)
     quad(skin(s,b,q,.002f),skin(s,b,p,.002f),skin(s,b-.001f,p,.002f),skin(s,b-.001f,q,.002f),0x68747a);
   }
   rod(skin(s,a,0),skin(s,b,0),.024f,0x788383,6,-1,false);
   if(movable)quad(skin(s,a,joint),skin(s,a,joint,-.071f),skin(s,b,joint,-.071f),skin(s,b,joint),0x242c2c);
  }
  for(float t:{.28f,.56f}){
   V a=skin(s,t,.321f,.008f);
   rod(a-V{0,.014f,0},a,.073f,0x505855,14);
   rod(a,a+V{0,.004f,0},.054f,t<.4f?0x97231a:0xa0acb2,14);
  }
  if(!jet())for(int j=0;j<(id==90?2:3);j++){
   float t=.314f+j*(id==90?.132f:.044f);V p=skin(s,t,0);
   rod(p-V{0,.017f,.02f},p+V{0,-.017f,.091f-j*.012f},.032f,0x262a27);
   for(float a:{t-.019f,t+.019f})
    for(int k=0;k<4;k++){
     float q=.21f+k*.073f;
     quad(skin(s,a,q,.002f),skin(s,a+.001f,q,.002f),skin(s,a+.001f,q+.073f,.002f),skin(s,a,q+.073f,.002f),0x636e75);
    }
  }
  if(id==15||id==21)for(float a:{.49f,.71f})for(int j=0;j<9;j++){
   float q=j*.079f,p=q+.079f;
   quad(skin(s,a,q),skin(s,a,q,.077f),skin(s,a,p,.077f),skin(s,a,p),0x99a4ac);
   rod(skin(s,a,q,.077f),skin(s,a,p,.077f),.005f,0xd8dddd,5,-1,false);
  }
  if(id==4||id==21){
   V p=skin(s,.954f,.32f);rod(p,p+V{0,-.11f,.04f},.044f,0x898e90,8);
   rod(p+V{0,-.11f,-.4f},p+V{0,-.11f,.92f},.046f,0x788384,10);
  }
  ball(skin(s,.994f,.12f,.012f),.037f,s<0?0xbd2318:0x21803d,9,5);
  // National markings follow the wing's sweep and camber.
  float span=.682f,width=.32f;
  auto mark=[&](float x,float z,float layer){
   float t=span+x/dims.span,local=dims.root+t*(dims.tip-dims.root);
   float q=.345f-(z+(t-span)*(dims.sweep-.345f*(dims.root-dims.tip)))/local;
   return skin(s,t,q,.027f+layer);
  };
  if(id==90){
   for(float k:{-1.f,1.f}){
    for(int j=0;j<2;j++){
     float h=j?.076f:.115f,o=j?.373f:.38f;
     for(int axis=0;axis<2;axis++){
      auto cp=[&](float x,float y){return axis?mark(x,y,.003f*j):mark(y,x,.003f*j);};
      quad(cp(0,h),cp(o*k,h),cp(o*k,-h),cp(0,-h),j?0x172127:0xe3e1d2);
     }
    }
   }
  }else if(id==15||id==21||s<0){
   bool red=id==15||id==21;
   auto point=[&](int i,int n,float r,float h){return mark(std::sin(i*2*pi/n)*r,std::cos(i*2*pi/n)*r,h);};
   if(!red){
    for(float sign:{-1.f,1.f}){
     quad(mark(.18f*sign,.131f,0),mark(.651f*sign,.131f,0),mark(.651f*sign,-.131f,0),mark(.18f*sign,-.131f,0),0x1b3353);
     quad(mark(.25f*sign,.095f,.003f),mark(.614f*sign,.095f,.003f),mark(.614f*sign,-.095f,.003f),mark(.25f*sign,-.095f,.003f),0xe9e8d8);
    }
    for(int i=0;i<32;i++)poly({mark(0,0,.008f),point(i,32,width,.008f),point(i+1,32,width,.008f)},0x182f4b);
   }
   for(int j=red?0:1;j<2;j++)for(int i=0;i<10;i++){
    float h=.009f+j*.006f,r=j?.296f:.333f;
    poly({mark(0,0,h),point(i,10,i%2?r*.39f:r,h),point(i+1,10,i%2?r:r*.39f,h)},j&&red?0xc61e19:0xf2efe2);
   }
  }
 }
 void movingWing(float s,const Input& i){
  for(bool outboard:{false,true}){
   float a=outboard?split:.166f,b=outboard?aileronEnd:split;
   float angle=outboard?s*i.roll*.36f:-i.flap*(jet()?.54f:.69f);
   V p=skin(s,a,joint),q=skin(s,b,joint);
   auto point=[&](float t,float chord,float lift=0.f){
    return hinge(skin(s,t,chord,lift),p,q,angle*s);
   };
   for(int n=0;n<5;n++){
    float l=a+(b-a)*n*.2f,r=a+(b-a)*(n+1)*.2f;
    quad(point(l,joint),point(r,joint),point(r,.88f),point(l,.88f),dims.upper,4);
    quad(point(l,.88f),point(r,.88f),point(r,1),point(l,1),lit(dims.upper,.89f),4);
    quad(point(l,1),point(r,1),point(r,joint,-.055f),point(l,joint,-.055f),lit(dims.upper,.44f));
    if(n)quad(point(l,joint,.001f),point(l+.001f,joint,.001f),point(l+.001f,1,.001f),point(l,1,.001f),0x535f63);
   }
   for(float x:{a,b})poly({point(x,joint),point(x,1),point(x,joint,-.055f)},0x565f62);
  }
 }

 void landingGear(float travel){
  if(travel<=.03f)return;
  const int type=id==51?10:id==90?11:id==86?12:id==15?13:id==4?14:15;
  auto fit=undercarriage::layout(type);
  // The pilot-visible airframe is in metres, with the origin at the eye.
  // Register the same legs beneath its own cambered wing and fuselage.
  const float scale=dims.span/fit.half;
  auto locate=[&](undercarriage::Leg& leg,V pivot){
   leg.hub=pivot+(leg.hub-leg.pivot)*scale;
   leg.pivot=pivot;
   leg.radius*=scale;
  };
  locate(fit.main,skin(1.f,fit.main.pivot.x/fit.half,.38f,-.08f));
  float z=fit.tail?dims.tailZ*.87f:id==4?2.96f:id==21?2.52f:id==86?1.62f:1.85f;
  locate(fit.aux,{0,fit.tail?-.71f:-.938f,z});
  undercarriage::emit(f,type,travel,[](V v){return v;},false,&fit);
 }

 void spine(bool wings){
  // Longitudinal sections give the props a visible cowling and the jets a
  // lower tapering nose. Leave a continuous opening around the pilot.
  float nose=id==4?4.9f:id==21?3.7f:id==86?2.85f:id==15?2.55f:id==90?2.98f:3.45f;
  float z=dims.tailZ;
  float extra=id==21?.095f:id==4?.071f:0;
  float form[][4]={
   {z,-.45f,.115f,.217f},{z*.84f,-.47f,jet()?.384f:.19f,jet()?.461f:.30f},
   {z*.52f,-.517f,jet()?.65f:.31f,.46f+extra},{-1.55f,-.546f,.476f,.49f+extra},
   {-.77f,-.518f,.49f,.464f},{-.36f,-.562f,.50f,.435f},{.68f,-.59f,.52f,.40f},
   {.98f,-.625f,.52f,.39f},{nose*.47f,-.664f,.495f,.376f},{nose*.66f,-.662f,.46f,.327f},
   {nose*.81f,-.638f,.447f,.292f},{nose*.92f,-.636f,.427f,.278f},
   {nose,-.635f,(id==4?.02f:.403f),id==4?.027f:.262f}
  };
  // The Phantom radome slopes below the bottom of the optical sight.
  if(id==4)for(auto& band:form)if(band[0]>1.f)
   band[1]-=.074f*(band[0]-1);
  auto section=[&](int k,int j){
   auto p=form[k];float a=j*pi/18;
   return V{p[2]*std::sin(a),p[1]+p[3]*std::cos(a),p[0]};
  };
  for(int i=1;i<13;i++)for(int j=-13;j<13;j++){
   if(i>=5&&i<=7&&j>=-8&&j<8)continue;
   float k=(j+.5f)*pi/18;
   C col=i>=8&&j>=-4&&j<4?(jet()?0x303939:0x343c2e):dims.upper;
   if(i<=3&&j>=-3&&j<3)col=lit(dims.upper,.74f);
   finish(section(i-1,j),section(i-1,j+1),section(i,j+1),section(i,j),
          lit(col,.53f+.28f*std::cos(k)-.087f*std::sin(k)),alloy);
   if((i>7||i==2)&&std::abs(j)<=5)
    rod(section(i,j),section(i,j+1),.0031f,0x171e1b,4,-1,false);
  }
  // Close the rear of the cowling. The projector and the two side pads
  // sit at different heights, and a lean can reveal the gap underneath.
  for(int j=-8;j<8;j++){
   V a=section(7,j),b=section(7,j+1);
   V shift{0,-.27f,-.219f};
   finish(a,b,b+shift,a+shift,0x8e9592,rubber);
  }
  if(!jet()){
   V origin{0,id==51?-.50f:-.57f,nose};
   float r=id==51?.314f:.359f;
   rod(origin,origin+V{0,0,.037f},r,0x48483e,40,r);
   rod(origin+V{0,0,.037f},origin+V{0,0,.26f},r,id==51?0xa12616:0x434a44,40,.211f);
   rod(origin+V{0,0,.26f},origin+V{0,0,.496f},.211f,0x792d1b,24,.057f);
   for(int i=-6;i<=6;i++){
    float t=i*pi/24;V p=origin+V{(r-.009f)*std::sin(t),(r-.009f)*std::cos(t),-.001f};
    rod(p,p+V{0,0,-.004f},.0045f,0x918677,6);
   }
   rod({0,-.06f,-1.53f},{0,.237f,-1.515f},.028f,0x434539,8,.012f);
   rod({0,.224f,-1.53f},{0,dims.fin-.081f,z+.26f},.0026f,0x34322d,5);
  }
  if(id==4){
   // Rear cockpit canopy, shoulders of both intakes and twin jet pipes.
   for(float s:{-1.f,1.f}){
    rod({s*.904f,-.86f,-1.17f},{s*.712f,-.804f,z+.37f},.49f,0x707a79,16,.404f);
    rod({s*.856f,-.829f,-1.22f},{s*.856f,-.826f,-1.15f},.43f,0x222729,16);
    rod({s*.466f,-.252f,-.602f},{s*.43f,-.25f,-2.76f},.045f,0x3f4842,10);
    for(int j=0;j<9;j++){
     auto arch=[&](int k){return V{s*.423f*std::cos(k*pi/18),-.32f+.561f*std::sin(k*pi/18),-1.76f};};
     rod(arch(j),arch(j+1),.024f,0x384443,8);
    }
   }
  }
  if(wings)for(float s:{-1.f,1.f})wing(s);
 }
 void tail(bool moving,const Input& i){
  float z=dims.tailZ,h=dims.fin,sweep=jet()?1.24f:.40f;
  V a{0,-.52f,z+.66f},b{0,h,z+.242f},top{0,h-.022f,z-.09f},bottom{0,-.45f,z-.13f};
  for(float s:{-1.f,1.f}){
   V m{s*.038f,0,0},w{s*.012f,0,0};
   if(!moving){
    V base{s*.046f,-.178f,z+sweep+(jet()?2.206f:1.26f)},cap{s*.023f,h-.041f,z+sweep+.35f};
    poly({a+m,base,cap,b+w},lit(dims.upper,s<0?1.08f:.81f));
    quad(base,cap,{-cap.x,cap.y,cap.z},{-base.x,base.y,base.z},dims.upper);
    rod(a+m,b+w,.009f,0x2c3130,6);
   }else{
    auto turn=[&](V p){return hinge(p,a,b,-.49f*i.rudder);};
    quad(a+m,b+w,turn(top+w),turn(bottom+w),lit(dims.finPaint,s<0?1.13f:.8f));
    quad(turn(top+w),turn(bottom+w),turn(bottom),turn(top),0x454846);
   }
   float y=dims.tailHeight,span=dims.tailWing;
   float root=jet()?1.56f:1.189f;
   V t{.084f*s,y,z+root+.36f},q{s*span,y-(id==4?.73f:.036f),t.z-dims.tailSweep};
   V p=t-V{0,.046f,root*.66f},r=q-V{0,.026f,.36f};
   V u=p-V{0,.024f,.43f},v=r-V{0,.017f,.216f};
   bool slabTail=id==4||id==21;
   auto tilt=[&](V k){return hinge(k,p,r,-i.pitch*s*.32f);};
   if(!moving&&!slabTail){
    quad(t,q,r,p,dims.upper);
    rod(t,q,.019f,0x959d9d,8,.009f);
   }else if(moving){
    if(slabTail){
     quad(tilt(t),tilt(q),r,p,dims.upper);
     rod(tilt(t),tilt(q),.016f,0x939da2,5,.007f);
    }
    quad(p,r,tilt(v),tilt(u),lit(dims.upper,.84f));
    rod(p,r,.009f,0x454c50,5);
   }
  }
 }
 void escapeHandle(float pull){
  // Shared seat pull. This is a virtual control, not a period fitting.
  V mount{0,-.748f,.063f};
  block(mount,.162f,.042f,.092f,0x272c2e);
  block(mount+V{0,.023f,0},.138f,.009f,.079f,0x992b21);
  stencil(mount+V{-.036f,.029f,-.034f},{1,0,0},{0,0,1},"EJECT",.0038f,0xffecbf);
  V top{0,-.639f+.106f*pull,.063f};
  for(float s:{-1.f,1.f}){
   V foot=mount+V{s*.049f,.027f,.008f};
   rod(foot,foot+V{0,.019f,0},.014f,0x202120,10);
   rod(foot+V{0,.019f,0},top+V{s*.049f,-.025f,0},.008f,0xb3afb0,10);
  }
  auto arch=[&](int i){
   float a=3.14159265f*i/24;
   return top+V{-.049f*std::cos(a),-.025f+.035f*std::sin(a),-.004f*std::sin(a)};
  };
  for(int j=0;j<24;++j)rod(arch(j),arch(j+1),.0105f,(j/2)%2?0xffc724:0x171a1a,10);
 }
 void handles(const Input& i){
  column(i.roll,-i.pitch);
  for(float s:{-1.f,1.f}){
   V a{.151f*s,-1.086f,.59f};
   V p=handle(Rudder,i).centre+V{.151f*s,0,s*.071f*i.rudder};
   rod(a,p+V{0,.091f,.018f},.022f,0x464943,8);
   block(p,.154f,.138f,.041f,0x7a796a,alloy);
   rod(p+V{-.071f,.068f,-.003f},p+V{.071f,.068f,-.003f},.013f,0x8a897a,9);
   for(float x:{-.063f,.063f})
    rod(a+V{x,0,-.03f},p+V{x,.068f,.009f},.01f,0x55594e,7);
   for(int j=0;j<5;j++)block(p+V{0,.021f*j-.042f,-.026f},.138f,.009f,.012f,0x262c2b);
  }
  // The three toggles share the same state as the corresponding levers.
  for(int n=0;n<3;n++){
   float k=n==0?i.gear:n==1?i.flap:i.brake;
   V centre=auxiliary(n).centre;
   V base=centre+V{0,0,.029f},end=centre+V{0,.020f*(k*2-1),0};
   rod(base,end,.0041f,bright,8,.0056f);
   rod(end,end+(end-base)*.19f,.0072f,n==2?0xa92920:0xc8b693,8,.0084f);
  }
  V t=handle(Throttle,i).centre;
  rod({-.301f,-.473f,.169f},t,.011f,steel,9);
  if(jet())rod({-.343f,-.473f,.169f},t-V{.042f,0,0},.009f,steel,8);
  rod(t-V{.048f,0,0},t+V{.039f,0,0},.025f,ink,12,.029f);
  for(int j=0;j<7;j++)rod(t+V{.008f*j-.027f,0,0},t+V{.008f*j-.024f,0,0},.028f,0x303434,9,-1,false);
  rod(t+V{.039f,0,0},t+V{.049f,0,0},.014f,0xc61a0e,9);
  for(Action act:{Gear,Flaps,Brake}){
   V b=handle(act,i).centre;
   V a{b.x,-.509f,act==Brake?.176f:.432f};
   rod(a,b,.008f,bright,8);
   if(act==Gear){
    rod(b-V{.017f,0,0},b+V{.017f,0,0},.031f,ink,16);
    rod(b+V{.017f,0,0},b+V{.019f,0,0},.018f,steel,12);
   }else if(act==Flaps){
    block(b,.058f,.017f,.047f,0xb5ae9c,alloy);
    rod(b-V{.029f,0,.021f},b+V{.029f,0,-.021f},.009f,0x998a62,8);
   }else ball(b,.026f,0x9c2417,12,7);
  }
 }
 void console(){
  // Auxiliary switch bank below the main panel, clear of the old artwork.
  block({.160f,-.678f,.636f},.247f,.145f,.009f,0x767d76,rubber);
  for(int n=0;n<3;n++){
   V base=auxiliary(n).centre+V{0,0,.042f};
   rod(base,base-V{0,0,.008f},.017f,steel,8);
   rod(base-V{0,0,.008f},base-V{0,0,.013f},.012f,0x262728,10);
   stencil(base+V{-.009f,.025f,-.001f},{1,0,0},{0,1,0},n==0?"G":n==1?"F":"B",.0058f,0xffe7c2);
   block(base+V{.024f,.018f,0},.008f,.003f,.003f,0xc8baa3);
   block(base+V{.024f,-.018f,0},.008f,.003f,.003f,0xc8baa3);
  }
  for(float x:{.046f,.273f})for(float y:{-.618f,-.737f})screw({x,y,.630f},{-1,0,0},{0,1,0},.0066f);
  block({0,-1.073f,.201f},.208f,.062f,.218f,0x343934,alloy);
  rod({0,-1.045f,.201f},{0,-.963f,.201f},.092f,0x2b302f,14,.045f);
  for(Action act:{Gear,Flaps,Brake}){
   bool brake=act==Brake;
   V b=handle(act,{}).centre;
   V m{b.x,-.505f,brake?.168f:.428f};
   block(m,.089f,.039f,.203f,0x7b807d,rubber);
   block(m+V{0,.019f,0},.021f,.006f,.119f,0x151a1a);
   stencil(m+V{-.031f,.0203f,-.088f},{1,0,0},{0,0,1},act==Gear?"GEAR":brake?"BRK":"FLP",.00386f,0xf4ddba);
   for(float x:{-.034f,.034f})screw(m+V{x,.021f,.079f},{-1,0,0},{0,0,1},.0064f);
  }
  stencil({-.376f,-.469f,.019f},{1,0,0},{0,0,1},"THR",.0043f,0xddd1ae);
  for(float s:{-1.f,1.f}){
   block({s*.322f,-.549f,.426f},.161f,.075f,.202f,0x6e7371,rubber);
   for(float dz:{.356f,.481f})screw({s*.383f,-.510f,dz},{-1,0,0},{0,0,1},.006f);
  }
 }

 // Recessed equipment housing. Keep the rear corners just inside the
 // registered silhouette, including where the Photo plate is transparent.
 void slab(float l,float t,float r,float b,float z,float rear,int tex){
  float end=std::min(rear,z+((b<124&&tex==2)?.013f:.048f));
  V a=px(l,t,z),d=px(l,b,z),e=px(r,t,z),g=px(r,b,z);
  auto foot=[=](V p){return px(p.u*.988f+.006f*(l+r),p.v*.982f+.009f*(t+b),end);};
  V aa=foot(a),dd=foot(d),ee=foot(e),gg=foot(g);
  quad(a,e,g,d,0xffffff,tex);
  finish(a,e,ee,aa,0xacb4b2,rubber);finish(d,g,gg,dd,0x58554d,rubber);
  finish(a,d,dd,aa,0x959289,rubber);finish(e,g,gg,ee,0x75736f,rubber);
  if(tex==1)quad(aa,ee,gg,dd,0x25281e);
 }
 void faces(){
  // Geometric collars around the live Photo apertures, measured on the
  // 1280 x 800 composite. The game still owns the scales and indications.
  static constexpr int pivots[6][11][4]={
   {{428,645,58,61},{690,760,45,44},{300,645,57,60},{965,626,50,51},{969,750,53,55},{843,708,46,48},{843,592,46,47},{708,646,60,60},{567,651,56,58}}, // 51
   {{641,600,63,67},{792,600,65,66},{335,600,65,68},{946,600,63,67},{351,741,45,45},{489,739,54,49},{626,741,48,49},{490,600,67,67},{921,740,52,52}}, // 90
   {{491,733,53,55},{362,733,54,55},{491,604,54,55},{643,720,69,72},{362,604,54,55},{958,738,48,49},{989,629,43,45},{889,589,43,44},{677,587,42,42},{782,588,42,43},{809,719,63,65}}, // 86
   {{529,714,53,55},{764,585,51,53},{519,585,53,55},{641,714,53,55},{755,714,53,55},{909,600,43,43},{1025,609,45,48},{881,719,44,45},{989,734,43,44},{1125,698,44,45},{642,587,50,49}}, // 15
   {{790,632,47,45},{790,743,47,45},{519,633,43,43},{647,742,48,45},{411,633,44,43},{923,680,33,33},{1016,599,37,35},{1016,760,34,34},{1016,680,34,33},{923,760,34,34},{647,634,55,50}}, // 4
   {{568,637,48,48},{567,748,46,47},{431,750,44,46},{302,640,50,49},{300,748,48,47},{938,659,39,39},{846,756,39,39},{1030,757,38,38},{938,757,38,39},{1029,659,39,39},{431,635,56,57}}, // 21
  };
  int k=id==51?0:id==90?1:id==86?2:id==15?3:id==4?4:5;
  for(auto& p:pivots[k])if(p[2])
   instrument(p[0]*.25f,p[1]*.25f,p[2]*.25f,p[3]*.25f,.625f);
 }
 struct Rib {float x,y,u,v;};
 void canopy(std::initializer_list<Rib> nodes){
  for(bool right:{false,true}){
   auto skinPoint=[&](float x,float y){return px(right?320-x:x,y,.608f-.000245f*y);};
   V k{0,0,.037f};
   for(auto p=nodes.begin()+1;p!=nodes.end();p++){
    auto prev=p-1;
    V a=skinPoint(prev->x,prev->y),b=skinPoint(p->x,p->y);
    V c=skinPoint(p->u,p->v),d=skinPoint(prev->u,prev->v);
    quad(a,b,c,d,0xffffff,2);
    finish(a,b,b+k,a+k,0x736e6b,alloy);
    finish(c,d,d+k,c+k,0x544e48,alloy);
    quad(a+k,b+k,c+k,d+k,0x444740);
    rod(c+k,d+k,.003f,0x15191a,5,-1,false);
   }
   auto p=nodes.end()-1;
   V end=skinPoint(p->u,p->v);
   V rail{right?.448f:-.448f,-.28f,.59f};
   V cap{right?.454f:-.454f,-.269f,.568f};
   rod(end,cap,.011f,lit(trim(),.4f),9);
   rod(cap,rail,.018f,lit(trim(),.65f),9);
   if(id==86){
    float l=right?289.5f:7.f;
    quad(px(l,131,.539f),px(l+20,131,.539f),px(l+20,143,.539f),px(l,143,.539f),0xffffff,2);
   }
   rod(rail,{right?.441f:-.441f,-.286f,.535f},.021f,0x393634,9);
   screw(rail-V{0,0,.024f},{-1,0,0},{0,1,0},.009f);
  }
  // A thin tint remains on the main piece of armoured glass.
  quad(px(115,30,.63f),px(205,30,.63f),px(251,123,1.03f),px(69,123,1.03f),0x9bdcea,0,8);
 }
 // Each break point follows the painted lip of this particular dashboard.
 // The return slopes down onto the forward deck to fill in a leaning view.
 struct Edge {float x,y;};
 void lip(std::initializer_list<Edge> nodes,float radius,bool leather=false){
  for(auto i=nodes.begin()+1;i!=nodes.end();i++){
   auto q=i-1;
   auto p=[&](const Edge& e,float t){
    // The Phantom's radar housing stands proud at z=.613. A full
     // roll of padding reaches .606, crossing its live screen. Keep
     // the centre run behind the housing, including the side returns.
     const float roll=(id==4&&e.x>=106&&e.x<=215)?.014f:.033f;
     return px(e.x,e.y+t*radius,.639f-roll*std::sin(t*pi));
   };
   for(int j=0;j<4;j++){
    float a=j*.25f,b=a+.25f;
    quad(p(*q,a),p(*i,a),p(*i,b),p(*q,b),0xffffff,2);
   }
   V a=p(*q,0),b=p(*i,0),c=p(*q,1),d=p(*i,1);
   V up{0,-.011f,.046f},rear{0,-.146f,.404f};
   finish(a,b,b+up,a+up,leather?0xbba280:0x868786,leather?hide:alloy);
   finish(a+up,b+up,b+rear,a+rear,0xa5a19d,rubber);
   V lower{0,-.417f,.003f};
   finish(a+rear,b+rear,b+rear+lower,a+rear+lower,0x5d6062,rubber);
   quad(c,d,d+up,c+up,0x1b2022);
  }
 }
 void glass(float width,float lowWidth,float top,float bottom,float shoulder=0){
  V a=px(160-width,top,.45f),b=px(160+width,top,.45f);
  V c=px(160+lowWidth,bottom,.538f),d=px(160-lowWidth,bottom,.538f);
  V l=shoulder?px(160-lowWidth-2,top+shoulder,.478f):a;
  V r=shoulder?px(160+lowWidth+2,top+shoulder,.478f):b;
  C edge=id==4?0xb9ad84:id==90?0x8e9594:0x679596;
  int tint=id==90?14:20;
  if(shoulder)quad(a,b,r,l,0x9ee6e3,0,tint);
  quad(l,r,c,d,0xa8e8e4,0,tint);
  V rim{0,.003f,.005f};
  for(auto s:{std::pair<V,V>{a,b},{l,d},{r,c},{a,l},{b,r}}){
   V o=s.first,k=s.second;
   if(dot(o-k,o-k)<.000001f)continue;
   quad(o,k,k+rim,o+rim,0xcce8e4,0,120);
   rod(o,k,.0015f,edge,6);
  }
  quad(mix(l,r,.08f),mix(l,r,.17f),mix(d,c,.35f),mix(d,c,.31f),0xeaffff,0,12);
 }
 void fw(){
  canopy({{160,14.7f,160,29.4f},{100,14.7f,115,29.4f},{96,16.9f,104,33},
          {83,33,93,45},{62,59,72,71},{43,83,52,96},{22,110,34,117},{0,137,15,142}});
  for(int side:{-1,1}){
   auto point=[&](float t,bool outer){
    return px(160+side*((outer?58.9f:47.6f)-16*t),30+67*t,.628f+.302f*t);
   };
   for(int i=0;i<9;i++){
    float t=i/9.f,k=(i+1)/9.f;
    V a=point(t,0),b=point(k,0);
    quad(a,b,point(k,1),point(t,1),0xffffff,2);
    rod(a+V{0,0,.021f},b+V{0,0,.021f},.007f,0x151b1c,6);
   }
  }
  lip({{0,137},{28,133},{39,129},{56,119},{71,110},{94,100},{117,96},{130,94.6f},
       {190,94.6f},{203,96},{226,100},{249,110},{264,119},{281,129},{292,133},{320,137}},16,true);
  slab(65,113,255,137,.655f,.734f,2);
  slab(36,129,284,137.2f,.653f,.677f,2);
  slab(97.8f,118.6f,137.1f,126.6f,.628f,.661f,1);
  slab(174.2f,112.5f,189,125.5f,.629f,.66f,2);
  slab(174,174.8f,211,197.2f,.644f,.658f,1);
  glass(26.5f,23.6f,51.3f,87.6f);
  slab(145,86.8f,175,99.8f,.514f,.591f,2);
  slab(150,99.8f,170.3f,114.5f,.518f,.589f,2);
  for(int s:{-1,1}){
   float x=s<0?135.3f:181.3f;
   slab(x,78,x+3.5f,92.3f,.519f,.553f,2);
   rod(px(160+s*22,90,.53f),px(160+s*11,90,.532f),.008f,0x353c3a,9);
  }
  block({0,-.15f,.606f},.097f,.075f,.092f,0x686565,rubber);
 }
 void sabre(){
  canopy({{160,19.3f,160,34},{141,20,145,34.6f},{124,23,130,36.4f},
    {100,31,110,42},{83,40,93,50},{63,55,75,62},{45,73,59,75},{32,90,47,90},
    {22,106,37,106},{15,121,30,121},{9,140.5f,24,140.5f}});
  lip({{0,150},{10,141},{23,126.2f},{46,127},{58,124},{64,117.6f},{114,117.6f},
       {127,125},{196,125},{206,119.6f},{251,119.6f},{262,123},{269,128.8f},{292,132},{310,141},{320,150}},9);
  slab(22,133,298,150,.655f,.736f,1);
  slab(62,121,117,133,.651f,.723f,2);
  slab(202,122,258,133,.65f,.699f,2);
  slab(21,126,44,148,.623f,.656f,2);
  slab(262,136,291,152,.607f,.659f,2);
  slab(0,173.7f,47.5f,200,.641f,.661f,1);
  slab(57.4f,158.6f,73.3f,198.8f,.635f,.657f,1);
  glass(46.8f,39.4f,51.5f,106.5f);
  for(float x:{114.f,193.f})slab(x,84.6f,x+13,121.4f,.516f,.588f,2);
  slab(120,107,202,122,.529f,.599f,2);
  slab(133,102.3f,188,127.5f,.506f,.565f,2);
  slab(139,139,158,149.8f,.634f,.66f,1);
 }
 void mig15(){
  canopy({{160,27.4f,160,41},{128,31.4f,135,43},{104,40,114,49},
       {82,52,94,60},{66,65,79,71},{51,80,65,84},{38,96,53,97},
       {28,111,43,111},{16,133,31,133}});
  lip({{0,137},{24,126},{47,123},{79,117.8f},{115,112.4f},{202,112.4f},
       {242,117.4f},{270,123},{297,126.4f},{320,137}},13.1f);
  slab(18,131,302,140,.655f,.718f,1);
  slab(49,123,271,131,.654f,.706f,2);
  slab(48.5f,138,98.8f,165.1f,.627f,.657f,1);
  slab(46,167,98.9f,200,.639f,.661f,1);
  slab(265,188,290,198.2f,.629f,.662f,2);
  glass(38.5f,32,54.4f,104.5f);
  for(float x:{119.6f,191.6f})slab(x,92.1f,x+8,111,.516f,.588f,2);
  slab(122,103.7f,198,115,.53f,.613f,2);
  slab(115,108.2f,157.5f,128.3f,.509f,.583f,2);
  slab(157.4f,112.7f,205.4f,125.7f,.519f,.591f,2);
  rod(px(186,119,.511f),px(193,126,.475f),.0036f,0x9f271e,8);
 }
 void phantom(){
  canopy({{160,19.4f,160,29.2f},{142,20,145,30},{125,23,130,32.9f},{101,31,106,41.2f},
    {83,40,91,47},{61,55,70,58},{42,73,53,73},{26,90,37,90},
    {15,105,26,105},{7,124,17,124},{3,139,14,139}});
  quad(px(93,43,.567f),px(127,31.6f,.567f),px(131,40.2f,.567f),px(96,52,.567f),0xffffff,2);
  for(float x:{80.f,137.f,148.f,159.f,170.f,182.f,203.f,217.f,228.f,238.f}){
   float y=30.f+(x-160)*(x-160)*.0027f;
   rod(px(x,y-2,.588f),px(x,y+4,.59f),.0047f,brass,7,.0031f);
  }
  lip({{0,137},{21,139.5f},{43,134},{44,125},{66,121},{106,117},{215,114},
       {270,114},{279,120},{280,133},{300,139},{320,137}},9);
  slab(47,124,278,140,.655f,.717f,2);
  slab(78,100,102,118,.579f,.653f,2);
  slab(216,122.8f,262,135.3f,.628f,.656f,2);
  slab(107,103,214,142,.613f,.678f,1);
  slab(109,117,144,141,.605f,.627f,2);
  slab(94,121.8f,108.1f,141.7f,.602f,.671f,2);
  slab(55.8f,145.7f,89.8f,179.7f,.636f,.656f,1);
  slab(90.1f,174.2f,141,197.8f,.637f,.656f,1);
  slab(274,171,308,198,.633f,.661f,2);
  glass(22.3f,46.6f,50.7f,99.1f,14.7f);
  for(float x:{110.7f,202.f})slab(x,75,x+7,106,.514f,.599f,2);
  slab(116,98,204,106,.53f,.628f,2);
 }
 void fishbed(){
  canopy({{160,19.6f,160,34.5f},{136,20.7f,138,35.1f},{108,27.3f,119,38.3f},
   {91,35,101,44},{70,50,83,56},{54,66,68,71},{41,85,57,85},{35,100,50,100},
   {32,120,49,120},{28,126,45,128},{0,132,0,140}});
  lip({{0,132},{36,128},{50,122},{57,108},{71,105},{73,92},{93,90},{93,79},{118,79},
       {120,91},{138,93},{146,96},{174,96},{202,96},{202,104.5f},{245,104.5f},
       {247,109},{261,116},{271,124},{284,127},{320,132}},9);
  slab(49,123,271,141,.648f,.728f,1);
  slab(72.5f,94.5f,135.25f,117,.619f,.684f,1);
  // Keep the live texture inside the brushed top and side edges of
  // the narrow upper instrument housing, clear of the outside view.
  slab(93.25f,78,116.6f,100.8f,.579f,.641f,1);
  slab(74.8f,117.2f,121.5f,135.6f,.604f,.669f,1);
  slab(136,95.7f,200.8f,139.7f,.627f,.682f,2);
  slab(146,88.6f,174.3f,110.4f,.575f,.667f,2);
  slab(139,109.3f,181.7f,140.4f,.562f,.657f,2);
  slab(196,124.1f,243,140.6f,.613f,.659f,1);
  slab(201.3f,108.4f,245.4f,124.1f,.637f,.671f,2);
  slab(247.2f,125.7f,266,140,.62f,.656f,2);
  glass(23,30.3f,45.6f,91,9.2f);
  for(float x:{124.f,189.5f})slab(x,64.5f,x+6,96,.521f,.614f,2);
 }
 void panel(){
  if(id==51){deck();sight();windshield();faces();return;}
  float limit=id==90?137:id==86?150:id==21?133:140;
  // Static artwork tops the live instrument sheet. Cut at the silhouette
  // so terrain pixels can never be dragged sideways along with the cockpit.
  slab(0,limit,320,200,.655f,.74f,1);
  block({0,-.56f,.689f},1.024f,.09f,.07f,0x434541,alloy);
  block({0,-.68f,.68f},.88f,.19f,.088f,0x333937,alloy);
  if(id==90)fw();
  else if(id==86)sabre();
  else if(id==15)mig15();
  else if(id==4)phantom();
  else fishbed();
  faces();
 }
};
} // namespace detail

// Build once per type. Append only the articulated section after resizing
// to the fixed face count. This avoids rebuilding the cockpit on a keypress.
inline void build(std::vector<vc::Face>& faces,int id,bool wings=true){
 detail::Aircraft plane(faces,id);
 faces.reserve(faces.size()+13100);
 plane.spine(wings);plane.tail(false,{});plane.surround();plane.rear();plane.panel();plane.console();
}
inline void move(std::vector<vc::Face>& faces,int id,float roll,float pitch,float throttle,
                 float rudder,float flap,float gear,float brake,float pull=0,bool wings=true){
 detail::Aircraft plane(faces,id);
 plane.escapeHandle(pull);
 auto cmd=detail::commands(roll,pitch,throttle,rudder,flap,gear,brake);
 plane.handles(cmd);plane.tail(true,cmd);
 if(wings){
  plane.movingWing(-1,cmd);plane.movingWing(1,cmd);
  plane.landingGear(cmd.gear);
 }
}
} // namespace fleet
