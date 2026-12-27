// Flight Deck cosmetic control surfaces. GPL-2.0-or-later.
// Vertices come from the user's game. Only split the player's high-detail
// model, in its local frame, before placement in the world.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace traffic {
struct Deflection {float roll=0,pitch=0,rudder=0,flaps=0;};
static Deflection command;
static void controls(float roll,float pitch,float rudder,float flaps){
    auto axis=[](float x){
        return std::isfinite(x)&&std::abs(x)>.005f?std::clamp(x,-1.f,1.f):0.f;
    };
    command={axis(roll),axis(pitch),axis(rudder),std::fmax(0.f,axis(flaps))};
}

namespace surface {
using vc::Point;
using Polygon=std::vector<Point>;
// The brake bit is shared with wheel braking on the ground. Its cosmetic
// actuator only opens on airborne jets and advances in DOS time.
struct Brake {
    unsigned key=0,tick=0;
    float amount=0;
    void sample(unsigned id,unsigned now,bool active){
        const float request=active?1.f:0.f;
        const unsigned delta=now-tick;
        if(!key||id!=key||delta>256)amount=request;
        else{
            const float step=delta/(256.f*(active?.62f:.82f));
            amount+=std::clamp(request-amount,-step,step);
        }
        key=id;tick=now;
    }
};
static Brake speedBrake;
// Approximate hinge stations in each high-detail PNT. The Sabre and
// MiG-15 open outwards from the aft fuselage. The Phantom opens below
// its wings, the MiG-21 below the forward fuselage and aft centreline.
template<class Transform>
static void brakes(std::vector<vc::Face>& dst,int model,Transform transform){
    const float k=speedBrake.amount;
    if(k<=.005f||model<12||model>15)return;
    const float angle=(k*k*(3.f-2.f*k))*1.06f;
    const float sn=std::sin(angle),cs=std::cos(angle);
    auto door=[&](Point a,Point span,Point normal,float length,uint32_t colour){
        auto point=[&](float u,float v,float offset){
            float reach=sn*v*length+offset;
            return transform({a.x+span.x*u+normal.x*reach,a.y+span.y*u+normal.y*reach,
                              a.z+span.z*u-cs*v*length});
        };
        auto plate=[&](float u,float v,float w,float h,float d,uint32_t rgb){
            dst.push_back({{point(u,v,d),point(w,v,d),point(w,h,d),point(u,h,d)},rgb});
        };
        plate(0,0,1,1,0,colour);
        plate(.03f,.03f,.97f,.97f,-.12f,0x963e28);
        for(float u:{.18f,.48f,.78f})plate(u,.09f,u+.045f,.90f,-.18f,0xc3997b);
        plate(.04f,.04f,.96f,.11f,.06f,0x716a60);
        dst.push_back({{point(.5f,.06f,-.4f),point(.5f,.75f,-.24f)},0xc0c6ca});
    };
    for(float side:{-1.f,1.f}){
        if(model==12)door({7.15f*side,-9,-25},{0,7,0},{side,0,0},11,0xa2a5a1);
        if(model==13)door({7.3f*side,-6,-31},{0,6,0},{side,0,0},10,0xb4bbb9);
        if(model==14)door({18*side,-3.6f,-41},{10*side,0,-2},{0,-1,0},12,0x878574);
        if(model==15)door({5.7f*side,-4.5f,22},{-2.f*side,-2,0},{.56f*side,-.83f,0},9,0xa1a59f);
    }
    if(model==15)door({-3,-7,-24},{6,0,0},{0,-1,0},12,0xa1a59f);
}
enum Part {Wing,Tail,Fin};
struct Axis {
    Part part;
    float inboard,outboard,divide,z0,z1;
};

// Stations along the span or height and an approximate hinge, in the
// model's own units. Aircraft IDs match the paint atlas in traffic.h.
// Face numbers select only the original lifting surfaces and vertical fin.
static bool hinge(int model,int face,Axis& a){
    switch(model){
    case 10: // Mustang
        if(face==64||face==65||face==67||face==68)a={Wing,13,71,44,-11,-6};
        else if(face==48||face==50||face==53||face==54)a={Tail,5,24,0,-64,-65};
        else if((face>=4&&face<=6)||(face>=71&&face<=73))a={Fin,5,24,0,-76,-74};
        else return false;
        break;
    case 11: // Fw 190
        if(face==40||face==47||face==53||face==54)a={Wing,12,63,36,-6,-3};
        else if(face>=65&&face<=71&&face!=70)a={Tail,2,22,0,-64,-65};
        else if(face==27||face==29)a={Fin,2,24,0,-69,-69};
        else return false;
        break;
    case 12: // Sabre
        if(face==15||face==16||face==40||face==41)a={Wing,12,69,42,-9,-42};
        else if(face==77||face==79||face==81||face==83)a={Tail,8,24,0,-76,-85};
        else if(face==48||face==69)a={Fin,2,26,0,-72,-84};
        else return false;
        break;
    case 13: // MiG-15
        if(face>=1&&face<=4)a={Wing,9,56,35,0,-26};
        else if(face==5||face==6||face==44||face==46)a={Tail,4,22,0,-64,-75};
        else if(face==0||face==41)a={Fin,7,27,0,-54,-70};
        else return false;
        break;
    case 14: // Phantom, keep the upturned outer wing fixed
        if(face==1||face==14)a={Wing,17,56,35,-62,-69};
        else if(face==46||face==47)a={Tail,3,30,0,-135,-149};
        else if(face==18)a={Fin,19,45,0,-140,-145};
        else return false;
        break;
    case 15: // MiG-21
        if(face>=14&&face<=17)a={Wing,8,43,27,-16,-23};
        else if(face==21||face==22||face==34||face==35)a={Tail,7,25,0,-63,-79};
        else if(face==18||face==32)a={Fin,10,27,0,-66,-79};
        else return false;
        break;
    default:return false;
    }
    return true;
}

// Simultaneously split both sides, preserving identical positions and UVs
// along each seam. The input outlines are the original polygon boundaries.
template<class Distance>
static void split(Polygon& kept,Polygon& cut,Distance distance){
    if(kept.empty())return;
    Polygon fixed;
    Point a=kept.back();
    float da=distance(a);
    for(auto b:kept){
        float db=distance(b);
        if((da<0&&db>0)||(da>0&&db<0)){
            float t=da/(da-db);
            Point p{a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z),
                    a.u+t*(b.u-a.u),a.v+t*(b.v-a.v)};
            fixed.push_back(p);cut.push_back(p);
        }
        if(db>=0)fixed.push_back(b);
        if(db<=0)cut.push_back(b);
        a=b;da=db;
    }
    kept.swap(fixed);
}
static void rotate(Polygon& panel,Point a,Point b,float degrees){
    if(panel.size()<3||!degrees)return;
    float x=b.x-a.x,y=b.y-a.y,z=b.z-a.z;
    const float length=std::sqrt(x*x+y*y+z*z);
    if(length<.001f)return;
    x/=length;y/=length;z/=length;
    const float sn=std::sin(degrees*.01745329252f),cs=std::cos(degrees*.01745329252f);
    for(auto& v:panel){
        const float dx=v.x-a.x,dy=v.y-a.y,dz=v.z-a.z;
        const float k=(1-cs)*(dx*x+dy*y+dz*z);
        v.x=a.x+dx*cs+sn*(y*dz-z*dy)+k*x;
        v.y=a.y+dy*cs+sn*(z*dx-x*dz)+k*y;
        v.z=a.z+dz*cs+sn*(x*dy-y*dx)+k*z;
    }
}

