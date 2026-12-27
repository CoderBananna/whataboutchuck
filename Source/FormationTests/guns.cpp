// Flight Deck gun effects. Build with g++ -std=gnu++17 -O1 -I. FormationTests/guns.cpp
#include <cassert>
#include <iostream>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include <array>
#include <chrono>
#include "world.h"
#include "visor.h"
#include "traffic.h"
namespace pilot { static int clockFrame; }
#include "impact.h"
#include "duel_fx.h"
using namespace std;
void set16(uint8_t*p,unsigned k){p[0]=k;p[1]=k>>8;}
int main(){
    using fragments::guns::stations;
    using namespace nativeair::detail;
    constexpr int guns[]={6,2,6,1,1,2,2,2,4,1,0,2,2,2,4,1,8,1};
    for(int i=0;i<18;i++){
        int bank=i==4?2:i==5?1:0;
        for(bool seat:{true,false}){
            if(seat&&i>5)continue;
            V dir{0,0,i>=6&&i<=8?-1.f:1.f};
            auto r=stations(i,.3048f,seat,bank,dir,true);
            assert(guns[i]==r.count);
            for(int j=0;j<r.count;++j){
                auto& port=r.ports[j];
                assert(isfinite(port.muzzle.x)&&isfinite(port.muzzle.y)&&isfinite(port.muzzle.z));
                if(port.eject)assert(port.exit.y<port.muzzle.y);
                if(i==4||i==9||i==17)assert(!port.eject);
                if(i==3||i==15)assert(port.muzzle.x>0&&port.bore==37);
                if(i==9)assert(port.muzzle.x<0);
                if(i>=6&&i<=8)assert(port.direction.z<0);
            }
            if(i==1){
                auto outer=stations(i,.3048f,seat,1,dir,true);
                auto hood=stations(i,.3048f,seat,2,dir,true);
                assert(outer.ports[1].muzzle.x>r.ports[1].muzzle.x);
                assert(hood.ports[1].muzzle.x<r.ports[1].muzzle.x);
            }
            if(i==3||i==15){
                auto small=stations(i,.3048f,seat,1,dir,true);
                assert(small.count==2&&small.ports[1].muzzle.x<0&&small.ports[0].muzzle.x<0);
            }
        }
    }
    cout<<"17 armed aircraft, L-5 suppression, six cockpit layouts, bank selection, M61 case suppression passed."<<endl;
    vector<uint8_t> d(65536),obj(65536);
    unsigned src=512,h=32,w=0x11e2,md=0x8ffc;
    set16(&obj[src],md);set16(&obj[src+26],src);set16(&obj[h],0x4fc0);
    set16(&d[w+16],0x4fc0);set16(&d[0xed1e],w);set16(&d[0xc0],src);set16(&d[0xf0d2],100);
    d[0xe46c]=1;
    rack::observeBullet(d.data(),obj.data(),h,w,src,0xb479);
    rack::observeBullet(d.data(),obj.data(),h,w,src,0xb479);
    rack::observeBullet(d.data(),obj.data(),h,0x1466,src,0xb479);
    assert(rack::gunSerial==1);
    auto& a=fragments::wakes[0];
    a.pilot=a.seated=true;a.slot=0;a.scale=.3048f;a.id=src|(md<<16);
    a.head=1;a.count=2;
    a.knots[0]={96,{0,1000,-2},{1,0,0},{0,1,0},{0,0,1}};
    a.knots[1]={100,{0,1000,0},{1,0,0},{0,1,0},{0,0,1}};
    fragments::collectGuns(100,true);
    assert(fragments::guns::head==1);
    vc::Scene scene;
    fragments::guns::draw(scene);
    auto& faces=scene.seatVapour;
    assert(count_if(faces.begin(),faces.end(),[](const auto& f){return f.texture==42;})==6);
    size_t count=faces.size();
    faces.clear();fragments::collectGuns(100,false);fragments::guns::draw(scene);
    assert(faces.size()==count);
    auto shot=fragments::guns::history[0].volley; V axis{0,0,1};
    assert(gunfx::burn::gas(shot,{},axis,.025f,1,0,0).z>128*.025f);
    assert(gunfx::burn::gas(shot,{},axis,.15f,1,0,0).z<128*.15f);
    assert(gunfx::burn::casePosition(shot,{},.6f,1,0).y<-1);
    faces.clear();fragments::collectGuns(108,false);fragments::guns::draw(scene);
    assert(any_of(faces.begin(),faces.end(),[](const auto& f){return f.rgb==0xffdc80;}));
    faces.clear();fragments::collectGuns(430,false);fragments::guns::draw(scene);assert(faces.empty());
    set16(&d[0xc0],1024);set16(&obj[src+24],0x1734);set16(&d[0x1734],md);set16(&d[0x1734+14],w);
    rack::observeBullet(d.data(),obj.data(),h,w,src,0xb479);
    assert(rack::gunSerial==2);a.seated=a.pilot=false;
    fragments::collectGuns(100,true);
    scene.height=1000;scene.north=-45;fragments::guns::draw(scene);
    assert(count_if(scene.faces.begin(),scene.faces.end(),[](const auto& f){return f.texture==42;})==6);
    cout<<"Player and AI observer fixtures, unlimited ammunition, repeated and missile suppression, gas travel, brass fall and expiry passed."<<endl;
}
