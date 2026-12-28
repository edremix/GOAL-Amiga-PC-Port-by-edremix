// Runtime for the bounded, statically translated Goal! startup.
// No opcode decoding or CPU interpreter. Unknown I/O stops execution.
#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <string>
#include "video.hpp"
#include "audio.hpp"
#ifdef _WIN32
#define GOAL_EXPORT extern "C" __declspec(dllexport)
#else
#define GOAL_EXPORT extern "C" __attribute__((visibility("default")))
#endif
struct CPU { uint32_t d[8]; uint32_t a[8]; uint16_t sr; uint32_t pc; };
struct Devices {
 uint16_t dma=0,intena=0,intreq=0,pad=0;
 uint32_t blocked_address=0,blocked_value=0,blocked_kind=0,blocked_size=0;
 uint64_t accepted_writes=0;
 uint32_t profile=0;
 uint8_t ciaa[16]{},ciab[16]{};
 uint8_t ciaa_mask=0,ciab_mask=0,ciaa_pending=0,ciab_pending=0;
};
struct Boundary {};
struct Undo {uint32_t address; uint8_t value;};
struct Host {const uint8_t* disks[2];const uint8_t* valid[2];uint32_t disk_bytes[2];uint32_t current_disk=0;};
struct RAM {uint8_t* data;uint32_t size;Devices* devices;std::vector<Undo> undo;Host* host=nullptr;Video* video=nullptr;PaulaAudio* audio=nullptr;std::vector<AudioWrite> audio_writes;};
inline bool hardware(uint32_t address){return (address>=0xdff000&&address<=0xdff1ff)||(address>=0xbfd000&&address<=0xbfffff);}
inline uint32_t mask(unsigned n){return n==4?0xffffffffu:((1u<<(n*8))-1u);}
inline uint32_t regpart(uint32_t old,uint32_t value,unsigned n){return (old&~mask(n))|(value&mask(n));}
inline void block(RAM& r,uint32_t a,unsigned n,uint32_t value,unsigned kind){
 r.devices->blocked_address=a;r.devices->blocked_size=n;r.devices->blocked_value=value;r.devices->blocked_kind=kind;throw Boundary{};
}
inline int cia_index(uint32_t a){
 if(a>=0xbfe001&&a<=0xbfef01&&(a&255)==1)return 0;
 if(a>=0xbfd000&&a<=0xbfdf00&&(a&255)==0)return 1;
 return -1;
}
inline bool virtual_disk_change(RAM& r){
 // Both original images are attached. A completed request for the other image
 // asserts the drive's active-low change pin until the first actual read.
 // Incomplete strings during original strcpy operations are not requests.
 if(!r.host||r.size<0x2d764)return false;
 const uint8_t* name=r.data+0x2d75e;
 if(!std::memcmp(name,"disk1",6))return r.host->current_disk!=0;
 if(!std::memcmp(name,"disk2",6))return r.host->current_disk!=1;
 return false;
}
inline uint32_t cia_read(RAM& r,uint32_t a,unsigned n){
 int chip=cia_index(a);if(chip<0||n!=1)block(r,a,n,0,1);
 unsigned index=(a>>8)&15;
 uint8_t* regs=chip?r.devices->ciab:r.devices->ciaa;
 uint8_t& pending=chip?r.devices->ciab_pending:r.devices->ciaa_pending;
 uint8_t& enabled=chip?r.devices->ciab_mask:r.devices->ciaa_mask;
 if(index==13){uint8_t result=uint8_t(pending|((pending&enabled)?128:0));pending=0;return result;}
 if(index==12||index==14||index==15)return regs[index];
 // Profile 2: fixed attached disk and unpressed input pins; not a physical drive model.
 if(r.devices->profile>=2&&chip==0&&index==0){uint32_t pins=r.video?r.video->ciaa_pins:255;if(virtual_disk_change(r))pins&=~4u;return (pins&~regs[2])|(regs[0]&regs[2]);}
 if(r.devices->profile>=2&&chip==0&&index==2)return regs[2];
 block(r,a,n,0,1);return 0;
}
inline void cia_write(RAM& r,uint32_t a,uint32_t value,unsigned n){
 int chip=cia_index(a);if(chip<0||n!=1)block(r,a,n,value,2);
 unsigned index=(a>>8)&15;uint8_t* regs=chip?r.devices->ciab:r.devices->ciaa;
 if(index==13){uint8_t& enabled=chip?r.devices->ciab_mask:r.devices->ciaa_mask;uint8_t bits=uint8_t(value&31);enabled=uint8_t(value&128?enabled|bits:enabled&~bits);}
 else if(index==12)regs[index]=uint8_t(value);
 else if(r.devices->profile>=2&&chip==0&&(index==0||index==2))regs[index]=uint8_t(value);
 else if((index==14||index==15)&&!(value&0x11))regs[index]=uint8_t(value&0xef);
 else block(r,a,n,value,2);
 r.devices->accepted_writes++;
}
inline uint32_t load(RAM& r,uint32_t a,unsigned n){
 a&=0xffffff;
 if(a>r.size||n>r.size-a)throw std::out_of_range("read");
 if(hardware(a)){
  if(r.video&&a>=0xdff000&&a<=0xdff1ff){uint32_t value=0;if(video_read(r,a,n,value)){
   for(unsigned k=0;k<n;k++){r.undo.push_back({a+k,r.data[a+k]});r.data[a+k]=uint8_t(value>>(8*(n-k-1)));}return value;}
  }
  if(r.devices->profile&&cia_index(a)>=0){uint32_t value=cia_read(r,a,n);r.undo.push_back({a,r.data[a]});r.data[a]=uint8_t(value);return value;}
  block(r,a,n,0,1);
 }
 uint32_t value=0;for(unsigned k=0;k<n;k++)value=(value<<8)|r.data[a+k];return value;
}
inline void store(RAM& r,uint32_t a,uint32_t value,unsigned n){
 a&=0xffffff;
 if(a>r.size||n>r.size-a)throw std::out_of_range("write");
 if(hardware(a)){
  if(r.video&&a>=0xdff000&&a<=0xdff1ff){if(!video_write(r,a,value,n))block(r,a,n,value,2);}
  else if(r.devices->profile&&cia_index(a)>=0){cia_write(r,a,value,n);}
  else {
  uint16_t* reg=nullptr;
  if(a==0xdff096)reg=&r.devices->dma;
  if(a==0xdff09a)reg=&r.devices->intena;
  if(a==0xdff09c)reg=&r.devices->intreq;
  if(!reg||n!=2)block(r,a,n,value,2);
  uint16_t bits=uint16_t(value&0x7fff);
  *reg=uint16_t((value&0x8000)?(*reg|bits):(*reg&~bits));
  r.devices->accepted_writes++;
  }
 }
 for(unsigned k=0;k<n;k++){
  uint32_t at=a+n-k-1;r.undo.push_back({at,r.data[at]});r.data[at]=uint8_t(value>>(8*k));
 }
}
inline void host_disk(CPU& c,RAM& r){
 // Adapter boundary follows the register contract documented by the Goal!
 // WHDLoad patch. This replaces floppy transport, not game or file-parser logic.
 if(!(c.d[1]&0x80000000)){
  uint32_t selector=0x2d75e;
  unsigned disk=r.host->current_disk;
  if(load(r,selector,1)=='d'&&load(r,selector+1,1)=='i'&&load(r,selector+2,1)=='s'&&load(r,selector+3,1)=='k'){
   unsigned id=load(r,selector+4,1);if(id!='1'&&id!='2')throw std::out_of_range("unsupported disk");disk=id-'1';
  }else if(load(r,selector,1)!=0)throw std::out_of_range("unknown disk identifier");
  uint32_t start=(c.d[1]&0xffff)*512,bytes=(c.d[2]&0xffff)*512;
  if(c.d[3]&0x80000000)throw std::out_of_range("disk writes not implemented");
  if(!r.host->disks[disk]||start>r.host->disk_bytes[disk]||bytes>r.host->disk_bytes[disk]-start)throw std::out_of_range("disk read");
  for(uint32_t i=start/512;i<(start+bytes+511)/512;i++)if(!r.host->valid[disk][i])throw std::out_of_range("unrecovered sector");
  for(uint32_t k=0;k<bytes;k++)store(r,c.a[0]+k,r.host->disks[disk][start+k],1);
  r.host->current_disk=disk;
 }
 c.d[0]=0;c.pc=0x2397c;
}
inline void logic(CPU& c,uint32_t v,unsigned n){
 v&=mask(n);c.sr=uint16_t((c.sr&~15u)|(v==0?4:0)|((v>>(8*n-1))?8:0));
}
inline uint32_t subtract(CPU& c,uint32_t left,uint32_t right,unsigned n,bool write_x){
 uint32_t m=mask(n),s=1u<<(8*n-1);left&=m;right&=m;uint32_t result=(left-right)&m;
 bool carry=right>left,overflow=((left^right)&(left^result)&s)!=0;
 c.sr=uint16_t((c.sr&~(write_x?31u:15u))|(result==0?4:0)|((result&s)?8:0)|(overflow?2:0)|(carry?1:0)|((write_x&&carry)?16:0));return result;
}
inline uint32_t addition(CPU& c,uint32_t left,uint32_t right,unsigned n){
 uint32_t m=mask(n),s=1u<<(8*n-1);left&=m;right&=m;uint64_t wide=uint64_t(left)+right;
 uint32_t result=uint32_t(wide)&m;bool carry=wide>m,overflow=((~(left^right))&(left^result)&s)!=0;
 c.sr=uint16_t((c.sr&~31u)|(result==0?4:0)|((result&s)?8:0)|(overflow?2:0)|(carry?17:0));return result;
}
inline void host_protection_result(CPU& c,RAM& r){
 // SPS 1817 compatibility contract from Goal_WHD.s copylock replacement.
 // This supplies the documented result; it does not emulate Copylock.
 c.d[6]=0x16ba3b5b;store(r,0xbc,c.d[6],4);
 c.d[0]=0x7765e3b0;store(r,0x100,c.d[0],4);logic(c,c.d[0],4);
 c.pc=load(r,c.a[7],4);c.a[7]+=4;
}
inline uint32_t addition_extended(CPU& c,uint32_t left,uint32_t right,unsigned n){
 uint32_t m=mask(n),sign=1u<<(n*8-1);left&=m;right&=m;
 bool old_zero=c.sr&4;uint64_t wide=uint64_t(left)+right+((c.sr&16)?1:0);uint32_t result=uint32_t(wide)&m;
 bool carry=wide>m,overflow=(~(left^right)&(left^result)&sign)!=0;
 c.sr=uint16_t((c.sr&~31u)|((old_zero&&!result)?4:0)|((result&sign)?8:0)|(overflow?2:0)|(carry?17:0));return result;
}
inline void cpu_trap(CPU& c,RAM& r,unsigned number,uint32_t return_pc){
 if(!(c.sr&0x2000))throw std::runtime_error("user-mode trap stack not implemented");
 uint32_t target=load(r,(32+number)*4,4);if(!target)throw std::runtime_error("uninitialized trap vector");
 uint16_t sr=c.sr;c.a[7]-=4;store(r,c.a[7],return_pc,4);c.a[7]-=2;store(r,c.a[7],sr,2);
 c.sr=uint16_t((sr|0x2000)&~0x8000u);c.pc=target;
}
inline bool condition(const CPU& c,unsigned code){
 bool n=c.sr&8,z=c.sr&4,v=c.sr&2,carry=c.sr&1;
 switch(code){case 0:return true;case 1:return false;case 2:return !carry&&!z;case 3:return carry||z;
 case 4:return !carry;case 5:return carry;case 6:return !z;case 7:return z;case 8:return !v;case 9:return v;
 case 10:return !n;case 11:return n;case 12:return n==v;case 13:return n!=v;case 14:return !z&&n==v;case 15:return z||n!=v;}
 return false;
}
