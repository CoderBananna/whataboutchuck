// Visual debris for aircraft hits. Read-only, GPL-2.0-or-later.
#pragma once
#include "traffic.h"
#include "fleet.h"
#include <array>
#include <cmath>
#include <algorithm>

namespace fragments {
using vc::Point;
using traffic::word;
using traffic::position;

static Point shift(Point p,Point v,float n){
    return {p.x+n*v.x,p.y+n*v.y,p.z+n*v.z};
}
static float square(Point p){return p.x*p.x+p.y*p.y+p.z*p.z;}
static Point centre(const uint8_t* q){
    constexpr float metre=.3048f/256;
    return {position(q+6)*metre,position(q+10)*metre,position(q+14)*metre};
}
struct Plane {
    unsigned id=0;
    int value=0;
    Point at{};
    int damageAge=120,fire=0;
    const uint8_t* object=nullptr; // dropped before retaining a sample
    unsigned tick=0;
    Point speed{};
    float span=0;
};
struct Burst {
    unsigned id=0;
    int age=0,damage=0;
    bool player=false;
    Point start{},velocity{},right{},up{},forward{};
    float scale=1;
};
struct Flash {
    unsigned slot=0;
    int age=0;
    Point at{};
    bool ground=false;
    float soil=0;
};
struct State {
    std::array<Plane,64> previous{};
    std::array<Burst,12> bursts{};
    std::array<Flash,16> flashes{};
    std::array<Flash,16> exhaust{};
    std::array<Burst,8> fires{};
    unsigned count=0,sequence=0,burning=0,clock=0;
};
static State state;

// Use the measured displacement per game update and the same roll, pitch
// and yaw as the aircraft renderer. No simulation clock or random generator
// is shared with the game.
static void orient(Burst& b,const uint8_t* q,Point at,bool player,int damage){
    constexpr float unit=3.14159265359f/1440;
    float yaw=unit*traffic::shortValue(q+18),pitch=unit*traffic::shortValue(q+20),
          roll=unit*traffic::shortValue(q+22);
    float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),
          cr=std::cos(roll),sr=std::sin(roll);
    b.age=0;b.player=player;b.start=at;b.damage=damage;
    b.right={cy*cr-sy*sp*sr,-cp*sr,sy*cr+cy*sp*sr};
    b.up={cy*sr+sy*sp*cr,cp*cr,sy*sr-cy*sp*cr};
    b.forward={-sy*cp,sp,cy*cp};
    b.scale=(word(q)==0xa552?1.9f:1.f)*(damage>60?1.25f:1.f);
}
static void release(const uint8_t* q,Point at,Point movement,bool player,int damage){
    auto& b=state.bursts[state.sequence%state.bursts.size()];
    orient(b,q,at,player,damage);
    b.id=0xff000000u|((++state.sequence&0xffffu)<<8);
    b.velocity=movement;
}
namespace breakup {
static void begin(unsigned tick,unsigned map,unsigned own);
static void follow(const Plane&,const Plane&);
static void resume(Plane&);
static void finish(const uint8_t*,const uint8_t*);
}
static void clearWakes();
static void collectGuns(unsigned tick,bool reset);
static void trailBegin(unsigned tick,bool reset);
static void trailSource(const uint8_t* q,unsigned slot);
static void wakeSample(const uint8_t* d,const uint8_t* object,unsigned id,bool player,const uint8_t* live=nullptr);

