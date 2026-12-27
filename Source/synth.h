// Flight Deck, GPL-2.0-or-later. Original procedural aircraft effects.
// Call start() once with the output sample rate. Only the audio producer
// calls trigger() and next(). Neither of those methods locks or allocates.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace deckfx {
struct Synth {
private:
    static constexpr float tau=6.28318530718f;
    static float clamp01(float x){return std::clamp(x,0.f,1.f);}
    static float square(float x){return x*x;}
    static float ease(float x){x=clamp01(x);return x*x*(3-2*x);}
    static float hit(float t,float duration,float attack=.001f){
        return ease(t/attack)*square(clamp01(1-t/duration));
    }
    static float gate(float t,float end,float rise,float fall){
        return ease(t/rise)*ease((end-t)/fall);
    }
    // Soft limiting above half scale leaves the quiet engine bed intact.
    static float limit(float x){
        float a=std::fabs(x);
        if(a<=.5f)return x;
        return std::copysign(1.f-.25f/a,x);
    }
    struct Phase {
        float cycle=0;
        float step(float cycles){
            cycle+=cycles;
            if(cycle>=1)cycle-=std::floor(cycle);
            return cycle;
        }
    };
    // A shared phase table avoids per-sample trig calls in the engine.
    std::array<float,2049> sine{};
    float wave(float phase) const {
        float x=(phase-std::floor(phase))*2048;
        int i=std::min(int(x),2047);
        return sine[i]+(sine[i+1]-sine[i])*(x-i);
    }
    struct Noise {
        uint32_t state=1;
        float drift=0,low=0,body=0,hiss=0;
        float rumble=0,roar=0,air=0,edge=0;
        void tick(const std::array<float,4>& pole){
            state^=state<<13;state^=state>>17;state^=state<<5;
            float x=(state>>8)*(1.f/8388608.f)-1.f;
            drift+=(x-drift)*pole[0];
            low+=(x-low)*pole[1];
            body+=(x-body)*pole[2];
            hiss+=(x-hiss)*pole[3];
            rumble=low-drift;roar=body-low;air=hiss-body;edge=x-hiss;
        }
    };
    std::array<float,4> pole{};
    float dt=0,noiseGain=1,spool=0,attack=0,release=0,volume=0,reheat=0;
    Noise wind;
    Phase crank,prop,fan,twin,flutter;
    int model=-1;
    struct Clip {
        std::vector<float> data;
        int read=-1;
    };
    std::array<Clip,13> clips; // three staggered gun voices and ten independent effects
    int shot=0,gunWait=0,gunGap=0;

