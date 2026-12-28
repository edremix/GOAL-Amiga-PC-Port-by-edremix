#pragma once
#include <windows.h>
#include <algorithm>
#include "pause_menu.hpp"
inline void draw_pause_menu(HDC dc,const RECT& client,const PauseMenu& menu,unsigned aspect=1,bool hd=true,unsigned filter=1,unsigned slot=0,unsigned volume=100,unsigned deadzone=24,bool hud=true){
 if(client.right<48||client.bottom<48)return;
 int width=std::min(580,int(client.right)-24),height=std::min(490,int(client.bottom)-24);
 RECT panel{(client.right-width)/2,(client.bottom-height)/2,(client.right+width)/2,(client.bottom+height)/2};
 HBRUSH bg=CreateSolidBrush(RGB(12,30,24));FillRect(dc,&panel,bg);DeleteObject(bg);
 HFONT font=CreateFontW(-std::max(14,std::min(30,height/16)),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 auto old=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,249,246));
 RECT title{panel.left+16,panel.top+12,panel.right-16,panel.top+46};DrawTextW(dc,menu.settings?L"EINSTELLUNGEN":L"PAUSE",-1,&title,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 const wchar_t* formats[]={L"Original",L"4:3",L"16:9",L"32:9",L"Display fuellen",L"21:9"};
 std::wstring format=L"Bildformat: "+std::wstring(formats[aspect%6]);
 std::wstring slotText=L"Speicherplatz: "+std::to_wstring(slot+1)+L" / 5",volumeText=L"Lautstaerke: "+std::to_wstring(volume)+L" %",deadText=L"Stick-Totzone: "+std::to_wstring(deadzone)+L" %";
 const wchar_t* mainEntries[]={L"Weiterspielen",L"Spiel speichern",L"Spielstand laden",slotText.c_str(),L"Vorherige Sicherung laden",L"Einstellungen",L"Spiel beenden"};
 const wchar_t* filters[]={L"Bildstil: Klar",L"Bildstil: Lebendig",L"Bildstil: Roheffekt"};
 const wchar_t* options[]={hd?L"Grafik: HD (4x)":L"Grafik: Original",filters[filter%3],format.c_str(),L"Vollbild umschalten",volumeText.c_str(),deadText.c_str(),hud?L"Spielanzeige: vergroessert":L"Spielanzeige: Original",L"Zurueck"};
 auto entries=menu.settings?options:mainEntries;
 unsigned count=menu.settings?8:7;int row=std::max(20,(height-145)/int(count));
 for(unsigned i=0;i<count;i++){
  RECT r{panel.left+16,panel.top+48+int(i)*row,panel.right-16,panel.top+48+int(i+1)*row};
  if(i==menu.selected){HBRUSH selected=CreateSolidBrush(RGB(43,83,62));FillRect(dc,&r,selected);DeleteObject(selected);}
  SetTextColor(dc,RGB(245,249,246));DrawTextW(dc,entries[i],-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }
 RECT message{panel.left+16,panel.top+52+int(count)*row,panel.right-16,panel.bottom-34};
 SetTextColor(dc,RGB(172,227,188));
 const wchar_t* text=menu.confirm_quit?L"Ohne weiteres Speichern beenden?\nFeuer: ja | Back/Select oder P: abbrechen":menu.notice.c_str();
 DrawTextW(dc,text,-1,&message,DT_CENTER|DT_WORDBREAK);
 RECT footer{panel.left+12,panel.bottom-36,panel.right-12,panel.bottom-4};SetTextColor(dc,RGB(194,204,198));
 DrawTextW(dc,L"Hoch/Runter: Auswahl | Feuer/Enter: OK",-1,&footer,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 SelectObject(dc,old);DeleteObject(font);
}
