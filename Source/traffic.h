// Flight Deck aircraft observer. GPL-2.0-or-later.
// The scene comes from a single read of the game world, prior to view culling.
#pragma once
#include "scene3.h"
#include "surfaces.h"
#include "undercarriage.h"
#include "rack.h"
#include "scenery.h"
#include <cmath>
#include <cstring>
#include <fstream>
#include <utility>

namespace traffic {
constexpr uint16_t watch[]={0x498c,rack::launchIP};
static vc::Scene output;
static undercarriage::Travel pilotGear;
static undercarriage::OtherGear otherGear;
static const vc::Scene& scene(){return output;}
struct Census {
    bool player=false;
    int aircraft=0,missiles=0,smoke=0,bullets=0,craters=0;
    int flares=0,chaff=0,canopies=0,jumpers=0,trucks=0;
};
static Census current;
static const Census& counts(){return current;}

// This English release leaves the 3D mesh intact after losing lift. A
// general loss of control (F0BA) can also be a crash, so only latch the
// specific wing-loss message on the same flight as a healthy sample.
struct Separation {
    unsigned owner=0,clock=0;
    bool armed=false,lost=false;
    void sample(const uint8_t* ds,unsigned id,unsigned now){
        if(!id||owner!=id||now<clock)*this={};
        if(!id)return;
        owner=id;clock=now;
        if(ds[0xf0ba]){armed=true;lost=false;return;}
        constexpr char warning[]="WINGS RIPPED OFF";
        if(armed&&!std::memcmp(ds+0xba38,warning,sizeof warning))lost=true;
    }
};
static Separation separation;

static unsigned word(const uint8_t* p){return unsigned(p[0])|(unsigned(p[1])<<8);}
static int shortValue(const uint8_t* p){return int16_t(word(p));}
static int32_t position(const uint8_t* p){int32_t v; std::memcpy(&v,p,4); return v;}

struct Level {
    std::vector<vc::Point> vertices;
    unsigned faces=0;
    std::vector<uint8_t> colours; // stable PNT palette indices across page swaps
};
struct Aircraft {
    const char* name;
    int texture=0;
    int otherFit=0;
    Level levels[3];
    float extent=0,front=0,rear=0,top=0,bottom=0;
};
// These models share the active object pool with the aeroplanes.
// Their own descriptors, rather than the input device, determine when to draw.
enum Payload { Missile=-1, Smoke=-2, Bullet=-3, Crater=-4, Canopy=-5,
               Jumper=-6, Streamer=-7, Deploy=-8, Open=-9, Chaff=-10, Flare=-11, Truck=-12 };
constexpr unsigned truckDescriptor=0xa0fe;
static Aircraft planes[]={
    {"b17",16,undercarriage::Fortress},{"b29",17,undercarriage::Superfortress},
    {"b52",18,undercarriage::Stratofortress},{"f105",19,undercarriage::Thunderchief},
    {"f4",14},{"f86",12},{"fw190",11},{"l5",20,undercarriage::Sentinel},
    {"me109",21,undercarriage::Bf109},{"me110",22,undercarriage::Bf110},
    {"me163",23,undercarriage::Komet},{"me262",24,undercarriage::Schwalbe},
    {"mig15",13},{"mig17",25,undercarriage::MiG17},
    {"mig21",15},{"p47",26,undercarriage::Thunderbolt},{"p51",10},{"yak9",27,undercarriage::Yak9},
    {"hell",Missile},{"smoke",Smoke},{"bullet",Bullet},{"crater",Crater},
    {"canopy",Canopy},{"eject1",Jumper},{"eject2",Streamer},{"eject3",Deploy},{"eject4",Open},
    {"flare",Flare},{"truck",Truck}
};

#include "airpanels.h"

// The user supplies 1A.LIB. Each PNT level contains XYZ triples, one byte
// per vertex, then one byte per face. The face indices themselves live in DS.
namespace shadowsource { inline void load(const std::vector<uint8_t>&); }
namespace groundshade { static void reset(); }
namespace transientfx { static void reset(); }
namespace samfx { inline void reset(); }
static void load(){
    for(auto& value:panels::painted)value=false;
    samfx::reset();
    groundshade::reset();
    transientfx::reset();
    separation={};
    surface::speedBrake={};
    output={};
    pilotGear={};rack::state={};
    otherGear={};
    current={};
    for(auto& plane:planes){
        for(auto& level:plane.levels)level={};
        plane.extent=plane.front=plane.rear=plane.top=plane.bottom=0;
    }
    std::ifstream in("1a.lib",std::ios::binary|std::ios::ate);
    auto length=in.tellg();
    if(length<43 || length>4*1024*1024)return;
    std::vector<uint8_t> data(static_cast<size_t>(length));
    if(!in.seekg(0).read(reinterpret_cast<char*>(data.data()),data.size()))return;
    const auto* lib=data.data();
    shadowsource::load(data);
    const auto count=word(lib+5);
    if(std::memcmp(lib,"EALIB",5)||7+18*count>data.size())return;
    for(unsigned i=0;i+1<count;++i){
        const auto* entry=lib+7+18*i;
        if(entry[13])continue;
        for(auto& plane:planes){
            unsigned n=0;
            while(plane.name[n] && (entry[n]|32)==plane.name[n])++n;
            if(plane.name[n] || std::memcmp(entry+n,".PNT",5))continue;
            unsigned a=unsigned(position(entry+14)),b=unsigned(position(entry+32));
            if(a<7+18*count||b>data.size()||a>=b||b-a<28)continue;
            const auto* p=lib+a;
            for(int level=0;level<3;++level){
                unsigned start=word(p+4+2*level),end=word(p+10+2*level);
                unsigned colours=word(p+16+2*level);
                unsigned next=level<2?word(p+6+2*level):0;
                if(!next)next=b-a;
                // SMOKE.PNT stores three centres followed by a byte per
                // centre. Its three circle records are in the DOS draw list.
                const bool circles=plane.texture==Smoke&&level==0&&start==28&&
                                   end==46&&!colours&&next==49;
                if(circles)colours=49;
                if(start<28||start>=end||end>colours||(colours>=next&&!circles)||next>b-a||
                   end-start!=6*(colours-end)||colours-end>255||next-colours>255)continue;
                auto& lv=plane.levels[level];
                lv.faces=circles?3:next-colours;
                if(plane.texture>=10&&plane.texture<=27)
                    lv.colours.assign(p+colours,p+next);
                lv.vertices.clear();
                for(unsigned j=start;j<end;j+=6)
                    lv.vertices.push_back({float(shortValue(p+j)),float(shortValue(p+j+2)),float(shortValue(p+j+4))});
                // Meet the Komet's fin and skid exactly at the centreline
                // seams. These three vertices belong only to the two inserts.
                if(plane.texture==undercarriage::Komet&&level==2&&lv.faces==37&&lv.vertices.size()==45){
                    auto seam=[&](int k,int a,int b){
                        auto& v=lv.vertices;
                        v[k].y=v[a].y+(v[b].y-v[a].y)*(v[k].z-v[a].z)/(v[b].z-v[a].z);
                    };
                    seam(30,15,25);seam(35,31,32);seam(36,31,32);
                }
                // Six tyre hexagons share X = +/-19 with the body panels.
                // Separate them once in model space to avoid depth fighting.
                if(plane.texture==Truck&&level==1&&lv.vertices.size()==62)
                    for(int j=0;j<36;++j)lv.vertices[j].x+=std::copysign(.5f,lv.vertices[j].x);
                for(auto pnt:lv.vertices){
                    plane.extent=std::fmax(plane.extent,std::abs(pnt.x));
                    plane.front=std::fmax(plane.front,pnt.z);
                    plane.rear=std::fmin(plane.rear,pnt.z);
                    plane.top=std::fmax(plane.top,pnt.y);
                    plane.bottom=std::fmin(plane.bottom,pnt.y);
                }
            }
        }
    }
}

struct Camera {
    float matrix[9];
    int32_t world[3];
    vc::Point project(float x,float y,float z) const {
        const auto* m=matrix;
        return {m[0]*x+m[1]*y+m[2]*z,m[3]*x+m[4]*y+m[5]*z,m[6]*x+m[7]*y+m[8]*z};
    }
};

// Match the model's name and both table sizes. For relocated, unnamed
// descriptors also require a unique match across every populated level.
static const Aircraft* identify(const uint8_t* d,unsigned md,int kind=0){
    unsigned name=word(d+md+34);
    const Aircraft* candidate=nullptr;
    int matches=0;
    for(auto& plane:planes){
        if(kind?plane.texture!=kind:plane.texture<0)continue;
        int levels=0;
        for(int j=0;j<3;++j){
            const unsigned model=word(d+md+20+2*j);
            const auto& lv=plane.levels[j];
            if(!model||model>0xfff2||lv.vertices.empty())continue;
            if(d[model]!=lv.faces||d[model+1]!=lv.vertices.size()){levels=-1;break;}
            ++levels;
        }
        if(levels<1)continue;
        if(name && name<=0xfff8 && !std::strcmp(plane.name,(const char*)d+name))return &plane;
        if(levels>=2){candidate=&plane;++matches;}
    }
    return matches==1?candidate:nullptr;
}

#include "airpage.h"
#include "shadowsource.h"
#include "groundshade.h"

// Same atlas and dominant-plane rule as livery::map, but the GPU now does
// the perspective division and filtering. UVs are in vc::Point units.
static void paint(vc::Face& face,const Aircraft& plane,const Level& lv,const uint8_t* ids,unsigned index,int material){
    const unsigned n=unsigned(face.points.size());
    if(plane.texture<=0||n<3||face.alpha!=255||plane.extent<=0||
       plane.top<=plane.bottom||plane.front<=plane.rear)return;
    const int blue=face.rgb&255,green=(face.rgb>>8)&255,red=(face.rgb>>16)&255;
    bool glass=std::abs(blue-green)<16&&blue-red>=48;
    // P-51 VGA colour 99 is used on both the canopy and the wings. The
    // original EGA records distinguish them. Retain only the glass panels.
    if(plane.texture==10){
        glass=(&lv==&plane.levels[2]&&index>=22&&index<=31)||
              (&lv==&plane.levels[1]&&(index==3||index==8||index==9||index==22));
    }
    // Paged aircraft can have EGA or VGA indices. On the P-47 and Yak
    // even a whole wing can use the same cyan range as cockpit glass.
    if(plane.texture==undercarriage::Thunderbolt)
        glass=&lv!=&plane.levels[0]&&(material==3||material==11||material==99||material==185);
    if(plane.texture==undercarriage::Yak9)
        glass=material==3||material==11||(material>=104&&material<=107);
    if(plane.texture==undercarriage::Superfortress||plane.texture==undercarriage::MiG17)
        glass=material==11||(material>=98&&material<=109);
    if(glass||(red>=128&&green<32&&blue<32))return;
    float areaXZ=0,areaZY=0;
    for(unsigned i=0,j=n-1;i<n;j=i++){
        const auto& a=lv.vertices[ids[j]];
        const auto& b=lv.vertices[ids[i]];
        areaXZ+=a.x*b.z-a.z*b.x;
        areaZY+=a.z*b.y-a.y*b.z;
    }
    if(!areaXZ&&!areaZY)return;
    const bool side=std::abs(areaZY)>std::abs(areaXZ);
    const float sx=248.f/plane.extent,sy=112.f/(plane.top-plane.bottom);
    const float sz=(side?496.f:368.f)/(plane.front-plane.rear);
    face.texture=plane.texture;
    for(unsigned i=0;i<n;++i){
        auto& p=face.points[i];
        const auto& v=lv.vertices[ids[i]];
        p.u=(side?8+(v.z-plane.rear)*sz:256+v.x*sx)*(320.f/512.f);
        p.v=(side?392+(plane.top-v.y)*sy:8+(plane.front-v.z)*sz)*(200.f/512.f);
    }
}

// The game's draw tree at A6D8 switches whole groups of faces in and out
// (the landing gear is one example). Walk both sides of each partition.
// Only leaf bit 1 affects visibility here. Facing and clipping happen later.
static unsigned hiddenFaces(const uint8_t* d,unsigned model,uint16_t* hidden){
    if(d[model+13]&1)return 0; // compiled model, no interpreted draw tree
    uint16_t stack[512];
    stack[0]=uint16_t(word(d+model+10));
    unsigned size=1,count=0;
    for(unsigned depth=0;size&&depth<512;++depth){
        unsigned node=stack[--size];
        if(!node||node>0xfffe)return 0;
        if(!(d[node]&1)){
            if(node>0xfff9||size>510)return 0;
            stack[size++]=uint16_t(word(d+node+3));
            stack[size++]=uint16_t(word(d+node+5));
        }else if(!(d[node]&2)){
            const unsigned n=d[node+1];
            if(count+n>255||node+2+2*n>65536)return 0;
            for(unsigned i=0;i<n;++i)hidden[count++]=uint16_t(word(d+node+2+2*i));
        }
    }
    return size?0:count;
}

// DOS uses projected stippled circles for smoke (B2FA). Preserve the live
// centres, palette indices, radius and coverage. The shared eye pair sees
// the same quad, perpendicular to the sightline even out the side window.
static bool puff(const vc::Point& centre,float radius,const uint8_t* rec,const uint32_t* palette){
    if(!(radius>0&&radius<=128))return false;
    const float x=centre.x,y=centre.y,z=centre.z;
    const float across=std::sqrt(x*x+z*z),distance=std::sqrt(x*x+y*y+z*z);
    if(distance<.4f*radius)return true;
    const float dx=across>.0001f?z/across:1.f,dz=across>.0001f?-x/across:0.f;
    const float ux=y*dz/distance,uy=across/distance,uz=-y*dx/distance;
    vc::Face face;
    face.rgb=palette[rec[3]]&0xffffff;
    unsigned dots=0;
    for(unsigned mask=rec[4];mask;mask>>=1)dots+=mask&1;
    // Feather near the viewer so flying through a puff doesn't blank an eye.
    const float fade=std::fmin(1.f,(distance/radius-.4f)/3.f);
    face.alpha=uint8_t((255.f/8.f)*dots*fade+.5f);
    face.texture=7;
    auto corner=[&](float u,float v){
        return vc::Point{x+radius*(dx*u+ux*v),y+radius*uy*v,z+radius*(dz*u+uz*v),320*u,200*v};
    };
    face.points={corner(-1,-1),corner(-1,1),corner(1,1),corner(1,-1)};
    output.faces.push_back(std::move(face));
    return true;
}

#include "transient.h"
// A live fatal hit may split a rendered aeroplane into sections. Apply
// the cut before stamping the shadow, never to the shared mesh or RAM.
inline void (*fracture)(vc::Scene&,unsigned,const Aircraft&,float,size_t)=nullptr;

static bool append(const Aircraft& plane,const Level& lv,unsigned model,const uint8_t* d,const uint8_t* q,
                   float scale,const Camera& camera,const uint32_t* palette,bool player,unsigned actor=0){
    constexpr float degree8=3.14159265359f/1440.f;
    const float yaw=degree8*shortValue(q+18),pitch=degree8*shortValue(q+20),roll=degree8*shortValue(q+22);
    const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch),
                cr=std::cos(roll),sr=std::sin(roll);
    float centre[3];
    for(int i=0;i<3;++i)
        centre[i]=float(int64_t(position(q+6+i*4))-camera.world[i])*(0.3048f/256.f);
    if(plane.texture==Crater)centre[1]+=.035f; // keep the decal clear of the ground
    vc::Point transformed[256];
    unsigned nv=0;
    auto transform=[&](vc::Point v){
        // Object to world basis at game routine 4BCC. Roll, pitch, then yaw.
        float x=cr*v.x+sr*v.y,y=cr*v.y-sr*v.x,z=cp*v.z-sp*y;
        return camera.project(centre[0]+scale*(cy*x-sy*z),
                            centre[1]+scale*(cp*y+sp*v.z),centre[2]+scale*(sy*x+cy*z));
    };
    for(auto v:lv.vertices)transformed[nv++]=transform(v);
    uint16_t hidden[255];
    const unsigned disabled=hiddenFaces(d,model,hidden);
    const bool aircraft=plane.texture>=10&&plane.texture<=27;
    const int detail=&lv==&plane.levels[2]?2:&lv==&plane.levels[1]?1:0;
    panels::Selection panelsForView;
    if(aircraft&&!panelsForView.select(d,model+14,plane.texture,detail,lv,hidden,disabled))return false;
    const bool painted=aircraft&&panels::painted[plane.texture-10];
    const bool detailed=(&lv==&plane.levels[2])&&plane.texture>=10&&plane.texture<=15;
    const bool lost=player&&(world::movie?bool(rack::playbackFlags&0x2000):(separation.lost&&separation.owner==actor))&&plane.texture>=10&&plane.texture<=15;
    const bool other=plane.otherFit&&(&lv==&plane.levels[2]||
                      (&lv==&plane.levels[1]&&plane.levels[2].vertices.empty()));
    const bool fixed=other&&plane.otherFit==undercarriage::Sentinel&&nv==48;
    const auto airframeStart=output.faces.size();
    float gear=0;
    unsigned pos=model+14;
    for(unsigned i=0;i<lv.faces;++i){
        if(pos>0xfff9)return false;
        auto* rec=d+pos;
        const unsigned type=rec[0]&7;
        if(plane.texture==Smoke||(plane.texture<=Jumper&&plane.texture>=Open&&type==3)){
            if(type!=3||pos>0xfff8||rec[7]>=nv||
               !puff(transformed[rec[7]],scale*word(rec+5),rec,palette))return false;
            pos+=8;
            continue;
        }
        if(type>1)return false;
        const unsigned n=type?2:rec[6],first=type?5:7;
        if(n<(type?2:3)||n>32||pos+first+n>65536)return false;
        bool skip=aircraft&&panelsForView.omit[i];
        if(!aircraft||type)for(unsigned j=0;j<disabled;++j)if(hidden[j]==pos){skip=true;break;}
        // Gear leaves are enabled when their flags change from 3/7 to 1.
        // Remove both windings of the old silhouettes before constructing
        // the independent undercarriage, without touching exhaust leaves.
        if(detailed&&undercarriage::stock(plane.texture,i))skip=true;
        // L5.PNT uses the last sixteen points only for its permanent gear.
        // Retain the high wing's diagonal braces on earlier vertices.
        if(fixed)for(unsigned k=0;k<n;k++)if(rec[first+k]>=32){skip=true;break;}
        if(lost){
            // Outboard vertices are unique to the wings and their fittings
            // on all three DOS meshes. Keep the stabilisers and fuselage.
            constexpr float tailLimit[]={30,29,27,29,32,27};
            for(unsigned k=0;k<n;k++){
                const auto v=rec[first+k];
                if(v>=nv)return false;
                if(std::abs(lv.vertices[v].x)>tailLimit[plane.texture-10]){skip=true;break;}
            }
        }
        const unsigned mark=aircraft&&detail==2?panels::marking(plane.texture,lv.faces,i):0;
        if(painted&&mark)skip=true;
        // The first and final updates of a missile can have the motor off.
        // The last four records are its two pairs of stippled exhaust faces.
        const bool exhaust=plane.texture==Missile&&model==0x7538&&i>=13;
        if(exhaust&&!(q[3]&0x80))skip=true;
        // Suppress the stock crossed burner triangles. Keep the
        // propeller discs and missile motors on their own paths.
        if(detail==2&&(plane.texture==14||plane.texture==15)&&n==3&&rec[4]!=255){
            for(unsigned k=0;k<n;++k){
                unsigned v=rec[first+k];if(v>=nv)return false;
                if(lv.vertices[v].z<=-164)skip=true;
            }
        }
        if(skip){pos+=first+n;continue;}
        vc::Face face;
        const unsigned material=aircraft&&i<lv.colours.size()?lv.colours[i]:rec[3];
        face.rgb=palette[material]&0xffffff;
        if(plane.texture==Canopy&&!type)face.alpha=156;
        if(rec[4]!=255)face.alpha=120; // DOS stipple, e.g. spinning propellers
        // The crossed exhaust panels can pass very close to the pilot.
        // Fade their edges and tips using coordinates on the original model.
        if(exhaust){face.texture=7;face.alpha=86;}
        face.points.reserve(n);
        for(unsigned j=0;j<n;++j){
            const auto v=rec[first+j];
            if(v>=nv)return false;
            face.points.push_back(transformed[v]);
            if(exhaust){
                const auto local=lv.vertices[v];
                auto& p=face.points.back();
                p.u=(local.x+local.y)*(n==5?35.f:140.f);
                p.v=(-13.f-local.z)*(n==5?3.5f:2.15f);
            }
        }
        if(plane.texture==Truck){
            if(!type)scenery::truck(face,&lv==&plane.levels[1],i,lv.vertices,rec+first);
        }else if(aircraft){
            paint(face,plane,lv,rec+first,i,material);
            // One sheet is visible from either side. Average the two
            // brightness values for paint so mirrored wings match even
            // when the original model labels the two sides oppositely.
            const auto mate=panelsForView.partner[i];
            if(painted&&face.texture&&mate&&mate<=lv.colours.size()){
                auto brightness=[](uint32_t c){return std::max({c&255,(c>>8)&255,(c>>16)&255});};
                const unsigned value=(brightness(face.rgb)+brightness(palette[lv.colours[mate-1]])+1)/2;
                face.rgb=value*0x010101u;
            }
            if(mark){
                // Separate the original coloured markings in depth when
                // there is no skin. Keep them fixed on the moving panel.
                for(auto& p:face.points)p.z-=scale*.06f*mark;
                face.texture=0;
            }
            // Clear just the overlapping portion of the Mustang glazing.
            if(plane.texture==10&&detail==1&&lv.faces==34&&n==4&&(i==3||i==22))
                face.points.erase(face.points.begin()+(i==3?2:0));
            // The spinning disc shares the nose cap's plane on these two.
            if(detail==2&&face.alpha<255&&((plane.texture==11&&lv.faces==88&&i==79)||
                 (plane.texture==undercarriage::Yak9&&lv.faces==42&&i==41))){
                for(unsigned k=0;k<n;++k){
                    auto v=lv.vertices[rec[first+k]];v.z+=.2f;face.points[k]=transform(v);
                }
            }
        }
        if(!player||!detailed||type||!surface::deflect(output.faces,face,plane.texture,i,lv.vertices,rec+first,transform))
            output.faces.push_back(std::move(face));
        pos+=first+n;
    }
    if(player&&!lost&&plane.texture>=12&&plane.texture<=15)surface::brakes(output.faces,plane.texture,transform);
    if(!lost&&player&&rack::state.model==plane.texture-10){
        const float units=rack::perMetre(rack::state.model);
        const float r2=centre[0]*centre[0]+centre[1]*centre[1]+centre[2]*centre[2];
        if(r2<1500.f*1500.f)rack::fit(output.faces,rack::state.model,false,r2>420.f*420.f,
             [&](vc::Point v){return transform({v.x*units,v.y*units,v.z*units});});
    }else if(!lost&&(plane.texture==14||plane.texture==15)){
        const int m=plane.texture-10;
        const float units=rack::perMetre(m);
        const float r2=centre[0]*centre[0]+centre[1]*centre[1]+centre[2]*centre[2];
        if(r2<1500.f*1500.f)rack::fitRemote(output.faces,m,actor,r2>420.f*420.f,
             [&](vc::Point v){return transform({v.x*units,v.y*units,v.z*units});});
    }
    // Landing gear is independent of the optional high detail face tree.
    if(!lost&&plane.texture>=10&&plane.texture<=27){
        // The pilot's G key changes the draw tree of every flyable type.
        // It cannot tell us whether a different aircraft is on its wheels.
        // Use world height and speed for the latter, never the pilot switch.
        constexpr float m=.3048f/256.f;
        const int type=plane.texture;
        float clearance=0;
        if(!player){
            const auto& main=undercarriage::layout(type).main;
            clearance=scale*(main.radius-main.hub.y);
        }
        gear=player?pilotGear.amount:otherGear.sample(actor,unsigned(position(d+0xf0d2)),
                                       {m*position(q+6),m*position(q+10),m*position(q+14)},clearance);
        const float range2=centre[0]*centre[0]+centre[1]*centre[1]+centre[2]*centre[2];
        undercarriage::emit(output.faces,type,gear,transform,!player||range2>450.f*450.f);
    }
    if(fracture&&!player&&!world::movie&&plane.texture>=10&&plane.texture<=27)
        fracture(output,actor,plane,scale,airframeStart);
    if(groundshade::enhanced&&plane.texture>=0&&actor)
        groundshade::dynamic::aircraft(output,actor,q,airframeStart,gear);
    return true;
}

