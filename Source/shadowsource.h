// Flight Deck, GPL-2.0-or-later. Included inside traffic after AirPage.
// The game's flat shadow models have their own vertex lists and outlines.
// Read the vertices once from the player's library. Read the face loops
// from the matching DOS descriptor, including the four shared pages.
#pragma once
namespace shadowsource {
struct Spec { unsigned model; const char* name; unsigned points,faces,bytes; };
constexpr Spec specs[]={
    {0x4dd6,"b17sh",29,4,0},    {0x599e,"ejectsh",8,1,41},
    {0x6116,"f4sh",23,5,0},     {0x6a36,"f86sh",22,5,0},
    {0x736e,"fw190sh",18,4,0},  {0x773c,"l5sh",15,3,0},
    {0x7e8e,"me110sh",27,5,98}, {0x7f2e,"me163sh",17,3,68},
    {0x7fce,"me262sh",30,8,134},{0x86c2,"mig15sh",22,5,0},
    {0x8d84,"mig21sh",17,4,0},  {0x9720,"p51sh",25,6,0}
};
constexpr int count=int(sizeof specs/sizeof *specs);
struct Stored {
    std::vector<vc::Point> vertices;
    std::vector<vc::Face> faces;
};
static Stored outlines[count];

inline int index(unsigned md){
    for(int i=0;i<count;i++)if(specs[i].model==md)return i;
    return -1;
}
inline void load(const std::vector<uint8_t>& lib){
    for(auto& a:outlines)a={};
    if(lib.size()<43||std::memcmp(lib.data(),"EALIB",5))return;
    const unsigned entries=word(lib.data()+5);
    if(7u+18u*entries>lib.size())return;
    for(unsigned i=0;i+1<entries;i++){
        const auto* entry=lib.data()+7+i*18;
        if(entry[13])continue;
        for(int k=0;k<count;k++){
            const auto& spec=specs[k];
            unsigned j=0;
            while(spec.name[j]&&(entry[j]|32)==spec.name[j])++j;
            if(spec.name[j]||std::memcmp(entry+j,".PNT",5))continue;
            const unsigned a=unsigned(position(entry+14)),b=unsigned(position(entry+32));
            if(a>b||b>lib.size()||b-a<28)continue;
            const auto* p=lib.data()+a;
            if(word(p+4)!=28||word(p+10)!=28+6*spec.points||
               word(p+16)!=28+7*spec.points||b-a!=28+7*spec.points+spec.faces)continue;
            auto& vs=outlines[k].vertices;
            vs.clear();
            for(unsigned n=0;n<spec.points;++n){
                const auto* v=p+28+n*6;
                vs.push_back({float(shortValue(v)),0,float(shortValue(v+4))});
            }
        }
    }
}

inline const std::vector<vc::Face>& shape(const uint8_t* d,unsigned md,const uint8_t* ram=nullptr){
    static const std::vector<vc::Face> none;
    const int k=index(md);
    if(k<0||!d)return none;
    const auto& spec=specs[k];
    auto& entry=outlines[k];
    if(!entry.faces.empty())return entry.faces;
    if(entry.vertices.size()!=spec.points)return none;
    const unsigned start=word(d+md+20),end=word(d+md+34);
    const unsigned length=unsigned(std::strlen(spec.name)+1);
    if(end<start+14||end+length>65536)return none;
    const auto* page=d+start;
    if(spec.bytes){
        // CE34 can still hold another model during the world scan. Read
        // the backing page directly, before DOS swaps it into that slot.
        if(!ram||start!=0xce34||word(d+md+40)!=start||
           word(d+md+42)!=spec.bytes||end+length!=start+spec.bytes)return none;
        const unsigned offset=word(d+md+36)+16u*word(d+md+38);
        if(offset<0x10000||offset+spec.bytes>0xa0000||ram+offset+spec.bytes>d)return none;
        page=ram+offset;
    }else if(start!=md+80)return none;
    if(std::memcmp(page+(end-start),spec.name,length)||
       page[0]!=spec.faces||page[1]!=spec.points)return none;
    const int exponent=int8_t(d[md+12]);
    if(exponent < -8||exponent>8)return none;
    const float scale=std::ldexp(.3048f,exponent);
    std::vector<vc::Face> faces;
    unsigned off=14;
    for(unsigned j=0;j<spec.faces;++j){
        if(off+7>end-start)return none;
        const auto* record=page+off;
        const unsigned n=record[6];
        if((record[0]&7)||n<3||n>32||off+7+n>end-start)return none;
        vc::Face face;
        face.rgb=0;face.alpha=128;
        for(unsigned p=0;p<n;++p){
            const unsigned id=record[7+p];
            if(id>=spec.points)return none;
            const auto& v=entry.vertices[id];
            face.points.push_back({v.x*scale,0,v.z*scale});
        }
        faces.push_back(std::move(face));
        off+=7+n;
    }
    entry.faces=std::move(faces);
    return entry.faces;
}
} // namespace shadowsource
