// Flight Deck external stores, GPL-2.0-or-later.
// Visual stand-ins in local metres. The host supplies all positions,
// orientations, loadout changes and the original game's motor state.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace ordnance {
enum Kind {Sidewinder=0,Sparrow=1,Atoll=2};
namespace detail {
using V=vc::Point;
using C=uint32_t;
using Faces=std::vector<vc::Face>;
constexpr float halfLength(int k){return k==Sparrow?1.83f:1.42f;}
constexpr float radius(int k){return k==Sparrow?.102f:.064f;}
inline C lit(C col,float light){
    auto channel=[&](int i){return unsigned(std::min(255.f,((col>>i)&255)*light))<<i;};
    return channel(16)|channel(8)|channel(0);
}
// Build the rigid parts once, then transform them directly into the
// destination. The facets have baked highlights for the flat paint shader.
struct Body {
    Faces mesh;
    int type;
    bool simple;
    int sides;
    std::array<V,8> ring{};
    void section(float z,float r,C c){
        // The full ring has two vertical facets for painted stencils.
        constexpr float x[]={.92388f,.38268f,-.38268f,-.92388f,-.92388f,-.38268f,.38268f,.92388f};
        constexpr float y[]={.38268f,.92388f,.92388f,.38268f,-.38268f,-.92388f,-.92388f,-.38268f};
        constexpr float shade[]={1.02f,1.1f,.92f,.77f,.66f,.53f,.72f,.86f};
        std::array<V,8> next;
        for(int i=0;i<sides;++i){
            int j=simple?i*2:i;
            next[i]={x[j]*r,y[j]*r,z};
        }
        if(c)for(int i=0;i<sides;++i){
            int j=(i+1)%sides;
            mesh.push_back({{ring[i],ring[j],next[j],next[i]},lit(c,shade[simple?2*i:i])});
        }
        ring=next;
    }
    void cap(C c){
        vc::Face face;
        face.points.assign(ring.begin(),ring.begin()+sides);face.rgb=c;
        mesh.push_back(std::move(face));
    }
    void fins(bool aft){
        const bool radar=type==Sparrow,soviet=type==Atoll;
        // The Sparrow has broad swept wings in the middle of the body.
        // The two short range stores have small forward canards.
        float root=radius(type)*.85f;
        float span=radar?(aft?.397f:.51f):aft?(soviet?.265f:.315f):.17f;
        float back=radar?(aft?-1.76f:-.24f):aft?-1.352f:.87f;
        float front=radar?(aft?-1.18f:.63f):aft?-.90f:1.14f;
        float tipBack=back-(radar?.046f:.02f);
        float tipFront=radar?(aft?-1.56f:.019f):aft?(soviet?-1.045f:-1.07f):.916f;
        for(float side:{-1.f,1.f})for(float up:{-1.f,1.f}){
            auto p=[&](float r,float z){return V{side*.707107f*r,up*.707107f*r,z};};
            auto a=p(root,back),b=p(root,front);
            auto d=p(span,tipBack),c=p(span,tipFront);
            C colour=radar?0x999e9b:!aft?(soviet?0x6d7776:0x606c72):soviet?0xd2cebc:0xc1c8c7;
            colour=lit(colour,(up>0?1.f:.78f)+(side>0?.04f:-.04f));
            if(simple||!aft){
                mesh.push_back({{a,b,c,d},colour});
            }else{
                // Recessed dark roller tab or control strip at the rear.
                auto e=p(span-.068f,tipBack+.008f),g=p(span,tipBack+.072f);
                auto h=p(span-.068f,tipBack+.072f);
                mesh.push_back({{a,b,h,e},colour});
                mesh.push_back({{b,c,g,h},colour});
                mesh.push_back({{e,h,g,d},radar?0x676e70u:0x383e40u});
            }
        }
    }
    void stencils(){
        float r=radius(type);
        float z=type==Sparrow?.815f:.427f;
        for(float side:{-1.f,1.f}){
            auto stripe=[&](float a,float b,float y,float height,C colour){
                float x=side*(.92388f*r+.0008f);
                mesh.push_back({{{x,y,a},{x,y,b},{x,y+height,b},{x,y+height,a}},colour});
            };
            stripe(z,z+.109f,.001f,.01f,0x41474a);
            stripe(z+.038f,z+.109f,-.016f,.007f,0x555b5d);
            stripe(z-.04f,z-.019f,-.016f,.027f,type==Atoll?0xaf3e30:0x4b5659);
        }
    }
    Body(int kind,bool distant):type(kind),simple(distant),sides(simple?4:8){
        mesh.reserve(simple?28:124);
        const bool radar=type==Sparrow,soviet=type==Atoll;
        float r=radius(type),end=halfLength(type);
        const C enamel=soviet?0xdedac6:0xe6e7de;
        section(-end,.80f*r,0);cap(0x272422);
        section(-end+.067f,r,0x6a6760);
        if(simple){
            section(radar?1.28f:1.04f,r,enamel);
        }else{
            section(-.783f,r,enamel);
            section(-.738f,r,soviet?0x51362b:0x84492f);
            section(radar?.658f:.603f,r,enamel);
            section(radar?.713f:.655f,r,soviet?0xad3928:0xe4ae34);
            section(radar?1.224f:1.015f,r,enamel);
            section(radar?1.28f:1.04f,r,0x666c6b);
        }
        if(radar){
            section(1.585f,.72f*r,0xd2c4a9);
            section(end,.091f*r,0xc5b797);
        }else{
            section(1.325f,.892f*r,soviet?0x697f7e:0x515b59);
            if(!simple)section(1.36f,.766f*r,0xaab5ac);
            section(end,.43f*r,soviet?0x37464a:0x243437);
        }
        cap(radar?0xb4aa97:soviet?0x627979:0x486268);
        fins(true);fins(false);
        if(!simple)stencils();
    }
};
inline const Faces& rigid(int kind,bool distant){
    static const Body bodies[]={Body(Sidewinder,false),Body(Sparrow,false),Body(Atoll,false),
                                Body(Sidewinder,true),Body(Sparrow,true),Body(Atoll,true)};
    return bodies[kind+(distant?3:0)].mesh;
}
template<class Transform> struct Store {
    Faces& out;
    const Transform& convert;
    void face(V a,V b,V c,V d,C paint){
        out.push_back({{convert(a),convert(b),convert(c),convert(d)},paint});
    }
    // A tapered, swept box. Lower and upper outlines can differ.
    void beam(float half,float low,float high,float aft,float fore,float rake,C paint){
        auto v=[&](float side,float z,bool top){
            return V{side*half,top?high:low,z+(top?rake:0.f)};
        };
        V a=v(-1,aft,0),b=v(1,aft,0),c=v(1,fore,0),d=v(-1,fore,0);
        V e=v(-1,aft,1),f=v(1,aft,1),g=v(1,fore,1),h=v(-1,fore,1);
        face(a,b,c,d,lit(paint,.55f));face(e,f,g,h,paint);
        face(a,b,f,e,lit(paint,.69f));face(c,d,h,g,lit(paint,.87f));
        face(a,d,h,e,lit(paint,.78f));face(b,c,g,f,lit(paint,.91f));
    }
    void motor(int kind,float burn,bool simple){
        const float end=-halfLength(kind);
        auto vertex=[&](V p,float x,float y){
            V v=convert(p);v.u=320*x;v.v=200*y;return v;
        };
        auto sheet=[&](int axis,float r,float length,C paint,int opacity){
            auto p=[&](float side,float t){
                float d=r*side*(1.f-.88f*t);
                return vertex({axis?0.f:d,axis?d:0.f,end-t*length},side,.87f*t);
            };
            out.push_back({{p(-1,0),p(1,0),p(1,1),p(-1,1)},paint,7,int(opacity*burn)});
        };
        float w=radius(kind),length=(kind==Sparrow?1.94f:1.48f)*(.28f+.72f*burn);
        for(int axis=0;axis<2;++axis){
            sheet(axis,2.4f*w,length,0xff7726,211);
            if(!simple){
                sheet(axis,4.5f*w,length*.82f,0xff962c,78);
                sheet(axis,1.25f*w,length*.61f,0xfff9cb,254);
            }
        }
        // A hot throat stays visible when looking directly along the tube.
        float r=w*1.15f;
        auto p=[&](float x,float y){return vertex({x*r,y*r,end-.004f},x,y);};
        out.push_back({{p(-1,-1),p(1,-1),p(1,1),p(-1,1)},0xffeb9d,7,int(254*burn)});
    }
};
} // detail

