// Optional Vietnam fly-by. Included inside traffic in traffic.h.
// Original artwork and animation for Flight Deck. GPL-2.0-or-later.
// No writes to DOS RAM, weapon slots, warning tones, targets or damage.
#pragma once
namespace samfx {
using V=vc::Point;
using rack::add;
using rack::minus;
using rack::dot;
using rack::mix;
inline bool& enabled=vc::samPass;
inline float length(V v){return std::sqrt(dot(v,v));}
inline V unit(V v){return add({},v,1.f/std::max(.0001f,length(v)));}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float sat(float f){return std::clamp(f,0.f,1.f);}
inline V perpendicular(V v){return unit(cross(std::abs(v.y)<.985f?V{0,1,0}:V{1,0,0},v));}
constexpr float reach=4300.f,linger=7.f;
constexpr unsigned lead=256,interval=24*256;
struct Round {
    unsigned site=0,tick=0,id=0;
    int rail=0;
    V start{},axis{},at{},a{},b{},pass{};
    float duration=0;
    V path(float seconds) const {
        // A fixed cinematic curve, chosen once. Start along the rail,
        // arc up and pass above the pilot's original line of travel.
        // A turn after launch can take the aircraft well clear of it.
        if(seconds<=0)return start;
        float t=seconds/duration;
        if(t>1)return add(pass,minus(pass,b),3.f*1.78f*(t-1));
        t=t*(.22f+.78f*t);
        V ab=mix(a,b,t);
        return mix(mix(mix(start,a,t),ab,t),mix(ab,mix(b,pass,t),t),t);
    }
    // The fly-by is cosmetic. End it a short distance past the pass
    // point, shortening the coast on a low, descending trajectory.
    float burstAt() const {
        float drop=pass.y-path(duration+1.f).y;
        return duration+(drop>0.f?std::clamp((pass.y-22.f)/drop,0.f,.82f):.82f);
    }
    V heading(float age) const {
        return age<=0?axis:unit(minus(path(age+.006f),path(age-.006f)));
    }
};
struct State {
    unsigned owner=0,map=0,tick=0,launches=0,waiting=0,since=0;
    size_t count=0;
    Round rounds[1]{};
    V pilot{},velocity{};
};
inline State state;
inline void reset(){state={};}

inline V direction(const world::Rail& r){return unit(minus(r.muzzle,r.base));}
inline V mount(const world::Rail& r){
    V axis=direction(r);
    V normal=cross(axis,perpendicular(axis));
    return add(mix(r.base,r.muzzle,.58f),normal,1.7f);
}
inline const world::Battery* siteAt(unsigned handle){
    for(auto& s:world::batteries)if(s.handle==handle)return &s;
    return nullptr;
}
inline void advance(unsigned now,unsigned owner,unsigned map,V pilot){
    auto& s=state;
    if(s.owner!=owner||s.map!=map||now<s.tick||length(minus(pilot,s.pilot))>3500.f){
        reset();s.owner=owner;s.map=map;s.tick=now;s.pilot=pilot;
    }
    // The game can supply multiple camera passes per tick. Do not age,
    // select another launcher or emit a second shot on those passes.
    if(now>s.tick){
        float dt=(now-s.tick)/256.f;
        V v=add({},minus(pilot,s.pilot),1.f/dt);
        if(length(v)<900.f)s.velocity=mix(s.velocity,v,sat(dt*7.f));
        s.tick=now;s.pilot=pilot;
    }
    auto& r=s.rounds[0];
    if(s.count){
        auto* source=siteAt(r.site);
        if(!source||length(minus(mount(source->rails[r.rail]),r.start))>1.f){
            reset();return;
        }
        float age=(now-r.tick)/256.f;
        r.at=r.path(std::min(age,r.burstAt()));
        if(age>r.duration+2.2f+linger)s.count=0;
    }
    if(s.launches&&now-r.tick<interval)return;
    const world::Battery* best=nullptr;
    int rail=0;
    float nearest=reach;
    for(auto& site:world::batteries){
        if(pilot.y<site.centre.y+55.f)continue;
        for(int i=0;i<3;i++){
            auto& line=site.rails[i];
            float d=length(minus(pilot,mount(line)));
            if(d<nearest){best=&site;rail=i;nearest=d;}
        }
    }
    if(!best){s.waiting=0;return;}
    if(s.waiting!=best->handle){s.waiting=best->handle;s.since=now;return;}
    if(now-s.since<lead)return;
    // A down-range pass, never a fabricated hit. Skip a point-blank
    // launch if a sortie starts directly over the rail.
    if(nearest<360.f)return;
    auto& line=best->rails[rail];
    r={};r.site=best->handle;r.rail=rail;r.tick=now;
    r.id=0xf6000000u|(++s.launches&0xffffu);
    r.start=r.at=mount(line);r.axis=direction(line);
    r.duration=std::clamp(1.85f+nearest*.00102f,2.3f,6.25f);
    V next=add(pilot,s.velocity,r.duration);
    next.y=std::max(pilot.y*.65f,next.y);
    V toward=unit(minus(next,r.start)),side=perpendicular(toward);
    float reachToPass=std::max(280.f,length(minus(next,r.start)));
    r.pass=add(add(next,side,52.f),{0,1,0},38.f);
    r.a=add(r.start,r.axis,std::min(560.f,reachToPass*.23f));
    r.b=add(add(r.pass,toward,-reachToPass*.30f),{0,1,0},std::min(820.f,reachToPass*.26f));
    r.b=add(r.b,side,std::min(205.f,reachToPass*.105f));
    s.count=1;s.waiting=0;
}

#include "samart.h"
inline void draw(vc::Scene& scene,const Camera& camera,const uint8_t *d,const uint8_t *objects){
    if(!enabled||world::movie||!world::view.valid||world::batteries.empty()||d[0xc32f]!=0){
        if(state.owner)reset();
        return;
    }
    unsigned h=word(d+0xc0),seg=word(d+0xe840);
    if(!h||h>0xffe8||word(d+0xc2)!=seg){reset();return;}
    auto* q=objects+h;
    unsigned model=word(q);
    if(model!=0x5ab2&&model!=0x61c0&&model!=0x8ffc){reset();return;}
    auto location=[](const uint8_t* p){return V{position(p)*rack::unit,position(p+4)*rack::unit,position(p+8)*rack::unit};};
    unsigned now=unsigned(position(d+0xf0d2));
    advance(now,(model<<16)|h,(seg<<16)|word(d+0xe820),location(q+6));
    Painter brush{scene,camera,{camera.world[0]*rack::unit,camera.world[1]*rack::unit,camera.world[2]*rack::unit}};
    const auto& r=state.rounds[0];
    for(auto& site:world::batteries)for(int i=0;i<3;i++){
        if(state.count&&r.site==site.handle&&r.rail==i)continue;
        auto& rail=site.rails[i];
        V p=mount(rail);
        if(length(minus(p,brush.eye))<5250.f)brush.body(p,direction(rail),0,0);
    }
    if(state.count)brush.flight(r,(now-r.tick)/256.f);
}
} // namespace samfx
