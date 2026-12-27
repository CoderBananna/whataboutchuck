// Air Combat Flight Deck • hangar aircraft. GPL-2.0-or-later.
// Approximate dimensions in metres. Origin on the floor under the wing,
// starboard +X, up +Y, nose -Z. All artwork is generated with the geometry.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace showplanes {
namespace workshop {
using V=vc::Point;
using C=uint32_t;
using Faces=std::vector<vc::Face>;
constexpr C rubber=0x222632,ink=0x14191e,steel=0x889096,silver=0xbfc9d2,
 ivory=0xf5f0d9,red=0xc82920,ochre=0xe8ab2d,navy=0x153151,orange=0xef6117;
constexpr float pi=3.14159265f;
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float t){return {a.x*t,a.y*t,a.z*t};}
inline V blend(V a,V b,float k){return a+(b-a)*k;}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V a){return a*(1.f/std::sqrt(std::max(1.e-12f,dot(a,a))));}
inline C light(C rgb,float k){
 auto channel=[=](int n){return unsigned(std::clamp(k*((rgb>>n)&255),0.f,255.f))<<n;};
 return channel(16)|channel(8)|channel(0);
}
struct Section {float z,y,w,h;};
struct Foil {float span,root,tip,lead,sweep,y,rise;};
struct Model {
 Faces& out;int id;
 explicit Model(Faces& dst,int type):out(dst),id(type){}
 float height=1.65f,slope=0;
 C coat=orange,belly=0xeb621b,tip=ivory;
 bool prop=false,east=false;
 Foil wing{},tail{};
 std::vector<Section> rings;
 void face(std::initializer_list<V> points,C c,int a=255){out.push_back({std::vector<V>(points),c,0,a});}
 void quad(V a,V b,V c,V d,C col,int alpha=255){face({a,b,c,d},col,alpha);}
 void box(V p,float w,float h,float d,C c){
  V x{w,0,0},y{0,h,0},z{0,0,d};
  V a=p-(x+y+z)*.5f,b=a+x,e=a+z,f=e+x;
  quad(a,b,b+y,a+y,light(c,.95f));quad(e,f,f+y,e+y,light(c,.75f));
  quad(a,e,e+y,a+y,light(c,.72f));quad(b,f,f+y,b+y,light(c,.89f));
  quad(a+y,b+y,f+y,e+y,light(c,1.12f));quad(a,b,f,e,light(c,.57f));
 }
 void rod(V a,V b,float r,C col,int n=7,float end=-1,bool capped=true){
  if(end<0)end=r;
  V dir=unit(b-a),u=unit(cross(dir,std::abs(dir.y)>.8f?V{1,0,0}:V{0,1,0})),v=cross(dir,u);
  vc::Face first,last;
  if(capped){first.rgb=light(col,.81f);last.rgb=light(col,1.06f);}
  V k=u;
  for(int i=1;i<=n;i++){
   float t=2*pi*i/n;V j=u*std::cos(t)+v*std::sin(t);
   float f=.87f+.14f*(k.y+j.y)+.046f*(j.x+k.x);
   quad(a+k*r,b+k*end,b+j*end,a+j*r,light(col,f));
   if(capped){first.points.push_back(a+k*r);last.points.push_back(b+k*end);}
   k=j;
  }
  if(capped){out.push_back(std::move(first));out.push_back(std::move(last));}
 }
 void line(V a,V b,float r,C c){rod(a,b,r,c,4,-1,false);}
 // Short, square service lettering. Adjoining pixels share a polygon.
 template<class F>void code(F at,const char* label,float size,C c){
  auto glyph=[](char ch){
   switch(ch){
   case '0':return 075557;case '1':return 026227;case '2':return 071747;
   case '3':return 071717;case '4':return 055711;case '5':return 074717;
   case '6':return 074757;case '7':return 071122;case '8':return 075757;
   case '9':return 075717;case '-':return 000700;case 'A':return 025755;
   case 'B':return 065656;case 'C':return 034443;case 'D':return 065556;
   case 'E':return 074647;case 'F':return 074644;case 'G':return 034553;
   case 'I':return 072227;case 'L':return 044447;case 'M':return 057555;
   case 'N':return 055755;case 'P':return 065644;case 'R':return 065655;
   case 'S':return 034216;case 'T':return 072222;case 'U':return 055557;
   case 'V':return 055552;case 'X':return 055255;case 'Y':return 055222;
   default:return 0;}
  };
  int n=0;while(label[n])++n;
  for(int i=0;i<n;i++){
   int bits=glyph(label[i]);
   for(int j=0;j<5;j++,bits>>=3)for(int k=0;k<3;k++)if(bits&(4>>k)){
    int l=k;while(k<2&&(bits&(2>>k)))++k;
    float x0=(4*i+l-2*n+.5f)*size,x1=x0+(k-l+1.02f)*size;
    float y0=(j-2.5f)*size,y1=y0+size*1.02f;
    quad(at(x0,y0),at(x1,y0),at(x1,y1),at(x0,y1),c);
   }
  }
 }
 template<class F>void emblem(F at,float r){
  auto p=[&](float x,float y,float h){return at(x*r,y*r,h);};
  if(id==90||id==109||id==110||id==163||id==262){
   for(int i=0;i<2;i++)for(int j=0;j<2;j++){
    float w=i?.20f:.32f,h=i?.012f:0;
    auto k=[&](float x,float y){return j?p(y,x,h):p(x,y,h);};
    for(int u=-4;u<4;u++){
     float a=u*.25f,b=a+.25f;
     quad(k(a,-w),k(b,-w),k(b,w),k(a,w),i?ink:ivory);
    }
   }return;
  }
  auto point=[&](int i,int n,float scale,float h){
   float t=2*pi*i/n;return p(scale*std::sin(t),scale*std::cos(t),h);
  };
  if(!east){
   for(float s:{-1.f,1.f}){
    auto bar=[&](float l,float w,float h,C c){quad(p(.6f*s,-w,h),p(l*s,-w,h),p(l*s,w,h),p(.6f*s,w,h),c);};
    bar(1.86f,.401f,0,navy);bar(1.75f,.293f,.006f,ivory);
    if(!prop&&id!=1)bar(1.75f,.087f,.012f,red);
   }
   for(int i=0;i<22;i++)face({p(0,0,.016f),point(i,22,1,.016f),point(i+1,22,1,.016f)},navy);
  }
  for(int j=0;j<=(east?1:0);j++)for(int i=0;i<10;i++){
   float h=.026f+j*.009f,radius=east&&!j?1.06f:.911f;
   face({p(0,0,h),point(i,10,radius*(i%2?.385f:1),h),point(i+1,10,radius*(i%2?1:.385f),h)},j?red:ivory);
  }
 }
 float axis(float z)const{return height-slope*z;}
 void design(){
  prop=id==51||id==90;east=id==15||id==21;
  switch(id){
  case 51:
   height=1.665f;slope=.169f;coat=0xb8c4cc;belly=0x9fadb7;tip=red;
   wing={5.64f,2.67f,1.11f,-1.29f,.69f,-.445f,.54f};tail={1.89f,1.19f,.52f,3.93f,.86f,.057f,.017f};
   rings={{-3.42f,0,.386f,.392f},{-3.03f,0,.444f,.468f},{-2.48f,0,.479f,.532f},{-1.94f,0,.498f,.563f},{-1.19f,0,.531f,.616f},
    {-.58f,0,.536f,.621f},{-.16f,0,.551f,.639f},{.61f,0,.543f,.66f},{1.32f,0,.482f,.606f},
    {1.74f,0,.442f,.551f},{2.13f,0,.398f,.489f},{2.51f,0,.365f,.44f},{2.88f,0,.321f,.399f},
    {3.25f,0,.282f,.355f},{3.61f,0,.226f,.312f},{4.41f,.04f,.164f,.249f},{5.4f,.084f,.06f,.157f}};
   break;
  case 90:
   height=1.64f;slope=.192f;coat=0x606f67;belly=0xb2c2ba;tip=0xe7ac2c;
   wing={5.25f,2.895f,1.21f,-1.38f,.915f,-.418f,.5f};tail={1.77f,1.22f,.483f,3.52f,.718f,.14f,.028f};
   rings={{-2.71f,0,.597f,.606f},{-2.584f,0,.635f,.642f},{-2.32f,0,.64f,.649f},{-1.57f,0,.635f,.642f},{-1.23f,0,.566f,.656f},
    {-.89f,0,.548f,.677f},{-.24f,0,.535f,.66f},{.452f,0,.511f,.63f},{.952f,0,.46f,.592f},{1.554f,0,.386f,.51f},
    {2.52f,0,.284f,.386f},{3.18f,0,.225f,.332f},{3.57f,0,.187f,.298f},{4.71f,.04f,.081f,.199f}};
   break;
  case 86:
   height=1.656f;coat=0xbcc8ce;belly=0x8b9da5;tip=ochre;
   wing={5.66f,3.57f,1.46f,-2.44f,3.94f,-.504f,.344f};tail={1.996f,1.61f,.635f,3.24f,1.41f,.46f,.09f};
   rings={{-5.43f,0,.525f,.546f},{-5.29f,0,.635f,.646f},{-4.96f,0,.682f,.709f},{-4.44f,0,.716f,.803f},
    {-3.85f,0,.744f,.898f},{-3.07f,0,.755f,.953f},{-2.14f,0,.778f,.98f},{-1.84f,0,.784f,.956f},
    {-1.24f,0,.77f,.926f},{-.54f,0,.752f,.897f},{.72f,0,.73f,.824f},{1.69f,.05f,.69f,.761f},
    {2.74f,.097f,.599f,.621f},{3.76f,.083f,.519f,.541f},{4.81f,.033f,.443f,.462f},{5.28f,0,.404f,.424f}};
   break;
  case 15:
   height=1.579f;coat=0xb9c3c5;belly=0x8b999c;tip=0xb52e23;
   wing={5.04f,3.3f,1.41f,-2.23f,3.6f,-.133f,-.129f};tail={1.88f,1.39f,.573f,3.253f,1.25f,1.35f,-.043f};
   rings={{-4.81f,0,.435f,.453f},{-4.61f,0,.598f,.588f},{-4.28f,0,.668f,.674f},{-3.78f,0,.73f,.787f},
    {-3.23f,0,.787f,.86f},{-2.4f,0,.832f,.925f},{-1.7f,0,.864f,.96f},{-.81f,0,.82f,.899f},
    {.43f,0,.742f,.78f},{1.52f,0,.685f,.732f},{2.83f,0,.587f,.56f},{3.74f,0,.489f,.456f},{4.392f,0,.456f,.436f}};
   break;
  case 4:
   height=1.858f;coat=0x657354;belly=0xa1b1b3;tip=0x3b4f46;
   wing={5.85f,5.21f,1.13f,-3.36f,5.12f,-.664f,.141f};tail={2.76f,2.312f,.79f,4.49f,1.91f,.14f,-1.07f};
   rings={{-10.35f,.082f,.016f,.016f},{-9.96f,.11f,.027f,.026f},{-9.42f,.082f,.256f,.26f},
    {-8.399f,.021f,.558f,.583f},{-7.94f,0,.616f,.646f},{-7.11f,0,.653f,.741f},{-6.44f,.039f,.67f,.78f},
    {-5.59f,.04f,.698f,.797f},{-4.55f,0,.738f,.94f},{-3.78f,0,.813f,1.013f},{-2.51f,0,1.058f,1.035f},
    {-1.495f,0,1.15f,1.0f},{-.272f,0,1.229f,.97f},{1.91f,0,1.274f,.898f},{3.4f,.163f,.921f,.694f},
    {4.34f,.286f,.829f,.595f},{5.34f,.337f,.631f,.443f},{6.58f,.327f,.516f,.341f},{7.381f,.278f,.133f,.193f}};
   break;
  case 21:
   height=1.7f;coat=0x9eafac;belly=0x829da6;tip=0x426a54;
   wing={3.58f,5.353f,.612f,-2.504f,5.486f,-.316f,-.126f};tail={1.938f,1.973f,.55f,3.603f,1.915f,-.031f,-.021f};
   rings={{-6.842f,0,.476f,.478f},{-6.27f,0,.606f,.616f},{-5.629f,0,.65f,.678f},{-5.12f,0,.655f,.737f},
    {-4.455f,0,.663f,.761f},{-3.65f,0,.685f,.803f},{-2.415f,0,.704f,.854f},{-1.54f,0,.762f,.868f},
    {-.65f,0,.752f,.821f},{1.069f,0,.727f,.797f},{2.715f,0,.692f,.707f},{3.969f,0,.634f,.642f},
    {4.89f,0,.524f,.567f},{5.56f,0,.499f,.489f}};
   break;
  default:
   wing={4.268f,1.985f,.853f,-1.04f,.725f,-.082f,.029f};tail={1.98f,1.156f,.61f,2.731f,.711f,.708f,-.025f};
   rings={{-5.19f,0,.034f,.035f},{-4.962f,0,.162f,.149f},{-4.588f,0,.348f,.331f},{-4.13f,0,.498f,.476f},
    {-3.664f,0,.601f,.585f},{-3.162f,0,.693f,.669f},{-2.85f,0,.73f,.73f},{-1.85f,0,.73f,.73f},
    {-1.471f,0,.734f,.73f},{-.71f,0,.736f,.728f},{.297f,0,.733f,.703f},{1.314f,0,.65f,.659f},{2.12f,0,.537f,.556f},
    {3.132f,0,.383f,.422f},{4.096f,0,.248f,.274f}};
  }
 }