template<class Transform>
inline void missile(std::vector<vc::Face>& out,int kind,const Transform& transform,float burn=0.f,bool distant=false){
    if(kind<Sidewinder||kind>Atoll)return;
    for(const auto& f:detail::rigid(kind,distant)){
        vc::Face copy;
        copy.rgb=f.rgb;copy.points.reserve(f.points.size());
        for(auto p:f.points)copy.points.push_back(transform(p));
        out.push_back(std::move(copy));
    }
    if(burn>.005f)detail::Store<Transform>{out,transform}.motor(kind,std::min(1.f,burn),distant);
}

template<class Transform>
inline void rail(std::vector<vc::Face>& out,int kind,const Transform& transform,float drop,bool distant=false,bool seat=false){
    if(kind<Sidewinder||kind>Atoll)return;
    detail::Store<Transform> b{out,transform};
    const float y=detail::radius(kind)*.91f;
    const float length=kind==Sparrow?1.075f:.844f;
    const float railTop=y+.077f;
    b.beam(.049f,y,railTop,-length,length,-.07f,kind==Atoll?0xb7bab3:0xc1c7c7);
    if(kind==Atoll&&seat){
        // The leading edge of the delta retreats behind the launch
        // shoe. Sweep the hanger back to the skin on both stations.
        const float base=railTop+.034f;
        b.beam(.046f,railTop,base,-.76f,.26f,-.031f,0x555e5d);
        b.beam(.039f,base,drop,-.79f,.225f,-.595f,0x909e9a);
        if(!distant){
            b.beam(.041f,base,drop,.147f,.217f,-.595f,0x576563);
            for(float sign:{-1.f,1.f}){
                const float x=.050f*sign;
                b.face({x,y+.029f,-.695f},{x,y+.029f,-.546f},
                       {x,y+.063f,-.546f},{x,y+.063f,-.695f},0x303837);
                b.face({x,y+.029f,.39f},{x,y+.029f,.492f},
                       {x,y+.063f,.492f},{x,y+.063f,.39f},0x603630);
            }
        }
    }else if(kind!=Sidewinder&&drop>railTop+.001f){
        b.beam(.054f,railTop,drop,-.52f,.526f,.105f,kind==Atoll?0x9ca9a9:0xb7b8b3);
    }
    if(distant)return;
    b.beam(.031f,y-.006f,y+.007f,-length-.01f,length+.013f,0,0x383f44);
    for(float side:{-1.f,1.f}){
        float x=side*.050f;
        b.face({x,y+.017f,-.72f},{x,y+.017f,.632f},{x,y+.034f,.632f},{x,y+.034f,-.72f},0x545c61);
    }
}

