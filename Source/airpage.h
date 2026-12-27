// Flight Deck shared aircraft models. GPL-2.0-or-later.
// Include inside namespace traffic after identify().
#pragma once

// Several aircraft take turns at DS:CE34. At world list time that slot
// may still contain the previous object's model. Each descriptor keeps
// a far pointer to its own source image, including the model's name.
struct AirPage {
    const uint8_t *ram,*base;
    unsigned previous=0,used=0;
    const uint8_t* data(unsigned md){
        constexpr unsigned slot=0xce34;
        if(!md||md>0xffd4||word(base+md+20)!=slot||word(base+md+40)!=slot)return base;
        // Restrict this path to this edition's ten aircraft pages and truck.
        // The normal observer has already matched the world update code.
        struct Page {unsigned md,count;const char* name;};
        static constexpr Page pages[]={
            {0x4e80,0x760,"b29"},  {0x4ed0,0x6f4,"b52"},   {0x5a62,0x74f,"f105"},
            {0x76ec,0x2c1,"l5"},   {0x7e3e,0xa33,"me110"}, {0x7ede,0x3cd,"me163"},
            {0x7f7e,0x7f8,"me262"},{0x8fac,0x51f,"p47"},   {0xa502,0x4a9,"yak9"},
            {0xaed6,0x5d5,"mig17"},{truckDescriptor,0x25e,"truck"}
        };
        const Page* found=nullptr;
        for(const auto& p:pages)if(p.md==md){found=&p;break;}
        if(!found||word(base+md+42)!=found->count)return base;
        const auto length=found->count;
        const unsigned name=word(base+md+34);
        const size_t text=std::strlen(found->name)+1;
        if(name<slot||name+text!=slot+length)return base;
        // Keep any live draw flags when the right model is already there.
        if(!std::memcmp(base+name,found->name,text)&&identify(base,md,md==truckDescriptor?Truck:0))return base;
        static thread_local uint8_t scratch[65536];
        if(previous==md)return scratch;
        const unsigned src=word(base+md+36)+16u*word(base+md+38);
        if(src<0x10000||src+length>0xa0000||ram+src+length>base)return nullptr;
        if(std::memcmp(ram+src+(name-slot),found->name,text))return nullptr;
        for(unsigned i=0;i<3;i++){
            unsigned start=word(base+md+20+2*i);
            if(i==2&&start==0&&(md==0x76ec||md==truckDescriptor))continue; // two levels
            if(start<slot||start+14>name)return nullptr;
        }
        // At most one DS snapshot per world pass. The live segment and
        // the loaded page are never written. Discard any larger old tail.
        if(!previous)std::memcpy(scratch,base,sizeof scratch);
        if(used>length)std::memcpy(scratch+slot+length,base+slot+length,used-length);
        std::memcpy(scratch+slot,ram+src,length);
        previous=md;used=length;
        return scratch;
    }
};
