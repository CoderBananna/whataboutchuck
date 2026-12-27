// Hybrid exhaust. Included inside fragments after wingflow.h.
// Flight Deck, GPL-2.0-or-later.
#pragma once
namespace engines {
// Stations in the original aircraft PNT coordinates, converted by the
// same signed scale exponent as traffic::append. Keep the full-detail
// mounts through LOD changes, even on the 8-point far silhouettes.
inline powerfx::Rig mounts(int model,bool seated){
    using powerfx::Piston;using powerfx::Jet;using powerfx::Burner;
    powerfx::Rig r;
    if(seated){
        // The six flight deck airframes use metres, measured from the eye.
        if(model==0)return powerfx::mustangRig(true);
        if(model==1)for(float s:{-1.f,1.f})
            r.add({s*.503f,-.61f,1.94f},.056f,Piston,s,{0,0,-.071f},4,.66f);
        // Only the aft, already expanded trail should be visible behind
        // the fuselage when looking back from a jet cockpit.
        if(model>=2&&model<6){
            float tail=fleet::detail::shape(flow::cabinId[model]).tailZ;
            if(model==4)for(float s:{-1.f,1.f})r.add({s*.41f,-.53f,tail*.71f},.32f,Burner);
            else r.add({0,-.45f,tail*.92f},.29f,model==5?Burner:Jet);
        }
        return r;
    }
    switch(model){
        case 2:r.add({0,-7,-75},3.6f,Jet);break;              // F-86
        case 3:r.add({0,-1,-50},2.9f,Jet);break;              // MiG-15
        case 5:r.add({0,-1,-73},5.53f,Burner);break;          // MiG-21
        case 9:r.add({0,-4,-140},4.1f,Burner);break;          // F-105
        case 13:r.add({0,0,-47},1.92f,powerfx::Rocket);break; // Me 163
        case 15:r.add({0,1.5f,-76},2.16f,Burner);break;       // MiG-17F
    }
    for(float s:{-1.f,1.f})switch(model){
        case 0:r.add({s*5.1f,1,31},.49f,Piston,s,{0,0,-2.4f},6);break;
        case 1:r.add({s*8.1f,4,24},.76f,Piston,s,{0,-.9f,-.48f},4);break;
        case 4:r.add({s*7,3.5f,-103},3.78f,Burner);break;
        case 6:case 7:{
            // Collector outlets on both lower flanks of each radial.
            bool b17=model==6;
            for(float flank:{-1.f,1.f}){
                r.add({(b17?20:26)*s+flank*4.63f,b17?-6.f:-4.f,b17?44.f:41.f},
                      .63f,Piston,flank,{},1,1.24f);
                r.add({(b17?42:60)*s+flank*4.44f,b17?-3.f:-1.f,b17?42.f:35.f},
                      .63f,Piston,flank,{},1,1.24f);
            }
            break;
        }
        case 8: // Four twin pods. The inboard intakes sit further forward.
            for(float pair:{-3.f,3.f}){
                r.add({s*67+pair,-9.5f,12},2.84f,Jet,0,{},1,1.54f);
                r.add({s*117+pair,-14,-24},2.84f,Jet,0,{},1,1.54f);
            }
            break;
        case 10:r.add({s*6,-3,19},.48f,Piston,s);break;
        case 11:r.add({s*5.09f,-1,31},.47f,Piston,s,{0,0,-2.28f},6);break;
        case 12:for(float flank:{-1.f,1.f})
            r.add({s*32+flank*3.51f,-2,54},.48f,Piston,flank,{0,0,-2.28f},6);
            break;
        case 14:r.add({s*27,-8.5f,-31},3.03f,Jet);break;
        case 16:r.add({s*8.19f,1,38},.87f,Piston,s);break;
        case 17:r.add({s*4.1f,1,34},.44f,Piston,s,{0,0,-1.68f},6);break;
    }
    return r;
}
inline float demand(const Wake& w,powerfx::Kind kind,float speed){
    // No analogue AI throttle in these snapshots. Average a short run of
    // flight samples to avoid chasing quantised position changes.
    const bool piston=kind==powerfx::Piston;
    float cruise=piston?(w.slot==10?51.f:w.slot==6||w.slot==7?118.f:163.f):w.slot==8?165.f:276.f;
    float guessed=std::clamp(.34f+.66f*speed/cruise,.34f,1.f);
    float throttle=w.throttle<0?guessed:w.throttle;
    if(kind!=powerfx::Burner)return throttle;
    // 0.76 is the dry/reheat boundary in the common visual response.
    // Read DS:F0BC bit 0 directly. A dry engine at 100% stays dry.
    if(w.pilot)return w.reheat?.78f+.22f*throttle:.755f*throttle;
    float threshold=w.throttle<0?.87f:.95f;
    return throttle<=threshold?.755f*throttle/threshold:
            .76f+.24f*(throttle-threshold)/(1-threshold);
}
inline void draw(vc::Scene& scene,const Wake& w){
    if(!w.model||w.slot<0||w.slot>=18||w.count<2||w.throttle==0)return;
    uint16_t source=0;
    if(!w.seated){
        const auto end=scene.tracks.end();
        auto t=std::find_if(scene.tracks.begin(),end,[&](const vc::Track& a){return a.id==w.id&&a.first<a.end;});
        if(t==end)return;
        if(t->first<65535)source=uint16_t(t->first+1);
    }
    const auto rig=mounts(w.slot,w.seated);
    if(!rig.count)return;
    const auto& now=w.back(0);
    const auto& past=w.back(std::min(9u,w.count-1));
    float speed=std::sqrt(square(shift(now.centre,past.centre,-1)))*256.f/std::max(1u,now.tick-past.tick);
    auto kind=rig.ports[0].kind;
    float throttle=demand(w,kind,speed);
    // The low-speed exhaust stream still leaves a stationary nozzle.
    // Wind transport and entrainment are handled by the common emitter.
    float wash=std::max(0.f,(kind==powerfx::Piston?15.f:70.f)-speed)*(.5f+.5f*throttle);
    nativeair::detail::Wake history{};
    history.head=unsigned(history.samples.size()-1);
    history.count=std::min(w.count,history.head+1);
    for(unsigned i=0;i<history.count;++i){
        const auto& sample=w.back(i);
        auto& d=history.samples[history.head-i];
        float age=(now.tick-sample.tick)/256.f;
        auto at=shift(sample.centre,sample.forward,-wash*age/(1+.33f*age));
        d.frame={at,sample.right,sample.up,sample.forward};d.tick=sample.tick;
    }
    nativeair::detail::Draw pass{scene};
    powerfx::emit(pass,history,now.tick,throttle,true,w.seated,source,w.id,rig,w.seated?1.f:w.scale);
}
} // engines
