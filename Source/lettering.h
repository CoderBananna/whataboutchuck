// Flight Deck readouts, GPL-2.0-or-later. Match complete, labelled fields
// against the game's own DeluxeFont before touching any output pixels.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <algorithm>
#include <fstream>
#include <string>
#include <cstring>

namespace lettering {
constexpr int W=320, H=200, S=4, Pitch=W*S;
constexpr uint32_t Yellow=0xffff55;
struct Glyph { uint32_t bits; uint8_t ink[24][16],edge[24][16]; };
static Glyph glyphs[128]{};
static bool init(){
    // Uncompress 4x6.fnt directly from the verified English disk library.
    uint8_t buf[707],font[952],ring[4096]={};
    std::ifstream f("2a.lib",std::ios::binary);
    f.seekg(0x38b);
    if(!f.read((char*)buf,sizeof buf)||buf[0]!=0xb8||buf[1]!=3||buf[2]||buf[3])return false;
    int n=0,wp=4078;
    auto put=[&](uint8_t c){font[n++]=c;ring[wp]=c;wp=(wp+1)&4095;};
    for(int j=4;j<707&&n<952;){
        int flags=buf[j++];
        for(int bit=1;bit<256&&n<952;bit<<=1){
            if(j>=707)return false;
            int a=buf[j++];
            if(bit&flags)put(uint8_t(a));
            else{
                if(j>=707)return false;
                int b=buf[j++],offset=a+((b&240)<<4);
                for(int k=0;k<(b&15)+3&&n<952;k++)put(ring[(offset+k)&4095]);
            }
        }
    }
    if(n!=952||memcmp(font,"[DeluxeFont]",12)||font[34]!=66||font[36]!=6||font[38]!=4)return false;
    HDC dc=CreateCompatibleDC(nullptr);
    if(!dc)return false;
    BITMAPINFO info{};auto &b=info.bmiHeader;b.biSize=sizeof b;b.biWidth=16;b.biHeight=-24;
    b.biPlanes=1;b.biBitCount=32;
    void* memory=nullptr;
    auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&memory,nullptr,0);
    auto face=CreateFontW(25,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");
    if(!face||!bitmap||!memory){
        if(face)DeleteObject(face);
        if(bitmap)DeleteObject(bitmap);
        DeleteDC(dc);return false;
    }
    auto oldBitmap=SelectObject(dc,bitmap),oldFont=SelectObject(dc,face);
    SetTextColor(dc,RGB(255,255,255));SetBkColor(dc,0);
    SetTextAlign(dc,TA_CENTER|TA_TOP);
    bool ok=true;
    for(unsigned c=32;c<128;++c){
        auto &g=glyphs[c];
        for(int y=0;y<6;y++)
            g.bits=(g.bits<<4)|((font[0x22c+y*66+c/2]>>(c%2?0:4))&15);
        if(c==' ')continue;
        wchar_t wc=(c==127)?0xb0:wchar_t(c);
        PatBlt(dc,0,0,16,24,BLACKNESS);
        if(!TextOutW(dc,8,-2,&wc,1))ok=false;
        GdiFlush();
        int lit=0;
        for(int y=0;y<24;y++)for(int x=0;x<16;x++){
            uint8_t v=uint8_t(((uint32_t*)memory)[16*y+x]);
            g.ink[y][x]=v;lit+=v;
            for(int j=std::max(0,y-1);j<=std::min(23,y+1);j++)
                for(int i=std::max(0,x-1);i<=std::min(15,x+1);i++)
                    g.edge[j][i]=std::max(g.edge[j][i],v);
        }
        if(!lit&&c>='0'&&c<='Z')ok=false;
    }
    SelectObject(dc,oldFont);SelectObject(dc,oldBitmap);
    DeleteObject(face);DeleteObject(bitmap);DeleteDC(dc);
    return ok;
}
static bool matches(uint32_t v,uint32_t colour){return (v&0xffffff)==colour;}
static char cell(const uint32_t* src,int x,int y,uint32_t ink){
    uint32_t bits=0;
    for(int j=0;j<6;j++)for(int i=0;i<4;i++)
        bits=(bits<<1)|matches(src[(y+j)*W+x+i],ink);
    if(!bits)return ' ';
    for(int c=33;c<128;c++)if(bits==glyphs[c].bits)return char(c);
    return '?';
}
static std::string field(const uint32_t* src,int x,int y,int count,uint32_t ink=Yellow){
    std::string s;
    while(count--){s+=cell(src,x,y,ink);x+=4;}
    return s;
}
static bool number(const std::string& s,int precision=0,bool sign=false){
    size_t i=s.find_first_not_of(' ');
    if(i==s.npos)return false;
    if(sign&&(s[i]=='-'||s[i]=='+'))i++;
    auto start=i;
    while(i<s.size()&&s[i]>='0'&&s[i]<='9')i++;
    if(i==start)return false;
    if(!precision)return i==s.size();
    if(i+1+precision!=s.size()||s[i]!='.')return false;
    while(++i<s.size())if(s[i]<'0'||s[i]>'9')return false;
    return true;
}
static bool ready(){
    static const bool ok=init();
    return ok;
}
static bool power(const std::string& s){
    return s.size()==9 && (s.compare(0,4,"THR:")==0 || s.compare(0,4,"AFT:")==0)
        && s[8]=='%' && number(s.substr(4,4));
}
static bool magnification(const std::string& s){
    return s.size()==7 && s.compare(0,5,"Z00M:")==0 && number(s.substr(5,1)) && s[6]==' ';
}
static bool climb(const std::string& s){
    return s.size()==10 && s.compare(0,4,"VSI:")==0 && number(s.substr(4),2,true);
}
// Ctrl+R can select dark red, black or another ink. Sample a known stroke
// of the last T in FT or the first Z in ZOOM instead of assuming yellow.
// The caller still checks both complete fields, including the units.
static uint32_t strokeColour(const uint32_t* src,int x,int y,unsigned ch){
    auto mask=glyphs[ch].bits;
    for(int i=0;i<24;++i)if(mask&(1u<<(23-i)))
        return src[(y+i/4)*W+x+i%4]&0xffffff;
    return Yellow;
}
// All six forward panels put the lower status strip above the coaming.
// In exterior views it is at the foot of the screen. The jets replace
// THR with AFT when afterburner is selected. Require two complete fields,
// so one obscured label or the presence of a warning is harmless.
// DOS paints the forward panel in horizontal strips on some changes
// of camera. Require both top readings and a matching lower panel before
// bridging the short gap between two complete pictures.
static bool partialSeat(const uint32_t* src){
    if(!src||!ready())return false;
    auto c=strokeColour(src,312,1,'T');
    auto alt=field(src,276,1,10,c),speed=field(src,280,7,9,c);
    if(alt.substr(7)!=" FT"||!number(alt.substr(0,7),0,true)||
       speed.substr(5)!=" MPH"||!number(speed.substr(0,5)))return false;
    for(const auto& p:cockpit::all){
        int count=0,matches=0;
        for(int i:p.sample)if(i>=150*320){
            ++count;matches+=cockpit::same(src[i],p.base[i]);
        }
        if(count>=100&&matches*10>=count*9)return true;
    }
    return false;
}
static bool exterior(const uint32_t* src){
    if(!src || !ready())return false;
    for(int dy:{0,-1,1,-2,2}){
        const int y=187+dy;
        auto c=strokeColour(src,4,y,'Z');
        bool zoom=magnification(field(src,4,y,7,c));
        if(!zoom)c=strokeColour(src,288,y,'R');
        bool throttle=power(field(src,280,y,9,c));
        if(zoom && throttle)return true;
        if((zoom || throttle) && y+11<H && climb(field(src,276,y+6,10,c)))return true;
    }
    return false;
}
static uint32_t mix(uint32_t a,uint32_t b,unsigned t){
    unsigned result=0;
    for(int c=0;c<24;c+=8)result|=(((a>>c&255)*(255-t)+(b>>c&255)*t+127)/255)<<c;
    return result;
}
static void redraw(const uint32_t* src,uint32_t* dst,int x,int y,const std::string& s,uint32_t ink=Yellow){
    // Only erase the matched yellow strokes and their Scale4x corners. The
    // surrounding sky, cockpit and horizon stay in the finished picture.
    for(int j=0;j<24;j++){
        auto row=dst+(y*S+j)*Pitch;
        auto original=src+(y+j/S)*W;
        for(int i=x*S;i<(x+int(s.size())*4)*S;i++){
            if(!matches(original[i/S],ink)&&!matches(row[i],ink))continue;
            for(int d=1;d<=6;d++){
                int a=i/S-d,b=i/S+d;
                if(a>=0&&!matches(original[a],ink)&&!matches(row[a*S+2],ink)){
                    row[i]=row[a*S+2];break;
                }
                if(b<W&&!matches(original[b],ink)&&!matches(row[b*S+2],ink)){
                    row[i]=row[b*S+2];break;
                }
            }
        }
        int offset=x*S;
        for(unsigned char c:s){
            // The DOS font uses the same pattern for letter O and digit 0.
            auto &g=glyphs[c];
            for(int i=0;i<16;i++){
                auto &p=row[offset+i];
                if(g.edge[j][i])p=mix(mix(p,0x102333,g.edge[j][i]*3/4),ink,g.ink[j][i]);
            }
            offset+=16;
        }
    }
}
// Read the panel itself. The separate yellow information overlay may be
// switched off or obscured. Each glass opening has its own registration.
static int readouts(const uint32_t* src,uint32_t* dst){
    int p=cockpit::chosen;
    if(unsigned(p)>=6||inGallery())return 0;
    bool photo=airgauges::photo(p);
    auto window=[&](int x,int y,int n,int cx,int cy,int width,int height,uint32_t ink){
        auto s=field(src,x,y,n,ink);
        if(duelCapture&&duelAmmo>=0&&p==0&&n==9){
            std::string rounds=std::to_string(duelAmmo);
            s=".50  "+std::string(4-rounds.size(),' ')+rounds;
        }
        // A separate glass backing avoids bleeding the old strokes into the
        // new plate. Keep the recess dark when no complete value is present.
        for(int j=0;j<height;j++)for(int i=0;i<width;i++){
            auto& pixel=dst[Pitch*(cy-height/2+j)+cx-width/2+i];
            auto glass=airgauges::mix(0x151d22,0x030609,0.18f+.80f*j/height);
            auto d=std::min({i,j,width-1-i,height-1-j});
            if(d==0)glass=photo?0x111012:0x606567;
            if(d==1)glass=0x010307;
            pixel=glass;
        }
        if(s.find('?')!=s.npos || s.find_first_not_of(' ')==s.npos)return 0;
        int len=std::min(width-4,n*16);
        for(int j=0;j<24;j++)for(int i=0;i<len;i++){
            int u=(i*n*16+len/2)/len;
            const auto &g=glyphs[uint8_t(s[u/16])];
            auto &pixel=dst[Pitch*(cy-12+j)+cx-len/2+i];
            pixel=mix(pixel,ink==0xffffff?0xf3eeda:0xff624c,g.ink[j][u%16]);
        }
        return 1;
    };
    const int panels[][6]={{140,136,634,556,154,26},{100,120,475,491,136,26},
        {140,143,591,583,70,28},{56,151,294,612,148,34},
        {96,178,457,723,148,28},{80,120,388,491,150,26}};
    const int* a=panels[p];
    int n=p==2?4:9;
    int total=window(a[0],a[1],n,photo?a[2]:a[0]*4+n*8,photo?a[3]:a[1]*4+11,
                     photo?a[4]:n*16+8,photo?a[5]:28,p==3?0xff5555:0xffffff);
    if(p==4){
        total+=window(60,164,2,256,666,36,27,0xffffff);
        total+=window(60,172,2,256,699,36,27,0xffffff);
    }else if(p==5){
        total+=window(88,128,2,366,525,36,26,0xffffff);
        total+=window(108,128,2,445,525,36,26,0xffffff);
        airgauges::Canvas c{dst,1280,800};
        c.text(329,525,"CH",11,0xeac981);
        c.text(408,525,"FL",11,0xeac981);
    }
    return total;
}
static int pass(const uint32_t* src,uint32_t* dst,bool hudOnly=false){
    int total=hudOnly?0:readouts(src,dst);
    auto ink=strokeColour(src,312,1,'T');
    if(cell(src,312,1,ink)!='T')ink=strokeColour(src,312,7,'H');
    auto heading=field(src,152,1,4,ink),alt=field(src,276,1,10,ink);
    auto speed=field(src,280,7,9,ink),accel=field(src,288,13,7,ink);
    bool hd=heading[3]==127&&number(heading.substr(0,3));
    bool ft=alt.substr(7)==" FT"&&number(alt.substr(0,7),0,true);
    bool mph=speed.substr(5)==" MPH"&&number(speed.substr(0,5));
    bool g=accel.substr(5)==" G"&&number(accel.substr(0,5),1,true);
    if(int(hd)+ft+mph+g<2)return total;
    auto draw=[&](int x,int y,const std::string& s){redraw(src,dst,x,y,s,ink);++total;};
    if(hd)draw(152,1,heading);
    if(ft)draw(276,1,alt);
    if(mph)draw(280,7,speed);
    if(g)draw(288,13,accel);
    // Exact anchor pairs for the six cockpits and unobstructed external view.
    static constexpr int anchors[][3]={{36,248,93},{4,280,58},{48,240,103},
       {56,228,103},{28,248,103},{4,280,50},{4,280,187}};
    for(auto &a:anchors){
        int l=a[0],r=a[1],y=a[2];
        auto zoom=field(src,l,y,7,ink),thr=field(src,r,y,9,ink);
        bool z=magnification(zoom);
        bool t=power(thr);
        if(!z&&!t)continue;
        int lx=hudOnly?4:l,rx=hudOnly?280:r,ty=hudOnly?187:y;
        if(z){zoom.replace(1,2,"OO");draw(lx,ty,zoom);}
        if(t)draw(rx,ty,thr);
        auto vsi=field(src,r-4,y+6,10,ink);
        if(climb(vsi)){
            // The DOS landing check prefixes the VSI with "*** ". The
            // Mustang and Fw 190 canopy posts cover the first two stars.
            // Verify the final star and space against the complete VSI.
            if(field(src,r-12,y+6,2,ink)=="* ")draw(rx-20,ty+6,"*** "+vsi);
            else draw(rx-4,ty+6,vsi);
        }
        auto ammo=field(src,l,y+6,10,ink);
        auto gun=ammo.substr(0,5),value=ammo.substr(5);
        if(gun==".50 :"||gun=="20mm:"||gun=="M61 :"||gun=="N37 :"||gun=="G23 :"){
            value.erase(value.find_last_not_of(' ')+1);
            if(number(value)){
                draw(lx,ty+6,gun+value);
            }
        }
        break;
    }
    return total;
}
}
static int letteringPass(const uint32_t* src,uint32_t* dst,int w,int h){
    if(!src||!dst||w!=320||h!=200)return 0;
    return lettering::ready()?lettering::pass(src,dst):0;
}

