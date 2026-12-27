// Loopback only. Synthetic time for deterministic expiry and interpolation checks.
// Include the implementation to instantiate independent sessions in one test.
#include "../formation_net.cpp"
#include <cassert>
#include <iostream>
#include <memory>
#include <set>
using namespace formation;
constexpr auto local="127.0.0.1";
constexpr auto name="Eagle123";
unsigned port;
struct Pilot {
    Session s;
    Pose p;
    Peer seen[32]{};
    bool fly=true,run=true;
    unsigned n=0;
    void start(unsigned i,const char* code=name){
        fly=run=true;
        assert(s.start(i==0,local,port,code));
        p.x=100*i;p.y=1000+i;p.z=-1234;p.map=3;p.gear=0;p.flaps=.7f;
        p.yaw=3.13f;p.roll=-3.1f;p.pitch=-.5f;p.brake=.4f;p.throttle=.3f;
        p.aileron=-.9f;p.elevator=.5f;p.rudder=-.5f;
        p.model=i%6;p.stores=(i*137)%4096;
    }
    void tick(Time t){if(run)n=s.step(fly?&p:nullptr,seen,31,t);}
    const Peer& peer(unsigned index){
        for(unsigned i=0;i<n;++i)if(seen[i].slot==index)return seen[i];
        std::cerr<<"missing peer "<<index<<" on "<<s.number()<<" count "<<n<<" "<<s.text()<<std::endl;
        std::abort();
    }
};
unsigned freePort(){
    WSADATA out{};assert(!WSAStartup(MAKEWORD(2,2),&out));
    auto fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);assert(fd!=INVALID_SOCKET);
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    assert(!bind(fd,(const sockaddr*)&a,sizeof a));
    int length=sizeof a;assert(!getsockname(fd,(sockaddr*)&a,&length));
    unsigned n=ntohs(a.sin_port);closesocket(fd);WSACleanup();return n;
}
void basic(){
    port=freePort();
    assert(!formation::open(true,local,0,name));
    assert(!formation::open(true,local,65536,name));
    assert(!formation::open(true,local,port,"BAD"));
    assert(!formation::open(true,local,port,"20!6"));
    assert(!formation::open(true,local,port,"12345678901234567"));
    assert(!formation::open(false,"localhost",port,name));
    assert(!formation::open(false,"0.0.0.0",port,name));
    assert(formation::open(true,local,port,name));
    assert(formation::localSlot()==0);
    Pilot p;assert(!p.s.start(true,local,port,name));
    p.start(1,"eagle123");
    Pose home=p.p;home.x=5000;
    Peer other[31]{};
    for(int k=0;k<35;++k){
        p.tick(millis());formation::exchange(&home,other,31);Sleep(4);
    }
    assert(p.n==1&&p.peer(0).pose.x==5000&&p.s.number()==1);
    assert(formation::exchange(&home,other,31)==1&&other[0].pose.x==100);
    assert(formation::exchange(&home,nullptr,31)==0);
    assert(formation::exchange(&home,other,0)==0);
    std::cout<<"Two-pilot live clock API: "<<formation::status()<<"; "<<p.s.text()<<"\n";
    formation::close();formation::close();assert(formation::localSlot()==32);
    p.s.stop();
}
void data(){
    assert(newer(1,0xffffffffu)&&!newer(0xffffffffu,1)&&!newer(4,4));
    Pose p{};p.map=42;p.x=2;p.y=100;p.z=-14;p.gear=.2f;p.yaw=3.1f;p.roll=-3.12f;p.stores=4095;
    Pose q=p;q.yaw=-3.1f;q.roll=3.12f;q.x=22;q.gear=1;q.stores=1;
    Track a;a.update(2,p,10);a.update(2,q,60);
    auto halfway=a.sample(85);assert(std::abs(halfway.x-12)<.001f&&std::abs(halfway.gear-.6f)<.001f);
    assert(std::abs(halfway.yaw)>3.14f&&std::abs(halfway.roll)>3.14f&&halfway.stores==1);
    assert(a.sample(110).x==22);a.update(3,p,111);assert(a.sample(112).x==2);
    q.x=1500;a.update(3,q,113);assert(a.sample(114).x==1500);
    q.model=1;q.x=1520;a.update(3,q,114);assert(a.sample(115).x==1520);
    q.map=2;q.x=1540;a.update(3,q,115);assert(a.sample(116).x==1540);
    assert(valid(p));
    q=p;q.x=std::numeric_limits<float>::infinity();assert(!valid(q));
    q=p;q.aileron=std::numeric_limits<float>::quiet_NaN();assert(!valid(q));
    q=p;q.model=6;assert(!valid(q));q=p;q.stores=4096;assert(!valid(q));
    q=p;q.map=0;assert(!valid(q));q=p;q.gear=2;assert(!valid(q));
    Header h;h.kind=Update;h.ticket=34;h.map=p.map;h.seq=78;
    p.tick=0xdeadbeef;
    Writer w(h);w.pose(p);assert(w.n==116);
    for(unsigned n=0;n<200;n++){
        Header u;Reader r{w.bytes.data()};assert(r.header(u,n)==(n==116));
    }
    Reader r{w.bytes.data()};Header parsed;assert(r.header(parsed,w.n));Pose after;
    assert(r.pose(after)&&after.y==p.y&&after.map==p.map&&after.roll==p.roll&&after.tick==p.tick);
    h.kind=Roster;h.slot=1;h.epoch=3;h.id=4;h.total=32;h.first=16;h.mask=65535;
    Writer full(h);for(int i=0;i<16;i++){full.u32(50+i);full.pose(p);}
    assert(full.n==full.bytes.size()&&full.n==1200);
    for(unsigned n=0;n<1250;n++){
        Header u;Reader rr{full.bytes.data()};assert(rr.header(u,n)==(n==1200));
    }
    std::cout<<"Wire length, value bounds, sequence wrap, shortest arcs, teleport, model and identity checks passed\n";
}
void relay(){
    port=freePort();
    auto pilots=std::make_unique<Pilot[]>(34);auto& host=pilots[0];
    unsigned count=3;
    Time now=1000;
    auto tick=[&](int frames){
        while(frames--){
            for(unsigned i=1;i<count;++i)pilots[i].tick(now);
            host.tick(now);now+=10;Sleep(1);
        }
    };
    host.start(0);pilots[1].start(1);pilots[2].start(2,"Wrong123");tick(40);
    assert(host.n==1&&pilots[1].n==1&&pilots[2].n==0&&pilots[2].s.number()==32);
    pilots[2].start(2);tick(30);assert(host.n==2&&pilots[1].n==2&&pilots[2].n==2);
    pilots[1].p.x+=40;
    tick(1);assert(host.peer(1).pose.x==100);
    tick(2);assert(host.peer(1).pose.x>100&&host.peer(1).pose.x<140);
    tick(10);assert(pilots[2].peer(1).pose.x==140);
    pilots[1].p.x=100;
    pilots[1].p.map=7;tick(20);assert(host.n==1&&pilots[1].n==0&&pilots[2].n==1);
    pilots[1].p.map=3;tick(20);assert(host.n==2&&pilots[2].n==2);
    pilots[1].fly=false;tick(20);assert(host.n==1&&pilots[1].n==0&&pilots[2].n==1);
    pilots[1].fly=true;host.fly=false;tick(20);assert(host.n==0&&pilots[1].n==0&&pilots[2].n==0);
    host.fly=true;tick(20);assert(host.n==2&&pilots[1].n==2&&pilots[2].n==2);
    pilots[1].p.throttle=99;tick(20);assert(host.n==1&&pilots[1].n==0&&pilots[2].n==1);
    pilots[1].p.throttle=.3f;
    std::cout<<"Relay interpolation, room isolation, map and menu changes, invalid-pose hiding passed\n";
    count=33;
    for(unsigned i=3;i<count;++i)pilots[i].start(i);
    tick(65);
    auto verify=[&](){
        for(unsigned i=0;i<32;++i){
            auto& self=pilots[i];assert(self.s.number()==i);
            assert(self.n==31);
            std::set<unsigned> ids;
            for(unsigned j=0;j<32;++j)if(j!=i){
                auto& other=self.peer(j);
                assert(other.id!=0&&ids.insert(other.id).second);
                assert(other.pose.x==pilots[j].p.x&&other.pose.model==pilots[j].p.model&&
                       other.pose.stores==pilots[j].p.stores&&other.pose.rudder==pilots[j].p.rudder);
                if(j!=0)assert(other.id==host.peer(j).id);
            }
        }
    };
    verify();
    assert(pilots[32].n==0&&pilots[32].s.number()==32);
    assert(std::strstr(pilots[32].s.text(),"full"));
    std::cout<<"32 sockets: all 992 peer views match. 33rd pilot correctly rejected. "<<host.s.text()<<"\n";
    auto& p=pilots[19];
    uint32_t id=host.peer(19).id;
    p.run=false;p.s.stop();tick(40);
    assert(pilots[32].s.number()==19&&pilots[32].n==31&&host.n==31);
    assert(host.peer(19).id!=id&&host.peer(19).pose.x==3200&&pilots[8].peer(19).pose.x==3200);
    pilots[32].s.stop();count=32;tick(20);assert(host.n==30);
    p.start(19);tick(50);verify();
    id=host.peer(19).id;p.run=false;
    tick(100);assert(host.n==30&&pilots[2].n==30);
    tick(330);assert(host.n==30);
    p.run=true;tick(60);
    assert(host.peer(19).id!=id);verify();
    std::cout<<"Graceful leave, slot generation, 800 ms stale hide, 4 s timeout and rejoin passed\n";
    host.s.stop();tick(12);
    for(int i=1;i<32;++i)assert(pilots[i].s.number()==32&&pilots[i].n==0);
    host.start(0);tick(75);verify();
    std::cout<<"Host restart and 31 client reconnects passed\n";
}
void duel(){
    port=freePort();setDuel(true);assert(formation::open(true,local,port,name));
    Pilot guest,second,formationPilot;
    guest.s.configure(true);guest.start(1);guest.p.model=0;guest.p.tick=128;
    second.s.configure(true);
    formationPilot.start(2);formationPilot.p.model=0;
    Pose p=guest.p;p.x+=150;p.tick=730;
    Payload a,b,in;
    for(unsigned i=0;i<24;++i){
        a.word[i]=i*0x1020304u;b.word[i]=~a.word[i];
    }
    Header h;h.kind=Update;h.ticket=2;h.seq=35;h.map=p.map;h.duel=true;
    Writer packet(h);packet.pose(p);packet.payload(a);assert(packet.n==212);
    for(unsigned n=0;n<260;++n){
        Header hd;Reader check{packet.bytes.data()};
        assert(!check.header(hd,n,false));
        Reader test{packet.bytes.data()};
        assert(test.header(hd,n,true)==(n==212));
    }
    assert(packet.bytes[120]==1&&packet.bytes[121]==2&&packet.bytes[122]==3&&packet.bytes[123]==4);
    Time now=10000;
    bool active=true,extra=false;
    auto run=[&](int frames){
        while(frames--){
            formationPilot.tick(now);
            guest.s.send(b);guest.tick(now);
            if(extra)second.tick(now);
            sendDuel(a);
            // Pump without requesting geometry, as in the game's idle path.
            session.step(active?&p:nullptr,nullptr,0,now);
            now+=10;Sleep(1);
        }
    };
    auto check=[&]{
        assert(readDuel(in)&&std::memcmp(&in,&b,sizeof b)==0);
        assert(guest.s.read(in)&&std::memcmp(&in,&a,sizeof a)==0);
        assert(guest.n==1&&guest.seen[0].slot==0&&guest.seen[0].pose.tick==p.tick);
        assert(guest.s.number()==1&&formationPilot.s.number()==32);
    };
    run(25);check();second.start(2);second.p.model=0;extra=true;run(15);check();
    assert(std::strstr(second.s.text(),"full")&&!second.s.read(in));
    extra=false;second.s.stop();
    a.word[23]^=0x81828384;b.word[15]=1;run(8);check();
    active=false;run(10);assert(!readDuel(in)&&!guest.s.read(in)&&in.word[1]==0);
    active=true;run(15);check();
    guest.fly=false;run(10);assert(!readDuel(in)&&!guest.s.read(in));
    guest.fly=true;guest.p.model=4;run(10);assert(!readDuel(in)&&!guest.s.read(in));
    guest.p.model=0;guest.p.map++;run(10);assert(!readDuel(in)&&!guest.s.read(in));
    --guest.p.map;run(10);check();
    guest.run=false;run(90);assert(!readDuel(in));
    guest.run=true;run(12);check();
    guest.s.stop();guest.run=false;run(8);assert(!readDuel(in));
    formation::close();assert(!readDuel(in));setDuel(false);
    std::cout<<"Duel only: two Mustangs, payload endian and repeat updates, third seat blocked, "
             <<"menus, model, map, timeout and slot release passed\n";
}
void smooth(bool duelMode,FILE* csv){
    // 256 Hz source clock, flight poses every 9 ticks, 120 m/s, 1 in 13
    // updates lost, repeats and deterministic 3..24 ms delivery delays.
    // Compare against 7.5's receipt-triggered 50 ms linear animation.
    Track track;
    Pose p;p.map=1;
    float from=0,to=0;
    Time at=0;
    auto old=[&](Time t){return from+(to-from)*std::min(1.f,float(t-at)/50.f);};
    double oldSq=0,newSq=0,lag=0;
    float oldX=0,newX=0;
    unsigned samples=0,delivered=0,repeats=0;
    const Time rate=duelMode?25:50;
    Time send=0;
    for(Time t=0;t<16000;++t){
        const Time n=send/rate;
        if(t==send+3+(17*n+7)%22){
            if(n%13!=7){
                uint32_t tick=unsigned(send*256/1000/9)*9;
                p.tick=0xfffffa00u+tick;
                p.x=tick*120.f/256.f;
                if(track.end.tick==p.tick)++repeats;
                track.update(5,p,t,double(t),duelMode);
                from=old(t);to=p.x;at=t;
                ++delivered;
            }
            send+=rate;
        }
        if(t%10)continue;
        auto cur=track.sample(t);
        float v=old(t);
        if(t>800){
            oldSq+=std::pow((v-oldX)-1.2,2);
            newSq+=std::pow((cur.x-newX)-1.2,2);
            lag+=double(t)-cur.x/.12;
            ++samples;
        }
        if(csv)std::fprintf(csv,"%s,%llu,%.5f,%.5f,%.5f\n",duelMode?"duel":"formation",
                            static_cast<unsigned long long>(t),t*.12,v,cur.x);
        oldX=v;newX=cur.x;
    }
    std::cout<<(duelMode?"Duel":"Formation")<<" synthetic step RMSE metres/10 ms. 7.5 "
             <<std::sqrt(oldSq/samples)<<", timed "<<std::sqrt(newSq/samples)
             <<", mean lag ms "<<lag/samples<<", packets "<<delivered
             <<", repeated poses "<<repeats<<"\n";
    assert(newSq<oldSq*.4&&lag/samples<100&&(!duelMode||repeats));
    Pose paused=track.end;track.update(5,paused,16050);
    assert(track.sample(16300).x==paused.x);
    p.tick=23;p.x=-1000;track.update(5,p,16310);assert(track.sample(16310).x==p.x);
    p.tick+=2;p.x+=340;track.update(5,p,16320);
    assert(track.sample(16400).x<=p.x+40.01f);
}
int main(int argc,char** argv){
    std::cout<<std::unitbuf;basic();data();relay();duel();
    FILE* csv=argc>1?std::fopen(argv[1],"w"):nullptr;
    if(csv)std::fprintf(csv,"mode,ms,true_x,old_x,new_x\n");
    smooth(false,csv);smooth(true,csv);if(csv)std::fclose(csv);
}