 V circumference(const Section& p,int index,float add=0)const{
  float t=pi*index/12.f;
  return {(p.w+add)*std::cos(t),axis(p.z)+p.y+(p.h+add)*std::sin(t),p.z};
 }
 Section at(float z)const{
  for(size_t j=1;j<rings.size();j++)if(z<=rings[j].z){
   auto p=rings[j-1],q=rings[j];float f=std::clamp((z-p.z)/(q.z-p.z),0.f,1.f);
   return {z,p.y+(q.y-p.y)*f,p.w+(q.w-p.w)*f,p.h+(q.h-p.h)*f};
  }
  return rings.back();
 }
 V flank(float s,float z,float y,float h=.009f)const{
  auto a=at(z);
  float r=std::clamp(y/a.h,-.99f,.99f);
  return {s*(a.w*std::sqrt(1-r*r)+h),axis(z)+a.y+y,z};
 }
 void body(){
  for(size_t i=1;i<rings.size();i++){
   auto a=rings[i-1],b=rings[i];
   for(int j=-6;j<18;j++){
    if(id==1&&i==7&&j>=-2&&j<3)continue; // hatch
    if(id==1&&i>=6&&i<=8&&j>=3&&j<9)continue; // cockpit
    float az=pi*(j+.5f)/12,up=std::sin(az),side=std::cos(az);
    C c=up<-.47f?belly:coat;
    if(id==51){
     if(i<=2)c=red;
     if(i>=9&&i<=13)c=i%2?ivory:0x272c34;
     if(i>2&&i<7&&up>.67f)c=0x414b35;
    }
    if(id==90){
     if(i<=2||i==12)c=tip;
     else if(up>.5f)c=0x455448;
     else if(up<.02f)c=belly;
    }
    if(id==86&&(i==1||i==7||i==9))c=ink;
    if(id==86&&i==8)c=ochre;
    if(id==15&&i<=2)c=red;
    if(id==4)c=(i<5?0x293136:up<-.45f?belly:std::sin(i*2.4f+az*2)>.5f?0x887053:std::cos(az*4+i*2)>.2f?0x414e39:coat);
    if(id==21&&i==1)c=steel;
    if(id==1&&i==1)c=0xe3b27c;
    float sparkle=std::max(0.f,.61f*side+.79f*up);
    float k=.86f+.185f*up+.051f*side+.075f*std::pow(sparkle,10.f)+.026f*std::sin(i*31+j*3);
    quad(circumference(a,j),circumference(a,j+1),circumference(b,j+1),circumference(b,j),light(c,k));
    if(i>1&&j>=-3&&j<15){
     auto next=a;next.z+=.012f;
     quad(circumference(a,j,.002f),circumference(next,j,.002f),circumference(next,j+1,.002f),circumference(a,j+1,.002f),light(c,k*.58f));
    }
   }
  }
  for(float s:{-1.f,1.f}){
   float markZ=id==51?1.18f:id==90?1.67f:id==86?.022f:id==15?1.671f:id==21?2.672f:id==4?-5.664f:1.19f;
   float r=id==90?.312f:id==51?.29f:id==4?.241f:.34f;
   emblem([&](float x,float y,float h){return flank(s,markZ-x*s,y,h+.021f);},r);
   float numberZ=id==1?-1.31f:id==51?.138f:id==90?.42f:id==86?-3.95f:id==15?-3.54f:id==4?-6.927f:-4.95f;
   auto label=id==1?"X-1":id==51?"B7":id==90?"12":id==86?"FU-86":id==15?"23":id==4?"414":"21";
   code([&](float x,float y){return flank(s,numberZ+x*s,y+.051f);},label,id==1?.061f:id==51?.082f:.089f,east?red:id==90?ivory:navy);
   if(id==1)code([&](float x,float y){return flank(s,numberZ+x*s,y-.19f);},"BELL",.014f,navy);
   if(!prop&&id!=1){
    float z=id==4?-6.178f:id==21?-3.971f:id==15?-2.525f:-2.892f;
    face({flank(s,z-.128f,.47f),flank(s,z+.128f,.47f),flank(s,z,.263f)},red);
    face({flank(s,z-.084f,.45f,.013f),flank(s,z+.084f,.45f,.013f),flank(s,z,.315f,.013f)},ochre);
   }
  }
 }
 void door(){
  // Matching cylindrical removable door. The pilot and animation are
  // independent parts in the hangar. This helper returns the closed pose.
  Section a{-2.85f,0,.73f,.73f},b{-1.85f,0,.73f,.73f};
  for(int j=-2;j<3;j++){
   V p=circumference(a,j),q=circumference(a,j+1),r=circumference(b,j+1),s=circumference(b,j);
   quad(p,q,r,s,light(orange,.91f+.17f*std::sin((j+.5f)*pi/12)));
   V d{.022f,0,0};quad(p-d,q-d,r-d,s-d,0x5a603e);
   quad(p,p-d,q-d,q,steel);quad(s,s-d,r-d,r,steel);
   line(p,q,.008f,0x844224);line(s,r,.008f,0x844224);
   if(j==-2||j==2)line(j==-2?p:q,j==-2?s:r,.008f,0x723d20);
  }
  box({.724f,1.78f,-2.72f},.048f,.096f,.09f,0x60412b);
  rod({.761f,1.78f,-2.73f},{.761f,1.78f,-2.583f},.019f,steel,8);
  rod({.672f,1.78f,-2.73f},{.672f,1.812f,-2.54f},.017f,0x68563c,8);
 }
 void hood(){
  if(id==1){
   // A deep, open well behind the removable door.
   box({0,1.227f,-2.33f},1.051f,.087f,1.16f,0x494936);
   box({0,1.58f,-2.27f},.496f,.089f,.423f,0x614432);
   box({0,1.873f,-2.003f},.514f,.671f,.099f,0x594833);
   box({0,1.80f,-2.94f},.886f,.591f,.127f,0x262b26);
   for(float x:{-.265f,-.083f,.105f,.279f})rod({x,1.931f,-2.879f},{x,1.931f,-2.852f},.061f,ink,10);
   for(int j=-2;j<3;j++)for(int k:{6,7})line(circumference(rings[k],j),circumference(rings[k],j+1),.016f,0x754022);
   line(circumference(rings[6],-2),circumference(rings[7],-2),.016f,0x734022);
   line(circumference(rings[6],3),circumference(rings[7],3),.016f,0x734022);
  }
  float front=id==51?-.66f:id==90?-1.013f:id==86?-3.97f:id==15?-3.27f:id==4?-7.34f:id==21?-5.12f:-3.162f;
  float back=id==51?1.48f:id==90?1.055f:id==86?-1.21f:id==15?-1.054f:id==4?-3.46f:id==21?-2.48f:-1.471f;
  float peak=id==4?.721f:id==1?.404f:prop?.609f:.645f;
  float foot=id==1?2.166f:axis(front)+(prop?.51f:id==86?.774f:id==15?.743f:id==4?.732f:.601f);
  if(id!=1){
   V seatFront{0,foot+.026f,front},seatBack{0,foot+.026f-(back-front)*slope*.8f,back};
   V left{-.357f,0,0};
   auto a=blend(seatFront,seatBack,.111f),b=blend(seatFront,seatBack,.852f);
   quad(a+left,b+left,b-left,a-left,ink);
   for(int i=0;i<=(id==4?1:0);i++){
    float z=front+(back-front)*(id==4?.33f+i*.387f:.466f);
    float base=foot-(z-front)*slope*.8f;
    box({0,base+.249f,z},.432f,.411f,.109f,0x424840);
    box({0,base+.434f,z},.237f,.166f,.105f,0x383128);
    for(float s:{-1.f,1.f})line({s*.105f,base+.424f,z-.068f},{s*.142f,base+.146f,z-.07f},.022f,0x9c895f);
   }
  }
  float plan[]={0,.176f,.326f,.53f,.741f,.897f,1};
  float rise[]={.032f,.726f,.976f,1,.824f,.495f,.031f};
  auto pane=[&](int j,int k){
   float t=plan[j],z=front+(back-front)*t;
   float width=id==1?at(z).w*.7071f:(id==4?.484f:.423f)*(j==0?.662f:j==6?.57f:1.f);
   float y=id==1?axis(z)+at(z).h*.7071f:foot-slope*(z-front)*.80f;
   if(id==1&&(j==0||j==6)){
    float d=(3.f+6.f*k/8.f)*pi/12.f;
    return V{at(z).w*std::cos(d),axis(z)+at(z).h*std::sin(d),z};
   }
   float a=k*pi/8;
   return V{width*std::cos(a),y+peak*rise[j]*std::sin(a),z};
  };
  C trim=id==1?orange:id==90?0x444a41:id==4?0x343d35:light(coat,.83f);
  for(int j=1;j<7;j++)for(int k=0;k<8;k++){
   V a=pane(j-1,k),b=pane(j,k),c=pane(j,k+1),d=pane(j-1,k+1);
   bool solid=(j>=6&&id!=1)||(id==90&&j>=5);
   quad(a,b,c,d,solid?trim:light(0x6292a8,.76f+.085f*k),solid?255:id==1?66:146);
   if(k==0||k==4||(id==1&&(k==2||k==6)))rod(a,b,k==0?.027f:.012f,trim,5,-1,false);
   if(k==7)rod(c,d,.027f,trim,5,-1,false);
   if(j==2||j==5||(id==4&&j==3)||id==1)rod(b,c,.017f,trim,5,-1,false);
  }
  for(float s:{-1.f,1.f})for(int j=1;j<7;j++){
   V a=pane(j-1,s>0?0:8),b=pane(j,s>0?0:8);
   float d=id==1?.113f:.232f;
   if(id!=1)quad(a,b,b-V{0,d,0},a-V{0,d,0},light(coat,.76f));
  }
 }

