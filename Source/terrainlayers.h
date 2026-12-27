// Coplanar DOS map artwork. Included inside world. GPL-2.0-or-later.
#pragma once
namespace groundpaint {
// The original draws these surfaces in painting order. A depth buffer
// cannot choose between two triangles lying in exactly the same plane.
// Resolve that once, in map metres, independently of the eye and camera.
static int priority(unsigned model){
    switch(model){
    case 0xa14e: case 0xa328: return 1; // gardens by the houses
    case 0x9974: case 0x9a0e: return 2; // keep farm fields continuous
    case 0x50f0: return 3;              // city blocks
    case 0x98e8: return 4;              // road
    case 0x985c: return 5;              // river under the raised bridge
    case 0x97dc: return 6;              // aircraft parking
    case 0x9aaa: return 7;              // SAM launcher pads
    case 0x9e6c: return 8;              // runway
    default: return 0;
    }
}
struct XY { double x,z; };
using Ring=std::vector<XY>;
static double cross(XY a,XY b,XY c){
    return (b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
}
static double twiceArea(const Ring& p){
    double area=0;
    for(size_t i=2;i<p.size();i++)area+=cross(p[0],p[i-1],p[i]);
    return area;
}
struct Patch {
    size_t index;
    int layer;
    float xmin,xmax,zmin,zmax;
    double area;
    Ring boundary;
    bool apart(const Patch& b)const{
        return xmin>=b.xmax||xmax<=b.xmin||zmin>=b.zmax||zmax<=b.zmin;
    }
};
using Plan=std::vector<Patch>;
static void add(Plan& plan,size_t index,unsigned model,const Face& f){
    const int layer=priority(model);
    const auto& v=f.points;
    if(!layer||v.size()<3)return;
    Patch p{index,layer,v[0].x,v[0].x,v[0].z,v[0].z,0,{}};
    p.boundary.reserve(v.size());
    for(auto a:v){
        if(a.y!=0)return;
        p.xmin=std::min(p.xmin,a.x);p.xmax=std::max(p.xmax,a.x);
        p.zmin=std::min(p.zmin,a.z);p.zmax=std::max(p.zmax,a.z);
        p.boundary.push_back({a.x,a.z});
    }
    p.area=twiceArea(p.boundary);
    if(std::abs(p.area)<.0001)return;
    if(p.area<0){
        std::reverse(p.boundary.begin(),p.boundary.end());p.area=-p.area;
    }
    // All ground fills in this release are convex. Keep unfamiliar shapes
    // on their ordinary 3D path rather than cutting into them.
    auto& b=p.boundary;
    for(size_t i=0;i<b.size();i++)
        if(cross(b[i],b[(i+1)%b.size()],b[(i+2)%b.size()])<0)return;
    plan.push_back(std::move(p));
}
// Conservative separating-axis test avoids dividing faces that touch
// only on an edge. Double precision keeps the same answer far from origin.
static bool separate(const Ring& a,const Ring& b){
    XY prev=a.back();
    for(XY next:a){
        bool any=false;
        for(XY p:b)if(cross(prev,next,p)>1e-7){any=true;break;}
        if(!any)return true;
        prev=next;
    }
    return false;
}
// Walk around a higher-priority convex fill. The outside portion of
// each half-plane survives. Only the inside continues to the next edge.
static void subtract(Ring& subject,const Ring& cover,std::vector<Ring>& out){
    XY a=cover.back();
    Ring inner,outer;
    for(XY b:cover){
        if(subject.size()<3)return;
        inner.clear();outer.clear();
        XY p=subject.back();
        double dp=cross(a,b,p);
        for(XY q:subject){
            const double dq=cross(a,b,q);
            if((dp<0&&dq>0)||(dp>0&&dq<0)){
                const double t=dp/(dp-dq);
                XY cut{p.x+t*(q.x-p.x),p.z+t*(q.z-p.z)};
                inner.push_back(cut);outer.push_back(cut);
            }
            if(dq>=0)inner.push_back(q);
            if(dq<=0)outer.push_back(q);
            p=q;dp=dq;
        }
        if(twiceArea(outer)>.0001)out.push_back(std::move(outer));
        subject.swap(inner);a=b;
    }
}
static void resolve(Plan& plan,std::vector<Face>& faces){
    // Prefer the larger continuous plot on ties. Geometry determines
    // the result even if the DOS linked lists change traversal order.
    std::stable_sort(plan.begin(),plan.end(),[](const Patch& a,const Patch& b){
        if(a.layer!=b.layer)return a.layer>b.layer;
        if(a.area!=b.area)return a.area>b.area;
        if(a.xmin!=b.xmin)return a.xmin<b.xmin;
        return a.zmin<b.zmin;
    });
    std::vector<Ring> pieces,next;
    for(size_t i=1;i<plan.size();i++){
        const auto& p=plan[i];
        bool changed=false;
        pieces.clear();
        for(size_t j=0;j<i;j++){
            const auto& top=plan[j];
            // Adjacent road segments and river bends overlap by design.
            // Identical paint receives the same shadows. Keep those joins
            // intact rather than introducing extra vertices and seams.
            if(p.apart(top))continue;
            auto& under=faces[p.index];auto& over=faces[top.index];
            // Only world-registered tiles can share a join without changing
            // their texture phase. Road markings and runways use local UVs.
            if(under.texture==over.texture&&under.rgb==over.rgb&&
               under.texture!=scenery::Road&&under.texture!=scenery::Runway)continue;
            if(!changed){
                if(separate(p.boundary,top.boundary)||separate(top.boundary,p.boundary))continue;
                changed=true;pieces.push_back(p.boundary);
            }
            next.clear();
            for(auto& region:pieces){
                if(separate(region,top.boundary)||separate(top.boundary,region))
                    next.push_back(std::move(region));
                else subtract(region,top.boundary,next);
            }
            pieces.swap(next);
            if(pieces.empty()||pieces.size()>256)break;
        }
        if(!changed||pieces.size()>256||faces.size()+pieces.size()>16385)continue;
        // Emit the first piece in place. Keep the original map colour
        // and shadow receiver material for each of its remaining pieces.
        const auto original=faces[p.index];
        // Recover the affine UV gradient of the source plane before removing
        // it. Choose the widest triangle to avoid unstable narrow slivers.
        auto a=original.points.front();
        double largest=0,ux=0,uz=0,vx=0,vz=0;
        for(size_t k=2;k<original.points.size();++k){
            auto b=original.points[k-1],c=original.points[k];
            double bx=b.x-a.x,bz=b.z-a.z,cx=c.x-a.x,cz=c.z-a.z;
            double det=bx*cz-cx*bz;
            if(std::abs(det)<=largest)continue;
            largest=std::abs(det);
            ux=((b.u-a.u)*cz-(c.u-a.u)*bz)/det;uz=(bx*(c.u-a.u)-cx*(b.u-a.u))/det;
            vx=((b.v-a.v)*cz-(c.v-a.v)*bz)/det;vz=(bx*(c.v-a.v)-cx*(b.v-a.v))/det;
        }
        faces[p.index].points.clear();
        for(size_t j=0;j<pieces.size();j++){
            if(j)faces.push_back({{},original.rgb,original.texture});
            Face& f=j?faces.back():faces[p.index];
            f.points.reserve(pieces[j].size());
            for(auto v:pieces[j]){
                double dx=v.x-a.x,dz=v.z-a.z;
                f.points.push_back({float(v.x),0,float(v.z),float(a.u+dx*ux+dz*uz),float(a.v+dx*vx+dz*vz)});
            }
        }
    }
    faces.erase(std::remove_if(faces.begin(),faces.end(),[](const Face& f){
        return f.points.empty();
    }),faces.end());
}
} // namespace groundpaint
