// Flight Deck terrain pass. GPL-2.0-or-later.
// The emulation thread only publishes clipped primitives. The display thread
// matches these against the actual VGA page after the libretro time slice.
#pragma once
#include "vector.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

extern "C" void retro_yterrain_set(void (*)(const uint8_t*,const uint16_t*,const uint32_t*));
extern "C" void retro_yterrain_watch(const uint16_t*,unsigned);

namespace airground {
using airvector::Face;
using airvector::Point;
using airvector::word;
constexpr int W=320,H=200,S=4,K=S*2,Pitch=W*K;
constexpr int Limit=384,History=5;
constexpr uint8_t Block=30,Empty=31;
constexpr uint32_t NoPaint=1u<<Block,Clear=1u<<Empty;
struct Scene {
    Face shapes[Limit];
    uint16_t river[Limit];
    int reaches;
    uint32_t colours[Block], ramp[31];
    int count,draws,slots,y0,y1;
    bool active,gradient;
    float nx,ny,offset;
    unsigned serial;
    float distance(float x,float y) const { return x*nx+y*ny+offset; }
};
static Scene working{}, ring[History]{};
static unsigned produced=0;

static bool landscape(uint16_t model,uint16_t record){
    // Only known land models. The aircraft, shadows, tracers, gunsight,
    // instruments and effects keep their own presentation paths.
    static constexpr uint16_t ranges[][2]={
        {0x5140,0x51cd},                           // road grid
        {0x8e82,0x8ede},{0x8f56,0x8f96},           // faceted hills
        {0x98ac,0x98c1},{0x98c5,0x98de},           // water
        {0x9938,0x994d},{0x9951,0x996a},           // individual roads
        {0x99c4,0x99fe},{0x9a5e,0x9a98},           // fields
        {0xa05c,0xa0de},{0xa19e,0xa1d0},
        {0xa1da,0xa2d8},{0xa378,0xa3aa},{0xa3b4,0xa4b2} // land and buildings
    };
    for(auto &r:ranges) if(model==r[0])return record>=r[0]+14 && record<r[1];
    return false;
}

// The river consists of individually projected sections. Integer division
// can leave their endpoints a VGA pixel apart. Only join sections that run
// away from the common point in opposite directions.
static void joinRiver(Scene &m) {
    for(int i=0;i<m.reaches;++i){
        auto &a=m.shapes[m.river[i]];
        for(int j=0;j<i;++j){
            auto &b=m.shapes[m.river[j]];
            if(a.colour!=b.colour)continue;
            for(int u=0;u<2;++u)for(int v=0;v<2;++v){
                auto &p=a.v[u],&q=b.v[v];
                if(std::abs(p.x-q.x)>1 || std::abs(p.y-q.y)>1)continue;
                float ax=a.v[1-u].x-p.x,ay=a.v[1-u].y-p.y;
                float bx=b.v[1-v].x-q.x,by=b.v[1-v].y-q.y;
                float dot=ax*bx+ay*by;
                if(dot>=0 || dot*dot<.25f*(ax*ax+ay*ay)*(bx*bx+by*by))continue;
                p=q=Point{(p.x+q.x)*.5f,(p.y+q.y)*.5f};
            }
        }
    }
}

static void capture(const uint8_t *ram,const uint16_t *regs,const uint32_t *pal) {
    if(!ram||!regs||!pal)return;
    const uint16_t cs=regs[0],ip=regs[1],ds=regs[2];
    if(ds>0x9000 || unsigned(ds)!=unsigned(cs)+0x2bb9)return;
    const uint8_t *op=ram+cs*16u+ip,*d=ram+ds*16u;
    auto &m=working;
    if(ip==0x498c) {
        // One call per world render, immediately before the horizon.
        m.active=false;
        if(word(op)!=0xcde8 || word(op+2)!=0xa13d || word(op+4)!=0xe90a)return;
        int y0=word(d+0xe62c),y1=word(d+0xe62e)+1;
        if(word(d+0xe628)!=0 || word(d+0xe62a)!=319 || y1>H || y0>=y1)return;
        m.count=m.draws=m.slots=m.reaches=0;
        m.y0=y0;m.y1=y1;m.active=true;m.gradient=false;
        m.nx=m.ny=m.offset=0.f;
        for(int i=0;i<31;++i)m.ramp[i]=pal[224+i]&0xffffff;
        return;
    }
    if(!m.active)return;
    if(ip==0x8af6) {
        // The game has projected the right and left points of its horizon.
        if(regs[4]!=ds || regs[12]<0x1c0 || word(op)!=0x2ea1 || word(op+2)!=0x39e6)return;
        auto b=d+regs[12];
        float x=int16_t(word(b-0x1ae)), y=int16_t(word(b-0x1ac));
        float dx=int16_t(word(b-0x1b2))-x, dy=int16_t(word(b-0x1b0))-y;
        float len=std::sqrt(dx*dx+dy*dy);
        if(len<20 || len>4096)return;
        m.nx=-dy/len;m.ny=dx/len;
        m.offset=-(x+0.5f)*m.nx-(y+0.5f)*m.ny;
        m.gradient=true;
        return;
    }
    if(ip==0x49b0) {
        // End of the object's painter-order loop, ahead of the cockpit.
        m.active=false;
        if(word(op)!=0x3e80 || word(op+2)!=0x00b8 || (!m.draws&&!m.gradient))return;
        if(m.reaches>1)joinRiver(m);
        m.serial=++produced;
        ring[m.serial%History]=m;
        return;
    }
    bool line=ip==0xb286;
    if((!line && ip!=0xb132)||op[0]!=0x9a||word(op+3)!=cs||word(op+1)!=(line?0x21ae:0x1946))return;
    unsigned record=word(d+(line?0xc9e:0xc78));
    if(record<14 || record>0xffe0 || m.count>=Limit){m.active=false;return;}
    const uint8_t *r=d+record;
    unsigned n=line?2:word(d+0xc7a);
    if((r[0]&7)!=int(line) || n<(line?2u:3u) || n>airvector::MaxVertices)return;
    unsigned model=word(d+0xea14);
    bool valid=landscape(uint16_t(model),uint16_t(record)) && r[4]==0xff;
    auto &f=m.shapes[m.count];
    const uint8_t *pairs=d+(line?0xc7c:0xa50);
    int xmin=W,ymin=H,xmax=-1,ymax=-1;
    for(unsigned i=0;i<n;++i) {
        int x=int16_t(word(pairs+i*4)),y=int16_t(word(pairs+i*4+2));
        xmin=std::min(xmin,x);ymin=std::min(ymin,y);
        xmax=std::max(xmax,x);ymax=std::max(ymax,y);
        f.v[i]={float(x)+0.5f,float(y)+0.5f};
    }
    if(xmax<0 || ymax<m.y0 || xmin>=W || ymin>=m.y1)return;
    f.count=uint8_t(n);f.colour=Block;
    // Wide roads and waterways are built from two end pairs. From a
    // distance both sides can round to the same VGA row. Keep a narrow
    // visible stroke where the projected quad would otherwise disappear.
    if(valid && (model==0x98c5 || model==0x9951) && n==4) {
        auto v=f.v;
        float dx=(v[2].x+v[3].x-v[0].x-v[1].x)*.5f;
        float dy=(v[2].y+v[3].y-v[0].y-v[1].y)*.5f;
        float length=std::sqrt(dx*dx+dy*dy);
        if(length>2.f){
            float nx=-dy/length,ny=dx/length;
            auto width=[&](int a,int b){return (v[b].x-v[a].x)*nx+(v[b].y-v[a].y)*ny;};
            if(width(0,1)+width(3,2)<0){nx=-nx;ny=-ny;}
            auto expand=[&](int a,int b){
                float increase=(.88f-width(a,b))*.5f;
                if(increase<=0 || increase>1.f)return;
                v[a].x-=increase*nx;v[a].y-=increase*ny;
                v[b].x+=increase*nx;v[b].y+=increase*ny;
            };
            expand(0,1);expand(3,2);
        }
    }
    if(valid){
        uint32_t rgb=pal[r[3]]&0xffffff;
        int c=0;while(c<m.slots && m.colours[c]!=rgb)++c;
        if(c<Block){
            if(c==m.slots)m.colours[m.slots++]=rgb;
            f.colour=uint8_t(c);
            if(line && model==0x98ac)m.river[m.reaches++]=uint16_t(m.count);
            ++m.draws;
        }
    }
    ++m.count;
}

// Match the roads and field boundaries in the visible page. DOS may already
// be constructing the next page off screen when a display frame is due.
static int rank(const Scene &m,const uint32_t* src) {
    int samples=0,hit=0;
    for(int p=0;p<m.count;++p){
        const Face &f=m.shapes[p];
        if(f.colour==Block)continue;
        uint32_t colour=m.colours[f.colour];
        Point a=f.v[0];
        for(int j=1;j<(f.count==2?2:f.count+1);++j){
            Point b=f.v[j%f.count];
            float dx=b.x-a.x,dy=b.y-a.y;
            int steps=std::min(96,1+int(std::max(std::abs(dx),std::abs(dy))/5));
            for(int k=0;k<=steps;++k){
                float t=float(k)/steps;
                int x=int(a.x+t*dx),y=int(a.y+t*dy);
                if(x<1||x>=W-1||y<=m.y0||y>=m.y1-1)continue;
                const uint32_t *s=src+y*W+x;
                ++samples;
                if((*s&0xffffff)==colour)hit+=4;
                else if((s[-1]&0xffffff)==colour || (s[1]&0xffffff)==colour ||
                        (s[-W]&0xffffff)==colour || (s[W]&0xffffff)==colour)hit+=2;
            }
            a=b;
        }
    }
    int ground=0,band=0;
    for(int y=m.y0+1;y<m.y1;y+=8)for(int x=3;x<W;x+=8) {
        uint32_t c=src[y*W+x]&0xffffff;
        if(c==m.ramp[0] || c==m.ramp[30])++ground;
        if(!m.gradient || std::abs(m.distance(x+.5f,y+.5f))>36.f)continue;
        for(int i=1;i<30;++i)if(c==m.ramp[i]) {
            float error=std::abs(m.distance(x+.5f,y+.5f)-(i<16?(i-16)*2.f:(i-16)*.67f));
            if(error<10.f)band+=int(10-error);
            break;
        }
    }
    if(ground<25 && band<80)return 0;
    if(samples>=16 && hit*100<samples*64)return 0;
    if(samples<16 && band<80)return 0;
    return 1+hit*500/(samples+12)+band;
}

// Recover the spacing of the VGA colour bands from the visible page along
// the measured horizon normal. This follows roll, pitch and the active zoom.
struct Sky {
    uint32_t table[1025];
    float lo,hi;
    bool valid;
    uint32_t sample(float distance) const {
        int i=std::clamp(int(distance*8)+512,0,1024);
        return table[i];
    }
    void build(const Scene &m,const uint32_t *src) {
        valid=false;
        if(!m.gradient)return;
        float sums[31]{},pos[31]{};
        int n[31]{};
        for(int y=m.y0;y<m.y1;++y)for(int x=(y&3);x<W;x+=4) {
            float d=m.distance(x+.5f,y+.5f);
            if(d< -58.f || d>32.f)continue;
            uint32_t c=src[y*W+x]&0xffffff;
            if(c==m.ramp[30] || c==m.ramp[0])continue;
            for(int i=1;i<30;++i)if(c==m.ramp[i]){
                sums[i]+=d;++n[i];break;
            }
        }
        int ids[31]{},count=0;
        for(int i=1;i<30;++i)if(n[i]>=3) {
            pos[i]=sums[i]/n[i];
            if(count && pos[ids[count]]+.1f>=pos[i])continue;
            ids[++count]=i;
        }
        if(count<6)return;
        pos[0]=lo=pos[ids[1]]-2.f;
        pos[30]=hi=pos[ids[count]]+1.f;
        ids[++count]=30;
        int j=0;
        for(int t=0;t<=1024;++t) {
            float x=(t-512)*.125f;
            while(j+1<count && x>pos[ids[j+1]])++j;
            int a=ids[j],b=ids[j+1];
            float u=std::clamp((x-pos[a])/(pos[b]-pos[a]),0.f,1.f);
            uint32_t colour=0;
            for(int k=0;k<=16;k+=8){
                int l=(m.ramp[a]>>k)&255,r=(m.ramp[b]>>k)&255;
                colour|=uint32_t(l+u*(r-l)+.5f)<<k;
            }
            table[t]=colour;
        }
        valid=true;
    }
};
// Lines are narrow quadrilaterals, drawn with the same subpixel coverage
// as fields. A short road stays connected to its neighbour at either end.
static uint8_t layer[W*H*K*K];
static uint32_t masks[W*H];
// Shallow river segments can run fifty VGA pixels for a rise of just one.
// Measure distance to the projected segment at each output sample to avoid
// reducing such a gradual slope to four discrete coverage values. All other
// surfaces retain the painter-order mask, including wider polygonal water.
static uint8_t water[W*H*S*S];
static void waterStroke(Point a,Point b){
    const bool vertical=std::abs(b.y-a.y)>std::abs(b.x-a.x);
    if(vertical){std::swap(a.x,a.y);std::swap(b.x,b.y);}
    if(a.x>b.x)std::swap(a,b);
    float x=a.x*S,y=a.y*S,dx=(b.x-a.x)*S,dy=(b.y-a.y)*S;
    float len2=dx*dx+dy*dy;
    if(len2<=0)return;
    const float inv=1.f/len2,slope=dy/dx;
    int first=std::max(0,int(x)-3),last=std::min((vertical?H:W)*S,int(x+dx)+4);
    for(int i=first;i<last;++i){
        int mid=int(y+(i+.5f-x)*slope);
        int hi=std::min((vertical?W:H)*S,mid+5);
        for(int j=std::max(0,mid-4);j<hi;++j){
            float u=i+.5f-x,v=j+.5f-y;
            float t=std::clamp((u*dx+v*dy)*inv,0.f,1.f);
            u-=t*dx;v-=t*dy;
            float opacity=std::clamp(S*.46f+.5f-std::sqrt(u*u+v*v),0.f,1.f);
            auto &p=water[vertical?i*W*S+j:j*W*S+i];
            p=std::max(p,uint8_t(opacity*255+.5f));
        }
    }
}
static uint32_t tint(uint32_t land,uint32_t blue,unsigned a){
    a+=a>>7;
    constexpr uint32_t rb=0xff00ff,g=0x00ff00;
    uint32_t p=(land&rb)*(256-a)+(blue&rb)*a+0x800080;
    uint32_t q=(land&g)*(256-a)+(blue&g)*a+0x8000;
    return ((p>>8)&rb)|((q>>8)&g);
}
static void paint(const Face &f) {
    if(f.count!=2) {airvector::fillFace(f,layer,Pitch,H*K,K);return;}
    auto a=f.v[0],b=f.v[1];
    float dx=b.x-a.x,dy=b.y-a.y,len=std::sqrt(dx*dx+dy*dy);
    if(len==0){dx=1;dy=0;len=1;}
    dx*=.46f/len;dy*=.46f/len;
    Face strip{};
    strip.count=4;strip.colour=f.colour;
    strip.v[0]={a.x-dx-dy,a.y-dy+dx};strip.v[1]={b.x+dx-dy,b.y+dy+dx};
    strip.v[2]={b.x+dx+dy,b.y+dy-dx};strip.v[3]={a.x-dx+dy,a.y-dy-dx};
    airvector::fillFace(strip,layer,Pitch,H*K,K);
}
static int compose(const Scene& m,const uint32_t* src,uint32_t* dst){
    std::memset(layer,Empty,sizeof(layer));
    for(int i=0;i<m.count;++i)paint(m.shapes[i]);
    unsigned waterBit=0;
    uint32_t waterColour=0;
    if(m.reaches) {
        std::memset(water,0,sizeof(water));
        const auto id=m.shapes[m.river[0]].colour;
        waterBit=1u<<id;
        waterColour=m.colours[id];
        for(int i=0;i<m.reaches;++i){
            const auto &f=m.shapes[m.river[i]];
            if(f.colour==id)waterStroke(f.v[0],f.v[1]);
        }
    }
    Sky sky;
    sky.build(m,src);
    for(int y=m.y0;y<m.y1;++y)for(int x=0;x<W;++x) {
        const uint8_t *tile=layer+(y*Pitch+x)*K;
        uint64_t blank=~uint64_t(0);
        for(int j=0;j<K;++j) {
            uint64_t row;
            std::memcpy(&row,tile+j*Pitch,sizeof(row));
            blank&=row;
        }
        // Only Empty has all five low bits set.
        if(blank==0x1f1f1f1f1f1f1f1full){masks[y*W+x]=Clear;continue;}
        uint32_t bits=0;
        for(int j=0;j<K;++j)for(int i=0;i<K;++i)bits|=1u<<tile[j*Pitch+i];
        masks[y*W+x]=bits;
    }
    int changed=0;
    for(int y=m.y0;y<m.y1;++y)for(int x=0;x<W;++x) {
        int idx=y*W+x;
        uint32_t near=masks[idx];
        if(near&NoPaint)continue;
        for(int yy=std::max(y-1,m.y0);yy<=std::min(y+1,m.y1-1);++yy)
            for(int xx=std::max(0,x-1);xx<=std::min(W-1,x+1);++xx)
                near|=masks[yy*W+xx];
        if(near&NoPaint)continue;
        float d=m.distance(x+.5f,y+.5f);
        bool gradient=sky.valid && d>=sky.lo-1 && d<=sky.hi+1;
        if(!gradient && near==Clear)continue;
        const uint32_t cur=src[idx]&0xffffff;
        bool base=cur==m.ramp[0] || cur==m.ramp[30];
        if(!base && gradient)for(int i=1;i<30;++i)if(cur==m.ramp[i]){base=true;break;}
        bool shape=false;
        if(!base)for(int i=0;i<m.slots;++i)
            if((near&(1u<<i)) && cur==m.colours[i]){shape=true;break;}
        if(!base && !shape)continue;
        // Source pixels with unrelated colours belong to instruments,
        // text, cloud patterns or another layer. Preserve their edges too.
        if(shape && (near&Clear)){
            bool visible=false;
            for(int yy=std::max(y-1,m.y0);yy<=std::min(y+1,m.y1-1);++yy)
                for(int xx=std::max(0,x-1);xx<=std::min(W-1,x+1);++xx) {
                    auto c=src[yy*W+xx]&0xffffff;
                    if(c==m.ramp[30]||c==m.ramp[0]||c!=cur)visible=true;
                }
            if(!visible && masks[idx]==Clear)continue;
        }
        const uint8_t *tile=layer+(y*Pitch+x)*K;
        const auto bg=base?cur:m.ramp[30];
        bool river=waterBit && near==(waterBit|Clear);
        for(int j=0;j<S;++j)for(int i=0;i<S;++i){
            auto p=tile+(j*Pitch+i)*2;
            uint32_t back=gradient?sky.sample(d+m.nx*(i*.25f-.375f)+m.ny*(j*.25f-.375f)):bg;
            int target=(y*S+j)*W*S+x*S+i;
            if(river && water[target]){
                dst[target]=tint(back,waterColour,water[target]);
                continue;
            }
            auto get=[&](int t){return p[t]<Block?m.colours[p[t]]:back;};
            dst[target]=masks[idx]==Clear?back:
                airvector::average(get(0),get(1),get(Pitch),get(Pitch+1));
        }
        ++changed;
    }
    return changed?m.draws+(sky.valid?1:0):0;
}
static unsigned shown=0;
static int stale=0;
static std::array<uint32_t,W*H> previous{};
static std::array<uint32_t,W*H*S*S> cached{};
static int previousDraws=0;
static int present(const uint32_t* source,uint32_t* out,int w,int h) {
    if(!source||!out||w!=W||h!=H||!produced)return 0;
    // Scale4x always precedes us. Cache this layer alone, before aircraft,
    // instruments or cockpit art are composited onto the host's texture.
    bool same=std::memcmp(previous.data(),source,sizeof(previous))==0;
    if(same && previousDraws){
        std::memcpy(out,cached.data(),sizeof(cached));
        return previousDraws;
    }
    if(shown!=produced){shown=produced;stale=0;}
    else if(!same)++stale;
    previousDraws=0;
    if(stale>4)return 0;
    std::copy_n(source,W*H,previous.begin());
    int high=0;
    const Scene *match=nullptr;
    for(unsigned i=0;i<std::min(produced,unsigned(History));++i){
        auto &scene=ring[(produced-i)%History];
        int r=rank(scene,source);
        if(r>high){high=r;match=&scene;}
    }
    if(match)previousDraws=compose(*match,source,out);
    if(previousDraws)std::memcpy(cached.data(),out,sizeof(cached));
    return previousDraws;
}
} // namespace airground

static void terrainObserve(const uint8_t* ram,const uint16_t* regs,const uint32_t* palette){
    airground::capture(ram,regs,palette);
}
static void terrainStart(){
    static const uint16_t ips[]={0x498c,0x8af6,0xb132,0xb286,0x49b0};
    airground::shown=airground::produced=0;
    airground::previousDraws=airground::stale=0;
    airground::working.active=false;
    retro_yterrain_watch(ips,sizeof(ips)/sizeof(*ips));
    retro_yterrain_set(terrainObserve);
}
static int terrainPass(const uint32_t* original,uint32_t* scaled,int w,int h){
    return airground::present(original,scaled,w,h);
}
