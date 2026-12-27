// Aeroplane wakes and debris at the point of a ground strike.
// Read-only renderer for Flight Deck. GPL-2.0-or-later.
#pragma once
#include "power.h"
#include "gun_fire.h"
namespace fragments {
struct Wake {
    struct Sample {
        unsigned tick=0;
        Point centre{},right{},up{},forward{};
        float strength=0;
    };
    std::array<Sample,192> knots{};
    unsigned id=0,seen=0,count=0,head=0;
    bool pilot=false,seated=false,reheat=false;
    float throttle=-1; // AI power is estimated from path speed.
    int slot=-1;
    float scale=1;
    const traffic::Aircraft* model=nullptr;
    float span=0;
    const Sample& back(unsigned i)const{return knots[(head+knots.size()-i)%knots.size()];}
};
// The pilot has a reserved slot. The renderer never allocates more wakes
// in response to the number of objects in the mission.
static std::array<Wake,65> wakes; // fragments::State can track 64 aircraft
static std::array<Wake,32> formationWakes;
static void clearWakes(){
    for(auto& w:wakes)w.id=0;
    for(auto& w:formationWakes)w.id=0;
}
static bool wingtip(Wake& w,const uint8_t* d,unsigned md){
    auto model=traffic::identify(d,md);
    const int exponent=int8_t(d[md+12]);
    if(!model||exponent< -8||exponent>8)return false;
    w.model=model;w.slot=model->texture-10;
    if(w.slot<0||w.slot>=18)return false;
    // The highest detail sets trail length across level transitions.
    // Each display mesh supplies its own actual chord and outlet.
    const float scale=w.scale=std::ldexp(.3048f,exponent);
    for(int level=2;level>=0;--level){
        const auto& points=model->levels[level].vertices;
        if(points.empty())continue;
        for(auto p:points)w.span=std::max(w.span,p.x*scale);
        return w.span>=2&&w.span<140;
    }
    return false;
}
static float dotWing(Point p,Point v){return p.x*v.x+p.y*v.y+p.z*v.z;}
static void appendWake(Wake& w,unsigned tick,Point p,const Burst& axes,float load){
    const auto& last=w.back(0);
    float strength=0;
    if(w.count){
        const unsigned elapsed=tick-last.tick;
        if(!elapsed)return;
        float dt=elapsed/256.f;
        Point delta=shift(p,last.centre,-1);
        float speed=std::sqrt(square(delta))/dt;
        if(elapsed>40||speed>850)w.count=0;
        else{
            if(!w.pilot&&w.count>=8){
                // For AI use two consecutive measured path segments.
                // Project normal acceleration and gravity on local lift.
                // Reject jumps, teleports and changes in speed alone.
                const auto& mid=w.back(3);const auto& start=w.back(7);
                float t1=(mid.tick-start.tick)/256.f,t2=(tick-mid.tick)/256.f;
                auto a=shift(mid.centre,start.centre,-1),b=shift(p,mid.centre,-1);
                float da=std::sqrt(square(a)),db=std::sqrt(square(b));
                if(da>2&&db>2&&t1>.02f&&t2>.02f&&t1+t2<.65f){
                    float v1=da/t1,v2=db/t2;
                    Point bend=shift(shift({},b,1/db),a,-1/da);
                    if(std::abs(v1-v2)<.18f*(v1+v2)&&square(bend)<.04f)
                        load=dotWing(bend,axes.up)*(v1+v2)/((t1+t2)*9.81f)+axes.up.y;
                    if(load>14.f)load=0;
                }
            }
            float pull=std::clamp((load-3.05f)/3.5f,0.f,1.f);
            // AI aircraft have no HUD load sample. Use bank as an
            // additional visual cue, even before the bend estimate settles.
            if(!w.pilot){
                float bank=std::clamp((std::abs(axes.right.y)-.37f)*1.82f,0.f,1.f);
                pull=std::max(pull,bank*bank*(3-2*bank));
            }
            // The slow L-5 observer cruises below the fighter threshold.
            float airflow=w.slot==10?std::clamp((speed-25.f)/23.f,0.f,1.f)
                                    :std::clamp((speed-68.f)/61.f,0.f,1.f);
            float level=pull*airflow;
            float relax=level>last.strength?.088f:.125f;
            strength=last.strength+(level-last.strength)*(1-std::exp(-dt/relax));
            if(strength<.012f)strength=0;
        }
    }
    w.head=(w.head+1)%w.knots.size();
    w.count=std::min(unsigned(w.knots.size()),w.count+1);
    auto& sample=w.knots[w.head];sample.tick=tick;sample.centre=p;sample.strength=strength;
    sample.right=axes.right;sample.up=axes.up;sample.forward=axes.forward;
}
static void wakeSample(const uint8_t* d,const uint8_t* object,unsigned id,bool player,const uint8_t* live){
    Wake* match=player?&wakes[0]:nullptr;
    if(!player){
        for(unsigned i=1;i<wakes.size();++i){
            auto& w=wakes[i];
            if(w.id==id){match=&w;break;}
            if(!match&&(!w.id||state.clock-w.seen>1))match=&w;
        }
    }
    if(!match)return;
    auto& w=*match;
    if(w.id!=id||state.clock-w.seen>1){
        w.count=w.head=0;w.id=id;w.pilot=player;
        w.span=0;
    }
    w.seen=state.clock;
    if(!w.span&&!wingtip(w,d,id>>16)){w.span=0;return;}
    w.seated=player&&!(object[2]&1);
    // Paged model data need not contain the latest clock or HUD load.
    if(live)d=live;
    w.throttle=player?std::min(1.f,word(d+0xf035)*.01f):-1.f;
    w.reheat=player&&(d[0xf0bc]&1)!=0;
    // DS:F0D2 is the DOS flight clock in 1/256 second units. A new
    // render of the same instant adds no length to a trail.
    const unsigned tick=unsigned(position(d+0xf0d2));
    const Point p=centre(object);
    Burst axes;
    orient(axes,object,p,player,0);
    // DS:F06E is the signed load in 1/256 g.
    appendWake(w,tick,p,axes,player?traffic::shortValue(d+0xf06e)/256.f:0.f);
}
#include "wingflow.h"
#include "hybrid_power.h"
// The short pressure cloud lives on the moving wing. The long wake
// below is reconstructed exclusively from the history of the outer cap.
static bool drawFlow(vc::Scene& scene,const Wake& w,float distance){
    using namespace flow;
    if(w.slot<0||w.slot>=18||!w.model||!w.count||(w.seated&&w.slot>=6))return false;
    int lod=2;uint16_t source=0;
    bool visible=false;
    if(!w.seated){
        for(const auto& track:scene.tracks)if(track.id==w.id&&track.first<track.end){
            visible=true;
            if(track.first<65535)source=uint16_t(track.first+1);
            if(track.level>=0&&track.level<=2)lod=track.level;
            break;
        }
        if(!visible)return false;
    }
    auto& out=w.seated?scene.seatVapour:scene.faces;
    const auto& latest=w.back(0);
    const Space space{scene,latest,w.seated};
    const fleet::detail::Aircraft cabin(out,w.seated?cabinId[w.slot]:51);
    bool close=w.seated||distance<850.f*850.f;
    float nearFade=w.seated?1.f:std::clamp((850.f-std::sqrt(distance))/230.f,0.f,1.f);
    float power=std::sqrt(latest.strength);
    float clock=(latest.tick%8192u)*(.0007669904f); // one cycle per 32 s
    bool live=false;
    for(int wingIndex=0;wingIndex<2;wingIndex++){
        Surface wing(cabin,w,lod,wingIndex);
        if(!wing.valid)continue;
        const float reach=wing.span,side=wing.sign;
        const float phase=clock*42+side*.42f;
        // The veil blooms at a higher load and clears before the tip
        // trail. It has no connection to either vortex centreline.
        if(close)upper(out,space,wing,w.slot,nearFade*std::clamp((power-.29f)/.71f,0.f,1.f),phase,source);
        const Point tipPoint=wing.outlet(w.slot,lod);
        const float core=reach*(.015f+.009f*power);
        std::array<Knot,108> tube,whorl;
        unsigned count=0;
        // Preserve the generous trail length after changing to the much
        // smaller wing seen by the seated pilot. Let it expand gradually.
        const float limit=std::min(w.span,18.f)*(w.pilot?20.5f:27.f);
        const unsigned stride=distance>1100.f*1100.f?4:distance>350.f*350.f?2:1;
        float path=0,last=-1000;
        for(unsigned n=0;n<w.count&&count+4<tube.size();++n){
            const auto& q=w.back(n);
            float age=(latest.tick-q.tick)/256.f;
            if(n){
                float ds=std::sqrt(square(shift(q.centre,w.back(n-1).centre,-1)));
                if(ds>80)break;
                path+=ds;
            }
            float t=std::min(1.f,std::max(path/limit,age/4.5f));
            if(n>1&&n+1<w.count&&t<1&&path-last<limit*stride/87.f)continue;
            last=path;
            float fade=(1-t*t)*(1-t*t);
            float strength=std::sqrt(q.strength);
            float fresh=std::clamp(1.f-age/.18f,0.f,1.f);
            uint8_t follow=uint8_t(255*fresh*fresh*(3-2*fresh)+.5f);
            float broad=1-std::exp(-6.1f*t);
            // Roll-up starts outside the trailing edge. Keep the fresh
            // core straight, then let the two wakes drift down and in.
            float spin=clock*8-age*.82f+side*.31f;
            auto relative=shift(shift(q.centre,latest.centre,-1),rotate(q,tipPoint),1);
            float mature=broad*broad;
            relative=shift(relative,q.right,reach*mature*(.019f*std::sin(spin*2)-side*.058f));
            relative=shift(relative,q.up,-reach*mature*.066f);
            relative.y-=age*(.76f+.18f*std::sin(spin*2));
            float spread=std::min(w.span,18.f)*(w.pilot?.32f:.38f)*broad*
                         (.51f+.49f*strength)*(w.seated?.42f+.58f*broad:1.f);
            float r=core+spread;
            Knot k{n?space.project(relative):space.local(tipPoint),r,strength*fade*222,
                   .35f*std::sin(phase)+path*.093f,follow};
            // A faint spiral rides the expanding cone. Mirrored lateral
            // offsets produce opposite rotation without moving the core.
            // Its radius falls to zero at the actual release point.
            Knot thread=k;
            if(close){
                float turn=clock*31-21.f*t-7.5f*broad;
                // Looking back down a wake from the seat compresses the
                // far turns into a few pixels. Let that wisp blend back
                // into the core while the near end still rolls up.
                float radius=spread*(w.seated?.49f*std::exp(-6.f*t):.77f);
                auto coil=shift(relative,q.right,side*radius*std::cos(turn));
                coil=shift(coil,q.up,radius*std::sin(turn));
                if(n)thread.p=space.project(coil);
                thread.width=r*(w.seated?.23f:.29f);
                thread.alpha=k.alpha*.64f*nearFade*strength*(w.seated?std::max(0.f,1-2.7f*t):1.f);
            }
            // At jet speeds the first flight step can cover several
            // chords. Start both strands tangent to the slipstream.
            if(n==1&&path>.24f*reach){
                auto guide=space.local(shift(tipPoint,{0,0,1},-std::min(.38f*path,.6f*reach)));
                for(int i=1;i<=3;i++){
                    float f=.25f*i;
                    auto join=[&](const Knot& a,const Knot& b){
                        return Knot{mix(mix(a.p,guide,f),mix(guide,b.p,f),f),
                                    a.width+(b.width-a.width)*f,a.alpha+(b.alpha-a.alpha)*f,
                                    a.phase+(b.phase-a.phase)*f,uint8_t(255+(follow-255)*f)};
                    };
                    tube[count]=join(tube[0],k);
                    if(close)whorl[count]=join(whorl[0],thread);
                    ++count;
                }
            }
            tube[count]=k;
            if(close)whorl[count]=thread;
            ++count;
            live|=k.alpha>3;
            if(t>=1)break;
        }
        if(live){
            ribbon(out,tube.data(),count,source,0xdcedff);
            if(close)ribbon(out,whorl.data(),count,source,0xd1e7fa);
        }
    }
    return live;
}

// The world track owns visibility and detail, including non-flyable
// aircraft. Decimate by range in drawFlow, never by scene list order.
static void drawTrail(vc::Scene& scene,const Wake& w){
    if(!w.id||w.seen!=state.clock||w.count<2||(w.pilot&&traffic::separation.lost))return;
    const float distance=square(camera(scene,w.back(0).centre));
    if(distance>6300.f*6300.f)return;
    if(distance<=4300.f*4300.f)engines::draw(scene,w);
    for(unsigned i=0;i<w.count&&w.back(0).tick-w.back(i).tick<=1152;++i){
        if(w.back(i).strength>.005f){drawFlow(scene,w,distance);break;}
    }
}
static void drawWakes(vc::Scene& scene){
    for(const auto& w:wakes)drawTrail(scene,w);
}
// One plume per actual surface impact. The game often supplies two
// coincident flash slots, or leaves the crater long after the flash.
static void dirt(vc::Scene& scene){
    Point used[8]{};unsigned count=0;
    for(const auto& f:state.flashes){
        if(!f.slot||!f.ground||f.age>=35||count>=8)continue;
        auto at=f.at;at.y=f.soil;
        if(square(camera(scene,at))>5000.f*5000.f)continue;
        bool duplicate=false;
        for(unsigned i=0;i<count;++i)if(square(shift(at,used[i],-1))<1){duplicate=true;break;}
        if(duplicate)continue;
        used[count++]=at;
        float t=f.age/35.f,fade=1-t;
        for(unsigned i=0;i<13;++i){
            unsigned seed=f.slot*59+i*937;
            float r=sample(seed),v=sample(seed+1),angle=i*2.39996f+sample(f.slot);
            Point direction={std::cos(angle),0,std::sin(angle)};
            auto c=shift(at,direction,(.64f+7.f*t)*(.24f+r));
            c.y+=.45f+(.75f+v*5.5f)*std::sqrt(t);
            float width=(.63f+v*.71f)*(1+t*2.6f);
            Point lift=shift({0,1,0},direction,.45f+.36f*r);
            puff(scene,c,lift,width,width*(1.55f+.7f*r),i%3?0x986f4b:0xb6986a,
                 (124.f+60.f*v)*fade);
        }
        // Short ricochets and slower dark clods start at the ground,
        // then disappear on their return instead of leaking below it.
        for(unsigned i=0;i<31;++i){
            unsigned seed=f.slot*113+i*37;
            bool hot=i<19;
            float t0=f.age+.5f;
            float life=(hot?7.f:14.f)+sample(seed)*10.f;
            if(t0>=life)continue;
            float u=t0/life,angle=sample(seed+1)*6.28318531f;
            float radial=(hot?8.f:5.f)*(.55f+sample(seed+2));
            Point dir={std::cos(angle),0,std::sin(angle)};
            auto p=shift(at,dir,radial*u);
            float h=(hot?1.1f:2.25f)*(.38f+sample(seed+3));
            p.y+=.07f+4.f*u*(1-u)*h;
            auto motion=shift({0,4.f*(1-2*u)*h,0},dir,radial);
            if(hot)ember(scene,p,motion,.5f+1.15f*sample(seed+4),1-u);
            else chip(scene,p,.09f+.13f*sample(seed+5),angle+t0*.54f,.57f,0);
        }
    }
}
}

