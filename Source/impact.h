// Read-only impact and VGA palette observer. GPL-2.0-or-later.
#pragma once
#include "traffic.h"
#include "fragments.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace impact {
using vc::Point;
struct State {
    int last=-1000,slot=-1,age=0,firstBlack=-1;
    bool hit=false,cockpit=false,blast=false;
    float blackout=0,redout=0,peripheral=0;
    Point centre{},ownAt{};unsigned ownID=0;
    std::array<uint32_t,256> colours{};
    bool paletteReady=false;
};
static State state;
static bool recent(){return pilot::clockFrame-state.last<18;}
static bool crashed(){return state.hit&&recent();}

// The game dims all 256 VGA colours in steps. Check white, then the
// independent red, green and blue ramps before trusting the attenuation.
static int level(const uint32_t* palette){
    const auto white=palette[15]&0xffffff;
    int v=white&255;
    if(white!=0x10101u*v)return -1;
    for(int j=0;j<3;++j){
        uint32_t c=palette[1<<j]&0xffffff;
        int channel=(c>>(8*j))&255;
        if(c!=(unsigned(channel)<<(8*j))||std::abs(channel*3-2*v)>15)return -1;
    }
    return v;
}

static const uint32_t* observe(const uint8_t* ram,const uint16_t* r,const uint32_t* palette){
    if(!ram||!r||!palette||r[1]!=0x498c||r[2]>0x9000||r[2]-r[0]!=0x2bb9)return palette;
    static constexpr uint8_t signature[]={0xe8,0xcd,0x3d,0xa1,0x0a,0xe9,0xeb,0x15};
    if(std::memcmp(ram+16u*r[0]+0x498c,signature,sizeof signature))return palette;
    const auto* d=ram+16u*r[2];
    using traffic::word;
    using traffic::position;
    if(word(d+0xe628)!=0||word(d+0xe62a)!=319)return palette;
    unsigned seg=word(d+0xe840),map=word(d+0xe820),own=word(d+0xc0);
    if(!seg||seg>0x9000||word(d+0xc2)!=seg||!map||map>0xfff2||!own||own>0xffe8||
       d[0xc31a]>=6)return palette;
    const auto* table=ram+16u*seg;
    const auto* player=table+own;
    auto& s=state;
    const bool reset=!recent()||s.slot!=d[0xc31a];
    if(reset)s=State{};
    s.ownAt=fragments::centre(player);s.ownID=(unsigned(word(player))<<16)|own;
    fragments::observe(ram,d,table,map,own,reset);
    s.slot=d[0xc31a];s.last=pilot::clockFrame;
    s.cockpit=!(player[2]&1)&&word(d+0xe630)==320&&word(d+0xe632)<200;
    const int brightness=level(palette);
    if(brightness==255){
        std::copy_n(palette,256,s.colours.data());s.paletteReady=true;
    }
    s.blackout=brightness>=0&&s.paletteReady?1.f-brightness/255.f:0.f;
    // 301B is signed. The positive side closes vision, the negative
    // side drives a red ramp. EE58 is a forced fade, not G exposure.
    const int ramp=int16_t(word(d+0x301b));
    const bool g=s.cockpit&&d[0xb2]&&!d[0xee58]&&s.paletteReady;
    s.redout=g&&d[0x3018]?std::clamp(-ramp/128.f,0.f,1.f):0.f;
    const float exposure=(float(word(d+0x3021))-600.f)/680.f;
    s.peripheral=g&&ramp>=0?std::clamp(std::max(exposure,d[0x3018]?ramp/128.f:0.f),0.f,1.f):0.f;
    if(!brightness){if(s.firstBlack<0)s.firstBlack=s.last;}else s.firstBlack=-1;
    if(d[0xf0ba]){
        s.hit=s.blast=false;s.age=0;
    }else{
        // The player's aircraft has stopped updating. Require the matching
        // live crater or explosion as well. A nearby target can be hit while
        // the player is still flying.
        bool crater=false,blast=false;
        unsigned off=word(d+map+12);
        for(int i=0;off&&off<=0xffe8&&i<2048;++i){
            const auto* q=table+off;
            off=word(q+4);
            if(!(q[2]&1))continue;
            unsigned type=word(q);
            if(type!=0x52a2&&type!=0x59ee)continue;
            // In an airborne loss the wreck can move past its explosion.
            // Keep following the original burst while the slot is live.
            if(s.hit&&s.blast&&type==0x59ee){
                if(fragments::square(fragments::shift(fragments::centre(q),s.centre,-1))>.01f)continue;
            }else if(position(q+6)!=position(player+6)||position(q+14)!=position(player+14))continue;
            auto name=word(d+type+34);
            if(!name||name>0xfff7)continue;
            if(type==0x52a2&&!std::memcmp(d+name,"crater",7))crater=true;
            if(type==0x59ee&&!std::memcmp(d+name,"explosio",9)){
                constexpr float m=.3048f/256;
                s.centre={position(q+6)*m,position(q+10)*m,position(q+14)*m};
                blast=true;
            }
        }
        if(!s.hit&&(blast||crater)){s.hit=true;s.age=0;}
        if(s.hit)++s.age;
        s.blast=blast;
    }
    // Apply the dimming once in the final renderer. Keeping the unmodified
    // paint palette here also avoids rebuilding thousands of terrain faces.
    return s.redout>0||s.blackout>0?s.colours.data():palette;
}

