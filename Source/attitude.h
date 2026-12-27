// Flight Deck, GPL-2.0-or-later. Include after gauges.h.
// The two propeller aircraft present a moving line behind a fixed index.
// The four jets present a two-colour ball. Neither needs a second simulation.
#pragma once
namespace airattitude {
using airgauges::Canvas;
using airgauges::U;
using airgauges::mix;
using airgauges::sat;
struct Window {int id,x,y,r,area;};
constexpr Window apertures[]={
    {51,176,160,11,0}, {90,122,148,13,0}, {86,201,179,12,489},
    {15,160,145,10,333}, {4,161,157,11,421}, {21,107,158,12,489}
};
struct Boundary {float nx,ny,offset;};

// Least squares over the midpoints of every sky/ground transition gives
// the visible horizon, even vertical or inverted. Direction is determined
// from the two sides' colours. Reject incomplete or overpainted indicators.
static bool readBall(const Window& w,const U* src,Boundary& result){
    auto side=[&](int x,int y){
        U colour=src[(w.y+y)*320+w.x+x]&0xffffffu;
        return colour==0x5555ffu?-1:colour==0xaa5500u?1:0;
    };
    int blue=0,brown=0,n=0;
    float dx=0,dy=0,sx=0,sy=0,sxx=0,syy=0,sxy=0;
    auto crossing=[&](float x,float y){
        n++;sx+=x;sy+=y;sxx+=x*x;syy+=y*y;sxy+=x*y;
    };
    for(int y=-w.r;y<=w.r;y++)for(int x=-w.r;x<=w.r;x++){
        int c=side(x,y);
        if(!c)continue;
        if(c>0)++brown;else ++blue;
        dx+=x*c;dy+=y*c;
        if(x<w.r && side(x+1,y)==-c)crossing(x+.5f,y);
        if(y<w.r && side(x,y+1)==-c)crossing(x,y+.5f);
    }
    if(blue+brown!=w.area)return false;
    if(!blue || !brown){result={0,0,blue?100.f:-100.f};return true;}
    if(n<4)return false;
    float angle=.5f*std::atan2(2.f*(sxy-sx*sy/n),(sxx-syy)-(sx*sx-sy*sy)/n);
    float nx=-std::sin(angle),ny=std::cos(angle);
    if(nx*dx+ny*dy<0){nx=-nx;ny=-ny;}
    float offset=(sx*nx+sy*ny)/n;
    for(int y=-w.r;y<=w.r;y++)for(int x=-w.r;x<=w.r;x++){
        int c=side(x,y);
        if(c && (x*nx+y*ny-offset)*c < -1.35f)return false;
    }
    result={nx,ny,offset};
    return true;
}

static bool readLine(const Window& w,const U* src,Boundary& result){
    float xx=0,xy=0,yy=0,sx=0,sy=0;
    int n=0;
    for(int y=-w.r;y<=w.r;y++)for(int x=-w.r;x<=w.r;x++){
        if((src[(w.y+y)*320+w.x+x]&0xffffffu)!=0xff5555u)continue;
        ++n;xx+=x*x;xy+=x*y;yy+=y*y;sx+=x;sy+=y;
    }
    // The fixed metal stem can hide nearly half the line at steep bank.
    if(n<w.r/2 || n>w.r*2+2)return false;
    float a=.5f*std::atan2(2*xy,xx-yy);
    float nx=-std::sin(a),ny=std::cos(a);
    float residual=nx*nx*xx+ny*ny*yy+2*nx*ny*xy;
    if(residual>n*.8f)return false;
    result={nx,ny,std::clamp((nx*sx+ny*sy)/n,-.5f,.5f)};
    return true;
}

static void render(const Window& w,const Boundary& edge,Canvas& c){
    bool jet=w.area!=0;
    float a=4*w.x+2.f,b=4*w.y+2.f;
    float radius=4*w.r+2.f;
    float outer=radius+(jet?4.f:5.f);
    float aspect=jet?1.05f:1.08f;
    int plane=cockpit::chosen;
    if(unsigned(plane)<6 && airgauges::photo(plane)){
        const auto& g=airgauges::glass[plane][10];
        a=float(g.x);b=float(g.y);
        outer=float(g.ry);radius=outer-3.f;aspect=float(g.rx)/g.ry;
    }
    int mx=int(std::ceil(outer*aspect)),my=int(std::ceil(outer));
    for(int j=-my;j<my;j++)for(int i=-mx;i<mx;i++){
        float x=(i+.5f)/aspect,y=j+.5f;
        float r=std::sqrt(x*x+y*y);
        if(r>outer)continue;
        float l=(.42f*x+.89f*y)/radius;
        float dist=(x*edge.nx+y*edge.ny)-(radius/(w.r+.5f))*edge.offset;
        U col;
        if(jet){
            col=mix(0x336ab7u,0xaa592du,sat(.5f+dist));
            col=mix(col,0xf7ead6,sat(1.36f-std::abs(dist))*.94f);
        }else{
            col=mix(0x17212c,0x070d13,sat(.35f+l));
            col=mix(col,0xff5244,sat(2.24f-std::abs(dist)));
        }
        col=mix(col,0x070c12,.19f*sat(l+.4f)+.42f*sat((r-radius*.78f)/(.22f*radius)));
        col=mix(col,0xbeddf5,.19f*sat(-l-.26f));
        if(r>radius-1.f){
            U rim=mix(0x080b0f,0x87939a,sat(.35f-l*.45f));
            float d=outer-r;
            U steel=mix(0x06090c,rim,sat(1.6f-std::abs(d-2.f)));
            col=mix(col,steel,sat(r-radius+1.f));
        }
        U& dest=c.data[(int(b)+j)*c.w+int(a)+i];
        dest=mix(dest,col,sat(outer-r));
    }
    for(int i=-3;i<=3;i++){
        float angle=i*airgauges::Tau/24.f;
        float x=std::sin(angle)*radius*aspect,y=-std::cos(angle)*radius;
        float len=(i%2==0?.84f:.9f);
        c.line(a+x*len,b+y*len,a+x*.962f,b+y*.962f,1.6f,0xf4e8ce);
    }
    if(jet){
        for(int sign:{-1,1}){
            float x=a+sign*radius*.26f;
            c.line(a+sign*radius*.69f,b+1,x,b+1,4.8f,0x17212b);
            c.line(x,b+1,x,b+radius*.16f,4.8f,0x17212b);
            c.line(a+sign*radius*.69f,b,x,b,2.3f,0xffdf86);
            c.line(x,b,x,b+radius*.14f,2.3f,0xffdf86);
        }
        c.disk(a,b,3.5f,0x111920);c.disk(a,b,1.9f,0xffdc75);
    }else{
        c.line(a,b+radius*.88f,a,b,19.f,0x14191e,1.f,6.f);
        c.line(a,b+radius*.88f,a,b,16.f,0x667178,1.f,4.f);
        c.line(a-5,b+radius*.88f,a-1,b,4.f,0xdce0d5,1.f,1.f);
        c.disk(a,b,5.4f,0x161d23);c.disk(a,b,3.7f,0xe0d8c2);
    }
}
}
static int attitudePass(const uint32_t* src,uint32_t* dst,int w,int h){
    if(w!=320 || h!=200 || !src || !dst || inGallery())return 0;
    for(const auto& window:airattitude::apertures)if(window.id==cockpitId()){
        airattitude::Boundary edge{};
        bool valid=window.area ? airattitude::readBall(window,src,edge)
                               : airattitude::readLine(window,src,edge);
        // The fixed metal stem can hide the propeller aircraft's red line.
        // Hold the last measured slope across that small blind spot.
        static airattitude::Boundary held{};
        static int prior=0;
        static unsigned seen=0;
        if(airgauges::updates<seen || prior!=window.id)held={};
        prior=window.id;seen=airgauges::updates;
        if(valid)held=edge;
        else if(held.nx || held.ny || held.offset)edge=held;
        else return 0; // No measurement yet, leave the unpowered glass.
        airgauges::Canvas surface{dst,1280,800};
        airattitude::render(window,edge,surface);
        return 1;
    }
    return 0;
}
