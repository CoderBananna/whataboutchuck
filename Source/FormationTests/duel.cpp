// Flight Deck duel rules. GPL-2.0-or-later.
// From Source: g++ -std=gnu++17 -O2 -fno-use-linker-plugin FormationTests/duel.cpp -o ../../fx76/duel.exe
// Standalone. No network, graphics driver, loaded game or emulator required.
#include "../duel_game.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error These tests require assertions.
#endif

namespace {
using namespace formation;
using namespace formation::combat;
constexpr float pi=3.14159265359f;
bool closeTo(float a,float b,float tolerance=.005f){return std::abs(a-b)<tolerance;}

struct Pair {
    Referee r;
    Pose a,b;
    Controls h{31},g{73};
    U peer=88;
    Pair(){a.map=b.map=15;a.y=b.y=200;}
    void step(U n=8){
        a.tick+=n;b.tick+=n;
        // The host applies only inputs received from the guest. The
        // guest then reads the complete authoritative state back.
        const auto guestWire=pack(g,nullptr);
        r.step(a,b,peer,h,controls(guestWire));
        if(!r.board.host)return;
        State echo;
        const auto hostWire=pack(h,&r.board);
        assert(accept(hostWire,g.sortie,echo));
        auto roundTrip=pack(h,&echo);
        assert(!std::memcmp(hostWire.word,roundTrip.word,sizeof hostWire.word));
        assert(echo.host==r.board.host&&echo.guest==r.board.guest);
    }
    void advance(U n,U interval=8){
        while(n){unsigned t=std::min(interval,n);step(t);n-=t;}
    }
    void launch(){
        step();assert(r.board.phase==CountIn&&r.board.remaining==768);
        advance(767);assert(r.board.phase==CountIn&&r.board.remaining==1);
        step(1);assert(r.board.phase==Fight&&!r.board.remaining);
    }
    void complete(){
        for(int i=0;i<300&&r.board.phase==Fight;i++)step();
        assert(r.board.phase==Result);
    }
};

void protocol(){
    State board{31,73,5,Fight};board.dx=-210.25f;board.dz=884.75f;
    board.hp[0]=56;board.hp[1]=71;board.bursts[0]=35;board.bursts[1]=400;
    board.hits[0]=29;board.hits[1]=44;
    Controls in{31,27,true,true};
    auto wire=pack(in,&board);auto decoded=controls(wire);State read;
    assert(decoded.sortie==31&&decoded.press==27&&decoded.fire&&decoded.hold);
    assert(accept(wire,73,read)&&read.host==31&&read.round==5);
    assert(read.dx==board.dx&&read.dz==board.dz&&read.hp[1]==71&&read.hits[1]==44);
    assert(read.ammo(0)==2190&&read.ammo(1)==0);
    assert(!accept(wire,72,read)&&!accept(pack(in,nullptr),73,read));
    for(auto field:{0,3,4,5,6,7,8,9,10,11,12,13,14,15}){
        auto bad=wire;
        bad.word[field]=(field==0||field==4)?0u:~0u;
        State unchanged{999};assert(!accept(bad,73,unchanged)&&unchanged.host==999);
    }
    // A supplied guest score has no route to the host's board.
    Pair p;p.launch();
    board.hp[0]=0;board.phase=Result;
    auto invented=pack(p.g,&board);p.a.tick+=8;
    p.r.step(p.a,p.b,p.peer,p.h,controls(invented));
    assert(p.r.board.hp[0]==100&&p.r.board.phase==Fight&&!p.r.board.bursts[1]);
    std::puts("PASS authority, payload echo, hold/fire/press, sortie and field validation");
}

void lineup(){
    Pair p;p.a.x=3400;p.a.z=-120;p.b.x=-820;p.b.z=4100;
    p.a.yaw=pi/2;p.a.y=23.9f;p.step();assert(p.r.board.phase==Runway);
    auto a=p.a,b=p.b;p.r.board.place(b,0);p.r.board.place(a,1);
    assert(b.x==p.b.x+78&&a.x==p.a.x-78);
    p.a.y=24.384f;p.b.y=24.38f;p.step();assert(p.r.board.phase==Runway);
    p.b.y=26;p.h.fire=p.g.fire=true;p.launch();
    assert(p.r.board.ammo(0)==2400&&p.r.board.ammo(1)==2400);
    a=p.a;b=p.b;p.r.board.place(b,0);p.r.board.place(a,1);
    assert(closeTo(b.x-p.a.x,-275)&&closeTo(b.z,p.a.z)&&b.y==26);
    assert(closeTo(a.x-p.b.x,275)&&closeTo(a.z,p.b.z)&&a.y==24.384f);
    auto dx=p.r.board.dx,dz=p.r.board.dz;
    p.a.yaw=.3f;p.b.yaw=2.f;p.step();
    assert(p.r.board.dx==dx&&p.r.board.dz==dz);
    std::puts("PASS two-airborne gate, countdown, fixed reciprocal placement under heading change");
}

void gunnery(){
    Pair p;p.launch();
    p.h.press++;p.step(0);assert(!p.r.flying());p.step(1);
    auto& s=p.r.board;
    assert(s.ammo(0)==2394&&s.ammo(1)==2400&&s.hp[1]==100);
    int count=0;float previous=-100;
    for(auto& b:p.r.pilot[0].belt)if(b.life){
        ++count;assert(b.position.x>previous);previous=b.position.x;
        assert(std::abs(previous)>7&&std::abs(previous)<10);
        assert(closeTo(b.position.y,199.2f)&&closeTo(b.position.z,3.35f));
        assert(closeTo(std::sqrt(b.speed.dot(b.speed)),820,.01f));
        auto crossing=b.position+b.speed*((300.f-b.position.z)/b.speed.z);
        assert(closeTo(crossing.x,0)&&closeTo(crossing.y,200));
    }
    assert(count==6);p.advance(64);assert(s.hp[1]==100&&s.hits[0]==0);
    p.advance(29);assert(s.hp[1]==94&&s.hits[0]==6&&!p.r.flying());
    assert(s.bursts[0]==1&&s.hp[0]==100);
    ++p.g.press;p.step(1);++p.g.press;p.step(1);
    assert(s.bursts[1]==1);
    p.advance(18);assert(s.bursts[1]==2);
    p.advance(400);assert(s.hp[0]==100&&s.hits[1]==0&&!p.r.flying());
    // Both aircraft move together. The flight timer spans unsigned wrap.
    Pair moving;moving.a.tick=~0u-401;moving.step();
    for(int i=0;i<96;i++){moving.a.z+=3;moving.b.z+=3;moving.step();}
    assert(moving.r.board.phase==Fight);
    ++moving.h.press;moving.a.z+=3;moving.b.z+=3;moving.step();
    auto& bullet=moving.r.pilot[0].belt[0];assert(bullet.life&&bullet.speed.z>915);
    for(int i=0;i<14;i++){moving.a.z+=3;moving.b.z+=3;moving.step();}
    assert(moving.r.board.hits[0]==6);
    // A swept segment crosses a wing even if both ends miss.
    assert(contact({15,-1,-20},{15,-1,20}));
    assert(!contact({24,-1,-20},{24,-1,20}));
    assert(contact({0,0,0},{0,0,0}));
    assert(!contact({0,8,0},{0,8,0}));
    std::puts("PASS six barrels, 300 m convergence, queued taps, 820 m/s, moving hits, misses and clock wrap");
}

void match(){
    Pair p;p.launch();p.h.fire=true;p.complete();
    auto& s=p.r.board;
    assert(s.hp[1]==0&&s.hp[0]==100&&s.hits[0]>=100&&s.remaining>0);
    auto fired=s.bursts[0];++p.g.press;p.advance(512);
    assert(s.phase==Result&&s.bursts[0]==fired&&!s.ready);
    p.h.fire=false;++p.h.press;p.step();assert(s.ready==1);
    p.step();assert(s.phase==Result);
    ++p.g.press;p.step();assert(s.phase==Runway&&s.round==2&&s.attacker()==1);
    assert(s.hp[0]==100&&s.hp[1]==100&&!s.hits[0]&&!s.hits[1]&&!s.ready);
    assert(!p.r.flying()&&s.ammo(0)==2400&&s.ammo(1)==2400);
    p.launch();assert(closeTo(s.dz,-275));p.g.fire=true;p.complete();
    assert(!s.hp[0]&&s.hp[1]==100&&s.hits[1]>=100);
    ++p.g.sortie;p.step();assert(s.phase==CountIn&&s.round==1&&s.hp[0]==100&&!s.bursts[1]);
    Pair simultaneous;simultaneous.b.yaw=pi;simultaneous.launch();
    simultaneous.h.fire=simultaneous.g.fire=true;simultaneous.complete();
    assert(!simultaneous.r.board.hp[0]&&!simultaneous.r.board.hp[1]);
    Pair dry;dry.launch();dry.a.yaw=pi/2;dry.b.yaw=-pi/2;dry.h.fire=dry.g.fire=true;
    dry.advance(400*19,19);
    assert(!dry.r.board.ammo(0)&&!dry.r.board.ammo(1)&&dry.r.flying());
    assert(dry.r.board.phase==Fight);
    dry.advance(360);assert(dry.r.board.phase==Result&&!dry.r.flying());
    assert(dry.r.board.hp[0]==100&&dry.r.board.hp[1]==100);
    std::puts("PASS host and guest wins, handshake, rematch reversal, new sortie, mutual kill, ammo-expiry draw");
}

void isolation(){
    for(int mode=0;mode<7;mode++){
        Pair p;
        if(mode==0)p.a.model=1;
        if(mode==1)p.b.model=4;
        if(mode==2)p.b.map++;
        if(mode==3)p.a.map=p.b.map=0;
        if(mode==4)p.peer=0;
        if(mode==5)p.h.sortie=0;
        if(mode==6)p.g.sortie=0;
        p.h.fire=p.g.fire=true;p.advance(1100);
        assert(!p.r.anchored&&!p.r.flying()&&p.r.board.phase==Runway);
    }
    Pair p;p.launch();++p.h.press;p.step();assert(p.r.flying());
    p.g.hold=true;p.advance(200);assert(!p.r.flying()&&p.r.board.hp[1]==100);
    p.g.hold=false;p.step();p.advance(64);assert(p.r.board.bursts[0]==1);
    ++p.h.press;p.step();p.step(65);assert(!p.r.flying());
    ++p.h.press;p.step();p.b.x+=300;p.step();assert(!p.r.anchored&&!p.r.flying());
    ++p.peer;p.step();assert(!p.r.board.bursts[0]&&p.r.board.phase==CountIn);
    Pair second;assert(second.r.board.phase==Runway&&!second.r.anchored);
    std::puts("PASS model, map, identity, pause, time jump, teleport and new pair isolation");
}

void cadence(){
    for(U dt:{1u,4u,8u,16u,19u,32u,64u}){
        Pair p;p.launch();p.a.yaw=pi/2;p.h.fire=true;p.advance(2560,dt);
        std::printf("10s continuous fire, interval %u ticks, volleys %u\n",dt,p.r.board.bursts[0]);
        // First squeeze reaches the referee after dt. Further volleys
        // land on the 19-tick schedule, even for coarse update intervals.
        assert(p.r.board.bursts[0]==1+(2560-dt)/19);
    }
}
}
int main(){protocol();lineup();gunnery();match();isolation();cadence();}

