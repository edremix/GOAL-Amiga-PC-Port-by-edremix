#pragma once
#include <windows.h>
#include <cstdint>
class FramePacer {
 HANDLE timer=nullptr;int64_t frequency=0,start=0;
 static int64_t now(){LARGE_INTEGER n{};QueryPerformanceCounter(&n);return n.QuadPart;}
public:
 FramePacer(){LARGE_INTEGER f{};QueryPerformanceFrequency(&f);frequency=f.QuadPart;start=now();
  timer=CreateWaitableTimerExW(nullptr,nullptr,0x2,TIMER_MODIFY_STATE|SYNCHRONIZE);
  if(!timer)timer=CreateWaitableTimerExW(nullptr,nullptr,0,TIMER_MODIFY_STATE|SYNCHRONIZE);
 }
 ~FramePacer(){if(timer)CloseHandle(timer);}
 FramePacer(const FramePacer&)=delete;FramePacer& operator=(const FramePacer&)=delete;
 void wait(uint64_t field){
  int64_t target=start+int64_t(field)*frequency/50,current=now();
  if(current-target>frequency/10){start=current-int64_t(field)*frequency/50;return;}
  while(current<target){
   int64_t remaining=target-current;LARGE_INTEGER due{};due.QuadPart=-((remaining*10000000+frequency-1)/frequency);
   if(!timer||!SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE))Sleep(DWORD((remaining*1000+frequency-1)/frequency));
   else WaitForSingleObject(timer,INFINITE);
   current=now();
  }
 }
};
