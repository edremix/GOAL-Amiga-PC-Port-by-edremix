#pragma once
#include "native_state.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Versioned scalar format for this original (SPS 1817) and functional hardware.
// Includes mixer phase/channels, not already submitted host audio buffers.
inline uint64_t save_checksum(const uint8_t* p,size_t n){uint64_t h=14695981039346656037ull;for(size_t i=0;i<n;i++){h^=p[i];h*=1099511628211ull;}return h;}
inline std::vector<uint8_t> saved_game_bytes(const CPU& c,const Devices& d,const Host& host,const Video& v,
 const std::vector<uint8_t>& memory,const std::vector<uint8_t>& pixels,const PaulaAudio& audio){
 auto state=original_state_bytes(c,d,host,v,memory,pixels);
 std::vector<uint8_t> out{'G','O','A','L','S','A','V','1'};
 auto u32=[&](uint32_t n){for(unsigned i=0;i<4;i++)out.push_back(uint8_t(n>>(8*i)));};
 auto u64=[&](uint64_t n){u32(uint32_t(n));u32(uint32_t(n>>32));};
 u32(1817);u32(uint32_t(state.size()));out.insert(out.end(),state.begin(),state.end());
 u32(audio.sample_rate);u64(audio.phase);
 for(const auto& ch:audio.channels){u32(ch.dma);u32(ch.active);u32(ch.manual);u32(ch.low);u32(ch.pointer);u32(ch.words);u32(ch.word);u32(uint32_t(ch.countdown));u32(uint16_t(ch.sample));}
 u64(save_checksum(out.data(),out.size()));return out;
}
inline void restore_saved_game(CPU& c,Devices& d,Host& host,Video& v,std::vector<uint8_t>& memory,
 std::vector<uint8_t>& pixels,PaulaAudio& audio,const std::vector<uint8_t>& file){
 if(file.size()<32||file.size()>18*1024*1024||std::memcmp(file.data(),"GOALSAV1",8))throw std::runtime_error("Spielstandformat nicht unterstuetzt.");
 size_t at=8;auto u32=[&](){if(at+4>file.size())throw std::runtime_error("Spielstand unvollstaendig.");uint32_t n=0;for(unsigned i=0;i<4;i++)n|=uint32_t(file[at++])<<(i*8);return n;};
 auto u64=[&](){uint64_t low=u32();return low|(uint64_t(u32())<<32);};
 at=file.size()-8;uint64_t checksum=u64();if(save_checksum(file.data(),file.size()-8)!=checksum)throw std::runtime_error("Spielstand beschaedigt.");at=8;
 if(u32()!=1817)throw std::runtime_error("Andere Originalversion im Spielstand.");
 uint32_t length=u32();if(length!=17024340||at+length>file.size()-8)throw std::runtime_error("Spielstandgroesse ungueltig.");
 std::vector<uint8_t> state(file.begin()+at,file.begin()+at+length);at+=length;
 uint32_t rate=u32();if(rate!=44100)throw std::runtime_error("Audioformat im Spielstand ungueltig.");
 PaulaAudio restored(rate);restored.phase=u64();if(restored.phase>=PaulaAudio::clock_rate)throw std::runtime_error("Audiophase ungueltig.");
 auto boolean=[&](){uint32_t n=u32();if(n>1)throw std::runtime_error("Audiokanal ungueltig.");return n!=0;};
 for(auto& ch:restored.channels){ch.dma=boolean();ch.active=boolean();ch.manual=boolean();ch.low=boolean();ch.pointer=u32();ch.words=u32();ch.word=uint16_t(u32());ch.countdown=int32_t(u32());ch.sample=int16_t(u32());
  if(ch.pointer>0xffffff||ch.words>65536||ch.countdown<0||ch.countdown>65536||ch.sample<-128||ch.sample>127)throw std::runtime_error("Audiokanalwerte ungueltig.");}
 if(at!=file.size()-8)throw std::runtime_error("Spielstandversion ungueltig.");
 restore_original_state(c,d,host,v,memory,pixels,state);audio=std::move(restored);
}
inline void write_saved_game(const std::filesystem::path& path,const std::vector<uint8_t>& bytes){
 auto temp=path;temp+=L".tmp";
 {std::ofstream f(temp,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());f.flush();f.close();if(!f)throw std::runtime_error("Spielstand konnte nicht geschrieben werden.");}
 // Preserve the previous slot before atomically replacing it. A failed backup
 // leaves the current save untouched; each slot has its own independent backup.
 if(std::filesystem::exists(path)){
  auto backup=path;backup+=L".bak";auto backup_temp=backup;backup_temp+=L".tmp";
  std::error_code error;std::filesystem::copy_file(path,backup_temp,std::filesystem::copy_options::overwrite_existing,error);
  if(error)throw std::runtime_error("Sicherung konnte nicht erstellt werden; bisheriger Spielstand bleibt erhalten.");
#ifdef _WIN32
  if(!MoveFileExW(backup_temp.c_str(),backup.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Sicherung konnte nicht ersetzt werden.");
#else
  if(std::rename(backup_temp.c_str(),backup.c_str())!=0)throw std::runtime_error("Sicherung konnte nicht ersetzt werden.");
#endif
 }
#ifdef _WIN32
 if(!MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))throw std::runtime_error("Spielstand konnte nicht ersetzt werden.");
#else
 if(std::rename(temp.c_str(),path.c_str())!=0)throw std::runtime_error("Spielstand konnte nicht ersetzt werden.");
#endif
}
inline std::vector<uint8_t> read_saved_game(const std::filesystem::path& path){
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Kein gespeichertes Spiel vorhanden.");
 auto length=f.tellg();if(length<0||length>18*1024*1024)throw std::runtime_error("Spielstandgroesse ungueltig.");
 std::vector<uint8_t> bytes(size_t(length),0);f.seekg(0);f.read(reinterpret_cast<char*>(bytes.data()),bytes.size());if(!f)throw std::runtime_error("Spielstand unvollstaendig.");return bytes;
}
inline void import_saved_game(const std::filesystem::path& source,const std::filesystem::path& destination){
 auto bytes=read_saved_game(source);CPU cpu{};Devices devices{};Host host{};Video video{};
 std::vector<uint8_t> memory,pixels;PaulaAudio audio;
 restore_saved_game(cpu,devices,host,video,memory,pixels,audio,bytes);
 write_saved_game(destination,bytes);
}
