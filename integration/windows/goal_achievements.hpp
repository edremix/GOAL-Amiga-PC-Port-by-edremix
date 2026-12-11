#pragma once
#include <cstdint>
#include <vector>
#include <cstring>

// SPS 1817 instruction boundaries, shared by the original and European editions.
// Read-only observer: it never changes the guest CPU, memory, or save format.
namespace GoalAchievements {
// Tournament records belong to the original game. Observe its final ranking and
// cup winner routine rather than reproducing their tie-break rules on the host.
template<class Sink> class Competitions {
 Sink& sink;
 static constexpr uint32_t base=0x2ccd8;
 unsigned kind=0,owner=32,count=0,rounds=0,points=0,previous=0;
 uint32_t mask=0,pair[2]{},records[32]{},ids[32]{};
 bool armed=false,playing=false,proved=false,awarded=false;
 static unsigned w(const std::vector<uint8_t>& m,uint32_t a){return (unsigned(m[a])<<8)|m[a+1];}
 static uint32_t p(const std::vector<uint8_t>& m,uint32_t a){return (uint32_t(w(m,a))<<16)|w(m,a+2);}
 static bool record(const std::vector<uint8_t>& m,uint32_t a){return a>=0x30000&&a<=m.size()-0x40;}
 bool same(const std::vector<uint8_t>& m)const{
  if(!kind||p(m,base-0x131a)!=mask)return false;
  if(kind==1&&(w(m,base-0x4a1e)!=count||w(m,base-0x4a1a)!=rounds||w(m,base-0x4a1c)!=points))return false;
  if(kind==2&&w(m,base-0x48a4)!=count)return false;
  unsigned table=base-(kind==1?0x4ac0:0x49ec),id=kind==1?8:6;
  for(unsigned i=0;i<count;i++)if(p(m,table+4*i)!=records[i]||w(m,records[i]+id)!=ids[i])return false;
  return true;
 }
 void setup(const std::vector<uint8_t>& m,unsigned mode){
  reset();kind=mode;mask=p(m,base-0x131a);
  if(!mask||(mask&(mask-1)))return reset();
  for(owner=0;owner<32&&!(mask&(uint32_t(1)<<owner));++owner){}
  count=w(m,base-(kind==1?0x4a1e:0x48a4));
  if(count<2||count>32||(kind==2&&count!=2))return reset();
  rounds=kind==1?w(m,base-0x4a1a):0;points=kind==1?w(m,base-0x4a1c):0;
  if(kind==1&&((rounds!=1&&rounds!=2&&rounds!=4)||(points!=2&&points!=3)))return reset();
  unsigned table=base-(kind==1?0x4ac0:0x49ec),id=kind==1?8:6;uint32_t seen=0;
  for(unsigned i=0;i<count;i++){
   records[i]=p(m,table+4*i);if(!record(m,records[i]))return reset();
   ids[i]=w(m,records[i]+id);if(ids[i]>=32||(seen&(uint32_t(1)<<ids[i])))return reset();
   seen|=uint32_t(1)<<ids[i];for(unsigned j=0;j<i;j++)if(records[j]==records[i])return reset();
  }
  if(!(seen&mask))return reset();
  pair[0]=p(m,base-(kind==1?0x4a12:0x48ae));pair[1]=p(m,base-(kind==1?0x4a0e:0x48aa));
  bool found[2]{};uint32_t own=0;
  for(unsigned i=0;i<count;i++)for(unsigned j=0;j<2;j++)if(records[i]==pair[j]){found[j]=true;if(ids[i]==owner)own=records[i];}
  if(!found[0]||!found[1]||pair[0]==pair[1]||!own)return reset();
  previous=w(m,own+(kind==1?0xa:0x14));
  if(kind==1&&previous+1!=(count-1)*rounds)return reset();
  armed=true;
 }
public:
 explicit Competitions(Sink& s):sink(s){}
 void reset(){kind=0;armed=playing=proved=awarded=false;}
 void start(){playing=armed;armed=false;if(!playing)reset();}
 void finished(const std::vector<uint8_t>& m){
  unsigned id=kind==1?8:6;
  if(playing&&same(m)&&w(m,base-0x2cec)==w(m,pair[0]+id)&&w(m,base-0x2cea)==w(m,pair[1]+id))proved=true;
  playing=false;
 }
 template<class Cpu> void before(const Cpu& cpu,const std::vector<uint8_t>& m){
  auto sig=[&](uint32_t pc,const char* s){return std::memcmp(m.data()+pc,s,4)==0;};
  unsigned pc=cpu.pc;
  if(pc==0xebc0&&sig(pc,"\x4e\x75\x48\xe7"))reset();
  if(pc==0x105de&&sig(pc,"\x4e\x75\x48\xe7"))reset();
  if((pc==0xf3e4||pc==0x11cce)&&sig(pc,"\x4e\xad\x84\x94"))setup(m,pc==0xf3e4?1:2);
  if(!proved||awarded||!same(m))return;
  if(pc==0x10fd2&&kind==2&&sig(pc,"\x4c\xdf\x03\xf7")){
   bool pairing=(cpu.a[2]==pair[0]&&cpu.a[3]==pair[1])||(cpu.a[2]==pair[1]&&cpu.a[3]==pair[0]);
   if(int16_t(cpu.d[3])<0||!pairing)return;
   uint32_t winner=cpu.a[4];if(winner!=pair[0]&&winner!=pair[1])return;
   if(w(m,winner+6)!=owner||w(m,pair[0]+0x14)!=previous+1||w(m,pair[1]+0x14)!=previous+1)return;
   awarded=true;sink.event("win_cup");
  }
  if(pc==0xf10a&&kind==1&&sig(pc,"\x4e\x75\x20\x6d")){
   if(p(m,base-0x4a12)||p(m,base-0x4a0e)||int16_t(w(m,base-0x4a0a))>0)return;
   unsigned champions=0;bool own=false;unsigned expected=(count-1)*rounds;
   for(unsigned i=0;i<count;i++){
    auto r=records[i];unsigned wins=w(m,r+0xc),draws=w(m,r+0xe),losses=w(m,r+0x10);
    if(w(m,r+0xa)!=expected||wins+draws+losses!=expected||w(m,r+0x16)!=wins*points+draws)return;
    if(w(m,r+6)==1){++champions;own=ids[i]==owner;}
   }
   if(champions!=1||!own)return;
   awarded=true;sink.event("win_league");
  }
 }
};
template<class Sink> class Observer {
 Sink& sink;
 Competitions<Sink> competitions;
 bool active=false,participated=false,scored=false,first_half=false,second_half=false;
 uint32_t teams[2]{},human=0;
 unsigned goals[2]{};
 static constexpr uint32_t base=0x2ccd8;
 static unsigned word(const std::vector<uint8_t>& m,uint32_t a){return (unsigned(m[a])<<8)|m[a+1];}
 static uint32_t ptr(const std::vector<uint8_t>& m,uint32_t a){return (uint32_t(word(m,a))<<16)|word(m,a+2);}
 bool valid(const std::vector<uint8_t>& m)const{
  if(m.size()!=0x1000000||!teams[0]||!teams[1]||teams[0]==teams[1])return false;
  for(auto t:teams)if(t<0x30000||t>m.size()-0x100)return false;
  if(ptr(m,base-0x3c6a)!=teams[0]||ptr(m,base-0x3c66)!=teams[1])return false;
  return ptr(m,human+0x2c)!=0&&ptr(m,(human==teams[0]?teams[1]:teams[0])+0x2c)==0;
 }
 static bool signature(const std::vector<uint8_t>& m,uint32_t pc,const char* bytes){return pc+4<=m.size()&&std::memcmp(m.data()+pc,bytes,4)==0;}
 void begin(const std::vector<uint8_t>& m){
  active=false;participated=scored=first_half=second_half=false;
  teams[0]=ptr(m,base-0x3c6a);teams[1]=ptr(m,base-0x3c66);
  if(teams[0]<0x30000||teams[0]>m.size()-0x100||teams[1]<0x30000||teams[1]>m.size()-0x100)return;
  bool a=ptr(m,teams[0]+0x2c)!=0,b=ptr(m,teams[1]+0x2c)!=0;
  if(a==b)return;human=teams[a?0:1];
  // Practice, penalties-only and automatic/simulated modes have no regular match awards.
  if(word(m,base-0x2ce6)&0xc010)return;
  if(word(m,base-0x288)!=0xffff||word(m,base-0x250)||word(m,base-0x24e))return;
  goals[0]=goals[1]=0;active=valid(m);
 }
public:
 explicit Observer(Sink& s):sink(s),competitions(s){}
 void loaded(){active=false;participated=false;competitions.reset();sink.loaded();}
 void input(bool manual){if(active&&manual)participated=true;}
 void frame(const std::vector<uint8_t>& m){
  sink.frame();if(!active)return;
  if(!valid(m)){active=false;return;}
  unsigned period=word(m,base-0x288);
  if(period==0)first_half=true;if(period==1&&first_half)second_half=true;
 }
 template<class Cpu> void before(const Cpu& cpu,const std::vector<uint8_t>& m){
  uint32_t pc=cpu.pc;
  if(pc!=0x16ad2&&pc!=0x16b9a&&pc!=0x1a976&&pc!=0x16f7a&&pc!=0x16f86&&pc!=0xf3e4&&pc!=0x11cce&&pc!=0xf10a&&pc!=0x10fd2&&pc!=0xebc0&&pc!=0x105de&&pc!=0x1027e&&pc!=0x11910)return;
  if(cpu.a[5]!=base||m.size()!=0x1000000)return;
  if((pc==0x1027e&&signature(m,pc,"\x48\x6d\xb5\xc0"))||(pc==0x11910&&signature(m,pc,"\x48\x6d\xec\xe2"))){loaded();return;}
  competitions.before(cpu,m);
  if(pc==0x16ad2){active=false;competitions.start();return;}
  if(pc==0x16b9a&&signature(m,pc,"\x52\x6d\xfd\x78")){begin(m);return;}
  if(!active)return;
  if(pc!=0x1a976&&pc!=0x16f7a&&pc!=0x16f86)return;
  if(!valid(m)){active=false;return;}
  if(pc==0x16f86){active=false;return;} // surrender / abandoned match
  if(pc==0x1a976&&signature(m,pc,"\x2b\x48\xff\x4c")){
   unsigned a=word(m,base-0x250),b=word(m,base-0x24e);
   bool own=cpu.a[0]==human;
   bool increment=(cpu.a[0]==teams[0]&&a==goals[0]+1&&b==goals[1])||(cpu.a[0]==teams[1]&&b==goals[1]+1&&a==goals[0]);
   if(!increment){active=false;return;}
   goals[0]=a;goals[1]=b;
   if(own&&participated&&!scored){scored=true;sink.event("score_first_goal");}
  }
  if(pc==0x16f7a&&signature(m,pc,"\x3b\x7c\xff\xf6")){
   active=false;unsigned period=word(m,base-0x288),a=word(m,base-0x250),b=word(m,base-0x24e);
   if(!participated||!first_half||!second_half||(period!=1&&period!=3)||word(m,base-0x282)!=1||a!=goals[0]||b!=goals[1])return;
   competitions.finished(m);
   unsigned own=human==teams[0]?a:b,other=human==teams[0]?b:a;
   if(own>other){sink.event("win_first_match");if(!other)sink.event("win_clean_sheet");}
  }
 }
};
}
