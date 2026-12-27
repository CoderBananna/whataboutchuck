// Flight Deck 7.6. Two Mustangs, one referee. GPL-2.0-or-later.
// No access to the DOS core, renderer or audio. Time is in 256 Hz pilot ticks.
#pragma once
#include "formation_net.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace formation::combat {
using U=uint32_t;
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float c)const{return {x*c,y*c,z*c};}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
};
inline V at(const Pose& p){return {p.x,p.y,p.z};}
struct Basis {
    V right,up,fwd;
    explicit Basis(const Pose& p){
        float c=std::cos(p.yaw),s=std::sin(p.yaw),h=std::cos(p.pitch),
              v=std::sin(p.pitch),a=std::cos(p.roll),b=std::sin(p.roll);
        right={c*a-s*v*b,-h*b,s*a+c*v*b};
        up={c*b+s*v*a,h*a,s*b-c*v*a};
        fwd={-s*h,v,c*h};
    }
    V local(V v)const{return {right.dot(v),up.dot(v),fwd.dot(v)};}
};
// Closest point on a swept segment in the target's moving, normalised space.
// Match Flight Deck's enlarged exterior geometry, including the outer wing.
inline bool intersects(V from,V to,V radii){
    auto normal=[&](V v){return V{v.x/radii.x,v.y/radii.y,v.z/radii.z};};
    V a=normal(from),d=normal(to)-a;
    V nearest=a+d*std::clamp(-a.dot(d)/std::max(1.e-8f,d.dot(d)),0.f,1.f);
    return nearest.dot(nearest)<=1.f;
}
inline bool contact(V a,V b){
    return intersects(a,b,{3.4f,4.2f,19.f})||
           intersects(a-V{0,-1,1},b-V{0,-1,1},{22.6f,1.65f,6.f})||
           intersects(a-V{0,1,-14},b-V{0,1,-14},{8.3f,2.f,3.f});
}
enum Phase:U { Runway, CountIn, Fight, Result };
struct Controls {U sortie=0,press=0;bool fire=false,hold=false;};
struct State {
    U host=0,guest=0,round=1,phase=Runway,remaining=0,ready=0;
    U bursts[2]{},hp[2]{100,100},hits[2]{};
    float dx=0,dz=0;
    U attacker()const{return (round-1)&1;}
    U ammo(U i)const{return (400-bursts[i])*6;}
    // The two test flights share altitude. Only a fixed horizontal translation
    // separates identical spawns. No steering, rescaling or moving aim assist.
    void place(Pose& peer,unsigned viewer)const{
        if(phase==Runway){peer.x+=viewer?-78.f:78.f;return;}
        peer.x+=viewer?-dx:dx;peer.z+=viewer?-dz:dz;
    }
};
inline Payload pack(Controls input,const State* s){
    Payload p;auto w=p.word;
    w[0]=input.sortie;w[1]=input.press;w[2]=input.fire|(input.hold<<1);
    if(s){
        w[3]=s->guest;w[4]=s->round;w[5]=s->phase;w[6]=s->remaining;w[7]=s->ready;
        for(unsigned i=0;i<2;i++){w[8+i]=s->bursts[i];w[10+i]=s->hp[i];w[12+i]=s->hits[i];}
        std::memcpy(w+14,&s->dx,4);std::memcpy(w+15,&s->dz,4);
    }
    return p;
}
inline Controls controls(const Payload& p){
    auto w=p.word;return {w[0],w[1],bool(w[2]&1),bool(w[2]&2)};
}
inline bool accept(const Payload& p,U sortie,State& state){
    auto w=p.word;
    if(!w[0]||w[3]!=sortie||!w[4]||w[5]>Result||w[6]>768||w[7]>3)return false;
    State s{w[0],w[3],w[4],w[5],w[6],w[7]};
    for(unsigned i=0;i<2;i++){
        s.bursts[i]=w[8+i];s.hp[i]=w[10+i];s.hits[i]=w[12+i];
        if(s.bursts[i]>400||s.hp[i]>100||s.hits[i]>6*s.bursts[i])return false;
    }
    std::memcpy(&s.dx,w+14,4);std::memcpy(&s.dz,w+15,4);
    if(!(std::abs(s.dx)<500000&&std::abs(s.dz)<500000))return false;
    state=s;return true;
}