// The game supplies the wreck and matching explosion. The radial spray,
// fire and smoke rise around that point while the explosion is active.
static void decorate(){
    const auto& s=state;
    auto& a=traffic::output;
    if(!a.valid||s.last!=pilot::clockFrame)return;
    fragments::append(a,s.hit&&s.blast,s.centre);
    if(!a.blasts||!s.hit||!s.blast||s.age>40)return;
    using namespace fragments;
    const float age=float(s.age-1),t=std::min(1.f,age/35.f);
    const float power=std::min(1.f,(1.f-t)*3.65f);
    auto position=[&](float angle,float radius,float y){
        return Point{s.centre.x+std::cos(angle)*radius,s.centre.y+y,s.centre.z+std::sin(angle)*radius};
    };
    // Slow outer mushroom of smoke, turbulent coils of flame underneath.
    for(unsigned j=0;j<50;++j){
        float u=sample(j+171),v=sample(j+808),w=sample(j+220);
        float rad=3.7f+(8+u*13)*std::sqrt(t);
        auto c=position(j*2.399963f+.26f*t,rad,-1.55f+4.f*w+t*(4+v*9));
        float size=(2.1f+3.f*v)*(1+t);
        puff(a,c,{0,1,0},size,size*1.4f,w<.36f?0x504540:0x282322,
             power*(62+84*std::min(1.f,3.f*t)));
    }
    for(int j=0;j<15;++j){
        float phi=j*2.399963f;
        float u=sample(j),v=sample(j+151);
        Point source=position(phi,3.7f+u*4.f+3*t,-.6f);
        Point flow={.72f*std::cos(phi),.62f+v*.3f,.72f*std::sin(phi)};
        float size=(1.02f+v*1.67f)*(1.f-.46f*t);
        torch(a,source,flow,{-std::sin(phi),0,std::cos(phi)},{0,1,0},
              size,age,power,j*119u,7);
        if(t<.28f)puff(a,source,{0,1,0},3.7f,4.5f,0xffce65,212*(1.f-t/.28f));
    }
    // Give heavy shards a little more carry than the hot sparks.
    for(unsigned j=0;j<214;++j){
        const float u=sample(j*5),v=sample(j*5+1),w=sample(j*5+2),phi=j*2.399963f;
        const bool spark=j<132;
        float life=(spark?13.f:22.f)+w*(spark?20.f:15.f);
        if(age>=life)continue;
        float drag=spark?.065f:.031f;
        float dist=(1-std::exp(-drag*age))/drag;
        float speed=.49f+v*1.55f;
        float y=(u-.24f)*3.f+(.15f+.84f*u)*dist-.009f*age*age;
        auto p=position(phi,2.9f+2.2f*w+dist*speed,y);
        unsigned first=unsigned(a.faces.size());
        if(spark){
            auto path=Point{std::cos(phi)*speed,.15f+.84f*u-.018f*age,std::sin(phi)*speed};
            ember(a,p,path,.42f+.96f*v,1-age/life);
        }else{
            chip(a,p,.045f+.15f*w,phi+age*(.37f+w),.13f+.49f*v,power*(1.f-age/life));
        }
        track(a,0xfd000000u+j,first,p);
    }
}
}

