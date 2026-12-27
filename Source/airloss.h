// Flight Deck. GPL-2.0-or-later.
// Read-only visual aircraft damage. Included inside the world renderer,
// after the wing and motor trails so all four use the same clock and camera.
#pragma once
namespace fragments::breakup {
static unsigned now=0,flightMap=0,pilotSlot=0,serial=0;
static float age(unsigned tick){return float(now-tick)/256.f;}
static float sat(float x){return std::clamp(x,0.f,1.f);}
static Point sub(Point a,Point b){return shift(a,b,-1);}
static Point mul(Point a,float t){return shift({},a,t);}
static float range(const vc::Scene& s,Point p){return std::sqrt(square(camera(s,p)));}
static Point orientLocal(const Burst& b,Point p){return shift(shift(mul(b.right,p.x),b.up,p.y),b.forward,p.z);}
static float weight(float span){return std::clamp(.55f+span*.033f,.85f,4.5f);}
struct Part {
    std::vector<vc::Face> mesh;
    Point pivot{},origin{},velocity{},axis{},grade{};
    Burst frame{};
    float drag=0,spin=0,when=0,settle=0,floor=0;
    unsigned tick=0;
    bool loose=false;
};
// Each section takes a separate slice of the original painted model. An
// outboard panel can peel off first, followed by the spar, tail and nose.
enum Section {PortTip,StarTip,PortWing,StarWing,Tail,Nose,Fin,Core,PortInner,StarInner,PortOuter,StarOuter,Count};
struct Loss {
    unsigned id=0,born=0,seen=0,seed=0,pattern=0,serial=0,crash=0,chipAt=0;
    bool captured=false,ground=false;
    Burst body{};
    Point grade{};
    std::array<Part,Count> parts{};
    float span=0,size=1;
    struct Flame {unsigned tick=0;Point at{},other{};};
    Flame path[74]{};
    unsigned head=0,length=0;
    Flame& past(unsigned k){return path[(head+74-k)%74];}
};
struct Scatter {
    Burst hit{};
    unsigned born=0,seed=0;
    float size=0;
    bool heavy=false;
};
static Loss losses[24];
static Scatter sprays[36];
static unsigned sprayIndex=0;
static void trace(const char* name,unsigned id,int hp,float span,Point p,int pattern=-1,int part=-1){
    if(!traceTrails)return;
    static FILE* file=std::fopen("airloss.csv","w");
    if(!file)return;
    if(!std::ftell(file))std::fprintf(file,"frame,tick,event,model,slot,hp,half_span_m,x,y,z,pattern,section\n");
    std::fprintf(file,"%d,%u,%s,%04x,%u,%d,%.2f,%.2f,%.2f,%.2f,%d,%d\n",
                 pilot::clockFrame,now,name,id>>16,id&65535,hp,span,p.x,p.y,p.z,pattern,part);
    std::fflush(file);
}
static void spray(Burst b,float size,bool heavy,unsigned seed){
    sprays[sprayIndex++%std::size(sprays)]={b,now,seed,size,heavy};
}
static void sever(vc::Scene&,unsigned,const traffic::Aircraft&,float,size_t);
static void begin(unsigned tick,unsigned map,unsigned own){
    traffic::fracture=sever;
    // A return from the map, a camera change or a paused second view
    // must not restore a ruined aircraft. A new mission rolls back F0D2.
    if(pilotSlot!=own||flightMap!=map||tick<now){
        for(auto& v:losses)v=Loss{};
        for(auto& v:sprays)v={};
        serial=sprayIndex=0;
    }
    pilotSlot=own;flightMap=map;now=tick;
}
static Loss* find(unsigned key){
    for(auto& v:losses)if(v.id==key&&!v.ground)return &v;
    return nullptr;
}
// Half-spans in the renderer's scaled world, measured from the widest
// PNT level. A direct conversion on sample two has no measured span yet.
constexpr unsigned b29Model=0x4e80,b52Model=0x4ed0;
constexpr float b29Half=135*.6096f,b52Half=180*.6096f;
static float halfSpan(unsigned id,float measured){
    if(measured>0)return measured;
    return (id>>16)==b29Model?b29Half:(id>>16)==b52Model?b52Half:18.f;
}
static float scarSpan(const Loss& v){
    // Use the same heavy impact footprint for both bombers. Keep the
    // actual wing dimensions for cuts, fire origins and tumbling parts.
    return (v.id>>16)==b29Model?std::max(v.span,b52Half):v.span;
}
static Loss& fresh(unsigned id,Point at,float span){
    auto* slot=&losses[0];
    for(auto& b:losses){
        if(!b.id){slot=&b;break;}
        if((b.ground&&!slot->ground)||(slot->ground==b.ground&&b.born<slot->born))slot=&b;
    }
    auto& v=*slot;
    v=Loss{};
    v.id=id;v.span=halfSpan(id,span);v.size=weight(v.span);
    v.born=v.seen=now;v.serial=++serial;
    v.seed=(id*2654435761u)^(now*719u);
    // 0 = intact burning spiral, 1 = asymmetrical failure, 2 = wing
    // cascade, 3 = tail first, 4 = violent fuel fire. A B-52 follows its
    // original spiral intact once in sixteen, otherwise it sheds sections.
    v.pattern=unsigned(sample(v.seed)*4.999f);
    if((id>>16)==b52Model)v.pattern=sample(v.seed+9)<.0625f?0:2+v.pattern%3;
    static constexpr float timings[][Core+1]={
        {9999,9999,9999,9999,9999,9999,9999,9999},
        {.34f,3.6f,1.09f,5.8f,6.7f,8,.87f,9999},
        {.15f,.57f,1.4f,2.05f,3.12f,4.14f,2.66f,9999},
        {1.1f,2.17f,3.8f,2.97f,.68f,4.67f,.07f,9999},
        {.04f,.11f,.5f,.39f,.77f,1.14f,.19f,9999}
    };
    for(unsigned i=0;i<=Core;i++){
        const int side=i<4&&(v.seed&1)?(i^1):i;
        v.parts[i].when=timings[v.pattern][side]*(.75f+.53f*sample(v.seed+1));
    }
    for(int i=0;i<4;i++){
        auto wing=i<2?PortWing:PortTip;
        v.parts[PortInner+i].when=v.pattern?v.parts[wing+(i&1)].when*(.42f+.46f*sample(v.seed+i+16)):9999.f;
    }
    v.body.start=at;
    return v;
}

// The terrain mesh is already in world metres. Keep just the mountain
// triangles for the few occasions on which a section or crater needs a
// ground height. No probing of the map or GPU readback during frame draws.
struct Slope {
    Point p,dx,dz;
    float xmin,xmax,zmin,zmax;
    bool test(Point at,float& height,Point& grade) const{
        if(at.x<xmin||at.x>xmax||at.z<zmin||at.z>zmax)return false;
        float x=at.x-p.x,z=at.z-p.z;
        float a=dx.x*x+dx.z*z,b=dz.x*x+dz.z*z;
        if(a<-.00001f||b<-.00001f||a+b>1.00001f)return false;
        float y=p.y+dx.y*a+dz.y*b;
        if(y<=height)return false;
        grade={dx.x*dx.y+dz.x*dz.y,0,dx.z*dx.y+dz.z*dz.y};
        height=y;
        return true;
    }
};
static float ground(Point at,Point& grade){
    static std::vector<Slope> hills;
    static int revision=-1;
    const auto& land=world::scene();
    if(land.terrainRevision!=revision){
        hills.clear();revision=land.terrainRevision;
        for(const auto& face:land.faces){
            if(face.texture!=scenery::Stone&&face.texture!=42)continue;
            const auto& pts=face.points;
            for(size_t i=2;i<pts.size();i++){
                auto p=pts[0],l=pts[i-1],r=pts[i];
                if(std::max({p.y,l.y,r.y})<1)continue;
                auto a=sub(l,p),b=sub(r,p);
                float d=a.x*b.z-a.z*b.x;
                // Untextured mountains also use 42, but the model buildings
                // are much smaller and have vertical walls and small roofs.
                if(std::abs(d)<(face.texture==42?11000.f:.01f))continue;
                hills.push_back({p,{b.z/d,a.y,-b.x/d},{-a.z/d,b.y,a.x/d},
                     std::min({p.x,l.x,r.x}),std::max({p.x,l.x,r.x}),
                     std::min({p.z,l.z,r.z}),std::max({p.z,l.z,r.z})});
            }
        }
    }
    grade={};
    float height=0;
    for(const auto& h:hills)h.test(at,height,grade);
    return height;
}
static Point trajectory(const Part& a,float t){
    auto p=shift(a.origin,a.velocity,(1-std::exp(-a.drag*t))/a.drag);
    p.y-=4.905f*t*t;
    return p;
}
static void settle(Part& a){
    // A few swept intervals avoid landing on the far side of a hill.
    // Then solve the first contact with the surface, once at detachment.
    auto above=[&](float t){
        auto p=trajectory(a,t);
        return p.y>ground(p,a.grade);
    };
    float lo=0,hi=.125f;
    while(hi<180&&above(hi)){
        lo=hi;
        hi+=std::max(.125f,.18f*hi);
    }
    for(int i=0;i<16;++i){
        float t=.5f*(lo+hi);
        if(above(t))lo=t;else hi=t;
    }
    a.settle=hi;
    auto p=trajectory(a,hi);
    a.floor=ground(p,a.grade);
}

static void releasePart(Loss& v,int index){
    auto& a=v.parts[index];
    if(a.loose||a.mesh.empty())return;
    a.frame=v.body;
    a.origin=shift(v.body.start,orientLocal(v.body,a.pivot),1);
    a.origin.y=std::max(.2f,a.origin.y);
    const unsigned seed=v.seed+index*397;
    const float sign=a.pivot.x<0?-1.f:1.f;
    Point delta=unit(shift(a.pivot,{0,1,0},(sample(seed)-.5f)*v.span));
    if(v.ground)delta=unit({std::cos(index*2.4f),.84f,std::sin(index*2.4f)});
    else delta=orientLocal(v.body,delta);
    a.velocity=shift(mul(v.body.velocity,v.ground?.16f:.93f),delta,
         (v.ground?13.f:7.f)+sample(seed+1)*(v.ground?21.f:10.f)*std::sqrt(v.size));
    if(v.ground){
        // Large hull sections skid out through the fire, rather than
        // bouncing back into the air like small shrapnel.
        a.origin.y=std::min(a.origin.y,v.body.start.y+2.f);
        a.velocity.y=3.f+5.f*sample(seed+19);
        a.velocity.x*=.72f;
        a.velocity.z*=.72f;
    }
    a.axis=unit({sign*(.39f+sample(seed+4)),sample(seed+7)-.42f,2*sample(seed+2)-1});
    a.spin=(1.1f+sample(seed+8)*3.2f)/std::sqrt(v.size);
    a.drag=.13f+sample(seed+5)*.26f;
    settle(a);
    a.tick=now;a.loose=true;
    if(!v.ground){
        auto source=v.body;source.start=a.origin;
        spray(source,v.size*.73f,false,seed);
    }
    trace("detach",v.id,0,v.span,a.origin,v.pattern,index);
}
static void impactAt(Loss& v,Point point){
    if(v.ground)return;
    v.ground=true;
    v.crash=now;
    point.y=std::max(point.y,ground(point,v.grade));
    v.body.start=point;
    v.body.velocity.y=0;
    for(int i=0;i<Count;++i)releasePart(v,i);
    auto source=v.body;
    source.start.y+=.7f*v.size;
    source.velocity=mul(source.velocity,.21f);
    spray(source,v.size,true,v.seed+813);
    trace("crater",v.id,0,v.span,point,v.pattern);
}
static void advanceLoss(Loss& loss,const Burst& body){
    loss.seen=now;loss.body=body;
    if(loss.captured)for(int i=0;i<Count;i++)
        if(age(loss.born)>=loss.parts[i].when)releasePart(loss,i);
    // A chain of hot, rising eddies follows the *curve* of the spiral.
    if(!loss.length||now-loss.past(0).tick>=12){
        loss.head=(loss.head+1)%74;loss.length=std::min(74u,loss.length+1);
        auto& f=loss.past(0);
        float arm=loss.parts[PortWing].loose?.06f:.22f;
        float opposite=loss.parts[StarWing].loose?.06f:.22f;
        f={now,place(body,-arm*loss.span,0,0),place(body,opposite*loss.span,0,0)};
        if(now-loss.chipAt>109&&age(loss.born)<14.f){
            auto s=body;s.start=f.at;
            spray(s,loss.size*.49f,false,loss.seed+now);
            loss.chipAt=now;
        }
    }
}
static void follow(const Plane& c,const Plane& prev){
    auto* v=find(c.id);
    if(c.value>0&&v){
        // Actor reuse is never a second death.
        *v=Loss{};v=nullptr;
    }
    if(!v&&c.value>=prev.value)return;
    Burst body;
    orient(body,c.object,c.at,false,prev.value-c.value);
    body.velocity=c.speed;
    if(c.value<prev.value){
        trace("hit",c.id,c.value,c.span,c.at);
        spray(body,weight(c.span),!c.value||body.damage>=45,c.id^(now*2791u));
        if(!c.value){
            v=&fresh(c.id,c.at,c.span);
            trace("fatal",c.id,c.value,v->span,c.at,v->pattern);
        }
    }
    if(v)advanceLoss(*v,body);
}
// Reacquire only a wreck we already saw die. A skipped object-list
// entry or a camera cut can clear the previous sample for one frame.
// Drawing the stock model here would briefly restore both missing wings.
static void resume(Plane& c){
    auto* v=find(c.id);
    if(!v)return;
    if(c.value>0){*v=Loss{};return;}
    const auto dt=now-v->seen;
    const auto displacement=sub(c.at,v->body.start);
    const float limit=dt?8+dt*(900.f/256.f):16.f;
    if(dt>256||square(displacement)>limit*limit){*v=Loss{};return;}
    c.span=v->span;
    c.speed=dt?mul(displacement,256.f/dt):v->body.velocity;
    // No new hit, reroll or fresh timestamp for a resumed fatal event.
    Burst body;
    orient(body,c.object,c.at,false,0);
    body.velocity=c.speed;
    advanceLoss(*v,body);
}
// On the AI spiral path the game deactivates the wreck and stamps
// its final fixed-point X/Z into one of five shared impact objects.
// These slots also serve ground ordnance. Require the same dead actor,
// a fresh stamp and exact position agreement before claiming an impact.
static bool pooledImpact(const Loss& v,const uint8_t* table,const uint8_t* d,Point& where){
    const unsigned slot=v.id&65535u;
    if(slot>0xffae||word(d+0x94)!=word(d+0xe840)||now-v.seen>256)return false;
    const auto* wreck=table+slot;
    if(word(wreck)!=(v.id>>16)||word(wreck+26)!=slot||(wreck[2]&1)||wreck[28])return false;
    for(int i=0;i<5;i++){
        const auto* record=d+0xbd18+6*i;
        unsigned off=word(record),stamp=unsigned(position(record+2));
        if(!off||off>0xffe8||stamp<v.seen||stamp>now)continue;
        const auto* candidate=table+off;
        if(word(candidate)!=0x52a2||!(candidate[2]&1))continue;
        if(position(candidate+6)!=position(wreck+6)||position(candidate+14)!=position(wreck+14))continue;
        Point p=centre(candidate);
        if(square(sub(p,v.body.start))>450.f*450.f)continue;
        where=p;
        return true;
    }
    return false;
}
static void finish(const uint8_t* table,const uint8_t* d){
    // Some impacts still use a direct model change in the actor slot.
    for(unsigned i=0;i<state.count;++i){
        const auto& p=state.previous[i];
        if((p.id&65535)==pilotSlot||(p.id>>16)==traffic::truckDescriptor)continue;
        auto* q=table+(p.id&65535);
        if(word(q)!=0x52a2)continue;
        Point c=centre(q);
        if(square(sub(c,p.at))>450.f*450.f)continue;
        auto* v=find(p.id);
        if(!v){v=&fresh(p.id,p.at,p.span);v->body.velocity=p.speed;}
        trace("conversion",p.id,0,v->span,c,v->pattern);
        impactAt(*v,c);
    }
    for(auto& v:losses)if(v.id&&!v.ground&&v.seen!=now){
        const uint8_t* q=table+(v.id&65535);
        if(word(q)==0x52a2&&square(sub(centre(q),v.body.start))<450.f*450.f){
            impactAt(v,centre(q));continue;
        }
        Point point{};
        if(pooledImpact(v,table,d,point)){
            trace("pooled",v.id,0,v.span,point,v.pattern);
            impactAt(v,point);continue;
        }
        // No fictitious ground strike if a mission ends or an airborne
        // object disappears unexpectedly. Retire after one second.
        if(age(v.seen)>1){
            trace("retire",v.id,0,v.span,v.body.start,v.pattern);
            v=Loss{};
        }
    }
}
// Polygon clipping keeps UVs continuous, including giant single-face
// wings. Partition the captured painted mesh once at the fatal event.
static void slice(vc::Face& input,Part& part,Point normal,float offset){
    auto& p=input.points;
    if(p.size()<2)return;
    bool outside=false,inside=false;
    for(auto v:p){
        if(dotWing(v,normal)>offset)outside=true;else inside=true;
    }
    if(!outside)return;
    if(!inside){part.mesh.push_back(std::move(input));p.clear();return;}
    vc::Face a,b;
    a.rgb=b.rgb=input.rgb;a.texture=b.texture=input.texture;a.alpha=b.alpha=input.alpha;
    const bool line=p.size()==2;
    auto last=p.back();
    float before=dotWing(last,normal)-offset;
    for(auto v:p){
        float after=dotWing(v,normal)-offset;
        if(((before>0)!=(after>0))&&(!line||!a.points.empty()||!b.points.empty())){
            float t=before/(before-after);
            Point between=shift(last,sub(v,last),t);
            between.u=last.u+t*(v.u-last.u);between.v=last.v+t*(v.v-last.v);
            a.points.push_back(between);b.points.push_back(between);
        }
        (after>0?b:a).points.push_back(v);
        last=v;before=after;
    }
    if(b.points.size()>=(line?2u:3u))part.mesh.push_back(std::move(b));
    input=std::move(a);
}
static void sever(vc::Scene& scene,unsigned key,const traffic::Aircraft& plane,float scale,size_t first){
    auto* loss=find(key);
    if(!loss||loss->seen!=now||first>=scene.faces.size())return;
    auto& v=*loss;
    auto& b=v.body;
    if(!v.captured){
        // Invert the live projection basis so the detached fragments do
        // not rotate with the observer. Minor fixed-point skew is expected.
        Point origin=camera(scene,b.start);
        auto toCamera=[&](Point a){
            return shift(shift(mul(scene.eastDir,a.x),scene.up,a.y),scene.northDir,a.z);
        };
        auto x=toCamera(b.right),y=toCamera(b.up),z=toCamera(b.forward);
        float det=dotWing(x,cross(y,z));
        if(std::abs(det)<.5f)return;
        auto X=mul(cross(y,z),1/det),Y=mul(cross(z,x),1/det),Z=mul(cross(x,y),1/det);
        auto& m=v.parts;
        for(size_t i=first;i<scene.faces.size();++i){
            auto f=std::move(scene.faces[i]);
            for(auto& p:f.points){
                auto delta=sub(p,origin);
                p={dotWing(X,delta),dotWing(Y,delta),dotWing(Z,delta),p.u,p.v};
            }
            // The B-52's paired engines cross the wing split. Keep
            // each of the four complete painted pods on its own path.
            if((key>>16)==b52Model&&!f.points.empty()){
                const bool left=f.points.front().x<0;
                const bool inner=std::abs(f.points.front().x)<scale*90;
                bool pod=true;
                for(auto p:f.points){
                    float x=std::abs(p.x)/scale;
                    if((p.x<0)!=left||p.y>-3*scale||p.z< -25*scale||p.z>52*scale||
                        (inner?(x<57||x>76):(x<107||x>126)))pod=false;
                }
                if(pod){
                    m[(inner?PortInner:PortOuter)+(left?0:1)].mesh.push_back(std::move(f));
                    continue;
                }
            }
            slice(f,m[PortTip],{-1,0,0},v.span*.62f);
            slice(f,m[StarTip],{1,0,0},v.span*.62f);
            slice(f,m[Fin],{0,1,-.07f},scale*plane.top*.53f);
            slice(f,m[Tail],{0,0,-1},-scale*plane.rear*.58f);
            slice(f,m[PortWing],{-1,0,0},v.span*.176f);
            slice(f,m[StarWing],{1,0,0},v.span*.176f);
            slice(f,m[Nose],{0,0,1},scale*plane.front*.45f);
            if(f.points.size()>=2)m[Core].mesh.push_back(std::move(f));
        }
        for(auto& piece:m){
            unsigned count=0;
            for(const auto& f:piece.mesh)for(auto p:f.points){piece.pivot=shift(piece.pivot,p,1);++count;}
            if(count)piece.pivot=mul(piece.pivot,1.f/count);
        }
        v.captured=true;
    }
    scene.faces.resize(first);
    for(auto& part:v.parts)if(!part.loose)for(auto face:part.mesh){
        for(auto& p:face.points){
            auto q=camera(scene,place(b,p.x,p.y,p.z));
            p={q.x,q.y,q.z,p.u,p.v};
        }
        scene.faces.push_back(std::move(face));
    }
}

static constexpr Point sky{0,1,0};
static Point flight(const Part& a,float t){
    auto p=trajectory(a,t);
    if(t>=a.settle)p.y=a.floor+.2f;
    return p;
}
static void debris(vc::Scene& s,const Loss& v,unsigned index,bool detail){
    const auto& a=v.parts[index];
    if(!a.loose)return;
    const float elapsed=age(a.tick),t=std::min(elapsed,a.settle);
    const bool landed=elapsed>=a.settle;
    auto pos=flight(a,t);
    float distance=range(s,pos);
    if(distance>(landed?2800:6000)*std::sqrt(v.size))return;
    unsigned first=s.faces.size();
    float c=std::cos(t*a.spin),h=std::sin(t*a.spin);
    // Rotate in free flight about the centre of this section. Once
    // grounded it stays put, blackened and buckled into the field.
    for(auto f:a.mesh){
        if(landed){
            auto rgb=f.rgb;
            f.texture=0;
            f.rgb=0x191616+((rgb>>2)&0x3f3f3f);
        }
        for(auto& p:f.points){
            Point d=orientLocal(a.frame,sub(p,a.pivot));
            d=shift(shift(mul(d,c),cross(a.axis,d),h),a.axis,dotWing(a.axis,d)*(1-c));
            if(landed)d.y=dotWing(a.grade,d)+std::max(.04f,.12f*d.y);
            Point q=shift(pos,d,1);
            q.y=std::max(.19f,q.y);
            q=camera(s,q);
            p={q.x,q.y,q.z,p.u,p.v};
        }
        s.faces.push_back(std::move(f));
    }
    track(s,0xfb000000u|((v.serial&0xffffu)<<8)|index,first,pos);
    if(!s.blasts||!detail||elapsed>18.f||landed)return;
    const unsigned seed=v.seed+index*509;
    float strength=sat(1.2f-elapsed*.068f);
    Point flow=unit(shift(mul(a.velocity,-std::exp(-a.drag*t)),sky,9.81f*t+1));
    float radius=(index<2?.83f:1.48f)*v.size;
    // Only the larger pieces trail fire all the way down.
    if((index>=2||sample(seed)>.5f)&&distance<3200*v.size)
        torch(s,pos,flow,a.frame.right,a.frame.up,radius,t*22,strength,seed,6);
    for(int j=1;j<=14;++j){
        float dt=j*.049f;
        if(t<dt)break;
        auto q=flight(a,t-dt);
        float r=radius*(.78f+dt*2);
        q.y+=dt*dt*3.f;
        puff(s,q,flow,r,r+1.8f,j<4?0xea5315:0x403633,(135-9*j)*strength);
    }
}
static void plume(vc::Scene& s,Loss& v,float distance){
    const float t=age(v.born);
    const float k=v.size;
    const float opacity=sat((8400-distance)/1400);
    if(opacity<=0)return;
    // Separate engine fires trace the two wing roots. Old knots continue
    // to rise and roll after the fuselage has hit the ground.
    for(unsigned i=0;i<v.length;++i){
        auto& f=v.past(i);
        float dt=age(f.tick);
        if(dt>=3.7f)break;
        unsigned seed=v.seed+f.tick*23;
        auto r=k*(2.1f+dt*3.9f)*(.84f+sample(seed)*.35f);
        auto a=sat((3.7f-dt)*.32f)*opacity;
        Point drift={dt*(1.8f+sample(seed+1)*k),(2.5f+dt)*dt*k,dt*k*std::sin(dt*2.3f)};
        for(int wing=0;wing<2;wing++){
            auto q=shift(wing?f.other:f.at,drift,1);
            auto& f0=i?v.past(i-1):f;
            auto dir=sub(wing?f0.other:f0.at,wing?f.other:f.at);
            float len=std::sqrt(square(dir));
            q=shift(q,dir,.38f);
            if(len<.01f)dir=sky;
            puff(s,q,dir,r,r+len*.69f,dt<.17f?0x893414:i%3?0x2a2524:0x484343,204*a);
            if(dt<.4f)puff(s,q,dir,r*.72f,r+len*.52f,dt<.17f?0xff9421:0xff4513,(1-dt*2.5f)*221*a);
        }
    }
    if(v.ground)return;
    auto& b=v.body;
    auto flow=square(b.velocity)>1?unit(mul(b.velocity,-1)):mul(b.forward,-1);
    unsigned first=s.faces.size();
    for(int j=0;j<2;++j){
        float offset=(v.parts[j?StarWing:PortWing].loose?.06f:.22f)*v.span;
        auto src=place(b,j?offset:-offset,.4f*k,0);
        torch(s,src,flow,b.right,b.up,k*2.35f,t*25,opacity,v.seed+j*39,17);
    }
    track(s,0xfb000080u|((v.serial&0xffffu)<<8),first,b.start);
}
static void crater(vc::Scene& s,const Loss& v,bool detail){
    auto at=v.body.start;
    const float span=scarSpan(v);
    const float t=age(v.crash),k=weight(span),radius=6+span*.35f;
    // Dark inner bowl, raised ragged rim and ejecta. This is local
    // geometry, leaving the original collision surface untouched.
    const float d=range(s,at);
    if(d>4500*std::sqrt(k))return;
    auto raised=[&](Point delta){delta.y+=dotWing(delta,v.grade);return shift(at,delta,1);};
    auto ring=[&](int i,float scale,float h){
        float r=radius*scale*(.83f+.35f*sample(v.seed+i%21));
        float a=i*(6.2831853f/21);
        return camera(s,raised({std::sin(a)*r,h,std::cos(a)*r}));
    };
    auto centre=camera(s,shift(at,sky,.17f));
    for(int i=0;i<21;++i){
        auto edge=[&](int j){return ring(j,.74f,.19f+k*(.4f+.66f*sample(v.seed+43+j%21)));};
        auto l=edge(i),r=edge(i+1);
        s.faces.push_back({{centre,l,r},i%4?0x211a18u:0x342a26u});
        s.faces.push_back({{l,ring(i,1.17f,.12f),ring(i+1,1.17f,.12f),r},i%3?0x544137u:0x41332fu});
    }
    if(!detail)return;
    if(d<1900*k)for(int i=0;i<64;i++){
        auto seed=v.seed+331*i;
        float angle=sample(seed+1)*6.2831853f;
        auto p=raised(mul({std::cos(angle),0,std::sin(angle)},radius*(.89f+2.f*sample(seed))));
        p.y+=.25f+.15f*k;
        auto u=Point{std::sin(angle),0,-std::cos(angle)};
        auto length=k*(.3f+sample(seed+3)*1.12f);
        auto a=camera(s,shift(p,u,-length)),b=camera(s,shift(p,u,length));
        auto c=camera(s,shift(p,{u.z,.57f,-u.x},.86f*length));
        auto e=camera(s,shift(p,{-u.z,.08f,u.x},.68f*length));
        s.faces.push_back({{a,b,c},i%3?0x423c3au:0x827164u});
        s.faces.push_back({{a,b,e},i%4?0x2c2423u:0x656664u});
    }
    if(!s.blasts||t>65)return;
    float hot=sat(1.3f-t/39),wind=sat((65-t)*.09f);
    auto flow=unit({.24f,1,.13f});
    for(unsigned j=0;j<6&&hot>0;++j){
        float a=j*2.4f;
        auto src=raised(mul({std::cos(a),0,std::sin(a)},(.24f+sample(v.seed+j+5)*.59f)*radius));
        torch(s,src,flow,{1,0,0},{0,0,1},k*(1.85f+2.4f*sat(1-t/4)),t*20,hot,v.seed+j*31,9);
    }
    for(unsigned i=0;i<48;i++){
        float clock=t*.148f+i*.618f;
        auto dt=clock-std::floor(clock);
        if(dt>t*.148f)continue;
        float r=k*(3.1f+dt*12.f);
        auto dir=Point{.15f+dt*.2f,1,.1f};
        auto p=shift(at,dir,k*(2+dt*57));
        p.x+=std::sin(clock*8+i)*r*.55f;
        puff(s,p,dir,r,1.47f*r,i%3?0x302822:0x555050,193*(1-dt)*wind);
    }
    if(t<2.1f)for(int j=0;j<26;++j){
        unsigned seed=v.seed+19*j;
        float angle=j*2.4f;
        auto dir=Point{std::cos(angle),sample(seed)*1.4f,std::sin(angle)};
        auto p=shift(at,dir,k*(.5f+7*std::sqrt(t))*(.43f+sample(seed+1)));
        float r=k*(1.8f+3.6f*std::sqrt(t));
        puff(s,p,dir,r,r*1.4f,t<.25f?0xffe576:t<.8f?0xff731c:0x6c493a,233*(1-t/2.1f));
    }
}
static void shower(vc::Scene& s,const Scatter& a,size_t limit){
    float t=age(a.born);
    if(t>38||t<.01f)return;
    float k=std::sqrt(a.size);
    float dist=range(s,a.hit.start);
    if(dist>4200*k)return;
    int count=a.heavy?122:54;
    if(t>2.7f||dist>1600*k)count/=2;
    if(t>6||dist>2800*k)count/=2;
    if(t>15)count/=2;
    for(int i=0;i<count&&s.faces.size()<limit;i++){
        unsigned key=a.seed+137*i;
        float speed=(a.heavy?89:62)*(.19f+sample(key))*k;
        float phi=i*2.399963f,vy=2*sample(key+1)-.81f;
        float drag=.23f+.9f*sample(key+2);
        auto vel=shift(mul(a.hit.velocity,.73f+.21f*sample(key+3)),{std::cos(phi),vy,std::sin(phi)},speed);
        float decay=std::exp(-drag*t);
        auto p=shift(a.hit.start,vel,(1-decay)/drag);
        p.y-=4.905f*t*t;
        if(p.y<.1f)continue;
        auto axis=unit(shift(mul(vel,decay),sky,-9.81f*t));
        float size=k*(.14f+.61f*sample(key+9));
        float hot=sat(1.2f-t/(.45f+sample(key+6)*2.2f));
        chip(s,p,size,sample(key+4)*6+t*(3+sample(key+5)*12),.19f+sample(key+7)*.85f,i%3?0:hot);
        if(hot>0&&i%3==0){
            ember(s,p,axis,size*6,hot);
            if(i%9==0){
                puff(s,p,axis,size*1.36f,size*2.4f,0xff7916,228*hot);
                puff(s,shift(p,axis,-4*size),axis,size*1.7f,size*4.5f,0x40332c,162*hot);
            }
        }
    }
}
static void draw(vc::Scene& s){
    const size_t limit=s.faces.size()+3500;
    for(auto& v:losses)if(v.id){
        float d=range(s,v.body.start);
        bool detail=s.faces.size()<limit;
        if(v.ground)crater(s,v,detail);
        if(detail&&s.blasts&&(!v.ground||age(v.crash)<4))plume(s,v,d);
        for(unsigned i=0;i<Count;++i)debris(s,v,i,detail);
    }
    if(s.blasts)for(unsigned j=1;j<=std::size(sprays)&&s.faces.size()<limit;++j){
        auto& v=sprays[(sprayIndex+std::size(sprays)-j)%std::size(sprays)];
        if(v.size)shower(s,v,limit);
    }
}
} // namespace fragments::breakup

