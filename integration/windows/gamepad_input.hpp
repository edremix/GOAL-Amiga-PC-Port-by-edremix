#pragma once
#include "desktop_input.hpp"
#include <cstdint>

struct GamepadSample {
 bool connected=false;
 int32_t x=0,y=0; // signed centered axes; positive Y points up
 uint32_t dpad=0; // up=1, down=2, left=4, right=8
 bool fire=false,intro_fire=false,menu=false;
};
inline uint32_t gamepad_pov(uint32_t hundredths){
 if(hundredths>=36000)return 0;
 constexpr uint32_t directions[]={1,9,8,10,2,6,4,5};
 return directions[((hundredths+2250)/4500)%8];
}
inline int32_t gamepad_axis(int32_t value,int32_t minimum,int32_t maximum){
 if(maximum<=minimum)return 0;
 int64_t scaled=(int64_t(value)-minimum)*65535/(int64_t(maximum)-minimum)-32768;
 return int32_t(scaled<-32768?-32768:scaled>32767?32767:scaled);
}
inline DesktopControls gamepad_controls(const GamepadSample& s,int32_t deadzone=7849){
 DesktopControls out;if(!s.connected)return out;
 if(s.dpad&15){out.up=s.dpad&1;out.down=s.dpad&2;out.left=s.dpad&4;out.right=s.dpad&8;}
 else {out.left=s.x<-deadzone;out.right=s.x>deadzone;out.up=s.y>deadzone;out.down=s.y<-deadzone;}
 if(out.left&&out.right)out.left=out.right=false;
 if(out.up&&out.down)out.up=out.down=false;
 out.fire=s.fire;out.intro_fire=s.intro_fire;out.menu=s.menu;return out;
}
inline DesktopControls merge_controls(DesktopControls a,const DesktopControls& b){
 a.left|=b.left;a.right|=b.right;a.up|=b.up;a.down|=b.down;
 a.fire|=b.fire;a.intro_fire|=b.intro_fire;
 a.menu|=b.menu;
 if(a.left&&a.right)a.left=a.right=false;
 if(a.up&&a.down)a.up=a.down=false;
 return a;
}
inline bool gamepad_active(const DesktopControls& s){return s.left||s.right||s.up||s.down||s.fire||s.intro_fire||s.menu;}
