#pragma once
#include "runtime.hpp"
#include "diagnostic.hpp"
#include "save_game.hpp"
#include "modern_video.hpp"
#include "human_name_input.hpp"
#include "localization_fix.hpp"
#include <algorithm>
#include <utility>
#ifdef GOAL_ACHIEVEMENTS
#include "achievement_session.hpp"
#include <memory>
#endif

extern "C" int step_audio(CPU*,uint8_t*,uint32_t,Devices*,Host*,Video*,PaulaAudio*);
extern "C" const char* last_error();

// Platform-neutral owner used by JNI and the desktop verification harness.
// Automatic start emits joystick/pin events; it never changes game variables.
class GameSession {
 struct Event {uint32_t frame,joy,pins;};
 static constexpr Event start_events[]={
  {950,768,255},{986,0,255},{990,0,127},{994,0,255},
  {1120,1,255},{1140,0,255},{1145,0,127},{1149,0,255},
  {1320,3,255},{1338,0,255},{1340,1,255},{1370,0,255},
  {1375,0,127},{1379,0,255},{1480,3,255},{1511,0,255},
  {1515,0,127},{1519,0,255},{1675,0,127},{1700,0,255}
 };
 // 0: original intro, 1: automatic Arcade setup, 2: German menu then manual.
 uint32_t automatic_end=0;size_t next_event=0;uint32_t auto_joy=0,auto_pins=255;
 void input(uint32_t joy,bool fire){
  if(automatic_end&&video.frames<=automatic_end){
   while(next_event<std::size(start_events)&&start_events[next_event].frame<=video.frames){
    auto_joy=start_events[next_event].joy;auto_pins=start_events[next_event].pins;++next_event;
   }
   video.joy1=auto_joy;video.ciaa_pins=auto_pins;
   if(video.frames>=100&&video.frames<103)video.ciaa_pins&=~64u;
  }else{video.joy1=joy;video.ciaa_pins=fire?127:255;}
 }
public:
 std::vector<uint8_t> memory,pixels,disks[2],valid[2];
 CPU cpu{};Devices devices{};Host host{};Video video{};PaulaAudio audio;
 std::vector<InputEvent> input_history;
 int status=0;std::string error;
 ModernVideo presentation;
 HumanNames::Keyboard keyboard;
#ifdef GOAL_ACHIEVEMENTS
 std::unique_ptr<GoalAchievements::Session> achievements;
 bool achievement_custom_data=false;
 void enable_achievements(const char* session,bool custom_data,bool continuing=false){
  achievements.reset();achievement_custom_data=custom_data;
  achievements=std::make_unique<GoalAchievements::Session>(true,custom_data,session);
  if(continuing)achievements->observer.loaded();
 }
#endif
 GameSession(std::vector<uint8_t> original,std::vector<uint8_t> disk1,
             std::vector<uint8_t> disk2,std::vector<uint8_t> valid1,
             std::vector<uint8_t> valid2,unsigned start_mode):
  automatic_end(start_mode==1?1700:start_mode==2?994:0),memory(0x1000000,0),pixels(320*256*3,0),
  disks{std::move(disk1),std::move(disk2)},valid{std::move(valid1),std::move(valid2)}{
  if(start_mode>2)throw std::runtime_error("unknown start mode");
  if(original.size()!=161654||disks[0].size()!=901120||disks[1].size()!=901120||valid[0].size()!=1760||valid[1].size()!=1760)
   throw std::runtime_error("unsupported original data geometry");
  GoalLocale::disk(disks[0]);std::copy(original.begin()+0x22,original.begin()+0x22+0x25b80,memory.begin()+0x5900);
  cpu.pc=0x5900;cpu.sr=0x2700;cpu.a[7]=0x7f000;
  devices.profile=2;devices.dma=0x650;devices.ciaa[0]=255;devices.ciaa[2]=3;
  host={{disks[0].data(),disks[1].data()},{valid[0].data(),valid[1].data()},
        {uint32_t(disks[0].size()),uint32_t(disks[1].size())},0};
  video.pixels=pixels.data();input(0,false);
 }
 GameSession(const GameSession&)=delete;
 GameSession& operator=(const GameSession&)=delete;
 void save(const std::filesystem::path& path){
  if(keyboard.busy())throw std::runtime_error("Please wait until name entry has finished.");
  if(status)throw std::runtime_error("Angehaltenes Spiel kann nicht gespeichert werden.");
  if(automatic_end&&video.frames<=automatic_end)throw std::runtime_error("Bitte das Ende des automatischen Starts abwarten.");
  write_saved_game(path,saved_game_bytes(cpu,devices,host,video,memory,pixels,audio));
 }
 void resume(const std::filesystem::path& path){
  restore_saved_game(cpu,devices,host,video,memory,pixels,audio,read_saved_game(path));
#ifdef GOAL_ACHIEVEMENTS
  if(achievements)achievements->observer.loaded();
#endif
  GoalLocale::state(memory);
  keyboard.clear();automatic_end=0;next_event=0;auto_joy=0;auto_pins=255;status=0;error.clear();input_history.clear();record_input(input_history,video);
 }
 int advance(uint32_t joy,bool fire,bool first_fire=false){
  if(status)return status;
  keyboard.deliver(devices,memory);audio.pcm.clear();input(joy,fire);if(first_fire)video.ciaa_pins&=~64u;uint32_t previous=video.frames;
  record_input(input_history,video);
#ifdef GOAL_ACHIEVEMENTS
  bool tracking=achievements&&achievements->tracking();
  if(tracking&&(!automatic_end||video.frames>automatic_end))achievements->observer.input(joy||fire);
#endif
  for(unsigned i=0;i<40000;i++){
#ifdef GOAL_ACHIEVEMENTS
   if(tracking)achievements->observer.before(cpu,memory);
#endif
   status=step_audio(&cpu,memory.data(),uint32_t(memory.size()),&devices,&host,&video,&audio);
   if(status){error=last_error();return status;}
   if(video.frames!=previous){
#ifdef GOAL_ACHIEVEMENTS
    if(tracking)achievements->observer.frame(memory);
#endif
    input(joy,fire);if(first_fire)video.ciaa_pins&=~64u;return 0;}
  }
  status=-4;error="frame instruction budget exceeded";return status;
 }
};
