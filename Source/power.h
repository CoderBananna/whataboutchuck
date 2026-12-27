// Flight Deck. Engine effects sampled in simulation time. GPL-2.0-or-later.
#pragma once
#include "native_air_fx.h"
namespace powerfx {
using nativeair::detail::V;
using nativeair::detail::Draw;
using nativeair::detail::Wake;
using nativeair::detail::Frame;
enum Kind { Piston, Jet, Burner, Rocket };
struct Outlet {
    V centre; float radius; Kind kind; float side;
    V spacing; int stacks; float density;
};
struct Rig {
    std::array<Outlet,12> ports{};
    int count=0;
    // One port per nozzle or bank. The model may use true metres or its
    // own display scale. The same scale must be applied to mouth and radius.
    void add(V centre,float radius,Kind kind,float side=0,V spacing={},int stacks=1,float density=1){
        if(count<int(ports.size())&&radius>0)
            ports[count++]={centre,radius,kind,side,spacing,std::clamp(stacks,1,7),density};
    }
};
namespace impl {
using namespace nativeair::detail;
inline void follow(vc::Face& f,uint16_t source,uint8_t front=255,uint8_t back=255){
    f.wakeSource=source;f.wakeFront=front;f.wakeBack=back;
}
inline void bloom(Faces& faces,V p,float r,unsigned c,float alpha,uint16_t source){
    size_t n=faces.size();
    puff(faces,p,r,c,alpha);
    if(faces.size()>n)follow(faces.back(),source);
}
inline V wind(float age,float time){
    // Mass transport is in world coordinates. An aircraft rolling through
    // its previous wake must not rotate the smoke with it.
    float gust=1.f+.14f*std::sin(.74f*time+.27f*age);
    return V{4.7f*gust,.7f+age*.61f,-1.9f}*(age*(1-std::exp(-3.1f*age)));
}
struct Knot { V l{},r{};float alpha=0;uint8_t tracking=0; };
inline Knot ring(V p,V right,float width,float alpha,float v,uint8_t tracking=255){
    V l=p-right*width,r=p+right*width;
    l.u=-320;r.u=320;l.v=r.v=200*v;return {l,r,alpha,tracking};
}
inline void connect(Faces& faces,const Knot& a,const Knot& b,unsigned tint,uint16_t source){
    float alpha=.5f*(a.alpha+b.alpha);
    if(alpha<2)return;
    faces.push_back({{a.l,a.r,b.r,b.l},tint,37,int(std::min(254.f,alpha))});
    follow(faces.back(),source,a.tracking,b.tracking);
}
inline float smooth(float t){t=saturate(t);return t*t*(3-2*t);}
inline float burst(unsigned tick,unsigned seed){
    // Isolated spits with unequal intervals. Repeated eyes and paused
    // packets get the same pulse, independently of presentation rate.
    unsigned t=tick+seed*73u,k=t/152;
    float age=float(t%152)-noise(k*131+seed)*84;
    return smooth(age*.22f)*smooth((45-age)/33.f);
}
struct Engine {
    Draw& draw;const Wake& wake;unsigned tick;bool seat;uint16_t source;
    float scale;
    V project(V world)const{
        if(!seat)return draw.project(world);
        auto& f=wake.back(0).frame;
        V d=world-f.at;return {dot(d,f.right),dot(d,f.up),dot(d,f.forward)};
    }
    // Axis from the exhaust, with the first edge always touching its lip.
    // Render an outer envelope, the lighter core and short compression
    // diamonds. All three follow the nozzle between simulation updates.
    void flame(Faces& dst,V start,V axis,float width,float len,float strength,
               unsigned seed,bool piston,bool rocket,bool close){
        if(strength<.02f)return;
        float phase=seconds(tick)*34+float(seed%83);
        float beat=std::sin(phase);
        float power=.91f+.09f*beat;
        V side=cross(start,axis);
        if(dot(side,side)<1e-7f)side={1,0,0};else side=unit(side);
        len*=power;
        auto centre=[&](float u){
            return start+axis*(u*len)+side*(width*u*std::sin(phase-5*u)*(piston?.35f:.065f));
        };
        unsigned rim=rocket?0xff7338:piston?0xff750d:0xae83ff;
        unsigned mantle=piston||rocket?0xffb72c:0x69cfff;
        bloom(dst,start+axis*(len*.09f),width*(piston?2.3f:1.95f),rim,130*strength,source);
        bloom(dst,start,width,0xffebad,230*strength,source);
        if(!close){
            connect(dst,ring(start,side,width,244*strength,0),ring(centre(1),side,.13f*width,4,1),mantle,source);
            return;
        }
        for(int k=0;k<2;k++){
            const float envelope=k?.68f:1.f;
            const int parts=piston?3:6;
            Knot prev{};
            for(int i=0;i<=parts;++i){
                float u=float(i)/parts,cells=piston?0:.14f*std::cos(u*5*pi);
                float radius=width*envelope*(.86f+u*.38f+cells)*(1-.89f*u*u*u);
                float alpha=strength*(k?244:169)*(1-u*u);
                auto at=ring(centre(u*envelope),side,radius,alpha,3.4f*u-.14f*phase);
                if(i)connect(dst,prev,at,k?mantle:rim,source);
                prev=at;
            }
        }
        if(!piston)for(int j=0;j<4;j++){
            float u=.13f+.186f*j+.009f*beat;
            bloom(dst,centre(u),width*(.58f-.085f*j),j?0xffc99d:0xfff3c8,(215-37*j)*strength,source);
        }
    }
    void exhaust(const Outlet& q,int port,unsigned slot,float throttle,bool alive,float range){
        const auto& latest=wake.back(0);const auto& f=latest.frame;
        auto& dst=seat?draw.out.seatVapour:draw.out.faces;
        bool prop=q.kind==Piston,rocket=q.kind==Rocket;
        float width=q.radius*scale;
        bool heavyJet=!prop&&!rocket&&q.density>1.35f;
        float reheating=rocket?smooth(throttle*3):q.kind==Burner?smooth((throttle-.76f)/.24f):0;
        unsigned seed=(slot+1)*137u+port*19u;
        const float time=seconds(tick);
        auto local=[&](V p){return seat?p:draw.project(f.point(p));};
        if(alive){
            if(prop){
                float spit=smooth((throttle-.66f)/.30f)*burst(tick,seed);
                if(spit>.02f&&range<1300){
                    int count=q.stacks>1&&range<370?2:1;
                    int first=int((seed+tick/64)%unsigned(q.stacks));
                    for(int i=0;i<count;i++){
                        int n=(first+i)%q.stacks;
                        V p=(q.centre+q.spacing*float(n))*scale;
                        auto a=local(p);
                        V aim=unit(local(p+V{q.side*.53f,.16f,-1})-a);
                        auto strength=spit*(i?.72f:1.f);
                        flame(dst,a,aim,width*(seat?1.53f:2.25f),
                              width*(seat?4.4f:7.8f)*(.55f+strength),strength,seed+i,true,false,range<275);
                    }
                }
            }else{
                V p=q.centre*scale,a=local(p);
                V aim=unit(local(p-V{0,0,1})-a);
                if(!rocket)bloom(dst,a,width*.84f,0xff6f22,(17+124*throttle*throttle)*(1-reheating),source);
                if(reheating>.02f){
                    float len=width*(rocket?17.f:10.f)*(.32f+.68f*throttle)*(.23f+.77f*reheating);
                    flame(dst,a,aim,width*(.75f+.34f*reheating),len,reheating,seed,false,rocket,range<585);
                }
            }
        }
        if(wake.count<2||throttle<.03f)return;
        float life=seat&&prop?.16f:prop?.84f:rocket?2.1f:2.94f;
        if(seconds(tick-latest.tick)>life)return;
        const unsigned quality=seat?12:prop?(range<215?22:range<730?12:7):(range<600?63:24);
        // The nozzle sample is always present, even with aggressive
        // distance thinning. Release the rear of each strip to the wind.
        float gap=life/quality;
        float density=q.density*(.28f+.72f*throttle)*saturate((throttle-.03f)*4);
        float base=(seat?40.f:prop?86.f:rocket?117.f:189.f)*density;
        float radius=width*(prop?2.2f:1.14f);
        float spread=prop?(seat?.31f:.79f):rocket?1.99f:heavyJet?4.25f:1.44f;
        float phase=float(seed%88)*.7f;
        V anchor=(q.centre+q.spacing*float(q.stacks-1))*scale;
        Knot previous{};V oldSide{},last{};float lastAge=-1;
        unsigned samples=0;
        for(unsigned j=0;j<wake.count;j++){
            const auto& point=wake.back(j);
            float age=seconds(tick-point.tick);
            if(age>life)break;
            if(j>1&&age-lastAge<gap&&j+1<wake.count)continue;
            const auto& frame=point.frame;
            float fade=1-smooth((age/life-.08f)/.92f);
            float lag=1-std::exp(-12*age);
            float noisePhase=phase+time*3.1f-age*14.3f;
            float amp=lag*(.13f+age*.14f);
            float roll=.82f*std::sin(noisePhase)+.35f*std::sin(phase+age*24.f);
            float rise=.68f*std::cos(noisePhase*.8f);
            V offset=frame.right*(amp*roll)+frame.up*(amp*rise);
            if(prop)offset=offset+frame.right*(q.side*lag*width*4.3f)+frame.up*(lag*width*.68f);
            V centre=frame.point(anchor)+offset+wind(age,time);
            if(!prop)centre=centre-frame.forward*(width*lag*3.4f);
            V pos=project(centre);
            // The seated model has a different metre scale. Keep the
            // nearby stack haze clear of the pilot's eye and headrest.
            if(seat&&prop&&pos.z<-.85f)break;
            V tangent=samples?pos-last:project(centre-frame.forward)-pos;
            V edge=cross(pos,tangent);
            float d=dot(edge,edge);
            if(d<1e-9f)edge=samples?oldSide:V{0,1,0};else edge=edge*(1/std::sqrt(d));
            if(samples&&dot(edge,oldSide)<0)edge=edge*(-1);
            float r=(radius+(1.6f*std::sqrt(age)+2.15f*age)*spread)*(.98f+.11f*roll);
            if(heavyJet)r=std::min(24.f,r);
            float alpha=base*fade*(.87f+.11f*rise)*(.58f+.42f*lag);
            unsigned tint=rocket?0xd3c7aa:prop?0x514a47:heavyJet?0x3a3534:0x282734;
            if(heavyJet)alpha*=.39f+.61f*std::exp(-3.3f*age);
            uint8_t pin=uint8_t(255*smooth(1-age/.105f));
            auto k=ring(pos,edge,r,alpha,age*5.5f-.83f*time+phase,pin);
            if(samples)connect(dst,previous,k,tint,source);
            if(!prop&&range<540&&age>.05f&&samples%3==1&&alpha>12)
                bloom(dst,pos+edge*(r*roll*.37f),r*1.11f,tint,.32f*alpha,0);
            lastAge=age;last=pos;previous=k;oldSide=edge;++samples;
        }
    }
};
} // namespace impl
inline void emit(Draw& draw,const Wake& wake,unsigned tick,float throttle,bool alive,
                 bool seat,uint16_t source,unsigned slot,const Rig& rig,float scale){
    if(!wake.count||!rig.count||scale<=0||throttle<=.001f)return;
    float range=seat?0:nativeair::detail::length3(draw.project(wake.back(0).frame.at));
    if(range>4300)return;
    impl::Engine engine{draw,wake,tick,seat,source,scale};
    for(int i=0;i<rig.count;i++)engine.exhaust(rig.ports[i],i,slot,nativeair::detail::saturate(throttle),alive,range);
}
inline Rig mustangRig(bool seat){
    Rig r;
    for(float s:{-1.f,1.f}){
        if(seat)r.add({s*.528f,-.52f,2.73f},.042f,Piston,s,{0,0,-.127f},6,.65f);
        else r.add({s*2.23f,.41f,11.5f},.16f,Piston,s,{0,0,-.66f},6);
    }
    return r;
}
inline void mustang(Draw& draw,const Wake& wake,unsigned tick,float throttle,bool alive,
                    bool seat,uint16_t source,unsigned slot){
    static const auto cabin=mustangRig(true),exterior=mustangRig(false);
    emit(draw,wake,tick,throttle,alive,seat,source,slot,seat?cabin:exterior,1);
}
}

