// Original-code video preview. All game pixels come from guest bitplanes.
#define NOMINMAX
#include <windows.h>
#include "runtime.hpp"
#include "audio_windows.hpp"
#include "desktop_input.hpp"
#include "gamepad_windows.hpp"
#include "native_state.hpp"
#include "save_game.hpp"
#include "diagnostic.hpp"
#include "frame_pacer.hpp"
#include "frame_stats.hpp"
#include "fullscreen_windows.hpp"
#include "video_viewport.hpp"
#include "modern_video.hpp"
#include "back_buffer_windows.hpp"
#include "pause_menu_windows.hpp"
#include "save_slots.hpp"
#include "data_overrides.hpp"
#include "readable_hud.hpp"
#include "display_config.hpp"
#include "localization_fix.hpp"
#include "launcher_support.hpp"
#include "achievement_session.hpp"
#include "../android/native/human_name_input.hpp"
#include "name_entry_windows.hpp"
#include <functional>
#include <chrono>
#include <memory>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <map>
#include <array>
namespace fs=std::filesystem;
extern "C" int step_video(CPU*,uint8_t*,uint32_t,Devices*,Host*,Video*);
extern "C" int step_audio(CPU*,uint8_t*,uint32_t,Devices*,Host*,Video*,PaulaAudio*);
extern "C" const char* last_error();
static bool load_backup=false;
static bool closed=false,report_requested=false,save_requested=false,load_requested=false;static uint32_t display[320*256]{};
static PauseMenu* pause_overlay=nullptr;
static bool focus_pause_requested=false,fullscreen_requested=false,suppress_enter=false;
static FullscreenWindow fullscreen;
static WindowBackBuffer back_buffer;
static ModernVideo modern_video;static unsigned aspect=1,filter=1;static bool hd_graphics=true;static bool aspect_requested=false,graphics_requested=false;static fs::path display_config;
static unsigned active_slot=0,volume=100,stick_deadzone=24;static bool readable_hud=true;
static void save_display_config(){GoalDisplayConfig::write_integers(display_config.wstring(),L"Anzeige",{{L"Format",aspect},{L"HD",unsigned(hd_graphics)},{L"Filter",filter}});}
static void save_extra_config(){GoalDisplayConfig::write_integers(display_config.wstring(),L"Anzeige",{{L"Format",aspect},{L"HD",unsigned(hd_graphics)},{L"Filter",filter},{L"Slot",active_slot},{L"Volume",volume},{L"Deadzone",stick_deadzone},{L"HUD",unsigned(readable_hud)}});}
static Video* input_video=nullptr;static bool menu_mode=false;
static DesktopControls poll_controls(HWND window,WindowsGamepads* gamepads){
 DesktopControls input;
 if(GetForegroundWindow()!=window)return input;
 auto down=[](int key){return (GetAsyncKeyState(key)&0x8000)!=0;};
 input.left=down(VK_LEFT);input.right=down(VK_RIGHT);input.up=down(VK_UP);input.down=down(VK_DOWN);
 bool enter=down(VK_RETURN);if(!enter)suppress_enter=false;
 input.menu=down('P');input.fire=down(VK_SPACE)||(enter&&!suppress_enter);input.intro_fire=down(VK_LBUTTON);
 return gamepads?merge_controls(input,gamepads->sample()):input;
}
static std::vector<uint8_t> read_file(const fs::path& p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("required input file missing");return {std::istreambuf_iterator<char>(f),{}};}
static void bmp(const fs::path& p,const uint8_t* rgb){
 fs::create_directories(p.parent_path());std::ofstream f(p,std::ios::binary);
 BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+320*256*3;
 BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=320;info.biHeight=256;info.biPlanes=1;info.biBitCount=24;info.biCompression=BI_RGB;
 f.write(reinterpret_cast<char*>(&file),sizeof(file));f.write(reinterpret_cast<char*>(&info),sizeof(info));
 for(int y=255;y>=0;y--)for(int x=0;x<320;x++){const uint8_t* c=rgb+(y*320+x)*3;uint8_t bgr[]{c[2],c[1],c[0]};f.write(reinterpret_cast<char*>(bgr),3);}
}
static LRESULT CALLBACK procedure(HWND w,UINT message,WPARAM wp,LPARAM lp){
 if(message==WM_ERASEBKGND)return 1;
 if((message==WM_ACTIVATEAPP&&!wp)||(message==WM_SIZE&&wp==SIZE_MINIMIZED))focus_pause_requested=true;
 if((message==WM_KEYDOWN||message==WM_SYSKEYDOWN)&&!(lp&(1LL<<30))&&
    (wp==VK_F11||(message==WM_SYSKEYDOWN&&wp==VK_RETURN&&(lp&(1LL<<29))))){fullscreen_requested=true;if(wp==VK_RETURN)suppress_enter=true;return 0;}
 if(message==WM_SYSCHAR&&wp==VK_RETURN)return 0;
 if(message==WM_KEYDOWN&&!(lp&(1LL<<30))&&wp==VK_F7){graphics_requested=true;return 0;}
 if(message==WM_KEYDOWN&&!(lp&(1LL<<30))&&wp==VK_F8){aspect_requested=true;return 0;}
 if(message==WM_DESTROY){closed=true;PostQuitMessage(0);return 0;}
 if(message==WM_KEYDOWN&&wp==VK_ESCAPE){DestroyWindow(w);return 0;}
 if(message==WM_KEYDOWN&&!(lp&(1LL<<30))&&wp==VK_F6){save_requested=true;return 0;}
 if(message==WM_KEYDOWN&&!(lp&(1LL<<30))&&wp==VK_F9){load_requested=true;return 0;}
 if(message==WM_KEYDOWN&&wp==VK_F12){report_requested=true;return 0;}
 if((message==WM_DEVICECHANGE&&(wp==DBT_DEVICEARRIVAL||wp==DBT_DEVICEREMOVECOMPLETE))||(message==WM_KEYDOWN&&wp==VK_F5)){
  auto pads=reinterpret_cast<WindowsGamepads*>(GetWindowLongPtrW(w,GWLP_USERDATA));if(pads)pads->request_rescan();return 0;
 }
 if(input_video){
  if(message==WM_LBUTTONDOWN){SetFocus(w);SetCapture(w);return 0;}
  if(message==WM_LBUTTONUP){ReleaseCapture();return 0;}
  if(message==WM_KILLFOCUS){DesktopControls{}.apply(*input_video);return 0;}
 }
 if(message==WM_PAINT){PAINTSTRUCT ps;HDC window_dc=BeginPaint(w,&ps);RECT rc;GetClientRect(w,&rc);HDC dc=back_buffer.begin(window_dc,rc.right,rc.bottom);if(!dc){EndPaint(w,&ps);return 0;}FillRect(dc,&rc,reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
  bool match_screen=readable_hud_available(display);unsigned presentation=match_screen?aspect:4;auto viewport=video_viewport(rc.right,rc.bottom,presentation);const auto& presented=modern_video.argb(display,hd_graphics,filter);int source_width=hd_graphics?1280:320,source_height=hd_graphics?1024:256;
  BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=source_width;info.bmiHeader.biHeight=-source_height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
  SetStretchBltMode(dc,COLORONCOLOR);StretchDIBits(dc,viewport.x,viewport.y,viewport.width,viewport.height,0,0,source_width,source_height,presented.data(),&info,DIB_RGB_COLORS,SRCCOPY);if(readable_hud&&match_screen){
   int width=std::min(int(viewport.width*.94),int(viewport.height*1.5)),height=width/10;
   int top=viewport.y+viewport.height-height;
   RECT band{viewport.x,std::min(top,viewport.y+viewport.height*224/256),viewport.x+viewport.width,viewport.y+viewport.height};HBRUSH brush=CreateSolidBrush(RGB(0,17,17));FillRect(dc,&band,brush);DeleteObject(brush);
   BITMAPINFO crop=info;crop.bmiHeader.biHeight=-(source_height/8);
   StretchDIBits(dc,viewport.x+(viewport.width-width)/2,top,width,height,0,0,source_width,source_height/8,presented.data()+source_width*(source_height*7/8),&crop,DIB_RGB_COLORS,SRCCOPY);
  }if(pause_overlay)draw_pause_menu(dc,rc,*pause_overlay,aspect,hd_graphics,filter,active_slot,volume,stick_deadzone,readable_hud);back_buffer.present(window_dc);EndPaint(w,&ps);return 0;
 }
 return DefWindowProcW(w,message,wp,lp);
}
static void pause_game(HWND window,WindowsGamepads* pads,const std::function<void(bool)>& save_load,bool focus_pause){
 PauseMenu menu;pause_overlay=&menu;bool finished=false;
 if(focus_pause)menu.focus_pause();
 InvalidateRect(window,nullptr,FALSE);
 while(!closed){
  MSG message;while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}
  if(closed)break;
  if(focus_pause_requested){focus_pause_requested=false;finished=false;menu.focus_pause();InvalidateRect(window,nullptr,FALSE);}
  auto input=poll_controls(window,pads);
  if(GetForegroundWindow()!=window){menu.release_gate();Sleep(20);continue;}
  if(finished){if(controls_neutral(input))break;Sleep(20);continue;}
  auto old_selected=menu.selected;auto old_confirm=menu.confirm_quit;auto old_notice=menu.notice;auto old_settings=menu.settings;
  auto action=menu.update(input);
  if(save_requested||load_requested){action=load_requested?PauseAction::Load:PauseAction::Save;save_requested=load_requested=false;}
  if(aspect_requested){aspect_requested=false;action=PauseAction::Aspect;}if(graphics_requested){graphics_requested=false;action=PauseAction::Graphics;}
  if(action==PauseAction::Aspect||action==PauseAction::Graphics||action==PauseAction::Filter){if(action==PauseAction::Aspect)aspect=(aspect+1)%6;else if(action==PauseAction::Graphics)hd_graphics=!hd_graphics;else filter=(filter+1)%3;save_display_config();menu.release_gate();InvalidateRect(window,nullptr,FALSE);}
  if(fullscreen_requested){fullscreen_requested=false;action=PauseAction::Fullscreen;}
  if(action==PauseAction::Fullscreen){
   bool changed=fullscreen.toggle(window);menu.notice=changed?(fullscreen.active()?L"Vollbild eingeschaltet.":L"Fenstermodus eingeschaltet."):L"Bildschirmmodus konnte nicht gewechselt werden.";
   menu.release_gate();InvalidateRect(window,nullptr,FALSE);
  }
  if(action==PauseAction::Slot){active_slot=(active_slot+1)%5;save_extra_config();menu.notice=L"Speicherplatz "+std::to_wstring(active_slot+1)+L" ausgewaehlt.";}
  if(action==PauseAction::Volume||action==PauseAction::Deadzone||action==PauseAction::Readability){
   if(action==PauseAction::Volume)volume=volume>=25?volume-25:volume?0:100;
   if(action==PauseAction::Deadzone)stick_deadzone=stick_deadzone==15?24:stick_deadzone==24?35:15;
   if(action==PauseAction::Readability)readable_hud=!readable_hud;
   save_extra_config();if(pads)pads->set_deadzone(stick_deadzone);InvalidateRect(window,nullptr,FALSE);
  }
  if(action==PauseAction::Backup){load_backup=true;action=PauseAction::Load;}
  if(action==PauseAction::Save||action==PauseAction::Load){
   try{save_load(action==PauseAction::Load);menu.notice=action==PauseAction::Load?L"Spielstand geladen.":L"Spielstand gespeichert.";}
   catch(const std::exception& e){std::string error=e.what();menu.notice.assign(error.begin(),error.end());}
   load_backup=false;menu.release_gate();
  }
  if(action==PauseAction::Quit){DestroyWindow(window);break;}
  if(action==PauseAction::Resume)finished=true;
  if(old_settings!=menu.settings||action!=PauseAction::None||old_selected!=menu.selected||old_confirm!=menu.confirm_quit||old_notice!=menu.notice||action==PauseAction::Save||action==PauseAction::Load)InvalidateRect(window,nullptr,FALSE);
  Sleep(20);
 }
 pause_overlay=nullptr;if(!closed)InvalidateRect(window,nullptr,FALSE);
}
int wmain(int argc,wchar_t** argv){
 try{
  auto launcher=GoalLauncher::options(argc,argv);
  if(launcher.prepare)return GoalLauncher::prepare(launcher);
  fs::path exe_dir=fs::absolute(argv[0]).parent_path();
  fs::path root=fs::exists(exe_dir/L"original/disk1/master.dex")?exe_dir:exe_dir.parent_path(),output,input_script,wav_path;
  std::map<uint32_t,std::array<uint32_t,3>> scripted_input;
  bool headless=false,quick_start=false,resume_saved=false,start_windowed=false;uint32_t max_frames=0,capture_every=50,fire_frame=0;
  auto app_name=fs::path(argv[0]).filename().wstring();menu_mode=app_name.find(L"Menue")!=std::wstring::npos||app_name.find(L"Spiel")!=std::wstring::npos;
  for(int n=1;n<argc;n++){std::wstring arg=argv[n];if(arg==L"--resume")resume_saved=true;else if(arg==L"--headless")headless=true;else if(arg==L"--menu")menu_mode=true;else if(arg==L"--windowed")start_windowed=true;else if(arg==L"--fire-frame"&&n+1<argc)fire_frame=std::stoul(argv[++n]);else if(arg==L"--root"&&n+1<argc)root=argv[++n];else if(arg==L"--output"&&n+1<argc)output=argv[++n];else if(arg==L"--frames"&&n+1<argc)max_frames=std::stoul(argv[++n]);else if(arg==L"--capture-every"&&n+1<argc)capture_every=std::stoul(argv[++n]);}
  for(int n=1;n<argc;n++)if(std::wstring(argv[n])==L"--input-script"&&n+1<argc)input_script=argv[++n];
  for(int n=1;n<argc;n++)if(std::wstring(argv[n])==L"--quick-start")quick_start=true;
  if(resume_saved&&(quick_start||!input_script.empty()))throw std::runtime_error("resume cannot use another start mode");
  if(quick_start&&!input_script.empty())throw std::runtime_error("direct start cannot use a menu start script");
  bool mute=false;for(int n=1;n<argc;n++){if(std::wstring(argv[n])==L"--wav"&&n+1<argc)wav_path=argv[++n];else if(std::wstring(argv[n])==L"--mute")mute=true;}
  if(!input_script.empty()){
   std::ifstream file(input_script);if(!file)throw std::runtime_error("input script missing");
   std::string line;uint32_t previous=0;bool first=true;
   while(std::getline(file,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);uint32_t f,j0,j1,pins;
    if(!(row>>f>>j0>>j1>>pins)||j0>65535||j1>65535||pins>255||(!first&&f<=previous))throw std::runtime_error("invalid input script");
    scripted_input[f]={j0,j1,pins};previous=f;first=false;
   }
  }
  if(headless&&!max_frames)max_frames=500;
  if(menu_mode&&!fire_frame&&!resume_saved)fire_frame=100;
  if(!headless&&!max_frames&&!menu_mode)max_frames=1500;
  bool classic=false;for(int i=1;i<argc;i++)if(std::wstring(argv[i])==L"--classic")classic=true;
  fs::path user_root=launcher.explicit_data?launcher.data:root;
  if(launcher.explicit_data||fs::exists(launcher.data/L"game-data/original/disk1/master.dex")){root=launcher.data/L"game-data";user_root=launcher.data;}
  if(!fs::exists(root/L"original/disk1/master.dex")&&!headless){
   if(launcher.managed)throw std::runtime_error("Game data is missing. Run Easy Setup in RecompLauncher.");
   if(!GoalLauncher::pick(launcher.disc1,L"Goal! v1.1 SPS 1817 - select Disc 1 IPF")||!GoalLauncher::pick(launcher.disc2,L"Goal! v1.1 SPS 1817 - select Disc 2 IPF"))return 0;
   if(GoalLauncher::prepare(launcher))throw std::runtime_error("The game images could not be imported. Select both supported SPS 1817 discs.");
   root=launcher.data/L"game-data";user_root=launcher.data;
  }
  if(launcher.explicit_data)fs::create_directories(user_root);
  std::ofstream launcher_log;if(launcher.explicit_data){fs::create_directories(user_root/L"logs");std::error_code ec;fs::remove(user_root/L"logs/goal.previous.log",ec);if(fs::exists(user_root/L"logs/goal.log"))fs::rename(user_root/L"logs/goal.log",user_root/L"logs/goal.previous.log");launcher_log.open(user_root/L"logs/goal.log");launcher_log<<"GOAL! 1.0.9 session started\n";launcher_log.flush();}
  bool use_modern=!classic&&fs::exists(root/L"modern/disk1.adf");
  display_config=fs::absolute(user_root/L"Anzeige.ini");auto config_file=display_config.wstring();aspect=GoalDisplayConfig::integer(L"Anzeige",L"Format",1,0,5,config_file);hd_graphics=GoalDisplayConfig::integer(L"Anzeige",L"HD",1,0,1,config_file)!=0;filter=GoalDisplayConfig::integer(L"Anzeige",L"Filter",1,0,2,config_file);
  active_slot=GoalDisplayConfig::integer(L"Anzeige",L"Slot",0,0,4,config_file);volume=GoalDisplayConfig::integer(L"Anzeige",L"Volume",100,0,100,config_file);stick_deadzone=GoalDisplayConfig::integer(L"Anzeige",L"Deadzone",24,15,40,config_file);readable_hud=GoalDisplayConfig::integer(L"Anzeige",L"HUD",1,0,1,config_file)!=0;
  auto save_path=[&](){return user_root/save_slot_name(use_modern,active_slot);};
  auto original=read_file(use_modern&&fs::exists(root/L"modern/master.dex")?root/L"modern/master.dex":root/L"original/disk1/master.dex"),disk1=read_file(use_modern?root/L"modern/disk1.adf":root/L"original/sector-images/disk1.adf"),disk2=read_file(root/L"original/sector-images/disk2.partial.bin"),valid1=read_file(root/L"original/sector-images/disk1.valid"),valid2=read_file(root/L"original/sector-images/disk2.valid");
  if(original.size()!=161654||disk1.size()!=901120||disk2.size()!=901120||valid1.size()!=1760||valid2.size()!=1760)throw std::runtime_error("unsupported input geometry/version");
  GoalLocale::disk(disk1);
  bool custom_data=false;if(use_modern&&fs::exists(user_root/L"Datenpaket.csv"))custom_data=GoalData::apply(read_file(user_root/L"Datenpaket.csv"),original,disk1);
  GoalAchievements::Session achievements(!headless&&input_script.empty(),custom_data);
  if((custom_data||!fs::exists(use_modern?root/L"modern/Anstoss.goal":root/L"start/Anstoss.goal"))&&quick_start){quick_start=false;fire_frame=100;const uint32_t events[][3]={{950,768,255},{986,0,255},{990,0,127},{994,0,255},{1120,1,255},{1140,0,255},{1145,0,127},{1149,0,255},{1320,3,255},{1338,0,255},{1340,1,255},{1370,0,255},{1375,0,127},{1379,0,255},{1480,3,255},{1511,0,255},{1515,0,127},{1519,0,255},{1675,0,127},{1700,0,255}};for(auto& e:events)scripted_input[e[0]]={0,e[1],e[2]};}
  std::vector<uint8_t> memory(0x1000000,0),pixels(320*256*3,0);std::copy(original.begin()+0x22,original.begin()+0x22+0x25b80,memory.begin()+0x5900);
  CPU cpu{};cpu.pc=0x5900;cpu.sr=0x2700;cpu.a[7]=0x7f000;Devices d{};d.profile=2;d.dma=0x650;d.ciaa[0]=255;d.ciaa[2]=3;
  Host host{{disk1.data(),disk2.data()},{valid1.data(),valid2.data()},{uint32_t(disk1.size()),uint32_t(disk2.size())},0};Video video{};video.pixels=pixels.data();input_video=&video;
  if(quick_start){restore_original_state(cpu,d,host,video,memory,pixels,read_file(use_modern?root/L"modern/Anstoss.goal":root/L"start/Anstoss.goal"));achievements.observer.loaded();}
  GoalLocale::state(memory);
  uint32_t initial_frame=video.frames;
  for(unsigned p=0;p<320*256;p++)display[p]=(uint32_t(pixels[p*3])<<16)|(uint32_t(pixels[p*3+1])<<8)|pixels[p*3+2];
  PaulaAudio audio;
  HumanNames::Keyboard name_keyboard;uint32_t last_name_token=0;bool name_release_gate=false;
  if(resume_saved){restore_saved_game(cpu,d,host,video,memory,pixels,audio,read_saved_game(load_backup?backup_save_path(save_path()):save_path()));achievements.observer.loaded();GoalLocale::state(memory);initial_frame=video.frames;
   for(unsigned p=0;p<320*256;p++)display[p]=(uint32_t(pixels[p*3])<<16)|(uint32_t(pixels[p*3+1])<<8)|pixels[p*3+2];}
  WindowsAudio speaker;speaker.set_volume(volume);bool sound=!headless&&!mute&&speaker.open(),mix=sound||!wav_path.empty();
  std::ofstream wav;uint32_t wav_bytes=0;
  if(!wav_path.empty()){if(!wav_path.parent_path().empty())fs::create_directories(wav_path.parent_path());wav.open(wav_path,std::ios::binary);if(!wav)throw std::runtime_error("cannot create audio recording");char blank[44]{};wav.write(blank,44);}
  HWND window=nullptr;std::unique_ptr<WindowsGamepads> gamepads;std::vector<InputEvent> history;uint32_t scripted_pins=255;DesktopControls current_controls;bool pause_latched=false;
  auto apply_input=[&](uint32_t f){auto event=scripted_input.find(f);if(event!=scripted_input.end()){video.joy0=event->second[0];video.joy1=event->second[1];scripted_pins=event->second[2];}
   if(window&&desktop_manual_input(f,!scripted_input.empty(),scripted_input.empty()?0:scripted_input.rbegin()->first))current_controls.apply(video);
   if(!scripted_input.empty()&&f<=scripted_input.rbegin()->first)video.ciaa_pins=scripted_pins;
   if(fire_frame&&f>=fire_frame&&f<fire_frame+3)video.ciaa_pins&=~64u;
   else if(fire_frame&&f==fire_frame+3)video.ciaa_pins|=64;
   record_input(history,video);
  };apply_input(initial_frame);
  HINSTANCE instance=GetModuleHandleW(nullptr);
  if(!headless){WNDCLASSW cls{};cls.lpfnWndProc=procedure;cls.hInstance=instance;cls.lpszClassName=L"GoalOriginalVideo";cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));cls.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&cls);
   window=CreateWindowW(cls.lpszClassName,L"Goal! - Windows (Gamepad)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,672,570,nullptr,nullptr,instance,nullptr);gamepads=std::make_unique<WindowsGamepads>(window);gamepads->set_deadzone(stick_deadzone);SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(gamepads.get()));ShowWindow(window,SW_SHOW);if(!start_windowed)fullscreen.toggle(window);SetForegroundWindow(window);SetFocus(window);
  }
  uint64_t instructions=0,adapters=0;uint32_t frame=initial_frame;std::unique_ptr<FramePacer> pacing;if(window)pacing=std::make_unique<FramePacer>();int stop=0;
  using Clock=std::chrono::steady_clock;auto field_begin=Clock::now(),last_submit=field_begin;FrameStats performance;
  auto next_config_poll=Clock::now()+std::chrono::milliseconds(250);std::error_code config_time_error;auto config_stamp=fs::last_write_time(display_config,config_time_error);if(config_time_error)config_stamp=fs::file_time_type::min();
  auto ms=[](auto duration){return std::chrono::duration<double,std::milli>(duration).count();};
  auto save_load=[&](bool loading){
      if(loading){
       name_keyboard.clear();last_name_token=0;
       restore_saved_game(cpu,d,host,video,memory,pixels,audio,read_saved_game(load_backup?backup_save_path(save_path()):save_path()));achievements.observer.loaded();GoalLocale::state(memory);
       frame=video.frames;initial_frame=frame;scripted_input.clear();fire_frame=0;history.clear();apply_input(frame);
       for(unsigned p=0;p<320*256;p++)display[p]=(uint32_t(pixels[p*3])<<16)|(uint32_t(pixels[p*3+1])<<8)|pixels[p*3+2];
       InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);
      }else{
       if(name_keyboard.busy()||HumanNames::active(cpu,memory))throw std::runtime_error("Bitte zuerst die Namenseingabe abschliessen.");
       if(!scripted_input.empty()&&frame<=scripted_input.rbegin()->first)throw std::runtime_error("Bitte das Ende des automatischen Starts abwarten.");
       write_saved_game(save_path(),saved_game_bytes(cpu,d,host,video,memory,pixels,audio));
      }
  };
  uint64_t step_limit=(uint64_t(max_frames)+1)*40000;
  for(uint64_t steps=0;(!headless||steps<step_limit)&&!closed;steps++){
   if(launcher.explicit_data&&window&&Clock::now()>=next_config_poll){next_config_poll=Clock::now()+std::chrono::milliseconds(250);std::error_code ec;auto changed=fs::last_write_time(display_config,ec);if(!ec&&changed!=config_stamp){config_stamp=changed;auto path=display_config.wstring();aspect=GoalDisplayConfig::integer(L"Anzeige",L"Format",aspect,0,5,path);hd_graphics=GoalDisplayConfig::integer(L"Anzeige",L"HD",hd_graphics?1:0,0,1,path)!=0;filter=GoalDisplayConfig::integer(L"Anzeige",L"Filter",filter,0,2,path);active_slot=GoalDisplayConfig::integer(L"Anzeige",L"Slot",active_slot,0,4,path);volume=GoalDisplayConfig::integer(L"Anzeige",L"Volume",volume,0,100,path);stick_deadzone=GoalDisplayConfig::integer(L"Anzeige",L"Deadzone",stick_deadzone,15,40,path);readable_hud=GoalDisplayConfig::integer(L"Anzeige",L"HUD",readable_hud?1:0,0,1,path)!=0;speaker.set_volume(volume);if(gamepads)gamepads->set_deadzone(stick_deadzone);InvalidateRect(window,nullptr,FALSE);if(launcher_log){launcher_log<<"Launcher settings reloaded from "<<display_config.string()<<" (aspect="<<aspect<<", hd="<<hd_graphics<<", filter="<<filter<<", hud="<<readable_hud<<", volume="<<volume<<", deadzone="<<stick_deadzone<<", slot="<<active_slot<<")\n";launcher_log.flush();}}}
   if(achievements.tracking())achievements.observer.before(cpu,memory);
   uint32_t before=cpu.pc;int status=step_audio(&cpu,memory.data(),uint32_t(memory.size()),&d,&host,&video,mix?&audio:nullptr);
   if(status){std::cout<<"STOP status="<<status<<" PC=0x"<<std::hex<<cpu.pc<<" I/O=0x"<<d.blocked_address<<std::dec<<" error="<<last_error()<<"\n";stop=status;break;}
   if(before==0x238ba||before==0x2631c)adapters++;else instructions++;
   if(video.frames!=frame){frame=video.frames;if(achievements.tracking())achievements.observer.frame(memory);
    auto ready=Clock::now();double compute_ms=ms(ready-field_begin);
    speaker.set_volume(volume);if(mix){if(wav.is_open()){wav.write(reinterpret_cast<const char*>(audio.pcm.data()),audio.pcm.size()*2);wav_bytes+=uint32_t(audio.pcm.size()*2);}if(sound&&!speaker.write(audio.pcm)){sound=false;mix=wav.is_open();if(window)SetWindowTextW(window,L"Goal! - Audioausgabe nicht verfuegbar");}audio.pcm.clear();}
    double audio_ms=ms(Clock::now()-ready);
    for(unsigned p=0;p<320*256;p++)display[p]=(uint32_t(pixels[p*3])<<16)|(uint32_t(pixels[p*3+1])<<8)|pixels[p*3+2];
    if(window)InvalidateRect(window,nullptr,FALSE);
    if(!output.empty()&&capture_every&&frame%capture_every==0){std::wostringstream name;name<<L"native-frame-"<<std::setfill(L'0')<<std::setw(4)<<frame<<L".bmp";bmp(output/name.str(),pixels.data());}
    if(frame%100==0)std::cout<<"Frame "<<frame<<", instructions "<<instructions<<", PC 0x"<<std::hex<<cpu.pc<<std::dec<<"\n";
    if(window){MSG message;while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageW(&message);}auto submitted=Clock::now();performance.add(compute_ms,audio_ms,ms(submitted-last_submit));last_submit=submitted;pacing->wait(frame-initial_frame);}
    auto input_begin=Clock::now();if(window)current_controls=poll_controls(window,gamepads.get());apply_input(frame);if(window&&desktop_manual_input(frame,!scripted_input.empty(),scripted_input.empty()?0:scripted_input.rbegin()->first))achievements.observer.input(current_controls.left||current_controls.right||current_controls.up||current_controls.down||current_controls.fire);performance.add_input(ms(Clock::now()-input_begin));
    if(name_release_gate&&controls_neutral(current_controls))name_release_gate=false;
    auto name_token=HumanNames::active(cpu,memory);
    if(!name_token)last_name_token=0;
    if(window&&name_token&&name_token!=last_name_token&&!name_keyboard.busy()){
     last_name_token=name_token;current_controls={};current_controls.apply(video);
     if(sound&&!speaker.reset_stream()){sound=false;mix=wav.is_open();}
     std::string replacement;bool accepted=WindowsNames::show(window,HumanNames::text(memory,name_token),replacement);
     if(!closed)name_keyboard.replace(cpu,memory,name_token,replacement,!accepted);
     focus_pause_requested=false;suppress_enter=true;name_release_gate=true;
     pacing=std::make_unique<FramePacer>();initial_frame=frame;last_submit=Clock::now();performance=FrameStats{};
    }
    if(name_token||name_keyboard.busy()||name_release_gate){current_controls={};current_controls.apply(video);}
    name_keyboard.deliver(d,memory);
    if(window&&(focus_pause_requested||(current_controls.menu&&!pause_latched))){
     bool focus_pause=focus_pause_requested;focus_pause_requested=false;
     if(sound&&!speaker.reset_stream()){sound=false;mix=wav.is_open();}
     pause_game(window,gamepads.get(),save_load,focus_pause);
     current_controls={};apply_input(frame);pause_latched=true;
     pacing=std::make_unique<FramePacer>();initial_frame=frame;last_submit=Clock::now();performance=FrameStats{};
    }else if(!current_controls.menu)pause_latched=false;
    if(window&&(aspect_requested||graphics_requested)){if(aspect_requested){aspect_requested=false;aspect=(aspect+1)%6;}if(graphics_requested){graphics_requested=false;hd_graphics=!hd_graphics;}save_display_config();InvalidateRect(window,nullptr,FALSE);}
    if(window&&fullscreen_requested){
     fullscreen_requested=false;
     if(!fullscreen.toggle(window))MessageBoxW(window,L"Bildschirmmodus konnte nicht gewechselt werden.",L"Goal!",MB_OK|MB_ICONINFORMATION);
     InvalidateRect(window,nullptr,FALSE);
     if(sound&&!speaker.reset_stream()){sound=false;mix=wav.is_open();}
     pacing=std::make_unique<FramePacer>();initial_frame=frame;last_submit=Clock::now();performance=FrameStats{};
    }
    if(window&&(save_requested||load_requested)){
     bool loading=load_requested;save_requested=load_requested=false;
     try{save_load(loading);
      MessageBoxW(window,loading?L"Spielstand geladen.":L"Spielstand gespeichert. F9 setzt ihn fort.",L"Goal! - Spielstand",MB_OK|MB_ICONINFORMATION);
     }catch(const std::exception& e){MessageBoxA(window,e.what(),"Goal! - Spielstand",MB_OK|MB_ICONINFORMATION);}
     if(sound&&!speaker.reset_stream()){sound=false;mix=wav.is_open();}
     pacing=std::make_unique<FramePacer>();initial_frame=frame;last_submit=Clock::now();performance=FrameStats{};
    }
    if(window&&report_requested){
     report_requested=false;fs::path report=user_root/L"Fehlerbericht";bool saved=write_failure_report(report,cpu,d,host,video,memory,pixels,history,0,"1.0.9");
     if(!saved&&!launcher.explicit_data){report=fs::temp_directory_path()/L"Goal-Fehlerbericht";saved=write_failure_report(report,cpu,d,host,video,memory,pixels,history,0,"1.0.9");}
     if(saved)speaker.write_metrics(report/L"audio.json");
     if(saved){performance.write(report/L"timing.json");if(gamepads)gamepads->write_metrics(report/L"input.json");}
     std::wstring message=saved?L"Zustandsbericht gespeichert:\n"+report.wstring():L"Der Bericht konnte nicht gespeichert werden.";
     MessageBoxW(window,message.c_str(),L"Goal! - Fehlerbericht",MB_OK|MB_ICONINFORMATION);
     last_submit=Clock::now();
    }
    field_begin=Clock::now();
    if(max_frames&&frame-initial_frame>=max_frames)break;
   }
  }
  if(headless&&!stop&&video.frames-initial_frame<max_frames){stop=-4;std::cerr<<"Headless instruction budget exhausted before requested frame\n";}
  if(wav.is_open()){
   wav.seekp(0);auto u16=[&](uint16_t n){char b[]={char(n),char(n>>8)};wav.write(b,2);};auto u32=[&](uint32_t n){char b[]={char(n),char(n>>8),char(n>>16),char(n>>24)};wav.write(b,4);};
   wav.write("RIFF",4);u32(36+wav_bytes);wav.write("WAVEfmt ",8);u32(16);u16(1);u16(2);u32(44100);u32(176400);u16(4);u16(16);wav.write("data",4);u32(wav_bytes);wav.close();
  }
  if(!output.empty()){bmp(output/L"last-frame.bmp",pixels.data());fs::create_directories(output);std::ofstream f(output/L"run.json");f<<"{\"frames\":"<<video.frames<<",\"instructions\":"<<instructions<<",\"adapters\":"<<adapters<<",\"pc\":"<<cpu.pc<<",\"status\":"<<stop<<",\"copper_moves\":"<<video.moves<<",\"blits\":"<<video.blits<<",\"interrupts\":"<<video.interrupts<<"}";}
  if(!output.empty()&&(!input_script.empty()||quick_start||resume_saved)){
   std::ofstream ram(output/L"ram.bin",std::ios::binary);ram.write(reinterpret_cast<const char*>(memory.data()),memory.size());
   std::ofstream state(output/L"input-state.json");state<<"{\"x\":"<<((memory[0x2cce4]<<8)|memory[0x2cce5])<<",\"y\":"<<((memory[0x2cce8]<<8)|memory[0x2cce9])<<",\"mouse_flags\":"<<((memory[0x2cce2]<<8)|memory[0x2cce3])<<"}";
   std::ofstream regs(output/L"video-registers.json");regs<<"{\"dma\":"<<d.dma<<",\"regs\":[";for(unsigned k=0;k<256;k++){if(k)regs<<',';regs<<video.regs[k];}regs<<"]}";
   std::ofstream cpu_state(output/L"cpu-state.json");cpu_state<<"{\"pc\":"<<cpu.pc<<",\"sr\":"<<cpu.sr<<",\"d\":[";
   for(unsigned k=0;k<8;k++){if(k)cpu_state<<',';cpu_state<<cpu.d[k];}cpu_state<<"],\"a\":[";
   for(unsigned k=0;k<8;k++){if(k)cpu_state<<',';cpu_state<<cpu.a[k];}cpu_state<<"]}";
   // Diagnostic endpoint for reference replay. No host pointers are retained.
   uint32_t header[]={0x474f414c,1,uint32_t(sizeof(CPU)),uint32_t(sizeof(Devices)),uint32_t(sizeof(Video)),host.current_disk};
   Video saved_video=video;saved_video.pixels=nullptr;
   std::ofstream checkpoint(output/L"checkpoint.bin",std::ios::binary);
   checkpoint.write(reinterpret_cast<const char*>(header),sizeof(header));checkpoint.write(reinterpret_cast<const char*>(&cpu),sizeof(cpu));
   checkpoint.write(reinterpret_cast<const char*>(&d),sizeof(d));checkpoint.write(reinterpret_cast<const char*>(&saved_video),sizeof(saved_video));
   std::ofstream rgb(output/L"pixels.rgb",std::ios::binary);rgb.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
  }
  std::cout<<"Frames="<<video.frames<<" Original instructions="<<instructions<<" adapters="<<adapters<<"\n";
  if(window&&stop){
   fs::path report=user_root/L"Fehlerbericht";bool saved=write_failure_report(report,cpu,d,host,video,memory,pixels,history,stop,"1.0.9");
   if(!saved&&!launcher.explicit_data){report=fs::temp_directory_path()/L"Goal-Fehlerbericht";saved=write_failure_report(report,cpu,d,host,video,memory,pixels,history,stop,"1.0.9");}
   if(saved)speaker.write_metrics(report/L"audio.json");
   if(saved){performance.write(report/L"timing.json");if(gamepads)gamepads->write_metrics(report/L"input.json");}
   auto detail=halt_description(stop,cpu.pc);std::wstring code(detail.begin(),detail.end());
   SetWindowTextW(window,(L"Goal! - Spiel angehalten: "+code).c_str());
   std::wstring message=L"Spiel angehalten: "+code+L"\n\n"+(saved?L"Der Fehlerbericht mit Spieleingaben wurde gespeichert:\n"+report.wstring():L"Der Fehlerbericht konnte nicht gespeichert werden.");
   MessageBoxW(window,message.c_str(),L"Goal! - Fehlerbericht",MB_OK|MB_ICONINFORMATION);
  }
  if(window&&!closed){MSG message;while(GetMessageW(&message,nullptr,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}}
  if(launcher_log){launcher_log<<"Session ended: status="<<stop<<" frame="<<video.frames<<"\n";launcher_log.flush();}
  return stop?1:0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";bool headless=false;for(int i=1;i<argc;i++)if(std::wstring(argv[i])==L"--headless"||std::wstring(argv[i])==L"--prepare")headless=true;if(!headless)MessageBoxA(nullptr,e.what(),"Goal! - Start nicht moeglich",MB_OK|MB_ICONINFORMATION);return 1;}
}
