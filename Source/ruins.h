// Flight Deck. Optional scenery damage, entirely in the observer. GPL-2.0-or-later.
// Included inside world. Never write the object table or change a DOS hit result.
#pragma once
namespace ruins {
static bool enabled=false,trace=false;
constexpr uint16_t shotIP=0x207a;
struct Site {
    unsigned model=0;
    Point lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    std::vector<Face> faces;
    bool bridge()const{return model==0x4f20;}
};
struct Record {Site site;Point hit;unsigned tick;};
struct Round {Point end;unsigned tick=0;bool spent=false;};
struct Chip {Point at;unsigned tick;};
static std::map<unsigned,Site> sites;
static std::map<unsigned,Record> wrecks;
static std::map<unsigned,int> damage;
static std::map<unsigned,Round> rounds;
static std::array<Chip,32> chips{};
static unsigned now=0,revision=0,mapKey=0,chipCount=0;
static void begin(unsigned tick,unsigned map,unsigned segment){
    unsigned key=(map<<16)|segment;
    if(key!=mapKey||tick<now){
        sites.clear();wrecks.clear();rounds.clear();damage.clear();chipCount=0;
        ++revision;mapKey=key;
    }
    now=tick;
}
static Point diff(Point a,Point b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static Point add(Point p,Point v,float k=1){p.x+=v.x*k;p.y+=v.y*k;p.z+=v.z*k;return p;}
static float dot(Point a,Point b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static Point cross(Point a,Point b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float len(Point a){return std::sqrt(dot(a,a));}
static Point mid(Point a,Point b){return {(a.x+b.x)*.5f,(a.y+b.y)*.5f,(a.z+b.z)*.5f,(a.u+b.u)*.5f,(a.v+b.v)*.5f};}
static bool structural(unsigned model){
    switch(model){
        case 0x4f20:case 0x4f70:case 0x740e:case 0x9fbc:case 0xa14e:case 0xa328:return true;
        default:return false;
    }
}
// BUILD and URBAN contain three independent buildings apiece. Leave the
// underlying field, roads, and the other two buildings in the terrain mesh.
static bool collect(const Item& t,int vertex,int face,const Face& f){
    unsigned model=t.model->descriptor,part=0;
    if(!structural(model))return false;
    if(model==0xa14e||model==0xa328){
        if(face<2||face>=20)return false;
        part=(face-2)/6;
    }else if(model==0x4f70)part=vertex<10?0:vertex<18?1:2;
    unsigned key=(t.slot<<2)|part;
    if(wrecks.count(key))return true;
    auto& s=sites[key];s.model=model;
    for(auto p:f.points){
        s.lo={std::min(s.lo.x,p.x),std::min(s.lo.y,p.y),std::min(s.lo.z,p.z)};
        s.hi={std::max(s.hi.x,p.x),std::max(s.hi.y,p.y),std::max(s.hi.z,p.z)};
    }
    s.faces.push_back(f);return false;
}
// Two-sided segment vs the same triangle fan that was drawn. A single
// simulation step can cross both walls of a shed or the full bridge deck.
static bool contact(Point o,Point v,const Site& s,float& nearest){
    Point b=add(o,v);
    if(std::max(o.x,b.x)<s.lo.x||std::max(o.y,b.y)<s.lo.y||std::max(o.z,b.z)<s.lo.z||
       std::min(o.x,b.x)>s.hi.x||std::min(o.y,b.y)>s.hi.y||std::min(o.z,b.z)>s.hi.z)return false;
    bool found=false;
    for(auto& f:s.faces){
        auto& p=f.points;
        for(size_t i=2;i<p.size();i++){
            Point a=diff(p[i-1],p[0]),c=diff(p[i],p[0]),h=cross(v,c);
            float det=dot(a,h);if(std::abs(det)<1.e-6f)continue;
            Point l=diff(o,p[0]);float x=dot(l,h)/det;
            if(x<-.00001f||x>1.00001f)continue;
            Point q=cross(l,a);float y=dot(v,q)/det;
            if(y<-.00001f||x+y>1.00001f)continue;
            float t=dot(c,q)/det;
            if(t>=0&&t<=nearest){found=true;nearest=t;}
        }
    }
    return found;
}
static void log(const char *event,unsigned tick,unsigned slot,unsigned key,unsigned model,Point p){
    if(!trace)return;
    static auto* file=std::fopen("structures.csv","w");
    if(!file)return;
    if(!std::ftell(file))std::fputs("event,tick,round,structure,model,east_m,height_m,north_m\n",file);
    std::fprintf(file,"%s,%u,%u,%u,%u,%.2f,%.2f,%.2f\n",event,tick,slot,key,model,p.x,p.y,p.z);
    std::fflush(file);
}
static void sweep(unsigned tick,unsigned slot,bool missile,Point start,Point end){
    Point v=diff(end,start);
    if(dot(v,v)>4000.f*4000.f||dot(v,v)<1e-7f)return;
    auto& r=rounds[slot];
    if(tick-r.tick>128||len(diff(r.end,start))>.05f)r.spent=false;
    r.tick=tick;r.end=end;
    if(r.spent)return;
    float t=1;unsigned key=0;
    for(const auto& entry:sites)
        if(!wrecks.count(entry.first)&&contact(start,v,entry.second,t))key=entry.first;
    if(!key)return;
    r.spent=true;
    const auto& s=sites.at(key);
    Point hit=add(start,v,t);
    chips[chipCount++%chips.size()]={hit,tick};
    log(missile?"missile":"gun",tick,slot,key,s.model,hit);
    int health=s.bridge()?8:s.model==0x740e?5:s.model==0x9fbc?4:3;
    if((damage[key]+=missile?health:1)<health)return;
    wrecks.emplace(key,Record{s,hit,tick});
    ++revision;
    log("collapse",tick,slot,key,s.model,hit);
}
// Retail projectile update, immediately after the game's intersection
// call. SS:BP-14h holds the previous position. The new one is in the
// live projectile record. Both are 32-bit fixed point, 256 units/foot.
static void shot(const uint8_t* ram,const uint16_t* r){
    if(movie||sites.empty()||r[2]>0x9000||r[2]-r[0]!=0x3b48||r[4]>0x9000||
       r[12]<0x38||r[10]>0xffe0)return;
    static constexpr uint8_t op[]={0x89,0x46,0xd6,0x8b,0x46,0xd4,0xc4,0x5e,0xd8};
    if(std::memcmp(ram+r[0]*16u+shotIP,op,sizeof op))return;
    auto d=ram+r[2]*16u;
    if(((unsigned(u(d+0xe820))<<16)|u(d+0xe840))!=mapKey)return;
    unsigned seg=u(d+0x94),slot=u(d+r[10]+2),tick=unsigned(i32(d+0xf0d2));
    if(!seg||seg>0x9000||!slot||slot>65512||tick<now)return;
    auto object=ram+seg*16u+slot;
    unsigned type=u(object);
    if(type!=0x74ae&&type!=0x4fc0)return;
    auto read=[](const uint8_t* p){constexpr float m=.3048f/256;return Point{i32(p)*m,i32(p+4)*m,i32(p+8)*m};};
    if(trace&&rounds.empty())log("tracking",tick,slot,unsigned(sites.size()),type,read(object+6));
    sweep(tick,slot,type==0x74ae,read(ram+16u*r[4]+r[12]-0x14),read(object+6));
}

// The collapse is evaluated from the DOS clock and stable site/face
// numbers. Repainting an eye, pausing, changing detail or looking away
// cannot advance the motion or give one eye a different debris field.
static float hash(unsigned x){
    x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;
    return float(x&65535)/65536.f;
}
static float sat(float a){return std::clamp(a,0.f,1.f);}
static Point camera(const Scene& s,Point p){
    Point r{0,0,0,p.u,p.v};
    return add(add(add(r,s.eastDir,p.x-s.east),s.up,p.y-s.height),s.northDir,p.z-s.north);
}
static void plume(Scene& a,Point centre,float rx,float ry,unsigned tint,float opacity){
    auto p=camera(a,centre);
    float distance=len(p);
    if(opacity<2||distance<1||p.z < -ry*2)return;
    float fade=sat(distance/(ry*1.5f));
    // Soft material 7 uses UV -1..1. Build cards in world space, using
    // the same observer basis for both eyes and for a banked horizon.
    float x=a.east-centre.x,z=a.north-centre.z,l=std::max(.01f,std::hypot(x,z));
    Point side{z/l,0,-x/l};
    if(l<.1f)side={1,0,0};
    Point up={side.z*(a.height-centre.y)/distance,l/distance,-side.x*(a.height-centre.y)/distance};
    auto corner=[&](float i,float j){
        auto q=camera(a,add(add(centre,side,i*rx),up,j*ry));q.u=i*320;q.v=j*200;return q;
    };
    if(fade*opacity>2)a.faces.push_back({{corner(-1,-1),corner(-1,1),corner(1,1),corner(1,-1)},tint,7,int(std::min(254.f,opacity*fade))});
}
static void scatter(Scene& out,Point p,float floor,float size,float age,unsigned seed,int count){
    for(int j=0;j<count;j++){
        unsigned k=seed+17*j;
        float t=age-hash(k)*.29f;if(t<0)continue;
        float ang=6.283185f*hash(k+1),x=std::cos(ang),z=std::sin(ang);
        float speed=(.23f+.71f*hash(k+2))*std::sqrt(9.81f*size);
        float v=speed*(.37f+hash(k+3));
        float land=(v+std::sqrt(v*v+19.62f*std::max(0.f,p.y-floor)))/9.81f;
        float dt=std::min(t,land),distance=speed*dt;
        float radius=(.012f+.079f*hash(k+4))*size,turn=dt*(2+hash(k+5)*6);
        if(t>land)turn=hash(k+6)*.36f;
        Point c{p.x+distance*x,std::max(floor+.34f,p.y+v*dt-4.905f*dt*dt),p.z+distance*z};
        Point e{radius*x*std::cos(turn),radius*std::sin(turn),radius*z*std::cos(turn)},b{-.61f*radius*z,0,.61f*radius*x};
        auto a=camera(out,add(c,e,-1)),r=camera(out,add(c,e)),s=camera(out,add(c,b));
        auto tip=camera(out,add(c,{0,radius*.8f,0}));
        unsigned colour=t<.58f&&j%3==0?0xffc452:j%2?0x58463a:0x302f2d;
        out.faces.push_back({{a,r,s},colour});
        out.faces.push_back({{r,tip,s,a},j%2?0x302825u:0x6e6256u});
    }
}
static void draw(Scene& out,unsigned seed,const Record& w){
    const Site& site=w.site;
    Point centre=mid(site.lo,site.hi),span=diff(site.hi,site.lo);
    float height=span.y,ground=site.lo.y;
    float age=(now-w.tick)/256.f;
    float scale=std::clamp(height,12.f,76.f);
    float range=len(diff(centre,{out.east,out.height,out.north}));
    if(range>24500.f)return;
    bool bridge=site.bridge(),near=range<5200.f;
    // The foundation is charred and the roof lands on a bed of rubble.
    // Stagger the piles across the original footprint. Keep them low
    // beneath the descending walls and leave them there after the fire.
    auto bed=[&](Point c,Point side,Point depth,float h,unsigned k){
        auto p=camera(out,add(add(c,side,-1),depth,-1)),q=camera(out,add(add(c,side),depth,-1));
        auto r=camera(out,add(add(c,side),depth)),s=camera(out,add(add(c,side,-1),depth));
        auto tip=camera(out,add(add(c,side,hash(k)-.5f),{0,h,0}));
        out.faces.push_back({{p,q,tip},0x40352b});
        out.faces.push_back({{q,r,tip},k%3?0x534336u:0x60574du});
        out.faces.push_back({{r,s,tip},0x382e26});
        out.faces.push_back({{s,p,tip},k%2?0x1d1a17u:0x302921u});
    };
    const bool lengthwise=span.z>span.x;
    if(!bridge&&age>1.f){
        float fall=sat((age-1.f)/1.6f);
        auto c=centre;c.y=ground+.15f;
        bed(c,{span.x*.51f*fall,0,0},{0,0,span.z*.51f*fall},.4f,seed);
        if(near)for(unsigned j=0;j<36;++j){
            auto k=seed+114*j;
            Point p{centre.x+span.x*((j%6+hash(k))/6-.5f),ground+.21f,centre.z+span.z*((j/6+hash(k+1))/6-.5f)};
            float r=std::min(scale,std::min(span.x,span.z))*.39f;
            bed(p,{r*fall,0,0},{0,0,r*fall},(.11f+.20f*hash(k+2))*scale*fall,k);
        }
    }
    if(bridge&&age>1.2f&&near){
        for(unsigned j=0;j<28;j++){
            auto k=seed+114*j;
            Point c=centre;c.y=ground+.17f;
            Point axis=lengthwise?Point{0,0,1}:Point{1,0,0},side={axis.z,0,axis.x};
            c=add(c,axis,(j%2?1.f:-1.f)*(92.f+hash(k)*62.f));
            c=add(c,side,(hash(k+1)-.5f)*23);
            bed(c,add({},axis,7),add({},side,4),scale*(.16f+.43f*hash(k+2))*sat((age-1.2f)/1.3f),k);
        }
    }
    // Propagate from the actual strike. Split long deck panels across
    // their longest edges so a bridge fails in successive sections.
    unsigned index=seed;
    auto panel=[&](auto& split,const Face& material,Point a,Point b,Point c,int depth)->void{
        Point ab=diff(a,b),bc=diff(b,c),ca=diff(c,a);
        float x=dot(ab,ab),y=dot(bc,bc),z=dot(ca,ca);
        float threshold=bridge?72.f:scale*1.15f;
        if(depth>0&&std::max({x,y,z})>threshold*threshold){
            if(y>x&&y>=z){auto p=a;a=b;b=c;c=p;}
            else if(z>x&&z>=y){auto p=a;a=c;c=b;b=p;}
            auto m=mid(a,b);
            split(split,material,a,m,c,depth-1);split(split,material,m,b,c,depth-1);return;
        }
        unsigned k=(++index)*19;
        Point origin=add(mid(a,b),diff(c,mid(a,b)),1.f/3.f);
        float delay=len(diff(origin,w.hit))/(bridge?340.f:220.f)+.18f*hash(k);
        float phase=sat((age-delay)/(bridge?1.2f:1.85f)),fall=phase*phase;
        Point slide{(hash(k+1)-.5f)*scale*.65f,0,(hash(k+2)-.5f)*scale*.65f};
        float base=ground+.31f+(.03f+hash(k+4)*.14f)*scale;
        auto warp=[&](Point p,float lean){
            auto h=p.y-ground;
            float rest=base+lean*scale*.14f+h*.065f;
            p.y+=(rest-p.y)*fall+.053f*scale*std::sin(phase*3.14159f);
            if(bridge){
                // Tear out the river span, fold its ends back towards the
                // piers, and leave broken ramps attached to both banks.
                float along=lengthwise?p.z-centre.z:p.x-centre.x;
                float edge=sat((std::abs(along)-48.f)/106.f);
                float bank=sat((std::abs(along)-190.f)/185.f);
                float sag=ground+edge*(.54f*h+scale*.21f*lean)-(1-edge)*7;
                p.y+=((1-bank)*(sag-rest)+bank*(ground+h-rest))*fall;
                float pull=std::copysign(21.f,along)*fall*(1-edge);
                if(lengthwise)p.z+=pull;else p.x+=pull;
                return camera(out,add(p,slide,fall*(1-bank)*(.31f+h/scale)));
            }
            return camera(out,add(p,slide,fall*(.23f+h/scale)));
        };
        unsigned shade=unsigned(255-fall*(145+hash(k+6)*56));
        auto tint=[&](int ch){return (((material.rgb>>ch)&255)*shade/255)<<ch;};
        out.faces.push_back({{warp(a,hash(k+10)),warp(b,hash(k+11)),warp(c,hash(k+12))},
            tint(0)|tint(8)|tint(16),material.texture});
    };
    for(auto& f:site.faces)for(size_t i=2;i<f.points.size();++i)
        panel(panel,f,f.points[0],f.points[i-1],f.points[i],bridge?5:3);
    if(near){
        scatter(out,w.hit,ground,scale,age,seed,86);
        if(bridge&&age>1.2f){
            for(int j:{-1,1}){
                auto p=centre;
                if(lengthwise)p.z+=j*125;else p.x+=j*125;
                scatter(out,p,ground,scale,age-1.2f,seed+j,55);
                if(out.blasts&&age<7){
                    float r=scale*std::sqrt(age-1.2f);
                    plume(out,p,r,r*1.14f,0xe1eaf0,165*sat((7-age)/4));
                }
            }
        }
    }
    if(!out.blasts||age>110)return;
    if(age<1.7f){
        float radius=scale*(.6f+age);
        plume(out,w.hit,radius,radius,0xff5a0d,235*(1-age/1.7f));
        plume(out,w.hit,radius*.63f,radius*.68f,0xffe977,247*(1-age/1.2f));
    }
    // Ground-hugging dust along the footprint followed by slower dark smoke.
    if(age<11.f)for(int j=0;j<38;++j){
        unsigned k=seed+j*33;
        auto p=bridge?add(site.lo,span,hash(k)):
            Point{site.lo.x+span.x*hash(k),ground,site.lo.z+span.z*hash(k+1)};
        p.y=ground;
        float dt=age-.34f-len(diff(p,w.hit))/280.f-hash(k+2)*.86f;
        if(dt<0)continue;
        float r=scale*(.44f+hash(k+3)*.53f)*std::sqrt(dt);
        p.x+=r*(hash(k+5)-.35f);p.y+=r*.42f;p.z+=r*(hash(k+6)-.5f);
        plume(out,p,1.3f*r,r,bridge?0xb6b4a3:0xa68c72,150*sat(1-dt/7));
    }
    Point base={w.hit.x,ground+scale*.1f,w.hit.z};
    if(bridge){
        // Fire stays on dry wreckage instead of hanging over open water.
        if(lengthwise)base.z=centre.z+std::copysign(std::max(116.f,std::abs(w.hit.z-centre.z)),w.hit.z-centre.z);
        else base.x=centre.x+std::copysign(std::max(116.f,std::abs(w.hit.x-centre.x)),w.hit.x-centre.x);
    }
    for(int j=34;j>=0;j--){
        float t=std::fmod(age+j*.49f,17.15f);
        if(t>age)continue;
        float r=scale*(.56f+t*.145f);
        Point p=add(base,{.19f,.50f,.06f},t*scale);
        p.x+=r*(hash(seed+j)-.5f);p.z+=r*(hash(seed+j+44)-.5f);
        plume(out,p,r,r*1.24f,j%3?0x2f2824:0x5c544f,185*sat(1-t/17.15f)*sat((110-age)/62));
    }
    if(age<42)for(int j=0;j<14;j++){
        float t=std::fmod(age+j*.175f,2.45f);
        if(t>age)continue;
        Point p=add(base,{.1f,.48f,0},scale*t);p.x+=scale*(hash(seed+2*j)-.5f);
        p.z+=scale*(hash(seed+2*j+1)-.5f);
        float r=scale*(.18f+.35f*hash(seed+j))*sat(1-t/2.45f);
        float power=230*sat((42-age)/25)*sat(1-t/2.45f);
        plume(out,p,r,r*2,0xfe470e,power);plume(out,p,r*.6f,r*1.33f,0xffd256,power);
    }
}
static void append(Scene& out){
    if(!enabled||movie)return;
    for(auto& pair:wrecks)if(now>=pair.second.tick)draw(out,pair.first,pair.second);
    if(!out.blasts)return;
    for(unsigned i=0;i<std::min<unsigned>(chipCount,chips.size());++i){
        const auto& c=chips[i];float age=(now-c.tick)/256.f;
        if(age>1.6f)continue;
        float radius=2+age*7;
        plume(out,add(c.at,{1,4,0},age),radius,radius,age<.15f?0xffdf79:0x84786d,210*(1-age/1.6f));
        if(age<.94f)scatter(out,c.at,c.at.y-8,7,age,c.tick+i,14);
    }
}
} // ruins

