"""Bounded OCS video reference for the native port.

Functional PAL-like 312x227 color-clock raster. CPU coupling currently uses
two color clocks per translated instruction, NOT cycle-accurate DMA timing.
Unsupported video modes and blitter modes raise instead of silently guessing.
"""
from pathlib import Path
import struct
import zlib
from unicorn.m68k_const import *


class Video:
    def __init__(self,uc,capture=None,render=True):
        self.u=uc;self.ticks=0;self.frames=0;self.regs=[0]*256
        # Original boot at $1248 sets $8650, then clears $01af: DMAEN
        # and the blitter/disk controls remain active when master.dex starts.
        self.dma=0x650;self.intena=0;self.intreq=0;self.adk=0
        self.cop=0;self.running=False;self.blits=0;self.blitzero=False
        self.pixels=bytearray(320*256*3);self.capture=capture;self.captured=[]
        self.moves=0;self.irq_count=0
        self.ipl=7
        self.ciaa_pins=255
        self.joy0=0;self.joy1=0
        self.render_pixels=render

    def word(self,addr):return int.from_bytes(self.u.mem_read(addr&0xffffff,2),'big')
    def raw_store(self,addr,value):self.u.mem_write(addr&0xffffff,(value&65535).to_bytes(2,'big'))
    def pointer(self,offset):return ((self.regs[offset//2]<<16)|self.regs[offset//2+1])&0xffffff
    def set_pointer(self,offset,value):self.regs[offset//2]=(value>>16)&65535;self.regs[offset//2+1]=value&65535

    @staticmethod
    def writable(off):
        if off==0x1fe:return True
        return off in [0x36,0x40,0x42,0x44,0x46,0x48,0x4a,0x4c,0x4e,0x50,0x52,0x54,0x56,0x58,0x60,0x62,0x64,0x66,0x70,0x72,0x74,0x80,0x82,0x84,0x86,0x88,0x8a,0x8e,0x90,0x92,0x94,0x96,0x98,0x9a,0x9c,0x9e,0x100,0x102,0x104,0x108,0x10a] or 0xe0<=off<=0xfe or 0xa0<=off<=0xda and off%16<=10 or 0x120<=off<=0x17e or 0x180<=off<=0x1be

    def write(self,address,size,value):
        off=address-0xdff000
        if size not in [2,4] or off&1:return False
        if not all(self.writable(off+k) for k in range(0,size,2)):return False
        for k in range(0,size,2):self.write_word(off+k,(value>>(8*(size-2-k)))&65535)
        return True

    def write_word(self,off,value):
        if off in [0x96,0x9a,0x9c,0x9e]:
            field={0x96:'dma',0x9a:'intena',0x9c:'intreq',0x9e:'adk'}[off]
            old=getattr(self,field);bits=value&0x7fff
            setattr(self,field,old|bits if value&0x8000 else old&~bits)
            return
        if off==0x36:
            # JOYTEST changes bits 7..2 of all four mouse counters.
            self.joy0=(self.joy0&0x0303)|(value&0xfcfc)
            self.joy1=(self.joy1&0x0303)|(value&0xfcfc)
        self.regs[off//2]=value
        if off in [0x88,0x8a]:self.cop=self.pointer(0x80 if off==0x88 else 0x84);self.running=True
        if off==0x58:self.blit(value)

    def read(self,address,size):
        if size==2 and address in [0xdff088,0xdff08a]:
            self.cop=self.pointer(0x80 if address==0xdff088 else 0x84);self.running=True;return 0
        v=(self.ticks//227)%312;h=self.ticks%227
        values={2:self.dma|(0x2000 if self.blitzero else 0),4:(v>>8)&1,6:((v&255)<<8)|h,0xa:self.joy0,0xc:self.joy1,0x16:0xffff,0x1c:self.intena,0x1e:self.intreq}
        out=0
        for k in range(size):
            off=address+k-0xdff000;word=values.get(off&~1)
            if word is None:return None
            out=(out<<8)|((word>>(0 if off&1 else 8))&255)
        return out

    def line_blit(self,size):
        con0,con1=self.regs[0x40//2],self.regs[0x42//2]
        if size&63!=2 or con0&0xf00!=0xb00 or self.regs[0x74//2]!=0x8000 or self.regs[0x72//2]!=0xffff or self.regs[0x44//2]!=0xffff:
            raise RuntimeError('Unsupported line texture/channel configuration')
        cp=self.pointer(0x48)
        if cp!=self.pointer(0x54):raise RuntimeError('Distinct line C/D pointers unsupported')
        pitch=self.regs[0x60//2];pitch=pitch-65536 if pitch&32768 else pitch
        if self.regs[0x60//2]!=self.regs[0x66//2]:raise RuntimeError('Distinct line C/D pitches unsupported')
        x=con0>>12;error=self.regs[0x52//2];negative=bool(con1&0x40);dotted=False;zero=True
        def move(horizontal,reverse):
            nonlocal x,cp,dotted
            if horizontal:
                x+=-1 if reverse else 1
                if x<0:x=15;cp-=2
                elif x>15:x=0;cp+=2
            else:cp+=-pitch if reverse else pitch;dotted=False
        for _ in range(size>>6 or 1024):
            a=0 if con1&2 and dotted else 0x8000>>x;c=self.word(cp);result=0
            for i in range(8):
                if con0&(1<<i):result|=(a if i&4 else ~a)&(0xffff if i&2 else 0)&(c if i&1 else ~c)
            result&=65535;zero&=result==0;self.raw_store(cp,result);dotted=True
            minor=not negative;error=(error+self.regs[(0x62 if negative else 0x64)//2])&65535
            if minor:move(not bool(con1&0x10),bool(con1&8))
            move(bool(con1&0x10),bool(con1&4));negative=bool(error&32768)
        self.set_pointer(0x48,cp);self.set_pointer(0x54,cp);self.regs[0x52//2]=error
        self.regs[0x40//2]=(con0&0xfff)|(x<<12)
        self.regs[0x42//2]=(con1&~0x40)|(0x40 if negative else 0)
        self.blits+=1;self.blitzero=zero

    def blit(self,size):
        con0,con1=self.regs[0x40//2],self.regs[0x42//2]
        if con1&1:self.line_blit(size);return
        if con1&0x19:raise RuntimeError(f'Unsupported line/fill blit CON1={con1:04x}')
        width=size&63 or 64;height=size>>6 or 1024;descending=bool(con1&2);direction=-1 if descending else 1
        ap,bp,cp,dp=[self.pointer(o) for o in [0x50,0x4c,0x48,0x54]]
        am,bm,cm,dm=[struct.unpack('>h',self.regs[o//2].to_bytes(2,'big'))[0] for o in [0x64,0x62,0x60,0x66]]
        ash,bsh=con0>>12,con1>>12;pa=pb=0;allzero=True
        for y in range(height):
            for x in range(width):
                a=self.word(ap) if con0&0x800 else self.regs[0x74//2]
                b=self.word(bp) if con0&0x400 else self.regs[0x72//2]
                c=self.word(cp) if con0&0x200 else self.regs[0x70//2]
                if x==0:a&=self.regs[0x44//2]
                if x==width-1:a&=self.regs[0x46//2]
                if descending:
                    aa=((a<<ash)|(pa>>(16-ash) if ash else 0))&65535
                    bb=((b<<bsh)|(pb>>(16-bsh) if bsh else 0))&65535
                else:
                    aa=((pa<<16)|a)>>ash&65535;bb=((pb<<16)|b)>>bsh&65535
                pa,pb=a,b;result=0
                for i in range(8):
                    if con0&(1<<i):result|=(aa if i&4 else ~aa)&(bb if i&2 else ~bb)&(c if i&1 else ~c)
                result&=65535;allzero&=result==0
                if con0&0x100:self.raw_store(dp,result);dp+=2*direction
                if con0&0x800:ap+=2*direction
                if con0&0x400:bp+=2*direction
                if con0&0x200:cp+=2*direction
            if con0&0x800:ap+=am*direction
            if con0&0x400:bp+=bm*direction
            if con0&0x200:cp+=cm*direction
            if con0&0x100:dp+=dm*direction
        for off,value in zip([0x50,0x4c,0x48,0x54],[ap,bp,cp,dp]):self.set_pointer(off,value)
        self.blits+=1;self.blitzero=allzero

    def copper(self,line,h):
        if self.dma&0x280!=0x280 or not self.running:return
        delay=int(self.running)>>1
        if delay>2:self.running-=4;return
        self.running=1;beam=((line&255)<<8)|(h&0xfe)
        one,two=self.word(self.cop),self.word(self.cop+2)
        if one==0xffff and two==0xfffe:self.running=0;return
        if not one&1:
            off=one&0x1fe
            if not self.writable(off):raise RuntimeError(f'Unsupported Copper MOVE {off:03x}')
            pc=self.cop;self.write_word(off,two);self.moves+=1
            if off not in [0x88,0x8a]:self.cop=pc+4
            self.running=9
        else:
            mask=(two&0x7ffe)|0x8000;ready=(beam&mask)>=(one&mask)
            if two&1:self.cop+=8 if ready else 4;self.running=9
            elif ready:self.cop+=4;self.running=13

    def sprites(self,line,row,playfield,second,dual):
        if self.dma&0x220!=0x220 or not self.render_pixels:return
        priority=(self.regs[0x104//2]>>3)&7;rows=[None]*8
        for sprite in range(8):
            address=self.pointer(0x120+sprite*4)
            for _ in range(128):
                pos,ctl=self.word(address),self.word(address+2)
                first=(pos>>8)|((ctl&4)<<6);last=(ctl>>8)|((ctl&2)<<7)
                if last<=first or line<first:break
                if line>=last:address+=4+(last-first)*4;continue
                x=(pos&255)*2+(ctl&1)-(self.regs[0x8e//2]&255)
                rows[sprite]=(x,self.word(address+4+(line-first)*4),self.word(address+6+(line-first)*4),bool(ctl&0x80));break
        def sample(data,x):
            if data is None or not data[0]<=x<data[0]+16:return 0
            bit=15-(x-data[0]);return ((data[1]>>bit)&1)|(((data[2]>>bit)&1)<<1)
        def paint(pair,x,index):
            if not 0<=x<320:return
            if dual:
                if playfield[x] and pair>=(self.regs[0x104//2]&7) or second[x] and pair>=priority:return
            elif playfield[x] and pair>=priority:return
            color=self.regs[(0x180+2*index)//2];at=(row*320+x)*3
            self.pixels[at:at+3]=bytes([((color>>8)&15)*17,((color>>4)&15)*17,(color&15)*17])
        for pair in range(3,-1,-1):
            even,odd=rows[pair*2:pair*2+2]
            if odd is not None and odd[3]:
                for x in range(320):
                    index=sample(even,x)|(sample(odd,x)<<2)
                    if index:paint(pair,x,16+index)
            else:
                for data in [odd,even]:
                    if data is None:continue
                    for x in range(data[0],data[0]+16):
                        index=sample(data,x)
                        if index:paint(pair,x,16+pair*4+index)

    def render_line(self,line):
        start=self.regs[0x8e//2]>>8;low_stop=self.regs[0x90//2]>>8;stop=low_stop|(0 if low_stop&128 else 256)
        if not 0<=line-start<256:return
        row=line-start
        if self.render_pixels:
            color=self.regs[0x180//2];rgb=bytes([((color>>8)&15)*17,((color>>4)&15)*17,(color&15)*17])
            self.pixels[row*960:(row+1)*960]=rgb*320
        if line>=stop:return
        mode=self.regs[0x100//2];planes=(mode>>12)&7
        if self.dma&0x300!=0x300 or not planes:self.sprites(line,row,[0]*320,[0]*320,False);return
        dual=bool(mode&0x400)
        if planes>(6 if dual else 5) or mode&(0x8000|0x800|4):raise RuntimeError(f'Unsupported display BPLCON0={mode:04x}')
        fetch=((self.regs[0x94//2]-self.regs[0x92//2])//8+1)*2
        if fetch not in [40,42]:raise RuntimeError(f'Unsupported fetch width {fetch}')
        crop=(self.regs[0x8e//2]&255)-self.regs[0x92//2]*2-17
        ptrs=[self.pointer(0xe0+4*p) for p in range(planes)]
        if self.render_pixels:
            rows=[bytes(self.u.mem_read(ptr,fetch)) for ptr in ptrs]
            playfield=[];second=[]
            for x in range(320):
                bits=[]
                for p in range(planes):
                    source=x+crop-((self.regs[0x102//2]>>(4 if p%2 else 0))&15)
                    bits.append((rows[p][source//8]>>(7-source%8))&1 if 0<=source<fetch*8 else 0)
                if dual:
                    one=sum(bits[p]<<(p//2) for p in range(0,planes,2));two=sum(bits[p]<<(p//2) for p in range(1,planes,2))
                    playfield.append(one);second.append(two)
                    index=8+two if two and (not one or self.regs[0x104//2]&0x40) else one
                else:index=sum(bit<<p for p,bit in enumerate(bits));playfield.append(index)
                color=self.regs[(0x180+index*2)//2]
                at=(row*320+x)*3
                self.pixels[at:at+3]=bytes([((color>>8)&15)*17,((color>>4)&15)*17,(color&15)*17])
            self.sprites(line,row,playfield,second,dual)
        for p,ptr in enumerate(ptrs):
            mod=self.regs[(0x108 if p%2==0 else 0x10a)//2];mod=mod-65536 if mod&32768 else mod
            self.set_pointer(0xe0+4*p,ptr+fetch+mod)

    def advance(self,sr=None):
        if sr is not None:self.ipl=(sr>>8)&7
        old=self.ticks//227;old_h=self.ticks%227;self.ticks+=2;new=self.ticks//227;line=new%312;h=self.ticks%227
        if new!=old:
            line=new%312
            if line==0:
                if self.render_pixels:
                    blank=min(256,312-(self.regs[0x8e//2]>>8))
                    self.pixels[blank*960:]=bytes((256-blank)*960)
                self.frames+=1;self.intreq|=0x20
                if self.capture and any(self.pixels):
                    name=Path(self.capture)/f'reference-frame-{self.frames:04d}.png';self.save_png(name);self.captured.append(str(name))
                self.cop=self.pointer(0x80);self.running=True
        self.copper(line,h)
        if new==old and old_h<0x38<=h:self.render_line(line)
        return 3 if self.intreq&self.intena&0x20 and self.intena&0x4000 and self.ipl<3 else 0

    def save_png(self,path):
        def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
        scan=b''.join(b'\0'+self.pixels[y*960:(y+1)*960] for y in range(256))
        png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',320,256,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(scan,9))+chunk(b'IEND',b'')
        path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(png)
