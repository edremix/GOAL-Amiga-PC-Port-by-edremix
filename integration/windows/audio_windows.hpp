#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <fstream>
struct WaveOutApi {
 decltype(&waveOutOpen) open=&waveOutOpen;
 decltype(&waveOutPrepareHeader) prepare=&waveOutPrepareHeader;
 decltype(&waveOutUnprepareHeader) unprepare=&waveOutUnprepareHeader;
 decltype(&waveOutWrite) write=&waveOutWrite;
 decltype(&waveOutPause) pause=&waveOutPause;
 decltype(&waveOutRestart) restart=&waveOutRestart;
 decltype(&waveOutReset) reset=&waveOutReset;
 decltype(&waveOutClose) close=&waveOutClose;
};
class WindowsAudio {
 static constexpr unsigned field_samples=1764,prime_blocks=3;
 struct Block{WAVEHDR header{};std::array<int16_t,field_samples> data{};bool prepared=false,submitted=false;};
 WaveOutApi api;HWAVEOUT device=nullptr;HANDLE event=nullptr;std::array<Block,8> blocks;unsigned cursor=0;bool playing=false;
 uint64_t writes=0,prepares=0,restarts=0,rebufferings=0,waits=0,timeouts=0;unsigned volume=100;
 bool done(const Block& b)const{return (b.header.dwFlags&WHDR_DONE)!=0;}
 unsigned queued()const{unsigned count=0;for(auto& b:blocks)count+=b.submitted&&!done(b);return count;}
 void close(){
  if(device){api.reset(device);for(auto& b:blocks)if(b.prepared){api.unprepare(device,&b.header,sizeof(b.header));b.prepared=false;}api.close(device);device=nullptr;}
  if(event){CloseHandle(event);event=nullptr;}
 }
public:
 void set_volume(unsigned percent){volume=std::min(100u,percent);}
 explicit WindowsAudio(WaveOutApi functions={}):api(functions){}
 WindowsAudio(const WindowsAudio&)=delete;WindowsAudio& operator=(const WindowsAudio&)=delete;
 bool reset_stream(){
  if(!device)return false;
  if(api.reset(device)!=MMSYSERR_NOERROR||api.pause(device)!=MMSYSERR_NOERROR)return false;
  playing=false;cursor=0;for(auto& b:blocks)b.submitted=false;return true;
 }
 bool open(){
  WAVEFORMATEX f{};f.wFormatTag=WAVE_FORMAT_PCM;f.nChannels=2;f.nSamplesPerSec=44100;f.wBitsPerSample=16;f.nBlockAlign=4;f.nAvgBytesPerSec=176400;
  event=CreateEventW(nullptr,FALSE,FALSE,nullptr);if(!event)return false;
  if(api.open(&device,WAVE_MAPPER,&f,reinterpret_cast<DWORD_PTR>(event),0,CALLBACK_EVENT)!=MMSYSERR_NOERROR){close();return false;}
  for(auto& b:blocks){b.header.lpData=reinterpret_cast<LPSTR>(b.data.data());b.header.dwBufferLength=sizeof(b.data);
   if(api.prepare(device,&b.header,sizeof(b.header))!=MMSYSERR_NOERROR){close();return false;}b.prepared=true;prepares++;}
  if(api.pause(device)!=MMSYSERR_NOERROR){close();return false;}return true;
 }
 bool write(const std::vector<int16_t>& pcm){
  if(!device||pcm.empty())return device!=nullptr;if(pcm.size()!=field_samples)return false;
  if(playing&&!queued()){if(api.pause(device)!=MMSYSERR_NOERROR)return false;playing=false;rebufferings++;}
  Block& b=blocks[cursor];
  if(b.submitted&&!done(b)){
   waits++;ULONGLONG limit=GetTickCount64()+100;
   while(!done(b)){ULONGLONG now=GetTickCount64();if(now>=limit){timeouts++;return false;}if(WaitForSingleObject(event,DWORD(limit-now))==WAIT_FAILED)return false;}
  }
  for(unsigned i=0;i<field_samples;i++)b.data[i]=int16_t(int32_t(pcm[i])*int32_t(volume)/100);
  if(api.write(device,&b.header,sizeof(b.header))!=MMSYSERR_NOERROR)return false;
  b.submitted=true;cursor=(cursor+1)%blocks.size();writes++;
  if(!playing&&queued()>=prime_blocks){if(api.restart(device)!=MMSYSERR_NOERROR)return false;playing=true;restarts++;}
  return true;
 }
 void write_metrics(const std::filesystem::path& path)const{
  std::ofstream f(path);f<<"{\"sample_rate\":44100,\"field_ms\":20,\"priming_blocks\":3,\"device_open\":"<<(device?"true":"false")<<",\"prepared_headers\":"<<prepares<<",\"submitted_blocks\":"<<writes<<",\"restarts\":"<<restarts<<",\"empty_queue_rebufferings\":"<<rebufferings<<",\"full_queue_waits\":"<<waits<<",\"wait_timeouts\":"<<timeouts<<",\"queued_blocks\":"<<queued()<<"}";
 }
 ~WindowsAudio(){close();}
};