#include "samfx.h"

static void observe(const uint8_t* ram,const uint16_t* r,const uint32_t* palette){
    if(r&&r[1]==rack::launchIP){rack::fired(ram,r);return;}
    if(!ram||!r||!palette||r[1]!=watch[0]||r[2]>0x9000||r[2]-r[0]!=0x2bb9)return;
    static constexpr uint8_t signature[]={0xe8,0xcd,0x3d,0xa1,0x0a,0xe9,0xeb,0x15};
    if(std::memcmp(ram+16u*r[0]+watch[0],signature,sizeof signature))return;
    const auto* d=ram+16u*r[2];
    // The full display and Review Film are both valid views. Smaller insets
    // such as the F-4 radar have a separate object list. Ignore those passes.
    const bool full=word(d+0xe628)==0&&word(d+0xe62a)==319;
    constexpr uint16_t film[]={32,287,8,134,256,127,159,71};
    if(!full&&std::memcmp(d+0xe628,film,sizeof film))return;
    vc::preferences(output,d);
    output.sun=false;
    output.valid=false;
    output.faces.clear();output.seatVapour.clear();output.tracks.clear();output.shadows.clear();output.shadowMap.reset();
    groundshade::dynamic::start();
    current={};
    const unsigned world=word(d+0xe820),seg=word(d+0xe840),zoom=word(d+0xe836);
    if(!seg||seg>0x9000||!world||world>0xfff2||zoom<5||zoom>12)return;
    Camera camera;
    for(int i=0;i<9;++i)camera.matrix[i]=shortValue(d+0xe842+2*i)/(i/3==1?14244.f:16384.f);
    for(int i=0;i<3;++i)camera.world[i]=position(d+0xe822+4*i);
    output.up=camera.project(0,1,0);
    output.eastDir=camera.project(1,0,0);
    output.northDir=camera.project(0,0,1);
    output.east=camera.world[0]*(.3048f/256.f);
    output.height=camera.world[1]*(.3048f/256.f);
    output.north=camera.world[2]*(.3048f/256.f);
    output.fx=float(1<<zoom); output.fy=output.fx*(14244.f/16384.f);
    output.cx=shortValue(d+0xe634)+.5f; output.cy=shortValue(d+0xe636)+.5f;
    output.units=1;
    const auto* objects=ram+16u*seg;
    ++transientfx::sample;
    rack::state.airborne=0;
    // Update even when the cockpit camera hides the pilot's exterior.
    // Retract or extend by the elapsed simulation time, not display rate.
    unsigned own=word(d+0xc0);
    const bool pilot=full&&own&&own<=0xffe8&&word(d+0xc2)==seg&&d[0xc31a]<6;
    if(full)separation.sample(d,pilot?(word(objects+own)<<16)|own:0,unsigned(position(d+0xf0d2)));
    rack::refresh(d,objects,seg,full,pilot&&separation.lost);
    if(own&&own<=0xffe8&&word(d+0xc2)==seg&&d[0xc31a]<6){
        pilotGear.update((word(objects+own)<<16)|own,unsigned(position(d+0xf0d2)),(d[0xf0bc]&4)!=0);
        const bool airborne=position(objects+own+10)>256*12;
        surface::speedBrake.sample(pilotGear.key,pilotGear.tick,d[0xc31a]>=2&&airborne&&(d[0xf0bc]&8));
    }
    AirPage pages{ram,d};
    unsigned off=word(d+world+12);
    // A hidden own aircraft is still a caster. Render it temporarily as
    // the first entry, then discard its faces from the cockpit scene.
    bool hidden=groundshade::enhanced&&full&&d[0xc32f]==0&&own&&own<=0xffe8&&
                word(d+0xc2)==seg&&d[0xc31a]<6&&!(objects[own+2]&1);
    for(unsigned count=0;(hidden||(off&&off<=0xffe8))&&count<2048; ++count){
        const bool shadowOnly=hidden;
        hidden=false;
        const unsigned handle=shadowOnly?own:off;
        const bool player=own==handle&&word(d+0xc2)==seg;
        const auto* q=objects+handle;
        if(!shadowOnly)off=word(q+4);
        const unsigned md=word(q);
        // The original engine clears bit 0 on the pilot's own aircraft
        // in cockpit views. Other flags include old visibility results.
        if((!(q[2]&1)&&!shadowOnly)||!md||md>0xffdc)continue;
        if(shadowOnly&&!(d[md+1]&8))continue;
        if(md==0x9f4e){output.sun=true;continue;}
        const uint32_t key=(md<<16)|uint32_t(q-objects);
        const int event=eventModel(md);
        if(event==Flare||event==Chaff){
            if(output.faces.size()+60>8192)continue;
            const unsigned first=unsigned(output.faces.size());
            transientfx::draw(event,q,key,unsigned(position(d+0xf0d2)),camera);
            constexpr float m=.3048f/256.f;
            output.tracks.push_back({key,first,unsigned(output.faces.size()),
               {m*position(q+6),m*position(q+10),m*position(q+14)}});
            if(event==Flare)++current.flares;else ++current.chaff;
            if(event==Chaff)continue; // Only the DOS flare has a line mesh.
        }
        // The first-person jumper already has a detailed body and harness.
        if(event<=Jumper&&event>=Open&&full&&word(d+0xe632)>=185&&word(d+0xc38c)==seg&&
           word(d+0xc38a)==unsigned(q-objects)&&d[0xc32f]==1)continue;
        int tile=shadowsource::index(md);
        if(tile>=0){
            if(!groundshade::enhanced)groundshade::record(output,ram,d,objects,q,tile,md);
            else if(md==0x599e)groundshade::dynamic::jumper(output,ram,d,objects,q);
            continue;
        }
        int kind=md==0x74ae?Missile:md==0x9afa?Smoke:md==0x4fc0?Bullet:md==0x52a2?Crater:event;
        if(!kind&&!(d[md+1]&0x08))continue;
        // TRUCK shares the paged object pool and detail rules with aircraft.
        // Only draw live instances. Never feed them to the air combat tracker.
        const bool truck=md==truckDescriptor;
        if(truck&&player)continue;
        const int exponent=int8_t(d[md+12]);
        if(exponent<-8||exponent>8)continue;
        if(kind==Missile)if(auto release=rack::lookup(unsigned(q-objects))){
            rack::flying(output,*release,objects,camera,(md<<16)|unsigned(q-objects));
            ++current.missiles;
            continue;
        }
        const auto* modelData=event?transientfx::backing(ram,d,md,event):kind?d:pages.data(md);
        if(!modelData)continue;
        const auto* plane=identify(modelData,md,truck?Truck:kind);
        if(!plane)continue;
        const size_t before=output.faces.size();
        if(before>=8192)break;
        int highest=kind?2:output.simple?std::min(1,output.detail):output.detail;
        if(!kind&&output.detail==1){
            double r2=0;
            for(int j=0;j<3;j++){
                const double distance=(double(position(q+6+j*4))-camera.world[j])/65536.;
                r2+=distance*distance;
            }
            const double changeover=word(d+md+16);
            if(r2>changeover*changeover)highest=0;
        }
        // Only nine extra polygons keep the truck on its six tyres. The
        // coarse stock mesh omits them entirely. Retain it as a fallback
        // for a missing page and for period colours at low detail.
        if(truck&&scenery::enabled)highest=1;
        for(int detail=highest;detail>=0;--detail){
            const auto& lv=plane->levels[detail];
            const unsigned m=word(d+md+20+2*detail);
            if(!m||m>0xfff2||lv.vertices.empty()||modelData[m]!=lv.faces||modelData[m+1]!=lv.vertices.size())continue;
            if(append(*plane,lv,m,modelData,q,std::ldexp(.3048f,exponent),camera,palette,player&&!kind,key)){
                if(shadowOnly){
                    output.faces.resize(before);
                    constexpr float m=.3048f/256;
                    output.tracks.push_back({key,0,0,{m*position(q+6),m*position(q+10),m*position(q+14)}});
                    break;
                }
                if(output.faces.size()>before){
                    if(truck){++current.trucks;break;}
                    if(event==Flare)output.tracks.back().end=unsigned(output.faces.size());
                    else if(kind!=Smoke){
                        constexpr float m=.3048f/256.f;
                        output.tracks.push_back({key,unsigned(before),unsigned(output.faces.size()),
                          {m*position(q+6),m*position(q+10),m*position(q+14)},false,detail});
                    }
                    if(kind==Missile)++current.missiles;
                    else if(kind==Smoke)++current.smoke;
                    else if(kind==Bullet)++current.bullets;
                    else if(kind==Crater)++current.craters;
                    else if(kind==Canopy)++current.canopies;
                    else if(event<=Jumper&&event>=Open)++current.jumpers;
                    else if(!kind){++current.aircraft;current.player|=player;}
                }
                break;
            }
            output.faces.resize(before);
        }
    }
    // Keep the upper end of the shadow column below the aeroplane.
    // Its partner can be absent from the exterior list in cockpit view.
    if(groundshade::enhanced)groundshade::dynamic::finish(output);
    else for(auto& sh:output.shadows){
        auto match=[&](unsigned ref){
            if(!ref||ref>0xffe8)return;
            const auto* base=objects+ref;
            const auto* caster=objects+(sh.id&65535);
            if(position(base+6)==position(caster+6)&&position(base+14)==position(caster+14))
                sh.at.y=std::max(sh.at.y,position(base+10)*(.3048f/256.f));
        };
        const unsigned slot=sh.id&65535;
        if(word(d+0xc2)==seg&&slot==word(d+0xc4))match(own);
        for(int j=0;j<5;j++){
            const auto* link=d+0xb93a+4*j;
            if(slot==word(link))match(word(link+2));
        }
    }
    if(full&&!::world::movie)samfx::draw(output,camera,d,objects);
    else samfx::reset();
    output.valid=true;
    ++output.serial;
}
}
