#pragma once
#include <cstdint>
// Identify the original dark scoreboard, never alter guest state.
inline bool readable_hud_available(const uint32_t* pixels){
 unsigned dark=0,ink=0,grass=0;
 for(unsigned y=32;y<220;y+=8)for(unsigned x=0;x<320;x+=8){auto c=pixels[y*320+x];unsigned r=(c>>16)&255,g=(c>>8)&255,b=c&255;grass+=g>40&&g>r*13/10&&g>b*12/10;}
 if(grass<150)return false;
 for(unsigned y=226;y<256;y++)for(unsigned x=0;x<320;x++){
  auto c=pixels[y*320+x]&0xffffff;
  if(((c>>16)&255)<24&&((c>>8)&255)<40&&(c&255)<40)++dark;else ++ink;
 }
 return dark>8500&&ink>25&&ink<1000;
}
