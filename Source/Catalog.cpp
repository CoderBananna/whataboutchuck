// Flight Deck asset browser. GPL-2.0-or-later.
// Read-only, offline contact sheets for the launcher's asset explorer.
// Run with the installed game directory as the working directory.
#include "CatalogMesh.h"
#include "world.h"
#include "traffic.h"
#include "cockpits.h"
#include "groundart.h"
#include "ordnance.h"
#include <filesystem>
#include <iostream>
#include <map>
#include <limits>

namespace catalogue {
namespace fs=std::filesystem;
using RGB=uint32_t;
using Pixels=std::vector<RGB>;
using vc::Face;
using vc::Point;
using Faces=std::vector<Face>;

struct Item {
    std::string id,group,name,description;
    int views,levels;
    unsigned model=0;          // descriptor in the original disk release
    int variation=-1;          // weapon finish or cockpit plate
    unsigned offset=0;         // artwork in 2A.LIB
};
std::vector<Item> items(){
    std::vector<Item> result;
    struct Type {const char* id;unsigned model;const char* name;};
    constexpr Type aircraft[]={
        {"p51",0x8ffc,"P-51D Mustang"},{"fw190",0x6bbe,"FW 190A"},
        {"f86",0x61c0,"F-86E Sabre"},{"mig15",0x801e,"MiG-15"},
        {"f4",0x5ab2,"F-4E Phantom II"},{"mig21",0x8770,"MiG-21MF Fishbed"},
        {"b17",0xa552,"B-17E Flying Fortress"},{"b29",0x4e80,"B-29 Superfortress"},
        {"b52",0x4ed0,"B-52D Stratofortress"},{"f105",0x5a62,"F-105D Thunderchief"},
        {"l5",0x76ec,"L-5 Sentinel"},{"me109",0x785a,"Me 109E"},
        {"me110",0x7e3e,"Me 110B"},{"me163",0x7ede,"Me 163B Komet"},
        {"me262",0x7f7e,"Me 262A Schwalbe"},{"mig17",0xaed6,"MiG-17F Fresco"},
        {"p47",0x8fac,"P-47D Thunderbolt"},{"yak9",0xa502,"Yak-9"}
    };
    auto source=[](std::string id){
        for(auto& c:id)c=char(std::toupper(static_cast<unsigned char>(c)));
        return id+".PNT";
    };
    for(auto a:aircraft)
        result.push_back({a.id,"Aircraft",a.name,source(a.id)+"   /   Original mesh at VGA scale, high resolution and Flight Deck paint.",8,3,a.model});
    for(int i=0;i<6;++i){
        auto a=aircraft[i];
        result.push_back({std::string("pit-")+a.id,"Cockpits",a.name,
            std::to_string(cockpit::planes[i].id)+"V.PIC   /   Static cockpit plates. Instruments are added in flight.",1,3,0,i});
    }
    constexpr Type ground[]={
        {"bridge",0x4f20,"Bridge"},{"truck",0xa0fe,"Supply truck"},{"sam",0x9aaa,"SAM battery"},
        {"hangar",0x740e,"Hangar"},{"tower",0x9fbc,"Control tower"},{"strip",0x9e6c,"Runway"},
        {"airport",0x4d00,"Airfield outline"},{"revet",0x97dc,"Revetment"},
        {"build",0x4f70,"Industrial buildings"},{"factory",0x6ae4,"Factory"},{"city",0x50f0,"City"},
        {"urban",0xa14e,"Village / 1"},{"urban2",0xa328,"Village / 2"},
        {"rural",0x9974,"Fields / 1"},{"rural2",0x9a0e,"Fields / 2"},
        {"trees",0xa00c,"Trees"},{"hedge",0x745e,"Hedgerow"},
        {"river",0x985c,"River"},{"road",0x98e8,"Road"},
        {"mountain",0x8ef6,"Mountain / 1"},{"mount2",0x8e22,"Mountain / 2"}
    };
    for(auto a:ground){
        bool painted=a.model!=0x4d00&&a.model!=0x6ae4;
        result.push_back({a.id,"Scenery",a.name,source(a.id)+(painted?
            "   /   Original geometry with the in-flight material mapping.":
            "   /   Original geometry without a dedicated Flight Deck material."),8,painted?3:2,a.model});
    }
    for(int i=0;i<3;++i){
        static constexpr const char* ids[]={"aim9","aim7","atoll"};
        static constexpr const char* names[]={"AIM-9 Sidewinder","AIM-7 Sparrow","AA-2 Atoll"};
        result.push_back({ids[i],"Weapons",names[i],"HELL.PNT   /   The game shared one missile mesh. Flight Deck models this store separately.",8,3,0x74ae,i});
    }
    constexpr Type extras[]={
        {"bullet",0x4fc0,"Tracer"},{"flare",0x6b34,"Flare"},{"hells",0x765c,"Missile at distance"},
        {"canopy",0x5030,"Jettisoned canopy"},{"eject1",0x5334,"Bailout / 1"},{"eject2",0x5578,"Bailout / 2"},
        {"eject3",0x55c8,"Bailout / 3"},{"eject4",0x5618,"Bailout / 4"},
        {"crater",0x52a2,"Impact crater"},{"cloud",0x51f6,"Cloud cluster"},{"smoke",0x9afa,"Smoke puffs"},
        {"spheres",0x9b7e,"Sphere field"},{"sun",0x9f4e,"Sun"}
    };
    for(auto a:extras)result.push_back({a.id,a.model==0x4fc0||a.model==0x6b34||a.model==0x765c?"Weapons":"Scenery",
        a.name,source(a.id)+"   /   Original object, shown in isolation.",a.model==0x9f4e?1:8,2,a.model});
    constexpr Type details[]={
        {"sam-missile",0x9aaa,"SAM site marker"},{"sam-rail",0x9aaa,"SAM launch rail"},
        {"build-store",0x4f70,"Warehouse"},{"build-block",0x4f70,"Industrial block"},
        {"urban-house",0xa14e,"Farmhouse"},{"trees-single",0xa00c,"Single tree"}
    };
    for(auto a:details){
        auto base=std::string(a.id).substr(0,std::string(a.id).find('-'));
        result.push_back({a.id,"Scenery",a.name,source(base)+"   /   Close-up of one component of the site.",8,3,a.model});
    }
    constexpr Type shadows[]={
        {"p51sh",0x9720,"P-51D"},{"fw190sh",0x736e,"FW 190A"},{"f86sh",0x6a36,"F-86E"},
        {"mig15sh",0x86c2,"MiG-15"},{"f4sh",0x6116,"F-4E"},{"mig21sh",0x8d84,"MiG-21MF"},
        {"b17sh",0x4dd6,"B-17E"},{"l5sh",0x773c,"L-5"},{"me110sh",0x7e8e,"Me 110B"},
        {"me163sh",0x7f2e,"Me 163B"},{"me262sh",0x7fce,"Me 262A"},{"ejectsh",0x599e,"Parachute"}
    };
    for(auto a:shadows)
        result.push_back({a.id,"Artwork",std::string("Shadow / ")+a.name,
            source(a.id)+"   /   Low-cost silhouette for the original ground shadow.",8,2,a.model});
    constexpr Type plates[]={
        {"film",0x40c9c,"Film recorder"},{"planes0",0x57d3,"Aircraft sheet / 1"},{"planes1",0x7a90,"Aircraft sheet / 2"},
        {"largev",0xe898,"Large portraits"},{"smallv",0x14f02,"Small portraits"},
        {"miscv",0x19d04,"Instrument artwork"},{"insigv",0x9b62,"Insignia"}
    };
    result.push_back({"title","Artwork","Title card","CREDV.PIC   /   Original VGA card, filtered enlargement and Flight Deck replacement.",1,3});
    for(auto a:plates)result.push_back({a.id,"Artwork",a.name,std::string(a.id)+".pic   /   VGA artwork from 2A.LIB.",1,1,0,-1,a.model});
    return result;
}

struct Geometry {
    Faces faces;
    Pixels skin;
    bool terrain=false,shadow=false;
};
using Palette=std::array<RGB,256>;
Palette palette(){
    auto bytes=points("palette");
    require(bytes.size()==768);
    Palette rgb{};
    for(unsigned i=0;i<256;i++)
        for(unsigned c=0;c<3;++c)rgb[i]=rgb[i]*256+((bytes[3*i+c]&63)*255/63);
    return rgb;
}

// A disc record has one model point and a radius, not a polygon. The camera
// constructs it facing the viewer, even when the object is turned around.
void disc(Face& f,Point centre,float radius){
    f.texture=-1;
    centre.u=radius;
    f.points.push_back(centre);
}
struct View {
    float s,c,t,u;
    explicit View(int view,bool terrain,bool shadow=false){
        constexpr float degree=.0174532925199433f;
        float yaw=(61.f+45.f*view)*degree,tilt=(terrain?31.f:24.f)*degree;
        if(shadow){yaw=view*45.f*degree;tilt=90.f*degree;}
        s=std::sin(yaw);c=std::cos(yaw);t=std::sin(tilt);u=std::cos(tilt);
    }
    Point rotate(Point p)const{
        float x=-c*p.x-s*p.z,z=c*p.z-s*p.x;
        return {x,p.y*u-z*t,p.y*t+z*u,p.u,p.v};
    }
    bool facing(Point a,Point b,Point v)const{
        a=rotate(a);b=rotate(b);v=rotate(v);
        return (b.x-a.x)*(v.y-a.y)-(v.x-a.x)*(b.y-a.y)>=0;
    }
};

Geometry model(const Item& item,bool paint,int view){
    Geometry g;
    if(item.model==0x74ae&&paint){
        ordnance::missile(g.faces,item.variation,[](Point p){return p;});
        return g;
    }
    const std::string id=item.model==0x74ae?"hell":item.id.substr(0,item.id.find('-'));
    auto image=MeshArchive().records(),pnt=points(id+".PNT");
    auto pal=palette();
    constexpr unsigned ds=0x3bd60;
    unsigned descriptor=ds+item.model;
    auto page=word(image,descriptor+38)*16;
    if(!page)page=ds;
    int level=word(pnt,8)?2:word(pnt,6)?1:0;
    unsigned start=word(pnt,4+level*2),end=word(pnt,10+level*2),colours=word(pnt,16+level*2);
    unsigned address=page+word(image,descriptor+20+level*2);
    unsigned name=page+word(image,descriptor+34);
    require(name+id.size()<image.size()&&!std::memcmp(image.data()+name,id.c_str(),id.size()+1),
            "The model name does not match the disk release.");
    unsigned count=image.at(address),nv=image.at(address+1);
    require(start>=28&&end<=pnt.size()&&end==start+6*nv&&nv&&(!colours||colours+count<=pnt.size()));
    std::vector<Point> vertices;
    for(unsigned i=start;i<end;i+=6){
        auto coord=[&](unsigned p){return float(int16_t(word(pnt,p)));};
        vertices.push_back({coord(i),coord(i+2),coord(i+4)});
    }
    const traffic::Aircraft* plane=nullptr;
    if(item.group=="Aircraft"||id=="truck"){
        traffic::load();
        for(auto& p:traffic::planes)if(p.name==id)plane=&p;
        require(plane&&plane->levels[level].vertices.size()==nv&&plane->levels[level].faces==count);
        if(paint&&id=="truck")vertices=plane->levels[level].vertices;
        if(paint&&plane->texture>0)
            require(readPanelImage("Skins",id,g.skin,512,512),"Aircraft skin unavailable.");
    }
    g.terrain=item.group=="Scenery"&&item.levels==3;
    g.shadow=item.group=="Artwork";
    View camera(view,g.terrain,g.shadow);
    unsigned cursor=address+14;
    // Both sides of a wing can use the same control plane but different
    // triangulation. Find paired faces before deciding which side is visible.
    std::map<unsigned,unsigned> senses;
    for(unsigned i=0,p=cursor;i<count;++i){
        unsigned type=image.at(p)&7;
        if(type==4)break;
        if(type==0)senses[word(image,p+1)]|=1u<<((image[p]>>3)&1);
        p+=type==3?8:type==1?7:7+image.at(p+6);
    }
    for(unsigned n=0;n<count;n++){
        require(cursor+8<=image.size());
        auto r=image.data()+cursor;
        unsigned type=r[0]&7;
        if(type==4&&id=="airport")break; // terminal annotation
        unsigned size=type==0?r[6]:type==1?2:1;
        unsigned first=type==1?5:7;
        cursor+=first+size;
        require((type==0||type==1||type==3)&&size<=32&&size>0&&cursor<=image.size());
        const auto* ids=r+first;
        for(unsigned i=0;i<size;++i)require(ids[i]<nv);
        if(plane&&level==2&&undercarriage::stock(plane->texture,n))continue;
        if(id=="l5"&&paint&&std::any_of(ids,ids+size,[](uint8_t v){return v>=32;}))continue;
        if(item.id=="sam-missile"&&(n<19||n>30))continue;
        if(item.id=="sam-rail"&&!(n>=12&&n<=18)&&n<49)continue;
        if(item.id=="build-store"&&n>5)continue;
        if(item.id=="build-block"&&(n<6||n>10))continue;
        if(item.id=="urban-house"&&(n<2||n>7))continue;
        if(item.id=="trees-single"&&n>1&&n!=8)continue;
        unsigned reference=r[1]+256*r[2];
        if(plane&&!type&&(r[0]&16)&&senses[reference]==3){
            unsigned at=page+reference;
            require(at+10<=image.size()&&image[at+6]>=3);
            const auto* v=image.data()+at+7;
            bool front=camera.facing(vertices.at(v[0]),vertices.at(v[1]),vertices.at(v[2]));
            if(front==bool(r[0]&8))continue;
        }
        if(paint&&id=="sam"&&(n==43||n==46||n==49)){
            float scale=.3048f*(1u<<(image[descriptor+12]&7));
            auto metres=[&](Point p){return Point{p.x*scale,p.y*scale,p.z*scale};};
            world::view.faces.clear();
            world::launchRail(metres(vertices[ids[0]]),metres(vertices[ids[1]]),0);
            for(auto& face:world::view.faces){
                for(auto& p:face.points){p.x/=scale;p.y/=scale;p.z/=scale;}
                g.faces.push_back(std::move(face));
            }
            continue;
        }
        if((id=="bridge"&&n==3)||(id=="hell"&&n>=13)||(id=="mig21"&&(n==60||n==61)))continue;
        Face f;
        f.rgb=pal[colours?pnt[colours+n]:r[3]];
        if(r[4]!=255)f.alpha=120;
        if(type==3){
            disc(f,vertices[ids[0]],float(r[5]+256*r[6]));
        }else{
            for(unsigned i=0;i<size;i++)f.points.push_back(vertices[ids[i]]);
            if(paint&&!type){
                if(id=="truck")scenery::truck(f,level==1,n,vertices,ids);
                else if(plane){
                    // Flight Deck paints the original far pages before VGA
                    // remapping. On those pages 15 is a wing, 11 is glass.
                    if(page!=ds)f.rgb=pal[r[3]];
                    traffic::paint(f,*plane,plane->levels[level],ids,n,r[3]);
                }
                else{
                    // The landscape mapper takes world distances in metres.
                    float scale=.3048f*(1u<<(image[descriptor+12]&7));
                    for(auto& p:f.points){p.x*=scale;p.z*=scale;}
                    scenery::paint(f,item.model,level,n,r[3],vertices,ids);
                    for(unsigned i=0;i<size;i++){
                        auto& p=f.points[i];p.x=vertices[ids[i]].x;p.z=vertices[ids[i]].z;
                    }
                }
            }
        }
        g.faces.push_back(std::move(f));
    }
    if(id=="l5"&&paint)
        undercarriage::emit(g.faces,undercarriage::Sentinel,1.f,[](Point p){return p;});
    require(!g.faces.empty());
    return g;
}


// Orthographic turntable independent of DOS, a GPU context and headset state.
// Positive depth faces the viewer. Preserve UVs as supplied by the game code.
struct Texture {
    int side=0;
    Pixels pixels;
    RGB sample(float u,float v)const{
        float x=u*(side/320.f)-.5f,y=v*(side/200.f)-.5f;
        int a=int(std::floor(x)),b=int(std::floor(y));
        auto get=[&](int i,int j){return pixels[(j&(side-1))*side+(i&(side-1))];};
        auto mix=[](RGB c,RGB d,int n){
            auto two=[&](RGB a,RGB b){return (((a&0xff00ff)*(256-n)+(b&0xff00ff)*n)>>8)&0xff00ff;};
            return two(c,d)|(two(c>>8,d>>8)<<8);
        };
        int tx=int((x-a)*256),ty=int((y-b)*256);
        return mix(mix(get(a,b),get(a+1,b),tx),mix(get(a,b+1),get(a+1,b+1),tx),ty);
    }
};
constexpr int width=960,height=720;
struct Canvas {
    bool vga;
    int w,h;
    Pixels pixels;
    std::vector<float> z;
    std::map<int,Texture> maps;
    explicit Canvas(bool original):vga(original),w(vga?320:2*width),h(vga?200:2*height),
        pixels(w*h),z(w*h,-1.e30f){
        for(int y=0;y<h;++y){
            auto colour=cockpit::blend(0x344f65,0x98b4bb,int(233.f*y/h));
            std::fill_n(pixels.data()+w*y,w,colour);
        }
    }
    void plot(int x,int y,float depth,RGB colour,int alpha){
        if(x<0||x>=w||y<0||y>=h)return;
        int j=y*w+x;
        if(depth<=z[j]+std::abs(depth)*.000002f)return;
        if(vga&&alpha!=255){
            if((x^y)&1)return;
            alpha=255;
        }
        z[j]=depth;
        pixels[j]=cockpit::blend(pixels[j],colour,alpha);
    }
    void line(Point a,Point b,RGB colour){
        float dx=b.x-a.x,dy=b.y-a.y,length=std::sqrt(dx*dx+dy*dy);
        float radius=vga?.6f:2.35f;
        int count=int(length+.5f)+1;
        for(int n=0;n<=count;++n){
            float t=float(n)/count,x=a.x+t*dx,y=a.y+t*dy,depth=a.z+(b.z-a.z)*t+.001f;
            if(vga){plot(int(x),int(y),depth,colour,255);continue;}
            for(int j=int(y-radius);j<=y+radius;++j)for(int i=int(x-radius);i<=x+radius;++i)
                if((i-x)*(i-x)+(j-y)*(j-y)<=radius*radius)plot(i,j,depth,colour,255);
        }
    }
    void circle(Point p,RGB colour,int alpha){
        float rx=p.u,ry=p.v;
        if(rx<=0||ry<=0)return;
        for(int y=int(p.y-ry);y<=p.y+ry;++y)for(int x=int(p.x-rx);x<=p.x+rx;++x){
            float a=(x-p.x)/rx,b=(y-p.y)/ry;
            if(a*a+b*b<=1)plot(x,y,p.z,colour,alpha);
        }
    }
    void triangle(const Face& face,Point a,Point b,Point c){
        float dx=b.x-a.x,dy=b.y-a.y,sx=c.x-a.x,sy=c.y-a.y;
        float det=dx*sy-sx*dy;
        if(std::abs(det)<.00001f)return;
        float inv=1/det;
        int x0=int(std::min({a.x,b.x,c.x})),x1=int(std::max({a.x,b.x,c.x}));
        int y0=int(std::min({a.y,b.y,c.y})),y1=int(std::max({a.y,b.y,c.y}));
        const Texture* image=face.texture?&maps.at(face.texture):nullptr;
        auto rgb=face.rgb;
        float shade=.345f+.655f*float(std::max({rgb>>16,(rgb>>8)&255,rgb&255}))/255;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            auto tx=x+.5f-a.x,ty=y+.5f-a.y;
            float m=(sy*tx-sx*ty)*inv,n=(dx*ty-dy*tx)*inv,l=1-m-n;
            if(m<-.00001f||n<-.00001f||l<-.00001f)continue;
            float depth=l*a.z+m*b.z+n*c.z;
            RGB colour=rgb;
            if(image){
                RGB texel=image->sample(l*a.u+m*b.u+n*c.u,l*a.v+m*b.v+n*c.v);
                if(face.texture>=scenery::Deck){
                    auto channel=[&](int s){return ((((texel>>s)&255)*((rgb>>s)&255)+127)/255)<<s;};
                    colour=channel(16)|channel(8)|channel(0);
                }else colour=cockpit::blend(rgb,scenery::tint(texel,shade),texel>>24);
            }
            plot(x,y,depth,colour,face.alpha);
        }
    }
    void draw(Geometry g,int view){
        View camera(view,g.terrain,g.shadow);
        float left=1.e12f,right=-left,bottom=left,top=-left;
        for(auto& f:g.faces){
            if(f.texture>0&&maps.find(f.texture)==maps.end()){
                auto& tex=maps[f.texture];
                if(f.texture>=scenery::Deck){
                    tex.side=256;tex.pixels.reserve(65536);
                    for(int y=0;y<256;y++)for(int x=0;x<256;x++)
                        tex.pixels.push_back(scenery::texel(f.texture,x,y));
                }else{
                    require(g.skin.size()==512*512);
                    tex.side=512;tex.pixels=std::move(g.skin);
                }
            }
            for(auto& p:f.points){

                float r=f.texture==-1?p.u:0;
                p=camera.rotate(p);
                left=std::min(left,p.x-r);right=std::max(right,p.x+r);
                bottom=std::min(bottom,p.y-r);top=std::max(top,p.y+r);
            }
        }
        float fit=std::min(1.17f/std::max(.00001f,right-left),.81f/std::max(.00001f,top-bottom));
        for(auto& f:g.faces)for(auto& p:f.points){
            p.x=w*(.5f+.75f*fit*(p.x-(right+left)*.5f));
            p.y=h*(.5f-fit*(p.y-(top+bottom)*.5f));
            if(f.texture==-1){p.u=std::max(p.u*fit,.004f);p.v=p.u*h;p.u*=.75f*w;}
        }
        for(int alpha=0;alpha<2;++alpha)for(auto& face:g.faces){
            if(int(face.alpha!=255)!=alpha)continue;
            auto& v=face.points;
            if(face.texture==-1)circle(v[0],face.rgb,face.alpha);
            else if(v.size()==2)line(v[0],v[1],face.rgb);
            else for(size_t i=2;i<v.size();++i)triangle(face,v[0],v[i-1],v[i]);
        }
    }
    Pixels resolve()const{
        Pixels out(width*height);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x){
            int i=y*width+x;
            if(vga)out[i]=pixels[(y*h/height)*w+x*w/width];
            else{
                int j=y*2*w+x*2;
                auto sum=[&](int shift){
                    auto get=[&](int k){return (pixels[j+k]>>shift)&255;};
                    return ((get(0)+get(1)+get(w)+get(w+1)+2)/4)<<shift;
                };
                out[i]=sum(16)|sum(8)|sum(0);
            }
        }
        return out;
    }
};

