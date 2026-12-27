// Flight Deck, GPL-2.0-or-later
// Read the original renderer's clipped aircraft vertices. The observer only
// copies geometry and colours. Rendering happens after retro_run returns.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "livery.h"

using yclipcb = void (*)(const uint8_t*, uint16_t, uint16_t, uint16_t, const uint32_t*);
extern "C" void retro_yclip_set(yclipcb);

namespace airvector {
constexpr int W=320, H=200, Scale=4;
constexpr int Samples=2, Grid=Scale*Samples;
constexpr int MaxVertices=24, MaxFaces=96, History=32;
constexpr uint8_t Outside=16, Protected=17;
struct Point { float x,y; };
struct Face {
    Point v[MaxVertices];
    livery::Surface paint;
    uint8_t count,colour;
};
struct Model {
    std::array<Face,MaxFaces> faces;
    uint32_t palette[16];
    int count, colours, left, top, right, bottom;
    unsigned serial, key;
    uint16_t base;
    const livery::Skin* skin;
    bool invalid;
    void clear() {
        count=colours=0; left=W; top=H; right=bottom=0;
        serial=key=base=0; skin=nullptr; invalid=false;
    }
};
// The front end never reads during the emulation thread's time slice.
// Keep a short history as DOS video swaps and libretro frames can differ.
static Model pending{}, recent[History]{};
static unsigned produced=0;
static uint16_t word(const uint8_t *p) { return p[0] | (uint16_t(p[1])<<8); }
static int32_t coord(const uint8_t *p) { int32_t n; std::memcpy(&n,p,4); return n; }

static void finish() {
    auto &p=pending;
    if(!p.invalid && p.count>=3 && p.right>p.left && p.bottom>p.top &&
       (p.right-p.left)*(p.bottom-p.top)>=100) {
        p.serial=++produced;
        recent[p.serial%History]=p;
    }
    p.clear();
}

static void observe(const uint8_t* ram,uint16_t cs,uint16_t ip,uint16_t ds,const uint32_t* palette) {
    if(!ram || !palette || cs>0x9000 || ds>0x9000 || unsigned(ds)!=unsigned(cs)+0x2bb9) return;
    const auto *ins=ram+16u*cs+ip;
    if(ip==0xe266 || ip==0xe0ec) {
        if(ins[0]==0x5f && ins[1]==0x5e && word(ins+2)==0xc25d && word(ins+4)==6)
            finish();
        return;
    }
    const bool line=(ip==0xb286);
    if((!line && ip!=0xb132) || ins[0]!=0x9a || word(ins+3)!=cs ||
       word(ins+1)!=(line?0x21ae:0x1946)) return;
    const auto *data=ram+16u*ds;
    const auto rec=word(data+(line?0xc9e:0xc78));
    const auto model=word(data+0xea14);
    unsigned level=0;
    const auto* skin=livery::modelFor(data,model,rec,level);
    if(!skin)return;
    const auto *r=data+rec;
    const auto key=uint32_t(coord(data+0xea0c));
    if(pending.count && (pending.base!=model || pending.skin!=skin || pending.key!=key)) finish();
    auto &p=pending;
    if(!p.count) {
        p.clear(); p.base=model; p.key=key; p.skin=skin;
    }
    int n=line?2:word(data+0xc7a);
    if((r[0]&7)!=int(line) || n<(line?2:3) || n>MaxVertices || p.count>=MaxFaces) {
        p.invalid=true;
        return;
    }
    Face &f=p.faces[p.count++];
    f.paint.texture=nullptr;
    // Lighting changes VGA indices at run time. The model-local indices
    // below are only for coverage tests and never written back to DOS.
    const auto rgb=palette[r[3]]&0xffffff;
    int slot=0;
    while(slot<p.colours && p.palette[slot]!=rgb)++slot;
    if(slot==16){p.invalid=true;return;}
    if(slot==p.colours)p.palette[p.colours++]=rgb;
    f.colour=r[4]==0xff?uint8_t(slot):Protected;
    f.count=uint8_t(n);
    const auto *pairs=data+(line?0xc7c:0xa50);
    const int zoom=word(data+0xe836);
    const bool precise=(line || r[6]==n) && zoom>=5 && zoom<=12 && data[0xea32]==0;
    for(int i=0;i<n;++i) {
        int x=int16_t(word(pairs+i*4)),y=int16_t(word(pairs+i*4+2));
        if(x < -16384 || x > 16384 || y < -16384 || y > 16384) {p.invalid=true;return;}
        float px=float(x),py=float(y);
        // Keep DOS screen positions for cached or clipped geometry. Recover
        // fractional detail only if the corresponding camera-space point
        // agrees with both axes of the game's actual projection.
        if(precise) {
            unsigned v=word(data+0x6a4)+16u*r[(line?5:7)+i];
            if(v<=0xfff0 && coord(data+v+8)>0 &&
               word(data+v+12)==uint16_t(x) && word(data+v+14)==uint16_t(y)) {
                double k=double(1<<zoom)/coord(data+v+8);
                double fx=int16_t(word(data+0xe634))+k*coord(data+v);
                double fy=int16_t(word(data+0xe636))-k*coord(data+v+4);
                if(std::abs(fx-x)<1.05 && std::abs(fy-y)<1.05) {px=float(fx);py=float(fy);}
            }
        }
        f.v[i]={px+0.5f,py+0.5f};
        p.left=std::min(p.left,std::max(0,x-2));
        p.right=std::max(p.right,std::min(W,x+3));
        p.top=std::min(p.top,std::max(0,y-2));
        p.bottom=std::max(p.bottom,std::min(H,y+3));
    }
    // The original cyan canopy polygons represent glass. Preserve them
    // and the red aircraft emblems when applying paint to metal surfaces.
    const int blue=rgb&255,green=(rgb>>8)&255,red=(rgb>>16)&255;
    // B-29 undersides and the MiG-17's spine share a dark cyan palette
    // entry with other types' glass. Their actual glazing uses bright cyan.
    const bool cyanMetal=(skin->tag==0xd590 || skin->tag==0xd403) && r[3]==3;
    const bool glass=!cyanMetal&&std::abs(blue-green)<16&&blue-red>=48;
    const bool emblem=red>=128&&green<32&&blue<32;
    if(livery::enabled && !line && !glass && !emblem && f.colour<Outside && n==r[6])
        livery::map(f.paint,f.v,*skin,level,data,r+7,pairs,n,Grid);
}
// Polygon fill at pixel centres with a half-open edge rule. Shared edges
// remain watertight. A second, denser pass supplies four colour samples per
// output pixel. Flat colours stay in the VGA palette until the final resolve.
static void fillFace(const Face &f, uint8_t *dst,int width,int height,int factor,
                     uint32_t *colour=nullptr,const uint32_t* palette=nullptr) {
    if(f.count==2) {
        // Keep the original one-pixel line and its surrounding Scale4x pixels.
        Point a=f.v[0], b=f.v[1];
        int n=1+int(std::max(std::abs(b.x-a.x),std::abs(b.y-a.y))*2);
        for(int i=0;i<=n;++i) {
            float t=float(i)/n;
            int x=int(std::floor(a.x+t*(b.x-a.x))),y=int(std::floor(a.y+t*(b.y-a.y)));
            if(unsigned(x)>=W || unsigned(y)>=H)continue;
            for(int j=0;j<factor;++j)
                std::fill_n(dst+(y*factor+j)*width+x*factor,factor,Protected);
        }
        return;
    }
    const bool mapped=colour && f.colour<Outside && f.paint.texture;
    if(mapped)++livery::painted;
    float yMin=float(height),yMax=0;
    Point points[MaxVertices];
    for(int i=0;i<f.count;++i) {
        points[i]={f.v[i].x*factor,f.v[i].y*factor};
        yMin=std::min(yMin,points[i].y);
        yMax=std::max(yMax,points[i].y);
    }
    int start=std::max(0,int(std::ceil(yMin-0.5f)));
    int end=std::min(height,int(std::ceil(yMax-0.5f)));
    for(int y=start;y<end;++y) {
        int n=0;
        float cut[MaxVertices],line=y+0.5f;
        livery::UVQ uv[MaxVertices];
        Point a=points[f.count-1];
        for(int i=0;i<f.count;++i) {
            Point b=points[i];
            if((a.y>line)!=(b.y>line)) {
                float x=a.x+(line-a.y)*(b.x-a.x)/(b.y-a.y);
                int j=n++;
                while(j && cut[j-1]>x){
                    cut[j]=cut[j-1];
                    if(mapped)uv[j]=uv[j-1];
                    --j;
                }
                cut[j]=x;
                if(mapped)uv[j]=livery::lerp(f.paint.vertices[i?i-1:f.count-1],
                                            f.paint.vertices[i],(line-a.y)/(b.y-a.y));
            }
            a=b;
        }
        for(int i=1;i<n;i+=2) {
            int first=std::max(0,int(std::ceil(cut[i-1]-0.5f)));
            int last=std::min(width,int(std::ceil(cut[i]-0.5f)));
            if(last<=first)continue;
            std::fill_n(dst+y*width+first,last-first,f.colour);
            if(colour && f.colour<Outside){
                if(mapped)livery::span(f.paint,colour+y*width,first,last,cut[i-1],cut[i],
                                        uv[i-1],uv[i],palette[f.colour]);
                else std::fill_n(colour+y*width+first,last-first,palette[f.colour]);
            }
        }
    }
}
static void draw(const Model& m,uint8_t* dst,int k,uint32_t* colour=nullptr) {
    for(int y=m.top*k;y<m.bottom*k;++y)
        std::fill_n(dst+y*W*k+m.left*k,(m.right-m.left)*k,Outside);
    for(int i=0;i<m.count;++i) fillFace(m.faces[i],dst,W*k,H*k,k,colour,m.palette);
}
static uint8_t mask[W*H];
static uint8_t raster[W*H*Grid*Grid];

// Match against the actual, currently visible DOS page. If the display is
// a menu, several frames behind, or predominantly covered by cockpit art,
// let the standard scaler handle it.
static int score(const Model& m,const uint32_t *src) {
    draw(m,mask,1);
    int hits=0,total=0;
    unsigned colours=0;
    for(int y=m.top;y<m.bottom;++y)for(int x=m.left;x<m.right;++x) {
        int i=y*W+x;
        unsigned c=mask[i];
        if(c>=Outside)continue;
        ++total;
        if((src[i]&0xffffff)==m.palette[c]) {++hits; colours|=1u<<c;}
    }
    if(hits<20 || hits*100<total*58 || !(colours&(colours-1))) return 0;
    return 1+(hits*1000)/total;
}

static uint32_t average(uint32_t a,uint32_t b,uint32_t c,uint32_t d) {
    constexpr uint32_t rb=0xff00ff, g=0x00ff00;
    uint32_t v=(a&rb)+(b&rb)+(c&rb)+(d&rb)+0x20002;
    uint32_t u=(a&g)+(b&g)+(c&g)+(d&g)+0x200;
    return ((v>>2)&rb)|((u>>2)&g);
}
static uint32_t coverage[W*H];

static int composite(const Model& m,const uint32_t *src,uint32_t *out) {
    // Preserve the one-byte palette coverage buffer for visibility checks.
    // The optional shaded colour buffer is read only at covered samples.
    uint32_t *colourBuffer=nullptr;
    if(livery::enabled){
        for(int i=0;i<m.count;i++)if(m.faces[i].paint.texture){
            livery::colours.resize(W*H*Grid*Grid);
            colourBuffer=livery::colours.data();
            break;
        }
    }
    draw(m,raster,Grid,colourBuffer);
    constexpr int pitch=W*Grid;
    constexpr unsigned Keep=1u<<Protected, Sky=1u<<Outside;
    int pixels=0;
    for(int y=m.top;y<m.bottom;++y)for(int x=m.left;x<m.right;++x) {
        const uint8_t *block=raster+(y*pitch+x)*Grid;
        unsigned bits=0;
        for(int j=0;j<Grid;++j)for(int i=0;i<Grid;++i)
            bits|=1u<<block[j*pitch+i];
        coverage[y*W+x]=bits;
    }
    for(int y=m.top;y<m.bottom;++y)for(int x=m.left;x<m.right;++x) {
        const int idx=y*W+x;
        const auto bits=coverage[idx];
        if(bits&Keep)continue;
        const uint32_t cur=src[idx]&0xffffff;
        unsigned colour=0;
        for(int c=0;c<m.colours;++c)if(cur==m.palette[c]){colour=1u<<c;break;}
        uint32_t background=cur;
        if((bits&Sky) || !(bits&colour)) {
            // A polygon can finish one source pixel either side of the
            // original inclusive DOS scanline. Search only this narrow band.
            // Keep instruments, labels and unrelated planes in the source.
            unsigned nearby=bits;
            for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                if(x+dx<m.left || x+dx>=m.right || y+dy<m.top || y+dy>=m.bottom)continue;
                nearby|=coverage[idx+dy*W+dx];
            }
            if((nearby&Keep) && !(bits&colour))continue;
            if(!(nearby&0xffff))continue;
            if(bits==Sky && !colour) {
                // Scale4x occasionally carries the previous aircraft edge
                // into a background pixel. Undo just those corner samples.
                for(int j=0;j<Scale;++j)for(int i=0;i<Scale;++i) {
                    auto &v=out[(y*Scale+j)*W*Scale+x*Scale+i];
                    if((v&0xffffff)==cur)continue;
                    for(int c=0;c<m.colours;++c)
                        if((nearby&(1u<<c)) && (v&0xffffff)==m.palette[c]){v=cur;break;}
                }
                continue;
            }
            bool recognised=(nearby&colour)!=0;
            if(!recognised && colour && !(nearby&(Sky|Keep)))recognised=true;
            if(!recognised && (!(nearby&Sky) || bits==Sky || colour)) continue;
            if(!recognised || (bits&Sky)) {
                // Only extend an edge into a colour repeated in the exposed
                // background. Prefer the same row for the sky gradient.
                int nearest=100, repeated=0;
                for(int dy=-2;dy<=2;++dy)for(int dx=-2;dx<=2;++dx) {
                    if(!dx && !dy)continue;
                    int a=x+dx,b=y+dy;
                    if(unsigned(a)>=W || unsigned(b)>=H)continue;
                    int j=b*W+a;
                    if(a>=m.left && a<m.right && b>=m.top && b<m.bottom && coverage[j]!=Sky)continue;
                    uint32_t v=src[j]&0xffffff;
                    if(v==cur)++repeated;
                    int dist=dx*dx+dy*dy*3;
                    if(!recognised || dist>=nearest)continue;
                    bool plane=false;
                    for(int c=0;c<m.colours;++c)
                        if((nearby&(1u<<c)) && m.palette[c]==v) {plane=true;break;}
                    if(!plane){nearest=dist;background=v;}
                }
                if(!recognised && repeated<2) continue;
                if(bits==Sky && (nearest==100 || repeated>=8))continue;
            }
        }
        const uint8_t *block=raster+(y*pitch+x)*Grid;
        for(int j=0;j<Scale;++j)for(int i=0;i<Scale;++i) {
            auto ptr=block+(j*pitch+i)*Samples;
            auto at=[&](int offset){
                auto c=ptr[offset];
                if(c>=Outside)return background;
                return colourBuffer?colourBuffer[(ptr-raster)+offset]:m.palette[c];
            };
            out[(y*Scale+j)*W*Scale+x*Scale+i]=average(at(0),at(1),at(pitch),at(pitch+1));
        }
        ++pixels;
    }
    if(!pixels)return 0;
    int count=0;
    for(int i=0;i<m.count;++i)
        if(m.faces[i].count>=3 && m.faces[i].colour<Outside)++count;
    return count;
}