 void surfaces(float s,bool rear){
  const auto& spec=rear?tail:wing;
  auto pos=[&](float v,float u,float dz=0.f){
   float fold=(!rear&&id==4)?1.24f*std::max(0.f,v-.631f):0;
   float round=prop&&!rear?std::max(0.f,(v-.899f)*9.90f):0;
   float chord=(spec.root+(spec.tip-spec.root)*v)*(1-.56f*round*round);
   float z=spec.lead+spec.sweep*v+chord*u+.27f*round*round;
   float y=axis(z)+spec.y+spec.rise*v+fold;
   return V{s*v*spec.span,y+dz,z};
  };
  auto p=[&](float v,float u,float dy=0.f){
   float depth=(spec.root+(spec.tip-spec.root)*v)*(prop?.066f:.043f);
   return pos(v,u,depth*std::sin(u*pi)+dy);
  };
  const float stations[]={.013f,.169f,.25f,.344f,.421f,.537f,.632f,.728f,.798f,.872f,.932f,.976f,1.f};
  const float q[]={0,.06f,.262f,.53f,.764f,1};
  for(int i=1;i<=12;i++){
   float a=stations[i-1],b=stations[i];
   for(int j=1;j<=5;j++){
    float x=q[j-1],y=q[j];
    C colour=coat;
    if(id==51&&!rear&&i>=3&&i<=7)colour=i%2?ivory:0x292e35;
    if(id==86&&!rear&&i>=4&&i<=7)colour=i==4||i==7?ink:ochre;
    if(id==4||id==90){
     float band=std::cos(i*.88f-j*.81f)+.76f*std::sin(j*.4f+i*.59f);
     if(band>.15f)colour=id==4?0x81694c:0x435246;
     if(id==4&&band<-.56f)colour=0x455142;
    }
    if(i>=11&&!rear)colour=tip;
    if(j==5)colour=light(colour,.88f);
    quad(p(a,x),p(b,x),p(b,y),p(a,y),light(colour,.934f+.04f*j+.03f*std::cos(i*16.f+j)));
    if(!rear&&(j==5||j==3))
     quad(p(a,x,.004f),p(b,x,.004f),p(b,x+.007f,.004f),p(a,x+.007f,.004f),light(colour,.42f));
    if(i%3==0&&!rear)
     quad(p(b,x,.005f),p(b,y,.005f),p(b-.002f,y,.005f),p(b-.002f,x,.005f),light(colour,.61f));
   }
   V lower{0,rear?-.041f:-.084f,0};
   quad(p(a,0),p(b,0),pos(b,.33f)+lower,pos(a,.33f)+lower,light(belly,.77f));
   quad(pos(a,.33f)+lower,pos(b,.33f)+lower,p(b,1),p(a,1),light(belly,.61f));
   if(i==12){
    V keel=pos(b,.33f)+lower;
    for(int k=0;k<5;k++)face({p(b,q[k]),p(b,q[k+1]),keel},light(coat,.72f));
   }
   line(p(a,0),p(b,0),rear?.013f:.022f,light(coat,.8f));
  }
  if(rear)return;
  if(id==15||id==21)for(float x:{.46f,.71f})for(int j=0;j<4;j++){
   float u=q[j],v=q[j+1];
   quad(p(x,u),p(x,v),p(x,v,.114f),p(x,u,.114f),light(coat,.79f));
   line(p(x,u,.114f),p(x,v,.114f),.009f,coat);
  }
  if(s<0||id==90||east){
   float v=id==21?.546f:id==4?.619f:.687f;
   float r=id==1?.298f:id==21?.338f:id==4?.385f:prop?.405f:.467f;
   emblem([&](float x,float y,float layer){
    float a=v+x*s/spec.span;
    float u=((id==4?.49f:.405f)*(spec.root+v*(spec.tip-spec.root))+(v-a)*spec.sweep-y)/(spec.root+a*(spec.tip-spec.root));
    return p(a,u,.036f+layer);
   },r);
  }
  // Inboard walkway stripe, fastened service covers and filler caps.
  if(id==86&&s>0){
   code([&](float x,float y){
    float a=.797f+x/spec.span;
    return p(a,.49f-y/(spec.root+a*(spec.tip-spec.root)),.018f);
   },"USAF",.088f,navy);
  }
  if(id!=1){
   float w=prop?.139f:id==4?.302f:id==21?.249f:.184f;
   for(int i=1;i<5;i++){
    float a=q[i],b=q[i+1];
    quad(p(w,a,.009f),p(w,b,.009f),p(w+.039f,b,.009f),p(w+.039f,a,.009f),id==4?0x393b31:0x414443);
    quad(p(w+.039f,a,.009f),p(w+.039f,b,.009f),p(w+.042f,b,.009f),p(w+.042f,a,.009f),id==90?ivory:ochre);
   }
  }
  for(float x:{.235f,.848f}){
   if(x==.235f&&id==4)continue;
   float u=x>.8f?.496f:.338f;
   V cap=p(x,u,.012f);
   rod(cap,cap+V{0,.009f,0},x>.8f?.043f:.084f,light(coat,.47f),9);
   rod(cap+V{0,.009f,0},cap+V{0,.014f,0},x>.8f?.033f:.069f,x>.8f?coat:id==1?0x97461d:0x8f362c,9);
   line(cap+V{0,.016f,-.025f},cap+V{0,.016f,.025f},.006f,steel);
  }
  if(prop)for(int k=0;k<(id==51?3:2);k++){
   V port=pos(.28f+k*(id==51?.043f:.135f),0);
   rod(port,port+V{0,0,id==51?-.087f:-.392f},.032f,ink,7);
   rod(port+V{0,0,.03f},port+V{0,0,-.047f},.049f,0x3d4041,8);
  }
  V lamp=pos(.992f,.199f);
  rod(lamp,lamp+V{s*.039f,0,0},.036f,s<0?0xe63b23:0x248c67,7);
  if(id==86||id==15||id==4||id==21){
   V fix=pos(id==4?.382f:.55f,.453f),t=fix-V{0,.34f,0};
   box(fix-V{0,.18f,0},.088f,.36f,.691f,steel);
   if(id==4||id==21){
    float l=id==4?1.535f:1.102f;
    rod(t+V{0,0,-l},t+V{0,0,l},.081f,ivory,10);
    rod(t+V{0,0,-l},t+V{0,0,-l-.209f},.082f,0x455149,10,.011f);
    for(float z:{-.81f*l,.76f*l})for(int n=0;n<4;n++){
     float theta=pi*(n+.5f)*.5f;
     V p=t+V{0,0,z},r{.231f*std::cos(theta),.231f*std::sin(theta),0};
     face({p-V{0,0,.189f},p+r+V{0,0,.117f},p+V{0,0,.138f}},ivory);
    }
   }else{
    for(int k=0;k<9;k++){
     auto rad=[](float x){return .227f*std::sqrt(std::max(.002f,1-x*x));};
     float a=-1+2*k/9.f,b=-1+2*(k+1)/9.f;
     rod(t+V{0,0,a*1.23f},t+V{0,0,b*1.23f},rad(a),k==2?tip:coat,10,rad(b),false);
    }
   }
  }
 }
 void fin(){
  float end=rings.back().z;
  float h=id==1?1.54f:id==4?3.17f:id==21?2.86f:id==86?2.59f:id==15?2.21f:2.164f;
  float r=id==1?1.92f:prop?1.884f:id==4?4.526f:3.39f;
  float z=end+(id==21?.83f:id==4?.291f:id==15?.673f:.11f);
  float y=axis(end);
  auto finpoint=[&](float u,float v,float s){
   float span=r*(1-.637f*v);
   float x=.061f*(1-.69f*v);
   float sweep=id==1?.094f:id==51?.134f:.393f;
   return V{x*s,y+v*h,z-.004f+v*sweep-(1-u)*span};
  };
  for(float s:{-1.f,1.f}){
   for(int j=1;j<=8;j++){
    float a=(j-1)/8.f,b=j/8.f;
    for(int i=0;i<2;i++){
     float l=i?.66f:0,u=i?1.f:.66f;
     C c=j==8?tip:i==1?light(coat,.812f):coat;
     if(id==51&&j>2)c=red;
     if(id==86&&j==6)c=ochre;
     quad(finpoint(l,a,s),finpoint(l,b,s),finpoint(u,b,s),finpoint(u,a,s),c);
    }
    line(finpoint(.66f,a,s),finpoint(.66f,b,s),.007f,0x464d52);
    if(s>0)quad(finpoint(0,a,-1),finpoint(0,b,-1),finpoint(0,b,1),finpoint(0,a,1),light(coat,.85f));
   }
   auto decal=[&](float x,float v,float layer){
    V c=finpoint(.432f,.681f,s);
    return V{c.x+s*(.018f+layer),c.y+v,c.z+s*x+(v/h)*r*.5f};
   };
   if(east)emblem(decal,.32f);
   else code([&](float x,float v){return decal(x,v,.006f);},
    id==1?"6062":id==51?"17":id==90?"036":id==86?"305": "414",id==1?.041f:.066f,id==51||id==4?ivory:ink);
  }
  quad(finpoint(0,1,-1),finpoint(0,1,1),finpoint(1,1,1),finpoint(1,1,-1),tip);
  quad(finpoint(1,0,-1),finpoint(1,0,1),finpoint(1,1,1),finpoint(1,1,-1),light(coat,.61f));
 }

