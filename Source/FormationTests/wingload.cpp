// Loopback load for a live Flight Deck TEST47 host. Each wingman has its own
// socket, clocked through the game's transport without launching 31 renderers.
#include "../formation_net.cpp"
#include <algorithm>
#include <cstdlib>
#include <memory>
using namespace formation;

constexpr auto loopback="127.0.0.1";
constexpr auto code="TEST47";
constexpr uint32_t landscape=4066114527u;
constexpr unsigned count=31;
Pose offset(const Pose& origin,unsigned index,float t){
    // Stagger the angles as well as the ranges, keeping all four rows visible.
    constexpr float above[]={69,145,90,196};
    const unsigned row=index/8;
    const float col=float(index%8)-(row==3?3.f:3.5f);
    const float a=.64f*t+1.62f*index;
    Pose p;
    p.model=4;p.map=landscape;p.stores=255;p.throttle=.6f;
    p.x=origin.x+68.f*col;
    p.y=origin.y+above[row]+4.f*std::sin(a);
    p.z=origin.z+450.f+row*(650.f/3.f);
    p.roll=.21f*std::sin(a);p.aileron=.15f*std::cos(a);
    return p;
}
int main(int argc,char** argv){
    if(argc!=3){
        std::fprintf(stderr,"Usage: wingload.exe port seconds\n");return 2;
    }
    const auto port=unsigned(std::atoi(argv[1])),seconds=unsigned(std::atoi(argv[2]));
    if(!port||port>65535||!seconds||seconds>86400)return 2;
    auto clients=std::make_unique<Session[]>(count);
    for(unsigned i=0;i<count;++i){
        if(!clients[i].start(false,loopback,port,code)){
            std::fprintf(stderr,"Pilot %u: %s\n",i,clients[i].text());return 2;
        }
    }
    Pose origin;origin.x=14542.3125f;origin.y=7.9248f;origin.z=6029.55f;
    origin.map=landscape;origin.model=4;origin.stores=255;
    unsigned ticks=0,peak=0,joined=0,all=0,full=0,bad=0;
    unsigned assigned[31]{};
    uint32_t identities[32]{};
    const auto start=millis();
    bool closed=false;
    std::printf("TEST47 port %u, 31 F-4 clients ready\n",port);std::fflush(stdout);
    while(millis()-start<1000ull*seconds){
        const auto now=millis();
        const float t=(now-start)*.001f;
        unsigned seen=0,rosters=0,connected=0;
        uint32_t occupied=1;
        Pose base=origin;
        for(unsigned i=0;i<count;++i){
            Pose p=offset(base,i,t);
            Peer peers[31]{};
            auto& s=clients[i];
            unsigned n=s.step(&p,peers,count,now),slot=s.number();
            if(slot>=32)continue;
            if((assigned[i]&&assigned[i]!=slot)||(occupied&(1u<<slot)))++bad;
            occupied|=1u<<slot;assigned[i]=slot;++connected;
            uint32_t roster=1u<<slot;
            for(unsigned j=0;j<n;++j){
                const auto& peer=peers[j];
                auto k=peer.slot;
                if(k>=32||!peer.id||(roster&(1u<<k))||
                   (identities[k]&&identities[k]!=peer.id)){++bad;continue;}
                if(!identities[k]){
                    for(auto id:identities)if(id==peer.id)++bad;
                    identities[k]=peer.id;
                }
                roster|=1u<<k;
                if(k==0){
                    if(!seen)origin=peer.pose;
                    ++seen;
                }
            }
            if(roster==0xffffffffu)++rosters;
        }
        ++ticks;
        if(seen==count)++all;
        if(rosters==count)++full;
        if(!connected&&joined){closed=true;break;}
        if(connected>joined||seen>peak){
            std::printf("t=%.2f connected=%u observing_host=%u completed_rosters=%u\n",
                        t,connected,seen,rosters);std::fflush(stdout);
        }
        joined=std::max(joined,connected);peak=std::max(peak,seen);
        Sleep(10);
    }
    std::printf("elapsed_ms=%llu ticks=%u peak_joined=%u peak_observing_host=%u "
                "all_observing_ticks=%u all_rosters_complete_ticks=%u identity_errors=%u "
                "last_host=(%.3f,%.3f,%.3f) stop=%s\n",
                static_cast<unsigned long long>(millis()-start),ticks,joined,peak,all,full,
                bad,origin.x,origin.y,origin.z,closed?"host_closed_or_timed_out":"time_limit");
    return all&&!bad?0:1;
}
