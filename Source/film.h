// Flight Deck · English DOS film monitor · GPL-2.0-or-later
#pragma once
#include <cstdint>

namespace film {
constexpr int left=32,right=287,top=8,bottom=134;
constexpr int width=right-left+1,height=bottom-top+1;

// The film monitor has a separate projection. The Phantom instrument inset
// and the full-screen views also reach 498C, with different window records.
inline bool viewport(const uint8_t* ds){
    if(!ds)return false;
    constexpr uint16_t window[]={left,right,top,bottom,width,height,159,71};
    for(int i=0;i<8;++i){
        const uint8_t* w=ds+0xe628+2*i;
        if((w[0]+256*w[1])!=window[i])return false;
    }
    return true;
}
enum Mode {None,Forward,Back,Left,Right,Up,Down,PlaneToTarget,TargetToPlane,Box,FlyBy,Circling,Other,
           OutsideForward,OutsideBack,OutsideLeft,OutsideRight,OutsideUp,OutsideDown,TargetSeat,OutsideTarget,Missile};
inline bool active(Mode m){return m!=None && m!=Box && m!=Other;}
inline uint32_t pixel(const uint32_t* p,int x,int y){return p[320*y+x]&0xffffffu;}
inline bool gate(const uint32_t* p){
    if(!p)return false;
    // Use both edges of the film gate. A pointer can cover part of either.
    int matches=0;
    for(int x=40;x<288;x+=16){
        matches+=pixel(p,x,7)==0x3c3c59;
        matches+=pixel(p,x,135)==0x9292b6;
    }
    return matches>=27;
}
inline bool screen(const uint32_t* p){
    if(!gate(p))return false;
    // Leave the game's grey file dialogues visible over an existing film.
    for(int y=14;y<=44;++y){
        int grey=0;
        for(int x=109;x<=211;x+=6)grey+=pixel(p,x,y)==0xaaaaaa;
        if(grey>=15)return false;
    }
    return true;
}
inline Mode detect(const uint32_t* p){
    if(!screen(p))return None;
    // The first row of the red VIEW MODE legend is unique for every
    // English camera name. Include the centred padding in the comparison.
    uint64_t marks=0;
    for(int x=139;x<=202;++x)marks=2*marks+(pixel(p,x,171)==0xff5555u);
    switch(marks){
    case 0x776576600000ull:return Forward;
    case 0x67350000000ull:return Back;
    case 0x47770000000ull:return Left;
    case 0x67357000000ull:return Right;
    case 0x5600000000ull:return Up;
    case 0x67570000000ull:return Down;
    case 0x6477700407763770ull:return PlaneToTarget;
    case 0x7763770040647770ull:return TargetToPlane;
    case 0x6750000000ull:return Box;
    case 0x745065000000ull:return FlyBy;
    case 0x3763477300000ull:return Circling;
    case 0x75707765766000ull:return OutsideForward;
    case 0x7570673500000ull:return OutsideBack;
    case 0x7570477700000ull:return OutsideLeft;
    case 0x7570673570000ull:return OutsideRight;
    case 0x757056000000ull:return OutsideUp;
    case 0x7570675700000ull:return OutsideDown;
    case 0x776377000000ull:return TargetSeat;
    case 0x7573767077637700ull:return OutsideTarget;
    case 0x573374700000ull:return Missile;
    case 0:return None;
    default:return Other;
    }
}
// Optional activity indication. Call once per emulated frame on the host
// thread. The speed buttons are momentary, so watch the film clock. A
// paused monitor is still a valid camera. Never gate rendering on this.
inline bool playing(const uint32_t* p){
    static uint32_t previous=0;
    static int recent=0;
    static bool seen=false;
    if(!screen(p)){seen=false;recent=0;return false;}
    uint32_t code=0;
    for(int y=141;y<=145;++y)for(int x=63;x<96;++x)
        code=code*33u+(pixel(p,x,y)==0xff5555u);
    if(seen && previous!=code)recent=24;
    else if(recent>0)--recent;
    seen=true;previous=code;
    return recent!=0;
}
}

