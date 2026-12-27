// Flight Deck HUD geometry, GPL-2.0-or-later.
#pragma once
namespace traffic { inline bool transient(unsigned id); }
namespace cue {
// Draw the same game coordinates into both eye buffers. Target designations
// follow the world lens, including zoom. Fixed readouts use the cockpit lens.
static std::vector<vc::Face> readout;
static std::vector<vc::Track> anchors;
static vc::Point aircraftPoint(const vc::Scene& s,const vc::Track& a){
    float east=a.centre.x-s.east,up=a.centre.y-s.height,north=a.centre.z-s.north;
    const auto e=s.eastDir,u=s.up,n=s.northDir;
    return {east*e.x+up*u.x+north*n.x,east*e.y+up*u.y+north*n.y,east*e.z+up*u.z+north*n.z};
}
static const vc::Track* track(const vc::Scene* s,unsigned obj){
    if(s&&s->valid&&obj)for(auto& a:s->tracks)
        if((a.id&65535u)==obj&&!traffic::transient(a.id))return &a;
    return nullptr;
}
struct Projection {
    std::vector<vc::Face>& faces;
    float x,y,fx,fy,depth;
    const vc::Track* marker=nullptr;
    vc::Point centre{};
    int texture=8;
    // Untextured readouts carry one anchor per complete string. Packing
    // these as canvas coordinates keeps the normal mesh conversion.
    float pinX=0,pinY=0;
    vc::Point pt(float u,float v)const{
        if(marker)return {centre.x,centre.y,centre.z,u-x,v-y};
        return {(u-x)*depth/fx,(y-v)*depth/fy,depth,pinX,pinY};
    }
    void attach(const vc::Scene& s,const vc::Track& a,float u,float v,int kind){
        marker=&a;centre=aircraftPoint(s,a);x=u;y=v;texture=kind;
        anchors.push_back({a.id,unsigned(faces.size()),unsigned(faces.size()),centre});
    }
    void finish()const{if(marker)anchors.back().end=unsigned(faces.size());}
    static C edge(C ink){
        int brightness=3*int(ink>>16&255)+6*int(ink>>8&255)+int(ink&255);
        return brightness<880?0xf5efdc:0x151716;
    }
    void stroke(float u,float v,float u2,float v2,C ink,float width,int alpha)const{
        float dx=v-v2,dy=u2-u;
        float s=width*.5f/std::max(.001f,std::sqrt(dx*dx+dy*dy));
        dx*=s;dy*=s;
        faces.push_back({{pt(u+dx,v+dy),pt(u2+dx,v2+dy),pt(u2-dx,v2-dy),pt(u-dx,v-dy)},ink,texture,alpha});
    }
    void symbol(const Symbol& mark)const{
        const float u=mark.x+.5f,v=mark.y+.5f;
        for(int pass=0;pass<2;++pass){
            auto line=[&](float x,float y,float a,float b){
                stroke(u+x,v+y,u+a,v+b,pass?mark.rgb:edge(mark.rgb),pass?.63f:1.23f,pass?254:180);
            };
            switch(mark.ip){
                case 0xec45:line(-2.45f,-2.45f,2.45f,2.45f);line(-2.45f,2.45f,2.45f,-2.45f);break;
                case 0xec1d:case 0xc16f:{
                    float w=mark.ip==0xec1d?4.f:7.f;
                    line(-w,-w,w,-w);line(w,-w,w,w);line(w,w,-w,w);line(-w,w,-w,-w);break;
                }
                case 0xc1b1:
                    line(-9,0,0,-9);line(0,-9,9,0);line(9,0,0,9);line(0,9,-9,0);break;
                case 0xc23f:line(-6.5f,0,-2.5f,0);line(2.5f,0,6.5f,0);break;
                case 0xc90b:{
                    float x=2.15f,y=0;
                    for(int i=1;i<=24;++i){
                        float a=i*.261799388f;
                        float nx=2.15f*std::cos(a),ny=2.15f*std::sin(a);
                        line(x,y,nx,ny);x=nx;y=ny;
                    }
                    break;
                }
            }
        }
    }
};
// Cache filled runs of the high-resolution font. Merging equal adjacent
// rows keeps the number of triangles small on a busy combat screen.
struct Rect {int x,y,r,b;};
// A light monospace face keeps decimal points and units distinct on the
// head-following display. Use the title's signs and degree glyph convention.
static const lettering::Glyph& thin(unsigned code){
    static std::array<lettering::Glyph,128> chars{};
    static const bool ok=[](){
        auto dc=CreateCompatibleDC(nullptr);if(!dc)return false;
        BITMAPINFO b{};auto& h=b.bmiHeader;
        h.biSize=sizeof h;h.biWidth=16;h.biHeight=-24;h.biPlanes=1;h.biBitCount=32;
        C* bits=nullptr;
        auto dib=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&bits,nullptr,0);
        auto font=CreateFontW(-23,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,
                              CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FIXED_PITCH,L"Consolas");
        if(!dib||!font||!bits){
            if(font)DeleteObject(font);
            if(dib)DeleteObject(dib);
            DeleteDC(dc);return false;
        }
        auto old=SelectObject(dc,dib),face=SelectObject(dc,font);
        SetBkColor(dc,0);SetTextColor(dc,0xffffff);
        for(unsigned c=33;c<=127;c++){
            std::fill_n(bits,384,0);
            wchar_t ch=c==127?0xb0:wchar_t(c);
            TextOutW(dc,1,-2,&ch,1);GdiFlush();
            auto& glyph=chars[c];
            for(int y=0;y<24;++y)for(int x=0;x<16;++x){
                unsigned k=bits[y*16+x]&255;
                glyph.ink[y][x]=uint8_t(k);
                if(k<80)continue;
                for(int j=std::max(0,y-1);j<=std::min(23,y+1);j++)
                  for(int i=std::max(0,x-1);i<=std::min(15,x+1);i++)glyph.edge[j][i]=255;
            }
        }
        SelectObject(dc,face);SelectObject(dc,old);DeleteObject(font);DeleteObject(dib);DeleteDC(dc);
        return true;
    }();
    return ok?chars[code]:lettering::glyphs[code];
}
static const std::vector<Rect>& strokes(unsigned c,int pass,bool light){
    static std::array<std::vector<Rect>,512> cache;
    auto& rects=cache[c*2+pass+(light?256:0)];
    if(!rects.empty())return rects;
    const auto& glyph=light?thin(c):lettering::glyphs[c];
    for(int y=0;y<24;++y){
        auto on=[&](int x){return pass?glyph.ink[y][x]>=89:glyph.edge[y][x]>=60;};
        for(int x=0;x<16;){
            if(!on(x)){++x;continue;}
            int left=x;while(x<16&&on(x))++x;
            bool merged=false;
            for(auto& r:rects)if(r.b==y&&left==r.x&&x==r.r){
                r.b=y+1;merged=true;break;
            }
            if(!merged)rects.push_back({left,y,x,y+1});
        }
    }
    return rects;
}
static void textAt(const Projection& view,const Text& row,float x,float y){
    for(int pass=0;pass<2;++pass){
        C ink=pass?row.rgb:Projection::edge(row.rgb);
        float left=x;
        for(unsigned char c:row.text){
            if(c>32&&c<128){
                for(const auto& r:strokes(c,pass,&view.faces==&readout)){
                    float l=left+.25f*r.x,t=y+.25f*r.y,w=left+.25f*r.r,b=y+.25f*r.b;
                    view.faces.push_back({{view.pt(l,t),view.pt(w,t),view.pt(w,b),view.pt(l,b)},
                                          ink,view.texture,pass?254:213});
                }
            }
            left+=4.f;
        }
    }
}
// A close formation can be narrower than the type labels. Keep each
// aircraft and percentage together, and share the space between neighbours.
// Displacement is computed once per display list, identically for both eyes.

