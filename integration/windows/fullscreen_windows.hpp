#pragma once
#include <windows.h>
struct FullscreenApi {
 decltype(&GetWindowLongPtrW) get_style=&GetWindowLongPtrW;
 decltype(&SetWindowLongPtrW) set_style=&SetWindowLongPtrW;
 decltype(&GetWindowPlacement) get_placement=&GetWindowPlacement;
 decltype(&SetWindowPlacement) set_placement=&SetWindowPlacement;
 decltype(&MonitorFromWindow) monitor=&MonitorFromWindow;
 decltype(&GetMonitorInfoW) monitor_info=&GetMonitorInfoW;
 decltype(&SetWindowPos) position=&SetWindowPos;
};
// Borderless on the current monitor. Never changes display mode or resolution.
class FullscreenWindow {
 FullscreenApi api;bool enabled=false;LONG_PTR saved_style=0,saved_extended=0;
 WINDOWPLACEMENT placement{};RECT bounds{};
 bool style(HWND w,int index,LONG_PTR value){SetLastError(0);return api.set_style(w,index,value)!=0||GetLastError()==0;}
 void restore_window(HWND w){style(w,GWL_STYLE,saved_style);style(w,GWL_EXSTYLE,saved_extended);api.set_placement(w,&placement);api.position(w,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);}
public:
 explicit FullscreenWindow(FullscreenApi functions={}):api(functions){}
 bool active()const{return enabled;}
 bool toggle(HWND w){
  if(!enabled){
   placement={};placement.length=sizeof(placement);MONITORINFO monitor{};monitor.cbSize=sizeof(monitor);
   if(!api.get_placement(w,&placement)||!api.monitor_info(api.monitor(w,MONITOR_DEFAULTTONEAREST),&monitor))return false;
   saved_style=api.get_style(w,GWL_STYLE);saved_extended=api.get_style(w,GWL_EXSTYLE);bounds=monitor.rcMonitor;
   if(!style(w,GWL_STYLE,saved_style&~LONG_PTR(WS_OVERLAPPEDWINDOW))||
      !style(w,GWL_EXSTYLE,saved_extended&~LONG_PTR(WS_EX_WINDOWEDGE|WS_EX_CLIENTEDGE|WS_EX_DLGMODALFRAME|WS_EX_STATICEDGE))||
      !api.position(w,HWND_TOP,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED)){
    restore_window(w);return false;
   }
   enabled=true;return true;
  }
  if(!style(w,GWL_STYLE,saved_style)||!style(w,GWL_EXSTYLE,saved_extended)||!api.set_placement(w,&placement)||
     !api.position(w,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED)){
   // Keep the state coherent if Windows rejects restoring the normal window.
   style(w,GWL_STYLE,saved_style&~LONG_PTR(WS_OVERLAPPEDWINDOW));
   style(w,GWL_EXSTYLE,saved_extended&~LONG_PTR(WS_EX_WINDOWEDGE|WS_EX_CLIENTEDGE|WS_EX_DLGMODALFRAME|WS_EX_STATICEDGE));
   api.position(w,HWND_TOP,bounds.left,bounds.top,bounds.right-bounds.left,bounds.bottom-bounds.top,SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);return false;
  }
  enabled=false;return true;
 }
};