template<class Transform>
static bool deflect(std::vector<vc::Face>& dst,const vc::Face& original,int model,
                    int index,const Polygon& vertices,const uint8_t* ids,Transform transform){
    Axis a{};
    if(!hinge(model,index,a))return false;
    if((a.part==Wing&&!command.roll&&!command.flaps)||(a.part==Tail&&!command.pitch)||
       (a.part==Fin&&!command.rudder))return false;
    Polygon panel;
    float totalX=0;
    for(unsigned i=0;i<original.points.size();++i){
        auto p=vertices[ids[i]];
        p.u=original.points[i].u;p.v=original.points[i].v;
        panel.push_back(p);totalX+=p.x;
    }
    const float side=totalX<0?-1.f:1.f;
    auto station=[&](Point v){return a.part==Fin?v.y:side*v.x;};
    auto hingeDepth=[&](Point v){
        float t=(station(v)-a.inboard)/(a.outboard-a.inboard);
        return a.z0+t*(a.z1-a.z0)-v.z;
    };
    Polygon root,tip,fixed,outer;
    split(panel,root,[&](Point v){return station(v)-a.inboard;});
    split(panel,tip,[&](Point v){return a.outboard-station(v);});
    split(panel,fixed,hingeDepth);
    if(panel.size()<3)return false;
    Point first{},last{};
    if(a.part==Fin){
        first={0,a.inboard,a.z0};last={0,a.outboard,a.z1};
        rotate(panel,first,last,-25*command.rudder);
    }else{
        first.x=1e6f;last.x=-1e6f;
        for(auto p:panel)if(std::abs(hingeDepth(p))<.001f){
            if(p.x<first.x)first=p;
            if(p.x>last.x)last=p;
        }
        if(last.x-first.x<.01f)return false;
        if(a.part==Wing){
            split(panel,outer,[&](Point v){return a.divide-station(v);});
            rotate(panel,first,last,-32*command.flaps);
            rotate(outer,first,last,18*side*command.roll);
        }else rotate(panel,first,last,-22*command.pitch);
    }
    for(auto* piece:{&root,&tip,&fixed,&panel,&outer}){
        if(piece->size()<3)continue;
        vc::Face f;
        f.rgb=original.rgb;f.texture=original.texture;f.alpha=original.alpha;
        for(auto p:*piece){
            auto t=transform(p);t.u=p.u;t.v=p.v;
            f.points.push_back(t);
        }
        dst.push_back(std::move(f));
    }
    return true;
}
} // surface
} // traffic
