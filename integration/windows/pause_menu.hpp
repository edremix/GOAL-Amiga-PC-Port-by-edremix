#pragma once
#include "desktop_input.hpp"
#include <string>
enum class PauseAction {None,Resume,Save,Load,Fullscreen,Aspect,Graphics,Filter,Slot,Backup,Volume,Deadzone,Readability,Settings,Quit};
inline bool controls_neutral(const DesktopControls& input){return !input.left&&!input.right&&!input.up&&!input.down&&!input.fire&&!input.intro_fire&&!input.menu;}
class PauseMenu {
 bool armed=false,up=false,down=false,fire=false,back=false;
public:
 bool settings=false;unsigned selected=0;bool confirm_quit=false;std::wstring notice;
 void release_gate(){armed=false;up=down=fire=back=false;}
 void focus_pause(){settings=false;selected=0;confirm_quit=false;notice=L"Fenster gewechselt. Mit Weiterspielen fortsetzen.";release_gate();}
 PauseAction update(const DesktopControls& input){
  if(!armed){if(controls_neutral(input))armed=true;return PauseAction::None;}
  bool u=input.up&&!up,d=input.down&&!down,f=input.fire&&!fire,b=input.menu&&!back;
  up=input.up;down=input.down;fire=input.fire;back=input.menu;
  if(b){if(confirm_quit){confirm_quit=false;return PauseAction::None;}if(settings){settings=false;selected=0;return PauseAction::None;}return PauseAction::Resume;}
  if(confirm_quit)return f?PauseAction::Quit:PauseAction::None;
  if(u!=d){unsigned count=settings?8:7;selected=(selected+(u?count-1:1))%count;notice.clear();}
  if(!f)return PauseAction::None;
  if(settings){constexpr PauseAction options[]={PauseAction::Graphics,PauseAction::Filter,PauseAction::Aspect,PauseAction::Fullscreen,PauseAction::Volume,PauseAction::Deadzone,PauseAction::Readability,PauseAction::Settings};if(selected==7){settings=false;selected=0;return PauseAction::None;}return options[selected];}
  if(selected==6){confirm_quit=true;return PauseAction::None;}
  constexpr PauseAction actions[]={PauseAction::Resume,PauseAction::Save,PauseAction::Load,PauseAction::Slot,PauseAction::Backup,PauseAction::Settings};
  if(selected==5){settings=true;selected=0;return PauseAction::Settings;}
  return actions[selected];
 }
};
