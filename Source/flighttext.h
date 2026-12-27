// Read-only display-list observer for the English DOS release.
// The normal CPU callback supplies the live registers before each call.
// Call sites include their original instruction and relocation checks.
#pragma once
#include <array>
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
namespace cue {
using C=uint32_t;
static constexpr uint16_t watch[]={0xc629,0x000e,0xec1d,0xec45,0xc16f,0xc1b1,0xc23f,0xc90b,0x0ea5};
struct Text {
    int x=0,y=0;
    C rgb=0;
    std::string text;
    unsigned ip=0,object=0;
};
struct Symbol {
    int x=0,y=0;
    C rgb=0;
    unsigned ip=0,object=0;
};
// Read the same three weapon banks used by the selection and firing
// routines. The two FW 190 cannon banks have identical names but separate
// counts. Flight Info controls visibility, never the underlying inventory.
struct Stores {
    Stores() {}
    int bank=-1,number=0;
    struct Slot { std::string label; unsigned left=0; };
    Slot ammo[3]{};
    bool unlimited=false;
    bool active()const{return bank>=0&&bank<number;}
    std::string caption(int i)const{
        auto name=ammo[i].label;
        for(int j=0;j<number;j++)if(i!=j&&ammo[j].label==name){
            name+="-"+std::to_string(i+1);break;
        }
        return name+" "+std::to_string(ammo[i].left);
    }
    std::string hud(const std::string& message)const{
        if(!active())return message;
        // Only keep the game's probability for the matching active bank.
        auto p=message.find(':');
        if(p==std::string::npos||message.substr(0,message.find_first_of(" :"))!=ammo[bank].label)return message;
        auto pct=message.find(" (",p);
        if(message.substr(p+1,pct==std::string::npos?pct:pct-p-1)!=std::to_string(ammo[bank].left))return message;
        std::string line="["+caption(bank)+"]";
        if(pct!=std::string::npos)line+=message.substr(pct);
        for(int i=0;i<number;i++)if(i!=bank)line+="  "+caption(i);
        return line;
    }
};
static Stores readStores(const uint8_t* d){
    auto word=[&](int n){return unsigned(d[n])+256u*d[n+1];};
    unsigned count=word(0xed22),selected=word(0xed2a),model=word(0xc31a);
    if(model>=6||count>3||selected>=count||!word(0xed1e)||
       word(0xed1e)!=word(0xed24+2*selected))return {};
    Stores s;s.bank=int(selected);s.number=int(count);s.unlimited=d[0xe46c]!=0;
    for(unsigned i=0;i<count;i++){
        unsigned a=word(0x4406+18*model+4*i);
        unsigned left=word(0xed2c+2*i);
        if(a<0x43b8||a>0x43f8||d[a+4]!=0||left>9999)return {};
        for(int j=0;j<4;j++)if(d[a+j]<32||d[a+j]>126)return {};
        auto& b=s.ammo[i];b.label.assign((const char*)d+a,4);b.left=left;
        while(!b.label.empty()&&b.label.back()==' ')b.label.pop_back();
        if(b.label.empty())return {};
    }
    return s;
}
struct Display {
    Stores stores;
    std::vector<Text> rows;
    std::vector<Symbol> marks;
    // Selected aircraft object offset on the same page as the target inset.
    // The missile seeker (BC) can be looking at a completely different plane.
    unsigned selected=0,expression=0;
    // A selection is independent of the old 320x200 camera's clipping.
    // Keep its descriptor as well as its slot, which DOS can recycle.
    unsigned selectedID=0;
    C selectedInk=0;
    std::array<int32_t,3> selectedPosition{};
    int slot=-1,first=-100,last=-100;
};
static Display live,building;
static int info=-1,observed=-100;
static const std::vector<Text>& lines(){return live.rows;}
static unsigned u16(const uint8_t* p){return unsigned(p[0])+(unsigned(p[1])<<8);}
static C colour(unsigned index,const C* palette){
    constexpr C bios[]={0,0xaa,0xaa00,0xaaaa,0xaa0000,0xaa00aa,0xaa5500,0xaaaaaa,
                        0x555555,0x5555ff,0x55ff55,0x55ffff,0xff5555,0xff55ff,0xffff55,0xffffff};
    return palette?(palette[index&255]&0xffffff):bios[index&15];
}
static void sampleSelection(Display& out,const uint8_t* ram,const uint8_t* d,const C* palette){
    out.selected=u16(d+0xbe);
    out.selectedID=0;
    const unsigned slot=out.selected,seg=u16(d+0x94);
    if(!slot||slot>0xffee||slot==u16(d+0xc0)||seg<0x1000||seg>0x9000||seg!=u16(d+0xc2))return;
    const auto* record=ram+16u*seg+slot;
    // Same active aircraft bits as the original target marker. Don't
    // manufacture a contact, change a seeker or retain a deleted plane.
    const unsigned type=u16(record);
    if(!type||type>0xffdc||(u16(record+2)&0x901)!=0x901)return;
    out.selectedID=(type<<16)|slot;
    out.selectedInk=colour(d[0xf1aa],palette);
    std::memcpy(out.selectedPosition.data(),record+6,12);
}
static void observe(const uint8_t* ram,const uint16_t* r,int tick,const C* palette=nullptr){
    if(!ram||!r||r[2]>0x9000||r[0]>0x9000)return;
    const int delta=r[2]-r[0],ip=r[1];
    const auto* d=ram+16u*r[2];
    const auto* op=ram+16u*r[0]+ip;
    if(ip==0x498c&&delta==0x2bb9){
        static constexpr uint8_t sig[]={0xe8,0xcd,0x3d,0xa1,0x0a,0xe9,0xeb,0x15};
        if(std::memcmp(op,sig,sizeof sig))return;
        if(u16(d+0xe628)!=0||u16(d+0xe62a)!=319||d[0xc31a]>=6)return;
        if(d[0xb1]<=1)info=d[0xb1];
        // A DOS redraw can straddle several host frames. Exchange complete
        // lists, including an empty one when the pilot turns the HUD off.
        if(tick-observed>20||(live.slot>=0&&live.slot!=d[0xc31a])){
            live=Display{};building=Display{};
        }else if(building.slot>=0){
            std::swap(live,building);
            live.last=tick;
        }
        building.rows.clear();building.marks.clear();
        building.stores=readStores(d);
        sampleSelection(building,ram,d,palette);
        building.expression=0;
        building.first=tick;building.slot=d[0xc31a];observed=tick;
        return;
    }
    if(building.slot<0||tick-observed>20||r[4]>0x9000||r[5]>0xfff6)return;
    if(ip==0x0ea5&&delta==0x3b48){
        constexpr unsigned char done[]={0xff,0x36,0x0a,0xb1,0xff,0x36,0x0c,0xb1};
        if(!std::memcmp(op,done,sizeof done)){
            std::swap(live,building);live.last=tick;building.slot=-1;
        }
        return;
    }
    const auto* sp=ram+16u*r[4]+r[5];
    if((delta==0x1c8c&&ip==0xe)||(delta==0x3b48&&ip==0xc629)){
        int x,y;
        unsigned offset,object=0,caller=ip;
        if(ip==0xe){
            static constexpr uint8_t sig[]={0x55,0x8b,0xec,0x8b,0x5e,0x0a,0x80,0x3f,0x00};
            if(std::memcmp(op,sig,sizeof sig))return;
            y=u16(sp+4);x=u16(sp+6);offset=u16(sp+8);caller=u16(sp);
            if(caller==0x0575)return; // individual glyphs of a clipped label
        }else{
            // Target name and hit probability are formatted independently
            // and have already passed the game's own clipping tests.
            if(op[0]!=0x9a||u16(op+1)!=0x03bc||u16(op+3)!=r[0]+0x1e73||
               u16(op+5)!=0x8b5f||r[10]>0xffea)return;
            x=r[6];y=r[9];offset=r[7];object=u16(d+r[10]+20);
        }
        if(!offset||x>316||y>194||building.rows.size()>=128)return;
        std::string s;
        for(unsigned i=offset;i<65536&&s.size()<80;++i){
            unsigned char ch=d[i];if(!ch)break;
            if(ch<32||ch>127)return;
            s+=char(ch);
        }
        if(s.empty()||offset+s.size()>=65536||d[offset+s.size()]||x+4*s.size()>320)return;
        if(caller==0xc022)building.stores=readStores(d);
        if(caller==0xe503||caller==0xe538)sampleSelection(building,ram,d,palette);
        if(caller==0xe672){
            // The wingman window is about to blit a 64x42 portion of
            // MISCV.PIC. Match its actual source rectangle, not keywords.
            const auto x0=u16(d+0xbcc2),y0=u16(d+0xbcc4);
            if(y0==49)building.expression=x0==256?1:x0==192?2:0;
        }
        building.rows.push_back({x,y,colour(d[0x220],palette),std::move(s),caller,object});
        return;
    }
    if(building.marks.size()>=16||op[0]!=0x9a||u16(op+3)!=r[2]-0x2bb9)return;
    const int target=u16(op+1);
    int x=0,y=0;
    if(delta==0x2bb9&&ip==0xec1d&&target==0x6ed){ // selected aircraft
        if(u16(sp+2)!=9||u16(sp+4)!=9)return;
        x=int16_t(u16(sp+8))+4;y=int16_t(u16(sp+6))+4;
    }else if(delta==0x2bb9&&ip==0xec45&&target==0x21ae){ // off-screen X
        x=int16_t(u16(sp+8))+2;y=int16_t(u16(sp+6))+2;
        if(int16_t(u16(sp+4))!=x+2||int16_t(u16(sp+2))!=y+2)return;
    }else if(delta==0x3b48&&((ip==0xc16f&&target==0x6ed)||(ip==0xc1b1&&target==0x21ae))){
        // Missile acquisition box and, only after a lock, its diamond.
        x=u16(d+0xf1b2);y=u16(d+0xf1b4);
    }else if(delta==0x3b48&&ip==0xc23f&&target==0x65b){
        x=u16(d+0xf17a);y=u16(d+0xf17c);
    }else if(delta==0x3b48&&ip==0xc90b&&target==0x65b){
        x=int16_t(u16(sp+4))-1;y=int16_t(u16(sp+2))+2;
    }else return;
    if(x<0||x>=320||y<0||y>=200)return;
    // The selection and the seeker are distinct DOS objects. Read the
    // handle at the drawing instruction, while this list is being built.
    unsigned obj=0;
    if(ip==0xec1d||ip==0xec45){
        sampleSelection(building,ram,d,palette);
        obj=building.selected;
    }
    if(ip==0xc16f||ip==0xc1b1)obj=u16(d+0xbc);
    building.marks.push_back({x,y,colour(d[0xf1aa],palette),unsigned(ip),obj});
}
}