static void drawLabels(const Projection& camera,const vc::Scene* planes){
    if(!targets)return;
    struct Tag {
        unsigned id;
        float x,lo,hi,top,bottom,original,offsetY=0,margin=0;
        const vc::Track* tracked=nullptr;
    };
    std::array<Tag,32> list{};
    int count=0;
    for(const auto& r:live.rows)if(r.ip==0xc629){
        int i=0;while(i<count&&list[i].id!=r.object)++i;
        if(i==int(list.size()))continue;
        if(i==count)list[count++]={r.object,0,320,0,200,0,0};
        auto& a=list[i];
        a.lo=std::min(a.lo,float(r.x));a.hi=std::max(a.hi,r.x+4.f*r.text.size());
        a.top=std::min(a.top,float(r.y));a.bottom=std::max(a.bottom,r.y+6.f);
    }
    for(int i=0;i<count;++i){
        auto& a=list[i];
        a.tracked=track(planes,a.id);
        a.x=a.original=(a.hi+a.lo)*.5f;
        if(!a.tracked)continue;
        auto p=aircraftPoint(*planes,*a.tracked);
        // Name and percentage lie 9 and 15 logical pixels below the anchor.
        float margin=9;
        for(auto& t:live.rows)if(t.ip==0xc629&&t.object==a.id&&t.y==int(a.top)&&t.text.find('%')!=std::string::npos)
            margin=15;
        for(auto& t:live.marks)if(t.ip==0xc1b1&&t.object==a.id)margin+=2;
        float screenX=p.z>.1f?camera.x+p.x*camera.fx/p.z:a.x;
        float screenY=p.z>.1f?camera.y-p.y*camera.fy/p.z:a.top-margin;
        a.margin=margin;a.offsetY=margin-a.top;
        a.bottom+=screenY+a.offsetY;a.top=screenY+margin;
        a.x=a.original=screenX;
    }
    std::sort(list.begin(),list.begin()+count,[](const Tag& a,const Tag& b){
        return a.x!=b.x?a.x<b.x:a.id<b.id;
    });
    for(int pass=0;pass<16;++pass){
        bool moved=false;
        for(int i=0;i<count;++i)for(int j=i+1;j<count;++j){
            auto& a=list[i];auto& b=list[j];
            if(a.top>=b.bottom+1||b.top>=a.bottom+1)continue;
            float left=(a.hi-a.lo)*.5f,right=(b.hi-b.lo)*.5f;
            float d=left+right+3.f-(b.x-a.x);
            if(d<.04f)continue;
            a.x=std::max(left,a.x-.5f*d);
            b.x=std::min(320-right,b.x+.5f*d);
            moved=true;
        }
        if(!moved)break;
    }
    for(int i=0;i<count;++i){
        const auto& a=list[i];
        auto view=camera;
        float dx=a.x-a.original;
        float top=a.top;
        if(a.tracked){
            top=a.margin;
            view.attach(*planes,*a.tracked,0,0,33);
        }
        if(std::abs(dx)>4){
            // A fine leader stops short of the sight. Never move symbols.
            view.stroke(a.tracked?0:a.original,top-5,a.tracked?dx:a.x,top-.6f,0x131e24,.85f,155);
            view.stroke(a.tracked?0:a.original,top-5,a.tracked?dx:a.x,top-.6f,0xedf8ff,.35f,220);
        }
        for(const auto& r:live.rows)if(r.ip==0xc629&&r.object==a.id&&labelCount<32){
            if(a.tracked)textAt(view,r,dx-2.f*r.text.size(),r.y+a.offsetY);
            else textAt(view,r,r.x+dx,float(r.y));
            ++labelCount;
        }
        view.finish();
    }
}
static bool header(const Text& t){
    // Child-window headings use other return addresses. A centred string
    // routine (01C1) is shared by the compass and the small target window.
    return t.ip==0xc417||(t.ip==0x1c1&&t.y<12)||
           (t.ip>=0xbdb9&&t.ip<=0xc0e2);
}

