#pragma once
#include <windows.h>
// Compose each frame offscreen. Only the completed image reaches the window.
class WindowBackBuffer {
 HDC memory=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ previous=nullptr;int width=0,height=0;
 void release(){if(memory){if(previous)SelectObject(memory,previous);if(bitmap)DeleteObject(bitmap);DeleteDC(memory);}memory=nullptr;bitmap=nullptr;previous=nullptr;width=height=0;}
public:
 ~WindowBackBuffer(){release();}
 WindowBackBuffer()=default;WindowBackBuffer(const WindowBackBuffer&)=delete;WindowBackBuffer& operator=(const WindowBackBuffer&)=delete;
 HDC begin(HDC target,int w,int h){
  if(w<=0||h<=0)return nullptr;
  if(memory&&width==w&&height==h)return memory;
  HDC next=CreateCompatibleDC(target);if(!next)return nullptr;
  HBITMAP image=CreateCompatibleBitmap(target,w,h);if(!image){DeleteDC(next);return nullptr;}
  HGDIOBJ old=SelectObject(next,image);if(!old||old==HGDI_ERROR){DeleteObject(image);DeleteDC(next);return nullptr;}
  release();memory=next;bitmap=image;previous=old;width=w;height=h;return memory;
 }
 bool present(HDC target)const{return memory&&BitBlt(target,0,0,width,height,memory,0,0,SRCCOPY)!=0;}
};