 void wheel(V hub,float r,float w){
  // Rounded tyre shoulders around a dished wheel and a recessed centre hub.
  constexpr float edge[]={-.5f,-.457f,-.33f,.33f,.457f,.5f};
  constexpr float rad[]={.771f,.928f,1,1,.928f,.771f};
  V x{w,0,0};
  for(int i=0;i<5;i++)rod(hub+x*edge[i],hub+x*edge[i+1],r*rad[i],i==2?0x242829:rubber,16,r*rad[i+1],false);
  for(float s:{-1.f,1.f}){
   rod(hub+x*(s*.49f),hub+x*(s*.506f),r*.784f,rubber,16);
   rod(hub+x*(s*.506f),hub+x*(s*.529f),r*.61f,steel,14);
   rod(hub+x*(s*.53f),hub+x*(s*.547f),r*.507f,east?0x4a614e:0x4c5254,14);
   rod(hub+x*(s*.548f),hub+x*(s*.608f),r*.224f,silver,10);
   for(int i=0;i<6;i++){
    float t=i*pi/3;
    V p=hub+x*(s*.551f)+V{0,.358f*r*std::sin(t),.358f*r*std::cos(t)};
    rod(p,p+x*(s*.018f),r*.057f,light(steel,1.3f),5);
   }
  }
 }
 void undercarriage(){
  for(float s:{-1.f,1.f}){
   float r=prop?.358f:id==4?.402f:id==1?.278f:.347f;
   float track=id==51?1.782f:id==90?1.657f:id==4?2.72f:id==21?1.34f:id==1?1.07f:1.758f;
   float z=prop?-.846f:id==4?.566f:.626f;
   V hub{track*s,r,z},root{track*s*(id==90?1.21f:.784f),axis(z)+wing.y,z+(prop?.879f:.112f)};
   V axle=hub-V{.167f*s,0,0};
   wheel(hub,r,.213f);
   rod(axle,hub,.052f,steel,9);
   rod(root,axle,.047f,silver,9);
   rod(root,blend(root,axle,.506f),.079f,0x7d8687,9);
   rod(blend(root,axle,.676f),root+V{-s*.427f,.02f,.16f},.032f,steel,8);
   V edge{0,0,.312f};
   V dist={-.086f*s,0,0};
   V p=root+dist,q=blend(root,axle,.829f)+dist;
   quad(p-edge*.35f,p+edge,q+edge*.68f,q-edge*.27f,light(belly,1.1f));
   line(q+edge*.68f,q-edge*.29f,.014f,steel);
  }
  float z=prop?rings.back().z-.799f:rings.front().z+(id==4?4.77f:id==1?2.038f:2.23f);
  float r=prop?.158f:id==4?.279f:.219f;
  V hub{0,r,z},root{0,axis(z)-at(z).h*.685f,z+(prop?-.21f:.095f)};
  if(id==4){wheel(hub-V{.103f,0,0},r,.162f);wheel(hub+V{.103f,0,0},r,.162f);}
  else wheel(hub,r,prop?.095f:.154f);
  V fork=hub+V{0,r*1.041f,-.089f};
  rod(root,fork,.06f,steel,8);
  for(float s:{-1.f,1.f}){
   V end=hub+V{(id==4?.218f:.108f)*s,0,0};
   rod(fork,end,.027f,steel);
   if(!prop)box(root+V{.17f*s,-.19f,.054f},.035f,.549f,.405f,belly);
  }
 }
 void nozzle(V p,float r,float length){
  // Ribbed hot end with overlapping petals and a recessed flame holder.
  V z{0,0,1},exit=p+z*length;
  rod(p,exit,r,0x56524f,20,r*.944f,false);
  rod(p+z*(length*.323f),p+z*(length*.414f),r*1.01f,0x7e7e78,20,r*.998f,false);
  rod(exit,exit+z*.006f,r*.944f,steel,20);
  rod(exit+z*.006f,exit+z*.011f,r*.867f,ink,20);
  rod(exit+z*.011f,exit+z*.014f,r*.654f,0x2a2726,20);
  for(int i=0;i<20;i++){
   float a=2*pi*i/20;V u{std::cos(a),std::sin(a),0};
   line(p+u*(r*.984f)+z*(length*.446f),exit+u*(r*.954f),.011f,i%2?0x353538:0x514f50);
   if(i%2==0)line(exit+u*(r*.231f)+z*.014f,exit+u*(r*.612f)+z*.014f,.009f,0x4c4034);
  }
 }
 void nose(){
  float front=rings.front().z,aft=rings.back().z;
  V centre{0,axis(front),front},tailpipe{0,axis(aft),aft};
  V z{0,0,1};
  if(prop||id==1){
   for(int j=0;j<24;j++)
    face({V{0,axis(aft)+rings.back().y,aft},circumference(rings.back(),j),circumference(rings.back(),j+1)},id==1?0x84452e:light(coat,.64f));
  }
  if(prop){
   float r=id==51?.362f:.33f;
   if(id==90)rod(centre,centre-z*.033f,.6f,ink,24);
   rod(centre,centre-z*.255f,r,tip,20,r*.824f);
   rod(centre-z*.254f,centre-z*.469f,r*.824f,tip,20,r*.473f);
   rod(centre-z*.469f,centre-z*.543f,r*.473f,tip,20,.026f);
   int count=id==51?4:3;
   for(int i=0;i<count;i++){
    float t=2*pi*i/count+.281f;
    V n{std::sin(t),std::cos(t),slope*std::cos(t)},d{n.y,-n.x,-.31f};
    V c=centre-z*.122f;
    float span=id==51?1.692f:1.615f;
    for(int k=0;k<4;k++){
     constexpr float stations[]={.149f,.341f,.715f,.918f,1.f};
     constexpr float width[]={.033f,.084f,.118f,.079f,.024f};
     V a=c+n*(span*stations[k]),b=c+n*(span*stations[k+1]);
     V l=d*width[k],h=d*width[k+1];
     quad(a-l,a+l,b+h,b-h,k==3?ochre:0x24272b);
     quad(a+l,a+l+z*.023f,b+h+z*.023f,b+h,0x434949);
    }
   }
   for(float s:{-1.f,1.f}){
    for(int i=0;i<6;i++){
     V p=flank(s,front+(id==51?.744f:1.25f)+.122f*i,.09f);
     rod(p,p+V{.086f*s,-.02f,.092f},.05f,0x4f4139,8);
    }
   }
   if(id==51){
    // Ventral radiator scoop and its shaded cooling exit.
    V p{0,axis(1.92f)-.37f,1.92f},b{0,axis(.317f)-.58f,.317f};
    rod(p,b,.229f,belly,12,.314f);
    rod(b,b-z*.01f,.276f,ink,12);
   }
   V mast{0,axis(1.567f)+.445f,1.567f};
   rod(mast,mast+V{0,.469f,0},.027f,0x343933,7,.014f);
   line(mast+V{0,.453f,0},{0,axis(aft)+2.143f,aft+(id==51?-.299f:-.103f)},.005f,0x4e524d);
  }else if(id==1){
   rod(centre,centre-z*.252f,.033f,steel,7,.012f);
   for(float s:{-1.f,1.f})for(float t:{-1.f,1.f}){
    V p=tailpipe+V{.109f*s,.112f*t,0};
    rod(p,p+z*.162f,.079f,0x4a4440,9,.109f);
    rod(p+z*.162f,p+z*.164f,.089f,ink,9);
   }
  }else if(id==4){
   for(float s:{-1.f,1.f}){
    V in{s*1.042f,1.798f,-4.48f},rear{s*.76f,1.687f,4.43f};
    // Raked rectangular splitter feeding the rounded engine nacelle.
    auto intake=[&](int i,int station,float scale=1.f){
     float a=2*pi*i/16,v=std::sin(a),u=std::cos(a);
     float t[]={0,.023f,.224f,.612f,.83f,1};
     float r[]={.584f,.562f,.683f,.641f,.592f,.514f};
     float shape[]={.392f,.392f,.571f,.869f,1,1};
     auto edge=[&](float v){return std::abs(v)<.0001f?0:std::copysign(std::pow(std::abs(v),shape[station]),v);};
     float k=t[station],w=edge(u)*r[station]*scale,h=edge(v)*r[station]*scale;
     return blend(in,rear,k)+V{w*(.759f+.241f*k),h*(1.191f-.191f*k),h*.45f*(1-k)};
    };
    for(int i=0;i<16;i++){
     V a=intake(i,0,.916f),b=intake(i+1,0,.916f);
     quad(a,b,intake(i+1,0),intake(i,0),0x9c956e);
     quad(a,b,intake(i+1,1,.917f),intake(i,1,.917f),0x252d2a);
     face({intake(i,1,.917f),intake(i+1,1,.917f),blend(in,rear,.023f)},ink);
     float top=std::sin((i+.5f)*pi/8);
     for(int j=0;j<5;j++){
      C c=top<-.51f?belly:j==1||j==3?0x475641:j==2&&top>0?0x806d51:coat;
      quad(intake(i,j),intake(i+1,j),intake(i+1,j+1),intake(i,j+1),light(c,.81f+.24f*top));
     }
    }
    V a=in+V{-.27f*s,-.65f,-.726f};
    quad(a,a+V{0,1.33f,.511f},in+V{-.231f*s,.642f,.72f},in+V{-.232f*s,-.558f,.72f},0x586450);
    line(a,a+V{0,1.33f,.511f},.019f,steel);
    nozzle(rear,.529f,.419f);
   }
   rod(centre+V{0,.07f,0},centre+V{0,.074f,-.65f},.021f,steel,6,.009f);
  }else{
   float r=rings[0].w;
   rod(centre,centre-z*.028f,r,steel,24);
   rod(centre-z*.029f,centre-z*.035f,r*.877f,ink,24);
   if(id==21){
    rod(centre-z*.036f,centre-z*.971f,r*.646f,tip,20,.009f);
    rod(centre+V{.116f,.497f,.454f},centre+V{.079f,.579f,-1.82f},.026f,steel,8,.008f);
   }else{
    box(centre-z*.052f,.041f,1.645f*r,.052f,light(silver,.82f));
    if(id==15)for(float s:{-1.f,1.f})rod(centre+V{s*.34f,-.461f,.847f},centre+V{s*.34f,-.46f,-.232f},.042f,steel);
   }
   float t=rings.back().w;
   nozzle(tailpipe,t,id==15?.154f:.249f);
   if(id==86)for(float s:{-1.f,1.f})for(int i=0;i<3;i++){
    float v=i*.125f-.101f,k=front+.259f+i*.071f;
    V a=flank(s,k,v,.013f),b=flank(s,k+.197f,v,.013f);
    rod(a,b,.029f,0x30383f,8,.016f);
   }
   if(id==21){
    // Long dorsal fairing between canopy and fin.
    V prev{0,2.43f,-2.76f};
    for(float z:{-1.22f,.78f,2.1f,3.95f}){
     V p{0,axis(z)+at(z).h-.074f,z};
     rod(prev,p,.234f,light(coat,.901f),12,.234f,false);prev=p;
    }
   }
  }
 }
 void assemble(){
  design();body();hood();fin();nose();undercarriage();
  for(float s:{-1.f,1.f}){surfaces(s,false);surfaces(s,true);}
 }
};
#include "heritage.h"
} // namespace workshop

inline void build(std::vector<vc::Face>& out,int aircraftID){
 if(workshop::extra(aircraftID)){workshop::Heritage{out,aircraftID}.assemble();return;}
 workshop::Model m{out,aircraftID};m.assemble();
}
inline void hatch(std::vector<vc::Face>& out){
 workshop::Model m{out,1};m.door();
}
} // namespace showplanes
