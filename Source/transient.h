// Short-lived DOS world objects. Included inside traffic after puff().
// GPL-2.0-or-later
#pragma once
inline int eventModel(unsigned md){
    switch(md){
        case 0x5030:return Canopy;
        case 0x5334:return Jumper;
        case 0x5578:return Streamer;
        case 0x55c8:return Deploy;
        case 0x5618:return Open;
        case 0x5080:return Chaff;
        case 0x6b34:return Flare;
        default:return 0;
    }
}
inline bool transient(unsigned id){return (id>>16)==0xf600||eventModel(id>>16)!=0;}
namespace transientfx {
using vc::Point;
struct Trail {
    unsigned key=0,birth=0,seen=0,count=0;
    struct Step {Point centre; unsigned tick;};
    Step points[12]{};
};
static Trail trails[32];
static unsigned sample=0;
static void reset(){
    std::fill_n(trails,32,Trail{});
    sample=0;
}
// The game owns the position and lifetime of each decoy. Missing objects
// leave no trail and a reused slot starts afresh. Never advance while paused.
static Trail* follow(unsigned key,unsigned tick,Point world){
    Trail* free=nullptr;
    for(auto& t:trails){
        if(t.key==key){
            if(sample-t.seen<=1&&t.count&&tick-t.points[0].tick<=128){
                auto& last=t.points[0];
                auto x=world.x-last.centre.x,y=world.y-last.centre.y,z=world.z-last.centre.z;
                if(x*x+y*y+z*z<240.f*240.f){
                    t.seen=sample;
                    if(tick-last.tick>=8){
                        t.count=std::min(t.count+1,12u);
                        for(unsigned j=t.count-1;j;j--)t.points[j]=t.points[j-1];
                        t.points[0]={world,tick};
                    }
                    return &t;
                }
            }
            free=&t;break;
        }
        if(!free&&(!t.key||sample-t.seen>1))free=&t;
    }
    if(free){
        *free={};free->key=key;free->birth=tick;free->seen=sample;
        free->points[0]={world,tick};free->count=1;
    }
    return free;
}
static void glow(Point p,float radius,uint32_t rgb,int alpha){
    const uint8_t solid[]={0,0,0,0,255};
    const auto n=output.faces.size();
    if(puff(p,radius,solid,&rgb)&&output.faces.size()>n)
        output.faces.back().alpha=output.faces.back().alpha*alpha/255;
}
static void draw(int kind,const uint8_t* q,unsigned key,unsigned tick,const Camera& camera){
    constexpr float unit=.3048f/256;
    const Point origin{position(q+6)*unit,position(q+10)*unit,position(q+14)*unit};
    auto* trail=follow(key,tick,origin);
    auto project=[&](Point v){
        return camera.project(v.x-camera.world[0]*unit,v.y-camera.world[1]*unit,v.z-camera.world[2]*unit);
    };
    auto centre=project(origin);
    if(kind==Flare){
        if(trail)for(unsigned i=1;i<trail->count;i++){
            float age=(tick-trail->points[i].tick)/115.f;
            if(age>=1)continue;
            glow(project(trail->points[i].centre),.8f+age*2.3f,0xdac9b4,int(92*(1-age)));
        }
        glow(centre,4.3f,0xff701d,132);
        glow(centre,1.8f,0xffcf66,220);
        glow(centre,.83f,0xfff9e2,255);
        return;
    }
    // CHAFF.PNT is a single zero-radius point. Give it a deterministic
    // expanding cloud of small foil strips in world axes, shared by both eyes.
    const float age=trail?std::min(5.f,(tick-trail->birth)/256.f):0;
    const float spread=.8f+std::sqrt(age)*6;
    const float fade=std::clamp(1.f-age*.17f,.15f,1.f);
    unsigned seed=key;
    auto noise=[&](){seed=1664525u*seed+1013904223u;return float(seed>>8)/8388608.f-1.f;};
    for(int i=0;i<38;i++){
        float phase=noise()*3.14f+age*7.f;
        auto p=project({origin.x+noise()*spread,origin.y+noise()*spread*.67f,origin.z+noise()*spread});
        float flash=.55f+.45f*std::cos(phase);
        auto v=camera.project(.56f*std::cos(phase),.56f*std::sin(phase),.38f*noise());
        output.faces.push_back({{p,{p.x+v.x,p.y+v.y,p.z+v.z}},
                                 flash>.7f?0xfffdf1u:0x9db3cbu,0,int((100+155*flash)*fade)});
    }
}

// CANOPY, EJECT2 and EJECT3 share a DOS paging slot. Resolve their
// original resident records without copying a page over the live aircraft.
static const uint8_t* backing(const uint8_t* ram,const uint8_t* d,unsigned md,int kind){
    if(kind!=Canopy&&kind!=Streamer&&kind!=Deploy)return d;
    const unsigned base=word(d+md+36)+16u*word(d+md+38);
    const unsigned size=word(d+md+42),slot=word(d+md+20);
    if(slot!=0xce34||word(d+md+40)!=slot||base<0x10000||base+size>0xa0000||
       size!=(kind==Canopy?0x5cu:kind==Streamer?0x1b8u:0x225u)||slot+size>65536||
       ram+base+size>d)return nullptr;
    const char* name=kind==Canopy?"canopy":kind==Streamer?"eject2":"eject3";
    const unsigned ptr=word(d+md+34);
    if(ptr<slot||ptr+7>slot+size||std::memcmp(ram+base+ptr-slot,name,7))return nullptr;
    static thread_local uint8_t page[65536];
    std::memcpy(page+md,d+md,44);
    std::memcpy(page+slot,ram+base,size);
    return page;
}
} // namespace transientfx