static unsigned lastProduced=0;
static int quiet=0;
static std::array<uint32_t,W*H> lastSource{};
static int present(const uint32_t* src,uint32_t* scaled,int w,int h) {
    if(!src || !scaled || w!=W || h!=H || !produced)return 0;
    if(produced!=lastProduced){lastProduced=produced;quiet=0;}
    else if(std::memcmp(src,lastSource.data(),W*H*4)!=0) ++quiet;
    if(quiet>5)return 0;
    std::copy_n(src,W*H,lastSource.data());
    struct Choice {const Model *m; int rank;};
    Choice choices[History]{};
    int count=0;
    for(unsigned age=0;age<std::min(produced,12u);++age) {
        auto &model=recent[(produced-age)%History];
        if(!model.serial) break;
        int rank=score(model,src);
        if(!rank)continue;
        int j=0;
        while(j<count && choices[j].m->key!=model.key)++j;
        if(j==count)++count;
        if(rank>choices[j].rank) choices[j]={&model,rank};
    }
    int n=0;
    for(int i=count-1;i>=0;--i)n+=composite(*choices[i].m,src,scaled);
    return n;
}
} // namespace airvector

static void vectorReset() {
    airvector::pending.clear();
    for(auto &m:airvector::recent) m.clear();
    airvector::produced=0;
    airvector::lastProduced=0;
    airvector::quiet=0;
}
static void vectorObserve(const uint8_t* ram,uint16_t cs,uint16_t ip,uint16_t ds,const uint32_t* palette) {
    airvector::observe(ram,cs,ip,ds,palette);
}
static int vectorPass(const uint32_t* original,uint32_t* scaled,int w,int h) {
    return airvector::present(original,scaled,w,h);
}
