// Functional OCS video subset. Raster coupling: 2 color clocks/instruction.
// Not a cycle-accurate CPU/DMA contention model. Unknown modes are rejected.
#include "runtime.hpp"
#include <algorithm>
static uint16_t word(RAM& r,uint32_t a){return uint16_t(load(r,a,2));}
static uint32_t pointer(Video& v,unsigned off){return ((uint32_t(v.regs[off/2])<<16)|v.regs[off/2+1])&0xffffff;}
static void set_pointer(Video& v,unsigned off,uint32_t a){v.regs[off/2]=uint16_t(a>>16);v.regs[off/2+1]=uint16_t(a);}
static bool writable(unsigned off){
 if(off==0x1fe)return true; // NOOP, used to pad Copper lists.
 if(off>=0xe0&&off<=0xfe)return true;
 // Paula register state is consumed by the audio mixer after instruction commit.
 if(off>=0xa0&&off<=0xda&&off%16<=10)return true;
 if(off>=0x120&&off<=0x1be)return true;
 switch(off){case 0x36:case 0x40:case 0x42:case 0x44:case 0x46:case 0x48:case 0x4a:case 0x4c:case 0x4e:case 0x50:case 0x52:case 0x54:case 0x56:case 0x58:
 case 0x60:case 0x62:case 0x64:case 0x66:case 0x70:case 0x72:case 0x74:case 0x80:case 0x82:case 0x84:case 0x86:case 0x88:case 0x8a:
 case 0x8e:case 0x90:case 0x92:case 0x94:case 0x96:case 0x98:case 0x9a:case 0x9c:case 0x9e:case 0x100:case 0x102:case 0x104:case 0x108:case 0x10a:return true;default:return false;}
}
static void line_blit(RAM& r,uint16_t size){
 Video& v=*r.video;uint16_t con0=v.regs[0x40/2],con1=v.regs[0x42/2];
 // Bounded solid-line path; reject untested texture/channel combinations.
 if((size&63)!=2||(con0&0xf00)!=0xb00||v.regs[0x74/2]!=0x8000||v.regs[0x72/2]!=0xffff||v.regs[0x44/2]!=0xffff)
  throw std::runtime_error("unsupported line texture/channel configuration");
 uint32_t cp=pointer(v,0x48),dp=pointer(v,0x54);if(cp!=dp)throw std::runtime_error("distinct line C/D pointers unsupported");
 int pitch=int16_t(v.regs[0x60/2]);if(pitch!=int16_t(v.regs[0x66/2]))throw std::runtime_error("distinct line C/D pitches unsupported");
 unsigned shift=con0>>12,count=size>>6;if(!count)count=1024;
 uint16_t error=v.regs[0x52/2];bool negative=con1&0x40,allzero=true,dotted=false;
 auto xstep=[&](bool left){if(left){if(!shift){shift=15;cp-=2;}else --shift;}else{if(++shift==16){shift=0;cp+=2;}}};
 auto ystep=[&](bool up){cp+=up?-pitch:pitch;dotted=false;};
 for(unsigned k=0;k<count;k++){
  uint32_t a=((con1&2)&&dotted)?0:0x8000u>>shift,b=0xffff,c=word(r,cp),result=0;
  for(unsigned i=0;i<8;i++)if(con0&(1u<<i))result|=(i&4?a:~a)&(i&2?b:~b)&(i&1?c:~c);
  result&=65535;allzero&=result==0;store(r,dp,result,2);dotted=true;
  bool minor=!negative;error=uint16_t(error+v.regs[(negative?0x62:0x64)/2]);
  if(minor){if(con1&0x10)ystep(con1&8);else xstep(con1&8);}
  if(con1&0x10)xstep(con1&4);else ystep(con1&4);
  negative=int16_t(error)<0;dp=cp;
 }
 set_pointer(v,0x48,cp);set_pointer(v,0x54,dp);v.regs[0x52/2]=error;
 v.regs[0x40/2]=uint16_t((con0&0xfff)|(shift<<12));
 v.regs[0x42/2]=uint16_t((con1&~0x40)|(negative?0x40:0));v.blits++;v.blitzero=allzero;
}
static void blit(RAM& r,uint16_t size){
 Video& v=*r.video;uint16_t con0=v.regs[0x40/2],con1=v.regs[0x42/2];
 if(con1&1){line_blit(r,size);return;}
 if(con1&0x19)throw std::runtime_error("unsupported line/fill blitter mode");
 unsigned width=size&63,height=size>>6;if(!width)width=64;if(!height)height=1024;
 bool descending=con1&2;int direction=descending?-1:1;
 uint32_t ap=pointer(v,0x50),bp=pointer(v,0x4c),cp=pointer(v,0x48),dp=pointer(v,0x54);
 int am=int16_t(v.regs[0x64/2]),bm=int16_t(v.regs[0x62/2]),cm=int16_t(v.regs[0x60/2]),dm=int16_t(v.regs[0x66/2]);
 unsigned ash=con0>>12,bsh=con1>>12;uint32_t pa=0,pb=0;bool allzero=true;
 for(unsigned y=0;y<height;y++){
  for(unsigned x=0;x<width;x++){
   uint32_t a=(con0&0x800)?word(r,ap):v.regs[0x74/2],b=(con0&0x400)?word(r,bp):v.regs[0x72/2],c=(con0&0x200)?word(r,cp):v.regs[0x70/2];
   if(!x)a&=v.regs[0x44/2];if(x==width-1)a&=v.regs[0x46/2];
   uint32_t aa,bb;
   if(descending){aa=((a<<ash)|(ash?pa>>(16-ash):0))&65535;bb=((b<<bsh)|(bsh?pb>>(16-bsh):0))&65535;}
   else{aa=(((pa<<16)|a)>>ash)&65535;bb=(((pb<<16)|b)>>bsh)&65535;}
   pa=a;pb=b;uint32_t result=0;
   for(unsigned i=0;i<8;i++)if(con0&(1u<<i))result|=(i&4?aa:~aa)&(i&2?bb:~bb)&(i&1?c:~c);
   result&=65535;allzero&=result==0;
   if(con0&0x100){store(r,dp,result,2);dp+=2*direction;}
   if(con0&0x800)ap+=2*direction;if(con0&0x400)bp+=2*direction;if(con0&0x200)cp+=2*direction;
  }
  if(con0&0x800)ap+=am*direction;if(con0&0x400)bp+=bm*direction;if(con0&0x200)cp+=cm*direction;if(con0&0x100)dp+=dm*direction;
 }
 set_pointer(v,0x50,ap);set_pointer(v,0x4c,bp);set_pointer(v,0x48,cp);set_pointer(v,0x54,dp);v.blits++;v.blitzero=allzero;
}
static void write_word(RAM& r,unsigned off,uint16_t value){
 Video& v=*r.video;uint16_t* control=nullptr;
 if(off==0x96)control=&r.devices->dma;if(off==0x9a)control=&r.devices->intena;if(off==0x9c)control=&r.devices->intreq;
 if(control){uint16_t bits=value&0x7fff;*control=uint16_t(value&0x8000?*control|bits:*control&~bits);return;}
 if(off==0x9e){uint32_t bits=value&0x7fff;v.adk=value&0x8000?v.adk|bits:v.adk&~bits;return;}
 if(off==0x36){v.joy0=(v.joy0&0x0303)|(value&0xfcfc);v.joy1=(v.joy1&0x0303)|(value&0xfcfc);}
 v.regs[off/2]=value;
 if(r.audio&&off>=0xaa&&off<=0xda&&(off&15)==10)r.audio_writes.push_back({uint16_t(off),value});
 if(off==0x88||off==0x8a){v.cop=pointer(v,off==0x88?0x80:0x84);v.running=1;}
 if(off==0x58)blit(r,value);
}
bool video_write(RAM& r,uint32_t a,uint32_t value,unsigned n){
 unsigned off=a-0xdff000;if((n!=2&&n!=4)||(off&1))return false;
 for(unsigned k=0;k<n;k+=2)if(!writable(off+k))return false;
 for(unsigned k=0;k<n;k+=2)write_word(r,off+k,uint16_t(value>>(8*(n-2-k))));
 r.devices->accepted_writes++;return true;
}
bool video_read(RAM& r,uint32_t a,unsigned n,uint32_t& result){
 Video& v=*r.video;unsigned line=unsigned(v.ticks/227)%312,h=unsigned(v.ticks%227);result=0;
 // A word read also strobes COPJMP; its undriven readback is modeled as zero.
 if(n==2&&(a==0xdff088||a==0xdff08a)){v.cop=pointer(v,a==0xdff088?0x80:0x84);v.running=1;return true;}
 for(unsigned k=0;k<n;k++){
  unsigned off=a+k-0xdff000;uint16_t value=0;
  switch(off&~1u){case 2:value=uint16_t(r.devices->dma|(v.blitzero?0x2000:0));break;case 4:value=(line>>8)&1;break;
   case 6:value=uint16_t(((line&255)<<8)|h);break;case 0xa:value=uint16_t(v.joy0);break;case 0xc:value=uint16_t(v.joy1);break;case 0x16:value=uint16_t(v.pot_pins);break;
   case 0x1c:value=r.devices->intena;break;case 0x1e:value=r.devices->intreq;break;default:return false;}
  result=(result<<8)|((value>>(off&1?0:8))&255);
 }
 return true;
}
static void copper(RAM& r,unsigned line,unsigned h){
 Video& v=*r.video;if((r.devices->dma&0x280)!=0x280||!v.running)return;
 // Keep the pending 4/6-clock instruction delay above running's enable bit.
 // No extra host pointers/ABI fields are needed in portable saved states.
 unsigned delay=v.running>>1;
 if(delay>2){v.running-=4;return;}
 v.running=1;
 unsigned beam=((line&255)<<8)|(h&0xfe);
  uint16_t one=word(r,v.cop),two=word(r,v.cop+2);
  if(one==0xffff&&two==0xfffe){v.running=0;return;}
  if(!(one&1)){unsigned off=one&0x1fe;if(!writable(off))throw std::runtime_error("unsupported copper register");uint32_t pc=v.cop;write_word(r,off,two);v.moves++;if(off!=0x88&&off!=0x8a)v.cop=pc+4;v.running=9;}
  else{unsigned compare=(two&0x7ffe)|0x8000;bool ready=(beam&compare)>=(one&compare);
   if(two&1){v.cop+=ready?8:4;v.running=9;}else if(ready){v.cop+=4;v.running=13;}}
}
static void sprites(RAM& r,unsigned line,unsigned row,const uint8_t* playfield,const uint8_t* second,bool dual){
 Video& v=*r.video;if((r.devices->dma&0x220)!=0x220||!v.pixels)return;
 struct SpriteRow{bool active=false,attached=false;int start=0;uint16_t a=0,b=0;};SpriteRow rows[8];
 for(unsigned sprite=0;sprite<8;sprite++){
  uint32_t address=pointer(v,0x120+sprite*4);
  for(unsigned segment=0;segment<128;segment++){
   uint16_t pos=word(r,address),ctl=word(r,address+2);unsigned first=(pos>>8)|((ctl&4)<<6),last=(ctl>>8)|((ctl&2)<<7);
   if(last<=first||line<first)break;if(line>=last){address+=4+(last-first)*4;continue;}
   SpriteRow& data=rows[sprite];data.active=true;data.attached=ctl&0x80;
   data.start=int(((pos&255)<<1)|(ctl&1))-int(v.regs[0x8e/2]&255);
   data.a=word(r,address+4+(line-first)*4);data.b=word(r,address+6+(line-first)*4);break;
  }
 }
 auto sample=[](const SpriteRow& data,int x)->unsigned{int bit=x-data.start;if(!data.active||bit<0||bit>=16)return 0;return ((data.a>>(15-bit))&1)|(((data.b>>(15-bit))&1)<<1);};
 auto paint=[&](unsigned pair,int x,unsigned index){
  if(x<0||x>=320)return;unsigned priority=(v.regs[0x104/2]>>3)&7;
  if(dual){if((playfield[x]&&pair>=(v.regs[0x104/2]&7))||(second[x]&&pair>=priority))return;}
  else if(playfield[x]&&pair>=priority)return;
  uint16_t color=v.regs[(0x180+2*index)/2];unsigned at=(row*320+unsigned(x))*3;
  v.pixels[at]=uint8_t(((color>>8)&15)*17);v.pixels[at+1]=uint8_t(((color>>4)&15)*17);v.pixels[at+2]=uint8_t((color&15)*17);
 };
 for(int pair=3;pair>=0;pair--){
  const SpriteRow& even=rows[pair*2];const SpriteRow& odd=rows[pair*2+1];
  if(odd.active&&odd.attached){for(int x=0;x<320;x++){unsigned index=sample(even,x)|(sample(odd,x)<<2);if(index)paint(unsigned(pair),x,16+index);}}
  else for(int channel=pair*2+1;channel>=pair*2;channel--){const SpriteRow& data=rows[channel];if(!data.active)continue;
   for(int bit=0;bit<16;bit++){int x=data.start+bit;unsigned index=sample(data,x);if(index)paint(unsigned(pair),x,16+unsigned(pair)*4+index);}
  }
 }
}
static void render_line(RAM& r,unsigned line){
 Video& v=*r.video;unsigned start=v.regs[0x8e/2]>>8,low_stop=v.regs[0x90/2]>>8;
 unsigned stop=low_stop|((low_stop&0x80)?0:0x100);
 if(line<start||line-start>=256)return;
 if(v.pixels){uint16_t color=v.regs[0x180/2];for(unsigned x=0;x<320;x++){unsigned at=((line-start)*320+x)*3;v.pixels[at]=uint8_t(((color>>8)&15)*17);v.pixels[at+1]=uint8_t(((color>>4)&15)*17);v.pixels[at+2]=uint8_t((color&15)*17);}}
 if(line>=stop)return;
 uint8_t playfield[320]{},second[320]{};
 unsigned mode=v.regs[0x100/2],planes=(mode>>12)&7;
 if((r.devices->dma&0x300)!=0x300||!planes){sprites(r,line,line-start,playfield,second,false);return;}
 bool dual=mode&0x400;
 if(planes>(dual?6:5)||(mode&(0x8000|0x800|4)))throw std::runtime_error("unsupported bitplane display mode");
 unsigned fetch=((v.regs[0x94/2]-v.regs[0x92/2])/8+1)*2;if(fetch!=40&&fetch!=42)throw std::runtime_error("unsupported video fetch width");
 int crop=int(v.regs[0x8e/2]&255)-int(v.regs[0x92/2])*2-17;
 uint32_t ptrs[6]{};for(unsigned p=0;p<planes;p++)ptrs[p]=pointer(v,0xe0+4*p);
 if(v.pixels)for(unsigned x=0;x<320;x++){
  unsigned index=0,pf1=0,pf2=0;for(unsigned p=0;p<planes;p++){
   int source=int(x)+crop-int((v.regs[0x102/2]>>(p%2?4:0))&15);unsigned bit=0;
   if(source>=0&&source<int(fetch*8)){if(ptrs[p]+unsigned(source)/8>=r.size)throw std::out_of_range("bitplane read");bit=(r.data[ptrs[p]+unsigned(source)/8]>>(7-source%8))&1;}
   index|=bit<<p;if(p%2)pf2|=bit<<(p/2);else pf1|=bit<<(p/2);
  }
  if(dual){playfield[x]=uint8_t(pf1);second[x]=uint8_t(pf2);index=pf2&&(!pf1||(v.regs[0x104/2]&0x40))?8+pf2:pf1;}
  else playfield[x]=uint8_t(index);
  uint16_t color=v.regs[(0x180+index*2)/2];unsigned at=((line-start)*320+x)*3;
  v.pixels[at]=uint8_t(((color>>8)&15)*17);v.pixels[at+1]=uint8_t(((color>>4)&15)*17);v.pixels[at+2]=uint8_t((color&15)*17);
 }
 sprites(r,line,line-start,playfield,second,dual);
 for(unsigned p=0;p<planes;p++){int mod=int16_t(v.regs[(p%2?0x10a:0x108)/2]);set_pointer(v,0xe0+p*4,ptrs[p]+fetch+mod);}
}
void video_advance(CPU& c,RAM& r){
 Video& v=*r.video;uint64_t old=v.ticks/227;unsigned old_h=unsigned(v.ticks%227);v.ticks+=2;
 unsigned line=unsigned(v.ticks/227)%312,h=unsigned(v.ticks%227);
 if(v.ticks/227!=old){
  if(!line){
   // A lowered menu window can leave part of our 256-row output below the
   // last physical PAL line. Those rows are blank, never old frame pixels.
   unsigned blank=std::min(256u,312u-(v.regs[0x8e/2]>>8));
   if(v.pixels)std::fill(v.pixels+blank*320*3,v.pixels+320*256*3,0);
   v.frames++;r.devices->intreq|=0x20;v.cop=pointer(v,0x80);v.running=1;
  }
 }
 copper(r,line,h);
 // Fetch after the early-line Copper pointer writes, rather than before
 // them at H=0. This is still a functional line renderer, not DMA contention.
 if(v.ticks/227==old&&old_h<0x38&&h>=0x38)render_line(r,line);
 unsigned level=0;
 if(r.devices->ciaa_pending&r.devices->ciaa_mask&8)r.devices->intreq|=8;
 if((r.devices->intena&0x4000)&&(r.devices->intreq&r.devices->intena&0x20)&&((c.sr>>8)&7)<3)level=3;
 else if((r.devices->intena&0x4000)&&(r.devices->intreq&r.devices->intena&8)&&((c.sr>>8)&7)<2)level=2;
 if(level){if(!(c.sr&0x2000))throw std::runtime_error("user-mode interrupt stack not implemented");
  uint32_t pc=c.pc;uint16_t sr=c.sr;c.a[7]-=4;store(r,c.a[7],pc,4);c.a[7]-=2;store(r,c.a[7],sr,2);
  c.sr=uint16_t((sr&~0x700)|0x2000|(level<<8));c.pc=load(r,(24+level)*4,4);v.interrupts++;
 }
}
