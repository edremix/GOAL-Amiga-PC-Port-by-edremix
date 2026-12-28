#pragma once
#include "runtime.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
struct InputEvent {uint32_t frame,joy0,joy1,pins;};
inline void record_input(std::vector<InputEvent>& history,const Video& v){
 if(history.empty()||history.back().joy0!=v.joy0||history.back().joy1!=v.joy1||history.back().pins!=v.ciaa_pins)
  history.push_back({v.frames,v.joy0,v.joy1,v.ciaa_pins});
}
inline std::string halt_description(int status,uint32_t pc){
 std::ostringstream s;s<<"E"<<status<<" bei 0x"<<std::hex<<std::uppercase<<pc;return s.str();
}
inline bool write_failure_report(const std::filesystem::path& folder,const CPU& c,const Devices& d,const Host& host,const Video& v,
 const std::vector<uint8_t>& memory,const std::vector<uint8_t>& pixels,const std::vector<InputEvent>& history,int status,const char* release="0.7"){
 try{
  std::filesystem::create_directories(folder);
  auto binary=[&](const char* name,const void* data,size_t bytes){std::ofstream f(folder/name,std::ios::binary);f.write(static_cast<const char*>(data),std::streamsize(bytes));if(!f)throw std::runtime_error("cannot write diagnostic");};
  binary("ram.bin",memory.data(),memory.size());binary("pixels.rgb",pixels.data(),pixels.size());
  uint32_t h[]={0x474f414c,1,uint32_t(sizeof(CPU)),uint32_t(sizeof(Devices)),uint32_t(sizeof(Video)),host.current_disk};Video saved=v;saved.pixels=nullptr;
  std::ofstream cp(folder/"checkpoint.bin",std::ios::binary);cp.write(reinterpret_cast<char*>(h),sizeof(h));cp.write(reinterpret_cast<const char*>(&c),sizeof(c));cp.write(reinterpret_cast<const char*>(&d),sizeof(d));cp.write(reinterpret_cast<char*>(&saved),sizeof(saved));if(!cp)return false;
  std::ofstream cpu(folder/"cpu-state.json");cpu<<"{\"pc\":"<<c.pc<<",\"sr\":"<<c.sr<<",\"d\":[";for(unsigned i=0;i<8;i++){if(i)cpu<<',';cpu<<c.d[i];}cpu<<"],\"a\":[";for(unsigned i=0;i<8;i++){if(i)cpu<<',';cpu<<c.a[i];}cpu<<"]}";
  std::ofstream video(folder/"video-registers.json");video<<"{\"dma\":"<<d.dma<<",\"regs\":[";for(unsigned i=0;i<256;i++){if(i)video<<',';video<<v.regs[i];}video<<"]}";
  std::ofstream inputs(folder/"input.txt");for(auto& e:history)inputs<<e.frame<<' '<<e.joy0<<' '<<e.joy1<<' '<<e.pins<<'\n';
  std::ofstream run(folder/"run.json");run<<"{\"release\":\""<<release<<"\",\"frames\":"<<v.frames<<",\"initial_frame\":"<<(history.empty()?v.frames:history.front().frame)<<",\"pc\":"<<c.pc<<",\"status\":"<<status<<",\"blocked_address\":"<<d.blocked_address<<",\"blocked_size\":"<<d.blocked_size<<",\"code_bytes\":\"";
  for(unsigned i=0;i<16&&uint64_t(c.pc)+i<memory.size();i++)run<<std::hex<<std::setfill('0')<<std::setw(2)<<unsigned(memory[c.pc+i]);run<<"\"}";
  return cpu.good()&&video.good()&&inputs.good()&&run.good();
 }catch(const std::exception&){return false;}
}
