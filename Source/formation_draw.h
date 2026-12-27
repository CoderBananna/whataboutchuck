// Flight Deck formation pass. GPL-2.0-or-later.
// Called by the world observer once per fresh, non-film traffic scene.
// Every eye and every display refresh then shares the same vc::Tracks.
#pragma once
#include "formation.h"
#include "traffic.h"

namespace formation {
namespace drawing {
using V=vc::Point;

// Retain a generation per slot even if the server's identifiers use all
// 32 bits. FFFF is never a DOS object. No local target can match the low
// word and none of the original or cosmetic tracks use E000..EFFF.
inline unsigned key(const Peer& peer){
    struct Entry {uint32_t id=0,model=~0u,generation=0;};
    static Entry slots[32];
    auto& last=slots[peer.slot];
    if(peer.id!=last.id||peer.pose.model!=last.model){
        last.id=peer.id;last.model=peer.pose.model;
        last.generation=(last.generation+1)&127u;
    }
    return 0xe000ffffu|(last.generation<<21)|(peer.slot<<16);
}

// traffic::append is the same single-threaded CPU builder used for the
// pilot. Borrow only its cosmetic controls. Actor zero skips AI manifests
// and shadows. Gear and weapons have their own distance budgets below.
struct Restore {
    traffic::Deflection controls=traffic::command;
    float brake=traffic::surface::speedBrake.amount;
    float gear=traffic::pilotGear.amount;
    int model=rack::state.model;
    Restore(){traffic::pilotGear.amount=0;rack::state.model=-1;}
    ~Restore(){
        traffic::command=controls;traffic::surface::speedBrake.amount=brake;
        traffic::pilotGear.amount=gear;rack::state.model=model;
    }
};

// Fold body attitude into the camera's three basis vectors, leaving the
// synthetic object at the origin. This avoids snapping the interpolated
// peer angles to the game's eighth-degree object fields.
inline traffic::Camera basis(const vc::Scene& scene,const Pose& p){
    const float cy=std::cos(p.yaw),sy=std::sin(p.yaw),cp=std::cos(p.pitch),
                sp=std::sin(p.pitch),cr=std::cos(p.roll),sr=std::sin(p.roll);
    traffic::Camera camera{};
    auto column=[&](int i,float x,float y,float z){
        auto v=rack::add(rack::add(rack::add({},scene.eastDir,x),scene.up,y),scene.northDir,z);
        camera.matrix[i]=v.x;camera.matrix[i+3]=v.y;camera.matrix[i+6]=v.z;
    };
    column(0,cy*cr-sy*sp*sr,-cp*sr,sy*cr+cy*sp*sr);
    column(1,cy*sr+sy*sp*cr, cp*cr,sy*sr-cy*sp*cr);
    column(2,-sy*cp,sp,cy*cp);
    return camera;
}

// Two crossed tapered silhouettes per loaded station keep distant stores
// visible from above and from the side even in a 32-Phantom scramble.
template<class Map>
inline void silhouettes(rack::Faces& faces,const Pose& p,const Map& map){
    for(int kind=rack::Sidewinder;kind<=rack::Atoll;++kind){
        if((p.model==5)!=(kind==rack::Atoll))continue;
        for(int i=0;i<4;++i)if(p.stores&(1u<<(kind*4+i))){
            const auto station=rack::mount(kind,i,false).centre;
            const float z=ordnance::detail::halfLength(kind),r=ordnance::detail::radius(kind);
            for(int k=0;k<2;++k){
                auto point=[&](float width,float length){
                    return map(rack::add(station,V{k?width:0,k?0:width,length}));
                };
                faces.push_back({{point(-r,-z),point(r,-z),point(r,z*.78f),
                                  point(0,z),point(-r,z*.78f)},k?0xdedfd7u:0xb8bbb6u});
            }
        }
    }
}

constexpr unsigned descriptors[]={0x8ffc,0x6bbe,0x61c0,0x801e,0x5ab2,0x8770};
struct Contact {const Peer* peer;V delta;float range2;};
inline bool append(vc::Scene& out,const uint8_t* d,const uint32_t* palette,
                   const Contact& contact,unsigned rank){
    const auto& p=contact.peer->pose;
    const unsigned md=descriptors[p.model];
    const int texture=10+int(p.model);
    const auto* plane=traffic::identify(d,md,texture);
    const int exponent=int8_t(d[md+12]);
    if(!plane||exponent< -8||exponent>8)return false;
    const float scale=std::ldexp(.3048f,exponent);
    const auto camera=basis(out,p);
    const auto delta=contact.delta;
    const V centre=rack::add(rack::add(rack::add({},out.eastDir,delta.x),out.up,delta.y),out.northDir,delta.z);
    const unsigned first=unsigned(out.faces.size());
    const auto near=[&](float distance){return contact.range2<distance*distance;};
    const int top=std::min(out.detail,out.simple||!near(2500)?1:2);
    const uint8_t origin[24]{};
    traffic::controls(p.aileron,p.elevator,p.rudder,p.flaps);
    traffic::surface::speedBrake.amount=near(1500)?std::clamp(p.brake,0.f,1.f):0.f;
    for(int level=top;level>=0;--level){
        const auto& mesh=plane->levels[level];
        unsigned model=traffic::word(d+md+20+2*level);
        if(!model||model>0xfff2||mesh.vertices.empty()||d[model]!=mesh.faces||
           d[model+1]!=mesh.vertices.size())continue;
        if(!traffic::append(*plane,mesh,model,d,origin,scale,camera,palette,true)||
           out.faces.size()==first){out.faces.resize(first);continue;}
        auto transform=[&](V v){return camera.project(scale*v.x,scale*v.y,scale*v.z);};
        if(near(1500)){
            // Extra detail is shared by proximity, never packet order.
            // No global face cutoff can hide a later pilot.
            const bool fine=rank==0&&near(250)&&level==2;
            undercarriage::emit(out.faces,texture,std::clamp(p.gear,0.f,1.f),transform,!fine);
            if(p.model>=4){
                const float units=rack::perMetre(int(p.model));
                auto store=[&](V v){return transform({units*v.x,units*v.y,units*v.z});};
                if(rank<4&&near(600)&&level==2){
                    rack::Bank banks[3]{};
                    for(int k=0;k<3;++k)banks[k].loaded=(p.stores>>(4*k))&15u;
                    rack::fitBanks(out.faces,p.model,false,!fine,store,banks);
                }else silhouettes(out.faces,p,store);
            }
        }
        for(size_t i=first;i<out.faces.size();++i)
            for(auto& v:out.faces[i].points){v.x+=centre.x;v.y+=centre.y;v.z+=centre.z;}
        out.tracks.push_back({key(*contact.peer),first,unsigned(out.faces.size()),
                              {p.x,p.y,p.z},false,level});
        return true;
    }
    return false;
}
} // drawing

inline unsigned draw(const uint8_t* ram,const uint16_t* r,const uint32_t* palette,
                     const Peer* peers,unsigned count){
    auto& out=traffic::output;
    if(!ram||!r||!palette||!peers||!count||!out.valid||world::movie||
       r[1]!=traffic::watch[0]||r[2]>0x9000||r[2]-r[0]!=0x2bb9)return 0;
    const auto* d=ram+16u*r[2];
    drawing::Contact contacts[32];
    unsigned n=0,slots=0;
    // A repeated call on the same scene must never duplicate geometry.
    for(const auto& track:out.tracks)
        if((track.id&0xf000ffffu)==0xe000ffffu)slots|=1u<<((track.id>>16)&31u);
    for(unsigned i=0;i<std::min(count,32u);++i){
        const auto& peer=peers[i];const auto& p=peer.pose;
        if(peer.slot>=32||p.model>=6||(slots&(1u<<peer.slot)))continue;
        if(!std::isfinite(p.yaw)||!std::isfinite(p.pitch)||!std::isfinite(p.roll)||
           !std::isfinite(p.gear)||!std::isfinite(p.brake)||!std::isfinite(p.throttle))continue;
        drawing::V delta{p.x-out.east,p.y-out.height,p.z-out.north};
        float range2=rack::dot(delta,delta);
        if(!std::isfinite(range2))continue;
        contacts[n++]={&peer,delta,range2};
        slots|=1u<<peer.slot;
    }
    std::sort(contacts,contacts+n,[](auto a,auto b){
        return a.range2==b.range2?a.peer->slot<b.peer->slot:a.range2<b.range2;
    });
    drawing::Restore restore;
    unsigned drawn=0;
    for(unsigned i=0;i<n;++i)drawn+=drawing::append(out,d,palette,contacts[i],i);
    return drawn;
}
} // formation
