#pragma once
#include "video.hpp"

struct DesktopControls {
 bool left=false,right=false,up=false,down=false,fire=false,intro_fire=false,menu=false;
 void apply(Video& video)const{
  video.joy0=0;
  video.joy1=(uint32_t(left)<<9)|(uint32_t(up^left)<<8)|(uint32_t(right)<<1)|uint32_t(down^right);
  video.ciaa_pins=255u&~(fire?128u:0u)&~(intro_fire?64u:0u);
 }
};
inline bool desktop_manual_input(uint32_t frame,bool has_script,uint32_t last_script_frame){
 return !has_script||frame>last_script_frame;
}
