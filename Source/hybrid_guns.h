// Flight Deck. Real DOS discharges, visual effects only. GPL-2.0-or-later.
#pragma once
namespace fragments::guns {
using namespace nativeair::detail;
using gunfx::Rig;
struct Shot {
    rack::Discharge event;
    Volley volley;
    int model=-1;
    float scale=0,metres=0;
};
static std::array<Shot,128> history{};
static unsigned head=0,now=0;
static bool trace=false;
inline Frame frame(const Wake::Sample& s){return {s.centre,s.right,s.up,s.forward};}
inline float displayScale(int model,float meshScale){
    // Physical size of a metre in the enlarged DOS exterior meshes.
    constexpr float span[]={5.64f,5.255f,5.66f,5.04f,5.85f,3.58f,15.82f,21.55f,28.18f,5.325f,5.5f,4.93f,8.125f,4.665f,6.265f,4.82f,6.22f,5.f};
    constexpr float points[]={75,69,73,61,84,47,104,135,178,67,70,64,110,59,79,78,84,61};
    return meshScale*points[model]/span[model];
}
// Position fixed guns relative to the actual wing leading edges. Seated
// coordinates are in metres from the pilot eye. Outside positions use
// the source mesh units and the same scale exponent as traffic::append.
inline Rig stations(int model,float meshScale,bool seat,int bank,V aim,bool player){
    Rig r;
    if(model<0||model>=18||(seat&&model>=6)||model==10)return r;
    float factor=seat?1.f:meshScale/displayScale(model,meshScale);
    auto gun=[&](V p,float mm,bool eject=true,V dir={0,0,1},float bottom=.16f){
        p=p*factor;
        r.ports[r.count++]={p,p-V{0,bottom,.87f},mm,eject,unit(dir)};
    };
    auto paired=[&](float x,float y,float z,float mm,bool eject=true,float bottom=.16f){
        for(float s:{-1.f,1.f})gun({s*x,y,z},mm,eject,{0,0,1},bottom);
    };
    if(model==0||model==1||model==16||model==11||model==13){
        const int n=model==0?3:model==1?2:model==16?4:1;
        for(int j=0;j<n;j++){
            if(model==1&&(bank>1||(player&&j!=bank)))continue;
            if(model==11&&bank)continue;
            float t=model==0?.314f+.044f*j:model==1?.314f+.132f*j:model==16?.329f+.029f*j:model==11?.401f:.203f;
            float bore=model==0||model==16?12.7f:model==13?30.f:20.f;
            if(seat){
                Faces dummy;
                fleet::detail::Aircraft cabin(dummy,model?90:51);
                auto p=cabin.skin(1,t,0);
                paired(p.x,p.y-.017f,p.z+.091f-.012f*j,bore,model!=1||j==0);
            }else{
                V root,tip;
                switch(model){
                case 0:root={14,-4,12};tip={74,2,5};break;
                case 1:root={4,-3,16};tip={67,6,9};break;
                case 16:root={8,1,38};tip={81,7,34};break;
                case 11:root={5,-7,16};tip={55,0,14};break;
                default:root={8,0,10};tip={57,0,-13};break;
                }
                auto p=nativeair::detail::mix(root,tip,(t*tip.x-root.x)/(tip.x-root.x));
                paired(p.x,p.y,p.z+(model==0?.45f:1.f),bore,model!=1||j==0);
            }
        }
        if(model==1&&bank==2){
            if(seat)paired(.208f,-.376f,2.39f,13,true,.77f);
            else paired(2.7f,11.6f,25.f,13,true,1.13f);
        }
        if(model==11&&bank==1)paired(2.25f,5.3f,30,7.92f,true,.97f);
        return r;
    }
    switch(model){
    case 2:
        for(int j=0;j<3;j++)if(seat)paired(.424f,-.545f-.097f*j,2.704f-.129f*j,12.7f,true,.47f-.08f*j);
        else paired(5.48f+.7f*j,-2.2f-2.07f*j,49.f-2.84f*j,12.7f,true,.65f-.14f*j);
        break;
    case 3:case 15:
        if(seat){
            if(bank==0)gun({.329f,-.847f,2.8f},37);
            else {gun({-.32f,-.852f,2.68f},23);gun({-.185f,-.913f,2.52f},23);}
        }else{
            float z=model==3?55.f:48.f;
            if(bank==0)gun({4.16f,-7.17f,z+3.1f},37);
            else {gun({-4.14f,-7.17f,z+1.2f},23);gun({-2.2f,-8.2f,z-.15f},23);}
        }
        break;
    case 4:gun(seat?V{0,-1.07f,4.54f}:V{0,-6.9f,89},20,false);break;
    case 5:
        if(seat)paired(.059f,-1.07f,.34f,23);
        else paired(.76f,-7.47f,43,23);
        break;
    case 9:gun({-6.6f,-8.2f,84},20,false);break;
    case 12:
        if(bank==2)gun({0,14,7},7.92f,false,aim.z<0?aim:V{0,.455f,-1});
        else if(bank==0)paired(2.25f,-4,73,20);
        else for(float x:{1.15f,2.6f})paired(x,2.23f,77,7.92f,true,.68f);
        break;
    case 14:for(float x:{1.36f,3.37f})paired(x,1.66f,44-x,30,true,.66f);break;
    case 17:gun(bank?V{-2.01f,7.42f,33}:V{0,4,44.3f},bank?12.7f:20.f,false);break;
    case 6:case 7:case 8:{
        // A projectile reports its initial direction, not turret ID.
        // Choose a plausible mount in that hemisphere.
        bool b17=model==6;
        if(model==8){
            for(float y:{-1.f,-3.3f})for(float s:{-1.f,1.f})gun({s*1.22f,y,-186},12.7f,false,aim.z<0?aim:V{0,0,-1});
        }else if(aim.z<-.74f){
            for(float s:{-1.f,1.f})gun({s*1.25f,b17?4.f:5.f,b17?-78.f:-106.f},12.7f,!b17,aim);
        }else if(b17&&std::abs(aim.x)>.62f&&std::abs(aim.y)<.41f){
            gun({aim.x<0?-9.f:9.f,1,-28},12.7f,false,aim);
        }else if(b17&&aim.z>.75f)gun({0,1,69},7.62f,false,aim);
        else{
            bool top=aim.y>=0;
            V base={0,(top?1.f:-1.f)*(b17?10.f:12.f),b17?(top?36.f:-18.f):(aim.z>=0?52.f:-40.f)};
            for(float s:{-1.f,1.f})gun(base+V{s*1.42f,0,0}+aim*5.4f,12.7f,b17&&!top,aim);
        }
        break;
    }
    }
    return r;
}
inline const Wake* find(unsigned id){
    for(const auto& w:wakes)if(w.id==id&&w.seen==fragments::state.clock&&w.count&&w.slot>=0&&w.slot<18)return &w;
    return nullptr;
}
inline void draw(vc::Scene& scene){
    Draw pass{scene};
    size_t start=scene.faces.size();
    for(unsigned j=0;j<history.size();++j){
        const auto& s=history[(head-1-j)%history.size()];
        if(!s.volley.active||seconds(now-s.volley.tick)>=gunfx::burn::caseLife)continue;
        auto& e=s.event;
        auto w=find(e.source);
        bool pilot=w&&w->pilot;
        bool seat=pilot&&w->seated;
        if(pilot&&traffic::separation.lost)continue;
        if(!seat&&scene.faces.size()-start>3600)continue;
        auto current=w?frame(w->back(0)):s.volley.frame;
        float range=length3(pass.project(current.at));
        if(!seat&&range>2300)continue;
        uint16_t source=0;
        if(!seat)for(const auto& t:scene.tracks)if(t.id==e.source&&t.end>t.first&&t.first<65535){
            source=uint16_t(t.first+1);break;
        }
        auto rig=stations(s.model,s.scale,seat,e.bank,e.direction,pilot);
        gunfx::emit(pass,rig,s.volley,current,now,seat?1.f:s.metres,seat,source,e.source);
    }
}
}
namespace fragments {
static void collectGuns(unsigned tick,bool reset){
    using namespace guns;
    if(reset||tick-now>128){
        for(auto& s:history)s.volley.active=false;
        head=0;
    }
    now=tick;
    for(auto& e:rack::notices){
        if(!e.source)continue;
        auto w=find(e.source);
        if(w&&tick-e.tick<=40){
            auto& cur=w->back(0);
            auto& old=w->back(std::min(w->count-1,4u));
            auto delta=shift(cur.centre,old.centre,-1);
            auto velocity=shift({},delta,256.f/std::max(1u,cur.tick-old.tick));
            if(square(velocity)>850.f*850.f)velocity={};
            auto& shot=history[head++%history.size()];
            shot.event=e;shot.scale=w->scale;shot.metres=displayScale(w->slot,w->scale);shot.model=w->slot;
            shot.volley={frame(cur),velocity,tick,e.tick^e.key,true};
            if(trace){
                static std::ofstream log("gunfire.csv");
                if(!log.tellp())log<<"tick,source,plane,player,weapon,bank,seat,ports,scale\n";
                log<<tick<<','<<e.source<<','<<w->slot<<','<<w->pilot<<','<<e.weapon<<','<<e.bank<<','<<w->seated<<','
                    <<stations(w->slot,w->scale,w->seated,e.bank,e.direction,w->pilot).count<<','<<shot.metres<<'\n';
            }
        }
        e={};
    }
}
}

