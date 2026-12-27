// Original repeating material plates for Flight Deck. GPL-2.0-or-later.
// Generated once, before the first scene. Each plate gets its own mip pyramid
// so rooftop and runway colours never bleed into adjacent materials.
#pragma once
#include "scenery.h"
namespace scenery {
inline uint32_t tint(uint32_t colour,float k) {
    auto channel=[&](int shift){return uint32_t(std::clamp(((colour>>shift)&255)*k,0.f,255.f))<<shift;};
    return 0xff000000|channel(16)|channel(8)|channel(0);
}
inline float hash(int x,int y){
    uint32_t h=x*0x5eab612bu+y*0x85ebca6bu;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;
    return float(h&65535)/65535.f-.5f;
}
// A 256-pixel period, including the smoothed coarse octaves.
inline float grain(int x,int y,int cell){
    int a=x/cell,b=y/cell,m=256/cell-1;
    float u=float(x%cell)/cell,v=float(y%cell)/cell;
    u*=u*(3-2*u);v*=v*(3-2*v);
    auto row=[&](int j){return hash(a,j)*(1-u)+hash((a+1)&m,j)*u;};
    return row(b)*(1-v)+row((b+1)&m)*v;
}
inline uint32_t texel(int mat,int x,int y){
    const float fine=hash(x,y),fleck=grain(x,y,4),wear=grain(x,y,32),cloud=grain(x,y,64);
    float light=1+.14f*fine+.09f*fleck+.11f*wear+.065f*cloud;
    uint32_t c=0x858682;
    int a=x%64,b=y%64,dx=std::abs(x-128),dy=std::abs(y-128);
    auto rib=[](int i,int span){return i%span==0?.62f:i%span==1?1.23f:1.f;};
    auto border=[](int i,int j,int w,int h,int n){return i<n||j<n||i>=w-n||j>=h-n;};
    auto pane=[&](int i,int j,int w,int h){
        if(border(i,j,w,h,3))return 0x252f31;
        if(border(i,j,w,h,5))return 0xa2aca9;
        if(i==w/2||j==h/2)return 0x7f9090;
        light*=.69f+.51f*j/h+.12f*hash(x/32,y/32);
        return i+j/2<w/2?0x38535d:0x547079;
    };
    auto hazard=[](int i,int j){return ((i+j)/10)&1?0xf1ad37:0x2c3030;};
    switch(mat){
    case Deck:case Road:case Runway:{
        const bool strip=mat==Runway;
        c=strip?0x41444a:mat==Deck?0x595d60:0x817f73;
        light+=.13f*fine+.1f*hash(x/3,1);
        if(dx>(strip?114:99))c=strip?0x696965:0xafa894;
        if(dx>119&&!strip)c=mat==Deck?0xd7d1bb:0x92876d;
        if(dx>(strip?109:94)&&dx<(strip?114:99)&&fleck>-.37f)c=0xe0dbbf;
        if(!strip&&dx<3&&dy<71&&wear+fine>-.53f)c=0xf1d596;
        if(strip){
            float rubber=(dx-21.f)/13;
            light*=1-.38f*std::exp(-rubber*rubber)*(.8f+.5f*hash(x,1)+cloud);
            if(dx>91&&dx<101&&dy<2)c=0xe3dfd4;
        }
        if(mat==Deck){
            if(b<3)c=b?0x2f3335:0xa8a79d;
            if(dx>=105&&dx<=107)c=0x464843;
            if(dx>117&&b<17)c=hazard(x,y);
        }
        if(strip&&(b==0||x%32==0))light*=.8f;
        break;
    }
    case Concrete:
        c=y<16?0xcdc5ad:y>221?0x787768:0xaaa799;
        light+=.12f*grain(x,y/3,8);
        if(y>15&&y<224&&((y+15)%52<2||(x+((y+15)/52)%2*32)%64<2))light*=.59f;
        if(y==17||y==222)light*=.45f;
        if(dx>86&&y<15)c=hazard(x,y);
        break;
    case Apron:
        c=0x82837e;light+=hash(x/64,y/64)*.16f;
        light*=rib(x,64)*rib(y,64);
        if((a<4||a>=60)&&(b<4||b>=60))light*=.82f;
        break;
    case Metal:case Roof:case Cab:
        c=mat==Cab?0x6f7750:mat==Metal?0x86897d:0x6b7576;
        light*=rib(x,mat==Roof?8:64)*rib(y,128);
        if(mat==Roof)light+=.12f*hash(x/32,y/128);
        if((a-5)*(a-5)+(b-5)*(b-5)<5)c=0x353b38;
        if((a-4)*(a-4)+(b-4)*(b-4)<2)c=0xd1d4c6;
        break;
    case Cladding:case Door:
        c=y>223?0x686861:0xadafa2;
        light*=rib(x,mat==Cladding?8:16);
        if(a<4)c=0x535d59;
        if(y<8||y==108||y==219)c=0x474942;
        if(mat==Cladding&&y>=36&&y<114&&a>=6)c=pane(a-6,y-36,58,78);
        if(mat==Door){
            if(y>=48&&y<83&&dx<96)c=pane(x%32,y-48,32,35);
            if(y>=94&&dx<106){
                c=y<104||y>=249||dx>99||dx<2?0x252f2c:0x697977;
                light*=rib(y,10);
                if(dx<98&&dx%25<2)c=0x394644;
                if(y>=129&&y<153&&dx<96)c=pane(x%32,y-129,32,24);
                if(dx>96&&y>=185&&y<246)c=hazard(x,y);
            }
            if(dx>=92&&dx<106&&y>=86&&y<92)c=0xf5c481;
        }
        break;
    case Gable:
        c=0xe3d4b4;
        if(y>108&&y<198&&dx<90&&dx>=28)c=pane(dx-28,y-108,62,90);
        if(y>196&&y<=202&&dx<95&&dx>23)c=0x988a78;
        if(y>60&&y<86&&dx<15)c=y%5?0x605344:0xae9178;
        if(y>=236)c=0x756e63;
        break;
    case Brick:case Wall:{
        bool brick=mat==Brick;
        c=brick?0x9a5f44:0xe3d4b4;
        if(brick){
            int i=(x+(y/8%2)*10)%21;
            if(i==0||y%8==0)c=0xc29370;
            else light+=.14f*hash(x/21,y/8);
        }
        if(y<14||y>=230)c=0x6b645a;
        if(y<6)c=0x413831;
        if(y>=56&&y<160&&a>=11&&a<53){
            if(x/64==2&&!brick)c=0x624b38;
            else c=pane(a-11,y-56,42,104);
        }
        if(y>=160&&y<168&&a>7&&a<58)c=0x948b76;
        if(!brick&&x>=139&&x<181&&y>=126&&y<245)c=dx==48?0xb8a071:0x584130;
        break;
    }
    case Glass:c=pane(a,y,64,256);if(y<24||y>=226)c=0x494e4d;break;
    case Tile:
        c=0x985840;light+=hash(x/16,y/16)*.22f;
        light*=rib(x+(y/16%2)*8,16)*(.75f+(y%16)*.028f);
        if(y%16==0)light*=.61f;break;
    case Signal:
        c=y>242?0x5c5f58:(y>=22&&y<34)||(y>=192&&y<201)?0xc15435:0xd4d5bd;
        light*=rib(y,64);
        if(y>=126&&y<=128&&dx<45)c=0x454d4b;
        if(y>=132&&y<=136&&dx<24)c=0x454d4b;
        break;
    case Grass:
        c=0xeeeeda;
        light=1+.37f*wear+.24f*fleck+.31f*grain(x,y,8)+.42f*fine;
        break;
    case Crop:
        c=0xf1f2e7;light=1+.08f*wear+.08f*cloud+.06f*fleck+.036f*fine;
        if(x%8<2)light*=.88f;
        if(a==27||a==32)light*=.91f;break;
    case City:
        c=0x8d8262;
        if(a<8||b<7)c=0x57585a;
        else if(a>=17&&a<55&&b>=15&&b<57){
            c=hash(x/64,y/64)>0?0xa0644b:0x8a8b82;
            if(a>36||b<20)light*=.71f;
        }break;
    case Stone:
        c=wear+.45f*fleck+.4f*cloud>.30f?0xdad1bc:0xf7f5e9;
        light+=.21f*wear+.14f*fleck+.13f*fine;break;
    case Tree:
        c=0x71812d;light+=.43f*wear+.34f*grain(x,y,8)+.33f*fleck+.21f*fine-.16f*y/256;break;
    case River:
        c=0x337090;light=1+.14f*cloud+.08f*wear+.21f*grain(x,(y*4)&255,16);
        if(grain(x,(y*8)&255,8)>.32f)light+=.28f;
        break;
    case Wheel:{
        float radius=std::sqrt(float(dx*dx+dy*dy));
        c=radius>95?0x212222:radius>89?0x3e4143:radius>68?0x191c1e:
          radius>62?0x969374:radius>35?0x53543e:radius>29?0x212422:0x75775d;
        int i=std::abs(dx-48),j=std::abs(dy-48);
        if(i*i+dy*dy<42||j*j+dx*dx<42||(dx-34)*(dx-34)+(dy-34)*(dy-34)<42)c=0xbdbda4;
        break;
    }
    case Canvas:
        c=0x777654;light*=a<4?.57f:a<10?1.13f:1;
        light+=.13f*grain((x*4)&255,y,32);if(y>232)c=0x464935;break;
    case Grille:
        c=0x596344;
        if(dx<76&&dy<108)c=x%13<5?0x8d906c:0x202623;
        if((dx-100)*(dx-100)+(dy-39)*(dy-39)<292)c=0xebe2c3;
        if(y>215)c=0x383d39;break;
    case TruckGlass:
        c=pane(x,y,256,256);if(dx<4||dx>117||dy>110)c=0x495339;break;
    case Tailgate:
        c=y%40<5?0x414733:0x696e48;
        if(a<6||y>224)c=0x33392c;
        if(dx>90&&dx<115&&dy>56&&dy<81&&y>=128)c=0xc43320;
        break;
    }
    return tint(c,light);
}
} // namespace scenery
