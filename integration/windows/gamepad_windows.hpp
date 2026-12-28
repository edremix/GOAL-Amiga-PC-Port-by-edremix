#pragma once
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include <windows.h>
#include <Xinput.h>
#include <dinput.h>
#include <dbt.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>
#include "gamepad_input.hpp"

// XInput first, with DirectInput for other Windows HID game controllers.
// Neither backend synthesizes keys or changes settings on the controller.
class WindowsGamepads {
 using GetState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
 struct Axis {LONG minimum=0,maximum=0;bool available=false;};
 struct Device {GUID guid{};IDirectInputDevice8W* handle=nullptr;Axis x,y;bool seen=false,has_pov=false,offline=false;};
 HMODULE xinput=nullptr;GetState get_state=nullptr;IDirectInput8W* direct=nullptr;
 HWND window=nullptr;std::vector<Device> devices;HDEVNOTIFY notification=nullptr;
 int32_t deadzone=7849;
 bool rescan=false,online[4]{};uint64_t scans=0,queries=0;double scan_max_ms=0;
 bool title_known=false,last_connected=false;
 static Axis range(IDirectInputDevice8W* handle,DWORD offset){
  DIPROPRANGE property{};property.diph.dwSize=sizeof(property);property.diph.dwHeaderSize=sizeof(property.diph);
  property.diph.dwObj=offset;property.diph.dwHow=DIPH_BYOFFSET;
  Axis a;if(SUCCEEDED(handle->GetProperty(DIPROP_RANGE,&property.diph))&&property.lMax>property.lMin)
   a={property.lMin,property.lMax,true};return a;
 }
 static BOOL CALLBACK enumerate(const DIDEVICEINSTANCEW* instance,void* context){
  auto& self=*static_cast<WindowsGamepads*>(context);
  for(auto& d:self.devices)if(IsEqualGUID(d.guid,instance->guidInstance)){d.seen=true;d.offline=false;return DIENUM_CONTINUE;}
  if(self.devices.size()>=16)return DIENUM_CONTINUE;
  Device d;d.guid=instance->guidInstance;d.seen=true;
  if(FAILED(self.direct->CreateDevice(d.guid,&d.handle,nullptr)))return DIENUM_CONTINUE;
  if(FAILED(d.handle->SetDataFormat(&c_dfDIJoystick2))||
     FAILED(d.handle->SetCooperativeLevel(self.window,DISCL_NONEXCLUSIVE|DISCL_BACKGROUND))){d.handle->Release();return DIENUM_CONTINUE;}
  DIDEVCAPS caps{};caps.dwSize=sizeof(caps);if(SUCCEEDED(d.handle->GetCapabilities(&caps)))d.has_pov=caps.dwPOVs>0;
  d.x=range(d.handle,DIJOFS_X);d.y=range(d.handle,DIJOFS_Y);d.handle->Acquire();self.devices.push_back(d);
  return DIENUM_CONTINUE;
 }
 void refresh(){
  auto begin=std::chrono::steady_clock::now();++scans;
  if(get_state)for(DWORD i=0;i<4;i++){XINPUT_STATE state{};++queries;online[i]=get_state(i,&state)==ERROR_SUCCESS;}
  refresh_direct();
  scan_max_ms=std::max(scan_max_ms,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
 }
 void refresh_direct(){
  if(!direct)return;
  for(auto& d:devices)d.seen=false;
  HRESULT result=direct->EnumDevices(DI8DEVCLASS_GAMECTRL,enumerate,this,DIEDFL_ATTACHEDONLY);
  if(FAILED(result))return;
  for(auto i=devices.begin();i!=devices.end();){
   if(!i->seen){i->handle->Unacquire();i->handle->Release();i=devices.erase(i);}else ++i;
  }
 }
public:
 explicit WindowsGamepads(HWND owner,GetState injected=nullptr):window(owner){
  if(injected)get_state=injected;else{
  for(const wchar_t* name:{L"xinput1_4.dll",L"xinput1_3.dll",L"xinput9_1_0.dll"}){
   xinput=LoadLibraryExW(name,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!xinput)continue;
   get_state=reinterpret_cast<GetState>(GetProcAddress(xinput,"XInputGetState"));
   if(get_state)break;FreeLibrary(xinput);xinput=nullptr;
  }
  DirectInput8Create(GetModuleHandleW(nullptr),DIRECTINPUT_VERSION,IID_IDirectInput8W,reinterpret_cast<void**>(&direct),nullptr);
  }
  if(window){DEV_BROADCAST_DEVICEINTERFACE_W filter{};filter.dbcc_size=sizeof(filter);filter.dbcc_devicetype=DBT_DEVTYP_DEVICEINTERFACE;
   notification=RegisterDeviceNotificationW(window,&filter,DEVICE_NOTIFY_WINDOW_HANDLE|DEVICE_NOTIFY_ALL_INTERFACE_CLASSES);}
  refresh();
 }
 ~WindowsGamepads(){
  if(notification)UnregisterDeviceNotification(notification);
  for(auto& d:devices){d.handle->Unacquire();d.handle->Release();}
  if(direct)direct->Release();if(xinput)FreeLibrary(xinput);
 }
 WindowsGamepads(const WindowsGamepads&)=delete;
 WindowsGamepads& operator=(const WindowsGamepads&)=delete;
 void set_deadzone(unsigned percent){deadzone=int32_t(std::min(50u,percent)*32767/100);}
 void request_rescan(){rescan=true;}
 void write_metrics(const std::filesystem::path& path)const{std::ofstream f(path);f<<"{\"discovery_scans\":"<<scans<<",\"discovery_max_ms\":"<<scan_max_ms<<",\"xinput_queries\":"<<queries<<",\"periodic_discovery\":false}";}
 DesktopControls sample(){
  if(rescan){rescan=false;refresh();}
  bool connected=false;DesktopControls chosen;bool selected=false;
  if(get_state)for(DWORD i=0;i<4;i++)if(online[i]){
   XINPUT_STATE state{};++queries;if(get_state(i,&state)!=ERROR_SUCCESS){online[i]=false;continue;}connected=true;
   GamepadSample s;s.connected=true;s.x=state.Gamepad.sThumbLX;s.y=state.Gamepad.sThumbLY;
   s.dpad=state.Gamepad.wButtons&15;s.fire=(state.Gamepad.wButtons&0xf000)!=0;
   s.intro_fire=(state.Gamepad.wButtons&XINPUT_GAMEPAD_START)!=0;
   s.menu=(state.Gamepad.wButtons&XINPUT_GAMEPAD_BACK)!=0;
   auto input=gamepad_controls(s,deadzone);if(!selected&&gamepad_active(input)){chosen=input;selected=true;}
  }
  for(auto& d:devices){
   if(d.offline)continue;
   HRESULT result=d.handle->Poll();
   if(FAILED(result)){result=d.handle->Acquire();if(FAILED(result)){if(result==DIERR_UNPLUGGED)d.offline=true;continue;}if(FAILED(d.handle->Poll()))continue;}
   DIJOYSTATE2 state{};result=d.handle->GetDeviceState(sizeof(state),&state);if(FAILED(result)){if(result==DIERR_UNPLUGGED)d.offline=true;continue;}connected=true;
   GamepadSample s;s.connected=true;
   if(d.x.available)s.x=gamepad_axis(state.lX,d.x.minimum,d.x.maximum);
   if(d.y.available)s.y=-gamepad_axis(state.lY,d.y.minimum,d.y.maximum);
   if(d.has_pov)s.dpad=gamepad_pov(state.rgdwPOV[0]);
   for(unsigned i=0;i<4;i++)s.fire|=(state.rgbButtons[i]&128)!=0;
   s.intro_fire=(state.rgbButtons[7]&128)!=0;
   s.menu=(state.rgbButtons[6]&128)!=0;
   auto input=gamepad_controls(s,deadzone);if(!selected&&gamepad_active(input)){chosen=input;selected=true;}
  }
  if(!title_known||connected!=last_connected){
   SetWindowTextW(window,connected?L"Goal! - Windows (Gamepad bereit)":L"Goal! - Windows (Tastatur, kein Gamepad)");
   title_known=true;last_connected=connected;
  }
  return chosen;
 }
};
