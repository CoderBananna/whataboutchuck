// Flight Deck remote wing wakes. GPL-2.0-or-later.
// Called once after the peer tracks have been built for the frame.
#pragma once
namespace formation {
inline void drawWakes(vc::Scene& scene,const uint8_t* d,const Peer* contacts,unsigned count,unsigned tick){
    static const vc::Scene identity{};
    unsigned seen=0;
    for(unsigned i=0;i<std::min(32u,count);++i){
        const auto& peer=contacts[i];
        const auto& p=peer.pose;
        if(peer.slot>=32||p.model>=6||(seen&(1u<<peer.slot)))continue;
        const unsigned id=drawing::key(peer);
        auto track=std::find_if(scene.tracks.begin(),scene.tracks.end(),
            [&](const vc::Track& t){return t.id==id&&t.first<t.end;});
        if(track==scene.tracks.end())continue;
        seen|=1u<<peer.slot;
        auto& w=fragments::formationWakes[peer.slot];
        if(w.id!=id||fragments::state.clock-w.seen>1){
            w.id=id;w.span=0;w.count=w.head=0;
        }
        if(!w.span&&!fragments::wingtip(w,d,drawing::descriptors[p.model])){w.span=0;continue;}
        w.seen=fragments::state.clock;
        w.throttle=std::clamp(p.throttle,0.f,1.f);
        // Same attitude as the model without the observer's camera.
        const auto body=drawing::basis(identity,p);
        fragments::Burst axes;
        axes.right=body.project(1,0,0);
        axes.up=body.project(0,1,0);
        axes.forward=body.project(0,0,1);
        fragments::appendWake(w,tick,track->centre,axes,0);
        fragments::drawTrail(scene,w);
    }
}
} // formation
