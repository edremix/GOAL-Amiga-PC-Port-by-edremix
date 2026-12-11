#pragma once
#include <cstdint>
#include <vector>
#include <cstring>

// SPS 1817 instruction boundaries, shared by the original and European editions.
// Read-only observer: it never changes the guest CPU, memory, or save format.
namespace GoalAchievements {
template<class Sink> class Observer {
 Sink& sink;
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
 explicit Observer(Sink& s):sink(s){}
 void loaded(){active=false;participated=false;sink.loaded();}
 void input(bool manual){if(active&&manual)participated=true;}
 void frame(const std::vector<uint8_t>& m){
  sink.frame();if(!active)return;
  if(!valid(m)){active=false;return;}
  unsigned period=word(m,base-0x288);
  if(period==0)first_half=true;if(period==1&&first_half)second_half=true;
 }
 template<class Cpu> void before(const Cpu& cpu,const std::vector<uint8_t>& m){
  uint32_t pc=cpu.pc;
  if(pc!=0x16ad2&&pc!=0x16b9a&&pc!=0x1a976&&pc!=0x16f7a&&pc!=0x16f86)return;
  if(cpu.a[5]!=base||m.size()!=0x1000000)return;
  if(pc==0x16ad2){active=false;return;}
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
   unsigned own=human==teams[0]?a:b,other=human==teams[0]?b:a;
   if(own>other){sink.event("win_first_match");if(!other)sink.event("win_clean_sheet");}
  }
 }
};
}
