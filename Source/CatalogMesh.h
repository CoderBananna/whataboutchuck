// Flight Deck asset browser. GPL-2.0-or-later.
// The 1A.LIB point files omit triangle indices. Read the matching face tables
// from the owner's original disk release as data. No DOS session or cache file.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace catalogue {
using Bytes = std::vector<uint8_t>;
inline void require(bool ok,const char* why="Invalid data in the original disk files."){
    if(!ok)throw std::runtime_error(why);
}
inline unsigned word(const Bytes& b,size_t p){
    return b.at(p)|(unsigned(b.at(p+1))<<8);
}
inline Bytes readFile(const char* name){
    std::ifstream in(name,std::ios::binary|std::ios::ate);
    require(bool(in),name);
    auto size=in.tellg();
    require(size>32 && size<4*1024*1024);
    Bytes data(static_cast<size_t>(size));
    require(bool(in.seekg(0).read(reinterpret_cast<char*>(data.data()),size)));
    return data;
}
inline Bytes points(const std::string& id){
    Bytes data=readFile("1A.LIB");
    require(!std::memcmp(data.data(),"EALIB",5));
    unsigned count=word(data,5),directory=7+18*count;
    require(directory<=data.size()&&id.size()<=12);
    auto start=[&](unsigned i){
        auto p=7+18*i+14;
        return i<count?(word(data,p)|word(data,p+2)<<16):unsigned(data.size());
    };
    for(unsigned i=0;i<count;++i){
        auto p=7+18*i;
        if(data[p+13]||data[p+id.size()]||_strnicmp(reinterpret_cast<char*>(&data[p]),id.c_str(),id.size()))continue;
        auto a=start(i),b=start(i+1);
        require(a>=directory&&a<b&&b<=data.size()&&b-a>=28);
        return Bytes(data.begin()+a,data.begin()+b);
    }
    throw std::runtime_error("Asset missing from 1A.LIB.");
}

// Canonical Huffman codes with interleaved raw bytes. The two-byte window
// advances as soon as the high byte has been consumed.
class MeshArchive {
    const Bytes data=readFile("YEAGER.EXE");
    unsigned pos=34,bits=0,consumed=0;
    unsigned byte(){return data.at(pos++);}
    unsigned bit(){
        auto next=bits>>15;
        bits=(bits<<1)&65535;
        if(++consumed==8){bits|=byte();consumed=0;}
        return next;
    }
    struct Codes {
        unsigned first[17]{},count[17]{},index[17]{};
        std::vector<unsigned> symbols;
    } letters,distances;
    void alphabet(Codes& codes,unsigned total,bool preset=false){
        Bytes lengths;
        if(preset){
            constexpr unsigned runs[]={1,0,0,1,2,6,15,22,20,19,42};
            unsigned n=0;
            for(auto run:runs)lengths.insert(lengths.end(),run,++n);
        }else{
            for(unsigned n=byte()+1;n>0;--n){
                unsigned v=byte();
                lengths.insert(lengths.end(),(v>>4)+1,(v&15)+1);
            }
        }
        require(lengths.size()==total);
        codes={};
        unsigned code=0;
        for(unsigned len=1;len<=16;++len){
            code*=2;
            codes.first[len]=code;
            codes.index[len]=unsigned(codes.symbols.size());
            for(unsigned i=0;i<total;++i)if(lengths[i]==len){
                codes.symbols.push_back(i);
                ++codes.count[len];++code;
            }
        }
        require(code==65536);
    }
    unsigned symbol(const Codes& table){
        unsigned code=0;
        for(unsigned i=1;i<=16;++i){
            code=code*2+bit();
            unsigned offset=code-table.first[i];
            if(offset<table.count[i])return table.symbols.at(table.index[i]+offset);
        }
        throw std::runtime_error("Bad symbol in the original model archive.");
    }
    void tables(){
        if(bit())alphabet(letters,388);
        if(bit())alphabet(distances,128);
        else if(bit())alphabet(distances,128,true);
    }
    Bytes expand(){
        require(data.size()==184310&&word(data,0)==0x5a4d&&word(data,8)==2,
                "The model viewer requires the original English disk YEAGER.EXE.");
        bits=data[32]*256+data[33];
        Bytes stream;
        stream.reserve(0x44f48);
        tables();
        for(;;){
            require(stream.size()<=0x44f48);
            auto code=symbol(letters);
            if(code<256)stream.push_back(uint8_t(code));
            else if(code<384){
                unsigned distance=code==256?0:symbol(distances)*256;
                distance+=byte()+1;
                require(distance<=stream.size());
                for(unsigned i=0;i<code-254;++i){
                    auto c=stream[stream.size()-distance];
                    stream.push_back(c);
                }
            }else if(code==386)break;
            else if(code!=384)tables();
        }
        require(stream.size()==0x44f48);
        return stream;
    }
public:
    // The second stream uses byte, word and double-word runs. Resolve the
    // far segment references relative to byte zero of this data vector.
    Bytes records(){
        Bytes stream=expand(),image;
        image.reserve(0x46e68);
        unsigned p=0,links=0;
        auto next=[&](){p+=2;return word(stream,p-2);};
        for(unsigned token=word(stream,0x44f46);;token=next()){
            if(token==65535){
                unsigned count=next();
                if(!count)break;
                unsigned base=next()*16;
                while(count--){
                    unsigned offset=next(),segment=next();
                    while(offset!=65535){
                        unsigned ref=base+offset;
                        auto link=word(image,ref);
                        require(++links<65536);
                        image[ref]=uint8_t(segment);
                        image[ref+1]=uint8_t(segment>>8);
                        offset=link;
                    }
                }
            }else{
                unsigned run=1,width=1;
                if(token<0x8000)width=token+1;
                else if(token<0xa000)run=token-0x7fff;
                else if(token<0xe000){run=token-0x9fff;width=2;}
                else{run=token-0xdfff;width=4;}
                require(p+width<=stream.size()&&image.size()+width*run<=0x46e68);
                while(run--)image.insert(image.end(),stream.begin()+p,stream.begin()+p+width);
                p+=width;
            }
        }
        require(image.size()==0x46e68);
        return image;
    }
};
} // namespace catalogue

