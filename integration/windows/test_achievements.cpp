#include "goal_achievements.hpp"
#include <array>
#include <string>
#include <stdexcept>
#include <iostream>
struct Cpu{uint32_t pc=0;std::array<uint32_t,8>a{},d{};};
struct Sink{std::vector<std::string> events;unsigned loads=0;void frame(){}void loaded(){++loads;}void event(const char* x){events.push_back(x);}};
struct Fixture{
 std::vector<uint8_t> m=std::vector<uint8_t>(0x1000000);Cpu c;Sink sink;GoalAchievements::Observer<Sink> a{sink};
 void w(unsigned p,unsigned n){m[p]=uint8_t(n>>8);m[p+1]=uint8_t(n);}void l(unsigned p,unsigned n){w(p,n>>16);w(p+2,n);}
 void at(unsigned pc){c.pc=pc;a.before(c,m);}
 Fixture(bool away=false,bool computer=false,bool two=false,unsigned flags=0,bool manual=true){
  c.a[5]=0x2ccd8;l(0x2906e,0x50000);l(0x29072,0x50100);l(0x5002c,!computer&&(!away||two)?0x60000:0);l(0x5012c,!computer&&(away||two)?0x60100:0);
  w(0x2ca50,0xffff);w(0x29ff2,flags);
  const unsigned pcs[]={0x16b9a,0x1a976,0x16f7a};const char* sigs[]={"\x52\x6d\xfd\x78","\x2b\x48\xff\x4c","\x3b\x7c\xff\xf6"};for(unsigned i=0;i<3;i++)std::memcpy(m.data()+pcs[i],sigs[i],4);
  at(0x16b9a);w(0x2ca50,0);a.frame(m);a.input(manual);
 }
 void goal(unsigned team,unsigned score){w(team?0x2ca8a:0x2ca88,score);c.a[0]=team?0x50100:0x50000;at(0x1a976);}
 void second(){w(0x2ca50,1);a.frame(m);}
 void finish(){second();w(0x2ca56,1);at(0x16f7a);}
};
static unsigned checks=0;
static void check(bool b,const char* why){++checks;if(!b)throw std::runtime_error(why);}
int main(){try{
 {Fixture f;f.goal(0,1);f.finish();check(f.sink.events==std::vector<std::string>{"score_first_goal","win_first_match","win_clean_sheet"},"home win/clean sheet");f.at(0x16f7a);check(f.sink.events.size()==3,"duplicate finish");}
 {Fixture f(true);f.goal(1,1);f.finish();check(f.sink.events.size()==3,"away win/clean sheet");}
 {Fixture f;f.goal(1,1);f.finish();check(f.sink.events.empty(),"conceded goal/loss");}
 {Fixture f;f.goal(0,1);f.goal(1,1);f.finish();check(f.sink.events.size()==1,"draw");}
 {Fixture f;f.goal(1,1);f.goal(0,1);f.goal(0,2);f.finish();check(f.sink.events==std::vector<std::string>{"score_first_goal","win_first_match"},"win with conceded goal");}
 {Fixture f;f.goal(0,1);f.w(0x2ca56,1);f.at(0x16f7a);check(f.sink.events.size()==1,"halftime cannot win");}
 {Fixture f;f.goal(0,1);f.at(0x16f86);f.finish();check(f.sink.events.size()==1,"surrender cannot win");}
 {Fixture f;f.a.loaded();f.goal(0,1);f.finish();check(f.sink.loads==1&&f.sink.events.empty(),"save load cannot unlock");}
 {Fixture f;f.at(0x16ad2);f.goal(0,1);f.finish();check(f.sink.events.empty(),"old match cannot leak");}
 {Fixture f(false,true);f.goal(0,1);f.finish();check(f.sink.events.empty(),"CPU versus CPU");}
 {Fixture f(false,false,false,0,false);f.goal(0,1);f.finish();check(f.sink.events.empty(),"no manual participation");}
 {Fixture f(false,false,true);f.goal(0,1);f.finish();check(f.sink.events.empty(),"two human teams");}
 for(unsigned flags:{0x8000,0x4000,0x10}){Fixture f(false,false,false,flags);f.goal(0,1);f.finish();check(f.sink.events.empty(),"non-regular mode");}
 {Fixture f;f.goal(0,2);f.finish();check(f.sink.events.empty(),"score jump cannot unlock");}
 {Fixture f;f.l(0x5002c,0);f.goal(0,1);f.finish();check(f.sink.events.empty(),"controller assignment changed");}
 {Fixture f;f.c.a[5]=0;f.goal(0,1);f.finish();check(f.sink.events.empty(),"wrong game base");}
 {Fixture f;f.m[0x1a976]=0;f.goal(0,1);f.finish();check(f.sink.events.empty(),"wrong code signature");}
 {Fixture f;f.w(0x2ca88,5);f.finish();check(f.sink.events.empty(),"unobserved score cannot win");}
 {Fixture f;f.goal(0,1);f.second();f.w(0x2ca56,0);f.at(0x16f7a);check(f.sink.events.size()==1,"non-clock ending");}
 std::cout<<"PASS "<<checks<<" observer checks\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what();return 1;}}
