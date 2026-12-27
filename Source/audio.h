// Flight Deck. Stereo output downstream of the unchanged DOS mixer. GPL-2.0-or-later.
#pragma once
#include <atomic>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
namespace playback {
// One producer (emulator), one consumer (device). Positions count stereo pairs.
struct Output {
 static constexpr uint32_t capacity=65536,mask=capacity-1;
 std::array<int16_t,capacity*2> queue{};
 alignas(64) std::atomic<uint32_t> write{0};
 alignas(64) std::atomic<uint32_t> read{0};
 uint32_t rate=44100,period=512,prime=3528;
 uint64_t callbacks=0,consumed=0,starved=0,shortages=0,produced=0,overflows=0,skipped=0;
 uint32_t low=capacity,high=0;
 std::atomic<bool> ready{false};
 int16_t tail[2]={};int fade=0;
 double feedback=0;
 void configure(uint32_t hz,uint32_t block){
  rate=hz;period=block;prime=std::max(4*block,hz*90u/1000u);
 }
 uint32_t buffered()const{return write.load(std::memory_order_acquire)-read.load(std::memory_order_acquire);}
 void push(const int16_t* samples,size_t n){
  auto pos=write.load(std::memory_order_relaxed);
  auto room=capacity-(pos-read.load(std::memory_order_acquire));
  if(n>room){overflows+=n-room;n=room;}
  for(size_t i=0;i<n;){
   auto offset=pos&mask;
   auto count=std::min<size_t>(capacity-offset,n-i);
   std::memcpy(queue.data()+2*offset,samples+2*i,count*4);
   pos+=uint32_t(count);i+=count;
  }
  write.store(pos,std::memory_order_release);produced+=n;
 }
 // The callback never waits, allocates, logs or calls the emulator.
 void fill(int16_t* dst,uint32_t n){
  ++callbacks;
  auto pos=read.load(std::memory_order_relaxed);
  auto available=write.load(std::memory_order_acquire)-pos;
  high=std::max(high,available);
  if(!ready.load(std::memory_order_relaxed)){
   if(available<prime){std::memset(dst,0,n*4);return;}
   ready.store(true,std::memory_order_release);fade=64;
  }
  low=std::min(low,available);
  uint32_t take=std::min(n,available);
  for(uint32_t i=0;i<take;++i){
   auto k=((pos+i)&mask)*2;
   for(int ch=0;ch<2;ch++){
    int v=queue[k+ch];if(fade)v=v*(64-fade)/64;
    tail[ch]=dst[i*2+ch]=int16_t(v);
   }
   if(fade)--fade;
  }
  read.store(pos+take,std::memory_order_release);consumed+=take;
  if(take<n){
   // De-click a genuine outage, then re-prime instead of stuttering in and out.
   ++shortages;starved+=n-take;
   int ramp=std::min(64,int(n-take));
   for(uint32_t i=take;i<n;++i)for(int ch=0;ch<2;++ch)
    dst[i*2+ch]=int16_t(tail[ch]*std::max(0,ramp-1-int(i-take))/ramp);
   ready.store(false,std::memory_order_release);
  }
 }
 static void SDLCALL feed(void* user,Uint8* data,int bytes){
  static_cast<Output*>(user)->fill(reinterpret_cast<int16_t*>(data),unsigned(bytes)/4);
 }
 double clockScale(){
  // Dampen small differences between the device and performance counter clocks.
  // Never adjust game cycles, modify the samples or throw out an audio block.
  double gap=(double(buffered())-prime-period/2.)/rate;
  feedback=.945*feedback+.055*gap;
  return 1.+std::clamp(feedback*.26,-.005,.005);
 }
 // Leave most of the initial fill intact even when the nominal clock
 // correction hits its limit. Give up a little sleep before giving up video.
 bool behind()const{return ready.load()&&buffered()<prime-period;}
 bool deferPicture(unsigned frame)const{
  if(!ready.load())return false;
  const auto depth=buffered();
  // Never tie the audio callback to a frame deadline. With less than
  // three blocks in hand, let the display reuse its latest snapshot.
  if(depth<period*3)return (frame%4)!=0;
  if(depth<prime*2/3)return (frame%2)!=0;
  return false;
 }
 bool full()const{return buffered()>prime+rate/12;}
 void report(FILE* f){
  std::fprintf(f,"Audio device %u Hz, block %u, prefill %u stereo frames\nProduced %llu, played %llu, pending %u, underruns %llu, missing %llu, overflow %llu, callback range %u-%u, render skips %llu\n",
   rate,period,prime,(unsigned long long)produced,(unsigned long long)consumed,buffered(),(unsigned long long)shortages,(unsigned long long)starved,(unsigned long long)overflows,low,high,(unsigned long long)skipped);
 }
};
static Output stream;
}

