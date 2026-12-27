// Included inside formation::flight on the simulation thread. GPL-2.0-or-later.
namespace match {
using namespace combat;
static Controls local;
static Referee ref;
static State scoreboard;
static bool linked=false,blocked=false;
static U generation=0,peerTick=0,changed=0,hitTime=0;
static std::ofstream events;
static void reset(){
    duelTap=false;
    local={++generation};ref={};scoreboard={};linked=blocked=false;
    peerTick=changed=hitTime=0;
    fx::reset();duelCapture=false;duelAmmo=-1;
}
static bool hosting(){return mode==Mode::Lead;}
static void inputs(bool firing){
    bool press=firing&&duelCapture&&!assistance::paused;
    if(press&&!local.fire)++local.press;
    local.fire=press;
}
static void publish(bool paused){
    local.hold=paused;
    formation::sendDuel(pack(local,hosting()?&ref.board:nullptr));
}
static void lose(){
    linked=false;ref.freeze();fx::reset();duelAmmo=-1;
}
static void step(unsigned frame){
    Payload packet;
    if(!count||!formation::readDuel(packet)){lose();return;}
    auto &other=contacts[0];
    auto their=controls(packet);
    if(!their.sortie){lose();count=0;return;}
    unsigned me=hosting()?0:1;
    if(!linked||other.pose.tick!=peerTick||own.tick-changed>0x7fffffffu){
        peerTick=other.pose.tick;changed=own.tick;
    }
    blocked=local.hold||their.hold||own.tick-changed>=64;
    State next;
    if(hosting()){
        their.hold|=blocked;
        ref.step(own,other.pose,other.id,local,their);
        next=ref.board;
    }else if(!accept(packet,local.sortie,next)){
        lose();count=0;return;
    }
    next.place(other.pose,me);
    if(!linked||scoreboard.round!=next.round||scoreboard.guest!=next.guest||
       scoreboard.host!=next.host||(!scoreboard.phase&&next.phase)){
        fx::reset();hitTime=0;
    }else{
        const auto& old=scoreboard;
        bool gun=next.bursts[me]>old.bursts[me],incoming=next.bursts[1-me]>old.bursts[1-me];
        bool damaged=next.hp[me]<old.hp[me],hit=next.hp[1-me]<old.hp[1-me];
        bool kill=next.phase==Result&&old.phase!=Result;
        if(hit)hitTime=own.tick;
        if(gun||damaged)headset::haptic(1,damaged?.78f:.22f);
        if(damaged)headset::haptic(0,.62f);
        if(gun||incoming||damaged||hit||kill)
            soundbank::dogfight(gun,incoming,damaged,hit,kill);
    }
    scoreboard=next;linked=true;
    duelAmmo=int(next.ammo(me));
    if(trace){
        auto& s=scoreboard;
        events<<frame<<','<<own.tick<<','<<me<<','<<s.round<<','<<s.phase<<','<<s.remaining<<','<<blocked<<','
              <<local.fire<<','<<their.fire<<','<<s.bursts[0]<<','<<s.bursts[1]<<','<<s.hits[0]<<','<<s.hits[1]<<','
              <<s.hp[0]<<','<<s.hp[1]<<','<<s.ready<<','<<s.dx<<','<<s.dz<<','<<peerTick<<'\n';
    }
}
static void effects(){
    if(!count||!linked||scoreboard.phase<Fight)return;
    unsigned i=hosting()?0:1;
    auto& s=scoreboard;
    fx::paint(own,contacts[0].pose,own.tick,s.bursts[i],s.bursts[1-i],
              s.hp[i],s.hp[1-i],impact::state.cockpit);
}
static void hud(cue::Projection& panel){
    const unsigned i=hosting()?0:1,j=1-i;
    const auto& s=scoreboard;
    char a[64]{},b[64]{};
    unsigned accent=0x94fbe3;
    if(!count||!linked){
        std::snprintf(a,sizeof a,"DUEL   P%u   WAITING FOR P%u",i+1,j+1);
        std::snprintf(b,sizeof b,"%s",formation::localSlot()>=2?(std::strstr(formation::status(),"full")?"ROOM FULL":"CHECK HOST AND ROOM"):"CLIMB ABOVE 80 FT");
    }else{
        std::snprintf(a,sizeof a,"P%u   HULL %u   .50  %u",i+1,s.hp[i],s.ammo(i));
        if(blocked)std::snprintf(b,sizeof b,"HOLD   WAITING FOR PILOT");
        else if(s.phase==Runway)std::snprintf(b,sizeof b,"BOTH CLIMB ABOVE 80 FT");
        else if(s.phase==CountIn)std::snprintf(b,sizeof b,"ROUND %u   P%u CHASES   %u",s.round,s.attacker()+1,(s.remaining+255)/256);
        else if(s.phase==Result){
            bool tie=s.hp[i]==s.hp[j]||(s.hp[i]&&s.hp[j]);
            const char* result=tie?"DRAW":s.hp[i]?"VICTORY":"SHOT DOWN";
            accent=tie?0xffce74:s.hp[i]?0x98ffc5:0xff856d;
            std::snprintf(b,sizeof b,"%s   %s",result,s.remaining?"GUNS SAFE":(s.ready&(1u<<i))?"WAITING":"TAP FIRE TO REFLY");
        }else{
            V delta=at(contacts[0].pose)-at(own);
            int hour=(int(std::round((std::atan2(delta.x,delta.z)+own.yaw)*1.90985932f))+24)%12;
            bool strike=hitTime&&own.tick-hitTime<46;
            if(strike)accent=0xffc15e;
            const char* indication=strike?" HIT":delta.y>20?" HIGH":delta.y<-20?" LOW":"";
            std::snprintf(b,sizeof b,"P%u  %u:00  %uM  %u HP%s",j+1,hour?hour:12,
                unsigned(std::sqrt(delta.dot(delta))),s.hp[j],indication);
        }
    }
    auto line=[&](const char* msg,float y,unsigned rgb){
        float x=7.f,r=x+4*std::strlen(msg)+1;
        cue::readout.push_back({{panel.pt(x-1,y),panel.pt(r,y),panel.pt(r,y+6),panel.pt(x-1,y+6)},0x061829,8,191});
        cue::textAt(panel,{0,0,rgb,msg},x,y);
    };
    line(a,12,s.hp[i]>35?0xffffff:0xff856d);line(b,20,accent);
}
} // match
