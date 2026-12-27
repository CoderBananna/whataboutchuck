// Material assignments for the original scenery descriptors. GPL-2.0-or-later.
#pragma once
#include "scene3.h"
#include <algorithm>
#include <cmath>
namespace scenery {
inline bool enabled=true;
// 42 and 43 are the unpainted terrain and bridge. Keep Deck first (flight.fx.h).
enum Finish {Deck=44,Concrete,Cladding,Door,Roof,Wall,Tile,Metal,Glass,Signal,
    Crop,Stone,Tree,River,Road,Runway,Apron,City,Brick,Wheel,Grille,Canvas,Cab,TruckGlass,Tailgate,Gable,Grass,End};
struct Plane {
    vc::Point lo,hi;
    Plane(const vc::Face& f,const std::vector<vc::Point>& v,const uint8_t* ids){
        lo=hi=v[*ids];
        for(size_t i=1;i<f.points.size();++i){
            auto a=v[ids[i]];
            lo.x=std::min(lo.x,a.x);lo.y=std::min(lo.y,a.y);lo.z=std::min(lo.z,a.z);
            hi.x=std::max(hi.x,a.x);hi.y=std::max(hi.y,a.y);hi.z=std::max(hi.z,a.z);
        }
    }
    // Local planes follow the instance's yaw. World-plane tiles continue through
    // neighbouring placements, including across the pieces cut in terrainlayers.
    void map(vc::Face& f,const std::vector<vc::Point>& v,const uint8_t* ids,
             int mat,float repeat=1,float rows=1,float metres=0) const {
        f.texture=mat;
        float dx=hi.x-lo.x,dy=hi.y-lo.y,dz=hi.z-lo.z;
        for(size_t i=0;i<f.points.size();++i){
            auto a=v[ids[i]];auto& p=f.points[i];
            float x=(a.x-lo.x)/std::max(dx,.001f),z=(a.z-lo.z)/std::max(dz,.001f);
            float u=dx>=dz?x:z,t=dy?(hi.y-a.y)/dy:(dx>=dz?z:x);
            if(metres){u=p.x/metres;t=p.z/metres;}
            if(mat==Deck||mat==Road||mat==Runway){u=x;t=a.z/(mat==Runway?85.f:48.f);}
            p.u=u*320*repeat;p.v=t*200*rows;
        }
    }
};
inline void paint(vc::Face& f,unsigned model,int level,int n,int colour,
                  const std::vector<vc::Point>& v,const uint8_t* ids){
    if(!enabled)return;
    Plane plane(f,v,ids);
    int mat=0;float repeat=1,rows=1,metres=0;
    bool flat=plane.hi.y==plane.lo.y;
    unsigned tone=0xffffff;
    switch(model){
    case 0x4f20: // bridge ramps, piers, main span
        if(n==2||n==6||n==9)mat=Deck;
        else {mat=Concrete;repeat=4;tone=colour?0xffffff:0x989ea6;}
        break;
    case 0x4f70: // industrial buildings
        mat=flat?Roof:colour==6?Tile:colour==4?Brick:Wall;
        if(colour==8||colour==0)tone=0xbfc5cb;
        if(mat==Wall){repeat=2;rows=2;}
        break;
    case 0x740e:
        mat=n<2?Door:colour==15?Cladding:Roof;
        if(n>=2)repeat=6;
        if(!colour)tone=0xdbdfe0;
        break;
    case 0x9fbc:
        mat=flat?Roof:level&&(colour==3||colour==11||colour==1)?Glass:
            (plane.hi.y-plane.lo.y>180?Cladding:Metal);
        rows=mat==Cladding?5:1;
        if(colour==8||colour==1||colour==0)tone=0xb2baca;
        break;
    case 0xa14e:case 0xa328:
        if(n>=2){
            mat=(n-2)%6<2?Tile:(f.points.size()==5?Gable:Wall);
            if(!colour||colour==22)tone=0xb5bbc3;
            break;
        }
        [[fallthrough]];
    case 0x9974:case 0x9a0e:
        mat=Crop;metres=116;tone=f.rgb;break;
    case 0x9aaa:
        if(n==18){mat=Apron;metres=32;tone=0xb1b285;}
        else if(n<18){mat=Metal;tone=colour==0?0x767c68:colour==8?0x98a583:0xd4d4b1;}
        else if(n>=23&&n<=26){
            // Map one axial stripe pattern continuously around the four
            // facets. The two rings of the body are not horizontal in PNT.
            static constexpr int side[]={1,2,3,0,0,0,3,2,1};
            f.texture=Signal;
            f.rgb=colour==8?0xaeb8bc:colour==7?0xe2e5ea:0xffffff;
            for(size_t i=0;i<f.points.size();i++){
                unsigned id=ids[i];
                if(id<51||id>59)continue;
                int s=side[id-51];
                if(n==26&&s==0)s=4;
                f.points[i].u=(s-(n-23))*320.f;
                f.points[i].v=id<56?0.f:200.f;
            }
            return;
        }else {mat=Metal;tone=colour==12?0xff6145:colour==8?0x9d3930:0xda4029;}
        break;
    case 0x8e22:case 0x8ef6:mat=Stone;metres=310;tone=f.rgb;break;
    case 0x745e:case 0xa00c:
        mat=Tree;repeat=model==0x745e?std::max(1.f,std::round(std::max(plane.hi.x-plane.lo.x,
            plane.hi.z-plane.lo.z)/170.f)):1;
        tone=colour==93?0x959b89:colour==89?0xffffff:0xcdd5ba;break;
    case 0x50f0:mat=City;metres=180;tone=n?0xa69e91:0xd1dab2;break;
    case 0x97dc:mat=Apron;metres=50;break;
    case 0x985c:mat=River;metres=170;break;
    case 0x98e8:mat=Road;break;
    case 0x9e6c:mat=Runway;break;
    default:return; // weather, line-only objects and unknown geometry
    }
    plane.map(f,v,ids,mat,repeat,rows,metres);
    f.rgb=tone;
}
inline void truck(vc::Face& f,bool detailed,unsigned index,
                  const std::vector<vc::Point>& v,const uint8_t* ids){
    if(!enabled||f.points.size()<3)return;
    static constexpr int high[]={Wheel,Wheel,Wheel,Wheel,Wheel,Wheel,Cab,Cab,Cab,TruckGlass,
        TruckGlass,Cab,Grille,Cab,TruckGlass,Cab,Tailgate,Canvas,Canvas,Canvas,Canvas,Canvas,Canvas,Cab};
    static constexpr int low[]={Cab,Cab,TruckGlass,TruckGlass,TruckGlass,Cab,Tailgate,
        Canvas,Canvas,Grille,Cab,Cab,Canvas,Canvas,Canvas};
    if(index>=(detailed?sizeof(high)/sizeof(*high):sizeof(low)/sizeof(*low)))return;
    int mat=detailed?high[index]:low[index];
    Plane(f,v,ids).map(f,v,ids,mat);
    f.rgb=mat==Cab&&index!=(detailed?15u:5u)?0xc9cdc7:0xffffff;
}
} // namespace scenery
