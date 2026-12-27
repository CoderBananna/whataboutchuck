// Flight Deck shared test flight bridge. GPL-2.0-or-later.
// Only the pilot adapter knows where the original simulation keeps its state.
// Exchange and rendering are read-only as far as that simulation is concerned.
#pragma once
#include "formation_net.h"
#include "formation_draw.h"
#include "formation_wake.h"
#include "duel_game.h"
#include "duel_fx.h"
#include <chrono>
#include <cstdlib>
namespace formation {
namespace flight {
enum class Mode { Solo, Lead, Wing, Crowd };
static Mode mode=Mode::Solo;
static bool armed=false,trace=false,display=true;
static Pose own;
static int last=-1000;
static unsigned count=0,drawn=0,peak=0,scenes=0;
static uint32_t landscape=0;
static float departure=0;
static Peer contacts[32];
static std::ofstream log;
static bool duel=false;
#include "duel_session.h"
static bool enabled(){return mode!=Mode::Solo;}
static bool online(){return mode==Mode::Lead||mode==Mode::Wing;}
static const char* label(){return online()?formation::status():"32 simulated aircraft | offline";}
static void select(bool testFlight){
    armed=enabled()&&testFlight;
    if(duel)match::reset();
    landscape=0;last=-1000;count=drawn=0;
}
static bool begin(const char* action,const char* ip,int port,const char* room,bool verify){
    if(!action)return true;
    duel=!std::strcmp(action,"duel-host")||!std::strcmp(action,"duel-join");
    formation::setDuel(duel);
    if(duel)mode=!std::strcmp(action,"duel-host")?Mode::Lead:Mode::Wing;
    else if(!std::strcmp(action,"demo"))mode=Mode::Crowd;
    else if(!std::strcmp(action,"host"))mode=Mode::Lead;
    else if(!std::strcmp(action,"join"))mode=Mode::Wing;
    else return false;
    trace=verify;
    if(online()&&!formation::open(mode==Mode::Lead,ip,unsigned(port),room))return false;
    if(trace){
        if(duel){
            match::events.open("duel.csv");
            match::events<<"frame,tick,slot,round,phase,remaining,hold,fire,otherFire,bursts0,bursts1,hits0,hits1,hp0,hp1,ready,dx,dz,peerTick\n";
        }
        log.open("formation.csv");
        log<<"frame,tick,map,slot,model,localX,localY,localZ,peers,drawn,addedFaces,buildUs,peerSlot,peerModel,peerX,peerY,peerZ,peerRoll,peerGear,status\n";
    }
    return true;
}
static void finish(){
    if(online())formation::close();
    if(log.is_open())log.close();
    if(match::events.is_open())match::events.close();
}
// Identify the level using the placements of permanent landmarks only.
// Ignore actors, visibility bits, cloud positions, addresses and palette.
static uint32_t mapKey(const uint8_t* ram,const uint8_t* d){
    using traffic::word;
    unsigned m=word(d+0xe820);
    if(!m||m>0xffe0)return 0;
    unsigned w=word(d+m+4),h=word(d+m+6),off=word(d+m+8);
    unsigned terrain=word(d+m+14),seg=word(d+m+10);
    if(!w||!h||w>32||h>32||off+4*w*h>65536||!terrain||terrain>0x9000||
       !seg||seg>0x9000||seg!=word(d+0xe840))return 0;
    uint32_t hash=0x75470000u+w*256+h;
    unsigned visits=0;
    for(unsigned i=0;i<w*h;++i){
        unsigned node=word(ram+16u*terrain+off+4*i);
        for(;node&&node<=65512;){
            if(++visits>4096)return 0;
            const auto* p=ram+16u*seg+node;
            node=word(p+4);
            unsigned kind=word(p);
            if(kind!=0x8e22&&kind!=0x8ef6&&kind!=0x4d00&&kind!=0x9e6c&&kind!=0x985c)continue;
            hash=(hash^kind)*16777619u;
            for(int k=6;k<18;++k)hash=(hash^p[k])*16777619u;
        }
    }
    return hash?hash:1;
}
static bool sample(const uint8_t* ram,const uint8_t* d){
    using traffic::word;
    if(!armed||campaign::active||world::movie||!world::scene().valid||!traffic::output.valid||
       word(d+0xe628)!=0||word(d+0xe62a)!=319||impact::crashed()||bailout::live())return false;
    unsigned seg=word(d+0xe840),h=word(d+0xc0);
    if(!seg||seg>0x9000||word(d+0xc2)!=seg||!h||h>0xffe8||d[0xc31a]>=6)return false;
    const auto* q=ram+16u*seg+h;
    if(!landscape){
        landscape=mapKey(ram,d);
        if(!landscape)return false;
        departure=traffic::shortValue(q+18)*.002181661565f;
    }
    constexpr float m=.3048f/256.f,rad=.002181661565f;
    own.x=traffic::position(q+6)*m;own.y=traffic::position(q+10)*m;own.z=traffic::position(q+14)*m;
    own.yaw=traffic::shortValue(q+18)*rad;
    own.pitch=traffic::shortValue(q+20)*rad;
    own.roll=traffic::shortValue(q+22)*rad;
    own.model=d[0xc31a];own.map=landscape;
    own.tick=uint32_t(traffic::position(d+0xf0d2));
    if(duel&&own.model)return false;
    own.gear=traffic::pilotGear.amount;own.brake=traffic::surface::speedBrake.amount;
    own.flaps=(d[0xf0bc]&2)?1.f:0.f;
    own.throttle=std::min(1.f,word(d+0xf035)*.01f);
    own.aileron=traffic::command.roll;own.elevator=traffic::command.pitch;own.rudder=traffic::command.rudder;
    own.stores=rack::state.model==int(own.model)?rack::state.packed()&4095:0;
    return true;
}
// The DOS test runway gives identical starts. Separate the visual models
// with a fixed horizontal displacement. Never rotate it when the pilot turns.
static void stagger(Pose& p,unsigned slot,float sign){
    if(!slot||slot>=32)return;
    const float side=((slot&1)?1.f:-1.f)*float((slot+1)/2)*78.f*sign;
    p.x+=std::cos(departure)*side;p.z+=std::sin(departure)*side;
}
static Pose transmitted(){
    Pose p=own;if(!duel)stagger(p,formation::localSlot(),1.f);return p;
}
// Four rows of eight wingmen. This is a graphics exercise, not AI.
// Offsets rotate with the flight path. Bank and control inputs vary per pilot.
static void exercise(float time){
    float cy=std::cos(own.yaw),sy=std::sin(own.yaw),cp=std::cos(own.pitch),sp=std::sin(own.pitch);
    count=32;
    for(unsigned i=0;i<count;++i){
        auto& peer=contacts[i];peer.id=0x7500+i;peer.slot=i;
        Pose& p=peer.pose;p=own;p.model=i%6;
        float row=float(i/8),col=float(i%8)-3.5f,t=time*.61f+i*1.71f;
        float right=col*(70+row*13)+8*std::sin(t);
        float ahead=430+row*185+22*std::sin(t*.67f);
        float up=8+row*60+9*std::sin(t*.73f);
        p.x+=cy*right-sy*(cp*ahead-sp*up);
        p.z+=sy*right+cy*(cp*ahead-sp*up);
        p.y=std::max(48.f,p.y+sp*ahead+cp*up);
        p.roll+=.21f*std::sin(t);p.yaw+=.028f*std::cos(t);
        p.aileron=.34f*std::cos(t);p.gear=0;p.flaps=0;p.brake=0;
        p.stores=p.model==4?0xffu:p.model==5?0xf00u:0;
    }
}
static void idle(int frame){
    if(!online()||frame==last)return;
    bool flying=armed&&last>=0&&formation::localSlot()<32&&(frame-last<28||assistance::paused)&&!campaign::active&&!world::movie;
    auto p=transmitted();
    if(duel){
        if(!armed||last<0||frame-last>=28||campaign::active||world::movie)duelCapture=false;
        if(flying)match::publish(assistance::paused||frame-last>=14);
    }
    formation::exchange(flying?&p:nullptr,nullptr,0);
}
static void scene(const uint8_t* ram,const uint16_t* r,const uint32_t* palette,int frame){
    if(!enabled())return;
    const auto* d=ram+16u*r[2];
    if(!sample(ram,d)){duelCapture=false;duelAmmo=-1;last=-1000;drawn=count=0;return;}
    last=frame;
    uint32_t tick=uint32_t(traffic::position(d+0xf0d2));
    if(online()){
        auto wire=transmitted();
        if(duel){duelCapture=true;match::publish(assistance::paused);}
        count=formation::exchange(formation::localSlot()<32?&wire:nullptr,contacts,32);
        if(duel)match::step(frame);
        else for(unsigned i=0;i<count;++i)stagger(contacts[i].pose,formation::localSlot(),-1.f);
    }else exercise(tick/256.f);
    auto t=std::chrono::steady_clock::now();
    const auto before=traffic::output.faces.size();
    drawn=formation::draw(ram,r,palette,contacts,count);
    if(drawn)formation::drawWakes(traffic::output,d,contacts,count,tick);
    if(duel)match::effects();
    ++scenes;peak=std::max(peak,drawn);
    if(trace){
        auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t).count();
        const Peer other=count?contacts[0]:Peer{};
        log<<frame<<','<<tick<<','<<landscape<<','<<(online()?formation::localSlot():32)<<','<<own.model<<','
           <<std::setprecision(9)<<own.x<<','<<own.y<<','<<own.z<<','<<count<<','<<drawn<<','
           <<traffic::output.faces.size()-before<<','<<us<<','<<other.slot<<','<<other.pose.model<<','
           <<other.pose.x<<','<<other.pose.y<<','<<other.pose.z<<','<<other.pose.roll<<','<<other.pose.gear<<','<<label()<<'\n';
    }
}
// The same head-relative text pass is used by desktop and both XR eyes.
// Bearing is relative to the airframe, even when the pilot looks over a shoulder.
static void overlay(visor::Frame& f){
    if(!armed||!display||f.blackout>0||(!f.seat&&!f.exterior)||!lettering::ready()||
       pilot::clockFrame-last>=28||campaign::active||world::movie)return;
    char line[72]{};
    if(!online())std::snprintf(line,sizeof line,"DRILL  %u AIRCRAFT",drawn);
    else if(!count){
        std::snprintf(line,sizeof line,"%.26s",formation::localSlot()>=32&&std::strstr(label(),"Joining")?"CHECK HOST AND ROOM":label());
        for(char& c:line)if(c>='a'&&c<='z')c=char(c-32);else if(c=='|')c=' ';
    }else{
        unsigned nearest=0;float best=1.e20f;
        for(unsigned i=0;i<count;++i){
            const auto& p=contacts[i].pose;
            float dx=p.x-own.x,dy=p.y-own.y,dz=p.z-own.z;
            float d=dx*dx+dy*dy+dz*dz;
            if(d<best){nearest=i;best=d;}
        }
        const auto& who=contacts[nearest];
        const auto& p=who.pose;
        float angle=std::atan2(p.x-own.x,p.z-own.z)+own.yaw;
        int hour=(int(std::round(angle*1.90985932f))+24)%12;
        std::snprintf(line,sizeof line,"NET %02u  P%02u  %u:00  %uM",count,who.slot+1,unsigned(hour?hour:12),
                      unsigned(std::round(std::sqrt(best))));
    }
    cue::Projection panel{cue::readout,160.f,100.f,200.f,166.667f,2.5f};
    panel.pinX=-320;panel.pinY=200;
    if(duel){match::hud(panel);f.hud=&cue::readout;return;}
    const float x=39,y=12,r=x+4*std::strlen(line)+1;
    cue::readout.push_back({{panel.pt(x-1,y),panel.pt(r,y),panel.pt(r,y+6),panel.pt(x-1,y+6)},0x061829,8,168});
    cue::textAt(panel,{0,0,0x8cf7e1,line},x,y);
    f.hud=&cue::readout;
}
} // flight
} // formation
