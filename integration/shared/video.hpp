#pragma once
#include <cstdint>
struct CPU;struct RAM;
struct Video {
 uint64_t ticks=0;
 uint32_t frames=0,cop=0,running=0,blits=0,blitzero=0,moves=0,interrupts=0;
 uint16_t regs[256]{};
 uint32_t adk=0;
 uint8_t* pixels=nullptr;
 uint32_t joy0=0,joy1=0,ciaa_pins=255,pot_pins=65535;
};
bool video_read(RAM&,uint32_t,unsigned,uint32_t&);
bool video_write(RAM&,uint32_t,uint32_t,unsigned);
void video_advance(CPU&,RAM&);
