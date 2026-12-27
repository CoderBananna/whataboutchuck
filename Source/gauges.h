// Flight Deck, GPL-2.0-or-later. The 16-bit game schedules all instruments.
// This observer reads their angles before the original VGA rounding step.
// The host declares cockpitId() and inGallery() before including this file.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

extern "C" void retro_yinstruments_set(void (*)(const uint8_t*,const uint16_t*,const uint32_t*));
extern "C" void retro_yinstruments_watch(const uint16_t*,unsigned);

namespace airgauges {
using U = uint32_t;
constexpr int W=1280,H=800;
constexpr float Tau=6.28318530718f;
constexpr int aircraft[6]={51,90,86,15,4,21};
constexpr unsigned records[10]={0xec8e,0xecd6,0xec46,0xea4e,0xea96,0xeade,0xeb26,0xeb6e,0xebb6,0xebfe};
// Needle pivots and lengths in VGA coordinates. These are also the layout
// checks against DIALINIT.BIN and the basis of the unpowered gallery plates.
struct Dial { int x,y,r; };
constexpr Dial location[6][10]={
  {{106,160,10},{171,188,8},{75,160,10},{0,0,0},{0,0,0},{240,155,8},{241,189,6},{210,176,9},{239,189,6},{210,148,9}},
  {{161,149,10},{198,149,10},{82,150,10},{0,0,0},{0,0,0},{235,149,10},{88,187,6},{122,184,9},{86,187,6},{156,184,9}},
  {{122,183,10},{90,183,10},{122,151,10},{160,179,11},{90,151,10},{239,184,8},{247,157,8},{221,146,8},{169,146,8},{195,146,8}},
  {{132,178,9},{191,145,9},{129,145,9},{160,178,9},{188,178,9},{226,149,8},{256,153,8},{219,179,8},{246,183,8},{281,173,8}},
  {{197,157,8},{197,185,9},{129,158,8},{161,185,9},{102,158,8},{230,170,7},{253,149,7},{253,190,7},{253,170,7},{230,190,7}},
  {{141,159,8},{141,186,9},{107,186,8},{74,159,8},{74,186,8},{233,163,7},{210,188,7},{256,188,7},{233,188,7},{256,163,7}}
};
// Separate texture registration from DOS pivots. Radii and centres are in
// 1280 x 800 texture pixels, before aspect correction. Slot 10 is attitude,
// 11 is the scrolling compass, and paired pointers share a single lens.
struct Aperture {int x,y,rx,ry;};
constexpr Aperture glass[6][12]={
 {{428,645,58,61},{690,760,45,44},{300,645,57,60},{},{},{965,626,50,51},{969,750,53,55},{843,708,46,48},{},{843,592,46,47},{708,646,60,60},{567,651,56,58}},
 {{641,600,63,67},{792,600,65,66},{335,600,65,68},{},{},{946,600,63,67},{351,741,45,45},{489,739,54,49},{},{626,741,48,49},{490,600,67,67},{921,740,52,52}},
 {{491,733,53,55},{362,733,54,55},{491,604,54,55},{643,720,69,72},{362,604,54,55},{958,738,48,49},{989,629,43,45},{889,589,43,44},{677,587,42,42},{782,588,42,43},{809,719,63,65},{}},
 {{529,714,53,55},{764,585,51,53},{519,585,53,55},{641,714,53,55},{755,714,53,55},{909,600,43,43},{1025,609,45,48},{881,719,44,45},{989,734,43,44},{1125,698,44,45},{642,587,50,49},{}},
 {{790,632,47,45},{790,743,47,45},{519,633,43,43},{647,742,48,45},{411,633,44,43},{923,680,33,33},{1016,599,37,35},{1016,760,34,34},{1016,680,34,33},{923,760,34,34},{647,634,55,50},{}},
 {{568,637,48,48},{567,748,46,47},{431,750,44,46},{302,640,50,49},{300,748,48,47},{938,659,39,39},{846,756,39,39},{1030,757,38,38},{938,757,38,39},{1029,659,39,39},{431,635,56,57},{}}
};
static bool photo(int plane){return cockpit::all[plane].style==3;}
struct Hand { int tipX,tipY,angle; U colour; };
struct Panel {
    int plane,thousands,flags,throttle,heading;
    float aspect;
    Hand hands[11]; // The Sabre's second compass hand is at index 10.
};
constexpr int History=12;
static Panel history[History];
static unsigned updates;
struct PilotState {
    bool valid=false,gear=false,flaps=false,brake=false;
    float throttle=0;
};
static PilotState pilotState(){
    if(!updates)return {};
    const auto &p=history[(updates-1)%History];
    if(aircraft[p.plane]!=cockpitId()||p.throttle>200)return {};
    return {true,bool(p.flags&4),bool(p.flags&2),bool(p.flags&8),p.throttle*.01f};
}
static int angle[11],anglePlane=-1;
static unsigned word(const uint8_t* q){ return q[0]+(unsigned(q[1])<<8); }
static int slot(int i){return i==10?3:i;}
static int count(int aircraftIndex){return aircraftIndex==2?11:10;}
static void observe(const uint8_t* ram,const uint16_t* r,const U* palette){
    // Verify the code/data layout and instructions before reading a record.
    if(!ram || !palette || !r || r[2]>0x9000 || int(r[2])-r[0]!=0x3bd6-0x8e)return;
    const auto* code=ram+16*r[0]+r[1];
    const auto* ds=ram+16*r[2];
    const int plane=int(word(ds+0xc31a));
    if(plane>=6)return;
    if(r[1]==0x18e8){
        if(std::memcmp(code,"\x89\x3e\xe9\x0d\x8b\xf8\x9a\xc4\x81",9) || r[6]>=2880)return;
        // Here SI selects a dial and DI selects one of its two pointer slots.
        if(anglePlane!=plane){anglePlane=plane;std::fill_n(angle,11,-1);}
        for(int i=0;i<count(plane);i++){
            const int base=int(records[slot(i)]);
            if(base==r[10] && r[11]==base+22+(i==10?4:0)){angle[i]=r[6];break;}
        }
        return;
    }
    if(r[1]!=0x187e || std::memcmp(code,"\x8b\xe5\x5d\xcb\x55\x8b\xec\x56\x57",9))return;
    Panel panel{};
    panel.plane=plane;
    panel.thousands=int(word(ds+0xb164));
    panel.flags=ds[0xf0bc];
    panel.heading=int(word(ds+0xe82e))%2880;
    panel.throttle=int(word(ds+0xf035)); // direct input to the throttle hand at 1816h
    panel.aspect=(word(ds+0x672)+65536.f*word(ds+0x674))/65536.f;
    if(panel.aspect<0.85f || panel.aspect>1.4f)return;
    for(int i=0;i<count(plane);i++){
        const auto& p=location[plane][slot(i)];
        if(!p.r)continue;
        const auto* dial=ds+records[slot(i)];
        if(!dial[69] || int(word(dial+8))!=p.x || int(word(dial+10))!=p.y ||
           int(word(dial+30))!=p.r || word(dial+20)!=(plane==2 && slot(i)==3?2u:1u))return;
        const int offset=i==10?4:0;
        int x=int(word(dial+22+offset)),y=int(word(dial+24+offset));
        int colour=dial[12+(i==10)];
        if(x>=320 || y>=200 || colour>=16 || std::abs(x-p.x)>18 || std::abs(y-p.y)>16)return;
        int a=anglePlane==plane?angle[i]:-1;
        // A cached hand can outlive the first observed update, e.g. a view
        // change. If needed recover its direction from the actual endpoint.
        if(a>=0){
            float phase=a*(Tau/2880);
            if(std::abs(p.x+p.r*panel.aspect*std::sin(phase)-x)>1.4f ||
               std::abs(p.y-p.r*std::cos(phase)-y)>1.1f)a=-1;
        }
        panel.hands[i]={x,y,a,palette[colour]&0xffffffu};
    }
    history[updates%History]=panel;
    ++updates;
}

// Use the line and colour to choose a coherent sample when VGA trails the
// CPU. A partly obscured line can still use the same panel's measured angle.
static bool visible(const U* vga,const Dial& p,const Hand& hand){
    const int dx=hand.tipX-p.x,dy=hand.tipY-p.y,n=std::max(std::abs(dx),std::abs(dy));
    if(n<3)return false;
    auto match=[&](int x,int y){return (vga[y*320+x]&0xffffffu)==hand.colour;};
    if(!match(hand.tipX,hand.tipY))return false;
    int hits=0;
    for(int j=1;j<n;j++){
        int x=p.x+int(std::lround(float(j*dx)/n)),y=p.y+int(std::lround(float(j*dy)/n));
        int ox=std::abs(dx)<std::abs(dy),oy=1-ox;
        hits+=match(x,y) || match(x+ox,y+oy) || match(x-ox,y-oy);
    }
    return hits*4>=(n-1)*3;
}
static const Panel* select(const U* vga,int plane,unsigned& mask){
    mask=0;
    const Panel* best=nullptr;
    int found=0,expected=plane<2?8:count(plane);
    for(unsigned j=0;j<std::min(updates,unsigned(History));j++){
        const auto& candidate=history[(updates-1-j)%History];
        if(candidate.plane!=plane)continue;
        unsigned bits=0;
        int n=0;
        for(int i=0;i<count(plane);i++){
            const auto& dial=location[plane][slot(i)];
            if(dial.r && visible(vga,dial,candidate.hands[i])){bits|=1u<<i;++n;}
        }
        if(n>found){found=n;mask=bits;best=&candidate;}
        if(found==expected)break;
    }
    if(found*2>=expected)return best;
    for(unsigned j=0;j<std::min(updates,unsigned(History));j++){
        auto &p=history[(updates-1-j)%History];
        if(p.plane==plane)return &p;
    }
    return nullptr;
}

static float sat(float x){return std::clamp(x,0.f,1.f);}
static U mix(U a,U b,float t){
    unsigned k=unsigned(256*sat(t)+.5f),j=256-k;
    return ((((a&0xff00ffu)*j+(b&0xff00ffu)*k)>>8)&0xff00ffu)|
           ((((a&0x00ff00u)*j+(b&0x00ff00u)*k)>>8)&0x00ff00u);
}
// Line-segment letters drawn in instrument coordinates. Each pair is a
// point in a 4 by 6 cell, with spaces marking a new pen stroke.
static const char* glyph(char c){
    switch(c){
    case 'A':return "0602204246 0343";
    case 'B':return "06003041423303 3344453606";
    case 'C':return "4130100105163645";
    case 'D':return "06003041453606";
    case 'E':return "40000646 0333";
    case 'F':return "060040 0333";
    case 'G':return "41301001051636454323";
    case 'H':return "0006 4046 0343";
    case 'I':return "0040 2026 0646";
    case 'K':return "0006 400346";
    case 'L':return "000646";
    case 'M':return "0600234046";
    case 'N':return "06004640";
    case 'O':case '0':return "103041453616050110";
    case 'P':return "06003041423303";
    case 'R':return "06003041423303 2346";
    case 'S':return "413010010213334445361605";
    case 'T':return "0040 2026";
    case 'U':return "000516364540";
    case 'V':return "002640";
    case 'W':return "0006234640";
    case 'Y':return "002340 2326";
    case '1':return "112026 1636";
    case '2':return "01103041420646";
    case '3':return "003041423313 3344453606";
    case '4':return "36300444";
    case '5':return "4000033344453606";
    case '6':return "40300105163645443303";
    case '7':return "004016";
    case '8':return "13334241301001021304051636454433";
    case '9':return "4333130201103041453606";
    case '-':return "0343";
    case '+':return "0343 2125";
    default:return "";
    }
}
struct Canvas {
    U* data;
    int w,h;
    void line(float x0,float y0,float x1,float y1,float width,U c,float alpha=1.f,float tip=-1.f){
        float dx=x1-x0,dy=y1-y0;
        float inv=1.f/std::max(.0001f,dx*dx+dy*dy);
        if(tip<0.f)tip=width;
        float margin=std::max(width,tip)*.5f+1;
        int xlo=std::max(0,int(std::min(x0,x1)-margin)),xhi=std::min(w-1,int(std::max(x0,x1)+margin));
        int ylo=std::max(0,int(std::min(y0,y1)-margin)),yhi=std::min(h-1,int(std::max(y0,y1)+margin));
        for(int y=ylo;y<=yhi;y++)for(int x=xlo;x<=xhi;x++){
            float a=x+.5f-x0,b=y+.5f-y0,t=sat((a*dx+b*dy)*inv);
            a-=t*dx;b-=t*dy;
            float cover=sat(.5f*(1+width+(tip-width)*t)-std::sqrt(a*a+b*b));
            if(cover>0){U& pixel=data[w*y+x];pixel=mix(pixel,c,cover*alpha);}
        }
    }
    void disk(float x,float y,float radius,U c,float a=1.f){line(x,y,x,y,2*radius,c,a);}
    void text(float x,float y,const char* s,float size,U c,float bold=1.f){
        const float dx=size*.117f,dy=size/6.f,width=std::max(1.05f,size*.141f)*bold;
        x-=(float(std::strlen(s))*7-3)*dx*.5f;
        y-=size*.5f;
        for(;*s;s++,x+=dx*7){
            const char* g=glyph(*s);
            float a=0,b=0;bool start=true;
            while(*g){
                if(*g==' '){start=true;++g;continue;}
                float u=x+dx*(g[0]-'0'),v=y+dy*(g[1]-'0');
                if(!start)line(a,b,u,v,width,c);
                a=u;b=v;start=false;g+=2;
            }
        }
    }
};

// A plate is prepared once per aircraft. Its tight row spans keep work on
// subsequent frames to a handful of blits and the moving pointers.
struct Plate {
    int x=0,y=0,w=0,h=0;
    float cx=0,cy=0,rx=0,ry=0;
    std::vector<U> pixels;
    std::vector<int> lo,hi;
    U ink=0;
    void make(int plane,int i){
        const auto& p=location[plane][i];
        bool twins=plane<2 && i==6;
        cx=(p.x+.5f-(twins?1.f:0.f))*4;
        cy=(p.y+.5f)*4;
        ry=4*(p.r+(twins?5.5f:3.35f));
        if(plane==0 && i==1)ry=47;
        if(plane==1 && i>=6)ry=46;
        if(plane==2 && i==3)ry=61;
        if(plane==2 && i>=5)ry=45;
        if(plane==3 && i>=5)ry=44;
        if(plane>=4 && i>=5)ry=39;
        rx=ry*1.148f;
        if(photo(plane)){
            const auto &g=glass[plane][i];
            cx=g.x;cy=g.y;rx=g.rx;ry=g.ry;
        }
        int a=int(std::ceil(rx+1)),b=int(std::ceil(ry+1));
        x=int(cx)-a;y=int(cy)-b;w=a*2;h=b*2;
        pixels.resize(w*h);lo.assign(h,w);hi.assign(h,0);
        U gunmetal=plane<2?0x454647:plane==2?0x534436:plane==5?0x2c4c49:0x3f4650;
        U enamel=plane==2?0x14221e:plane==5?0x102424:0x121a24;
        U silver=plane==2?0xd7ca9e:plane==5?0xa9c8bb:0xb6c1c7;
        ink=plane==2?0x9fe6ca:plane>=4?0xb6e4eb:0xebe6d4;
        if(photo(plane)){
            gunmetal=plane==5?0x456762:0x534d43;
            enamel=plane==5?0x0a1618:0x111316;
            silver=plane==5?0xc7dbd2:0xdbc9a9;
            ink=plane==5?0xcce4d7:0xeee5ce;
        }
        for(int v=0;v<h;v++)for(int u=0;u<w;u++){
            float X=(u+.5f-a)/rx,Y=(v+.5f-b)/ry;
            float len=std::sqrt(X*X+Y*Y),gap=(1-len)*ry;
            if(gap<0)continue;
            float side=(-.38f*X-.70f*Y)/std::max(.1f,len);
            U c=mix(0x030508,enamel,.85f-.26f*Y-.18f*len);
            if(photo(plane)){
                // Warm glass, a subdued reflection and a fine inner seal.
                // Let the ring in the photograph provide the main bevel.
                float q=sat((.33f-Y-.46f*X)*.28f);
                c=mix(c,0xa4c3db,q*q*.33f);
                c=mix(c,0x020406,.84f*sat(4.f-gap));
                c=mix(c,mix(gunmetal,silver,sat(.45f+side*.5f)),
                      .60f*sat(1.22f-std::abs(1.8f-gap)));
            }else if(gap<7){
                U bevel=mix(0x0a1016,gunmetal,.68f+side);
                c=mix(0x020406,c,gap-6);
                c=mix(c,mix(gunmetal,silver,.06f-side*.38f),sat(6-gap)*.84f);
                c=mix(c,bevel,5-gap);
                c=mix(c,mix(gunmetal,silver,.45f+side*.62f),sat(3-gap));
                c=mix(c,0x03060a,sat(1.8f-gap));
            }else{
                // Soft reflection from the upper part of the canopy.
                c=mix(c,0x98bfd1,sat((-.48f-Y)*.14f));
            }
            lo[v]=std::min(lo[v],u);hi[v]=std::max(hi[v],u+1);
            pixels[v*w+u]=c;
        }
        Canvas face{pixels.data(),w,h};
        const float R=ry-(photo(plane)?6.f:9.f),A=R*(rx/ry);
        auto radial=[&](float rad,float start,float finish,float width,U col){
            float X=A*std::sin(rad),Y=-R*std::cos(rad);
            face.line(a+start*X,b+start*Y,a+finish*X,b+finish*Y,width,col);
        };
        const int tickCount=i==3 || i==4?36:(i==0||i==2?40:32);
        const bool semicircle=plane<2 && (i==7 || i==9);
        for(int k=0;k<tickCount;k++){
            if(semicircle && k>tickCount/4 && k<3*tickCount/4)continue;
            float phi=k*(Tau/tickCount);
            bool major=k%(tickCount==36?3:4)==0;
            radial(phi,major?.827f:.932f,1.f,major?2.15f:1.05f,major?ink:mix(enamel,ink,.68f));
        }
        if(i==3){
            const char* letters[]={"N","E","S","W"};
            for(int k=0;k<4;k++){
                float phi=k*(Tau/4);
                face.text(a+A*.595f*std::sin(phi),b-R*.595f*std::cos(phi),letters[k],R*.24f,k?ink:0xffc065);
            }
            radial(0,.82f,1.f,2.6f,0xffbd56);
        }else{
            const char* labels[]={"ALT","VSI","SPD","HDG","DIR","THR","FUEL","HYD","OIL","TEMP"};
            const char* label=labels[i];
            if(i==4 && plane>=4)label="NAV";
            if(twins)label="";
            float font=std::clamp(.22f*R,8.f,10.f);
            float offset=i==1?-.44f:.44f;
            if(i==0 || i==2)offset=-.35f;
            if(semicircle)offset=.43f;
            face.text(a,b+R*offset,label,font,ink,1.12f);
            if(i==4){
                // DIR/NAV is relative to the aircraft. The fixed index is
                // straight ahead, unlike north on the heading instrument.
                radial(0,.73f,1.f,3.1f,0xffbd56);
            }else if(i==0){
                for(int k=0;k<10;k+=2){
                    float phi=k*(Tau/10);
                    char num[2]={char('0'+k),0};
                    face.text(a+A*.692f*std::sin(phi),b-R*.692f*std::cos(phi),num,std::max(6.5f,R*.16f),ink);
                }
                face.line(a-12,b+R*.35f,a+12,b+R*.35f,12,0x040608);
            }else if(i==1){
                face.text(a-A*.56f,b-1,"0",font*.95f,ink);
                face.text(a+A*.49f,b-R*.32f,"+",font,ink);
                face.text(a+A*.49f,b+R*.32f,"-",font,ink);
            }else if(i==2){
                face.text(a,b+R*.4f,"MPH",font*.84f,mix(ink,0x6b8d99,.4f));
            }else if(i>=5){
                if(semicircle){
                    face.text(a-A*.58f,b-R*.18f,i==9?"C":"L",font*.9f,ink);
                    face.text(a+A*.58f,b-R*.18f,"H",font*.9f,ink);
                }
                if(twins){
                    face.text(a-A*.43f,b+R*.12f,"O",font,ink);
                    face.text(a+A*.43f,b+R*.12f,"F",font,ink);
                    for(int k=-18;k<=18;k++)radial(Tau*(.5f+k/96.f),.806f,.88f,1.8f,0xd65a43);
                }
            }
        }
    }
    void blit(U* image)const{
        for(int j=0;j<h;j++){
            if(y+j<0 || y+j>=H)continue;
            int l=std::max(lo[j],-x),r=std::min(hi[j],W-x);
            if(r>l)std::memcpy(image+(y+j)*W+x+l,pixels.data()+j*w+l,(r-l)*sizeof(U));
        }
    }
};
static Plate plates[2][6][10];
static void pointer(Canvas& canvas,const Panel& panel,int i){
    const Dial& p=location[panel.plane][slot(i)];
    const Hand& hand=panel.hands[i];
    float x=p.x*4+2.f,y=p.y*4+2.f;
    float phase=hand.angle*(Tau/2880);
    float u=hand.angle>=0?panel.aspect*p.r*std::sin(phase):float(hand.tipX-p.x);
    float v=hand.angle>=0?-p.r*std::cos(phase):float(hand.tipY-p.y);
    u*=4;v*=4;
    if(photo(panel.plane)){
        bool twins=panel.plane<2 && (i==6||i==8);
        auto &g=glass[panel.plane][twins?6:slot(i)];
        x=g.x+(twins?(i==6?4:-4):0);y=g.y;
        float span=std::max(.01f,std::hypot(u/panel.aspect,v));
        u=u/panel.aspect*(g.rx-9.f)/span;
        v=v*(g.ry-9.f)/span;
    }
    // In the Sabre, dial 3's first hand (ink 4) is the waypoint and
    // the second (ink 12) is heading. Keep the manual's two reds.
    bool waypoint=panel.plane==2 && i==3;
    U colour=hand.colour;
    if(colour==0xaa0000)colour=waypoint?0xc72324:0xe33932;
    if(panel.plane==2&&i==10&&colour==0xff5555)colour=0xff8175;
    if(colour==0x5555ff)colour=0x739afc;
    float width=waypoint?3.1f:4.3f;
    canvas.line(x-.17f*u+1,y-.17f*v+2,x+u+1,y+v+2,width+2,0x000000,.7f,2.6f);
    canvas.line(x-.16f*u,y-.16f*v,x+u,y+v,width,colour,1.f,1.55f);
    canvas.line(x+.82f*u,y+.82f*v,x+u,y+v,2.2f,mix(colour,0xfff5d5,.65f),1.f,1.25f);
}
static void hub(Canvas& canvas,float x,float y,float r){
    canvas.disk(x,y+.9f,r+1.15f,0x040608);
    canvas.disk(x,y,r,0x5e696e);
    canvas.disk(x-.45f,y-.6f,r-.7f,0xe6d5b4);
    canvas.disk(x,y,r-1.25f,0x3a4142);
    canvas.line(x-1,y+.7f,x+1,y-.7f,1.05f,0x080b0d);
}
// These switches are separate sprites, not hands in DIALINIT. The VGA
// patch is authoritative, including when only one of three lamps changes.
static void lens(Canvas& c,float x,float y,float r,bool isRed){
    U glass=isRed?0xf12816:0x91da43;
    c.disk(x,y+1,r+3,0x07090c);
    c.disk(x,y,r+1.9f,0x737471);
    c.disk(x,y-.6f,r+1,0x1c2326);
    for(int i=8;i>=1;i--){
        float k=i/8.f;
        c.disk(x,y+.13f*r,r*k,mix(0x120f0c,glass,1.10f-k*.74f));
    }
    c.disk(x-r*.25f,y-r*.32f,r*.39f,0xffffff,.27f);
    c.disk(x-r*.31f,y-r*.37f,r*.18f,0xfff8db,.91f);
}

// The 51_comp and 90_comp masks expose the same 21-column scrolling card.
// Accept a phase only if the entire card matches, including clipped letters
// at the edges. These five-bit column tests identify the four cardinal marks.
static int cardPhase(const U* src,int x,int y){
    constexpr unsigned identity[4][3]={{31,1,31},{31,21,17},{18,21,9},{31,8,31}};
    unsigned columns[21]={};
    for(int i=0;i<21;i++)for(int j=0;j<8;j++){
        U colour=src[(y+j)*320+x+i]&0xffffffu;
        if(colour==0xffffffu)columns[i]|=1u<<j;
        else if(colour!=0)return -1;
    }
    for(int phase=0;phase<64;phase++){
        int i=0;
        for(;i<21;i++){
            int n=(phase+i+55)&63,k=n&15;
            unsigned predicted=k<3?identity[n>>4][k]:0;
            if((k&3)==1)predicted|=0xc0u;
            if(columns[i]!=predicted)break;
        }
        if(i==21)return phase;
    }
    return -1;
}
static bool compassCard(Canvas& c,const U* src,int plane,const Panel* panel){
    if(plane!=0 && plane!=1)return false;
    int x=plane?219:131,y=plane?181:160;
    int phase=cardPhase(src,x,y);
    if(phase<0 && panel)phase=((2880-panel->heading)%2880)/45;
    // Each side of the instrument has its own two-pixel square lamp.
    bool lit[2]{};
    for(int i=0;i<2;i++){
        int offset=(y+10)*320+x+7+5*i;
        U colour=src[offset]&0xffffffu;
        if(colour!=0 && colour!=0xff5555u)continue;
        lit[i]=colour!=0;
        for(int step:{1,320,321})if((src[offset+step]&0xffffffu)!=colour)lit[i]=false;
    }
    int cx=(x+10)*4+2,cy=plane?746:642;
    float r=plane?46.f:53.f;
    if(photo(plane)){auto &g=glass[plane][11];cx=g.x;cy=g.y;r=std::min(float(g.ry),g.rx/1.08f);}
    int radius=int(r)+1;
    for(int j=-radius;j<radius;j++)for(int i=-radius-5;i<radius+5;i++){
        float a=(i+.5f)/1.08f,b=j+.5f;
        float d=r-std::sqrt(a*a+b*b);
        if(d<=0)continue;
        float light=sat(.44f-.37f*(a+1.3f*b)/r);
        U body=mix(0x0b1015,0x3a4144,light);
        U rim=mix(0x121518,0xc7bdab,light);
        body=mix(body,0x030609,sat(6-d));
        body=mix(body,rim,sat(1.45f-std::abs(d-3.f)));
        U& out=c.data[(cy+j)*c.w+cx+i];
        out=mix(out,body,sat(d));
    }
    c.text(cx,cy-(plane?31.f:25.f),"HDG",plane?8.f:10.4f,0xbcb7a8);
    // A local canvas clips the outgoing letter and the incoming one to the
    // original aperture. One step of the tape is exactly four output pixels.
    constexpr int width=84,height=35;
    U pixels[height*width];
    Canvas tape{pixels,width,height};
    for(int j=0;j<height;j++)for(int i=0;i<width;i++){
        float reflection=std::abs(i+.5f-34.f)/48.f;
        pixels[j*width+i]=mix(0x202b31,0x030609,.9f*reflection*reflection+.2f*j/height);
    }
    for(int k=-3;phase>=0 && k<=6;k++){
        float pos=42.f+(16*k-phase)*4.f;
        if(pos>=-6 && pos<=width+6){
            char label[]={"NESW"[(k+4)&3],0};
            tape.text(pos,11,label,15.2f,0xfff3d0,1.14f);
        }
        for(int step=0;step<4;step++){
            float mark=pos+16*step;
            if(mark>=0 && mark<width)
                tape.line(mark,step?26.f:22.f,mark,33.f,step?1.65f:2.35f,0xe6dbc0);
        }
    }
    int top=photo(plane)?cy-(plane?19:6):y*4-2;
    for(int j=0;j<height;j++)for(int i=0;i<width;i++){
        int sx=cx+i-width/2,sy=top+j;
        float u=(sx+.5f-cx)/1.08f,v=sy+.5f-cy;
        if(u*u+v*v>(r-3.f)*(r-3.f))continue;
        float edge=sat(std::min(i,width-1-i)/6.f);
        c.data[sy*c.w+sx]=mix(0x030509,pixels[width*j+i],.55f+.45f*edge);
    }
    c.line(cx-30,top+height,cx+30,top+height,1.5f,0x928b7b);
    c.line(cx,top+height+9,cx,top+height-3,7.f,0xffba53,1.f,1.f);
    for(int i=0;i<2;i++){
        float lx=cx+(i?11.f:-11.f),ly=top+height+10.f;
        c.disk(lx,ly,4.9f,0x030407);
        c.disk(lx,ly,3.65f,lit[i]?0xe13b2e:0x361c17);
        if(lit[i])c.disk(lx-.75f,ly-.95f,1.75f,0xffc196);
    }
    return true;
}
// The gunsight base and the two small MiG-21 instruments are painted in
// the original art. Read their coloured marks without importing VGA rims.
static void auxiliary(Canvas& c,const U* src,int plane){
    auto ink=[&](int x,int y){return src[320*y+x]&0xffffffu;};
    if(plane==0){
        int a=637,b=490;
        for(int i=-86;i<=86;++i){
            float x=i*.01f;
            auto pt=[&](float radius,U colour,float width){
                float v=b-radius*std::cos(x);
                if(v<444.f)c.disk(a+radius*1.21f*std::sin(x),v,width,colour);
            };
            pt(66,0x174555,3.f);pt(69,0x84c8e4,1.85f);
        }
        for(int y=96;y<=106;++y)for(int x=137;x<181;++x){
            auto colour=ink(x,y);
            if(colour==0xaa00aa||colour==0xaa0000||colour==0xe7db00||colour==0x518600)
                c.disk(x*4+2,y*4+2,2.4f,colour);
        }
        // The gold diagonal crosses the lower opening.
        int mx=0,my=0;
        for(int y=96;y<=111 && !mx;++y)for(int x=137;x<181;++x)
            if(ink(x,y)==0xc79a41 || ink(x,y)==0xe3b665){mx=x*4+2;my=y*4+2;break;}
        if(mx){
            int x0=637+(mx-637)*(459-444)/std::max(1,459-my);
            c.line(x0,442,mx,my,9.f,0x66401b,1.f,4.f);
            c.line(x0,441,mx,my,5.f,0xf5cf88,1.f,2.f);
            c.line(x0,440,mx,my,2.2f,0xfff1d2,1.f,1.f);
        }
    }
    if(plane!=5)return;
    auto meter=[&](int x,int y,int r,int a,int b,float radius,U mark,U colour){
        c.disk(a,b,radius,0x0a0c0f);
        for(int k=0;k<12;++k){
            float phi=k*(Tau/12),u=radius*std::sin(phi),v=radius*std::cos(phi);
            c.line(a+.75f*u,b+.75f*v,a+.88f*u,b+.88f*v,1.6f,0xbdb6a5);
        }
        int dx=0,dy=0;
        for(int j=-r;j<=r;++j)for(int i=-r;i<=r;++i)
            if(ink(x+i,y+j)==mark){dx+=i;dy+=j;}
        if(dx||dy){
            float k=radius*.78f/std::sqrt(float(dx*dx+dy*dy));
            c.line(a,b,a+dx*k,b+dy*k,3.2f,colour,1,1.5f);
        }
        hub(c,a,b,3.1f);
    };
    meter(105,88,7,421,355,31.f,0xb65500,0xe8984b);
    meter(84,102,6,334,409,24.f,0x00aa00,0x8bd974);
}
// Preserve the game's own return positions and colours. Only the glass
// and empty phosphor are modelled. There are no synthetic radar contacts.
static void displays(Canvas& c,const U* src,int plane){
    if(plane<4)return;
    auto scope=[&](int x,int y,int r,int a,int b,int rx,int ry,bool green){
        // The Phantom uses green phosphor when on, black glass when
        // off and a single green reference mark even with power off.
        // Decide from the interior, never from a single return.
        const bool phantom=plane==4&&!green;
        int lit=0;
        if(phantom)for(int j=-6;j<=6;++j)for(int i=-6;i<=6;++i)
            lit+=(src[(y+j)*320+x+i]&0xffffffu)==0x00aa00u;
        const bool powered=phantom&&lit>84;
        for(int j=-ry;j<ry;++j)for(int i=-rx;i<rx;++i){
            float u=(i+.5f)/rx,v=(j+.5f)/ry,gap=(1-u*u-v*v)*ry*.5f;
            if(gap<=0)continue;
            int sx=int(std::round(u*r)),sy=int(std::round(v*r));
            U game=src[(y+sy)*320+x+sx]&0xffffffu;
            U colour=green?mix(0x031306,0x0c9223,.25f+gap/ry-.18f*v)
                          :mix(0x030609,0x29302f,.15f-.28f*v-.1f*u);
            if(phantom){
                // 4_RADAR.MSK spans 25 rows and 489 samples. Use its
                // half-pixel boundary for the returns. Continue the
                // backing colour to the smooth circular rim outside it.
                if(powered)colour=0x00aa00;
                if(sx*sx+sy*sy<=r*r+r && (powered||game))colour=game;
            }else if(game && (green?game!=0x00aa00:game!=0x284100) && sx*sx+sy*sy<=r*r)
                colour=game;
            colour=mix(colour,0xd0e9f8,.08f*sat(-u*.6f-v-.12f));
            U& p=c.data[(b+j)*c.w+a+i];
            p=mix(p,colour,sat(gap));
        }
    };
    if(plane==4){
        if(photo(plane)){scope(160,125,12,642,502,50,50,false);scope(230,149,8,924,600,35,35,true);}
        else{scope(160,125,12,640,500,61,52,false);scope(230,149,8,920,596,46,41,true);}
    }else{
        if(photo(plane)){scope(177,175,16,709,698,72,70,false);scope(210,162,8,844,654,37,37,true);}
        else{scope(177,175,16,708,700,84,73,false);scope(210,162,8,840,648,47,41,true);}
    }
}

// Register the moving handles with the slots in each photograph. The
// polished knobs and texture on the stems come from that panel's art.
static void levers(Canvas& c,const Panel& panel){
    const auto& art=cockpit::all[panel.plane].photo;
    auto texel=[&](int x,int y){return art[y*W+x]&0xffffffu;};
    // Darkened alloy surrounds keep the aperture sealed at both detents.
    auto plate=[&](int x,int y,int w,int h){
        for(int j=0;j<h;++j)for(int i=0;i<w;++i){
            int u=std::min(i,w-i-1),v=std::min(j,h-j-1);
            float a=float(std::max(0,9-u)),b=float(std::max(0,9-v));
            float d=9-std::sqrt(a*a+b*b);
            if(d<=0)continue;
            U& p=c.data[(y+j)*W+x+i];
            U hardware=texel(x+i,y+j);
            float patina=(((hardware>>8)&255)-128.f)/255.f;
            float grain=float((i*773u+j*2137u+i*j*11u)%67u)/67.f-.5f;
            U metal=mix(0x100f0e,0x625d55,.56f-.38f*j/h+.07f*patina+.14f*grain);
            if(d<4)metal=mix(0x080808,0x9b9281,sat(1.1f-std::abs(d-2.f)));
            p=mix(p,metal,sat(d));
        }
        for(int u:{x+9,x+w-9})for(int v:{y+9,y+h-9}){
            c.disk(u,v,4.2f,0x090706);c.disk(u,v-1,3.5f,0x796d5b);
            c.line(u-2,v-3,u+2,v+1,1.4f,0x191513);
            c.line(u-2,v-4,u+2,v,1.f,0xbeb29b);
        }
    };
    auto slot=[&](int x,int y,int a,int b){
        c.line(x,y,a,b,26,0x0b0b0a);
        c.line(x,y,a,b,23,0x7a6952);
        c.line(x,y,a,b,20,0xc0b097);
        c.line(x,y,a,b,18,0x271f19);
        c.line(x,y+1,a,b+1,15,0x080807);
        c.line(x+3,y+3,a+3,b,1.6f,0x433326);
    };
    auto rod=[&](int x,int y,int a,int b){
        c.line(x+3,y+2,a+3,b+2,15,0x090705,.74f);
        c.line(x,y,a,b,14,0x171109);
        c.line(x-1,y,a-1,b,11,0x493520);
        c.line(x-2,y,a-2,b,6,0x937652);
        c.line(x-3,y,a-3,b,1.8f,0xfce1af);
    };
    auto cap=[&](int x,int y,int u,int v,int radius,int width){
        for(int j=-radius;j<=radius;++j)for(int i=-width-radius;i<=width+radius;++i){
            int k=std::max(0,std::abs(i)-width);
            float alpha=sat(radius-std::sqrt(float(k*k+j*j)));
            auto& p=c.data[(y+j)*W+x+i];
            p=mix(p,texel(u+i,v+j),alpha);
        }
    };
    if(panel.plane==3){
        plate(184,670,211,129);
        for(int i=0;i<3;++i){
            bool on=panel.flags&(i==0?8:i==1?2:4);
            int x=209+64*i,y=on?767:697;
            slot(x+18,714,x+18,751);
            rod(x+18,733,x,y);
            cap(x,y,x,695,17,0);
            c.text(x+32,686,i==0?"BR":i==1?"FL":"GR",9,0xdcd3b8);
        }
        return;
    }
    plate(0,695,189,105);
    for(int i=0;i<2;++i){
        bool on=panel.flags&(2<<i);
        int x=58+i*84,a=on?x-12:x,y=on?759:720;
        slot(x+16,726,x,764);
        rod(x+8,750,a,y);
        cap(a,y,x,720,15,18);
        c.text(x,786,i?"GRS":"FLP",10,0xe9d9b8);
    }
    int y=panel.flags&8?751:661;
    plate(230,635,63,139);slot(263,670,263,745);rod(263,710,251,y);
    cap(251,y,251,660,13,0);
    c.text(262,785,"BRK",10,0xe9d9b8);
}
static void switches(Canvas& c,const Panel& panel){
    bool finish=photo(panel.plane);
    auto lamp=[&](int x,int y,int px,int py,unsigned mask){
        lens(c,finish?px:4*x+2,finish?py:4*y+2,10.4f,panel.flags&mask);
    };
    switch(panel.plane){
    case 0:
        lamp(70,186,285,746,4);lamp(89,186,361,746,2);lamp(108,186,438,746,8);break;
    case 1:
        lamp(180,182,723,728,2);lamp(192,182,771,728,8);lamp(204,182,819,728,4);
        for(int x:{180,192,204})c.text(x*4+2,764,x==180?"FLP":x==192?"BRK":"GRS",11.4f,0xe2d7bb,1.12f);
        break;
    case 2:
        if(finish){levers(c,panel);break;}
        c.line(5,749,136,749,93,0x080d12);
        c.line(5,749,136,749,88,0x2e3130);
        c.line(5,749,136,749,84,0x141819);
        for(int x:{44,128}){
            c.line(x+17,715,x-15,757,21,0x424a4b);
            c.line(x+17,715,x-15,757,15,0x080b0e);
            bool deployed=panel.flags&(x==44?2:4);
            float a=x+(deployed?-14:14),b=deployed?754.f:717.f;
            c.line(a-20,b,a+20,b,26,0x200d0a);
            c.line(a-20,b,a+20,b,22,0x8f1e14);
            c.line(a-20,b-3,a+20,b-3,14,0xe14525);
            c.line(a-20,b-6,a+20,b-6,3,0xffbc85);
            c.text(x,778,x==44?"FLP":"GRS",10,0xe4dbc4);
        }
        {
            float x=246,y=panel.flags&8?774.f:658.f;
            c.line(255,658,255,775,41,0x141719);
            c.line(255,658,255,775,37,0x514b40);
            c.line(255,658,255,775,32,0x111315);
            c.line(255,716,x,y,8,0x494d50);
            c.line(254,716,x-1,y,3,0xb1ac98);
            lens(c,x,y,11,true);
        }
        break;
    case 3:
        if(finish){levers(c,panel);break;}
        for(int x:{52,68,84}){
            bool lower=panel.flags&(x==52?8:x==68?2:4);
            float a=4*x+2,b=lower?752.f:698.f;
            c.line(a+8,700,a+8,756,57,0x181c23);
            c.line(a+8,700,a+8,756,52,0x394049);
            c.line(a+8,700,a+8,756,48,0x151a20);
            c.line(a+13,706,a+13,747,15,0x06080b);
            c.disk(a+13,727,9,0x656f71);
            c.line(a+13,727,a,b,10,0x0a0c10);
            c.line(a+12,727,a-1,b,5,0xc2c0b8);
            lens(c,a,b,17,true);
            c.text(a+8,783,x==52?"BR":x==68?"FL":"GR",10,0xe4dbc4);
        }
        break;
    case 4:
        lamp(26,172,106,688,4);lamp(36,172,146,688,4);lamp(46,172,187,688,4);
        lamp(44,183,181,732,2);lamp(44,193,181,771,8);
        // The throttle lamp is switched at image offset 1D50h.
        if(panel.flags&1){
            c.line(912,665,932,665,10,0x1b5429);
            c.line(912,664,932,664,6,0x72ff75);
        }
        break;
    case 5:
        lamp(202,134,813,538,2);lamp(218,134,875,538,8);lamp(234,134,938,538,4);
        // Same live afterburner bit as the F-4, but a two-colour lens
        // above the MiG's thrust gauge. Full dry thrust remains green.
        lamp(245,147,980,590,1);
        if(finish){
            c.text(813,512,"FLP",10,0xe9d2a9);
            c.text(875,512,"BRK",10,0xe9d2a9);
            c.text(938,512,"GRS",10,0xe9d2a9);
        }
        break;
    }
}
static void paint(Canvas& canvas,int plane,const Panel* panel){
    for(int i=0;i<10;i++){
        if(!location[plane][i].r || (plane<2 && i==8))continue;
        bool twins=plane<2 && i==6,compass=plane==2 && i==3;

        auto& face=plates[photo(plane)][plane][i];
        if(!face.w)face.make(plane,i);
        face.blit(canvas.data);
        if(!panel)continue;
        if(i==0 && panel->thousands>=0 && panel->thousands<1000){
            int n=panel->thousands;
            char digits[]={char('0'+n/100),char('0'+n/10%10),char('0'+n%10),0};
            canvas.text(face.cx,face.cy+(face.ry-9)*.35f,digits,9.7f,0xffe4ab,1.12f);
        }
        pointer(canvas,*panel,i);
        if(compass)pointer(canvas,*panel,10);
        if(twins)pointer(canvas,*panel,8);
        if(twins){
            hub(canvas,face.cx-4.f,face.cy,3.f);
            hub(canvas,face.cx+4.f,face.cy,3.f);
        }else hub(canvas,face.cx,face.cy,face.ry>50.f?4.45f:3.85f);
    }
}
} // namespace airgauges

static void gaugeStart(){
    using namespace airgauges;
    updates=0;anglePlane=-1;
    static constexpr uint16_t ips[]={0x18e8,0x187e};
    retro_yinstruments_watch(ips,2);
    retro_yinstruments_set(observe);
}
static int gaugePass(const uint32_t* original,uint32_t* scaled,int w,int h){
    using namespace airgauges;
    if(w!=320 || h!=200 || !original || !scaled)return 0;
    int id=cockpitId(),plane=0;
    while(plane<6 && aircraft[plane]!=id)++plane;
    if(plane==6)return 0;
    bool gallery=inGallery();
    unsigned mask=0;
    const Panel* panel=gallery?nullptr:airgauges::select(original,plane,mask);

    Canvas canvas{scaled,W,H};
    paint(canvas,plane,panel);
    compassCard(canvas,original,plane,panel);
    if(!panel)return 0;
    auxiliary(canvas,original,plane);
    displays(canvas,original,plane);
    airgauges::switches(canvas,*panel);
    return plane<2?8:count(plane);
}
