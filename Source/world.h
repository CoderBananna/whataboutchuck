// Live world-space landscape for Virtual Cockpit. GPL-2.0-or-later.
#pragma once
#include "scene3.h"
#include "scenery.h"
#include "film.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <array>
#include <utility>
#include <vector>
#include <map>
#include <cstdio>

namespace world {
using vc::Point;
using vc::Face;
using vc::Scene;
constexpr uint16_t watch[]={0x498c};
static Scene view;
static std::array<bool,256> used{};
static std::array<uint32_t,256> colour{};
static bool movie=false,fullCamera=false;
static int moviePlane=0;
static const Scene &scene() {return view;}
#include "terrainlayers.h"
static uint16_t u(const uint8_t* p){return uint16_t(p[0]|unsigned(p[1])<<8);}
static int s(const uint8_t* p){return int16_t(u(p));}
static int32_t i32(const uint8_t* p){return int32_t(u(p)|uint32_t(u(p+2))<<16);}

// A PNT contains raw vertex triples for up to three detail levels. The DOS
// game compiles most of them into transform instructions at load time.
struct Model {
    unsigned descriptor;
    const char *name;
    std::vector<Point> vertices[3];
};
static Model models[]={
    {0x4d00,"AIRPORT",{}},{0x4f20,"BRIDGE",{}},{0x4f70,"BUILD",{}},
    {0x50f0,"CITY",{}},{0x740e,"HANGAR",{}},{0x745e,"HEDGE",{}},
    {0x8e22,"MOUNT2",{}},{0x8ef6,"MOUNTAIN",{}},{0x97dc,"REVET",{}},
    {0x985c,"RIVER",{}},{0x98e8,"ROAD",{}},{0x9974,"RURAL",{}},
    {0x9aaa,"SAM",{}},
    {0x9a0e,"RURAL2",{}},{0x9e6c,"STRIP",{}},{0x9fbc,"TOWER",{}},{0xa00c,"TREES",{}},
    {0xa14e,"URBAN",{}},{0xa328,"URBAN2",{}},
    {0x51f6,"CLOUD",{}}
};
// Real launcher axes from the loaded SAM.PNT level. The large missile
// in the middle is a symbol, not one of the three perimeter rails.
struct Rail {Point base,muzzle;};
struct Battery {unsigned handle;Point centre;Rail rails[3];};
static std::vector<Battery> batteries;
static bool loaded=false;
// A narrow hysteresis band around a DOS detail transition prevents a
// small camera oscillation toggling an entire building or road each frame.
struct Cutover {unsigned model;Point at;unsigned detail;};
static std::vector<Cutover> cutovers;
static const Model *findModel(unsigned descriptor){
    for(auto &model:models)if(model.descriptor==descriptor)return &model;
    return nullptr;
}
static bool load(){
    loaded=false;
    cutovers.clear();batteries.clear();
    view={};
    for(auto &m:models)for(auto &v:m.vertices)v.clear();
    std::ifstream file("1A.LIB",std::ios::binary|std::ios::ate);
    if(!file)return false;
    auto size=file.tellg();
    if(size<25 || size>4194304)return false;
    std::vector<uint8_t> data(static_cast<size_t>(size));
    file.seekg(0);if(!file.read(reinterpret_cast<char*>(data.data()),data.size()))return false;
    const auto *lib=data.data();
    if(std::memcmp(lib,"EALIB",5))return false;
    unsigned count=u(lib+5),directory=7+18*count;
    if(directory>data.size())return false;
    for(unsigned i=0;i<count;++i){
        auto *entry=lib+7+i*18;
        if(entry[13])continue;
        unsigned start=i32(entry+14),end=i+1<count?unsigned(i32(entry+32)):unsigned(data.size());
        if(start<directory||start>end||end>data.size()||end-start<28)continue;
        auto *p=lib+start;
        for(auto &m:models){
            auto filename=std::string(m.name)+".PNT";
            if(std::memcmp(entry,filename.c_str(),filename.size()+1))continue;
            for(unsigned level=0;level<3;++level){
                unsigned a=u(p+4+2*level),b=u(p+10+2*level);
                if(a<28 || b<=a || b>end-start || (b-a)%6 || b-a>6*128)continue;
                auto &out=m.vertices[level];
                out.clear();
                for(;a<b;a+=6)out.push_back({float(s(p+a)),float(s(p+a+2)),float(s(p+a+4))});
                loaded=true;
            }
        }
    }
    return loaded;
}

struct Camera {
    Point right,up,forward;
    static float dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
    static Point row(const uint8_t *p,float norm){
        return {s(p)/norm,s(p+2)/norm,s(p+4)/norm};
    }
    Point transform(Point v)const{return {dot(right,v),dot(up,v),dot(forward,v)};}
    bool valid()const{
        return std::abs(dot(right,right)-1)<.025f && std::abs(dot(up,up)-1)<.025f &&
            std::abs(dot(forward,forward)-1)<.025f && std::abs(dot(right,up))<.025f &&
            std::abs(dot(right,forward))<.025f && std::abs(dot(up,forward))<.025f;
    }
};
struct Item {
    const Model *model;
    const uint8_t *object;
    const uint8_t *records;
    unsigned mesh,level;
    unsigned slot;
    Point origin;
};
#include "ruins.h"
#include "samrail.h"
static void emit(const Item &t,const Camera &cam,const uint8_t *d,const uint32_t *palette,
                 groundpaint::Plan* ground=nullptr){
    unsigned base=t.mesh;
    auto &v=t.model->vertices[t.level];
    if(base>0xb000||v.empty()||v.size()!=t.records[base+1]||t.records[base]>96)return;
    unsigned shift=d[t.model->descriptor+12];
    if(shift>6)return;
    int yaw=(t.object[2]&2)?0:s(t.object+18);
    float angle=yaw*.002181661565f; // 2880 per turn
    float scale=(1u<<shift)*.3048f;
    float c=std::cos(angle)*scale,b=std::sin(angle)*scale;
    if(yaw%720==0){
        // Keep shared edges coincident on the map's cardinal grid.
        c=std::round(c/scale)*scale;b=std::round(b/scale)*scale;
    }
    Point points[128];
    for(size_t i=0;i<v.size();++i){
        auto p=v[i];
        points[i]=cam.transform({t.origin.x+c*p.x-b*p.z,t.origin.y+scale*p.y,t.origin.z+b*p.x+c*p.z});
    }
    unsigned offset=base+14;
    for(int n=0;n<t.records[base]&&view.faces.size()<16384;++n){
        if(offset>0xffd0)return;
        const auto *r=t.records+offset;
        unsigned type=r[0]&7;
        if(type==3 && t.model->descriptor==0x51f6){
            unsigned vertex=r[7];
            if(vertex>=v.size())return;
            // DOS projects the centre and a second point one radius
            // to its right, then draws a dithered disc between the bounds.
            view.clouds.push_back({points[vertex],u(r+5)*scale,palette[r[3]]&0xffffff});
            offset+=8;
            continue;
        }
        if(type>1)return;
        unsigned count=type?2:r[6];
        if(count<(type?2u:3u)||count>24)return;
        const auto *idx=r+(type?5:7);
        offset+=7+(type?0:count);
        for(unsigned i=0;i<count;++i)if(idx[i]>=v.size())return;
        if(ground&&type==1&&t.level==1&&t.model->descriptor==0x9aaa&&vc::samPass&&!movie&&
           (n==43||n==46||n==49)){
            launchRail(points[idx[0]],points[idx[1]],t.origin.y);
            continue;
        }
        // BRIDGE.PNT contains two deck colours sharing the same four
        // vertices, with reversed windings and different diagonals. The
        // double-sided terrain pass must submit this surface only once.
        const bool deck=t.model->descriptor==0x4f20&&count==4&&(n==3||n==9);
        if(deck&&n==3)continue;
        Face f;
        // Material 42 receives aircraft shadows on every opaque landscape
        // surface, including buildings, vegetation and painted lines.
        // Weather discs travel through the separate cloud pass above.
        if(t.model->descriptor!=0x51f6)f.texture=deck?43:42;
        used[r[3]]=true;colour[r[3]]=palette[r[3]];
        f.rgb=palette[r[3]]&0xffffff;
        f.points.reserve(count);
        for(unsigned i=0;i<count;++i){
            auto p=points[idx[i]];
            if(type&&p.y==0)p.y=.12f; // raised strokes on the map only
            f.points.push_back(p);
        }
        if(ground&&!type)scenery::paint(f,t.model->descriptor,t.level,n,r[3],v,idx);
        if(ground&&!type&&ruins::enabled&&!movie&&ruins::collect(t,idx[0],n,f))continue;
        if(ground&&!type)groundpaint::add(*ground,view.faces.size(),t.model->descriptor,f);
        view.faces.push_back(std::move(f));
    }
}

// The main world pass has already updated the camera and palette. Read
// the static cell lists before the DOS camera's visibility decisions can
// limit the geometry available to a second, independently rotating view.
static void observe(const uint8_t *ram,const uint16_t *regs,const uint32_t *palette){
    if(!loaded||!ram||!regs)return;
    if(ruins::enabled&&regs[1]==ruins::shotIP){ruins::shot(ram,regs);return;}
    if(!palette||regs[1]!=0x498c)return;
    unsigned cs=regs[0],ds=regs[2];
    if(ds>0x9000||ds!=cs+0x2bb9)return;
    const auto *op=ram+cs*16+0x498c,*d=ram+ds*16;
    if(u(op)!=0xcde8||u(op+2)!=0xa13d||u(op+4)!=0xe90a)return;
    // The F-4 also draws a tiny instrument viewport with this routine.
    // Keep the pilot's view intact when the instrument updates.
    bool cut=film::viewport(d);
    if(!cut&&(u(d+0xe628)!=0||u(d+0xe62a)!=319))return;
    vc::preferences(view,d);
    movie=cut;fullCamera=!cut&&u(d+0xe632)>=185;
    if(movie)moviePlane=std::clamp(int(d[0xc31a]),0,5);
    view.valid=false;
    
    view.clouds.clear();
    unsigned map=u(d+0xe820);
    if(!map||map>0xffe0)return;
    unsigned objects=u(d+0xe840),grid=u(d+map+14);
    if(!objects||objects>0x9000||!grid||grid>0x9000||u(d+map+10)!=objects)return;
    unsigned w=u(d+map+4),h=u(d+map+6),base=u(d+map+8);
    if(!w||!h||w>32||h>32||base+4*w*h>65536)return;
    Camera cam{Camera::row(d+0xe842,16384.f),Camera::row(d+0xe848,14244.f),Camera::row(d+0xe84e,16384.f)};
    if(!cam.valid())return;
    int zoom=s(d+0xe836);
    if(zoom<4||zoom>14)return;
    view.fx=float(1u<<zoom); view.fy=view.fx*(14244.f/16384.f);
    view.cx=s(d+0xe634)+.5f;view.cy=s(d+0xe636)+.5f;
    view.up=cam.transform({0,1,0});view.units=1.f;
    constexpr float metres=.3048f/256;
    view.height=i32(d+0xe826)*metres;
    view.east=i32(d+0xe822)*metres;view.north=i32(d+0xe82a)*metres;
    view.eastDir=cam.transform({1,0,0});view.northDir=cam.transform({0,0,1});
    const auto *cells=ram+grid*16,*table=ram+objects*16;
    std::array<uint8_t,8192> seen{};
    // Retain one world-coordinate mesh. Compare full object records, grid
    // identity and active palette, never the camera or the aircraft position.
    static std::vector<uint8_t> previous,keys;
    keys.clear();
    auto record=[&](const void* b,size_t n){auto a=(const uint8_t*)b;keys.insert(keys.end(),a,a+n);};
    bool destructible=ruins::enabled&&!movie;
    keys.push_back(uint8_t(destructible));
    if(destructible){
        ruins::begin(unsigned(i32(d+0xf0d2)),map,objects);
        record(&ruins::revision,sizeof ruins::revision);
    }
    record(d+map+4,8);record(d+map+14,2);
    keys.push_back(uint8_t(view.detail));
    const bool showRails=vc::samPass&&!movie;
    keys.push_back(uint8_t(showRails));
    batteries.clear();
    bool repaint=false;
    for(int j=0;j<256;++j)if(used[j]&&colour[j]!=palette[j])repaint=true;
    static std::vector<Item> list;list.clear();
    list.reserve(800);
    size_t changes=0;
    int visited=0;
    for(unsigned i=0;i<w*h;++i){
        for(unsigned k=u(cells+base+4*i);k && k<=65512;k=u(table+k+4)){
            if(seen[k/8]&(1u<<(k%8)))break;
            seen[k/8]|=uint8_t(1u<<(k%8));
            if(++visited>4096)return;
            auto *p=table+k;
            if(!(p[2]&1))continue;
            unsigned descriptor=u(p);
            const Model *model=findModel(descriptor);
            if(!model)continue;
            auto *obj=d+descriptor;
            // Distances and detail cutovers are stored in 256 ft steps.
            // The cached visibility flags vary with every camera movement.
            // Only presence, heading, model, scale and position affect the mesh.
            record(p,2);keys.push_back(p[2]&2);record(p+6,(p[2]&2)?12:14);record(obj+12,1);
            auto position=[&](int a){return i32(p+6+a)*metres;};
            // High keeps detailed strips out to the edge of the map. Medium
            // uses each original changeover radius in 256-foot units. Only
            // a level transition, not a camera movement, invalidates the mesh.
            unsigned level=view.detail>0&&!model->vertices[1].empty()&&u(obj+22)?1:0;
            if(showRails&&descriptor==0x9aaa&&model->vertices[1].size()==69&&u(obj+22)){
                // Even low detail needs a real rail under a departing round.
                level=1;
                if(batteries.size()<128){
                    Battery site{k,{position(0),position(4),position(8)},{}};
                    float angle=(p[2]&2)?0:s(p+18)*.002181661565f;
                    float unit=.3048f*(1u<<std::min<int>(6,obj[12]));
                    float c=std::cos(angle)*unit,b=std::sin(angle)*unit;
                    auto local=[&](int j){
                        auto v=model->vertices[1][j];
                        return Point{site.centre.x+c*v.x-b*v.z,site.centre.y+v.y*unit,site.centre.z+b*v.x+c*v.z};
                    };
                    for(int r=0;r<3;r++)site.rails[r]={local(15+13*r),local(14+13*r)};
                    batteries.push_back(site);
                }
            }else if(level&&view.detail==1){
                const float dx=position(0)-view.east,dy=position(4)-view.height,dz=position(8)-view.north;
                float radius=u(obj+16)*256.f*.3048f;
                if(changes<cutovers.size()){
                    const auto& prior=cutovers[changes];
                    if(prior.model==descriptor&&prior.at.x==position(0)&&prior.at.y==position(4)&&prior.at.z==position(8))
                        radius*=prior.detail?1.025f:.975f;
                }
                if(dx*dx+dy*dy+dz*dz>radius*radius)level=0;
                const Cutover current{descriptor,{position(0),position(4),position(8)},level};
                if(changes<cutovers.size())cutovers[changes]=current;
                else cutovers.push_back(current);
                ++changes;
            }
            // Keep the same individual walls across detail cutovers.
            if(destructible&&ruins::structural(descriptor)){
                if(!model->vertices[1].empty()&&u(obj+22))level=1;
                record(&k,sizeof k);
            }
            keys.push_back(uint8_t(level));
            unsigned mesh=u(obj+20+2*level);
            const auto *records=d;
            unsigned segment=u(obj+38);
            if(segment){
                // Several building models share one DOS scratch slot.
                // Read their resident source records, before paging.
                if(segment>0x9000||mesh<u(obj+20))continue;
                records=ram+segment*16;
                mesh=mesh-u(obj+20)+u(obj+36);
            }
            list.push_back({model,p,records,mesh,level,k,{position(0),position(4),position(8)}});
        }
    }
    cutovers.resize(changes);
    if(repaint||previous!=keys||view.faces.empty()){
        if(ruins::enabled)ruins::sites.clear();
        used.fill(false);
        previous.swap(keys);view.faces.clear();
        Camera identity{{1,0,0},{0,1,0},{0,0,1}};
        groundpaint::Plan ground;
        ground.reserve(list.size());
        for(auto &t:list)emit(t,identity,d,palette,&ground);
        groundpaint::resolve(ground,view.faces);
        ++view.terrainRevision;
    }
    // CLOUD is dynamic. The game maintains nine offsets into the object
    // table. Its Clouds option clears both B6 and each object's active bit.
    const Model *cloud=findModel(0x51f6);
    view.cloudSwitch=cloud && d[0xb6] && d[0x3608];
    if(view.cloudSwitch && objects==u(d+0x94)){
        for(unsigned i=0;i<9;++i){
            unsigned k=u(d+0xbc1e + i*2);
            if(!k||k>65512)continue;
            auto *p=table+k;
            if(!(p[2]&1)||u(p)!=0x51f6)continue;
            auto delta=[&](int a){return (int64_t(i32(p+6+a))-i32(d+0xe822+a))*metres;};
            const Point centre={delta(0),delta(4),delta(8)};
            emit({cloud,p,d,u(d+cloud->descriptor+20),0,0,centre},cam,d,palette);
        }
        std::sort(view.clouds.begin(),view.clouds.end(),[](const vc::Cloud&a,const vc::Cloud&b){
            return Camera::dot(a.centre,a.centre)>Camera::dot(b.centre,b.centre);
        });
    }
    view.valid=true; ++view.serial;
}
}
