#pragma once
#include <cstdint>
struct VideoViewport {int x=0,y=0,width=0,height=0;};
inline VideoViewport video_viewport(int width,int height,unsigned format=0){
 if(width<=0||height<=0)return {};
 if(format==4)return {0,0,width,height};
 int rw=format==1?4:format==2?16:format==3?32:format==5?21:320,rh=format==1?3:format==2||format==3||format==5?9:256;
 int w=width,h=int(int64_t(width)*rh/rw);
 if(h>height){h=height;w=int(int64_t(height)*rw/rh);}
 return {(width-w)/2,(height-h)/2,w,h};
}
