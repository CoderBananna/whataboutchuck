// CPU wake regression. GPL-2.0-or-later.
// Build from Source with -I. and run with the game folder as the first argument.
// Only the original 1A.LIB is needed. No game code or GPU is run.
#include <cstdint>
#include <cassert>
#include <fcntl.h>
#include <io.h>
#include <fstream>
#include <iostream>
#include <array>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <cstring>
#include <iomanip>
#include <string>
#include <cmath>
#include "world.h"
#include "visor.h"
#include "traffic.h"
#include "fleet.h"
using namespace std;
namespace fs=std::filesystem;
constexpr float scale=.3048f/256.f;
void put4(uint8_t* p,int32_t value){ memcpy(p,&value,4); }
// Optional developer replay with the original DS pages. This exercises
// the game object observer, draw-list builder and registration of remote
// tracks. The owner's private memory capture is never distributed.
#ifdef WAKES_CAPTURED
struct Fixture {
 vector<uint8_t> ram=vector<uint8_t>(655360); uint16_t regs[14]; uint32_t pal[256];uint8_t *d,*pool;
 int32_t pre[2];string name;
 Fixture(string path):name(path){
   ifstream input("v3/land/"+name+"/scene.bin",ios::binary),map("v3/land/"+name+"/map.bin",ios::binary);
   input.read((char*)pre,8);input.read((char*)regs,28);
   assert(input&&regs[2]<=0x9000);d=&ram[16*regs[2]];
   map.read((char*)ram.data()+0x40000,0x60000);
   input.read((char*)d,65536);assert(input&&world::u(d+0xe840)<=0x9000);pool=&ram[16*world::u(d+0xe840)];
   input.read((char*)pool,65536);input.read((char*)pal,1024);assert(input&&map);
   ifstream img("image.raw",ios::binary);assert(img);vector<uint8_t> image(655360);
 img.read((char*)image.data(),image.size());
 // The v3 map snapshot begins above the paged mesh library. Replay
 // each original resident mesh from its matching DOS image address.
 for(int i=0x35730;i<0x357b0;i+=2){
    const auto md=world::u(&image[i]);auto b=&image[0x3bd60+md];
    if(world::u(d+md+20)!=0xce34)continue;
    auto target=world::u(d+md+36)+16*world::u(d+md+38);
    auto source=world::u(b+36)+16*(world::u(b+38)-0x1000);
    auto count=world::u(d+md+42);
    assert(count==world::u(b+42)&&target+count<ram.size()&&source+count<image.size());
    memcpy(&ram[target],&image[source],count);
 }
   assert(regs[0]<=0x9000);uint8_t sig[]={0xe8,0xcd,0x3d,0xa1,0x0a,0xe9,0xeb,0x15};
   memcpy(&ram[16*regs[0]+0x498c],sig,8);
 }
};
#endif
namespace pilot { static int clockFrame; }
#include "impact.h"
#include "formation_draw.h"
#include "formation_wake.h"
void put2(uint8_t* p,uint16_t value){memcpy(p,&value,2);}
constexpr unsigned descriptors[]={0x8ffc,0x6bbe,0x61c0,0x801e,0x5ab2,0x8770,0xa552,0x4e80,0x4ed0,0x5a62,0x76ec,0x785a,0x7e3e,0x7ede,0x7f7e,0xaed6,0x8fac,0xa502};
int main(int argc,char** argv){
 if(argc>1)fs::current_path(argv[1]);
 if(!fs::is_regular_file("1a.lib")){cerr<<"Supply the folder containing 1A.LIB"<<endl;return 2;}
 traffic::load();
#ifdef WAKES_CAPTURED
 assert(world::load());
 Fixture test("f4");
 auto d=test.d;
 traffic::AirPage pages{test.ram.data(),d};
#else
 // Build a fresh descriptor stub for each mesh using only vertex and
 // face counts from the local library. No memory capture is required.
 vector<uint8_t> data(65536);auto d=data.data();
 for(auto& plane:traffic::planes){
   if(plane.texture<10||plane.texture>27)continue;
   unsigned k=plane.texture-10,md=descriptors[k],base=0x100+32*k;
   put2(d+md+34,base);strcpy((char*)d+base,plane.name);
   d[md+12]=k>=6&&k<=8;
   for(int level=0;level<3;level++){
     auto& lv=plane.levels[level];if(lv.vertices.empty())continue;
     auto m=base+16+level*2;put2(d+md+20+2*level,m);
     d[m]=lv.faces;d[m+1]=lv.vertices.size();
   }
 }
 traffic::AirPage pages{d,d};
#endif
 vc::Scene scene;
 scene.valid=true;scene.height=762;
 auto check=[](const auto& faces,unsigned minimum){
   unsigned mat[3]={},materialFaces=0;bool track[65]{};
   for(auto& f:faces)if(f.texture>=39&&f.texture<=41){
     ++mat[f.texture-39];++materialFaces;
     for(auto& p:f.points)assert(isfinite(p.x)&&isfinite(p.y)&&isfinite(p.z));
     if(f.texture==40&&f.wakeSource<=64)track[f.wakeSource]=true;
   }
   assert(mat[0]&&mat[1]&&mat[2]);
   if(minimum){unsigned n=0;for(int j=1;j<65;++j)n+=track[j];assert(n>=minimum);}
   return materialFaces;
 };
 auto sample=[&](int k,int step,int slot,bool bank=true,bool pilot=false,bool parked=false){
   auto md=descriptors[k],id=(md<<16)|unsigned(0x200+slot);
   auto page=pages.data(md); assert(page);
   auto plane=traffic::identify(page,md);assert(plane&&plane->texture==10+k);
   uint8_t q[82]{};q[2]=!pilot;put2(q,md);put2(q+22,bank?510:0);
   put4(d+0xf0d2,4*step);put2(d+0xf06e,bank?1800:256);
   put4(q+14,lroundf((parked?200.f:150.f+(k==10?.75f:2.5f)*step)/scale));
   put4(q+10,lroundf(762.f/scale));put4(q+6,lroundf((slot*4.f)/scale));
   fragments::wakeSample(page,q,id,pilot,d);
   return id;
 };
 auto ports=[](const auto& faces,unsigned source){
   unsigned count=0;
   for(const auto& f:faces)if(f.texture==37&&f.wakeSource==source&&f.wakeFront==255&&
      (f.rgb==0x514a47||f.rgb==0x282734||f.rgb==0x3a3534||f.rgb==0xd3c7aa)){
      assert(f.points.size()==4&&f.alpha>0&&f.alpha<255);
      for(auto p:f.points)assert(isfinite(p.x)&&isfinite(p.y)&&isfinite(p.z));
      ++count;
   }
   return count;
 };
 auto burners=[](const auto& faces,unsigned source){
   return std::count_if(faces.begin(),faces.end(),[&](const auto& f){
     return f.wakeSource==source&&f.rgb==0xae83ff;
   });
 };
 constexpr unsigned banks[]={2,2,1,1,2,1,8,8,8,1,2,2,4,1,2,1,2,2};
 int n=0;
 cout<<unitbuf;
 for(int k=0;k<18;k++){
   fragments::clearWakes();unsigned id=0;
   for(int i=0;i<24;i++){++fragments::state.clock;id=sample(k,i,0);}
   auto& w=fragments::wakes[1];assert(w.id==id&&w.slot==k&&w.back(0).strength>.8f);
   cout<<w.model->name;
   for(int level=0;level<3;level++){
     auto& v=w.model->levels[level].vertices;
     if(v.empty())continue;
     scene.tracks={{id,0,1,w.back(0).centre,false,level}};scene.faces.resize(1);
     fragments::drawWakes(scene);
     cout<<" "<<level<<"="<<check(scene.faces,1);
     assert(ports(scene.faces,1)==banks[k]);
     const fleet::detail::Aircraft cabin(scene.faces,51);
     for(int side=0;side<2;side++){
        fragments::flow::Surface s(cabin,w,level,side);assert(s.valid);
        auto p=s.outlet(k,level);float span=0;
        for(auto x:v)span=max(span,s.sign*x.x*w.scale);
        assert(s.sign*p.x>=.85f*span&&s.sign*p.x<=1.02f*span);
        for(float t:{.30f,.52f,.68f,.85f}){
            auto a=s.on(t,0,0),b=s.on(t,1,0);
            if(a.z<=b.z)cout<<" BAD "<<t<<" "<<a.z<<"/"<<b.z;
            assert(a.z>b.z);
        }
     }
     ++n;
   }
   if(k<6){
     fragments::clearWakes();
     put2(d+0xf035,100);d[0xf0bc]=0;
     for(int i=0;i<24;i++){++fragments::state.clock;sample(k,i,0,true,true);}
     scene.seatVapour.clear(); fragments::drawWakes(scene);
     cout<<" cockpit="<<check(scene.seatVapour,0);
     assert(ports(scene.seatVapour,0)==banks[k]&&!burners(scene.seatVapour,0));
     d[0xf0bc]=1;sample(k,24,0,true,true);
     scene.seatVapour.clear();fragments::drawWakes(scene);
     assert(bool(burners(scene.seatVapour,0))==(k>=4));
     put2(d+0xf035,0);d[0xf0bc]=0;sample(k,25,0,true,true);
     scene.seatVapour.clear();fragments::drawWakes(scene);
     assert(!ports(scene.seatVapour,0)&&!burners(scene.seatVapour,0));
   }
   cout<<endl;
 }
 assert(n==53);cout<<n<<" available aircraft detail meshes passed"<<endl;
 // A stationary B-52 should still blow a broad, low wake behind
 // all eight nozzles, with no lift-induced wing vapour.
 fragments::clearWakes();scene.faces.resize(1);
 for(unsigned i=0;i<110;i++){
    ++fragments::state.clock;sample(8,i,0,false,false,true);
 }
 auto& bomber=fragments::wakes[1];
 scene.tracks={{bomber.id,0,1,bomber.back(0).centre,false,2}};
 fragments::drawWakes(scene);
 assert(bomber.count==110&&bomber.back(0).strength==0&&ports(scene.faces,1)==8);
 assert(std::any_of(scene.faces.begin(),scene.faces.end(),[](const vc::Face& f){
     return f.texture==37&&f.rgb==0x3a3534&&f.points[0].z<155;
 }));
 cout<<"Stationary B-52 exhaust transport passed"<<endl;
 // Verify the same simulation instant is idempotent, a discontinuity
 // starts a fresh trail and the distant pass keeps only the cores.
 fragments::clearWakes();
 for(int i=0;i<24;i++){++fragments::state.clock;sample(7,i,0);}
 auto& active=fragments::wakes[1];auto last=active.back(0);
 ++fragments::state.clock;sample(7,23,0);assert(active.count==24);
 scene.tracks={{active.id,0,1,last.centre,false,2}};scene.faces.resize(1);
 scene.north=-2000;fragments::drawWakes(scene);
 assert(scene.faces.size()>1);
 assert(ports(scene.faces,1)==banks[7]);
 for(unsigned i=1;i<scene.faces.size();i++)
    assert(scene.faces[i].texture==39||scene.faces[i].texture==37);
 scene.faces.resize(1);scene.north=-7000;fragments::drawWakes(scene);
 assert(scene.faces.size()==1);scene.north=0;
 ++fragments::state.clock;sample(7,85,0);
 assert(active.count==1&&active.back(0).strength==0);
 cout<<"Repeated tick, distance falloff and time jump passed"<<endl;
 fragments::clearWakes();scene.tracks.clear();scene.faces.resize(64);
 for(int i=0;i<24;i++){
   ++fragments::state.clock;
   for(unsigned k=0;k<64;k++){
     auto id=sample(k%18,i,k);
     if(i==23)scene.tracks.push_back({id,k,k+1,fragments::wakes[k+1].back(0).centre,false,1});
   }
 }
 fragments::drawWakes(scene);cout<<"64 simultaneous trails = "<<check(scene.faces,64)<<" faces"<<endl;
 fragments::clearWakes();scene.faces.resize(64);fragments::drawWakes(scene);assert(scene.faces.size()==64);
 for(int i=0;i<24;i++){++fragments::state.clock;sample(2,i,2,false);}
 assert(fragments::wakes[1].back(0).strength==0);cout<<"Level flight suppressed"<<endl;
 formation::Peer peers[32]{};
 for(unsigned i=0;i<24;i++){
   ++fragments::state.clock;scene.faces.resize(32);scene.tracks.clear();
   for(unsigned k=0;k<32;k++){
     auto& p=peers[k];p.slot=k;p.id=500+k;p.pose.model=k%6;p.pose.roll=.98f;
     p.pose.throttle=k<6?1.f:.89f;
     p.pose.y=762;p.pose.z=150+2.5f*i;p.pose.x=k*5;
     scene.tracks.push_back({formation::drawing::key(p),k,k+1,{p.pose.x,p.pose.y,p.pose.z},false,2});
   }
   formation::drawWakes(scene,d,peers,32,i*4);
 }
 cout<<"32 formation slots = "<<check(scene.faces,32)<<" faces"<<endl;
 for(unsigned k=0;k<32;k++){
    assert(ports(scene.faces,k+1)==banks[k%6]);
    assert(bool(burners(scene.faces,k+1))==(k==4||k==5));
 }
 cout<<"All 18 engine rigs, cold and dry power, reheat flag and remote throttle passed"<<endl;
 peers[0].id=5199;
 scene.tracks[0].id=formation::drawing::key(peers[0]);++fragments::state.clock;
 formation::drawWakes(scene,d,peers,1,96);
 assert(fragments::formationWakes[0].count==1);
 fragments::clearWakes();assert(fragments::formationWakes[0].id==0);
 cout<<"Peer replacement and full reset passed"<<endl;
#ifdef WAKES_CAPTURED
 cout<<"Captured page and draw-list integration"<<endl;
 const unsigned slot=0x6000;
 assert(world::u(d+0xc0)!=slot);
 put2(d+world::u(d+0xe820)+12,slot);
 auto q=test.pool+slot;
 memset(q,0,82);q[2]=1;put2(q+26,slot);q[28]=100;put2(q+22,510);
 d[0xf0fe]=1;
 put4(d+0xe822,0);put4(d+0xe826,lroundf(762.f/scale));put4(d+0xe82a,0);
 for(int i=0;i<9;++i)put2(d+0xe842+2*i,i==0||i==8?16384:i==4?14244:0);
 put4(q+10,lroundf(762.f/scale));put4(q+6,0);
 auto& out=traffic::output;
 unsigned meshes=0;
 for(int k=0;k<18;k++){
    fragments::clearWakes();auto md=descriptors[k];put2(q,md);
    for(int i=0;i<24;i++){
       ++pilot::clockFrame;
       put4(d+0xf0d2,4*i);put4(q+14,lroundf((150.f+(k==10?.75f:2.5f)*i)/scale));
       impact::observe(test.ram.data(),test.regs,test.pal);
    }
    cout<<fragments::wakes[1].model->name<<" ("<<fragments::wakes[1].count<<") ";
    for(int lv=0;lv<(k==10?2:3);lv++){
       d[0xf108]=lv;traffic::observe(test.ram.data(),test.regs,test.pal);
       auto target=std::find_if(out.tracks.begin(),out.tracks.end(),[&](const vc::Track& t){return t.id==((md<<16)|slot);});assert(out.valid&&target!=out.tracks.end());
       cout<<target->level<<"=";
       assert(target->level==lv);
       const unsigned source=target->first+1;
       if(lv==2&&(k==4||k==5))for(unsigned i=target->first;i<target->end;++i)
          assert(out.faces[i].alpha!=120||out.faces[i].points.size()!=3);
       impact::decorate();cout<<check(out.faces,1)<<" ";meshes++;
       assert(ports(out.faces,source)==banks[k]);
    }
    cout<<endl;
 }
 assert(meshes==53);
 fragments::clearWakes();
 cout<<"Live draw list with "<<meshes<<" detail levels passed"<<endl;
 for(unsigned i=0;i<24;i++){
    ++fragments::state.clock;out.tracks.clear();out.faces.clear();
    for(unsigned k=0;k<32;k++)peers[k].pose.z=150+2.5f*i;
    auto drawn=formation::draw(test.ram.data(),test.regs,test.pal,peers,32);
    assert(drawn==32&&out.tracks.size()==32);
    formation::drawWakes(out,d,peers,32,4*i);
 }
 for(auto& track:out.tracks){
    auto peer=std::find_if(std::begin(peers),std::end(peers),[&](const auto& p){
       return formation::drawing::key(p)==track.id;
    });
    assert(peer!=std::end(peers));
    assert(ports(out.faces,track.first+1)==banks[peer->pose.model]);
    assert(std::any_of(out.faces.begin(),out.faces.end(),[&](const vc::Face& f){return f.texture==40&&f.wakeSource==track.first+1;}));
 }
 cout<<"Formation draw pass with 32 registered aircraft passed"<<endl;
#endif
}
