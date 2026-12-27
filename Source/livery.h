// Flight Deck aircraft paint, GPL-2.0-or-later.
// Vertices come from the user's local 1a.lib. No geometry is stored in the PNG.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

bool readPanelImage(const std::string&,const std::string&,std::vector<uint32_t>&,int,int);

namespace livery {
constexpr int Size=512;
struct UVQ {float u,v,q;};
static inline UVQ lerp(const UVQ &a,const UVQ &b,float t){
    return {a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,a.q+(b.q-a.q)*t};
}
struct XYZ {int x,y,z;};
struct Skin {
    const char *id;
    int offset,bytes;
    // Offsets in the original game's DS. Each face list starts 14 bytes
    // after its header and ends before the draw tree, not at the next level.
    unsigned base[3],limit[3],tag=0;
    unsigned faces[3]={};
    std::vector<XYZ> vertices[3];
    std::vector<uint32_t> mip[7];
    int extent=0,front=0,rear=0,top=0,bottom=0;
};
static Skin kit[]={
    {"p51",   0x68e1,1240,{0x904c,0x9083,0x927d},{0x907b,0x9203,0x95c4}},
    {"fw190", 0x3215,1477,{0x6c0e,0x6c45,0x6e29},{0x6c3d,0x6d8c,0x7201}},
    {"f86",   0x2b28,1333,{0x6210,0x625d,0x64c6},{0x6251,0x6407,0x6874}},
    {"mig15", 0x55de,1165,{0x806e,0x80bb,0x82c3},{0x80af,0x8229,0x8542}},
    {"f4",    0x25d0,1174,{0x5b02,0x5b35,0x5d30},{0x5b2d,0x5c8d,0x5fca}},
    {"mig21", 0x5ec4,1115,{0x87c0,0x87f1,0x89d3},{0x87e9,0x8966,0x8c94}},
    {"b17",   0x0581,1778,{0xa5a2,0xa5d9,0xa94f},{0xa5d1,0xa828,0xad51}},
    {"b29",  0x0d5e,1312,{0xce34,0xce69,0xd028},{0xce61,0xcfc6,0xd43e},0xd590},
    {"b52",  0x127e,1240,{0xce34,0xce81,0xd06d},{0xce75,0xd003,0xd3de},0xd524},
    {"f105",  0x217e,1106,{0xce34,0xce9f,0xd113},{0xce8f,0xd08c,0xd43b},0xd57e},
    {"l5",  0x3bc5, 585,{0xce34,0xcf47},{0xcf06,0xd084},0xd0f2},
    {"me109",  0x3ef1,1136,{0x78aa,0x78e1,0x7b17},{0x78d9,0x7a67,0x7d53},0x7e37},
    {"me110",  0x4361,1789,{0xce34,0xce6b,0xd333},{0xce63,0xd1c8,0xd72b},0xd861},
    {"me163",  0x4b3c, 732,{0xce34,0xce81,0xcff7},{0xce75,0xcfa8,0xd182},0xd1fb},
    {"me262",  0x4eae,1594,{0xce34,0xce9b,0xd17a},{0xce8b,0xd0e3,0xd530},0xd626},
    {"mig17",  0x5b26, 926,{0xce34,0xce81,0xd0f6},{0xce75,0xd02c,0xd2ec},0xd403},
    {"p47",  0x6471,1136,{0xce34,0xce6d,0xd07a},{0xce65,0xd000,0xd282},0xd34f},
    {"yak9",  0x7f26, 951,{0xce34,0xce6b,0xd046},{0xce63,0xcfd0,0xd21f},0xd2d8},
};
static uint16_t read16(const uint8_t* p){return uint16_t(p[0]|(p[1]<<8));}
static bool enabled=false;
static unsigned loaded=0;
static uint64_t painted=0;
static std::vector<uint32_t> colours;
static bool load(Skin &s,std::ifstream& lib){
    std::vector<uint8_t> b(s.bytes);
    lib.clear();lib.seekg(s.offset);
    if(!lib.read((char*)b.data(),s.bytes))return false;
    s.extent=s.front=s.rear=s.top=s.bottom=0;
    for(int l=0;l<3;++l){
        const int first=read16(b.data()+4+2*l),end=read16(b.data()+10+2*l);
        if(!s.base[l]&&!first&&!end)continue; // L-5 has only two levels
        const int colours=read16(b.data()+16+2*l);
        int next=l<2?read16(b.data()+6+2*l):0;
        if(!next)next=s.bytes;
        if(colours!=end+(end-first)/6||next<=colours||next>s.bytes||next-colours>255)return false;
        s.faces[l]=unsigned(next-colours);
        if(first<28 || end<=first || end>s.bytes || (end-first)%6 || end-first>6*256)return false;
        auto &v=s.vertices[l];v.clear();
        for(int pos=first;pos<end;pos+=6){
            const auto p=b.data()+pos;
            XYZ t{int16_t(read16(p)),int16_t(read16(p+2)),int16_t(read16(p+4))};
            s.extent=std::max(s.extent,std::abs(t.x));
            s.front=std::max(s.front,t.z);s.rear=std::min(s.rear,t.z);
            s.top=std::max(s.top,t.y);s.bottom=std::min(s.bottom,t.y);
            v.push_back(t);
        }
    }
    if(!s.extent || s.front<=s.rear || s.top<=s.bottom)return false;
    auto &img=s.mip[0];
    if(!readPanelImage("Skins",s.id,img,Size,Size) || img.size()!=Size*Size)return false;
    // Premultiply before filtering. An unpainted texel keeps its original shade.
    for(auto &p:img){
        unsigned a=p>>24,v=a<<24;
        for(int c=0;c<24;c+=8)v|=(((p>>c&255)*a+127)/255)<<c;
        p=v;
    }
    for(int l=1;l<7;l++){
        const int w=Size>>l;
        s.mip[l].resize(w*w);
        for(int y=0;y<w;y++)for(int x=0;x<w;x++){
            const auto p=&s.mip[l-1][y*4*w+2*x];
            unsigned v=0;
            for(int c=0;c<32;c+=8){
                unsigned sum=(p[0]>>c&255)+(p[1]>>c&255)+(p[2*w]>>c&255)+(p[2*w+1]>>c&255);
                v|=((sum+2)/4)<<c;
            }
            s.mip[l][y*w+x]=v;
        }
    }
    return true;
}
struct Surface {
    UVQ vertices[24];
    const uint32_t* texture=nullptr;
    int w=0;
};
// Ten non-player aircraft swap their face lists into the same DOS slot.
// Even consecutive level-zero draws may both start at CE34. A shorter
// page can leave a previous name in the tail, so check all level sizes
// against the point file as well as the live page name. No writes to DOS.
static const Skin* modelFor(const uint8_t* ds,unsigned base,unsigned rec,unsigned& level) {
    if(!base||rec<base+14)return nullptr;
    for(const auto& s:kit){
        for(unsigned l=0;l<3;l++){
            if(s.base[l]!=base||rec>=s.limit[l])continue;
            if(s.tag){
                if(s.mip[0].empty()||std::memcmp(ds+s.tag,s.id,std::strlen(s.id)+1))continue;
                bool matches=true;
                for(unsigned j=0;j<3&&s.base[j];j++)
                    if(ds[s.base[j]]!=s.faces[j]||ds[s.base[j]+1]!=s.vertices[j].size())matches=false;
                if(!matches)continue;
            }
            level=l;
            return &s;
        }
    }
    return nullptr;
}
template<class Point>
static void map(Surface& out,const Point* points,const Skin& s,unsigned level,const uint8_t* data,
                const uint8_t* ids,const uint8_t* pairs,int n,int grid) {
    if(!enabled || n<3 || n>24 || level>=3 || s.mip[0].empty())return;
    auto &model=s.vertices[level];
    const unsigned table=read16(data+0x6a4);
    float areaXZ=0,areaZY=0,projected=0;
    for(int i=0,j=n-1;i<n;j=i++){
        if(ids[i]>=model.size()||ids[j]>=model.size())return;
        const auto a=model[ids[j]],b=model[ids[i]];
        areaXZ+=float(a.x)*b.z-float(a.z)*b.x;
        areaZY+=float(a.z)*b.y-float(a.y)*b.z;
        projected+=points[j].x*points[i].y-points[j].y*points[i].x;
        unsigned v=table+16u*ids[i];
        if(v>0xfff0 || read16(data+v+12)!=read16(pairs+4*i)
                     || read16(data+v+14)!=read16(pairs+4*i+2))return;
        int32_t depth;
        std::memcpy(&depth,data+v+8,4);
        if(depth<=0)return;
        out.vertices[i].q=1.0f/float(depth);
    }
    const bool side=std::abs(areaZY)>std::abs(areaXZ);
    const float unitX=248.0f/s.extent,unitY=112.0f/(s.top-s.bottom);
    const float unitZ=(side?496.0f:368.0f)/(s.front-s.rear);
    float area=std::abs(side?areaZY*unitY:areaXZ*unitX)*unitZ;
    projected=std::abs(projected)*grid*grid;
    if(projected<0.01f || area<0.01f)return;
    int lod=0;
    while(lod<6 && area>projected*2){++lod;area*=0.25f;}
    out.w=Size>>lod;
    out.texture=s.mip[lod].data();
    for(int i=0;i<n;i++){
        auto a=model[ids[i]];
        auto &p=out.vertices[i];
        float bias=p.q/float(1<<lod);
        p.u=(side? 8+(a.z-s.rear)*unitZ:256+a.x*unitX)*bias;
        p.v=(side?392+(s.top-a.y)*unitY:8+(s.front-a.z)*unitZ)*bias;
    }
}
// Interpolate u/z, v/z and 1/z between the very same edge intersections used
// for coverage. The division belongs here, after perspective interpolation.
static inline uint32_t blend4(uint32_t a,uint32_t b,unsigned t){
    // Interpolate two premultiplied channels at a time.
    const unsigned mask=0x00ff00ff,u=256-t;
    const auto rb=(((a&mask)*u+(b&mask)*t)>>8)&mask;
    const auto ag=(((a>>8&mask)*u+(b>>8&mask)*t)>>8)&mask;
    return rb|(ag<<8);
}
static inline void span(const Surface& surface,uint32_t* dst,int first,int last,
                        float left,float right,UVQ a,UVQ b,uint32_t base){
    const int w=surface.w;
    float inv=1.0f/(right-left);
    auto q=lerp(a,b,(first+0.5f-left)*inv);
    UVQ step={(b.u-a.u)*inv,(b.v-a.v)*inv,(b.q-a.q)*inv};
    unsigned light=std::max({base&255,base>>8&255,base>>16&255});
    unsigned shade=88+(light*167+127)/255;
    for(int x=first;x<last;x++,q.u+=step.u,q.v+=step.v,q.q+=step.q){
        if(q.q<=0){dst[x]=base;continue;}
        float z=1.0f/q.q;
        float x0=std::clamp(q.u*z-.5f,0.f,float(w-1));
        float y0=std::clamp(q.v*z-.5f,0.f,float(w-1));
        int u=int(x0),v=int(y0),u1=std::min(u+1,w-1);
        const uint32_t* s=surface.texture+v*w;
        const uint32_t* t=surface.texture+std::min(v+1,w-1)*w;
        unsigned fx=unsigned(256*(x0-u)),fy=unsigned(256*(y0-v));
        const uint32_t texel=blend4(blend4(s[u],s[u1],fx),blend4(t[u],t[u1],fx),fy);
        unsigned a=texel>>24;
        if(!a){dst[x]=base;continue;}
        unsigned result=0;
        for(int c=0;c<24;c+=8)
            result|=(((texel>>c&255)*shade+(base>>c&255)*(255-a)+127)/255)<<c;
        dst[x]=result;
    }
}
} // namespace livery

static void liveryStart(bool enabled){
    livery::enabled=false;livery::loaded=0;livery::painted=0;
    for(auto &s:livery::kit)for(auto &m:s.mip)m.clear();
    if(!enabled)return;
    std::ifstream lib("1a.lib",std::ios::binary|std::ios::ate);
    if(!lib || lib.tellg()!=34426)return;
    for(auto &s:livery::kit){
        if(livery::load(s,lib))++livery::loaded;
        else s.mip[0].clear();
    }
    livery::enabled=livery::loaded!=0;
}