// The player's accumulated damage rises at DS:F1CC. AI aircraft instead
// lose points at object +28. Require consecutive samples of the same
// aircraft. A flak puff near a plane alone is never a reason to shed metal.
static void observe(const uint8_t* ram,const uint8_t* d,const uint8_t* table,unsigned map,unsigned own,bool reset){
    if(reset){state=State{};clearWakes();}
    for(auto& b:state.bursts)if(b.id&&++b.age>=34)b.id=0;
    ++state.clock;
    const unsigned gameTime=unsigned(position(d+0xf0d2));
    trailBegin(gameTime,reset);
    breakup::begin(gameTime,map,own);
    traffic::AirPage pages{ram,d};
    std::array<Plane,64> now{};
    std::array<Flash,16> flashes{};
    std::array<Flash,16> smoke{};
    std::array<Point,64> craters{};
    unsigned count=0,n=0,m=0,nc=0;
    unsigned off=word(d+map+12);
    for(int i=0;off&&off<=0xffe8&&i<2048;++i){
        unsigned slot=off;
        const auto* q=table+slot;
        off=word(q+4);
        unsigned md=word(q);
        bool player=slot==own;
        if((!player&&!(q[2]&1))||!md||md>0xffdc)continue;
        if(md==0x74ae){if(q[3]&128)trailSource(q,slot);continue;}
        if(md==0x59ee&&n<flashes.size()){
            auto name=word(d+md+34);
            if(!name||name>0xfff7||std::memcmp(d+name,"explosio",9))continue;
            Flash f{slot,0,centre(q)};
            // The gun impacts in the original list use a fixed 30 ft
            // flash height. Missile impacts also leave a crater below it.
            int y=position(q+10);
            f.ground=(y>=-256&&y<=256)||y==30*256;
            for(const auto& old:state.flashes)
                if(old.slot==slot&&square(shift(f.at,old.at,-1))<.001f){
                    f.age=old.age+1;f.ground|=old.ground;f.soil=old.soil;break;
                }
            flashes[n++]=f;
            continue;
        }
        if(md==0x52a2&&nc<craters.size()){
            unsigned name=word(d+md+34);
            if(name&&name<=0xfff9&&!std::memcmp(d+name,"crater",7))craters[nc++]=centre(q);
            continue;
        }
        if(md==0x9afa&&m<smoke.size()){
            unsigned name=word(d+md+34);
            if(!name||name>0xfffa||std::memcmp(d+name,"smoke",6))continue;
            Flash f{slot,0,centre(q)};
            for(const auto& old:state.exhaust)
                if(old.slot==slot&&square(shift(f.at,old.at,-1))<1.f){f.age=1;break;}
            smoke[m++]=f;
            continue;
        }
        if(count==now.size()||!(d[md+1]&8)||slot>0xffae||word(q+26)!=slot)continue;
        Plane current{(md<<16)|slot,player?int(word(d+0xf1cc)):int(q[28]),centre(q)};
        current.object=q;
        current.tick=gameTime;
        if(md!=traffic::truckDescriptor&&(!player||d[0xf0ba])){
            const auto* page=pages.data(md);
            // Stop feeding intact-wing vapour and clean exhaust on loss.
            if(page&&(player||current.value>0))wakeSample(page,q,current.id,player,d);
            if(current.value>0&&(md==0xa552||md==0x4e80||md==0x4ed0||md==0x7e3e||md==0x7f7e||md==0x5a62))
                trailSource(q,slot);
        }
        bool tracked=false;
        for(unsigned k=0;k<state.count;++k){
            const auto& old=state.previous[k];
            if(current.id!=old.id)continue;
            const int damage=(current.value-old.value)*(player?1:-1);
            const auto velocity=shift(current.at,old.at,-1);
            const auto ticks=gameTime-old.tick;
            if(!player&&md!=traffic::truckDescriptor&&ticks<=128){
                float limit=8+ticks*(900.f/256.f);
                if(square(velocity)<limit*limit){
                    current.speed=ticks?shift({},velocity,256.f/ticks):old.speed;
                    current.span=old.span;
                    if(!current.span){
                        const auto* page=pages.data(md);
                        const auto* mesh=page?traffic::identify(page,md):nullptr;
                        if(mesh)current.span=mesh->extent*std::ldexp(.3048f,std::clamp(int(int8_t(d[md+12])),-8,8));
                    }
                    unsigned type=word(q+24);
                    if(type&&type<=0xfff2){
                        breakup::follow(current,old);
                        tracked=true;
                    }
                }
            }
            if(square(velocity)<45*45&&(!player||d[0xf0ba])){
                current.damageAge=std::min(120,old.damageAge+1);
                current.fire=std::max(0,old.fire-1);
                if(damage>0&&damage<=512){
                    current.damageAge=0;
                    release(q,current.at,velocity,player,damage);
                }
            }
            break;
        }
        if(!tracked&&!player&&md!=traffic::truckDescriptor)breakup::resume(current);
        // The Phantom can report a fire before (or without) spawning
        // SMOKE.PNT. Keep the existing emitter lit through the warning
        // and let its normal eight-update fade handle the transition.
        constexpr char engineFire[]="ENGINE ON FIRE";
        if(player&&current.value>0&&d[0xf0ba]&&
           !std::memcmp(d+0xba38,engineFire,sizeof engineFire))
            current.fire=std::max(current.fire,8);
        now[count++]=current;
    }
    // SMOKE.PNT also supplies rocket trails. Infer additional fires
    // only when fresh smoke appears right beside a damaged airframe.
    // Emissions on the captured Mustang are roughly 18 updates apart.
    state.burning=0;
    for(unsigned i=0;i<count;++i){
        auto& c=now[i];
        if((c.damageAge<90||c.fire)&&((c.id&65535u)==own||c.value>0)){
            for(unsigned k=0;k<m;++k)if(!smoke[k].age&&square(shift(c.at,smoke[k].at,-1))<81){
                c.fire=27;break;
            }
            if(c.fire&&state.burning<state.fires.size()){
                auto& f=state.fires[state.burning++];
                orient(f,c.object,c.at,(c.id&65535u)==own,0);
                f.id=0xfe000000u|((c.id&65535u)<<8);
                f.age=c.fire;
            }
        }
        c.object=nullptr;
    }
    for(unsigned i=0;i<n;++i){
        auto& f=flashes[i];
        for(unsigned j=0;j<nc;++j){
            auto delta=shift(f.at,craters[j],-1);
            if(std::abs(delta.x)<.2f&&std::abs(delta.z)<.2f&&std::abs(delta.y)<12.f){
                f.ground=true;f.soil=craters[j].y;break;
            }
        }
    }
    breakup::finish(table,d);
    collectGuns(gameTime,reset);
    state.previous=now;state.count=count;state.flashes=flashes;state.exhaust=smoke;
}

