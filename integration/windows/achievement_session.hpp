#pragma once
#include "goal_achievements.hpp"
#include <rl_achievements.h>
#include <cstdlib>

namespace GoalAchievements {
class Session {
 bool enabled;
public:
 Observer<Session> observer;
 explicit Session(bool live,bool custom_data,const char* explicit_session=nullptr):enabled(false),observer(*this){
  const char* channel=explicit_session?explicit_session:std::getenv("RL_SESSION");const char* test=explicit_session?nullptr:std::getenv("RL_ACH_TEST");
  enabled=live&&((channel&&*channel)||(test&&*test&&std::strcmp(test,"0")!=0));
  if(enabled){
   // The catalog ID is assigned by RecompLauncher; do not invent one.
   if(explicit_session)rl_ach_set_session(explicit_session);
   rl_ach_set_info(nullptr,"1.0.9");rl_ach_init("",nullptr,nullptr);
   if(custom_data)rl_ach_casual("custom_data");
  }
 }
 ~Session(){if(enabled)rl_ach_shutdown();}
 bool tracking()const{return enabled;}
 void frame(){if(enabled)rl_ach_frame();}
 void event(const char* name){if(enabled)rl_ach_event(name);}
 void loaded(){if(enabled){rl_ach_save_loaded();rl_ach_casual("save_state");}}
};
}
