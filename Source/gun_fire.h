// Flight Deck. Gun flash, muzzle gas and spent cases. GPL-2.0-or-later.
// The event ring belongs to the flight simulation. Rendering never consumes
// it, advances a timer, generates an input, or adds a second bullet.
#pragma once
#include "native_air_fx.h"

namespace gunfx {
struct Port {vc::Point muzzle{},exit{};float bore=0;bool eject=false;vc::Point direction{0,0,1};};
struct Rig {std::array<Port,8> ports{};int count=0;};
namespace fx=nativeair::detail;
namespace burn {
using namespace nativeair::detail;
constexpr float caseLife=1.23f, ejectDelay=.016f, gasLife=.60f;
inline float coast(float age,float relaxation){
    return relaxation*(1-std::exp(-age/relaxation));
}
inline V gas(const Volley& shot,V origin,V axis,float t,float scale,unsigned seed,int lobe){
    // First the gas races ahead of the gun. It briefly shares the
    // aircraft's velocity, then sheds it and stays in the slipstream.
    const float delay=.018f+.006f*lobe;
    const float carry=std::min(t,delay)+coast(std::max(0.f,t-delay),.022f+.006f*lobe);
    const float kick=(.18f+(2.16f-.54f*lobe)*(1-std::exp(-61*t)))*(.85f+.30f*noise(seed));
    const V spread=shot.frame.turn({noise(seed+1)-.5f,noise(seed+2)-.45f,noise(seed+3)-.5f});
    const V wind={4.7f,1.15f,-1.9f};
    return origin+axis*(scale*kick)+shot.velocity*carry+spread*(scale*t*3.7f)+wind*(t-carry);
}
inline V casePosition(const Volley& shot,V port,float age,float scale,unsigned seed){
    // A downward kick in the aircraft frame, followed by drag and gravity
    // in world axes even if the pilot rolls or looks away after firing.
    float t=std::max(0.f,age-ejectDelay);
    float damp=coast(t,.36f+.19f*noise(seed+1));
    V impulse=shot.frame.turn({(noise(seed+2)-.5f)*3.1f,-3.3f-noise(seed+3)*2.3f,-1-noise(seed+4)});
    return port+shot.velocity*(std::min(age,ejectDelay)+damp)+impulse*(scale*damp)
        +V{4.7f*(t-damp),-4.905f*t*t*scale,-1.9f*(t-damp)};
}
inline void attach(Faces& dst,size_t start,uint16_t source,float weight){
    if(!source||weight<=0)return;
    for(size_t i=start;i<dst.size();++i){
        auto& f=dst[i];f.wakeSource=source;
        f.wakeFront=f.wakeBack=uint8_t(saturate(weight)*255+.5f);
    }
}
struct Pass {
    Draw& draw;
    const Frame& current;
    bool seat;
    V project(V p)const{
        if(!seat)return draw.project(p);
        V d=p-current.at;
        return {dot(d,current.right),dot(d,current.up),dot(d,current.forward)};
    }
    void flash(Faces& f,V root,V direction,float size,float age,unsigned seed,uint16_t source,bool near)const{
        const float life=.039f+.022f*noise(seed+13);
        if(age>=life)return;
        const float a=age/life,k=1-a*a;
        float len=size*(.71f+noise(seed+4)*.69f)*(.92f+.39f*std::sin(a*4.7f));
        const V p=project(root),q=project(root+direction*len);
        const float r=size*(.17f+.068f*noise(seed+14));
        size_t first=f.size();
        puff(f,mix(p,q,.24f),r*1.87f,0xff7117,154*k);
        if(near){
            V n=cross(p,q);
            if(dot(n,n)<1e-8f)n=cross(q-p,std::abs(unit(q-p).x)<.8f?V{1,0,0}:V{0,1,0});
            n=unit(n)*(r*1.29f);
            auto tip=[](V v,float u,float w){v.u=u*320;v.v=w*200;return v;};
            unsigned phase=unsigned(255*noise(seed+unsigned(age*128)));
            f.push_back({{tip(p-n,-1,0),tip(p+n,1,0),tip(q+n,1,1),tip(q-n,-1,1)},phase<<16,42,int(254*k)});
        }else streak(f,q,p,r*.68f,0xffc64e,218*k);
        puff(f,mix(p,q,.096f),r*.83f,0xfff5be,249*k);
        attach(f,first,source,1);
    }
    // A short tapered brass tube with a lip and an open end up close.
    // The two broad sides carry moving highlights even at a few pixels.
    void brass(Faces& f,V at,float t,unsigned seed,float scale,float gauge,bool close)const{
        V p=project(at);
        float range=length3(p);
        float alpha=254*saturate((caseLife-t)*4.3f)*saturate((112.f-range/scale)*.027f);
        if(alpha<2||range<.1f)return;
        float phase=6.2832f*noise(seed)+(21+22*noise(seed+1))*t;
        V axis=unit({std::cos(phase),std::sin(phase),std::sin(phase*.73f+seed%23)});
        V v=project(at+axis)-p;
        V a=unit(cross(v,std::abs(v.y)<.93f?V{0,1,0}:V{1,0,0})),b=cross(v,a);
        const float half=scale*(.073f+.021f*gauge),r=half*.222f;
        V base=p-v*half,top=p+v*half;
        if(!close||range>scale*30){
            // One flat and a glint at distance. Keep a visible end-on profile.
            V width=unit(cross(p,v))*(r*1.54f);
            f.push_back({{base-width,top-width*.8f,top+width*.8f,base+width},std::cos(phase*2)>0?0xffdc77u:0xb67c31u,0,int(alpha)});
            if(range<scale*64)puff(f,base,r*1.65f,0xffed9c,alpha*.81f);
            return;
        }
        V d[]={a*r,b*r,a*(-r),b*(-r)};
        C colour[]={0x824720,0xffd674,0xb87723,0xffefa8};
        for(int j=0;j<4;j++){
            const V u=d[j],w=d[(j+1)%4];
            f.push_back({{base+u,base+w,top+w*.76f,top+u*.76f},colour[j],0,int(alpha)});
        }
        f.push_back({{top+d[0]*.76f,top+d[1]*.76f,top+d[2]*.76f,top+d[3]*.76f},0x4e321e,0,int(alpha)});
        f.push_back({{base+d[0],base+d[1],base+d[2],base+d[3]},0xffdc80,0,int(alpha)});
    }
};
} // namespace burn

inline void emit(fx::Draw& draw,const Rig& rig,const fx::Volley& shot,const fx::Frame& current,
                 unsigned tick,float scale,bool seat,uint16_t source,unsigned side,bool tracers=false){
    using namespace nativeair::detail;
    if(!shot.active||!rig.count)return;
    const float age=seconds(tick-shot.tick);
    if(age>=burn::caseLife||scale<=0)return;
    auto& dst=seat?draw.out.seatVapour:draw.out.faces;
    const burn::Pass pass{draw,current,seat};
    const float range=seat?0.f:length3(draw.project(shot.frame.at))/scale;
    bool close=range<54.f;
    const bool smoke=age<burn::gasLife&&(range<150.f||age<.24f);
    const bool cases=age>=burn::ejectDelay&&range<145.f;
    if(!smoke&&!cases&&!tracers)return;
    for(int i=0;i<rig.count;i++){
        const auto& gun=rig.ports[i];
        const unsigned seed=shot.number*743+side*1777u+i*89u;
        const float gauge=std::clamp(std::sqrt(gun.bore/12.7f),.73f,1.77f);
        V axis=shot.frame.turn(gun.direction),origin=shot.frame.point(gun.muzzle*scale);
        if(smoke){
            const float fade=1-age/burn::gasLife;
            const int lobes=close?3:1;
            const size_t start=dst.size();
            for(int l=0;l<lobes;l++){
                V pos=burn::gas(shot,origin,axis,age,scale*gauge,seed+l*45,l);
                float radius=scale*gauge*(.098f+.54f*(1-std::exp(-20*age))+age*1.32f)*(.85f+.31f*noise(seed+l+8));
                float alpha=(close?111.f:148.f)*fade*fade*(.36f+.64f*saturate(age*38))*(l? .67f:1.f);
                puff(dst,pass.project(pos),radius,l==0?0xbeb6a9:l==1?0xe2dccc:0x928d86,alpha);
            }
            burn::attach(dst,start,source,saturate(1-age*15));
            pass.flash(dst,current.point(gun.muzzle*scale),current.turn(gun.direction),
                       1.36f*gauge*scale,age,seed,source,close);
        }
        if(cases&&gun.eject){
            V pos=burn::casePosition(shot,shot.frame.point(gun.exit*scale),age,scale,seed);
            pass.brass(dst,pos,age,seed,scale,gauge,close);
        }
        if(tracers&&age<.23f){
            V tip=origin+shot.velocity*age+axis*(speed*(age+.006f));
            V front=pass.project(tip),rear=pass.project(tip-axis*std::min(12.f,age*speed+3.f));
            float alpha=std::min(1.f,(.23f-age)*11);
            streak(dst,rear,front,.042f*scale*gauge,0xff8122,119*alpha);
            streak(dst,rear,front,.018f*scale*gauge,0xfff5ae,250*alpha);
        }
    }
}

} // namespace gunfx