static void prepare(visor::Frame& f){
    geometry.clear();readout.clear();fractures.clear();anchors.clear();hitCount=labelCount=0;hasRing=false;
    f.sight=false;f.ring=false;
    if(!f.source||!f.ground||f.blackout>0)return;
    static constexpr int centre[]={67,66,72,73,68,66};
    if(f.seat&&unsigned(f.plane)<6)windshield(f.source,float(centre[f.plane]));
    if(!fractures.empty())f.fractures=&fractures;
    if(!f.seat&&!f.exterior)return;
    const auto& g=*f.ground;
    if(g.fx<1||g.fy<1||live.slot<0||observed-live.last>18)return;
    Projection world{geometry,g.cx,g.cy,g.fx,g.fy,40.f};
    Projection panel{readout,160.f,100.f,200.f,166.667f,2.5f};
    bool locked=false,seeking=false;
    for(auto& m:live.marks){
        if(m.ip==0xc1b1)locked=true;
        if(m.ip==0xc16f)seeking=true;
    }
    if(lettering::ready()){
        drawLabels(world,f.planes);
        for(auto& row:live.rows)if(header(row)){
            float x=float(row.x),y=float(row.y);
            Text inventory;
            if(row.ip==0xc022){
                inventory=row;
                inventory.text=duelCapture&&duelAmmo>=0?".50 "+std::to_string(duelAmmo):live.stores.hud(row.text);
            }
            const auto& output=row.ip==0xc022?inventory:row;
            auto width=4.f*output.text.size();
            // Retain the actual DOS strings, including calibre, changing
            // rounds, probability and the selected HUD colour (Ctrl+R).
            // C022 exists only while the pilot has weapon information on.
            // Keep the optional readouts clear of the physical dials.
            // Leave the centre open for the collimated pipper and the
            // lower corners for the movable panels. Exterior views keep
            // their old lower edge layout.
            const float band=f.seat?31.f:172.f;
            switch(row.ip){
                case 0xc0e2:x=7;y=band;break;
                case 0xc022:
                    x=7;y=band+17;
                    if(locked||seeking){
                        panel.pinX=0;panel.pinY=band<100?200.f:-200.f;
                        Text lock{0,0,row.rgb,locked?"LOCK":"ACQUIRE"};
                        float half=2.f*lock.text.size(),l=158.f-half,r=162.f+half;
                        readout.push_back({{panel.pt(l,band+10),panel.pt(r,band+10),panel.pt(r,band+18),panel.pt(l,band+18)},
                                           Projection::edge(row.rgb),8,144});
                        textAt(panel,lock,160.f-half,band+11);
                    }
                    break;
                case 0xc097:x=7;y=band+9;break;
                case 0xbe83:x=313.f-width;y=band+9;break;
                case 0xbf18:x=313.f-width;y=band+17;break;
                case 0x1c1:x=160.f-width*.5f;y=4;break;
                case 0xc417:x=160.f-width*.5f;y=14;break;
                default:
                    if(y<20&&x>=200){x=313.f-width;y=4+8*float(row.y/6);}
                    else if(x<20&&y<20){x=7;y=4+8*float(row.y/6);}
                    break;
            }
            panel.pinX=x<=10?-320.f:x+width>=310?320.f:0;
            panel.pinY=y<100?200.f:-200.f;
            if(y>=171||(f.seat&&y>=band&&y<=band+17)){
                float l=x-1,r=x+width+1;
                readout.push_back({{panel.pt(l,y),panel.pt(r,y),panel.pt(r,y+6),panel.pt(l,y+6)},
                                   Projection::edge(row.rgb),8,128});
            }
            textAt(panel,output,x,y);
        }
    }
    // The VGA renderer drops its off-screen X with Flight Info hidden.
    // A head turn can still bring that selected aircraft into either eye.
    // Use the live simulation record if distance or mesh culling removed
    // the model from this frame. Never guess from a nearby contact.
    vc::Track sample{};
    const vc::Track* selected=nullptr;
    if(live.selectedID&&f.planes&&f.planes->valid&&!traffic::transient(live.selectedID)){
        auto candidate=track(f.planes,live.selected);
        if(!candidate){
            constexpr float m=.3048f/256.f;
            const auto& p=live.selectedPosition;
            sample={live.selectedID,0,0,{p[0]*m,p[1]*m,p[2]*m}};
            candidate=&sample;
        }
        if(candidate->id==live.selectedID){
            const auto p=aircraftPoint(*f.planes,*candidate);
            // Looking out of the selected plane is a camera, not an
            // instruction to draw a bracket around the viewer.
            if(p.x*p.x+p.y*p.y+p.z*p.z>1.f)selected=candidate;
        }
    }
    auto bracket=[&](const vc::Track& a,const Symbol& m){
        auto view=world;
        auto mark=[&](unsigned ip,int kind){
            view.attach(*f.planes,a,m.x+.5f,m.y+.5f,kind);
            auto symbol=m;symbol.ip=ip;view.symbol(symbol);view.finish();
        };
        mark(m.ip==0xec45?0xec1d:m.ip,31);
        if(m.ip!=0xc1b1)mark(0xec45,32);
    };
    bool covered=false;
    for(const auto& m:live.marks){
        if(f.seat&&(m.ip==0xc90b||m.ip==0xc23f)){
            float x=(m.x+.5f-g.cx)/g.fx,y=(g.cy-m.y-.5f)/g.fy;
            if(m.ip==0xc90b){f.pipX=x;f.pipY=y;hasRing=f.ring=true;}
            else {f.barX=x;f.barY=y;f.sightColour=m.rgb;f.sight=true;}
            continue;
        }
        // Match using DOS object identity. The slot of the selected plane
        // can differ from the aircraft seen by the missile seeker.
        const bool designation=m.ip==0xec1d||m.ip==0xec45;
        if(designation&&live.selectedID&&(m.object!=live.selected||!selected))continue;
        if(auto a=designation&&selected?selected:track(f.planes,m.object)){
            bracket(*a,m);
            if(a==selected&&(designation||m.ip==0xc16f))covered=true;
        }else if(m.ip==0xec45)panel.symbol(m);
        else world.symbol(m);
    }
    // Preserve the original acquisition box and lock diamond if the
    // seeker already points at this same aircraft.
    if(selected&&!covered)bracket(*selected,{0,0,live.selectedInk,0xec1d,live.selected});
    if(!anchors.empty())f.guideTracks=&anchors;
    if(!geometry.empty())f.guidance=&geometry;
    if(!readout.empty())f.hud=&readout;
}
}
