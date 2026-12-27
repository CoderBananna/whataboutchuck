// Flight Deck local network formation flight. GPL-2.0-or-later.
// For a trusted LAN. The room code travels in clear text. The transport
// relays snapshots only. All interpretation of duel data lives in the game.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include "formation_net.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace formation {
namespace {
using Time=uint64_t;
using Room=std::array<char,16>;
constexpr unsigned limit=32;
constexpr Time interval=50,duelInterval=25,timeout=4000,stale=800;
constexpr uint32_t protocol=0x46444602,duelProtocol=0x46444401; // FDF v2, FDD v1
constexpr unsigned headerBytes=48,poseBytes=68,entryBytes=4+poseBytes,payloadBytes=24*4;
// Two independent half-rosters per tick, ordered by slot. Each datagram
// fits in 1200 bytes even at capacity. A missing half never blocks the other.
using Buffer=std::array<uint8_t,headerBytes+16*entryBytes>;
static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
enum Kind:uint8_t { Update=1, Leave, Roster, Closed, Full };
struct Header {
    bool duel=false;
    uint8_t kind=0,slot=limit,first=0,total=0;
    Room room{};
    uint32_t ticket=0,epoch=0,id=0,seq=0,map=0,mask=0;
};
Time millis(){
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
uint32_t generation(){
    // Distinguish reconnects and recycled slots, not a credential.
    static uint32_t n=uint32_t(std::chrono::steady_clock::now().time_since_epoch().count())^
                      (GetCurrentProcessId()*2654435761u);
    if(!++n)++n;
    return n;
}
bool roomName(const char* text,Room& name){
    if(!text)return false;
    unsigned i=0;
    name={};
    for(;text[i];++i){
        char c=text[i];
        if(i>=name.size())return false;
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(!(c>='0'&&c<='9')&&!(c>='A'&&c<='Z'))return false;
        name[i]=c;
    }
    return i>=4;
}
bool valid(const Pose& p){
    if(!p.map||p.model>=6||p.stores>4095)return false;
    for(float f:{p.x,p.y,p.z})if(!(std::abs(f)<=2600000.f))return false;
    for(float f:{p.yaw,p.pitch,p.roll})if(!(std::abs(f)<=6.284f))return false;
    for(float f:{p.gear,p.flaps,p.brake,p.throttle,p.aileron,p.elevator,p.rudder})
        if(!(std::abs(f)<=1.f))return false;
    return true;
}
bool newer(uint32_t a,uint32_t b){return a!=b&&uint32_t(a-b)<0x80000000u;}
bool same(const sockaddr_in& a,const sockaddr_in& b){
    return a.sin_addr.s_addr==b.sin_addr.s_addr&&a.sin_port==b.sin_port;
}
unsigned entries(unsigned mask){
    unsigned n=0;
    while(mask){mask&=mask-1;++n;}
    return n;
}

// Explicit big-endian wire format. Validate the complete packet length
// against its type and bit mask before reading any variable portion.
struct Writer {
    Buffer bytes;
    unsigned n=0;
    void u32(uint32_t v){
        v=htonl(v);std::memcpy(bytes.data()+n,&v,4);n+=4;
    }
    explicit Writer(const Header& h){
        u32(h.duel?duelProtocol:protocol);
        bytes[n++]=h.kind;bytes[n++]=h.slot;bytes[n++]=h.first;bytes[n++]=h.total;
        std::memcpy(bytes.data()+n,h.room.data(),16);n+=16;
        u32(h.ticket);u32(h.epoch);u32(h.id);u32(h.seq);u32(h.map);u32(h.mask);
    }
    void pose(const Pose& p){
        for(float f:{p.x,p.y,p.z,p.yaw,p.pitch,p.roll,p.gear,p.flaps,p.brake,
                     p.throttle,p.aileron,p.elevator,p.rudder}){
            uint32_t bits;std::memcpy(&bits,&f,4);u32(bits);
        }
        u32(p.model);u32(p.stores);u32(p.map);u32(p.tick);
    }
    void payload(const Payload& v){for(auto word:v.word)u32(word);}
};
struct Reader {
    const uint8_t* p;
    uint32_t u32(){
        uint32_t v;std::memcpy(&v,p,4);p+=4;return ntohl(v);
    }
    bool header(Header& h,unsigned n,bool duel=false){
        if(n<headerBytes||u32()!=(duel?duelProtocol:protocol))return false;
        h.duel=duel;
        h.kind=*p++;h.slot=*p++;h.first=*p++;h.total=*p++;
        std::memcpy(h.room.data(),p,16);p+=16;
        h.ticket=u32();h.epoch=u32();h.id=u32();h.seq=u32();h.map=u32();h.mask=u32();
        if(!h.ticket||!h.seq||h.slot>limit||h.total>limit)return false;
        if(duel&&((h.slot!=limit&&h.slot!=1)||h.total>2||h.first||h.mask>1))return false;
        if(h.kind==Roster){
            if(!h.epoch||!h.id||!h.slot||h.slot>=limit||h.total<2||
               (h.first!=0&&h.first!=16)||h.mask>65535||(!h.map&&h.mask))return false;
            unsigned count=entries(h.mask);
            return count<h.total&&n==headerBytes+count*(entryBytes+(duel?payloadBytes:0));
        }
        if(h.mask||h.first||h.total)return false;
        if(h.kind==Update){
            if(h.slot==limit?(h.epoch||h.id):(!h.slot||!h.epoch||!h.id))return false;
            return n==headerBytes+(h.map?poseBytes+(duel?payloadBytes:0):0);
        }
        if(n!=headerBytes||h.map||!h.epoch)return false;
        if(h.kind==Full)return h.slot==limit&&!h.id;
        return (h.kind==Leave||h.kind==Closed)&&h.slot&&h.slot<limit&&h.id;
    }
    bool pose(Pose& v){
        for(float* f:{&v.x,&v.y,&v.z,&v.yaw,&v.pitch,&v.roll,&v.gear,&v.flaps,&v.brake,
                      &v.throttle,&v.aileron,&v.elevator,&v.rudder}){
            uint32_t bits=u32();std::memcpy(f,&bits,4);
        }
        v.model=u32();v.stores=u32();v.map=u32();v.tick=u32();
        return valid(v);
    }
    void payload(Payload& v){for(auto& word:v.word)word=u32();}
};

constexpr double tickMs=1000./256.;
struct Track {
    uint32_t id=0;
    Time at=0;
    Pose start{},end{};
    std::array<Pose,7> history{}; // newest previous sample first
    unsigned count=0;
    Time advanced=0;
    double anchor=0; // local presentation time corresponding to end.tick
    bool timed=false;
    Pose blend(const Pose& a,const Pose& b,float t)const{
        Pose v=end; // identity, inventory and raw sender tick always stay current
        for(auto m:{&Pose::x,&Pose::y,&Pose::z})v.*m=a.*m+t*(b.*m-a.*m);
        for(auto m:{&Pose::gear,&Pose::flaps,&Pose::brake,
                    &Pose::throttle,&Pose::aileron,&Pose::elevator,&Pose::rudder})
            v.*m=a.*m+std::min(t,1.f)*(b.*m-a.*m);
        constexpr float turn=6.28318530718f;
        for(auto m:{&Pose::yaw,&Pose::pitch,&Pose::roll}){
            float delta=std::remainder(b.*m-a.*m,turn);
            if(t>1)v.*m=std::remainder(b.*m+std::clamp((t-1)*delta,-.16f,.16f),turn);
            else v.*m=std::remainder(a.*m+t*delta,turn);
        }
        return v;
    }
    Pose sample(Time now,double play=-1)const{
        // Untimed fixtures and tools may supply a constant zero tick.
        if(!timed)return now-at>=interval?end:blend(start,end,float(now-at)/interval);
        if(!count||now-advanced>=220)return end;
        const double offset=(play<0?double(now):play)-anchor;
        if(offset>0){
            // Bridge a short gap only. Limit both duration and displacement
            // so a pause or a sudden manoeuvre cannot run away from the pilot.
            const Pose& prev=history[0];
            const float x=end.x-prev.x,y=end.y-prev.y,z=end.z-prev.z;
            const float d=std::sqrt(x*x+y*y+z*z);
            float extra=float(std::min(offset,48.)/((end.tick-prev.tick)*tickMs));
            if(d*extra>40.f)extra=40.f/d;
            // Ease a stopped sender back to its last actual position.
            if(now-advanced>110)extra*=float(220-(now-advanced))/110.f;
            return blend(prev,end,1.f+extra);
        }
        const Pose* newerPose=&end;
        for(unsigned i=0;i<count;++i){
            const Pose& older=history[i];
            double into=offset+(end.tick-older.tick)*tickMs;
            if(into>=0)return blend(older,*newerPose,float(into/((newerPose->tick-older.tick)*tickMs)));
            newerPose=&older;
        }
        return blend(*newerPose,*newerPose,0);
    }
    void update(uint32_t key,const Pose& p,Time now,double play=-1,bool duel=false){
        const float x=p.x-end.x,y=p.y-end.y,z=p.z-end.z;
        const bool continuous=id==key&&end.map==p.map&&end.model==p.model&&
                              now-at<300&&x*x+y*y+z*z<350.f*350.f;
        if(play<0)play=double(now);
        // Relay and idle packets often repeat the same simulation frame.
        // Refresh liveness and discrete state without moving its time origin.
        if(timed&&continuous&&p.tick==end.tick){end=p;at=now;return;}
        const auto dt=p.tick-end.tick; // uint32 wraps naturally
        const bool follow=continuous&&timed&&dt>0&&dt<=76&&now-advanced<300;
        if(follow){
            count=std::min(count+1,unsigned(history.size()));
            for(unsigned i=count-1;i>0;--i)history[i]=history[i-1];
            history[0]=end;
        }else count=0;
        if(!p.tick&&!timed)start=continuous?sample(now,play):p;
        timed=follow||p.tick;
        if(timed){
            // Advance by sender time, never by the UDP receive interval.
            // Slew towards the desired delay to absorb oscillator drift
            // without restarting an animation at each packet boundary.
            double target=play+(duel?31.:52.);
            anchor+=dt*tickMs;
            double error=target-anchor;
            if(!follow||std::abs(error)>165.)anchor=target;
            else anchor+=std::clamp(error*.045,-1.25,1.25);
        }else if(!continuous||dt)start=p;
        advanced=now;
        end=p;at=now;id=key;
    }
};
struct Guest {
    sockaddr_in address{};
    uint32_t ticket=0,id=0,sequence=0;
    Time seen=0;
};
class Session {
    SOCKET fd=INVALID_SOCKET;
    bool started=false,host=false,full=false;
    bool duel=false,ready=false;
    Payload incoming{},outgoing{};
    unsigned seats()const{return duel?2:limit;}
    sockaddr_in remote{};
    Room room{};
    uint32_t epoch=0,ticket=0,id=0,sequence=0,received[2]{},map=0;
    unsigned slot=limit,total=0;
    Time last=0,next=0;
    double play=0;
    uint32_t lastTick=0,lastMap=0;
    std::array<Guest,limit> guests{};
    std::array<Track,limit> tracks{};
    char message[128]="Formation off";
    bool fail(const char* why){
        stop();std::snprintf(message,sizeof message,"%s",why);
        return false;
    }
    void resetClient(){
        ticket=generation();slot=limit;epoch=id=sequence=map=0;
        received[0]=received[1]=0;
        full=false;next=last=0;total=0;tracks={};
        incoming={};outgoing={};ready=false;
        lastTick=lastMap=0;
    }
    void transmit(const Writer& w,const sockaddr_in& dest){
        // Never stall the emulation thread. Newer poses replace missed ones.
        sendto(fd,reinterpret_cast<const char*>(w.bytes.data()),int(w.n),0,
            reinterpret_cast<const sockaddr*>(&dest),sizeof dest);
    }
    Header header(Kind kind,unsigned s){
        Header h;
        h.kind=kind;h.slot=uint8_t(s);h.epoch=epoch;h.room=room;h.seq=sequence;h.duel=duel;
        if(host&&s<limit){h.ticket=guests[s].ticket;h.id=guests[s].id;}
        else {h.ticket=ticket;h.id=id;}
        return h;
    }
    void acceptUpdate(const Header& h,Reader& data,const sockaddr_in& from,Time now){
        if(h.kind!=Update&&h.kind!=Leave)return;
        Pose p{};
        if(h.map&&(!data.pose(p)||p.map!=h.map||(duel&&p.model)))return;
        unsigned s=limit;
        if(h.slot<limit){
            auto& g=guests[h.slot];
            if(h.epoch!=epoch||g.id!=h.id||g.ticket!=h.ticket||!same(g.address,from))return;
            s=h.slot;
        }else{
            for(unsigned i=1;i<seats();++i){
                auto& g=guests[i];
                if(!g.id){if(s==limit)s=i;continue;}
                if(same(g.address,from)){
                    if(g.ticket!=h.ticket)return;
                    s=i;break;
                }
            }
            if(s==limit){
                Header reply=header(Full,limit);
                reply.ticket=h.ticket;reply.id=0;reply.seq=h.seq;
                transmit(Writer(reply),from);
                return;
            }
            if(!guests[s].id)guests[s]={from,h.ticket,generation(),0,now};
        }
        auto& g=guests[s];
        if(g.sequence&&!newer(h.seq,g.sequence))return;
        if(h.kind==Leave){g={};tracks[s]={};return;}
        g.seen=now;g.sequence=h.seq;
        if(p.map)tracks[s].update(g.id,p,now,play,duel);else tracks[s]={};
        if(duel&&p.map){data.payload(incoming);ready=true;}
    }
    void acceptRoster(const Header& h,Reader& data,Time now){
        if(h.ticket!=ticket)return;
        if(h.kind==Full){if(slot==limit)full=true;return;}
        if(slot!=limit&&(h.epoch!=epoch||h.slot!=slot||h.id!=id))return;
        if(h.kind==Closed){if(slot!=limit)resetClient();return;}
        if(h.kind!=Roster)return;
        const unsigned side=h.first/16;
        if(received[side]&&!newer(h.seq,received[side]))return;
        if(received[1-side]&&newer(received[1-side],h.seq))return;
        // Check every entry before committing any changes to the scene.
        Peer batch[16]{};
        for(unsigned i=0;i<16;++i)if(h.mask&(1u<<i)){
            auto& peer=batch[i];peer.slot=h.first+i;peer.id=data.u32();
            if(!peer.id||peer.id==h.id||peer.slot==h.slot||
               !data.pose(peer.pose)||peer.pose.map!=h.map||(duel&&peer.pose.model))return;
            for(unsigned j=0;j<i;++j)if(batch[j].id==peer.id)return;
        }
        // End the slower join retry cadence as soon as a slot comes back.
        if(slot==limit)next=now;
        if(map!=h.map)tracks={};
        map=h.map;epoch=h.epoch;slot=h.slot;id=h.id;received[side]=h.seq;
        if(duel&&h.mask){data.payload(incoming);ready=true;}
        last=now;full=false;total=h.total;
        for(unsigned i=0;i<16;++i){
            const auto& peer=batch[i];
            auto& track=tracks[h.first+i];
            if(peer.id)track.update(peer.id,peer.pose,now,play,duel);else track={};
        }
    }
    void drain(Time now){
        Buffer bytes;
        // Bound work even when the render thread resumes after a long pause.
        for(unsigned i=0;i<96;++i){
            sockaddr_in from{};int len=sizeof from;
            int n=recvfrom(fd,reinterpret_cast<char*>(bytes.data()),int(bytes.size()),0,
                reinterpret_cast<sockaddr*>(&from),&len);
            if(n==SOCKET_ERROR){
                int e=WSAGetLastError();
                if(e==WSAEMSGSIZE||e==WSAECONNRESET)continue;
                break;
            }
            if(!host&&!same(remote,from))continue;
            Header h;Reader r{bytes.data()};
            if(!r.header(h,unsigned(n),duel)||h.room!=room)continue;
            if(host)acceptUpdate(h,r,from,now);else acceptRoster(h,r,now);
        }
    }
    void publish(const Pose* local,Time now){
        if(!++sequence)++sequence;
        if(!host){
            Header h=header(Update,slot);
            h.map=local?local->map:0;
            Writer w(h);if(local){w.pose(*local);if(duel)w.payload(outgoing);}
            transmit(w,remote);return;
        }
        for(unsigned dest=1;dest<seats();++dest)if(guests[dest].id){
            const bool active=map&&tracks[dest].end.map==map&&now-tracks[dest].at<stale;
            for(unsigned base=0;base<seats();base+=16){
                Header h=header(Roster,dest);
                h.first=uint8_t(base);h.total=uint8_t(total);h.map=map;
                if(active)for(unsigned i=0;i<16;++i){
                    auto& track=tracks[base+i];
                    if(base+i!=dest&&track.id&&track.end.map==map&&now-track.at<stale)
                        h.mask|=1u<<i;
                }
                Writer w(h);
                for(unsigned i=0;i<16;++i)if(h.mask&(1u<<i)){
                    auto& track=tracks[base+i];
                    w.u32(track.id);w.pose(track.end); // interpolate once, at the receiver
                }
                if(duel&&h.mask)w.payload(outgoing);
                transmit(w,guests[dest].address);
            }
        }
    }
public:
    Session()=default;
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    ~Session(){stop();}
    const char* text()const{return message;}
    unsigned number()const{return slot;}
    void configure(bool on){if(fd==INVALID_SOCKET)duel=on;}
    void send(const Payload& data){if(duel)outgoing=data;}
    bool read(Payload& data)const{
        data=ready?incoming:Payload{};
        return ready;
    }
    void stop(){
        if(fd!=INVALID_SOCKET){
            if(!++sequence)++sequence;
            if(host){
                for(unsigned i=1;i<limit;++i)if(guests[i].id)
                    transmit(Writer(header(Closed,i)),guests[i].address);
            }else if(slot<limit)transmit(Writer(header(Leave,slot)),remote);
            closesocket(fd);fd=INVALID_SOCKET;
        }
        if(started){WSACleanup();started=false;}
        guests={};tracks={};slot=limit;total=0;host=false;
        incoming={};outgoing={};ready=false;
        std::snprintf(message,sizeof message,"Formation off");
    }
    bool start(bool hosting,const char* ip,unsigned port,const char* code){
        stop();
        if(!port||port>65535)return fail("Invalid formation port");
        if(!roomName(code,room))return fail("Room needs 4 to 16 letters or digits");
        WSADATA wsa{};
        if(WSAStartup(MAKEWORD(2,2),&wsa))return fail("Windows networking unavailable");
        started=true;
        remote={};remote.sin_family=AF_INET;remote.sin_port=htons(static_cast<u_short>(port));
        if(hosting&&(!ip||!*ip))ip="0.0.0.0";
        if(!ip||InetPtonA(AF_INET,ip,&remote.sin_addr)!=1)return fail("Enter a numeric IPv4 address");
        auto addr=ntohl(remote.sin_addr.s_addr);
        if((!hosting&&!addr)||addr>=0xe0000000u)return fail("Invalid formation address");
        fd=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
        if(fd==INVALID_SOCKET)return fail("Cannot open formation socket");
        u_long nonblocking=1;
        if(ioctlsocket(fd,FIONBIO,&nonblocking))return fail("Cannot enable nonblocking UDP");
        int bytes=256*1024;
        setsockopt(fd,SOL_SOCKET,SO_RCVBUF,reinterpret_cast<const char*>(&bytes),sizeof bytes);
        sockaddr_in local=remote;
        if(!hosting){local.sin_addr.s_addr=INADDR_ANY;local.sin_port=0;}
        else{
            BOOL exclusive=TRUE;
            if(setsockopt(fd,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,
                    reinterpret_cast<const char*>(&exclusive),sizeof exclusive))
                return fail("Cannot reserve formation port");
        }
        if(bind(fd,reinterpret_cast<const sockaddr*>(&local),sizeof local))
            return fail("Cannot bind formation address or port");
        resetClient();host=hosting;
        if(host){slot=0;total=1;epoch=generation();id=generation();}
        std::snprintf(message,sizeof message,"%s",host?"Hosting formation":"Joining formation");
        return true;
    }
    unsigned step(const Pose* local,Peer* out,unsigned cap,Time now){
        if(fd==INVALID_SOCKET)return 0;
        if(local&&(!valid(*local)||(duel&&local->model)))local=nullptr;
        if(!local)outgoing={};
        // Use the rendering pilot's simulation clock for relative motion.
        // Between scene builds, network pumps carry the same local tick.
        const uint32_t tick=local?local->tick:0;
        if(local&&lastMap==local->map&&(tick||lastTick)&&tick-lastTick<=76)
            play+=(tick-lastTick)*tickMs;
        else play=double(now);
        lastTick=tick;lastMap=local?local->map:0;
        if(host){
            for(unsigned i=1;i<limit;++i)if(guests[i].id&&now-guests[i].seen>=timeout){
                guests[i]={};tracks[i]={};
            }
            map=local?local->map:0;
            if(local)tracks[0].update(id,*local,now,play,duel);else tracks[0]={};
        }else if(slot!=limit&&now-last>=timeout)resetClient();
        drain(now);
        if(host){
            total=1;
            for(unsigned i=1;i<limit;++i)if(guests[i].id)++total;
        }
        if(now>=next){
            publish(local,now);
            const Time spacing=slot==limit?250:(duel?duelInterval:interval);
            next=next&&now-next<spacing?next+spacing:now+spacing;
        }
        unsigned n=0,visible=0;
        if(local&&map==local->map&&slot<limit)
            for(unsigned i=0;i<limit;++i){
                auto& t=tracks[i];
                if(i!=slot&&t.id&&t.end.map==map&&now-t.at<stale){
                    ++visible;
                    if(out&&n<cap)out[n++]={t.sample(now,play),t.id,i};
                }
            }
        if(duel&&!visible){incoming={};ready=false;}
        if(slot==limit)std::snprintf(message,sizeof message,"%s",
            full?(duel?"Duel full | retrying":"Formation full | retrying"):"Joining | check host and room");
        else if(duel)std::snprintf(message,sizeof message,"%s %u/2 | %s",
            host?"Hosting":"Joined",total,visible?"Duel":"Waiting for P-51D");
        else if(!host&&local&&map!=local->map)
            std::snprintf(message,sizeof message,"%s",map?"Match the host aircraft":"Waiting for host to fly");
        else std::snprintf(message,sizeof message,"%s %u/32 | %u on map",host?"Hosting":"Joined",total,visible);
        return n;
    }
};
Session session;
} // namespace

void setDuel(bool on){session.configure(on);}
void sendDuel(const Payload& data){session.send(data);}
bool readDuel(Payload& data){return session.read(data);}
bool open(bool host,const char* address,unsigned port,const char* room){
    return session.start(host,address,port,room);
}
void close(){session.stop();}
unsigned exchange(const Pose* local,Peer* peers,unsigned capacity){
    return session.step(local,peers,capacity,millis());
}
const char* status(){return session.text();}
unsigned localSlot(){return session.number();}
} // namespace formation
