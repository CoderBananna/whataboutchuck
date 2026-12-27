// Flight Deck two-sided airframe panels. GPL-2.0-or-later.
// Included inside traffic. All indices refer to the unmodified DOS face list.
#pragma once
namespace panels {
static bool painted[18]{};

// Match the entire boundary, including the closing edge. A different
// starting vertex or traversal direction doesn't change a sheet. A common
// plane or a shared reference by itself does not establish a duplicate.
inline bool sameLoop(const uint8_t* a,const uint8_t* b,unsigned n){
    for(unsigned k=0;k<n;++k)if(a[0]==b[k]){
        bool forward=true,reverse=true;
        for(unsigned j=1;j<n&&(forward||reverse);++j){
            forward&=a[j]==b[(k+j)%n];
            reverse&=a[j]==b[(k+n-j)%n];
        }
        if(forward||reverse)return true;
    }
    return false;
}

// The draw tree retains some original polygons beside the smaller pieces
// it split them into. Only these verified meshes have replacements.
inline bool subdivided(int id,int detail,unsigned count,unsigned i){
    return (id==undercarriage::Bf110&&detail==1&&count==78&&
            (i==10||i==36||i==37||i==40||i==41||i==44||(i>=55&&i<=58)))||
           (id==13&&detail==1&&count==32&&i==23)||
           (id==15&&detail==2&&count==63&&i==8);
}

// Crosses on the two German aircraft and fin stars are already on the
// paint sheet. In the flat-colour view keep the original separate marks.
inline unsigned marking(int id,unsigned count,unsigned i){
    switch(id){
    case undercarriage::Bf110:   return count==91&&i>=83?1+(i-83)%4:0;
    case undercarriage::Schwalbe:return count==86&&i>=78?1+(i-78)%4:0;
    case 13: return count==57&&i>=48&&i<=53?1+(i-48)%3:0;
    case 15: return count==63&&i>=57&&i<=59?1+i-57:0;
    case undercarriage::MiG17:return count==44&&i>=41?1+i-41:0;
    case undercarriage::Yak9: return count==42&&i>=38&&i<=40?1+i-38:0;
    default:return 0;
    }
}

struct Selection {
    bool omit[255]{};
    uint8_t partner[255]{}; // index plus one, zero means no second material
    bool select(const uint8_t* d,unsigned pos,int id,int detail,const Level& lv,
                const uint16_t* hidden,unsigned disabled){
        // One-based bucket links. Neither the emulated page nor the source
        // vertices change. Only enabled, validated polygon records can pair.
        uint8_t head[256]{},next[255];
        uint16_t offset[255];
        if(lv.faces>255)return false;
        for(unsigned i=0;i<lv.faces;++i){
            if(pos>0xfff9)return false;
            const auto* r=d+pos;
            unsigned type=r[0]&7;
            if(type>1)return false;
            unsigned n=type?2:r[6],start=type?5:7;
            if((!type&&n<3)||n>32||pos+start+n>65536)return false;
            offset[i]=uint16_t(pos);
            pos+=start+n;
            if(type)continue;
            omit[i]=(r[0]==8&&subdivided(id,detail,lv.faces,i));
            for(unsigned k=0;k<disabled;++k)if(hidden[k]==offset[i]){omit[i]=true;break;}
            if(omit[i])continue;
            unsigned hash=17*n;
            for(unsigned k=0;k<n;++k){
                if(r[7+k]>=lv.vertices.size())return false;
                hash+=r[7+k];
            }
            auto& first=head[hash&255];
            for(unsigned entry=first;entry;entry=next[entry-1]){
                const unsigned j=entry-1;
                const auto* other=d+offset[j];
                if(omit[j]||other[6]!=n||other[4]!=r[4]||!sameLoop(r+7,other+7,n))continue;
                // Pick a fixed triangulation before deflection and breakup.
                // A lone 18h record (e.g. the Phantom belly) always survives.
                bool replace=(other[0]&24)==24&&(r[0]&24)==16;
                omit[replace?j:i]=true;
                partner[replace?i:j]=uint8_t(1+(replace?j:i));
                break;
            }
            next[i]=first;first=uint8_t(i+1);
        }
        return true;
    }
};
} // namespace panels
