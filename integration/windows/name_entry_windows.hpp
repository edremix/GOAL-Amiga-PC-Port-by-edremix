#pragma once
#include <windows.h>
#include <string>
#include <stdexcept>
namespace WindowsNames {
inline bool normalize(const std::wstring& input,std::string& result){
 result.clear();for(wchar_t ch:input){
  switch(ch){case L'ä':case L'Ä':result+="ae";continue;case L'ö':case L'Ö':result+="oe";continue;case L'ü':case L'Ü':result+="ue";continue;case L'ß':result+="ss";continue;}
  if(ch>=L'A'&&ch<=L'Z')ch+=L'a'-L'A';
  if(!((ch>=L'a'&&ch<=L'z')||(ch>=L'0'&&ch<=L'9')||ch==L' '||ch==L'-'||ch==L'.'))return false;
  result+=char(ch);
 }
 auto first=result.find_first_not_of(' ');if(first==std::string::npos)return false;
 result=result.substr(first,result.find_last_not_of(' ')-first+1);return result.size()<=19;
}
struct Dialog {HWND edit=nullptr;bool done=false,accepted=false;std::string value;};
inline LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto d=reinterpret_cast<Dialog*>(GetWindowLongPtrW(w,GWLP_USERDATA));
 if(msg==WM_NCCREATE){d=static_cast<Dialog*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(d));}
 if(d&&msg==WM_COMMAND){
  if(LOWORD(wp)==IDCANCEL){d->done=true;return 0;}
  if(LOWORD(wp)==IDOK){wchar_t text[128]{};GetWindowTextW(d->edit,text,128);
   if(!normalize(text,d->value)){MessageBoxW(w,L"Bitte 1–19 Zeichen verwenden: Buchstaben A–Z, Zahlen, Leerzeichen, Bindestrich oder Punkt. Umlaute werden als ae/oe/ue geschrieben.",L"Spielername",MB_OK|MB_ICONINFORMATION);SetFocus(d->edit);return 0;}
   d->accepted=true;d->done=true;return 0;
  }
 }
 if(d&&msg==WM_CLOSE){d->done=true;return 0;}
 return DefWindowProcW(w,msg,wp,lp);
}
inline bool show(HWND owner,const std::string& current,std::string& value){
 HINSTANCE instance=GetModuleHandleW(nullptr);WNDCLASSW cls{};cls.lpfnWndProc=procedure;cls.hInstance=instance;cls.lpszClassName=L"GoalHumanName";cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);RegisterClassW(&cls);
 Dialog d;RECT parent{};GetWindowRect(owner,&parent);RECT rect{0,0,460,160};AdjustWindowRectEx(&rect,WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_DLGMODALFRAME);int width=rect.right-rect.left,height=rect.bottom-rect.top;
 HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME|WS_EX_CONTROLPARENT,cls.lpszClassName,L"Spielername bearbeiten",WS_CAPTION|WS_SYSMENU,(parent.left+parent.right-width)/2,(parent.top+parent.bottom-height)/2,width,height,owner,nullptr,instance,&d);if(!dialog)throw std::runtime_error("Name dialog could not be opened.");
 auto control=[&](const wchar_t* kind,const wchar_t* text,DWORD style,int x,int y,int w,int h,int id){HWND c=CreateWindowExW(kind==std::wstring(L"EDIT")?WS_EX_CLIENTEDGE:0,kind,text,WS_CHILD|WS_VISIBLE|style,x,y,w,h,dialog,reinterpret_cast<HMENU>(INT_PTR(id)),instance,nullptr);SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return c;};
 control(L"STATIC",L"Name (maximal 19 Zeichen):",0,18,16,420,22,0);std::wstring initial(current.begin(),current.end());
 d.edit=control(L"EDIT",initial.c_str(),WS_TABSTOP|ES_AUTOHSCROLL,18,43,424,28,100);SendMessageW(d.edit,EM_SETLIMITTEXT,38,0);
 control(L"STATIC",L"Umlaute werden in ae / oe / ue umgewandelt.",0,18,80,424,22,0);
 control(L"BUTTON",L"Übernehmen",WS_TABSTOP|BS_DEFPUSHBUTTON,206,117,114,28,IDOK);control(L"BUTTON",L"Abbrechen",WS_TABSTOP,328,117,114,28,IDCANCEL);
 EnableWindow(owner,FALSE);ShowWindow(dialog,SW_SHOW);SetFocus(d.edit);SendMessageW(d.edit,EM_SETSEL,0,-1);
 MSG msg{};while(!d.done){BOOL status=GetMessageW(&msg,nullptr,0,0);if(status<=0){if(status==0)PostQuitMessage(int(msg.wParam));break;}
  if(msg.message==WM_KEYDOWN&&(msg.wParam==VK_RETURN||msg.wParam==VK_ESCAPE)){SendMessageW(dialog,WM_COMMAND,msg.wParam==VK_RETURN?IDOK:IDCANCEL,0);continue;}
  if(!IsDialogMessageW(dialog,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
 EnableWindow(owner,TRUE);DestroyWindow(dialog);SetActiveWindow(owner);SetFocus(owner);if(d.accepted)value=d.value;return d.accepted;
}
}