    // Make each finite sound once at the device rate. The trigger then
    // starts playback at sample zero, independent of the emulation clock.
    void make(int which,int variant,Clip& clip,int rate){
        static constexpr float length[]={.173f,1.12f,1.44f,1.01f,1.63f,
                                         .43f,.76f,1.54f,.6f,.055f,1.25f};
        clip.read=-1;
        clip.data.resize(size_t(rate*length[which]));
        Noise n;n.state=0x285ad84bu+0x9e3779b9u*unsigned(1+which+7*variant);
        Phase a,b;
        float hp=0,mean=0;
        for(size_t i=0;i<clip.data.size();++i){
            n.tick(pole);
            float t=float(i)*dt;
            float low=n.rumble*noiseGain,mid=n.roar*noiseGain,air=n.air*noiseGain;
            float x=0;
            if(which==0){
                // Short, staggered discharges. The pressure pulse drops in
                // pitch quickly, followed by the lighter mechanical return.
                for(int j=0;j<3;++j){
                    float u=t-j*(.044f+.002f*variant);
                    if(u<=0||u>.08f)continue;
                    float fire=hit(u,.077f,.00085f);
                    float pulse=wave(u*(192+7*variant+9*j-1020*u));
                    x+=fire*(.34f*pulse+3.8f*low+1.7f*mid)+
                       hit(u,.021f,.00036f)*(1.48f*air+.7f*n.edge)+
                       hit(u-.021f,.022f)*(.14f*wave(1723*u)+.35f*air);
                }
            }else if(which==1){
                // Ejector knock, ignition, then a receding turbulent plume.
                float thud=a.step((158-92*ease(t/.11f))*dt);
                float hiss=b.step((1650-1120*ease(t/.78f))*dt);
                x=hit(t,.098f)*(.47f*wave(thud)+1.8f*mid+air)
                 +hit(t-.021f,.24f,.012f)*(1.1f*air+3.2f*low)
                 +hit(t-.018f,1.085f,.064f)*(4.6f*low+1.18f*mid+.39f*air+.05f*wave(hiss));
            }else if(which==2||which==3){
                // Doors and downlock on the gear, a shorter hydraulic
                // whir for the flap actuator. Both have finite travel.
                bool gear=which==2;
                float end=gear?1.247f:.879f;
                float move=gate(t-.05f,end-.05f,.092f,.13f);
                float speed=(gear?97.f:166.f)*(.55f+.45f*move+.018f*wave(t*4.2f));
                float shaft=a.step(speed*dt),hydraulic=b.step(speed*(gear?4.35f:3.74f)*dt);
                float catch1=hit(t,.121f)+hit(t-end,.16f)+.58f*hit(t-end-.064f,.1f);
                if(gear)catch1+=.7f*hit(t-.121f,.122f)+.62f*hit(t-.973f,.12f);
                float clank=.34f*wave(126*t)+.092f*wave(1088*t)+1.43f*mid+.48f*air;
                x=catch1*clank*(gear?.86f:.57f)
                 +move*(.078f*wave(shaft)+.027f*wave(shaft*2)+.059f*wave(hydraulic)
                       +mid*(.37f+.13f*wave(shaft*3))+.08f*air+low*.87f);
            }else if(which==4){
                // Airframe impact, low secondary thumps, scraping metal
                // and a long, dark tail independent of the engine gate.
                float buckle=hit(t,.34f)+.86f*hit(t-.093f,.42f)+.61f*hit(t-.223f,.28f);
                float boom=a.step((44+85*hit(t,.26f,.002f))*dt);
                float scrape=b.step((680+240*wave(t*6.8f)+120*wave(t*17.f))*dt);
                x=hit(t,1.62f,.006f)*(6.6f*low+1.52f*mid+.29f*wave(boom))+
                  buckle*(1.27f*air+1.04f*mid+.27f*n.edge)+
                  hit(t-.15f,.82f,.08f)*(.071f*wave(scrape)+.4f*air)*(.55f+.45f*wave(t*21.f))+
                  hit(t-.66f,.92f,.18f)*(3.6f*low+.92f*mid);
            }else if(which==5){
                // A strike on sheet metal, with a second impact and ring.
                float snap=hit(t,.08f)+.53f*hit(t-.09f,.064f);
                x=snap*(1.3f*air+.49f*n.edge+1.45f*mid)+hit(t,.42f)*
                    (.23f*wave(t*359)+.12f*wave(t*787)+2.2f*low);
            }else if(which==6){
                x=hit(t,.077f)*(.34f*wave(t*113)+1.6f*mid)
                  +hit(t-.014f,.69f,.024f)*(.52f*air+.58f*mid);
            }else if(which==7){
                // A pair of pressure pulses followed by rumble.
                float burst=hit(t,.36f)+hit(t-.13f,.43f);
                x=burst*(1.7f*mid+.3f*air)+hit(t,1.52f)*(6.f*low+
                    .25f*wave(a.step((34+61*hit(t,.12f))*dt)));
            }else if(which==8){
                x=hit(t,.49f)*(.85f*mid+3.4f*low+.31f*air)
                   +hit(t,.27f,.018f)*.17f*wave(a.step((1270-665*ease(t/.22f))*dt));
            }else if(which==9){
                x=hit(t,.05f)*(.12f*wave(t*630)+.24f*air);
            }else{
                x=hit(t,1.24f,.007f)*(4.2f*low+1.3f*mid)+hit(t,.29f)*1.25f*air;
            }
            // Reject very low frequencies and finish at zero even if the
            // device rate does not divide the envelope duration evenly.
            mean+=(x-mean)*pole[0];
            hp=limit(x-mean);
            clip.data[i]=hp*ease(float(clip.data.size()-1-i)*dt/.005f);
        }
    }
    float motor(int plane,float power,bool burner){
        if(plane>=0&&plane<6){
            if(model<0)spool=power;
            model=plane;
        }
        // AFT is a discrete engine control. Full dry thrust is not reheat.
        reheat+=((burner&&plane>=4?1.f:0.f)-reheat)*std::min(1.f,18.f*dt);
        volume=std::clamp(volume+(plane<0?-36.f:25.f)*dt,0.f,1.f);
        if(!volume||model<0)return 0;
        spool+=(power-spool)*(power>spool?attack:release);
        wind.tick(pole);
        float bass=wind.rumble*noiseGain,body=wind.roar*noiseGain,air=wind.air*noiseGain;
        float drift=wave(flutter.step(3.71f*dt))+.5f*wave(flutter.cycle*3);
        float speed=.998f+.0017f*drift+.002f*bass;
        float x=0;
        if(model<2){
            // Inline and radial engines have different firing intervals,
            // reduction ratios and blade counts. Keep the exhaust rough.
            bool radial=model==1;
            float shaft=(radial?12.6f+32.4f*spool:14.1f+35.9f*spool)*speed;
            float turn=crank.step(shaft*dt);
            float blade=prop.step(shaft*dt*(radial?1.62f:1.918f));
            float fire=turn*(radial?7.f:6.f)+.011f*wave(turn);
            float rotor=wave(blade)+.38f*wave(blade*2+.11f)+.17f*wave(blade*3+.23f);
            float exhaust=wave(fire)+.46f*wave(2*fire+.11f)+.21f*wave(3*fire+.24f);
            float rough=(radial?.32f:.17f)*wave(turn*2+.03f)+.31f*body;
            x=.091f*rotor+.082f*exhaust*(1+rough)+.036f*wave(turn*2)
              +.82f*bass+(.30f+.13f*wave(fire))*body+.054f*air;
            x*=.53f+.47f*spool;
        }else{
            static constexpr float idle[]={372,297,523,446},rise[]={774,663,914,860};
            int j=model-2;
            float thrust=.43f+.57f*spool;
            float tone=(idle[j]+rise[j]*spool)*speed;
            float compressor=fan.step(tone*dt),second=twin.step((tone*1.009f+1.3f)*dt);
            float shaft=crank.step(dt*(61+12*j+spool*(76+6*j))*speed);
            float whine=wave(compressor)+.27f*wave(compressor*2+.17f);
            if(j==2)whine=.71f*whine+.60f*wave(second);
            x=thrust*((1.52f+.5f*reheat)*bass+(.49f+.12f*reheat)*body+
               (.096f+.072f*spool)*air+.046f*wave(shaft))+
               (.047f-.017f*spool)*whine*(1+.55f*body);
        }
        return x*volume;
    }
public:
    void start(int rate){
        rate=std::clamp(rate,8000,192000);
        dt=1.f/rate;noiseGain=std::sqrt(rate/44100.f);
        for(size_t i=0;i<sine.size();++i)sine[i]=std::sin(tau*i/2048.f);
        constexpr float frequencies[]={26,175,1210,6400};
        for(int i=0;i<4;++i)pole[i]=1-std::exp(-tau*frequencies[i]*dt);
        attack=1-std::exp(-dt/.225f);release=1-std::exp(-dt/.32f);
        reheat=volume=spool=0;model=-1;wind={};wind.state=0x5736a2b3;
        crank=prop=fan=twin=flutter={};
        gunWait=shot=0;gunGap=int(rate*.082f);
        for(size_t i=0;i<clips.size();++i)make(i<3?0:int(i)-2,i<3?int(i):0,clips[i],rate);
    }
    void trigger(int effect){
        if(effect<0||effect>10||!dt)return;
        if(!effect){
            if(gunWait)return;
            clips[shot].read=0;shot=(shot+1)%3;gunWait=gunGap;
        }else clips[effect+2].read=0;
    }
    bool crashTail()const{return clips[6].read>=0;}
    void stopEffects(){
        for(auto& c:clips)c.read=-1;
        gunWait=0;
    }
    float next(int plane,float throttle,int muted,bool burner=false){
        if(!dt)return 0;
        if(plane<0||plane>5)plane=-1;
        float x=motor(plane,std::isfinite(throttle)?clamp01(throttle):0.f,burner);
        if(muted&(1<<(model<2?5:6)))x=0;
        if(gunWait)--gunWait;
        for(int i=0;i<int(clips.size());++i){
            auto& c=clips[i];
            if(c.read<0)continue;
            if(!(muted&(1<<(i<3?0:i<7?i-2:i))))x+=c.data[c.read];
            if(++c.read==int(c.data.size()))c.read=-1;
        }
        return limit(x);
    }
};
}
