// Controlled fixtures execute the original translated 68000 tournament routines.
// No window, sound device, SDK session, or public unlock is created.
#include "game_session.hpp"
#include "goal_achievements.hpp"
#include <iostream>
#include <string>
struct Sink{std::vector<std::string> events;unsigned loads=0;void frame(){}void loaded(){++loads;}void event(const char* x){events.push_back(x);}};
static unsigned checks=0;
static void check(bool b,const char* s){++checks;if(!b)throw std::runtime_error(s);}
struct Fixture{
 static constexpr unsigned b=0x2ccd8,r0=0x60000,r1=0x60100;
 std::vector<uint8_t> m,pixels=std::vector<uint8_t>(320*256*3);CPU c{};Devices d{};Host h{};Video v{};Sink sink;GoalAchievements::Observer<Sink> a{sink};bool cup;
 unsigned w(unsigned p){return (unsigned(m[p])<<8)|m[p+1];}
 unsigned p(unsigned a){return (w(a)<<16)|w(a+2);}
 void w(unsigned p,unsigned n){m[p]=uint8_t(n>>8);m[p+1]=uint8_t(n);}
 void l(unsigned p,unsigned n){w(p,n>>16);w(p+2,n);}
 void at(unsigned p){c.pc=p;a.before(c,m);}
 Fixture(bool iscup):cup(iscup){
  std::ifstream f("work/recomp/native-second-half/ram.bin",std::ios::binary);m.assign(std::istreambuf_iterator<char>(f),{});if(m.size()!=0x1000000)throw std::runtime_error("missing local original RAM fixture");
  c.a[5]=b;c.sr=0x2700;v.pixels=pixels.data();d.profile=2;
  std::fill(m.begin()+r0,m.begin()+r1+0x100,0);l(b-0x131a,1);
  unsigned table=b-(cup?0x49ec:0x4ac0);l(table,r0);l(table+4,r1);
  l(b-(cup?0x48ae:0x4a12),r0);l(b-(cup?0x48aa:0x4a0e),r1);
  w(r0+(cup?6:8),0);w(r1+(cup?6:8),1);
  if(cup){w(b-0x48a4,2);w(b-0x48a6,1);w(b-0x48c4,0);w(r0+0x14,1);w(r1+0x14,1);w(r0+0xa,0xffff);w(r1+0xa,0xffff);w(r0+0x10,0xffff);w(r1+0x10,0xffff);}
  else{w(b-0x4a1e,2);w(b-0x4a1a,2);w(b-0x4a1c,3);w(b-0x4a0a,2);w(r0+0xa,1);w(r1+0xa,1);w(r0+0xc,1);w(r1+0x10,1);w(r0+0x16,3);w(r0+0x12,1);w(r1+0x14,1);l(r0+0x1c,3);l(r1+0x1c,3);}
  l(0x2906e,0x50000);l(0x29072,0x50100);l(0x5002c,0x70000);l(0x5012c,0);
  w(b-0x2cec,0);w(b-0x2cea,1);w(b-0x2ce6,0);w(b-0x250,0);w(b-0x24e,0);w(b-0x248,0);w(b-0x246,0);
 }
 void begin(bool manual=true){at(cup?0x11cce:0xf3e4);at(0x16ad2);w(b-0x288,0xffff);at(0x16b9a);w(b-0x288,0);a.frame(m);a.input(manual);}
 void finish(unsigned home=0,unsigned away=0){for(unsigned t=0;t<2;t++)for(unsigned n=1;n<=(t?away:home);n++){w(b-(t?0x24e:0x250),n);c.a[0]=t?0x50100:0x50000;at(0x1a976);}w(b-0x288,1);a.frame(m);w(b-0x282,1);at(0x16f7a);}
 void call(unsigned pc){c.pc=pc;c.a[7]=0x7e000;l(c.a[7],0x1234);for(unsigned n=0;c.pc!=0x1234;n++){
   if(n>20000)throw std::runtime_error("guest routine instruction limit");a.before(c,m);int status=step_audio(&c,m.data(),uint32_t(m.size()),&d,&h,&v,nullptr);if(status)throw std::runtime_error(last_error());}}
 void result(){if(cup){for(unsigned i=0;i<2;i++){c.a[0]=p(b-(i?0x48aa:0x48ae));c.d[0]=w(b-(i?0x24e:0x250));c.d[1]=0;call(0x10be0);}winner();}
  else{c.d[0]=w(b-0x250);c.d[1]=w(b-0x24e);call(0xf4f0);call(0xf24c);call(0xf08a);}}
 void winner(){c.a[2]=r0;c.a[3]=r1;call(0x10f2e);}
 unsigned awards(const char* event){return unsigned(std::count(sink.events.begin(),sink.events.end(),event));}
};
int main(){try{
 {Fixture f(true);f.begin();f.finish(1,0);f.result();check(f.c.a[4]==Fixture::r0&&f.awards("win_cup")==1,"original single-leg cup winner");f.winner();check(f.awards("win_cup")==1,"cup duplicate suppressed");}
 {Fixture f(true);f.begin();f.finish(0,1);f.result();check(!f.awards("win_cup"),"cup defeat");}
 {Fixture f(true);f.begin();f.finish();f.result();check(!f.awards("win_cup"),"unresolved cup draw");f.w(Fixture::r0+0x10,5);f.w(Fixture::r1+0x10,4);f.winner();check(f.awards("win_cup")==1,"original shootout cup winner");}
 {Fixture f(true);f.w(Fixture::r0+0xa,2);f.w(Fixture::r1+0xa,0);f.begin();f.finish(0,1);f.result();check(f.awards("win_cup")==1,"aggregate winner despite second-leg loss");}
 {Fixture f(true);f.w(Fixture::r0+0xa,1);f.w(Fixture::r1+0xa,0);f.w(Fixture::r0+0x1a,1);f.w(Fixture::b-0x48c4,2);f.begin();f.finish(0,1);f.result();check(f.awards("win_cup")==1,"original away-goals tie-break");}
 {Fixture f(true);f.l(Fixture::b-0x48ae,Fixture::r1);f.l(Fixture::b-0x48aa,Fixture::r0);f.w(Fixture::b-0x2cec,1);f.w(Fixture::b-0x2cea,0);f.l(0x5002c,0);f.l(0x5012c,0x70000);f.begin();f.finish(0,1);f.result();check(f.awards("win_cup")==1,"reversed fixture order versus bracket order");}
 {Fixture f(true);f.w(Fixture::r0+0x14,2);f.w(Fixture::r1+0x14,2);f.begin();f.finish(1,0);f.result();check(f.awards("win_cup")==1,"original replay winner");}
 {Fixture f(false);f.begin();f.finish();f.result();check(f.w(Fixture::r0+6)==1&&f.awards("win_league")==1,"original league final draw and ranking");f.at(0xf10a);check(f.awards("win_league")==1,"league duplicate suppressed");}
 {Fixture f(false);f.begin();f.finish(0,3);f.result();check(!f.awards("win_league"),"league second place");}
 {Fixture f(false);constexpr unsigned r2=0x60200,r3=0x60300;f.w(Fixture::b-0x4a1e,4);f.w(Fixture::b-0x4a1a,1);f.w(Fixture::b-0x4a0a,1);
  f.l(Fixture::b-0x4ac0+8,r2);f.l(Fixture::b-0x4ac0+12,r3);f.w(r2+8,2);f.w(r3+8,3);
  for(auto r:{Fixture::r0,Fixture::r1,r2,r3}){f.w(r+0xa,2);f.w(r+0xc,0);f.w(r+0xe,2);f.w(r+0x10,0);f.w(r+0x16,2);f.l(r+0x1c,15);}
  f.w(Fixture::r0+0xc,2);f.w(Fixture::r0+0xe,0);f.w(Fixture::r0+0x16,6);
  f.begin();f.finish();f.result();check(!f.awards("win_league"),"wait for remaining computer fixtures");
  f.l(Fixture::b-0x4a12,r2);f.l(Fixture::b-0x4a0e,r3);f.c.d[0]=f.c.d[1]=0;f.call(0xf4f0);f.call(0xf24c);f.call(0xf08a);
  check(f.awards("win_league")==1,"remaining original computer result settles championship");}
 for(unsigned rounds:{1u,4u})for(unsigned points:{2u,3u}){Fixture f(false);unsigned prior=rounds-1;
  f.w(Fixture::b-0x4a1a,rounds);f.w(Fixture::b-0x4a0a,std::min(rounds,2u));f.w(Fixture::b-0x4a1c,points);
  f.w(Fixture::r0+0xa,prior);f.w(Fixture::r1+0xa,prior);f.w(Fixture::r0+0xc,prior);f.w(Fixture::r1+0x10,prior);f.w(Fixture::r0+0x16,prior*points);
  f.begin();f.finish(1,0);f.result();check(f.awards("win_league")==1,"league round counts and two/three-point rules");}
 {Fixture f(false);f.w(Fixture::r0+0xa,0);f.w(Fixture::r1+0xa,0);f.w(Fixture::r0+0xc,0);f.w(Fixture::r1+0x10,0);f.w(Fixture::r0+0x16,0);f.begin();f.finish(1,0);f.result();check(!f.awards("win_league"),"not last league fixture");}
 for(bool cup:{false,true}){Fixture f(cup);f.l(Fixture::b-0x131a,2);f.l(0x5002c,0);f.l(0x5012c,0x70000);
  f.begin();f.finish(0,3);f.result();check(f.awards(cup?"win_cup":"win_league")==1,"away human champion");}
 for(bool cup:{false,true}){
  {Fixture f(cup);f.begin(false);f.finish(1,0);f.result();check(!f.awards(cup?"win_cup":"win_league"),"no manual participation");}
  {Fixture f(cup);f.begin();f.at(0x16f86);f.finish(1,0);f.result();check(!f.awards(cup?"win_cup":"win_league"),"surrender");}
  {Fixture f(cup);f.begin();f.finish(1,0);f.a.loaded();f.result();check(!f.awards(cup?"win_cup":"win_league"),"loaded terminal state");}
  {Fixture f(cup);f.begin();f.finish(1,0);f.at(cup?0x11910:0x1027e);f.result();check(f.sink.loads==1&&!f.awards(cup?"win_cup":"win_league"),"original file loader invalidates proof");}
  {Fixture f(cup);f.l(Fixture::b-0x131a,3);f.begin();f.finish(1,0);f.result();check(!f.awards(cup?"win_cup":"win_league"),"multiple human entrants");}
  {Fixture f(cup);f.begin();f.finish(1,0);f.l(Fixture::b-0x131a,2);f.result();check(!f.awards(cup?"win_cup":"win_league"),"owner changed");}
  {Fixture f(cup);f.result();check(!f.awards(cup?"win_cup":"win_league"),"computer simulation has no proof");}
 }
 std::cout<<"PASS "<<checks<<" controlled original-code competition checks\n";
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
