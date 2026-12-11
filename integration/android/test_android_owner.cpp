#define GOAL_ACHIEVEMENTS
#include "game_session.hpp"
#include <iostream>
#include <filesystem>
static std::vector<uint8_t> read(const std::filesystem::path& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("missing input");return {std::istreambuf_iterator<char>(f),{}};}
int main(){try{
 namespace fs=std::filesystem;fs::path root="outputs/Goal-Recomp",out="work/recomp-achievements/android-owner";fs::create_directories(out);
 _putenv_s("RL_SESSION","");_putenv_s("RL_ACH_TEST","work/recomplauncher-support/project/achievements/goal-events.draft.json");_putenv_s("RL_ACH_TEST_LOG","work/recomp-achievements/android-owner/sdk.log");
 GameSession g(read(root/"original/disk1/master.dex"),read(root/"original/sector-images/disk1.adf"),read(root/"original/sector-images/disk2.partial.bin"),read(root/"original/sector-images/disk1.valid"),read(root/"original/sector-images/disk2.valid"),1);
 g.enable_achievements(nullptr,false);
 if(!g.achievements->tracking())throw std::runtime_error("SDK test channel inactive");
 for(unsigned i=0;i<3500;i++){if(g.advance(0,false))throw std::runtime_error(g.error);if(g.audio.pcm.size()!=1764)throw std::runtime_error("audio count changed");}
 g.save(out/"checkpoint.goal");
 for(unsigned i=0;i<30;i++)if(g.advance(3,true))throw std::runtime_error(g.error);
 auto memory=g.memory,pixels=g.pixels;auto pcm=g.audio.pcm;
 g.resume(out/"checkpoint.goal");
 for(unsigned i=0;i<30;i++)if(g.advance(3,true))throw std::runtime_error(g.error);
 if(g.memory!=memory||g.pixels!=pixels||g.audio.pcm!=pcm)throw std::runtime_error("resume changed emulated state/audio");
 memory=g.memory;pixels=g.pixels;
 g.enable_achievements("",false,true);
 if(g.achievements->tracking()||g.memory!=memory||g.pixels!=pixels)throw std::runtime_error("empty session or session rebind changed game");
 std::ifstream log(out/"sdk.log");std::string text((std::istreambuf_iterator<char>(log)),{});
 if(text.find("Save loaded")==std::string::npos||text.find("save_state")==std::string::npos||text.find("Unlocked")!=std::string::npos||text.find("PROBLEM")!=std::string::npos)throw std::runtime_error("unexpected save/test messages");
 std::cout<<"PASS: Android GameSession hooks with real SDK, 3500 fields, exact per-field PCM, deterministic save/resume, no automated awards and safe session disconnect\n";
}catch(const std::exception& e){std::cerr<<e.what();return 1;}}
