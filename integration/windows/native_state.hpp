#pragma once
#include "runtime.hpp"
#include <algorithm>

// Fixed little-endian scalar format; never serializes host pointers or ABI
// padding. The bundled state was produced by the original game at kickoff.
inline std::vector<uint8_t> original_state_bytes(const CPU& c,const Devices& d,const Host& host,const Video& v,
 const std::vector<uint8_t>& memory,const std::vector<uint8_t>& pixels){
 if(memory.size()!=0x1000000||pixels.size()!=320*256*3||host.current_disk>1)throw std::runtime_error("invalid state geometry");
 std::vector<uint8_t> out{'G','O','A','L','S','T','0','1'};out.reserve(17024340);
 auto u32=[&](uint32_t n){for(unsigned i=0;i<4;i++)out.push_back(uint8_t(n>>(8*i)));};
 auto u64=[&](uint64_t n){u32(uint32_t(n));u32(uint32_t(n>>32));};
 u32(1);u32(uint32_t(memory.size()));u32(uint32_t(pixels.size()));
 for(auto n:c.d)u32(n);for(auto n:c.a)u32(n);u32(c.sr);u32(c.pc);
 u32(d.dma);u32(d.intena);u32(d.intreq);u32(d.pad);u32(d.blocked_address);u32(d.blocked_value);u32(d.blocked_kind);u32(d.blocked_size);u64(d.accepted_writes);u32(d.profile);
 for(auto n:d.ciaa)u32(n);for(auto n:d.ciab)u32(n);u32(d.ciaa_mask);u32(d.ciab_mask);u32(d.ciaa_pending);u32(d.ciab_pending);u32(host.current_disk);
 u64(v.ticks);u32(v.frames);u32(v.cop);u32(v.running);u32(v.blits);u32(v.blitzero);u32(v.moves);u32(v.interrupts);
 for(auto n:v.regs)u32(n);u32(v.adk);u32(v.joy0);u32(v.joy1);u32(v.ciaa_pins);u32(v.pot_pins);
 out.insert(out.end(),memory.begin(),memory.end());out.insert(out.end(),pixels.begin(),pixels.end());return out;
}
inline void restore_original_state(CPU& cpu,Devices& devices,Host& host,Video& video,
 std::vector<uint8_t>& memory,std::vector<uint8_t>& pixels,const std::vector<uint8_t>& file){
 size_t at=0;
 auto bytes=[&](size_t n){if(at>file.size()||n>file.size()-at)throw std::runtime_error("truncated original state");size_t start=at;at+=n;return start;};
 auto u32=[&](){size_t p=bytes(4);return uint32_t(file[p])|(uint32_t(file[p+1])<<8)|(uint32_t(file[p+2])<<16)|(uint32_t(file[p+3])<<24);};
 auto u64=[&](){uint64_t low=u32();return low|(uint64_t(u32())<<32);};
 if(file.size()<8||std::memcmp(file.data(),"GOALST01",8))throw std::runtime_error("unknown original state");at=8;
 if(u32()!=1||u32()!=0x1000000||u32()!=320*256*3)throw std::runtime_error("unsupported original state geometry");
 CPU c{};Devices d{};Video v{};
 for(auto& n:c.d)n=u32();for(auto& n:c.a)n=u32();c.sr=uint16_t(u32());c.pc=u32();
 d.dma=uint16_t(u32());d.intena=uint16_t(u32());d.intreq=uint16_t(u32());d.pad=uint16_t(u32());
 d.blocked_address=u32();d.blocked_value=u32();d.blocked_kind=u32();d.blocked_size=u32();d.accepted_writes=u64();d.profile=u32();
 for(auto& n:d.ciaa)n=uint8_t(u32());for(auto& n:d.ciab)n=uint8_t(u32());
 d.ciaa_mask=uint8_t(u32());d.ciab_mask=uint8_t(u32());d.ciaa_pending=uint8_t(u32());d.ciab_pending=uint8_t(u32());
 uint32_t disk=u32();if(disk>1)throw std::runtime_error("invalid original state disk");
 v.ticks=u64();v.frames=u32();v.cop=u32();v.running=u32();v.blits=u32();v.blitzero=u32();v.moves=u32();v.interrupts=u32();
 for(auto& n:v.regs)n=uint16_t(u32());v.adk=u32();v.joy0=u32();v.joy1=u32();v.ciaa_pins=u32();v.pot_pins=u32();
 size_t ram=bytes(0x1000000),rgb=bytes(320*256*3);if(at!=file.size())throw std::runtime_error("trailing original state data");
 memory.assign(file.begin()+ram,file.begin()+ram+0x1000000);pixels.assign(file.begin()+rgb,file.begin()+rgb+320*256*3);
 cpu=c;devices=d;host.current_disk=disk;video=v;video.pixels=pixels.data();
}
