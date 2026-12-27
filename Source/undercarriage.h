// Flight Deck retractable undercarriage, GPL-2.0-or-later.
// Pivots, wheel positions and sizes measured in the original detailed
// models. The game switches its silhouette instantly. Door travel, leg
// rotation, hub relief and the hydraulic timing are presentation only.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace undercarriage {
using V=vc::Point;
using Colour=uint32_t;
struct Leg {V pivot,hub;float radius;};
struct Fit {Leg main,aux;float half;bool tail,twin;};
// These identifiers describe undercarriage only. They never index skins.
enum Airframe {Fortress=16,Superfortress,Stratofortress,Thunderchief,Sentinel,
               Bf109,Bf110,Komet,Schwalbe,MiG17,Thunderbolt,Yak9};
inline const Fit& layout(int model){
    static constexpr Fit plans[]={
        {{{25,-3,7},{24,-18,4},3.65f},{{0,-1,-72},{0,-4.4f,-75},1.85f},76,true,false},
        {{{26,0,9},{21,-17,16.5f},4.25f},{{0,0,-66},{0,-3.2f,-68},1.75f},70,true,false},
        {{{21,-9.5f,-7},{19,-24,-5},4.2f},{{0,-14,29},{0,-24,33},3.95f},73,false,false},
        {{{31,-1,2},{31,-18,6.5f},4.35f},{{0,-9,36},{0,-17.5f,40.5f},3.9f},61,false,false},
        {{{34,-3,-49},{34,-21.5f,-41},5.35f},{{0,-5,30},{0,-21.5f,35},4.8f},84,false,true},
        {{{25,-2,-2},{23,-15.5f,5.5f},3.65f},{{0,-6,76},{0,-15.5f,80},3.65f},48,false,false},
        // AI models in 1A.LIB. Measure nacelles, fuselage and wing chords
        // in each PNT's coordinates. Wheel stations are estimates except
        // on the L-5, whose three fixed wheel silhouettes give the hubs.
        {{{20,-5,37},{20,-15,41},4.3f},{{0,-1,-64},{0,-5,-65},1.65f},104,true,false},
        {{{26.5f,-4,22},{26.5f,-19,19},4.5f},{{0,-8,62},{0,-20.4f,64},3.1f},135,false,true},
        {{{4,-22,46},{4,-34,46},4.35f},{{153,-6,-54},{153,-36.1f,-54},2.25f},178,false,false},
        {{{25,-1,-18},{26,-27,-12},5.f},{{0,-14,60},{0,-28.3f,64},3.7f},67,false,true},
        {{{8,-6,6},{12,-14,6},2.3f},{{0,-2,-47},{0,-7,-47},1.1f},64,true,false},
        {{{6,-6,10},{13,-21,15},4.1f},{{0,2,-62},{0,-3.5f,-64},1.75f},64,true,false},
        {{{32,-8,37},{32,-24,42},5.2f},{{0,-1,-77},{0,-7.4f,-80},2.15f},110,true,false},
        // Komet uses a sprung runner. Its main station marks the skid.
        {{{0,-8,4},{0,-15,4},1.6f},{{0,-7,-42},{0,-10,-42},1.7f},59,true,false},
        {{{15,-4,-13},{15,-20,-11},4.75f},{{0,-4,29},{0,-20.9f,32},3.85f},79,false,false},
        {{{31,-.8f,-10},{31,-19,-5},4.3f},{{0,-8,33},{0,-19.6f,38},3.7f},78,false,false},
        {{{32,4,23},{33,-16,29},5.f},{{0,7,-55},{0,0,-58},2.f},84,true,false},
        {{{21,-1.5f,10},{20,-17,13},4.1f},{{0,-1,-45},{0,-6,-46},1.55f},61,true,false}
    };
    static_assert(sizeof plans/sizeof *plans==Yak9-9);
    return plans[model-10];
}
// Remove the old flat wheel polygons and line struts. In particular,
// leave the neighbouring Phantom and Fishbed exhaust groups intact.
inline bool stock(int model,unsigned i){
    switch(model){
        case 10:return (i>=56&&i<=63)||i==75;
        case 11:return (i>=32&&i<=38)||(i>=41&&i<=46);
        case 12:return (i>=53&&i<=59)||(i>=70&&i<=75)||i==86;
        case 13:return (i>=36&&i<=40)||i==42||i==43||(i>=54&&i<=56);
        case 14:return (i>=49&&i<=53)||(i>=59&&i<=61);
        case 15:return (i>=48&&i<=56)||i==62;
    }
    return false;
}
inline V offset(V a,V b,float k){return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k};}
inline V diff(V a,V b){return offset(a,b,-1);}
inline V between(V a,V b,float k){return offset(a,diff(b,a),k);}
inline V normal(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V axis(V v){return offset({},v,1.f/std::sqrt(std::max(.000001f,v.x*v.x+v.y*v.y+v.z*v.z)));}
inline Colour shade(Colour c,float n){
    unsigned out=0;
    for(int i=0;i<24;i+=8)out|=unsigned(std::min(255.f,((c>>i)&255)*n))<<i;
    return out;
}
inline float smooth(float k){
    k=std::clamp(k,0.f,1.f);return k*k*(3.f-2.f*k);
}
struct Travel {
    unsigned key=0,tick=0;
    float amount=0;
    void update(unsigned id,unsigned time,bool down){
        float target=down?1.f:0.f;
        unsigned elapsed=time-tick;
        if(!key||key!=id||elapsed>256)amount=target;
        else{
            // DOS flight time runs at 256 units per second. A pause or
            // a second eye never advances the mechanism. Reversal starts
            // at the actual intermediate position.
            float step=elapsed/(256.f*(down?1.45f:1.32f));
            amount+=std::clamp(target-amount,-step,step);
        }
        tick=time;key=id;
    }
};
// For aircraft without a private gear switch, follow measured movement
// just above the airfield. Hysteresis keeps a single low pass at speed
// from dropping the wheels. This estimate never feeds the simulation.
struct OtherGear {
    struct Sample {Travel travel;V point{};bool down=false;};
    std::array<Sample,48> slots{};
    float sample(unsigned id,unsigned tick,V at,float clearance=0){
        if(!id)return 0;
        Sample* use=nullptr;
        for(auto& s:slots){
            if(s.travel.key==id){use=&s;break;}
            if(!use&&(!s.travel.key||tick-s.travel.tick>256))use=&s;
        }
        if(!use)return at.y>=-.5f&&at.y<=3.f+clearance?1.f:0.f;
        auto& s=*use;
        const unsigned elapsed=tick-s.travel.tick;
        if(s.travel.key!=id||elapsed>256){
            s.down=at.y>=-.5f&&at.y<=3.f+clearance;
        }else if(elapsed){
            const auto v=diff(at,s.point);
            const float distance2=v.x*v.x+v.y*v.y+v.z*v.z;
            const float limit=elapsed*(s.down?104.f:84.f)/256.f;
            s.down=at.y>=-.5f&&at.y<=clearance+(s.down?22.f:10.f)&&distance2<limit*limit;
        }
        s.point=at;s.travel.update(id,tick,s.down);
        return s.travel.amount;
    }
};
template<class Transform> struct Builder {
    std::vector<vc::Face>& out;
    Transform convert;
    bool coarse;
    int alpha=255;
    static constexpr float pi=3.141592654f;
    void face(V a,V b,V c,V d,Colour rgb){
        out.push_back({{convert(a),convert(b),convert(c),convert(d)},rgb,0,alpha});
    }
    void rod(V a,V b,float r,Colour colour,int sides=6){
        V h=axis(diff(b,a));
        V x=axis(normal(h,std::abs(h.x)>.7f?V{0,1,0}:V{1,0,0})),y=normal(x,h);
        auto ring=[&](int i){
            float t=2*pi*i/sides;
            return offset(offset({},x,r*std::cos(t)),y,r*std::sin(t));
        };
        V before=ring(0);
        for(int i=1;i<=sides;++i){
            auto next=ring(i);
            face(offset(a,before,1),offset(a,next,1),offset(b,next,1),offset(b,before,1),
                 shade(colour,.86f+.25f*std::cos((i-.5f)*2*pi/sides)));
            before=next;
        }
    }
    void tyre(V centre,V axle,V vertical,float r){
        V tangent=normal(axle,vertical);
        // Radial tyre section. Recess the steel hub inside the sidewall.
        const int n=coarse?8:14;
        auto at=[&](float x,float radius,V spoke){
            return offset(offset(centre,axle,x*r),spoke,r*radius);
        };
        auto spoke=[&](int i){
            float t=i*2*pi/n;
            return offset(offset({},vertical,std::cos(t)),tangent,std::sin(t));
        };
        V a=spoke(0);
        for(int i=1;i<=n;++i){
            V b=spoke(i);
            float light=.85f+.25f*std::cos((i-.5f)*2*pi/n);
            face(at(-.18f,1,a),at(.18f,1,a),at(.18f,1,b),at(-.18f,1,b),shade(0x222326,light));
            for(float side:{-1.f,1.f}){
                auto band=[&](float x,float r0,float y,float r1,Colour paint){
                    if(r1>0)
                        face(at(side*x,r0,a),at(side*y,r1,a),at(side*y,r1,b),at(side*x,r0,b),paint);
                    else
                        out.push_back({{convert(at(side*x,r0,a)),convert(at(side*y,0,a)),
                                        convert(at(side*x,r0,b))},paint,0,alpha});
                };
                if(coarse){
                    band(.18f,1,.28f,.47f,0x191a1e);
                    band(.28f,.47f,.28f,0,0x999c98);
                }else{
                    band(.18f,1,.29f,.87f,shade(0x37383a,light));
                    band(.29f,.87f,.29f,.48f,0x1b1c20);
                    band(.29f,.48f,.22f,.39f,shade(0xd6d4c7,light));
                    band(.22f,.39f,.22f,.18f,i%2?0x777c7c:0x494e50);
                    band(.22f,.18f,.34f,0,shade(0xb4b7ab,light));
                }
            }
            a=b;
        }
    }
    void leg(const Leg& leg,int model,int side,float amount,bool twin,bool tail){
        float ratio=smooth((amount-(side==0?.03f:side<0?.055f:.075f))/.92f);
        if(ratio<.001f)return;
        alpha=int(255*std::min(1.f,ratio*9));
        float extent=leg.radius;
        V pivot=leg.pivot,end=leg.hub;
        if(side){pivot.x*=side;end.x*=side;}
        float theta=(1-ratio)*pi*.498f;
        float c=std::cos(theta),s=std::sin(theta);
        auto spin=[&](V v){
            // Nacelle legs and the B-52 body trucks fold along the body.
            // The 109 and Thunderbolt have outward folding main legs.
            if(side&&model!=Fortress&&model!=Superfortress&&model!=Bf110&&model!=Stratofortress){
                int k=(model==Bf109||model==Thunderbolt)?-side:side;
                return V{c*v.x+k*s*v.y,c*v.y-k*s*v.x,v.z};
            }
            float dir=tail||model==12||model==14||model==Fortress||model==Bf110||
                      model==Superfortress||(model==Stratofortress&&pivot.z>0)?1.f:-1.f;
            return V{v.x,c*v.y-dir*s*v.z,c*v.z+dir*s*v.y};
        };
        // The main gear swings inboard. Nose and tail legs fold along
        // the fuselage. Both the wheel plane and the fairing rotate.
        V hub=offset(pivot,spin(diff(end,pivot)),1);
        V axle=spin({1,0,0}),vertical=spin({0,1,0}),fore=spin({0,0,1});
        float offsetSide=side?side:1.f;
        V foot=offset(hub,axle,twin?0:offsetSide*extent*.39f);
        auto station=[&](float t){return between(pivot,foot,t);};
        rod(pivot,station(.63f),extent*.15f,0x989b97);
        rod(station(.62f),foot,extent*.104f,0xd4d5c6);
        if(!coarse){
            rod(station(.48f),station(.59f),extent*.185f,0x54595c);
            rod(station(.87f),foot,extent*.139f,0x686965);
            auto knee=offset(station(.66f),fore,-.25f*extent);
            rod(station(.54f),knee,extent*.055f,0x6c6e69,4);
            rod(knee,station(.79f),extent*.055f,0x6c6e69,4);
            if(!tail){
                V brace=offset(pivot,{0,0,-1},extent*.99f);
                rod(brace,station(.41f),extent*.07f,0x858b89,5);
            }
        }
        if(side&&model!=Stratofortress){
            // A narrow panel follows the outside of each descending leg.
            V a=offset(station(.045f),axle,side*extent*.26f);
            V b=offset(station(.89f),axle,side*extent*.075f);
            V l=offset(a,fore,-extent*.54f),r=offset(a,fore,extent*.54f);
            V k=offset(b,fore,-extent*.82f),m=offset(b,fore,extent*.8f);
            face(l,r,m,k,model==10||model==11?0x81867d:0xacaea9);
            if(!coarse)rod(l,k,extent*.038f,0x62676a,4);
        }
        if(twin){
            rod(offset(hub,axle,-extent*.61f),offset(hub,axle,extent*.61f),extent*.13f,0x858989);
            for(float t:{-1.f,1.f})tyre(offset(hub,axle,t*.40f*extent),axle,vertical,extent);
        }else{
            rod(hub,foot,extent*.142f,0x787a79);
            tyre(hub,axle,vertical,extent);
        }
    }
    void fixedLeg(Leg leg,int side,float compression){
        if(side){leg.pivot.x*=side;leg.hub.x*=side;}
        leg.hub.y+=leg.radius*.14f*compression;
        rod(leg.pivot,leg.hub,leg.radius*.12f,0x565e55,5);
        if(side)rod(offset(leg.pivot,{0,0,5},1),leg.hub,leg.radius*.09f,0x656e68,4);
        tyre(leg.hub,{1,0,0},{0,1,0},leg.radius);
    }
    void runner(const Fit& fit,float amount){
        float f=smooth(amount);
        const float h=between(fit.main.pivot,fit.main.hub,f).y;
        if(f>.01f){
            alpha=int(255*std::min(1.f,10*f));
            for(float z:{-3.f,8.f})rod({0,-7,z+2},{0,h,z},.41f,0x7b8684,5);
            for(float side:{-1.f,1.f}){
                float x=side*fit.main.radius;
                face({x,h+.7f,-7},{x,h+.7f,12},{x,h,12},{x,h,-7},0x696f69);
            }
            face({-1.6f,h,-7},{1.6f,h,-7},{1.6f,h,12},{-1.6f,h,12},0x3e4242);
            face({-1.6f,h,12},{1.6f,h,12},{1.6f,h+2,16},{-1.6f,h+2,16},0x777b76);
        }
        leg(fit.aux,Komet,0,amount,false,true);
    }
};
template<class Transform>
inline void emit(std::vector<vc::Face>& out,int model,float amount,const Transform& convert,
                 bool distant=false,const Fit* other=nullptr){
    if((amount<=.03f&&model!=Sentinel)||model<10||model>Yak9)return;
    const Fit& fit=other?*other:layout(model);
    Builder<Transform> assembly{out,convert,distant};
    if(model==Sentinel){
        for(int side:{-1,1})assembly.fixedLeg(fit.main,side,amount);
        assembly.fixedLeg(fit.aux,0,amount);
        return;
    }
    if(model==Komet){assembly.runner(fit,amount);return;}
    if(model==Stratofortress){
        Leg aft=fit.main;
        aft.hub.z=aft.pivot.z=-54;
        for(int side:{-1,1}){
            assembly.leg(fit.main,model,side,amount,true,false);
            assembly.leg(aft,model,side,amount,true,false);
            assembly.leg(fit.aux,model,side,amount,false,false);
        }
        return;
    }
    for(int side:{-1,1})assembly.leg(fit.main,model,side,amount,model==Superfortress,false);
    assembly.leg(fit.aux,model,0,amount,fit.twin,fit.tail);
}
}
