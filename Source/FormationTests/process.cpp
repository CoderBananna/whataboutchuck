// Standalone pilot that links against the same API as the game.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "../formation_net.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <chrono>
int main(int argc,char** argv){
    using namespace formation;
    if(argc!=3)return 1;
    const auto pid=unsigned(std::atoi(argv[1])),port=unsigned(std::atoi(argv[2]));
    if(!formation::open(pid==0,"127.0.0.1",port,"Wing75")){
        std::fprintf(stderr,"Cannot start %u: %s\n",pid,formation::status());return 2;
    }
    std::puts("ready");std::fflush(stdout);
    Pose me;me.x=pid*100.f;me.map=3;me.model=pid%6;me.stores=pid*97;
    me.gear=1;me.aileron=.5f;me.elevator=pid<16?-.35f:.75f;
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    unsigned frames=0,maxPeers=0,matched=0,steps=0,assigned=32;
    float last=-1;double avg=0,peak=0;
    unsigned slots[32]{};
    bool ready=false;
    auto until=start+std::chrono::seconds(12);
    for(;Clock::now()<until;){
        auto now=Clock::now();
        float t=std::chrono::duration<float>(now-start).count();
        me.z=1000.f+160.f*t;me.roll=.4f*std::sin(t);
        Peer others[31]{};
        auto before=Clock::now();
        unsigned count=formation::exchange(&me,others,31);
        auto cost=std::chrono::duration<double,std::micro>(Clock::now()-before).count();
        avg+=cost;peak=cost>peak?cost:peak;++frames;maxPeers=count>maxPeers?count:maxPeers;
        if(count==31){
            if(!ready){
                ready=true;
                until=now+std::chrono::milliseconds(1800);
            }
            const unsigned self=formation::localSlot();
            if(self>=32||(matched&&assigned!=self))return 3;
            assigned=self; // The host may close first and clear localSlot() during teardown.
            unsigned seen=1u<<pid,occupied=1u<<self;
            for(auto& p:others){
                unsigned expected=unsigned(p.pose.x/100.f);
                if(expected>=32||p.slot>=32||!p.id||p.pose.model!=expected%6||p.pose.stores!=expected*97||
                    p.pose.map!=3||p.pose.gear!=1||p.pose.aileron!=.5f||
                    p.pose.elevator!=(expected<16?-.35f:.75f)||p.pose.z<1000.f)return 4;
                if(slots[expected]&&slots[expected]!=p.id)return 5;
                slots[expected]=p.id;
                seen|=1u<<expected;occupied|=1u<<p.slot;
                if(expected==(pid+1)%32){
                    if(p.pose.z<last)return 6;
                    if(p.pose.z>last)++steps;
                    last=p.pose.z;
                }
            }
            if(seen!=0xffffffffu||occupied!=0xffffffffu)return 7;
            ++matched;
        }
        Sleep(8);
    }
    std::printf("%u,%u,%u,%u,%u,%u,%.1f,%.1f\n",pid,assigned,frames,maxPeers,matched,steps,avg/frames,peak);
    formation::close();
    return matched>=40&&steps>=20?0:8;
}
