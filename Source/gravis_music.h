// Flight Deck. GPL-2.0-or-later.
// Playback of the user's imported UltraSound files. No built-in sequences,
// samples or substitute instruments. Run on the loader, never the audio callback.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace gusmusic {
namespace detail {
using Bytes=std::vector<uint8_t>;
inline bool read(const std::string& path,size_t length,Bytes& data){
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    if(!f||f.tellg()!=std::streamoff(length))return false;
    data.resize(length);
    f.seekg(0);
    return bool(f.read(reinterpret_cast<char*>(data.data()),length));
}
inline unsigned word(const Bytes& b,size_t p){return b[p]+256u*b[p+1];}
inline unsigned dword(const Bytes& b,size_t p){return word(b,p)+(word(b,p+2)<<16);}

struct Sample {
    const uint8_t* pcm=nullptr;
    size_t start=0,end=0;
};
struct Bank {
    Bytes wave,patch;
    std::array<Sample,32> sample{};
    bool open(const std::string& folder){
        Bytes tim;
        if(!read(folder+"BANK0.PAT",1132,patch) || !read(folder+"TIMB0.TIM",902,tim)
           || !read(folder+"WAVE0.TIM",191229,wave))return false;
        if(dword(tim,0)!=tim.size() || dword(wave,0)!=wave.size()
           || word(tim,4)!=14 || word(wave,4)!=14)return false;
        // Matched tables of four-character hex IDs followed by relative offsets.
        constexpr size_t offsets=6+4*14,base=offsets+4*14;
        for(size_t i=0;i<14;++i){
            size_t t=base+size_t(dword(tim,offsets+4*i));
            size_t w=base+size_t(dword(wave,offsets+4*i));
            if(t+56>tim.size() || w>=wave.size() || dword(tim,t+18)!=0x52444853)return false;
            unsigned id=tim[t+1],length=dword(tim,t+30);
            unsigned start=dword(tim,t+46),end=dword(tim,t+50);
            if(id>=sample.size() || sample[id].pcm || length<2 || w+length>wave.size()
               || start>end || end!=length)return false;
            for(unsigned k=0;k<4;++k){
                uint8_t c="0123456789abcdef"[(id>>(12-4*k))&15];
                if(tim[6+i*4+k]!=c || wave[6+i*4+k]!=c)return false;
            }
            sample[id]={wave.data()+w,start,end};
        }
        return true;
    }
};
struct Cursor {
    const Bytes& data;
    size_t pos,end;
    int next(){return pos<end ? data[pos++] : -1;}
    int delay(){
        int v=0;
        for(int i=0;i<3;++i){
            int b=next();
            if(b<0)return -1;
            v=v*128+(b&127);
            if(b<128)return v;
        }
        return -1;
    }
};
struct Note {int tick,duration,program,pitch,volume;};
struct Bend {int tick,amount;};
struct Track {
    int length=0,loop=-1;
    std::vector<Note> notes;
    std::vector<Bend> bends;
    bool parse(const Bytes& data,size_t index){
        // The KMS offset points just past the big-endian chunk size and TRAK.
        size_t pos=word(data,8+2*index);
        if(pos<48 || pos>=data.size() || dword(data,pos-4)!=0x4b415254)return false;
        size_t end=pos-6+data[pos-6]*256u+data[pos-5];
        if(end>data.size()+2 || end<=pos)return false; // final chunk omits two pad bytes
        Cursor c{data,pos,std::min(end,data.size())};
        int program=-1,volume=100;
        while(c.pos<c.end){
            int wait=c.delay(),op=c.next();
            if(wait<0 || wait>8192 || (length+=wait)>8192)return false;
            if(op==0xe3 || op==0xda)return !notes.empty() && length>0 &&
                (op==0xe3 ? loop>=0 && loop<length : loop<0);
            int x=c.next();
            if(x<0 || x>127)return false;
            if(op==0xe7){ // Track label
                if(c.pos+x>c.end)return false;
                c.pos+=x;
            }else if(op==0xdc)program=x;
            else if(op==0xdf){
                int value=c.next();
                if(value<0 || value>127)return false;
                if(x==7)volume=value;
                else if(x!=1)return false; // CC1 goes unused in the UltraSound driver
            }else if(op==0xe5){
                int y=c.next();
                if(y<0 || y>127)return false;
                bends.push_back({length,((128*y+x)>>8)-32});
            }else if(op==0xe2){
                if(loop>=0 || x!=127)return false;
                loop=length;
            }else if(op>=0x80 && op<0xd9){
                int duration=c.delay();
                if(duration<=0 || duration>8192 || program<0)return false;
                // The GUS note handler scales the program gain by CC7.
                // It consumes velocity but does not multiply the gain by it.
                notes.push_back({length,duration,program,op-0x80,volume});
            }else return false;
        }
        return false;
    }
};

// The driver indexes a pitch table with key + patch tuning. The nominal
// sample rate in TIMB0 is not the playback frequency for a pitched note.
inline int hz(int key){return int(std::lround(440.0*std::exp2((key-32)/12.0)));}
inline bool mix(const Track& track,const Bank& bank,int rate,double framesPerTick,
                std::vector<float>& output,size_t& budget){
    auto frame=[&](int tick){return size_t(std::llround(tick*framesPerTick));};
    for(const auto& note:track.notes){
        size_t patch=192+20*bank.patch[note.program];
        if(patch+20>bank.patch.size())return false;
        const auto* p=bank.patch.data()+patch;
        if(p[1]>=bank.sample.size() || !bank.sample[p[1]].pcm || p[9]>127 || p[11]>127)return false;
        const auto& sample=bank.sample[p[1]];
        int key=note.pitch+p[7],range=p[10];
        if(key<range || key+range>118)return false;
        int base=hz(key),fine=2*int(int8_t(p[8]));
        int down=(base-hz(key-range))/32,up=(hz(key+range)-base)/32;
        float gain=float(note.volume*p[11]/127)/(127*128.f);
        float pan=float(p[9]>>3)/15.f;
        float left=gain*std::sqrt(1-pan),right=gain*std::sqrt(pan);
        size_t first=frame(note.tick),last=frame(std::min(note.tick+note.duration,track.length));
        if(last<first || last-first>budget)return false;
        budget-=last-first;
        auto bend=std::upper_bound(track.bends.begin(),track.bends.end(),note.tick,
            [](int tick,const Bend& b){return tick<b.tick;});
        int amount=bend==track.bends.begin()?0:(bend-1)->amount;
        double cursor=0;
        size_t dst=first;
        while(dst<last){
            size_t stop=bend==track.bends.end()?last:std::min(last,frame(bend->tick));
            double step=double(base+fine+amount*(amount<0?down:up))/rate;
            if(step<=0)return false;
            for(;dst<stop;++dst){
                if(cursor>=sample.end){
                    if(sample.start==sample.end)break;
                    cursor=sample.start+std::fmod(cursor-sample.start,double(sample.end-sample.start));
                }
                size_t a=size_t(cursor),b=a+1<sample.end?a+1:std::min(sample.start,a);
                float x=int8_t(sample.pcm[a]),y=int8_t(sample.pcm[b]);
                float value=x+(y-x)*float(cursor-a);
                // Short release in place of the card's hardware volume ramp.
                value*=std::min(1.f,float(last-dst)*250.f/rate);
                output[2*dst]+=value*left;
                output[2*dst+1]+=value*right;
                cursor+=step;
            }
            if(dst<stop || bend==track.bends.end())break;
            amount=(bend++)->amount;
        }
    }
    return true;
}
} // namespace detail

