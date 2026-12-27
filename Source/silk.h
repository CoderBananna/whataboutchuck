// Flight Deck parachute view, GPL-2.0-or-later.
// Local eye coordinates in metres. Deployment and time come from the host.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace silk {
namespace detail {
using P=vc::Point;
using C=uint32_t;
constexpr C cloth=0x74785a,crease=0x535940,web=0xb1a179,edge=0x665c42,
            hide=0x604332,boot=0x392f27,steel=0xc1c2b5,shadow=0x383b36;
inline P add(P a,P b,float k=1){return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k};}
inline P diff(P a,P b){return add(a,b,-1);}
inline P mix(P a,P b,float t){return add(a,diff(b,a),t);}
inline P cross(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline P unit(P a){return add({},a,1/std::sqrt(std::max(1e-10f,a.x*a.x+a.y*a.y+a.z*a.z)));}
inline C tint(C c,float light){
    auto ch=[&](int n){return unsigned(std::clamp(light*((c>>n)&255),0.f,255.f))<<n;};
    return ch(16)|ch(8)|ch(0);
}
struct Section {P p;float width,depth;C paint;};
struct Model {
    std::vector<vc::Face>& out;
    float t,load;
    void quad(P a,P b,P c,P d,C paint){out.push_back({{a,b,c,d},paint});}
    void seam(P a,P b,C paint){out.push_back({{a,b},paint});}
    void box(P p,float w,float h,float d,C paint){
        auto v=[&](int x,int y,int z){return P{p.x+x*w,p.y+y*h,p.z+z*d};};
        auto a=v(-1,-1,-1),b=v(1,-1,-1),c=v(1,-1,1),e=v(-1,-1,1);
        auto f=v(-1,1,-1),g=v(1,1,-1),i=v(1,1,1),j=v(-1,1,1);
        quad(f,g,i,j,tint(paint,1.18f));quad(a,b,c,e,tint(paint,.58f));
        quad(a,b,g,f,tint(paint,.81f));quad(e,c,i,j,paint);
        quad(a,e,j,f,tint(paint,.91f));quad(b,c,i,g,tint(paint,.72f));
    }
    // Joined, elliptical sections leave no daylight at the knees or wrists.
    // The colour belongs to the section's incoming band.
    void loft(std::initializer_list<Section> sections,P axis,int n=8){
        constexpr float cs[]={1,.707107f,0,-.707107f,-1,-.707107f,0,.707107f};
        constexpr float sn[]={0,.707107f,1,.707107f,0,-.707107f,-1,-.707107f};
        P normal=unit(axis);
        P deep=unit(cross(normal,std::abs(normal.x)>.88f?P{0,0,1}:P{1,0,0}));
        P wide=cross(deep,normal);
        std::array<P,8> old{},rim;
        float light[8];
        for(int i=0;i<n;++i){
            int j=i*(8/n),k=(i+1)*(8/n)%8;
            P q=add(add({},wide,(cs[j]+cs[k])*.5f),deep,(sn[j]+sn[k])*.5f);
            light[i]=.92f+.25f*q.y-.09f*q.x+.09f*q.z;
        }
        for(const auto& r:sections){
            for(int i=0;i<n;++i){
                int j=i*(8/n);
                rim[i]=add(add(r.p,wide,cs[j]*r.width),deep,sn[j]*r.depth);
            }
            bool first=&r==sections.begin();
            if(!first)for(int i=0;i<n;++i){
                int j=(i+1)%n;
                quad(old[i],old[j],rim[j],rim[i],tint(r.paint,light[i]));
            }
            if(first||&r+1==sections.end()){
                vc::Face cap;
                cap.rgb=tint(r.paint,first?1.05f:.74f);
                cap.points.assign(rim.begin(),rim.begin()+n);out.push_back(std::move(cap));
            }
            old=rim;
        }
    }
    void tube(P a,P b,float ra,float rb,C paint,int n=8){
        loft({{a,ra,ra,paint},{b,rb,rb,paint}},diff(b,a),n);
    }
    void tape(P a,P b,float half,C paint){
        P x{1,0,0};
        quad(add(a,x,-half),add(a,x,half),add(b,x,half),add(b,x,-half),paint);
        for(float k:{-.87f,.87f})seam(add(a,x,k*half),add(b,x,k*half),tint(paint,.64f));
    }
    void clasp(P p,float w){
        box(p,w,.022f,.008f,steel);
        box({p.x,p.y,p.z+.009f},w-.005f,.016f,.004f,edge);
        box({p.x,p.y+.003f,p.z+.014f},w-.003f,.004f,.003f,0xa9a997);
    }
    // The suspended pilot leans back in the straps. Keep the shoulders
    // behind the eye so the chest doesn't occlude the knees and boots.
    static float recline(float y){return std::clamp(.181f+.204f*y,.02f,.148f);}
    void lean(size_t first){
        for(size_t i=first;i<out.size();++i)for(auto& p:out[i].points)p.z-=recline(p.y);
    }
    void chest(){
        const size_t first=out.size();
        loft({{{0,-.131f,-.104f},.121f,.076f,crease},
              {{0,-.194f,-.081f},.217f,.121f,cloth},
              {{0,-.311f,-.053f},.197f,.144f,0x858365},
              {{0,-.48f,-.045f},.163f,.123f,cloth},
              {{0,-.575f,-.05f},.164f,.13f,crease},
              {{0,-.685f,-.049f},.196f,.139f,cloth},
              {{0,-.77f,-.038f},.157f,.094f,crease}}, {0,-1,0});
        // Waist web, central quick-release fitting and a stitched fly.
        loft({{{0,-.52f,-.048f},.172f,.142f,edge},
              {{0,-.584f,-.048f},.183f,.143f,web}}, {0,-1,0});
        tape({0,-.195f,.044f},{0,-.32f,.096f},.011f,0x464737);
        tape({0,-.32f,.096f},{0,-.523f,.086f},.011f,0x565941);
        seam({0,-.206f,.056f},{0,-.323f,.097f},0xbab28a);
        box({0,-.331f,.099f},.014f,.021f,.006f,0xb1a37a);
        tube({0,-.551f,.084f},{0,-.551f,.133f},.066f,.06f,shadow);
        tube({0,-.551f,.134f},{0,-.551f,.146f},.051f,.049f,steel);
        tube({0,-.551f,.146f},{0,-.551f,.15f},.038f,.038f,0x984b34);
        box({0,-.551f,.155f},.031f,.007f,.005f,0xd4c49c);
        lean(first);
    }
    void thigh(float s){
        float wave=std::sin(t*1.78f+s*1.29f);
        float lean=.023f*std::sin(.94f*t);
        P hip{s*.107f,-.685f,-.031f};
        P knee{s*(.182f+.012f*wave)+lean,-1.023f+.022f*wave,
               .158f+.11f*load+.033f*wave};
        P ankle{s*(.14f+.032f*wave)+lean,-1.391f+.015f*wave,
                knee.z+.184f+.066f*std::sin(1.78f*t+s*1.29f-.57f)};
        auto along=[&](float f){return mix(hip,knee,f);};
        loft({{hip,.111f,.114f,crease},{along(.2f),.108f,.116f,cloth},
              {along(.24f),.111f,.119f,edge},{along(.37f),.109f,.117f,web},
              {along(.39f),.103f,.108f,edge},{along(.87f),.082f,.09f,0x7d8060},
              {knee,.079f,.08f,crease},{along(1.1f),.067f,.07f,cloth}},diff(knee,hip));
        // Large map pocket on the upper surface of the flying suit.
        P up=unit(cross({1,0,0},diff(hip,knee)));
        auto patch=[&](float a,float b,float x,float depth,C paint){
            P l=add(along(a),up,depth),r=add(along(b),up,depth-.016f*(b-a));
            quad(add(l,{x,0,0},-1),add(l,{x,0,0}),add(r,{x,0,0}),add(r,{x,0,0},-1),paint);
        };
        patch(.435f,.844f,.052f,.108f,0x656b50);
        patch(.44f,.533f,.054f,.111f,0x929171);
        auto leg=[&](float f){return mix(knee,ankle,f);};
        loft({{leg(-.093f),.069f,.062f,cloth},{leg(.06f),.08f,.082f,0x777a5b},
              {leg(.16f),.068f,.065f,crease},{leg(.36f),.074f,.069f,cloth},
              {leg(.69f),.063f,.06f,0x62674d},{leg(.76f),.069f,.062f,crease},
              {leg(.81f),.056f,.054f,cloth}},diff(ankle,knee));
        loft({{leg(.705f),.068f,.067f,hide},{leg(.76f),.069f,.068f,0x70513d},
              {ankle,.055f,.062f,boot}},diff(ankle,knee));
        auto shoe=[&](float z,float y){return add(ankle,{s*z*.14f,y,z});};
        loft({{shoe(-.057f,-.023f),.046f,.061f,boot},
              {shoe(.042f,-.023f),.058f,.064f,0x46392f},
              {shoe(.108f,-.041f),.055f,.043f,hide},
              {shoe(.184f,-.05f),.055f,.038f,0x4e3b2f},
              {shoe(.215f,-.058f),.039f,.027f,boot}}, {s*.14f,0,1});
        for(int i=0;i<4;++i){
            float z=.044f+i*.016f;
            P a=shoe(z,.047f-i*.009f),b=shoe(z+.014f,.039f-i*.009f);
            for(float w:{-.026f,.026f})seam(add(a,{w,0,0}),add(b,{-w,0,0}),0x221f19);
        }
    }
    P riser(float s,float front) const{
        return {s*(.39f+.025f*load)+.034f*std::sin(t*.86f),.805f+.085f*load,
                front*.254f+.022f+.027f*std::sin(t*.79f)};
    }
    void arm(float s){
        float rock=.011f*std::sin(t*1.55f+s);
        P shoulder{s*.201f,-.211f,-.076f};
        P elbow{s*(.332f+rock),-.406f,.14f+rock};
        P grip{s*.209f,-.109f+rock+.019f*s,.299f+rock};
        P wrist=add(grip,{s*.037f,-.095f,.002f});
        P front{s*.168f,-.221f,.087f};
        const size_t first=out.size();
        tape({s*.152f,-.137f,-.114f},front,.029f,0xa59873);
        tape(front,{s*.126f,-.363f,.066f},.027f,web);
        tape({s*.126f,-.363f,.066f},{s*.125f,-.542f,.056f},.027f,0x9b8e6c);
        tape({s*.124f,-.557f,.06f},{s*.176f,-.733f,.085f},.03f,edge);
        clasp({s*.131f,-.349f,.068f},.037f);
        lean(first);
        // Forward and rear risers run independently to the four sets
        // of suspension lines. The leather glove curls around the front.
        tape({front.x,front.y,front.z-recline(front.y)},grip,.023f,0x9b906a);
        tape(grip,riser(s,1),.022f,web);
        tape({s*.204f,-.158f,-.217f},riser(s,-1),.023f,0x928969);
        for(float f:{-1.f,1.f}){
            auto p=riser(s,f);
            box(p,.033f,.022f,.009f,0xaaa898);
            box(add(p,{0,.003f,-.01f}),.026f,.009f,.004f,shadow);
        }
        shoulder.z-=.112f;
        auto upper=[&](float w){return mix(shoulder,elbow,w);};
        loft({{upper(-.14f),.071f,.07f,cloth},{upper(.08f),.089f,.088f,0x87886d},
              {upper(.62f),.068f,.076f,cloth},{upper(.73f),.072f,.075f,crease},
              {upper(1.13f),.058f,.06f,0x6c7054}},diff(elbow,shoulder));
        auto fore=[&](float w){return mix(elbow,wrist,w);};
        loft({{fore(-.072f),.06f,.062f,crease},{fore(.16f),.074f,.069f,cloth},
              {fore(.25f),.071f,.069f,crease},{fore(.32f),.079f,.073f,0x82876a},
              {fore(.76f),.058f,.059f,cloth},{fore(.83f),.06f,.061f,crease},
              {fore(.95f),.047f,.051f,0x504338},{fore(1.085f),.043f,.044f,hide}},
              diff(wrist,elbow));
        tube(add(wrist,{0,-.019f,0}),add(grip,{s*.026f,.045f,.011f}),.043f,.043f,hide);
        for(int i=0;i<4;++i){
            float y=.034f-.021f*i;
            auto a=add(grip,{s*.039f,y,.033f});
            auto b=add(grip,{-s*.031f,y,.021f});
            auto c=add(grip,{-s*.035f,y,-.013f});
            auto tip=add(grip,{-s*.006f,y-.002f,-.021f});
            tube(a,b,.015f,.013f,i==3?hide:0x795744);
            tube(add(b,{0,0,.007f}),c,.013f,.011f,0x6a4d3a);
            tube(add(c,{-s*.004f,0,0}),tip,.011f,.009f,i==3?0x523728:0x724936);
        }
        tube(add(grip,{s*.028f,-.052f,-.017f}),add(grip,{-s*.026f,.016f,-.033f}),
             .024f,.019f,0x805f47);
    }
    void silk(){
        // Two facets per gore. Pinch each seam, scallop the skirt between
        // lines, and keep a real opening at the crown for the sky to show.
        constexpr int count=48;
        static const auto circle=[](){
            std::array<P,count> c{};
            for(int i=0;i<count;i++){
                float a=i*(6.283185307f/count);
                c[i]={std::cos(a),0,std::sin(a)};
            }
            return c;
        }();
        constexpr float radial[]={.95f,.962f,1.f,.912f,.684f,.359f,.065f};
        constexpr float rise[]={0,.037f,.225f,.52f,.78f,.943f,1.f};
        float radius=.085f+3.52f*load,height=3.5f-1.03f*load;
        float bottom=4.13f+load*.98f;
        float dx=.181f*std::sin(.86f*t),dz=.141f*std::sin(.79f*t);
        std::array<P,count> below{},row;
        for(int j=0;j<7;++j){
            float f=rise[j];
            for(int i=0;i<count;++i){
                auto c=circle[i];
                float bulge=(i%2?.034f:-.015f)*load*(1-f);
                float r=radius*radial[j]*(1+bulge);
                float tilt=-.114f*(c.x*dx+c.z*dz)*radial[j];
                float y=bottom+height*f+tilt+((i%2)?.118f:0)*load*(1-f);
                row[i]={dx*(1+.44f*f)+r*c.x,y,dz*(1+.44f*f)+r*c.z};
            }
            for(int i=0;i<count;++i){
                int k=(i+1)%count;
                if(!j){
                    if(!(i&1)){
                        auto attach=riser(circle[i].x<0?-1:1,circle[i].z<0?-1:1);
                        seam(attach,row[i],0xb4a88e);
                    }
                    continue;
                }
                bool stripe=(i/2)%12<2;
                float bright=.96f+.065f*circle[i].x+.028f*circle[i].z+(i%2?.035f:-.045f);
                C paint=j==1?(stripe?0x9f4a2f:0xb2a586):stripe?0xdf7544:0xffefd0;
                quad(below[i],below[k],row[k],row[i],tint(paint,bright*(.89f+.023f*j)));
                if(!(i&1))seam(below[i],row[i],stripe?0x9b5134:0xb6a689);
                if(j==6)seam(row[i],row[k],0x978764);
            }
            below=row;
        }
        for(int j=0;j<count/2;j+=6)seam(row[j],row[j+count/2],0xb6a787);
    }
};
} // detail
inline void build(std::vector<vc::Face>& out,float open,float seconds){
    const float f=std::isfinite(open)?std::clamp(open,0.f,1.f):0.f;
    detail::Model pilot{out,std::isfinite(seconds)?seconds:0.f,f*f*(3.f-2.f*f)};
    pilot.chest();
    for(float s:{-1.f,1.f}){pilot.thigh(s);pilot.arm(s);}
    if(f>0)pilot.silk();
}
} // silk