Pixels art(const Item& item,int layer){
    bool panel=item.group=="Cockpits",title=item.id=="title";
    int w=320,h=200;
    Pixels src;
    std::vector<uint8_t> ink;
    if(panel&&layer){
        w=1280;h=800;
        require(readPanelImage(layer==1?"Redraw":"Photo",cockpit::planes[item.variation].name,src,w,h),
                "The replacement cockpit plate is missing.");
    }else if(title&&layer==2){
        w=width;h=height;
        require(readPanelImage("Hangar","title",src,w,h),"The replacement title card is missing.");
    }else if(panel||title){
        require(cockpit::plate(item.variation+1,src,ink),"Missing original cockpit or credits plate.");
    }else{
        const auto data=readFile("2A.LIB");
        w=word(data,item.offset+6);h=word(data,item.offset+10);
        require(w&&h&&w<=320&&h<=200&&word(data,item.offset+4)==256);
        require(cockpit::picture("2A.LIB",item.offset,w*h,src,ink),"Missing original VGA artwork.");
    }
    Pixels out(width*height,0x122938);
    int scale=std::max(w*200,h*320);
    int drawW=width*w*200/scale,drawH=height*h*320/scale;
    auto read=[&](int x,int y){
        int j=std::clamp(y,0,h-1)*w+std::clamp(x,0,w-1);
        return ink.empty()?cockpit::blend(0x516e84,src[j],int(src[j]>>24)):src[j];
    };
    for(int y=0;y<drawH;++y)for(int x=0;x<drawW;++x){
        auto& p=out[(y+(height-drawH)/2)*width+x+(width-drawW)/2];
        if(!layer){p=read(x*w/drawW,y*h/drawH);continue;}
        float px=(x+.5f)*w/drawW-.5f,py=(y+.5f)*h/drawH-.5f;
        int a=int(std::floor(px)),b=int(std::floor(py));
        auto row=[&](int v){return cockpit::blend(read(a,v),read(a+1,v),int((px-a)*256));};
        p=cockpit::blend(row(b),row(b+1),int((py-b)*256));
    }
    return out;
}