// One common pylon for a pair of short-range rails, at their midpoint.
template<class Transform>
inline void pylon(std::vector<vc::Face>& out,const Transform& transform,float drop,bool distant=false){
    detail::Store<Transform> b{out,transform};
    const float top=detail::radius(Sidewinder)*.91f+.077f;
    if(drop<=top)return;
    // Recess the top of the pylon in the swept wing. Its nose slopes
    // forward to join the launch shoes below the leading edge.
    const float shoulder=top+.066f;
    b.beam(.061f,.022f,shoulder,-.592f,.523f,0,0x91968c);
    b.beam(.055f,shoulder,drop,-.612f,.499f,-.51f,0x84897c);
    if(!distant){
        b.beam(.057f,shoulder,drop,-.613f,-.575f,-.51f,0x51564f);
        for(float side:{-1.f,1.f}){
            const float x=side*.056f;
            b.face({x,shoulder+.03f,.27f},{x,shoulder+.03f,.31f},
                   {x,drop-.025f,-.107f},{x,drop-.025f,-.147f},0x4f554d);
            b.face({x,shoulder+.051f,-.095f},{x,shoulder+.051f,.13f},
                   {x,shoulder+.125f,.012f},{x,shoulder+.125f,-.213f},0x333837);
        }
    }
    for(float z:{-.386f,.371f})b.beam(.334f,top,top+.061f,z-.055f,z+.055f,0,0x929ca1);
    if(!distant){
        b.beam(.066f,.008f,.023f,-.606f,.558f,0,0x595f5d);
        for(float side:{-1.f,1.f}){
            const float x=side*.059f;
            b.face({x,.071f,-.22f},{x,.071f,.245f},{x,.108f,.245f},{x,.108f,-.22f},0x7d8385);
        }
    }
}
} // ordnance