static Point camera(const vc::Scene& a,Point p){
    auto v=shift({},a.eastDir,p.x-a.east);
    v=shift(v,a.up,p.y-a.height);
    return shift(v,a.northDir,p.z-a.north);
}
// Cosmetic particle motion is evaluated analytically in game ticks.
// Integer seeds keep both eyes and replays on the same trajectories.
static float sample(unsigned s){
    s=s*747796405u+2891336453u;
    s=((s>>((s>>28u)+4u))^s)*277803737u;
    return ((s^(s>>22u))>>8)*(1.f/16777216.f);
}
static Point cross(Point a,Point b){
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
static Point unit(Point p){
    return shift({},p,1.f/std::sqrt(std::max(.00000001f,square(p))));
}
static Point place(const Burst& b,float x,float y,float z){
    return shift(shift(shift(b.start,b.right,x),b.up,y),b.forward,z);
}
static void track(vc::Scene& a,unsigned id,unsigned first,Point centre){
    if(first<a.faces.size())a.tracks.push_back({id,first,unsigned(a.faces.size()),centre});
}
static Point perpendicular(Point p,Point axis){
    Point v=cross(axis,p);
    if(square(v)<.00001f*square(p))v=cross(std::abs(p.x)<std::abs(p.y)?Point{1,0,0}:Point{0,1,0},p);
    return unit(v);
}
// All puffs occupy world positions. Align their long axes to rising smoke
// or the local airflow, even when looking sideways out of the cockpit.
static void puff(vc::Scene& a,Point world,Point axis,float width,float length,uint32_t colour,float opacity){
    Point p=camera(a,world);
    float distance=std::sqrt(square(p));
    if(distance<.4f)return;
    auto direction=shift(shift(shift({},a.eastDir,axis.x),a.up,axis.y),a.northDir,axis.z);
    auto x=perpendicular(p,direction),y=unit(cross(p,x));
    float side=std::min(1.f,std::sqrt(square(cross(unit(p),unit(direction)))));
    length=width+(length-width)*side;
    float r=std::max(width,length);
    float scale=std::min(1.f,.37f*distance/r);
    opacity*=std::min(1.f,scale*1.65f)*std::min(1.f,(distance-.4f)*1.3f);
    if(opacity<2)return;
    auto corner=[&](float u,float v){
        auto q=shift(shift(p,x,u*width*scale),y,v*length*scale);
        q.u=320*u;q.v=200*v;return q;
    };
    vc::Face f;
    f.texture=7;f.rgb=colour;f.alpha=int(std::min(254.f,opacity));
    f.points={corner(-1,-1),corner(-1,1),corner(1,1),corner(1,-1)};
    a.faces.push_back(std::move(f));
}
// Each ember is tapered along its path. The bright end cools to orange
// then dark red. Limit both length and width as it passes the pilot.
static void ember(vc::Scene& a,Point c,Point path,float size,float heat){
    Point h=camera(a,c);
    const float distance=std::sqrt(square(h));
    if(distance<.4f)return;
    const float width=std::min(distance*.0022f,std::max(distance*.00057f,size*.045f));
    auto v=unit(shift(shift(shift({},a.eastDir,path.x),a.up,path.y),a.northDir,path.z));
    auto x=perpendicular(h,v);
    auto tail=shift(h,v,-std::min(distance*.06f,size));
    vc::Face f;
    f.rgb=heat>.84f?0xfff7cb:heat>.57f?0xffcc53:heat>.28f?0xff7621:0xc14014;
    f.alpha=int(std::min(254.f,heat*530));
    if(f.alpha<2)return;
    f.points={shift(h,x,width),shift(h,x,-width),shift(tail,x,-width*.11f),shift(tail,x,width*.11f)};
    a.faces.push_back(std::move(f));
}
// Irregular strips of torn metal. Their size is bounded by the view angle
// from the pilot as well as by the physical scale of the aircraft.
static void chip(vc::Scene& a,Point centre,float size,float spin,float width,float heat){
    auto p=camera(a,centre);
    float distance=std::sqrt(square(p));
    if(distance<.45f)return;
    size=std::min(.012f*distance,std::max(size,.0006f*distance));
    float k=std::cos(spin),h=std::sin(spin);
    Point along={k,h,.37f*h},across={-.68f*h,.68f*k,.57f};
    auto v=[&](float x,float y){return camera(a,shift(shift(centre,along,size*x),across,size*y));};
    vc::Face f;
    f.rgb=heat>.81f?0xffdb74:heat>.55f?0xf5782a:
          k>.76f?0xf4eada:k<-.48f?0x261f1e:h<0?0x76665b:0x4f5556;
    f.points={v(-1,-width*.36f),v(.62f,-width),v(.95f,width*.42f),v(-.26f,width)};
    a.faces.push_back(std::move(f));
}

// Several interleaved streams form a trailing, flickering flame. The
// warm outer envelope surrounds smaller, newly ignited yellow cores.
static void torch(vc::Scene& a,Point source,Point flow,Point side,Point lift,
                  float size,float clock,float opacity,unsigned seed,int knots){
    for(int i=0;i<knots;++i){
        unsigned k=seed+i*43u;
        float u=sample(k),v=sample(k+1),w=sample(k+2);
        float phase=clock*(.092f+.046f*v)+w;
        float t=phase-std::floor(phase);
        float curl=std::sin(phase*5.63f+v*12.f);
        float power=(1-t)*std::min(1.f,5*t+.27f)*opacity;
        Point p=shift(source,flow,size*(.14f+3.7f*t));
        p=shift(p,side,size*((u-.5f)*.94f+curl*t*.57f));
        p=shift(p,lift,size*((v-.5f)*.75f+1.35f*t*t));
        Point axis=shift(shift(flow,lift,.66f*t),side,curl*.24f);
        float r=size*(.42f+.39f*w)*(1.f-.42f*t);
        puff(a,p,axis,r,2.25f*r,t>.58f?0xa02e12:0xff5715,174*power);
        if(t<.72f)puff(a,p,axis,r*.54f,1.4f*r,t<.32f?0xffef98:0xffac28,237*power);
    }
}

static void burning(vc::Scene& a,const Burst& b){
    float t=float(state.clock%4096);
    float intensity=std::min(1.f,b.age/8.f);
    float side=(b.id&0x100)?1.f:-1.f;
    const float s=b.scale*(b.player?.76f:1.25f);
    auto root=place(b,side*1.65f*b.scale,.24f,b.player?4.7f:1.9f);
    unsigned first=unsigned(a.faces.size());
    Point flow=shift({},b.forward,-1);
    for(unsigned j=0;j<16;++j){
        float n=sample(b.id+j),p=t*(.047f+.013f*n)+j*.618f;
        float f=p-std::floor(p);
        auto c=shift(root,flow,s*(1+14*f));
        c=shift(c,b.up,s*(f*3+.4f*n));
        c=shift(c,b.right,s*((n-.5f)*1.6f+std::sin(t*.21f+f*5.f)*f));
        puff(a,c,flow,(.73f+f)*s,(2.35f+f)*s,j%3?0x302927:0x605750,
             intensity*130*std::sin(3.14159f*f));
    }
    torch(a,root,flow,b.right,b.up,s,t,intensity,b.id,19);
    for(unsigned j=0;j<22;++j){
        float n=sample(b.id+j*7u),p=t*(.08f+.055f*n)+j*.391f;
        float f=p-std::floor(p);
        auto c=shift(shift(shift(root,flow,s*7.6f*f),b.up,s*(n*1.3f+f*.94f)),b.right,s*(sample(j)-.5f)*(1+f));
        ember(a,c,flow,s*(.13f+.61f*n),(1-f)*intensity);
    }
    track(a,b.id,first,b.start);
}

static void burst(vc::Scene& a,const Burst& b){
    const float t=float(b.age),s=b.scale;
    const bool heavy=b.damage>=60;
    const unsigned metal=heavy?100:66,sparks=heavy?59:38;
    // The fragments start with the measured flight velocity. Light
    // pieces lose it first, leaving an expanding cone in the slipstream.
    for(unsigned j=0;j<metal+sparks;++j){
        unsigned k=b.id+j*7u;
        float u=sample(k),v=sample(k+1),w=sample(k+2),r=sample(k+3);
        bool spark=j>=metal;
        float life=spark?6+13*u:14+20*u;
        if(t>=life)continue;
        float drag=spark?.076f+.13f*w:.024f+.075f*w;
        float decay=std::exp(-drag*t),dist=(1-decay)/drag;
        float side=(j&1)?1.f:-1.f;
        auto c=place(b,side*s*(.79f+2.33f*u),s*(v-.29f)*1.38f,
                     b.player?4.55f+2.7f*r:2.67f-5.f*r);
        auto impulse=shift(shift(shift(b.velocity,b.right,side*s*(.025f+.31f*w)),
                           b.up,s*(v-.28f)*.79f),b.forward,(r-.48f)*.8f);
        c=shift(c,impulse,dist);
        c.y-=.0035f*t*t;
        unsigned first=unsigned(a.faces.size());
        if(spark){
            auto path=shift(impulse,b.velocity,b.player?-1.f:0.f);
            path.y-=.007f*t;
            ember(a,c,path,s*(.1f+.63f*r),1-t/life);
        }else{
            float size=s*(b.player?.053f:.31f)*(.17f+.85f*u)*(1-.61f*t/life);
            chip(a,c,size,w*31+t*(.39f+1.04f*v),.13f+.4f*r,j%5?0:1.f-t/life);
        }
        track(a,b.id+j,first,c);
    }
    // Brief patches of flame and soot, including the initial muzzle-like
    // flash. A longer fire needs a separate live smoke observation.
    if(t<(heavy?22.f:14.f)){
        float power=1.f-t/(heavy?22.f:14.f);
        unsigned first=unsigned(a.faces.size());
        auto base=shift(b.start,b.velocity,(1-std::exp(-.035f*t))/.035f);
        auto flow=shift({},b.forward,-1);
        for(int wing=0;wing<2;++wing){
            float side=wing?1.f:-1.f;
            float size=(b.player?.54f:.96f)*s*(heavy?1.32f:1.f);
            auto at=shift(shift(shift(base,b.right,side*(1.55f+.07f*t)*s),
                          b.forward,b.player?5.4f:1.55f),b.up,.21f+.042f*t);
            puff(a,at,b.up,size*(1.5f+.1f*t),size*2.4f,0x372c24,123*power);
            torch(a,at,flow,b.right,b.up,size,t,power,b.id+wing*707u,10);
            if(t<4)puff(a,at,b.up,1.6f*size,1.65f*size,0xffdd74,194*(1-t*.25f));
        }
        track(a,b.id+228,first,base);
    }
}

}
#include "wingwake.h"
#include "hybrid_guns.h"
#include "plumes.h"
#include "airloss.h"
namespace fragments {
static void append(vc::Scene& a,bool terminal,Point crash){
    drawWakes(a);
    fragments::guns::draw(a);
    drawPlumes(a);
    breakup::draw(a);
    dirt(a);
    // EXPLOSIO.PNT contains one point. A near miss makes a flash and
    // smoke at that point, without shedding any aircraft parts.
    if(a.blasts)for(const auto& f:state.flashes){
        if(!f.slot||f.age>=35||(terminal&&square(shift(f.at,crash,-1))<.01f))continue;
        float t=f.age/35.f,r=1.3f+3.8f*std::sqrt(t);
        for(unsigned j=0;j<6;++j){
            float u=sample(f.slot+j),v=sample(f.slot+j+35);
            float angle=u*6.28318f;
            Point c=shift(f.at,{std::sin(angle),v-.18f,std::cos(angle)},r*.77f);
            puff(a,c,{0,1,0},r*.67f,r*(.8f+v*.3f),t+u*.13f<.31f?0xfd7128:0x554d49,137*(1-t));
        }
        if(t<.42f)puff(a,f.at,{0,1,0},r,r,t<.15f?0xffef9c:0xff842f,246*(1-t/.42f));
    }
    for(unsigned i=0;i<state.burning;++i)burning(a,state.fires[i]);
    for(const auto& b:state.bursts)if(b.id)burst(a,b);
}
}



