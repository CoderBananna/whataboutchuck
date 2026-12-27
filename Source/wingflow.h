// The upper wing as seen from the pilot's seat and from outside.
// Included by wingwake.h inside fragments. GPL-2.0-or-later.
namespace flow {
constexpr int cabinId[]={51,90,86,15,4,21};
struct Edge {unsigned inner,outer,back,root;};
// Vertex indices in the original PNT meshes, from the inboard leading
// edge around the outer panel to the inboard trailing corner. The two
// corners need not have the same span station on a rounded wing.
constexpr Edge edges[18][3]={
    {{5,7,6,4},{35,36,37,34},{72,69,70,67}},
    {{3,6,7,2},{0,4,1,38},{0,6,3,2}},
    {{3,6,7,2},{37,39,41,40},{34,33,30,35}},
    {{3,6,7,2},{11,10,13,12},{16,15,18,17}},
    {{2,6,7,3},{24,22,21,23},{32,30,29,31}},
    {{1,4,4,0},{23,26,26,22},{28,27,26,29}},
    // Remaining aircraft follow traffic::planes texture slots 16..27.
    {{3,7,6,2},{34,40,36,35},{138,78,74,137}}, // B-17
    {{4,7,6,5},{11,16,12,10},{51,56,52,50}},   // B-29
    {{1,7,6,0},{25,28,27,26},{44,48,47,45}},   // B-52
    {{5,7,6,9},{34,39,37,48},{36,42,40,69}},   // F-105
    {{6,11,10,7},{11,21,20,13},{}},            // L-5 has two levels
    {{2,7,6,3},{5,4,2,6},{39,31,35,9}},        // Me 109
    {{1,6,7,4},{2,1,0,3},{50,51,52,47}},       // Me 110
    {{4,6,7,5},{6,7,10,11},{9,10,13,14}},      // Me 163
    {{2,6,7,8},{55,54,52,53},{82,5,4,3}},      // Me 262
    {{3,6,7,2},{36,42,40,43},{18,17,14,19}},   // MiG-17
    {{5,6,7,8},{12,46,44,40},{21,62,60,56}},   // P-47
    {{3,6,7,4},{38,43,40,39},{43,42,39,38}}   // Yak-9
};
constexpr Edge folded[]={{},{18,19,20,21},{26,27,28,29}};
static Point mix(Point a,Point b,float k){return shift(a,shift(b,a,-1),k);}
struct Surface {
    const fleet::detail::Aircraft& cabin;
    const std::vector<Point>& vertices;
    bool seat,valid=false;
    float sign,span=0,scale;
    Edge inner{},outer{};
    Surface(const fleet::detail::Aircraft& plane,const Wake& w,int lod,int side)
        :cabin(plane),vertices(w.model->levels[lod].vertices),seat(w.seated),
         sign(side?1.f:-1.f),scale(w.scale){
        if(seat){span=cabin.dims.span;valid=true;return;}
        inner=edges[w.slot][lod];
        // The medium Fishbed has a slightly shorter left wing.
        if(w.slot==5&&lod==1&&!side){inner={8,11,11,6};scaleX=-1;}
        outer=w.slot==4&&lod?folded[lod]:inner;
        for(auto e:{inner,outer})if(std::max({e.inner,e.outer,e.back,e.root})>=vertices.size())return;
        span=std::min(at(outer.outer).x,at(outer.back).x);
        valid=span>1&&span<140;
    }
    float scaleX=1;
    Point at(unsigned i)const{
        auto p=vertices[i];return {scaleX*p.x*scale,p.y*scale,p.z*scale};
    }
    // Rounded caps have an aft diagonal beyond the aileron. The
    // widest vertex alone can be on the leading edge. On the Phantom
    // and Fishbed use the actual outer trailing corner from this LOD.
    Point outlet(int slot,int lod)const{
        float lift=.004f*span;
        if(seat)return cabin.skin(sign,.993f,1,lift);
        static constexpr unsigned cap[4][3]={
            {7,36,71},{6,2,4},{6,42,31},{6,14,19}
        };
        // Aft corner of the outermost cap, distinct from the end
        // of the aileron on the rounded and chamfered wing tips.
        static constexpr unsigned aft[12][3]={
            {6,37,75},{6,13,53},{6,27,47},{6,37,40},
            {10,20,0},{6,1,34},{7,0,52},{7,9,12},
            {7,52,4},{7,40,15},{7,44,60},{7,41,40}
        };
        auto p=at(outer.back);
        if(slot>=6&&aft[slot-6][lod]<vertices.size())p=at(aft[slot-6][lod]);
        if(slot<4&&cap[slot][lod]<vertices.size())p=mix(p,at(cap[slot][lod]),.55f);
        return {sign*p.x,p.y+lift,p.z};
    }
    Point on(float t,float chord,float height)const{
        if(seat)return cabin.skin(sign,t,chord,height);
        float x=span*t;
        const auto& edge=x>at(inner.outer).x?outer:inner;
        auto section=[&](Point a,Point b){
            float dx=b.x-a.x;
            return mix(a,b,dx>.001f?std::clamp((x-a.x)/dx,0.f,1.f):0.f);
        };
        auto p=mix(section(at(edge.inner),at(edge.outer)),section(at(edge.root),at(edge.back)),chord);
        return {sign*x,p.y+height,p.z};
    }
};
static Point rotate(const Wake::Sample& q,Point p){
    return shift(shift(shift({},q.right,p.x),q.up,p.y),q.forward,p.z);
}
// Reconstruct each historical tip from its own attitude. Store the same
// pose history through camera and detail changes, never a mixture of the
// cockpit's metre-scale tips and the much larger external aircraft.
struct Space {
    const vc::Scene& scene;
    const Wake::Sample& current;
    bool seat;
    Point project(Point relative)const{
        if(seat)return {dotWing(relative,current.right),dotWing(relative,current.up),dotWing(relative,current.forward)};
        return camera(scene,shift(current.centre,relative,1));
    }
    Point local(Point p)const{return seat?p:project(rotate(current,p));}
};
struct Knot {Point p;float width,alpha,phase;uint8_t follow;};
static void ribbon(std::vector<vc::Face>& target,const Knot* path,unsigned n,uint16_t source,unsigned colour,int material=39){
    Point previous{},left{},right{};
    for(unsigned j=0;j<n;j++){
        auto& k=path[j];
        // Looking nearly along the swept panel, adjacent knots may
        // project to less than one pixel. Use a tangent averaged over
        // the local stream width rather than twisting the strip between
        // nearly coincident centres. The centreline itself stays in 3D.
        unsigned a=j,b=j;
        auto ray=unit(k.p);
        float range=.0001f+std::sqrt(square(k.p));
        float window=std::min(.14f,k.width*1.8f/range);
        while(a&&j-a<9&&square(shift(unit(path[a].p),ray,-1))<window*window)--a;
        while(b+1<n&&b-j<9&&square(shift(unit(path[b].p),ray,-1))<window*window)++b;
        Point v=unit(shift(unit(path[a].p),unit(path[b].p),-1));
        Point axis=perpendicular(k.p,v);
        if(dotWing(previous,axis)<0)axis=shift({},axis,-1);
        if(square(axis)<.3f)axis=previous;
        if(j){
            auto travel=shift(ray,unit(path[j-1].p),-1);
            float arc=std::sqrt(square(travel))*range;
            float turn=std::sqrt(square(shift(axis,previous,-1)))*k.width;
            if(turn>arc*.63f)axis=unit(mix(previous,axis,arc*.63f/turn));
        }
        previous=axis;
        auto point=[&](float u){
            auto p=shift(k.p,axis,u*k.width);p.u=320*u;p.v=200*k.phase;return p;
        };
        auto l=point(-1),r=point(1);
        if(j){
            int alpha=int((path[j-1].alpha+k.alpha)*.5f);
            if(alpha>1){
                vc::Face f{{left,right,r,l},colour,material,std::min(alpha,254)};
                if(source&&path[j-1].follow){
                    f.wakeSource=source;f.wakeFront=path[j-1].follow;f.wakeBack=k.follow;
                }
                target.push_back(std::move(f));
            }
        }
        left=l;right=r;
    }
}
// Short-lived condensation in the low-pressure region. All samples
// stay on a narrow span station as air passes from front to back. No
// point in this patch is used as a knot in the trailing vortex.
static void upper(std::vector<vc::Face>& out,const Space& space,const Surface& wing,
                  int slot,float strength,float phase,uint16_t source){
    if(strength<=.035f)return;
    constexpr float station[]={.62f,.60f,.56f,.57f,.53f,.44f,
        .70f,.70f,.66f,.58f,.62f,.62f,.66f,.62f,.70f,.68f,.62f,.62f};
    const float at=station[slot];
    constexpr int across=10,along=6;
    auto channel=[](float a){return unsigned(127.5f+127.5f*a);};
    unsigned time=(channel(std::cos(phase))<<16)|(channel(std::sin(phase))<<8);
    // The animated noise phases and the height of the veil use the
    // flight clock, shared between both eyes and all presentation frames.
    Point prev[along+1]{};
    for(int i=0;i<=across;i++){
        float u=float(i)/across,t=.275f+.595f*u;
        Point last{},corner{};
        for(int j=0;j<=along;j++){
            float v=float(j)/along;
            float fold=std::cos(phase-6.28f*v+5.4f*u);
            float h=wing.span*(.008f+(.036f+.009f*fold)*std::sin(v*3.141593f)*strength);
            Point p=space.local(wing.on(t,.01f+.728f*v,h));
            p.u=320*(2*u-1);p.v=200*v;
            if(i&&j){
                vc::Face f{{corner,prev[j],p,last},time,40,int(154*strength)};
                if(source){f.wakeSource=source;f.wakeFront=f.wakeBack=255;}
                out.push_back(std::move(f));
            }
            last=p;corner=prev[j];prev[j]=p;
        }
    }
    // A slender stream arches out of the cloud, breaks up and fades
    // over the aft part of the panel. Its scale follows the local chord.
    constexpr unsigned steps=18;
    Knot stream[steps+1];
    float chord=wing.on(at,0,0).z-wing.on(at,1,0).z;
    float arch=std::min(wing.span*.085f,chord*.165f);
    for(unsigned i=0;i<=steps;i++){
        float u=float(i)/steps;
        float arc=std::sin(3.141593f*u);
        float drift=phase-6.2831853f*u;
        float h=.009f*wing.span+arch*arc*(.56f+.44f*strength+.058f*std::sin(drift));
        float t=at+arc*.007f*std::cos(drift);
        float width=wing.span*(.012f+.045f*u+.012f*arc)*(.72f+.28f*strength);
        float alpha=std::min(1.f,u*6.f)*(1.f-u*u)*strength*(183.f+19.f*std::cos(drift));
        auto p=wing.on(t,.018f+.748f*u,h);
        stream[i]={space.local(p),width,alpha,2.4f*u+.25f*std::sin(phase),255};
    }
    ribbon(out,stream,steps+1,source,0xe4f4ff,41);
}
} // flow
