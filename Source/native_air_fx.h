// Flight Deck two-Mustang effects, GPL-2.0-or-later.
// This pass consumes observed poses, confirmed volleys and confirmed HP.
// The visual particles never score hits or write into the simulated world.
#pragma once
#include "scene3.h"
#include "formation.h"
#include <algorithm>
#include <cmath>
#include <array>

namespace nativeair::detail {
using formation::Pose;
using V=vc::Point;
using Faces=std::vector<vc::Face>;
using C=uint32_t;
constexpr float pi=3.14159265f;
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V v,float a){return {v.x*a,v.y*a,v.z*a};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V unit(V v){return v*(1.f/std::sqrt(std::max(1e-10f,dot(v,v))));}
inline V mix(V a,V b,float k){return a+(b-a)*k;}
constexpr float speed=820.f,convergence=300.f;
constexpr unsigned cadence=19; // 256 Hz, roughly 75 ms per volley
inline float seconds(unsigned ticks){return ticks*(1.f/256.f);}
inline float saturate(float k){return std::clamp(k,0.f,1.f);}
inline float length3(V p){return std::sqrt(dot(p,p));}
inline float noise(unsigned s){
    s^=s>>16;s*=0x7feb352du;s^=s>>15;s*=0x846ca68bu;s^=s>>16;
    return float(s&65535u)/65535.f;
}
struct Frame {
    V at,right,up,forward;
    V turn(V p)const{return right*p.x+up*p.y+forward*p.z;}
    V point(V p)const{return at+turn(p);}
};
inline Frame body(const Pose& p){
    float y=std::cos(p.yaw),s=std::sin(p.yaw),t=std::cos(p.pitch),h=std::sin(p.pitch),
          c=std::cos(p.roll),r=std::sin(p.roll);
    return {{p.x,p.y,p.z},{y*c-s*h*r,-t*r,s*c+y*h*r},
            {y*r+s*h*c,t*c,s*r-y*h*c},{-s*t,h,y*t}};
}
inline V gun(int i,bool seat){
    const float side=i<3?-1.f:1.f,t=.314f+.044f*(i%3);
    // Pilot-scale barrel stations from the seated wing assembly.
    if(seat)return {side*5.64f*t,-1.063f+.54f*t,2.081f-.66f*t-.012f*(i%3)};
    // The exterior and the shared referee use the same six stations.
    constexpr float mounts[]={7.08f,8.07f,9.07f};
    return {side*mounts[i%3],-.8f,3.35f};
}
// Actual geometry, shared by both eyes. Soft puffs use the engine's
// existing radial smoke shader. The axis at centre view is a stable
// fallback for a tracer seen exactly end-on.
inline void puff(Faces& dst,V at,float size,unsigned rgb,float alpha){
    if(alpha<1||size<=0||dot(at,at)<size*size*.22f)return;
    V axis=unit(at),r=unit(cross(std::abs(axis.y)>.97f?V{0,0,1}:V{0,1,0},axis));
    V u=cross(axis,r);
    auto p=[&](float x,float y){V v=at+(r*x+u*y)*size;v.u=320*x;v.v=200*y;return v;};
    dst.push_back({{p(-1,-1),p(1,-1),p(1,1),p(-1,1)},rgb,7,int(std::min(254.f,alpha))});
}
inline void streak(Faces& dst,V a,V b,float width,unsigned rgb,float alpha,bool cockpit=false){
    if(alpha<1||width<=0||dot(b-a,b-a)<.000001f)return;
    V n=cross(a,b);
    if(dot(n,n)<1e-8f)n=cross(b-a,std::abs(unit(b-a).x)>.95f?V{0,1,0}:V{1,0,0});
    V w=unit(n)*width;
    dst.push_back({{a-w*.30f,a+w*.30f,b+w,b-w},rgb,cockpit?35:0,int(std::min(254.f,alpha))});
}
struct Volley {Frame frame{};V velocity{};unsigned tick=0,number=0;bool active=false;};
struct Hit {V at{},velocity{};unsigned tick=0,seed=0;bool kill=false,active=false;};
struct Smoke {V at{};unsigned tick=0;bool live=false;};
// Store the airframe pose rather than a camera-dependent tip position.
// Both exterior and pilot-scale wings can reuse this trail across views.
struct Wake {
    struct Sample {Frame frame;unsigned tick;float strength;};
    std::array<Sample,192> samples{};
    unsigned head=0,count=0;
    const Sample& back(unsigned n)const{return samples[(head+samples.size()-n)%samples.size()];}
    void add(const Frame& f,unsigned tick,float load,bool alive){
        float power=0;
        if(count){
            const auto& last=back(0);
            unsigned dt=tick-last.tick;
            if(!dt)return;
            const float velocity=length3(f.at-last.frame.at)/seconds(dt);
            if(!alive||velocity<1)return; // old vapour dissipates in place
            if(dt>48||velocity>750)count=0;
            else {
                const float pull=saturate((load-2.25f)/3.8f);
                const float wanted=pull*saturate((velocity-56)/65.f);
                float relax=wanted>last.strength?.085f:.135f;
                power=last.strength+(wanted-last.strength)*(1-std::exp(-seconds(dt)/relax));
                if(power<.004f)power=0;
            }
        }
        if(!alive)return;
        head=(head+1)%samples.size();
        count=std::min<unsigned>(count+1,samples.size());
        samples[head]={f,tick,power};
    }
};
struct Fighter {
    Frame frame{};
    Wake wake;
    V velocity{};
    float propAngle=0;
    unsigned deathTick=0,bursts=0,hp=100,smokeTick=0,plume=0,strikes=0;
    std::array<Volley,24> shots{};
    std::array<Hit,6> hits{};
    std::array<Smoke,56> smoke{};
};
struct State {
    Fighter pilots[2];
    unsigned tick=0;
    int serial=-1;
    bool valid=false,linked=false;
};
inline State state;
struct Draw {
    vc::Scene& out;
V project(V world) const{
    const auto& s=out;
    return s.eastDir*(world.x-s.east)+s.up*(world.y-s.height)+s.northDir*(world.z-s.north);
}

inline void track(unsigned first,unsigned key,V centre){
    auto& a=out;
    if(a.faces.size()>first)a.tracks.push_back({key,first,unsigned(a.faces.size()),centre});
}



inline void sample(Fighter& pilot,const Pose& p,unsigned tick,unsigned count,unsigned hp){
    Frame current=body(p);
    const unsigned dt=tick-state.tick;
    if(state.valid&&dt){
        const float rate=hp?13.f+14.f*saturate(p.throttle):3.8f;
        pilot.propAngle=std::fmod(pilot.propAngle+rate*seconds(dt),2*pi);
        V velocity=(current.at-pilot.frame.at)*(256.f/dt);
        // A relocation or a late snapshot cannot drag a whole trail
        // across the arena. Keep the last measured velocity on a hold.
        float speed2=dot(velocity,velocity);
        if(speed2>800.f*800.f)pilot.velocity={};
        else pilot.velocity=mix(pilot.velocity,velocity,std::min(1.f,dt/24.f));
    }
    unsigned added=count-pilot.bursts;
    // A late join is a baseline. For ordinary gaps recover up to four
    // recent volleys with separate origins, ages and bore directions.
    if(!state.valid||added>32)added=(count&&count<=4)?1:0;
    for(unsigned j=0;j<std::min(4u,added);++j){
        Frame f=current;
        float age=seconds(j*cadence),w=dt?std::min(1.f,float(j*cadence)/dt):0;
        f.at=f.at-pilot.velocity*age;
        if(state.valid&&j){
            f.forward=unit(mix(current.forward,pilot.frame.forward,w));
            f.right=unit(mix(current.right,pilot.frame.right,w));
            f.up=unit(cross(f.forward,f.right));
        }
        unsigned number=count-j;
        pilot.shots[number%pilot.shots.size()]={f,pilot.velocity,tick-j*cadence,number,true};
    }
    if(hp<pilot.hp){
        if(!hp)pilot.deathTick=tick;
        const unsigned seed=++pilot.strikes;
        V point=hp?V{(seed&1?1.f:-1.f)*(3+9*noise(seed)),-.7f,1}:V{0,0,4};
        pilot.hits[seed%pilot.hits.size()]={current.point(point),pilot.velocity,tick,seed,!hp,true};
    }
    if(hp<=70&&(!pilot.plume||tick-pilot.smokeTick>=8)){
        pilot.smokeTick=tick;
        pilot.smoke[pilot.plume++%pilot.smoke.size()]={current.point({0,1,5}),tick,true};
    }
    pilot.hp=hp;pilot.bursts=count;pilot.frame=current;
}

inline void volley(const Volley& shot,const Fighter& owner,unsigned tick,bool seat,int side){
    const float age=seconds(tick-shot.tick);
    if(!shot.active||age>1.35f)return;
    float range=speed*(age+.009f),fade=saturate((1.35f-age)*4.f);
    unsigned first=unsigned(out.faces.size());
    const V centre=shot.frame.at+shot.velocity*age;
    for(int i=0;i<6;++i){
        const unsigned seed=shot.number*73+i*11;
        const V muzzle=gun(i,seat);
        // Start in pilot scale for the local cockpit and smoothly merge
        // with the outside trajectory. Both paths cross the same bore.
        auto at=[&](float distance){
            V offset=mix(muzzle,gun(i,false),seat?saturate((distance-32)/168.f):1.f);
            V path=offset+unit(V{0,0,convergence}-offset)*distance;
            return project(centre+shot.frame.turn(path));
        };
        float front=range-std::min(range*.4f,noise(seed+2)*4.f);
        const V a=at(std::max(0.f,front-22.f)),b=at(front);
        float w=std::clamp(.00079f*length3(b),.029f,.86f);
        const float brightness=fade*(.73f+.27f*noise(seed+3));
        const unsigned glow=(side&1)?0xff470e:0xff9c32;
        streak(out.faces,a,b,w*2.8f,glow,74*brightness,seat);
        streak(out.faces,a,b,w,(side&1)?0xffae55:0xffec9c,249*brightness,seat);
        puff(out.faces,b,w*2.4f,0xfff8cc,242*brightness);
    }
    // D000..DFFF in a separate effects ID range. Keys survive scene reordering.
    track(first,0xd0000000u|((unsigned(side)&31u)<<16)|(shot.number&65535u),
          centre+shot.frame.forward*range);
    if(age>.058f)return;
    auto& dst=seat?out.seatVapour:out.faces;
    first=unsigned(out.faces.size());
    for(int i=0;i<6;++i){
        V root=gun(i,seat);
        auto point=[&](float z){V p=root+V{0,0,z};return seat?p:project(owner.frame.point(p));};
        float k=.75f+.45f*noise(shot.number*13+i),r=(seat?.122f:.62f)*k;
        float alpha=saturate(1-age/.058f);
        puff(dst,point(r),r*1.8f,0xff6719,172*alpha);
        streak(dst,point(r*4.8f),point(.01f),r*.51f,0xffcf52,245*alpha);
        puff(dst,point(.02f),r*.85f,0xffffcf,254*alpha);
    }
    if(!seat)track(first,0xc900fffeu|(unsigned(side)<<16),owner.frame.at);
}

inline void damage(const Hit& h,unsigned tick,bool seat){
    float age=seconds(tick-h.tick);
    if(!h.active||age>(h.kill?2.3f:1.17f))return;
    if(seat){
        // Keep local impacts on the wing rather than spawning oversized
        // exterior fragments through the pilot's head.
        if(age>.36f)return;
        V p=gun(h.seed&1?4:1,true)+V{0,.09f,-.52f};
        float fade=saturate(1-age/.36f);
        puff(out.seatVapour,p,.43f,0xff741b,213*fade*fade);
        for(unsigned i=0;i<12;++i){
            const unsigned k=h.seed*19+i;
            V v{noise(k)-.5f,.1f+noise(k+33),-noise(k+71)*2};
            streak(out.seatVapour,p+v*(age*4),p+v*(age*5),.009f,0xffda8b,226*fade);
        }
        return;
    }
    const float scale=h.kill?2.25f:1.f;
    V centre=h.at+h.velocity*(age/(1+.82f*age));
    centre.y-=4.9f*age*age;
    puff(out.faces,project(centre),(3.5f+age*22)*scale,0xff7e23,218*saturate(1-age/(.22f*scale)));
    puff(out.faces,project(centre),2.95f*scale,0xffedbc,250*saturate(1-age/.11f));
    const unsigned n=h.kill?72:27;
    for(unsigned i=0;i<n;++i){
        unsigned k=h.seed*983+i*41;
        V dir=unit({noise(k)-.5f,noise(k+1)-.39f,noise(k+2)-.5f});
        float life=(.22f+noise(k+3)*.95f)*scale,fade=saturate((life-age)*4);
        if(fade<=0)continue;
        V v=dir*((11+noise(k+4)*45)*scale);
        V p=project(centre+v*(age/(1+.55f*age)));
        if(i%3){
            streak(out.faces,project(centre+v*(age/(1+.55f*age)-.041f)),p,
                   .112f*scale,i&1?0xffbe56:0xff6439,235*fade);
            puff(out.faces,p,.31f*scale,0xffdc90,200*fade);
        }else{
            float a=age*(5+19*noise(k+5))+k;
            V x=V{std::cos(a),std::sin(a),.24f}*((.34f+.57f*noise(k+6))*scale);
            V y={-x.y*.62f,x.x*.62f,std::sin(a)*.35f};
            out.faces.push_back({{p-x,p+y,p+x,p-y*.42f},i&1?0x292d30u:0x93928bu,0,int(254*fade)});
            if(h.kill)puff(out.faces,p,1.3f,0xff792f,140*fade);
        }
    }
}
inline void trail(const Fighter& p,unsigned tick,bool seat,unsigned side){
    if(seat){
        if(p.hp>40)return;
        auto& dst=out.seatVapour;
        float strength=(41-p.hp)/41.f;
        for(int s:{-1,1}){
            if(p.hp&&s<0)continue;
            V base=gun(s<0?1:4,true)+V{0,.1f,-.46f};
            for(int i=0;i<6;++i){
                float w=noise((tick/6)*19+i);
                V at=base+V{.08f*(w-.5f),.05f+.14f*w,-.17f*i};
                puff(dst,at,.22f+.04f*i,i<2?0xff8926:0x342e2b,(145+40*w)*strength);
            }
        }
        return;
    }
    float strength=saturate((80.f-p.hp)/80.f);
    for(unsigned j=0;j<std::min<unsigned>(p.plume,p.smoke.size());++j){
        unsigned index=p.plume-std::min<unsigned>(p.plume,p.smoke.size())+j;
        const auto& s=p.smoke[index%p.smoke.size()];
        float age=seconds(tick-s.tick);
        if(!s.live||age>1.72f)continue;
        V at=s.at+V{(noise(index)-.5f)*age*4,age*(3+noise(index+12)*3),0};
        float size=(2.3f+age*6)*(1+strength*.6f);
        puff(out.faces,project(at),size,p.hp>35?0x655e55:0x292627,
             (78+134*strength)*saturate((1.72f-age)*1.7f));
    }
    if(p.hp>35)return;
    unsigned first=unsigned(out.faces.size());
    for(unsigned i=0;i<12;++i){
        unsigned k=(tick/5)*31+i;
        float w=noise(k),size=(p.hp?2.3f:5.1f)*(.61f+.55f*w);
        V local={(noise(k+50)-.5f)*size,1.7f+w*size*.52f,8.f-float(i)*size*.53f};
        V at=project(p.frame.point(local));
        puff(out.faces,at,size*1.5f,0xff5312,200);
        puff(out.faces,at,size*.8f,i<4?0xffed99:0xffad35,231);
    }
    track(first,0xca00fffeu|(side<<16),p.frame.at);
}
};
} // namespace nativeair::detail
