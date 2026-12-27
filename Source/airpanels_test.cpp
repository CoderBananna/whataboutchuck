// Offline check of original wing outlines. Run beside the English DOS files.
// Flight Deck, GPL-2.0-or-later.
#include "CatalogMesh.h"
#include "world.h"
#include "traffic.h"
#include "fleet.h"
#include <cassert>
#include <iostream>

int main(){
    constexpr unsigned models[]={
        0x8ffc,0x6bbe,0x61c0,0x801e,0x5ab2,0x8770,0xa552,0x4e80,0x4ed0,
        0x5a62,0x76ec,0x785a,0x7e3e,0x7ede,0x7f7e,0xaed6,0x8fac,0xa502
    };
    const uint8_t a[]={2,3,4,5},b[]={4,3,2,5},c[]={3,4,5,2},other[]={2,4,3,5};
    using traffic::panels::sameLoop;
    assert(sameLoop(a,b,4)&&sameLoop(a,c,4)&&!sameLoop(a,other,4));
    auto image=catalogue::MeshArchive().records();
    constexpr unsigned ds=0x3bd60;
    traffic::load();
    unsigned levels=0,pairs=0;
    for(auto& plane:traffic::planes){
        if(plane.texture<10||plane.texture>27)continue;
        const auto md=ds+models[plane.texture-10];
        auto page=catalogue::word(image,md+38)*16;
        if(!page)page=ds;
        for(int lod=0;lod<3;lod++){
            const auto& lv=plane.levels[lod];
            if(lv.vertices.empty()){assert(lod==2&&plane.texture==undercarriage::Sentinel);continue;}
            ++levels;
            auto at=catalogue::word(image,md+20+lod*2);
            assert(image.at(page+at)==lv.faces&&image.at(page+at+1)==lv.vertices.size());
            // Put the table in a bounded segment just as it appears in flight.
            std::vector<uint8_t> d(65536);
            std::copy_n(image.data()+page,std::min(d.size(),image.size()-page),d.data());
            traffic::panels::Selection selected;
            assert(selected.select(d.data(),at+14,plane.texture,lod,lv,nullptr,0));
            if(plane.texture==14&&lod>0)assert(!selected.omit[2]);
            std::vector<unsigned> offset;
            unsigned count=0;
            for(unsigned i=0,pos=at+14;i<lv.faces;i++){
                auto* r=d.data()+pos;
                if(!(r[0]&7))for(unsigned j=0;j<i;++j){
                    auto* s=d.data()+offset[j];
                    if((s[0]&7)||s[6]!=r[6]||!sameLoop(r+7,s+7,r[6]))continue;
                    ++count;++pairs;
                    assert(selected.omit[i]||selected.omit[j]);
                    // The medium Me 110 has whole panels plus their split pieces.
                    if(!(plane.texture==undercarriage::Bf110&&lod==1&&(r[0]==8||s[0]==8)))
                        assert(selected.omit[i]!=selected.omit[j]);
                    break;
                }
                offset.push_back(pos);
                pos+=7+((r[0]&7)?0:r[6]);
            }
            if(plane.texture==undercarriage::Thunderbolt){
                constexpr unsigned expected[]={1,5,6};
                assert(count==expected[lod]);
                if(lod==2){
                    uint16_t hidden=uint16_t(offset[39]);
                    traffic::panels::Selection test;
                    assert(test.select(d.data(),at+14,plane.texture,lod,lv,&hidden,1));
                    assert(test.omit[39]&&!test.omit[40]);
                    assert(!selected.omit[39]&&selected.omit[40]);
                    assert(!selected.omit[41]&&selected.omit[42]);
                }
            }
        }
    }
    assert(levels==53&&pairs==269);
    for(int id:{51,90,86,15,4,21})for(float side:{-1.f,1.f}){
        std::vector<vc::Face> parts;
        fleet::detail::Aircraft wing(parts,id);
        wing.wing(side);
        auto count=[&](float span,float chord){
            auto p=wing.skin(side,span,chord);
            unsigned found=0;
            for(auto& f:parts)for(auto& v:f.points)
                if(std::abs(v.x-p.x)+std::abs(v.y-p.y)+std::abs(v.z-p.z)<.0001f)++found;
            return found;
        };
        const float stop=wing.aileronEnd;
        assert(count(stop,1)>0&&count(.956f,1)>0&&count(stop,.87f)>0);
        assert(!count(.891f,1));
        auto fixed=parts.size();
        for(float roll:{-1.f,0.f,1.f}){
            parts.resize(fixed);
            wing.movingWing(side,{roll,0,0,0,.5f,0,0});
            assert(count(stop,wing.joint)>=3&&count(stop,1)>=(roll==0?2u:1u));
        }
    }
    std::cout<<levels<<" detail meshes, "<<pairs<<" polygon pairs and 12 cockpit wings passed.\n";
}