// Decode one pass to interleaved stereo. loopFrame is a frame index, not a
// sample index. A one-shot has its loop point immediately after the last frame.
inline bool render(const std::string& folder,const std::string& name,int rate,
                   std::vector<int16_t>& out,size_t* loopFrame=nullptr){
    using namespace detail;
    out.clear();
    if(loopFrame)*loopFrame=0;
    if(rate<8000 || rate>192000)return false;
    std::string key=name=="title"?"TITLE":name=="screens"?"SCREENS":name=="win"?"WIN":name;
    size_t size=key=="TITLE"?13354:key=="SCREENS"?7704:key=="WIN"?2338:0;
    if(!size)return false;
    std::string path=folder+"/";
    Bytes data,cfg;
    Bank bank;
    if(!read(path+key+".KMS",size,data) || !read(path+key+".CFG",264,cfg)
       || !bank.open(path))return false;
    int count=word(data,6);
    if(data[0]!=1 || !data[1] || count<1 || count>16 || cfg[0]!=3 || cfg[1]!=count)return false;
    std::vector<Track> tracks(count);
    for(int i=0;i<count;++i){
        if(!tracks[i].parse(data,i) || tracks[i].length!=tracks[0].length
           || tracks[i].loop!=tracks[0].loop)return false;
    }
    // The UltraSound build programs the PC timer with divisor 1233h.
    // Every fourth IRQ adds 80h to each track, consuming a KMS tick each
    // time it reaches floor(4e80h / tempo). Preserve the integer division
    // but spread events over the output sample clock instead of IRQ bursts.
    constexpr double serviceSeconds=4.0*0x1233/1193182.0;
    double framesPerTick=rate*serviceSeconds*(0x4e80/data[1])/128.0;
    size_t frames=size_t(std::llround(tracks[0].length*framesPerTick));
    if(!frames || frames>size_t(rate)*90)return false;
    std::vector<float> pcm(frames*2);
    size_t budget=frames*28;
    for(const auto& track:tracks)if(!mix(track,bank,rate,framesPerTick,pcm,budget))return false;
    float peak=0;
    for(float v:pcm)peak=std::max(peak,std::abs(v));
    if(peak<=0)return false;
    out.resize(pcm.size());
    float scale=28000.f/peak;
    for(size_t i=0;i<pcm.size();++i)out[i]=int16_t(std::lround(pcm[i]*scale));
    if(loopFrame)*loopFrame=tracks[0].loop<0?frames:size_t(std::llround(tracks[0].loop*framesPerTick));
    return true;
}
} // namespace gusmusic
