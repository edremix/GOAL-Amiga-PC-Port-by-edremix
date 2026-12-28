#pragma once
#include <vector>
#include <cstdint>
#include <algorithm>
class ModernVideo {
 std::vector<uint32_t> base=std::vector<uint32_t>(320*256),twice=std::vector<uint32_t>(640*512),four=std::vector<uint32_t>(1280*1024);
 std::vector<uint32_t> styled=std::vector<uint32_t>(320*256);
 static void scale2(const uint32_t* in,unsigned w,unsigned h,uint32_t* out){
  for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
   auto e=in[y*w+x],b=in[(y?y-1:y)*w+x],d=in[y*w+(x?x-1:x)],f=in[y*w+std::min(x+1,w-1)],g=in[std::min(y+1,h-1)*w+x];
   size_t p=size_t(y*2)*w*2+x*2;out[p]=b!=g&&d!=f&&d==b?d:e;out[p+1]=b!=g&&d!=f&&b==f?f:e;
   out[p+w*2]=b!=g&&d!=f&&d==g?d:e;out[p+w*2+1]=b!=g&&d!=f&&g==f?f:e;
  }
 }
public:
 const std::vector<uint32_t>& rgb(const uint8_t* pixels,bool hd,unsigned filter=1){for(unsigned i=0;i<320*256;i++)base[i]=0xff000000u|(uint32_t(pixels[i*3])<<16)|(uint32_t(pixels[i*3+1])<<8)|pixels[i*3+2];return argb(base.data(),hd,filter);}
 const std::vector<uint32_t>& argb(const uint32_t* pixels,bool hd,unsigned filter=1){
  if(pixels!=base.data())std::copy(pixels,pixels+320*256,base.begin());if(!hd){if(filter==0)return base;for(unsigned y=0;y<256;y++)for(unsigned x=0;x<320;x++){auto c=base[y*320+x];int r=(c>>16)&255,g=(c>>8)&255,b=c&255;if(filter==1&&g>=70&&g>=r*3/2&&g>b*3/2){r=28+r/8;g=108+g/5;b=42+b/10;}if(filter==2&&(y%2==0)){r=r*91/100;g=g*91/100;b=b*91/100;}styled[y*320+x]=0xff000000u|(uint32_t(r)<<16)|(uint32_t(g)<<8)|uint32_t(b);}return styled;}
  scale2(base.data(),320,256,twice.data());scale2(twice.data(),640,512,four.data());
  for(unsigned y=0;y<1024;y++)for(unsigned x=0;x<1280;x++){
   auto& c=four[y*1280+x];int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
   if(filter==1&&g>=70&&g>=r*3/2&&g>b*3/2){int grain=int((x*13+y*7)%3)-1;r=28+r/8+grain;g=108+g/5+grain;b=42+b/10+grain;}
   if(filter==2&&(y%4<2)){r=r*91/100;g=g*91/100;b=b*91/100;}
   c=0xff000000u|(uint32_t(r)<<16)|(uint32_t(g)<<8)|uint32_t(b);
  }
  return four;
 }
};
