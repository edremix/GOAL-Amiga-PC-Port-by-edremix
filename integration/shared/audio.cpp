#include "runtime.hpp"
#include <algorithm>
PaulaAudio::PaulaAudio(uint32_t rate):sample_rate(rate){
 if(!rate||rate>clock_rate)throw std::invalid_argument("unsupported audio output rate");pcm.reserve(rate/5+128);
}
static uint32_t location(Video& v,unsigned off){return ((uint32_t(v.regs[off/2])<<16)|v.regs[off/2+1])&0xfffffe;}
static unsigned period(Video& v,unsigned off){unsigned n=v.regs[(off+6)/2];return n?n:65536;}
static void fetch(RAM& r,AudioChannel& c,unsigned off){
 Video& v=*r.video;
 if(!c.words){c.pointer=location(v,off);c.words=v.regs[(off+4)/2];if(!c.words)c.words=65536;}
 c.word=c.pointer+1<r.size?uint16_t((unsigned(r.data[c.pointer])<<8)|r.data[c.pointer+1]):0;
 c.pointer=(c.pointer+2)&0xffffff;c.words--;c.low=false;c.sample=int8_t(c.word>>8);
}
void audio_commit(RAM& r,unsigned clocks){
 if(!r.audio||!r.video)return;PaulaAudio& a=*r.audio;Video& v=*r.video;
 if(v.adk&255)throw std::runtime_error("Paula volume/period modulation not implemented");
 for(const AudioWrite& write:r.audio_writes){
  unsigned channel=(write.offset-0xa0)/16,off=0xa0+channel*16;
  if(!(r.devices->dma&0x200)||!(r.devices->dma&(1u<<channel))){
   AudioChannel& c=a.channels[channel];c.active=true;c.manual=true;c.low=false;c.word=write.value;c.sample=int8_t(c.word>>8);c.countdown=int32_t(period(v,off));
  }
 }
 for(unsigned i=0;i<4;i++){
  AudioChannel& c=a.channels[i];unsigned off=0xa0+i*16;bool enabled=(r.devices->dma&0x200)&&(r.devices->dma&(1u<<i));
  if(enabled&&!c.dma){c.active=true;c.manual=false;c.pointer=location(v,off);c.words=v.regs[(off+4)/2];if(!c.words)c.words=65536;fetch(r,c,off);c.countdown=int32_t(period(v,off));}
  else if(!enabled&&c.dma){c.active=false;c.manual=false;c.sample=0;}
  c.dma=enabled;
  if(!c.active)continue;
  c.countdown-=int32_t(clocks);
  while(c.countdown<=0&&c.active){
   c.countdown+=int32_t(period(v,off));
   if(!c.low){c.sample=int8_t(c.word&255);c.low=true;}
   else if(c.manual){c.active=false;c.manual=false;c.sample=0;}
   else fetch(r,c,off);
  }
 }
 a.phase+=uint64_t(clocks)*a.sample_rate;
 while(a.phase>=PaulaAudio::clock_rate){
  a.phase-=PaulaAudio::clock_rate;int left=0,right=0;
  for(unsigned i=0;i<4;i++){
   unsigned volume=std::min(unsigned(v.regs[(0xa8+i*16)/2]&127),64u);
   int sample=a.channels[i].active?int(a.channels[i].sample)*int(volume)*2:0;
   if(i==0||i==3)left+=sample;else right+=sample;
  }
  a.pcm.push_back(int16_t(std::clamp(left,-32768,32767)));a.pcm.push_back(int16_t(std::clamp(right,-32768,32767)));
 }
 r.audio_writes.clear();
}