struct Referee {
    struct Bullet {V position,speed;U life=0;};
    struct Pilot {
        std::array<Bullet,128> belt{};
        V position,speed;
        U seen=0,cool=0;
        bool tap=false;
    } pilot[2];
    State board;
    U peer=0,clock=0;
    bool anchored=false;
    void freeze(){anchored=false;for(auto& p:pilot)p={};}
    void lineup(const Pose& a,const Pose& b){
        const Pose& pursuer=board.attacker()?b:a;
        float d=board.attacker()?-275.f:275.f;
        board.dx=a.x-b.x-d*std::sin(pursuer.yaw);
        board.dz=a.z-b.z+d*std::cos(pursuer.yaw);
        board.phase=CountIn;board.remaining=768;
        freeze();
    }
    void volley(unsigned i,const Basis& basis){
        auto &p=pilot[i];
        for(float x:{-9.07f,-8.07f,-7.08f,7.08f,8.07f,9.07f}){
            auto it=std::find_if(p.belt.begin(),p.belt.end(),[](auto& b){return !b.life;});
            if(it==p.belt.end())break;
            V origin=p.position+basis.right*x-basis.up*.8f+basis.fwd*3.35f;
            V direction=p.position+basis.fwd*300.f-origin;
            *it={origin,p.speed+direction*(820.f/std::sqrt(direction.dot(direction))),346};
        }
        ++board.bursts[i];p.cool=19;p.tap=false;
    }
    // Only the host runs this function. A guest supplies its inputs and pose,
    // never a hit, a quantity of ammunition or a damage value.
    void step(Pose a,Pose b,U id,Controls host,Controls guest){
        const Controls input[]={host,guest};
        if(!id||!host.sortie||!guest.sortie||a.model||b.model||!a.map||a.map!=b.map){freeze();return;}
        if(peer!=id||board.host!=host.sortie||board.guest!=guest.sortie){
            peer=id;board={host.sortie,guest.sortie};freeze();
        }
        if(host.hold||guest.hold){freeze();return;}
        if(board.phase==Runway){
            if(a.y>=24.384f&&b.y>=24.384f)lineup(a,b);
            else return;
        }
        board.place(b,0);
        Pose pose[2]={a,b};
        U dt=a.tick-clock;clock=a.tick;
        if(!anchored||dt>64){
            freeze();
            for(int i=0;i<2;i++){pilot[i].position=at(pose[i]);pilot[i].seen=input[i].press;}
            anchored=true;return;
        }
        if(!dt)return;
        for(int i=0;i<2;i++){
            V speed=(at(pose[i])-pilot[i].position)*(256.f/dt);
            if(speed.dot(speed)>800.f*800.f){freeze();return;}
            auto &p=pilot[i];
            p.speed=p.speed+(speed-p.speed)*std::min(1.f,dt/24.f);
            p.tap|=input[i].press!=p.seen;p.seen=input[i].press;
        }
        if(board.phase==Fight){
            // Resolve both streams before declaring a result. A round can draw.
            for(unsigned i=0;i<2;i++){
                auto& p=pilot[i];auto& target=pilot[1-i];
                Basis facing(pose[1-i]);
                for(auto& shot:p.belt)if(shot.life){
                    V old=shot.position-target.position;
                    U elapsed=std::min(dt,shot.life);shot.life-=elapsed;
                    shot.position=shot.position+shot.speed*(elapsed/256.f);
                    V now=shot.position-(target.position+(at(pose[1-i])-target.position)*(float(elapsed)/dt));
                    if(contact(facing.local(old),facing.local(now))){
                        shot.life=0;++board.hits[i];
                        if(board.hp[1-i])--board.hp[1-i];
                    }
                }
            }
            if(!board.hp[0]||!board.hp[1]||
               (!board.ammo(0)&&!board.ammo(1)&&!flying())){
                board.phase=Result;board.remaining=512;
                for(auto& p:pilot)p.tap=false;
            }
        }
        for(int i=0;i<2;i++)pilot[i].position=at(pose[i]);
        if(board.phase==Result){
            for(unsigned i=0;i<2;i++){
                if(!board.remaining&&pilot[i].tap)board.ready|=1u<<i;
                pilot[i].tap=false;
            }
            board.remaining-=std::min(dt,board.remaining);
            if(board.ready==3){
                board={host.sortie,guest.sortie,board.round+1};freeze();
            }
        }else if(board.phase==CountIn){
            board.remaining-=std::min(dt,board.remaining);
            for(auto& p:pilot)p.tap=false;
            if(!board.remaining)board.phase=Fight;
        }else{
            for(unsigned i=0;i<2;i++){
                auto& p=pilot[i];
                U credit=p.cool&&dt>p.cool?dt-p.cool:0;
                p.cool-=std::min(dt,p.cool);
                if((input[i].fire||p.tap)&&!p.cool&&board.ammo(i)){
                    do {
                        volley(i,Basis(pose[i]));
                        if(!input[i].fire||credit<19||!board.ammo(i)){
                            p.cool-=std::min(credit,p.cool);break;
                        }
                        credit-=19;
                    }while(true);
                }
            }
        }
    }
    bool flying()const{
        for(const auto& p:pilot)for(auto& b:p.belt)if(b.life)return true;
        return false;
    }
};
} // formation::combat
