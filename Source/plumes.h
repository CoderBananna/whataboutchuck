// Flight Deck, GPL-2.0-or-later. Included after wingwake.h.
// Store world-space exhaust samples at the simulation rate. There is no
// separate particle clock for a headset, external camera or second eye.
#pragma once
namespace fragments {
static bool traceTrails=false;
struct Plume {
    struct Knot { unsigned tick; Point p[4]; };
    Knot path[224]{};
    unsigned id=0,last=0,n=0,head=0,channels=0;
    Point measured{};
    bool motor=false,fromRack=false;
    Knot& back(unsigned k){return path[(head+224-k)%224];}
};
static Plume plumes[32];
static unsigned plumeTick;
static void trailBegin(unsigned tick,bool reset){
    if(reset||tick-plumeTick>128)for(auto& a:plumes)a.id=0;
    plumeTick=tick;
}
static void trailSource(const uint8_t* q,unsigned slot){
    const unsigned md=word(q),id=(md<<16)|slot;
    const bool motor=md==0x74ae;
    const auto p=centre(q);
    if(!motor&&p.y<5)return;
    Plume* target=nullptr;
    // Never let a departing bomber formation displace an inbound missile.
    for(unsigned j=motor?0:12;j<(motor?12:32);j++){
        auto& a=plumes[j];
        if(a.id==id&&a.last+1>=state.clock){target=&a;break;}
        if(!target&&(!a.id||plumeTick-a.back(0).tick>1536))target=&a;
    }
    if(!target)return;
    auto& a=*target;
    if(a.id!=id||a.last+1<state.clock){
        a.n=a.head=0;a.id=id;a.motor=motor;a.fromRack=false;
    }
    a.last=state.clock;
    Burst axes;
    orient(axes,q,p,false,0);
    Plume::Knot k{};k.tick=plumeTick;
    // Nozzle stations measured on the highest-detail PNT meshes. B-52
    // engines exhaust in four pairs. Props start behind their nacelles.
    auto pair=[&](int i,float x,float y,float z,float scale){
        for(int s=0;s<2;s++)k.p[i+s]=place(axes,(s?x:-x)*scale,y*scale,z*scale);
    };
    a.channels=4;
    switch(md){
    case 0xa552: pair(0,20,-4,24,.6096f);pair(2,42,-1,21,.6096f);break;
    case 0x4e80: pair(0,26,-3,-4,.6096f);pair(2,60,0,9,.6096f);break;
    case 0x4ed0: pair(0,67,-9,12,.6096f);pair(2,117,-14,-24,.6096f);break;
    case 0x7e3e: pair(0,32,-4,6,.3048f);a.channels=2;break;
    case 0x7f7e: pair(0,27,-8,-31,.3048f);a.channels=2;break;
    case 0x5a62: k.p[0]=place(axes,0,-4*.3048f,-140*.3048f);a.channels=1;break;
    default:k.p[0]=p;a.channels=1;break;
    }
    if(a.n){
        unsigned elapsed=plumeTick-a.back(0).tick;
        if(!elapsed)return;
        // Compare the same physical point from tick to tick. The
        // visible nozzle can be metres from the DOS projectile origin.
        auto delta=shift(k.p[0],a.measured,-1);
        float lim=(motor?2100.f:950.f)*elapsed/256.f+8;
        if(elapsed>96||square(delta)>lim*lim)a.n=0;
        else if(square(delta)<.02f)return;
        // Keep a live leading edge and space older samples by flight time.
        else if(a.n>=2&&plumeTick-a.back(1).tick<(motor?8u:20u)){
            a.measured=k.p[0];a.back(0)=k;return;
        }
    }
    a.measured=k.p[0];a.head=(a.head+1)%224;a.n=std::min(224u,a.n+1);a.back(0)=k;
}
static void drawPlumes(vc::Scene& scene){
    auto sat=[](float x){return std::clamp(x,0.f,1.f);};
    unsigned faces=0,missiles=0,remote=0,heavy=0,ice=0;
    for(auto& a:plumes){
        if(!a.id||!a.n)continue;
        bool live=a.last==state.clock;
        unsigned gap=plumeTick-a.back(0).tick;
        if(gap>1536){a.id=0;continue;}
        uint16_t source=0;
        if(live)for(const auto& t:scene.tracks)if(t.id==a.id&&t.end>t.first&&t.first<65535){
            source=uint16_t(t.first+1);
            // Follow the visible rail release during the short blend from
            // the aircraft hardpoint to the game's projectile position.
            if(a.motor){
                auto* shot=rack::lookup(a.id&65535);
                a.fromRack=shot!=nullptr;
                a.back(0).p[0]=shot?shift(t.centre,shot->nozzleOffset,1):t.centre;
            }
            break;
        }
        if(a.n<2)continue;
        const auto origin=camera(scene,a.back(0).p[0]);
        float d=std::sqrt(square(origin)),visibility=sat((15000-d)/4000.f);
        if(visibility<=0)continue;
        const float cold=a.motor?0.f:sat((a.back(0).p[0].y-4600.f)/1900.f);
        // Engine smoke now starts at the individual ports in hybrid_power.
        // Only cold condensation and the existing missile wakes belong here.
        if(!a.motor&&cold<=0)continue;
        const float life=a.motor?4.2f:1.7f+4.3f*cold;
        if(gap>life*256)continue;
        unsigned before=faces;
        for(unsigned j=0;j<a.channels;j++){
            Point side{},left{},right{};
            uint8_t follow=0;
            bool linked=false;
            float priorAge=0;
            unsigned stride=a.motor?1:d>2500?4:d>900?2:1;
            for(unsigned i=0;i<a.n&&faces<2600;i+=i?stride:1){
                auto& k=a.back(i);
                float age=(plumeTick-k.tick)/256.f;
                if(age>life)break;
                Point pos=k.p[j];
                float phase=(k.tick%65536)*(6.2831853f/256)*1.5f+j;
                float swell=age*age*(a.motor?.84f:.48f);
                pos.x+=swell*(.7f+.15f*std::sin(phase*.5f));
                pos.y+=age*((a.motor?1.9f:.25f)+.35f*std::cos(phase));
                auto p=camera(scene,pos);
                auto axis=shift(a.back(i?i-1:0).p[j],a.back(std::min(i+1,a.n-1)).p[j],-1);
                auto dir=shift(shift(shift({},scene.eastDir,axis.x),scene.up,axis.y),scene.northDir,axis.z);
                Point edge=perpendicular(p,dir);
                if(dotWing(side,edge)<0)edge=shift({},edge,-1);
                if(square(edge)<.2f)edge=side;
                side=edge;
                float growth=1-std::exp(-age*(a.motor?14.f:5.f));
                float size=a.motor?.24f+growth*(4.6f+age*3.8f):.84f+growth*(2.1f+age*1.7f);
                // At an arm's length the broad distant plume can bury
                // both the motor and its neighbouring live store.
                if(a.fromRack){
                    float spread=sat(age*1.75f);
                    size=.09f+3.3f*age+(size-.09f-3.3f*age)*spread*spread*(3-2*spread);
                }
                size*=1+.105f*std::sin(phase*2);
                auto v=[&](float x){
                    Point q=shift(p,side,x*size);
                    q.u=320*x;q.v=(float(plumeTick%65536)-float(plumeTick-k.tick))*3.90625f;
                    return q;
                };
                auto l=v(-1),r=v(1);
                auto weight=uint8_t(255*sat(1-age/(a.motor?.105f:.24f)));
                if(linked){
                    float frost=cold*sat((age-.09f)*3.f);
                    unsigned colour=a.motor?0xfff8e6:0xedf5fd;
                    float alpha=visibility*(a.motor?222:191*frost)*sat((life-age)/(life*.8f));
                    if(a.motor)alpha*=sat((std::sqrt(square(p))-1.5f)/8);
                    if(alpha>=3){
                        vc::Face f{{left,right,r,l},colour,37,int(alpha)};
                        if(a.fromRack&&rack::state.seat)f.texture=38;
                        if(source&&follow){f.wakeSource=source;f.wakeFront=follow;f.wakeBack=weight;}
                        scene.faces.push_back(std::move(f));faces++;
                        if(a.motor&&age>(a.fromRack?.23f:.07f)&&age-priorAge>.023f&&d<4200&&i%3==1){
                            puff(scene,pos,unit(axis),size*.68f,size*1.25f,0xfff9e9,alpha*.37f);
                            priorAge=age;
                        }
                    }
                }
                left=l;right=r;follow=weight;linked=true;
            }
        }
        if(before!=faces){
            if(a.motor){missiles++;if(live&&!rack::lookup(a.id&65535))remote++;}
            else{heavy++;ice+=cold>0;}
        }
    }
    if(traceTrails){
        static FILE* log=std::fopen("trails.csv","w");
        if(log){
            if(!std::ftell(log))std::fprintf(log,"frame,tick,plume_faces,missile_trails,non_rack_motors,exhaust_aircraft,condensing,banked_ai\n");
            int banks=0;
            for(auto& w:wakes)if(!w.pilot&&w.id&&w.seen==state.clock&&w.count>=2&&w.back(0).strength>.1f)banks++;
            std::fprintf(log,"%d,%u,%u,%u,%u,%u,%u,%d\n",pilot::clockFrame,plumeTick,faces,missiles,remote,heavy,ice,banks);
        }
    }
}
}