void save(const fs::path& path,const Pixels& image){
    require(image.size()==width*height);
    std::ofstream out(path,std::ios::binary|std::ios::trunc);
    auto put=[&](uint32_t n,int count=4){while(count--){out.put(char(n&255));n>>=8;}};
    static_assert((width*3)%4==0);
    put(0x4d42,2);put(54+3*image.size());put(0);put(54);
    put(40);put(width);put(height);put(1,2);put(24,2);put(0);put(3*image.size());
    put(3780);put(3780);put(0);put(0);
    std::array<char,width*3> line;
    for(int y=height-1;y>=0;--y){
        for(int x=0;x<width;++x){
            auto pixel=image[y*width+x];
            for(int k=0;k<3;++k)line[x*3+k]=char(pixel>>(8*k));
        }
        out.write(line.data(),line.size());
    }
    out.close();
    require(bool(out),"Could not save the comparison images.");
}
void render(const Item& item,int view,const fs::path& directory){
    require(view>=0&&view<item.views,"This asset does not have that viewing angle.");
    fs::create_directories(directory);
    static constexpr auto names=std::array{"original.bmp","enhanced.bmp","textured.bmp"};
    Geometry original;
    if(item.model)original=model(item,false,view);
    for(int layer=0;layer<item.levels;++layer){
        auto target=directory/names[layer];
        if(item.model){
            Canvas frame(!layer);
            frame.draw(layer==2?model(item,true,view):original,view);
            save(target,frame.resolve());
        }else save(target,art(item,layer));
    }
}
} // namespace catalogue

int wmain(int argc,wchar_t** argv){
    using namespace catalogue;
    try{
        if(argc==2&&std::wstring(argv[1])==L"--list"){
            for(const auto& a:items())
                std::cout<<a.id<<'\t'<<a.group<<'\t'<<a.name<<'\t'<<a.description<<'\t'<<a.views<<'\t'<<a.levels<<'\n';
            return 0;
        }
        if(argc==5&&std::wstring(argv[1])==L"--render"){
            for(const auto& a:items())if(fs::path(a.id)==argv[2]){
                require(argv[3][0]>=L'0'&&argv[3][0]<=L'7'&&!argv[3][1],"Invalid view.");
                render(a,argv[3][0]-L'0',argv[4]);
                return 0;
            }
            throw std::runtime_error("Unknown asset.");
        }
        std::cerr<<"Use --list or --render <asset> <view> <image directory>\n";return 2;
    }catch(const std::exception& e){
        std::cerr<<"Flight Deck asset browser: "<<e.what()<<'\n';return 1;
    }
}
