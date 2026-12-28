"""Discover original startup PCs with explicit idle-CIA/host-disk adapters.

Diagnostic reference only. Stops at unknown I/O and never claims gameplay.
Collected addresses are candidates for subsequent native translation/testing.
"""
import argparse
import json
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from unicorn import Uc,UC_ARCH_M68K,UC_MODE_BIG_ENDIAN,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_MEM_READ
from unicorn.m68k_const import *


def discover(source,disk1,disk2,disk2_report,out,budget=1000000,video=False,capture=None,stop_frames=0,fire_frame=None,input_script=None,stop_at_frame=0,resume_native=None,protection_adapter=False):
    raw=source.read_bytes();disks=[disk1.read_bytes(),disk2.read_bytes()]
    missing=set(json.loads(disk2_report.read_text())['missing_sectors'])
    u=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN);u.ctl_set_cpu_model(UC_CPU_M68K_M68000)
    u.mem_map(0,0x1000000);u.mem_write(0x5900,raw[0x22:0x22+0x25b80])
    u.reg_write(UC_M68K_REG_SR,0x2700);u.reg_write(UC_M68K_REG_A7,0x7f000);u.reg_write(UC_M68K_REG_PC,0x5900)
    pcs=set();steps=0;boundary=[];calls=[];events=[];restart=False;current_disk=0;snapshots={};changed=[]
    vid=None;pending_tick=False;pending_irq=0;capturing=False;captured_stop=False
    pending_protection=False;protection_calls=[]
    code_patch_writes=[]
    code_pages={};seen_versions={};input_events=[]
    scripted=[];script_index=0;script_pins=255
    if input_script:
        for line in Path(input_script).read_text().splitlines():
            if not line.strip() or line.startswith('#'):continue
            f,j0,j1,pins=map(int,line.split())
            if not (f>=0 and 0<=j0<=65535 and 0<=j1<=65535 and 0<=pins<=255) or scripted and f<=scripted[-1][0]:raise ValueError('Invalid input script')
            scripted.append((f,j0,j1,pins))
    if video:
        from amiga_video import Video
        vid=Video(u,capture,render=bool(capture))
        u.mem_write(0xfff000,bytes.fromhex('40 f9 00 ff f1 00'))
    cia=[bytearray(16),bytearray(16)];masks=[0,0]
    cia[0][0]=255;cia[0][2]=3
    resume_info=None
    if resume_native:
        if not vid:raise ValueError('Native continuation requires the video model')
        from native_checkpoint import load_native_checkpoint
        import hashlib
        nc,nd,nv,current_disk,ram,pixels=load_native_checkpoint(resume_native)
        if nd.ciaa_pending or nd.ciab_pending:raise ValueError('Pending CIA IRQ continuation not supported')
        u.mem_write(0,ram);u.reg_write(UC_M68K_REG_SR,nc.sr)
        for index,register in enumerate([UC_M68K_REG_D0,UC_M68K_REG_D1,UC_M68K_REG_D2,UC_M68K_REG_D3,UC_M68K_REG_D4,UC_M68K_REG_D5,UC_M68K_REG_D6,UC_M68K_REG_D7]):u.reg_write(register,nc.d[index])
        for index,register in enumerate([UC_M68K_REG_A0,UC_M68K_REG_A1,UC_M68K_REG_A2,UC_M68K_REG_A3,UC_M68K_REG_A4,UC_M68K_REG_A5,UC_M68K_REG_A6,UC_M68K_REG_A7]):u.reg_write(register,nc.a[index])
        u.reg_write(UC_M68K_REG_PC,nc.pc);u.mem_write(0xfff000,bytes.fromhex('40 f9 00 ff f1 00'))
        for field in ['ticks','frames','cop','running','blits','blitzero','moves','adk','joy0','joy1','ciaa_pins']:setattr(vid,field,getattr(nv,field))
        vid.regs=list(nv.regs);vid.pixels[:]=pixels;vid.irq_count=nv.interrupts;vid.ipl=(nc.sr>>8)&7
        vid.dma=nd.dma;vid.intena=nd.intena;vid.intreq=nd.intreq
        cia=[bytearray(nd.ciaa),bytearray(nd.ciab)];masks=[nd.ciaa_mask,nd.ciab_mask]
        while script_index<len(scripted) and scripted[script_index][0]<=vid.frames:
            _,vid.joy0,vid.joy1,script_pins=scripted[script_index];script_index+=1
        resume_info={'native_checkpoint':str(resume_native),'initial_frame':vid.frames,'initial_pc':nc.pc,
                     'checkpoint_sha256':hashlib.sha256((Path(resume_native)/'checkpoint.bin').read_bytes()).hexdigest(),
                     'scope':'Reference initialized from native endpoint; prefix is not independently re-executed in this run.'}
    def code(uc,address,size,user):
        nonlocal steps,restart,current_disk,pending_tick,pending_irq,captured_stop,script_index,script_pins,pending_protection
        if capturing:return
        if vid and (fire_frame is not None or input_script):
            while script_index<len(scripted) and scripted[script_index][0]<=vid.frames:
                f,vid.joy0,vid.joy1,script_pins=scripted[script_index];script_index+=1
                input_events.append({'frame':f,'joy0':vid.joy0,'joy1':vid.joy1,'ciaa_pra_input':script_pins})
            pins=script_pins & (191 if fire_frame is not None and fire_frame<=vid.frames<fire_frame+3 else 255)
            if pins!=vid.ciaa_pins:input_events.append({'frame':vid.frames,'ciaa_pra_input':pins})
            vid.ciaa_pins=pins
        if vid and pending_tick:
            pending_tick=False;pending_irq=vid.advance()
            if pending_irq:restart=True;uc.emu_stop();return
        if vid and stop_frames and len(vid.captured)>=stop_frames:captured_stop=True;uc.emu_stop();return
        if vid and stop_at_frame and vid.frames>=stop_at_frame:captured_stop=True;uc.emu_stop();return
        pcs.add(address);steps+=1
        pending_tick=True
        key=str(address);page=address>>12;code_pages.setdefault(page,0)
        version=(code_pages[page],code_pages.get((address+21)>>12,0))
        codebytes=snapshots.get(key)
        previous=codebytes
        if codebytes is None or seen_versions.get(address)!=version:
            codebytes=bytes(uc.mem_read(address,22)).hex();seen_versions[address]=version
        if previous is not None and previous!=codebytes:
            # Changes to neighboring bytes beyond the current instruction are
            # not necessarily self-modification; all versions are retained.
            changed.append({'address':address,'previous':previous,'current':codebytes})
        snapshots[key]=codebytes
        if protection_adapter and address==0x2631c:
            protection_calls.append({'pc':address,'frame':vid.frames if vid else None})
            pending_protection=True;restart=True;uc.emu_stop();return
        # Do not poll Unicorn's SR API between guest instructions: this build
        # destroys lazy CCR state on SR reads. Track IPL only at explicit writes.
        if vid and codebytes.startswith('46fc'):vid.ipl=(int(codebytes[4:8],16)>>8)&7
        if vid and codebytes.startswith('4e73'):
            sp=uc.reg_read(UC_M68K_REG_A7);frame=bytes(uc.mem_read(sp,6))
            uc.reg_write(UC_M68K_REG_A7,sp+6);uc.reg_write(UC_M68K_REG_SR,int.from_bytes(frame[:2],'big'))
            uc.reg_write(UC_M68K_REG_PC,int.from_bytes(frame[2:],'big'));vid.ipl=(int.from_bytes(frame[:2],'big')>>8)&7
            pending_tick=False;pending_irq=vid.advance();restart=True;uc.emu_stop();return
        if address==0x238ba:
            d1=uc.reg_read(UC_M68K_REG_D1);d2=uc.reg_read(UC_M68K_REG_D2);d3=uc.reg_read(UC_M68K_REG_D3);a0=uc.reg_read(UC_M68K_REG_A0)
            name=bytes(uc.mem_read(0x2d75e,12)).split(b'\0')[0]
            row={'request':name.decode('ascii'),'sector_register':d1,'count_register':d2,'destination':a0}
            if not d1&0x80000000:
                if name not in [b'',b'disk1',b'disk2'] or d3&0x80000000:raise RuntimeError(f'Unsupported disk operation after {steps} steps: {row}, D3={d3:x}')
                if name:current_disk=0 if name==b'disk1' else 1
                n=current_disk;start=(d1&65535)*512;size=(d2&65535)*512
                if n and missing.intersection(range(start//512,(start+size)//512)):raise RuntimeError('Read of unrecovered sectors')
                payload=disks[n][start:start+size]
                if len(payload)!=size:raise RuntimeError('Disk read out of bounds')
                uc.mem_write(a0,payload);row.update(disk=n+1,sector=start//512,bytes=size)
                for page in range(a0>>12,(a0+size+4095)>>12):
                    if page in code_pages:code_pages[page]+=1
            calls.append(row);uc.reg_write(UC_M68K_REG_D0,0);uc.reg_write(UC_M68K_REG_PC,0x2397c)
            if vid:pending_tick=False;pending_irq=vid.advance()
            restart=True;uc.emu_stop()
    def memory(uc,kind,address,size,value,user):
        if capturing:return
        if kind!=UC_MEM_READ:
            if 0x5900<=address<0x24cda:
                code_patch_writes.append({'writer_pc':uc.reg_read(UC_M68K_REG_PC),'address':address,'size':size,'value':value})
            for page in range(address>>12,((address+size-1)>>12)+1):
                if page in code_pages:code_pages[page]+=1
        if not (0xdff000<=address<=0xdff1ff or 0xbfd000<=address<=0xbfffff):return
        event={'pc':uc.reg_read(UC_M68K_REG_PC),'address':address,'kind':'read' if kind==UC_MEM_READ else 'write','size':size,'value':value}
        if len(events)<5000:events.append(event)
        if vid and 0xdff000<=address<=0xdff1ff:
            if kind==UC_MEM_READ:
                result=vid.read(address,size)
                if result is not None:uc.mem_write(address,result.to_bytes(size,'big'));return
            elif vid.write(address,size,value):return
        if kind!=UC_MEM_READ and address in [0xdff096,0xdff09a,0xdff09c] and size==2:return
        chip=0 if 0xbfe001<=address<=0xbfef01 and address&255==1 else (1 if 0xbfd000<=address<=0xbfdf00 and address&255==0 else None)
        if chip is not None and size==1:
            index=(address>>8)&15
            if kind==UC_MEM_READ:
                if index in [12,14,15]:result=cia[chip][index]
                elif index==13:result=0
                elif index==0 and chip==0:
                    pins=vid.ciaa_pins if vid else 255
                    requested=bytes(uc.mem_read(0x2d75e,6))
                    if requested in [b'disk1\0',b'disk2\0'] and int(requested[4])-49!=current_disk:pins&=~4
                    result=(pins&~cia[0][2])|(cia[0][0]&cia[0][2])
                elif index==2 and chip==0:result=cia[0][2]
                else:result=None
                if result is not None:uc.mem_write(address,bytes([result]));return
            elif index==13:
                bits=value&31;masks[chip]=(masks[chip]|bits) if value&128 else (masks[chip]&~bits);return
            elif index==12:cia[chip][index]=value;return
            elif index in [0,2] and chip==0:cia[chip][index]=value;return
            elif index in [14,15] and not value&0x11:cia[chip][index]=value&0xef;return
        boundary.append(event);uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,code);u.hook_add(UC_HOOK_MEM_READ|UC_HOOK_MEM_WRITE,memory)
    while not boundary and not captured_stop and steps<budget:
        restart=False
        try:u.emu_start(u.reg_read(UC_M68K_REG_PC),0,count=budget-steps)
        except Exception as error:
            print('Reference exception at PC',hex(u.reg_read(UC_M68K_REG_PC)),'bytes',bytes(u.mem_read(u.reg_read(UC_M68K_REG_PC),12)).hex(),'steps',steps)
            boundary.append({'pc':u.reg_read(UC_M68K_REG_PC),'reference_exception':str(error)})
            break
        if pending_protection:
            # Execute the five documented replacement instructions only in the
            # reference test kernel, independently materializing MOVE flags.
            # These scratch instructions are not original game PCs.
            capturing=True;u.mem_write(0xfff200,bytes.fromhex('2c3c16ba3b5b21c600bc203c7765e3b021c001004e75'))
            u.emu_start(0xfff200,0,count=5);u.mem_write(0xfff200,bytes(22));capturing=False
            pending_protection=False;pending_tick=False
            if vid:pending_irq=vid.advance()
        if pending_irq:
            capturing=True;context=u.context_save();pc=u.reg_read(UC_M68K_REG_PC)
            u.emu_start(0xfff000,0xfff006,count=1);sr=int.from_bytes(u.mem_read(0xfff100,2),'big');u.mem_write(0xfff100,b'\0\0');u.context_restore(context);capturing=False
            sp=u.reg_read(UC_M68K_REG_A7)-6;u.mem_write(sp,sr.to_bytes(2,'big')+pc.to_bytes(4,'big'))
            u.reg_write(UC_M68K_REG_A7,sp);u.reg_write(UC_M68K_REG_SR,(sr&~0x700)|0x2000|(pending_irq<<8))
            u.reg_write(UC_M68K_REG_PC,int.from_bytes(u.mem_read((24+pending_irq)*4,4),'big'))
            vid.irq_count+=1;pending_irq=0
            vid.ipl=3
        if not restart and not boundary:break
    final_sr=None
    if vid:
        capturing=True;context=u.context_save();scratch=bytes(u.mem_read(0xfff100,2))
        u.emu_start(0xfff000,0xfff006,count=1);final_sr=int.from_bytes(u.mem_read(0xfff100,2),'big')
        u.mem_write(0xfff100,scratch);u.context_restore(context);capturing=False
    out.parent.mkdir(parents=True,exist_ok=True)
    out.write_text(json.dumps(sorted(pcs),indent=2),encoding='utf-8')
    out.with_suffix('.bytes.json').write_text(json.dumps(snapshots,indent=2),encoding='utf-8')
    if vid:
        out.with_suffix('.ram.bin').write_bytes(bytes(u.mem_read(0,0x1000000)))
        out.with_suffix('.video.json').write_text(json.dumps({'ticks':vid.ticks,'frames':vid.frames,'dma':vid.dma,'intena':vid.intena,'intreq':vid.intreq,'regs':vid.regs,'cop':vid.cop,'moves':vid.moves,'blits':vid.blits,'interrupts':vid.irq_count,'captures':vid.captured},indent=2),encoding='utf-8')
    summary={'reference_steps':steps,'unique_addresses':len(pcs),'last_pc':u.reg_read(UC_M68K_REG_PC),'unknown_io':boundary,'disk_adapters':calls,'modeled_io_events':events,
             'input_events':input_events,'final_sr':final_sr,'protection_result_adapters':protection_calls,'original_code_patch_writes':code_patch_writes,
             'reference_initialization':resume_info,
             'registers':{'d':[u.reg_read(x) for x in [UC_M68K_REG_D0,UC_M68K_REG_D1,UC_M68K_REG_D2,UC_M68K_REG_D3,UC_M68K_REG_D4,UC_M68K_REG_D5,UC_M68K_REG_D6,UC_M68K_REG_D7]],'a':[u.reg_read(x) for x in [UC_M68K_REG_A0,UC_M68K_REG_A1,UC_M68K_REG_A2,UC_M68K_REG_A3,UC_M68K_REG_A4,UC_M68K_REG_A5,UC_M68K_REG_A6,UC_M68K_REG_A7]]},
             'code_window_changes':changed,'limit':'Reference discovery with idle device assumptions and a fixed read-only disk adapter. Not execution of the unmodified full Amiga environment.'}
    out.with_suffix('.trace.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    print(json.dumps({k:summary[k] for k in ['reference_steps','unique_addresses','last_pc','unknown_io']},indent=2))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ['source','disk1','disk2','disk2_report','out']:p.add_argument(name,type=Path)
    p.add_argument('--budget',type=int,default=1000000)
    p.add_argument('--video',action='store_true',help='enable the bounded OCS reference model')
    p.add_argument('--capture',type=Path,help='write local video frames; never commit this directory')
    p.add_argument('--stop-at-frame',type=int,default=0)
    p.add_argument('--fire-frame',type=int)
    p.add_argument('--input-script',type=Path,help='local text file: frame joy0 joy1 ciaa-pins')
    p.add_argument('--resume-native',type=Path,help='local native checkpoint directory')
    a=p.parse_args();discover(a.source,a.disk1,a.disk2,a.disk2_report,a.out,a.budget,
        video=a.video,capture=a.capture,stop_at_frame=a.stop_at_frame,fire_frame=a.fire_frame,
        input_script=a.input_script,resume_native=a.resume_native)
