"""Statically translate an explicitly bounded startup instruction set.

This emits native C++ statements per original address. Unknown original PCs,
unsupported instructions and unknown I/O stop rather than invoking a fallback.
The supplied PCs must originate from reference tracing or reviewed disassembly.
"""
import argparse
import json
from pathlib import Path
import re
from capstone import Cs,CS_ARCH_M68K,CS_MODE_BIG_ENDIAN,CS_MODE_M68K_000
from capstone.m68k import *

CONDITIONS={'bra':0,'bhi':2,'bls':3,'bcc':4,'bcs':5,'bne':6,'beq':7,'bvc':8,'bvs':9,'bpl':10,'bmi':11,'bge':12,'blt':13,'bgt':14,'ble':15}


def generate(source,pcfile,out,snapshotfile=None):
    raw=source.read_bytes();pcs=json.loads(pcfile.read_text())
    snapshots=json.loads(snapshotfile.read_text()) if snapshotfile else {}
    cs=Cs(CS_ARCH_M68K,CS_MODE_BIG_ENDIAN|CS_MODE_M68K_000);cs.detail=True
    lines=['#include "runtime.hpp"'];pages=[];current_page=None
    def reg(o):
        name=cs.reg_name(o.reg)
        if name=='sr':return 'c.sr'
        if not re.fullmatch('[da][0-7]',name):raise ValueError('Unsupported register '+str(name))
        return f'c.{name[0]}[{name[1]}]'
    listing=[]
    workitems=[]
    for pc in sorted(set(pcs)):
        off=pc-0x58de
        if str(pc) in snapshots:
            values=snapshots[str(pc)];values=values if isinstance(values,list) else [values]
        elif off>=0 and off+22<=len(raw):values=[raw[off:off+22].hex()]
        else:raise ValueError(f'Original PC outside supplied binary: {pc:x}; supply a reference snapshot')
        unique={}
        for value in values:
            decoded=next(cs.disasm(bytes.fromhex(value),pc,count=1))
            unique[decoded.bytes.hex()]=bytes(decoded.bytes)
        codes=list(unique.values())
        for index,codebytes in enumerate(codes):workitems.append((pc,index,len(codes),codebytes))
    for pc,variant_index,variant_count,codebytes in workitems:
        page=pc>>12
        if page!=current_page:
            if current_page is not None:lines.append('default:return 2;}}')
            lines.append(f'static int translated_page_{page}(CPU& c,RAM& r){{switch(c.pc){{')
            pages.append(page);current_page=page
        ins=next(cs.disasm(codebytes,pc,count=1));ops=ins.operands
        op=ins.mnemonic.split('.')[0];width={'b':1,'w':2,'l':4}.get(ins.mnemonic.split('.')[-1],4)
        if variant_index==0:lines.append(f'case 0x{pc:x}: {{')
        lines.append(f' // variant {variant_index}: {ins.mnemonic} {ins.op_str}')
        encoded=''.join('\\x%02x'%b for b in ins.bytes)
        lines.append(f' if(0x{pc:x}u<=r.size&&{ins.size}u<=r.size-0x{pc:x}u&&std::memcmp(r.data+0x{pc:x}u,"{encoded}",{ins.size})==0){{')
        if pc==0x238ba:lines.append(' if(r.host){host_disk(c,r);return 0;}')
        if pc==0x2631c:lines.append(' if(r.host){host_protection_result(c,r);return 0;}')
        listing.append({'address':pc,'bytes':ins.bytes.hex(),'mnemonic':ins.mnemonic,'operands':ins.op_str,'variant':variant_index,'variant_count':variant_count})
        serial=0
        def ea(o,var,side_effect=True):
            mode=o.address_mode
            if mode in [M68K_AM_ABSOLUTE_DATA_LONG,M68K_AM_ABSOLUTE_DATA_SHORT]:return f'0x{o.imm&0xffffffff:x}u'
            if mode==M68K_AM_PCI_DISP:return f'0x{pc+2+o.mem.disp:x}u'
            if mode in [M68K_AM_REGI_ADDR,M68K_AM_REGI_ADDR_POST_INC,M68K_AM_REGI_ADDR_PRE_DEC]:
                base=reg(o);step=2 if base=='c.a[7]' and width==1 else width
                if mode==M68K_AM_REGI_ADDR_PRE_DEC and side_effect:lines.append(f' {base}-={step};')
                lines.append(f' uint32_t {var}_ea={base};')
                if mode==M68K_AM_REGI_ADDR_POST_INC and side_effect:lines.append(f' {base}+={step};')
                return f'{var}_ea'
            if mode==M68K_AM_REGI_ADDR_DISP:
                base=cs.reg_name(o.mem.base_reg)
                return f'(c.{base[0]}[{base[1]}]+uint32_t({o.mem.disp}))'
            if mode in [M68K_AM_AREGI_INDEX_8_BIT_DISP,M68K_AM_AREGI_INDEX_BASE_DISP,M68K_AM_PCI_INDEX_8_BIT_DISP,M68K_AM_PCI_INDEX_BASE_DISP]:
                base=cs.reg_name(o.mem.base_reg);index=cs.reg_name(o.mem.index_reg)
                base_expr=f'c.{base[0]}[{base[1]}]' if base and re.fullmatch('[da][0-7]',base) else f'0x{pc+2:x}u'
                index_expr=f'c.{index[0]}[{index[1]}]'
                if not o.mem.index_size:index_expr=f'uint32_t(int32_t(int16_t({index_expr})))'
                return f'({base_expr}+uint32_t({o.mem.disp})+({index_expr})*{o.mem.scale or 1})'
            raise ValueError(f'Unsupported effective address {ins.op_str} mode {mode} at {pc:x}')
        def read(o,var):
            # Capstone 5 reports CMPM's postincrement memory operands as REG.
            if o.type==M68K_OP_REG and o.address_mode in [M68K_AM_REGI_ADDR_POST_INC,M68K_AM_REGI_ADDR_PRE_DEC]:expr=f'load(r,{ea(o,var)},{width})'
            elif o.type==M68K_OP_REG:expr=reg(o)
            elif o.type==M68K_OP_IMM:expr=f'0x{o.imm&0xffffffff:x}u'
            elif o.type==M68K_OP_MEM:expr=f'load(r,{ea(o,var)},{width})'
            else:raise ValueError('Unsupported operand')
            lines.append(f' uint32_t {var}=({expr})&mask({width});')
            return var
        def write(o,value,cached=None):
            if o.type==M68K_OP_REG:
                rr=reg(o);lines.append(f' {rr}=regpart({rr},{value},{width});')
            elif o.type==M68K_OP_MEM:lines.append(f' store(r,{cached if cached else ea(o,"destination")},{value},{width});')
            else:raise ValueError('Unsupported destination')
        def read_destination(o):
            if o.type==M68K_OP_MEM:
                cached=ea(o,'cached_destination');lines.append(f' uint32_t destination_address={cached};')
                lines.append(f' uint32_t destination=load(r,destination_address,{width});')
                return 'destination_address'
            read(o,'destination');return None
        def branch_target(o):
            if o.type==M68K_OP_BR_DISP:return f'0x{pc+2+o.br_disp.disp:x}u'
            if o.type==M68K_OP_MEM:return ea(o,'branch',False)
            raise ValueError('Unsupported branch')
        if op in ['move','moveq','movea']:
            read(ops[0],'source')
            if op=='moveq':lines.append(' source=uint32_t(int32_t(int8_t(source)));')
            if op=='movea':
                if width==2:lines.append(' source=uint32_t(int32_t(int16_t(source)));')
                lines.append(f' {reg(ops[1])}=source;')
            else:
                write(ops[1],'source')
                if ops[1].type!=M68K_OP_REG or reg(ops[1])!='c.sr':lines.append(f' logic(c,source,{width});')
        elif op=='nop':pass
        elif op=='lea':lines.append(f' {reg(ops[1])}={ea(ops[0],"source",False)};')
        elif op=='pea':lines.append(f' uint32_t address={ea(ops[0],"source",False)}; c.a[7]-=4;store(r,c.a[7],address,4);')
        elif op=='movem':
            saving=ops[0].type==M68K_OP_REG_BITS
            bits=ops[0].register_bits if saving else ops[1].register_bits
            mem=ops[1] if saving else ops[0]
            updating=mem.address_mode in [M68K_AM_REGI_ADDR_POST_INC,M68K_AM_REGI_ADDR_PRE_DEC]
            base=reg(mem) if updating else 'movem_address'
            if not updating:lines.append(f' uint32_t movem_address={ea(mem,"movem",False)};')
            order=list(range(16))
            if saving and mem.address_mode==M68K_AM_REGI_ADDR_PRE_DEC:order.reverse()
            for index in order:
                if not bits&(1<<index):continue
                rr=f'c.d[{index}]' if index<8 else f'c.a[{index-8}]'
                if saving:
                    if mem.address_mode==M68K_AM_REGI_ADDR_PRE_DEC:lines.append(f' {base}-={width}; store(r,{base},{rr},{width});')
                    elif not updating:lines.append(f' store(r,{base},{rr},{width});{base}+={width};')
                    else:raise ValueError('MOVEM mode')
                else:
                    if updating and mem.address_mode!=M68K_AM_REGI_ADDR_POST_INC:raise ValueError('MOVEM mode')
                    value=f'load(r,{base},{width})'
                    if width==2:value=f'uint32_t(int32_t(int16_t({value})))'
                    lines.append(f' {rr}={value}; {base}+={width};')
        elif op in ['cmp','cmpi','cmpa','cmpm']:
            read(ops[0],'source');read(ops[1],'destination')
            lines.append(f' subtract(c,destination,source,{width},false);')
        elif op in ['add','addi','addq','sub','subi','subq','and','andi','or','ori','eor','eori','adda','suba']:
            address_dest=ops[1].type==M68K_OP_REG and reg(ops[1]).startswith('c.a[')
            if address_dest:
                read(ops[0],'source')
                if op in ['adda','suba'] and width==2:lines.append(' source=uint32_t(int32_t(int16_t(source)));')
                sign='-' if op.startswith('sub') else '+'
                lines.append(f' {reg(ops[1])}={reg(ops[1])}{sign}source;')
            else:
                read(ops[0],'source');cached=read_destination(ops[1])
                if op in ['and','andi','or','ori','eor','eori']:
                    sign={'and':'&','andi':'&','or':'|','ori':'|','eor':'^','eori':'^'}[op]
                    lines.append(f' uint32_t result=destination{sign}source;logic(c,result,{width});')
                elif op.startswith('add'):lines.append(f' uint32_t result=addition(c,destination,source,{width});')
                else:lines.append(f' uint32_t result=subtract(c,destination,source,{width},true);')
                write(ops[1],'result',cached)
        elif op=='addx':
            read(ops[0],'source');cached=read_destination(ops[1])
            lines.append(f' uint32_t result=addition_extended(c,destination,source,{width});');write(ops[1],'result',cached)
        elif op=='link':
            rr=reg(ops[0]);lines.append(f' uint32_t old_frame={rr};c.a[7]-=4;store(r,c.a[7],old_frame,4);{rr}=c.a[7];c.a[7]+=uint32_t(int32_t(int16_t(0x{ops[1].imm&65535:x}u)));')
        elif op=='unlk':
            rr=reg(ops[0]);lines.append(f' c.a[7]={rr};uint32_t saved_frame=load(r,c.a[7],4);{rr}=saved_frame;c.a[7]+=4;')
        elif op=='trap':
            lines.append(f' cpu_trap(c,r,{ops[0].imm},0x{pc+ins.size:x}u);return 0;')
        elif op=='ext':
            read(ops[0],'source')
            cast='int8_t' if width==2 else 'int16_t'
            lines.append(f' uint32_t value=uint32_t(int32_t({cast}(source)));')
            write(ops[0],'value');lines.append(f' logic(c,value,{width});')
        elif op=='neg':
            cached=read_destination(ops[0]);lines.append(f' uint32_t result=subtract(c,0,destination,{width},true);');write(ops[0],'result',cached)
        elif op=='not':
            cached=read_destination(ops[0]);lines.append(f' uint32_t result=(~destination)&mask({width});logic(c,result,{width});');write(ops[0],'result',cached)
        elif op=='swap':
            rr=reg(ops[0]);lines.append(f' {rr}=({rr}<<16)|({rr}>>16);logic(c,{rr},4);')
        elif op in ['sne','seq','st','sf']:
            cond={'sne':6,'seq':7,'st':0,'sf':1}[op]
            width=1;write(ops[0],f'(condition(c,{cond})?255u:0u)')
        elif op in ['btst','bset','bclr','bchg']:
            width=4 if ops[1].type==M68K_OP_REG else 1
            read(ops[0],'bit');cached=read_destination(ops[1])
            lines.append(f' uint32_t bitmask=1u<<(bit%{width*8}); c.sr=uint16_t((c.sr&~4u)|((destination&bitmask)?0:4));')
            if op!='btst':
                expr={'bset':'destination|bitmask','bclr':'destination&~bitmask','bchg':'destination^bitmask'}[op]
                write(ops[1],expr,cached)
        elif op in ['lsl','lsr','asr','asl']:
            if len(ops)==1:lines.append(' uint32_t count=1;');shift_destination=ops[0]
            else:read(ops[0],'count');shift_destination=ops[1]
            cached=read_destination(shift_destination)
            lines.append(' count&=63;uint32_t result=destination;bool carry=false,overflow=false;')
            if op in ['lsl','asl']:
                lines.append(f' for(uint32_t k=0;k<count;k++){{bool sign=(result&(1u<<{width*8-1}))!=0;carry=sign;result=(result<<1)&mask({width});overflow|=sign!=((result&(1u<<{width*8-1}))!=0);}}')
            else:
                extension=f'(result&(1u<<{width*8-1}))' if op=='asr' else '0'
                lines.append(f' for(uint32_t k=0;k<count;k++){{carry=result&1;result=(result>>1)|{extension};}}')
            lines.append(f' logic(c,result,{width});if(count)c.sr=uint16_t((c.sr&~17u)|(carry?17:0));')
            if op=='asl':lines.append(' if(overflow)c.sr|=2;')
            write(shift_destination,'result',cached)
        elif op in ['ror','rol','roxr','roxl']:
            if len(ops)==1:lines.append(' uint32_t count=1;');destination=ops[0]
            else:read(ops[0],'count');destination=ops[1]
            cached=read_destination(destination)
            lines.append(' count&=63;uint32_t result=destination;bool carry=false,x=(c.sr&16)!=0;')
            if op=='ror':lines.append(f' for(uint32_t k=0;k<count;k++){{carry=result&1;result=(result>>1)|(uint32_t(carry)<<{width*8-1});}}')
            elif op=='rol':lines.append(f' for(uint32_t k=0;k<count;k++){{carry=(result&(1u<<{width*8-1}))!=0;result=((result<<1)|uint32_t(carry))&mask({width});}}')
            elif op=='roxr':lines.append(f' for(uint32_t k=0;k<count;k++){{carry=result&1;result=(result>>1)|(uint32_t(x)<<{width*8-1});x=carry;}}')
            else:lines.append(f' for(uint32_t k=0;k<count;k++){{carry=(result&(1u<<{width*8-1}))!=0;result=((result<<1)|uint32_t(x))&mask({width});x=carry;}}')
            lines.append(f' logic(c,result,{width});')
            if op.startswith('rox'):lines.append(' c.sr=uint16_t((c.sr&~17u)|(x?17:0));')
            else:lines.append(' if(count&&carry)c.sr|=1;')
            write(destination,'result',cached)
        elif op=='exg':
            lines.append(f' uint32_t exchanged={reg(ops[0])};{reg(ops[0])}={reg(ops[1])};{reg(ops[1])}=exchanged;')
        elif op in ['mulu','muls','divu','divs']:
            read(ops[0],'source');lines.append(f' uint32_t destination={reg(ops[1])};')
            if op.startswith('mul'):
                expr='(source&0xffff)*(destination&0xffff)' if op=='mulu' else 'uint32_t(int32_t(int16_t(source))*int32_t(int16_t(destination)))'
                lines.append(f' uint32_t result={expr};logic(c,result,4);{reg(ops[1])}=result;')
            elif op=='divs':
                lines.append(' int64_t divisor=int16_t(source),dividend=int32_t(destination);if(!divisor)throw std::out_of_range("division by zero");int64_t quotient=dividend/divisor,remainder=dividend%divisor;')
                lines.append(f' if(quotient<-32768||quotient>32767)c.sr=uint16_t((c.sr&~3u)|2);else{{logic(c,uint32_t(quotient),2);{reg(ops[1])}=(uint32_t(uint16_t(remainder))<<16)|uint16_t(quotient);}}')
            else:
                lines.append(' if(!source)throw std::out_of_range("division by zero");uint32_t quotient=destination/source,remainder=destination%source;')
                lines.append(f' if(quotient>65535)c.sr=uint16_t((c.sr&~3u)|2);else{{logic(c,quotient,2);{reg(ops[1])}=(remainder<<16)|quotient;}}')
        elif op in ['tst','clr']:
            if op=='tst':read(ops[0],'source');lines.append(f' logic(c,source,{width});')
            else:write(ops[0],'0');lines.append(f' logic(c,0,{width});')
        elif op in CONDITIONS:
            lines.append(f' c.pc=condition(c,{CONDITIONS[op]})?{branch_target(ops[0])}:0x{pc+ins.size:x}u;return 0;')
        elif op in ['jsr','jmp','bsr']:
            lines.append(f' uint32_t target={branch_target(ops[0])};')
            if op in ['jsr','bsr']:lines.append(f' c.a[7]-=4;store(r,c.a[7],0x{pc+ins.size:x}u,4);')
            lines.append(' c.pc=target;return 0;')
        elif op=='rts':lines.append(' c.pc=load(r,c.a[7],4);c.a[7]+=4;return 0;')
        elif op=='rte':lines.append(' uint32_t saved_sr=load(r,c.a[7],2);uint32_t saved_pc=load(r,c.a[7]+2,4);c.a[7]+=6;c.sr=uint16_t(saved_sr);c.pc=saved_pc;return 0;')
        elif op in ['dbra','dbne','dbeq']:
            if op!='dbra':lines.append(f' if(condition(c,{6 if op=="dbne" else 7})){{c.pc=0x{pc+ins.size:x};return 0;}}')
            rr=reg(ops[0]);lines.append(f' {rr}=regpart({rr},{rr}-1,2);c.pc=({rr}&0xffff)!=0xffff?{branch_target(ops[1])}:0x{pc+ins.size:x}u;return 0;')
        else:raise ValueError(f'Unsupported original instruction {ins.mnemonic} at {pc:x}')
        if op not in CONDITIONS and op not in ['jsr','jmp','bsr','rts','rte','trap','dbra','dbne','dbeq']:lines.append(f' c.pc=0x{pc+ins.size:x}u;return 0;')
        lines.append('}')
        if variant_index==variant_count-1:lines.append(' return 3;}')
    lines.append('default:return 2;}}')
    lines.append('static int translated(CPU& c,RAM& r){switch(c.pc>>12){')
    for page in pages:lines.append(f'case {page}:return translated_page_{page}(c,r);')
    lines.append('default:return 2;}}')
    lines.extend([r'''
static thread_local std::string error_text;
GOAL_EXPORT const char* last_error(){return error_text.c_str();}
GOAL_EXPORT int step_audio(CPU* cpu,uint8_t* memory,uint32_t bytes,Devices* devices,Host* host,Video* video,PaulaAudio* audio){
 if(!cpu||!memory||!devices)return -3;
 CPU before=*cpu;Devices dev_before=*devices;Video vid_before;if(video)vid_before=*video;RAM ram{memory,bytes,devices,{},host,video,audio};
 try{int status=translated(*cpu,ram);if(!status&&video)video_advance(*cpu,ram);if(!status&&audio)audio_commit(ram,2);return status;}catch(Boundary&){
  uint32_t address=devices->blocked_address,value=devices->blocked_value,kind=devices->blocked_kind,size=devices->blocked_size;
  *cpu=before;*devices=dev_before;if(video)*video=vid_before;
  devices->blocked_address=address;devices->blocked_value=value;devices->blocked_kind=kind;devices->blocked_size=size;
  for(auto i=ram.undo.rbegin();i!=ram.undo.rend();++i)memory[i->address]=i->value;
  return 1;
 }catch(const std::exception& e){error_text=e.what();*cpu=before;*devices=dev_before;if(video)*video=vid_before;for(auto i=ram.undo.rbegin();i!=ram.undo.rend();++i)memory[i->address]=i->value;return -2;}
}
GOAL_EXPORT int step_video(CPU* cpu,uint8_t* memory,uint32_t bytes,Devices* devices,Host* host,Video* video){return step_audio(cpu,memory,bytes,devices,host,video,nullptr);}
GOAL_EXPORT int step_host(CPU* cpu,uint8_t* memory,uint32_t bytes,Devices* devices,Host* host){return step_video(cpu,memory,bytes,devices,host,nullptr);}
GOAL_EXPORT int step(CPU* cpu,uint8_t* memory,uint32_t bytes,Devices* devices){return step_host(cpu,memory,bytes,devices,nullptr);}
'''])
    out.parent.mkdir(parents=True,exist_ok=True);out.write_text('\n'.join(lines),encoding='utf-8')
    out.with_suffix('.json').write_text(json.dumps(listing,indent=2),encoding='utf-8')
    print(f'{len(listing)} original instructions statically translated -> {out}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('source',type=Path);p.add_argument('pcs',type=Path);p.add_argument('out',type=Path)
    p.add_argument('--snapshots',type=Path)
    a=p.parse_args();generate(a.source,a.pcs,a.out,a.snapshots)
