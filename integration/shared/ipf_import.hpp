#pragma once
#include "sha256.hpp"
#include "import_expected.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <cstring>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif
namespace GoalImport {
namespace fs=std::filesystem;
inline std::vector<uint8_t> read(const fs::path& p,size_t maximum=8*1024*1024){std::ifstream f(p,std::ios::binary|std::ios::ate);if(!f)throw std::runtime_error("Cannot open selected image or edition patch.");auto n=f.tellg();if(n<0||uint64_t(n)>maximum)throw std::runtime_error("File is too large.");std::vector<uint8_t> b(size_t(n),0);f.seekg(0);f.read(reinterpret_cast<char*>(b.data()),b.size());if(!f)throw std::runtime_error("Incomplete file read.");return b;}
#pragma pack(push,1)
struct ImageInfo {uint32_t type,release,revision,mincylinder,maxcylinder,minhead,maxhead,date[7],platform[4];};
struct TrackInfo {uint32_t type,cylinder,head,sectorcnt,sectorsize;uint8_t* trackbuf;uint32_t tracklen,timelen;uint32_t* timebuf;int32_t overlap;};
#pragma pack(pop)
class Caps {
#ifdef _WIN32
 HMODULE library=nullptr;
#else
 void* library=nullptr;
#endif
 template<class T>T get(const char* name){
#ifdef _WIN32
 auto p=GetProcAddress(library,name);
#else
 auto p=dlsym(library,name);
#endif
 if(!p)throw std::runtime_error("IPF decoder API is unavailable.");return reinterpret_cast<T>(p);}
public:
 int32_t (*init)(),(*exit)(),(*add)(),(*remove)(int32_t),(*unlockImage)(int32_t);
 int32_t (*lockImage)(int32_t,uint8_t*,uint32_t,uint32_t);
 int32_t (*info)(ImageInfo*,int32_t),(*lockTrack)(void*,int32_t,uint32_t,uint32_t,uint32_t),(*unlockTrack)(int32_t,uint32_t,uint32_t);
 explicit Caps(const fs::path& path){
#ifdef _WIN32
 library=LoadLibraryExW(fs::absolute(path).c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
 library=dlopen(path.c_str(),RTLD_NOW|RTLD_LOCAL);
#endif
 if(!library)throw std::runtime_error("Cannot load the bundled IPF decoder.");
 init=get<decltype(init)>("CAPSInit");exit=get<decltype(exit)>("CAPSExit");add=get<decltype(add)>("CAPSAddImage");remove=get<decltype(remove)>("CAPSRemImage");lockImage=get<decltype(lockImage)>("CAPSLockImageMemory");unlockImage=get<decltype(unlockImage)>("CAPSUnlockImage");info=get<decltype(info)>("CAPSGetImageInfo");lockTrack=get<decltype(lockTrack)>("CAPSLockTrack");unlockTrack=get<decltype(unlockTrack)>("CAPSUnlockTrack");if(init())throw std::runtime_error("IPF decoder initialization failed.");
 }
 ~Caps(){if(library){exit();
#ifdef _WIN32
 FreeLibrary(library);
#else
 dlclose(library);
#endif
 }}
 Caps(const Caps&)=delete;Caps& operator=(const Caps&)=delete;
};
inline uint32_t be(const uint8_t* p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|p[3];}
inline uint32_t decoded(const uint8_t* p,size_t half){return ((be(p)&0x55555555)<<1)|(be(p+half)&0x55555555);}
inline uint32_t checksum(const uint8_t* p,size_t bytes){uint32_t value=0;for(size_t i=0;i<bytes;i+=4)value^=be(p+i);return value&0x55555555;}
struct Disk {std::vector<uint8_t> bytes=std::vector<uint8_t>(901120,0),valid=std::vector<uint8_t>(1760,0);};
inline Disk decode(Caps& api,std::vector<uint8_t>& image){
 int32_t id=api.add();if(id<0)throw std::runtime_error("IPF decoder could not allocate an image.");
 struct Guard{Caps& a;int32_t id;~Guard(){a.unlockImage(id);a.remove(id);}}guard{api,id};
 if(api.lockImage(id,image.data(),uint32_t(image.size()),0))throw std::runtime_error("The selected file is not a readable IPF image.");ImageInfo info{};if(api.info(&info,id)||info.release!=1817)throw std::runtime_error("Only Goal! v1.1 SPS 1817 is supported.");
 Disk disk;
 for(uint32_t track=0;track<160;track++){
  TrackInfo ti{};ti.type=1;if(api.lockTrack(&ti,id,track/2,track%2,512|2))continue;
  struct TrackGuard{Caps& a;int32_t id;uint32_t t;~TrackGuard(){a.unlockTrack(id,t/2,t%2);}}tg{api,id,track};
  if(!ti.tracklen)continue;if(!ti.trackbuf||ti.tracklen>1024*1024)throw std::runtime_error("Invalid IPF track buffer.");if(ti.tracklen<1100)continue;
  std::vector<uint8_t> circular(ti.trackbuf,ti.trackbuf+ti.tracklen);circular.insert(circular.end(),ti.trackbuf,ti.trackbuf+1100);
  for(unsigned shift=0;shift<8;shift++){
   auto stream=circular;if(shift){stream.resize(circular.size()-1);for(size_t i=0;i<stream.size();i++)stream[i]=uint8_t((uint32_t(circular[i])<<shift)|(circular[i+1]>>(8-shift)));}
   for(size_t i=0;i<ti.tracklen&&i+1084<=stream.size();i++){
    if(be(stream.data()+i)!=0x44894489)continue;auto p=stream.data()+i+4;uint32_t header=decoded(p,4);unsigned sector=(header>>8)&255;
    if((header>>24)!=255||((header>>16)&255)!=track||sector>=11)continue;
    if(checksum(p,40)!=decoded(p+40,4)||checksum(p+56,1024)!=decoded(p+48,4))continue;
    std::array<uint8_t,512> payload{};for(unsigned n=0;n<128;n++){auto word=decoded(p+56+n*4,512);for(unsigned b=0;b<4;b++)payload[n*4+b]=uint8_t(word>>(24-b*8));}
    size_t s=track*11+sector,at=s*512;if(disk.valid[s]&&!std::equal(payload.begin(),payload.end(),disk.bytes.begin()+at))throw std::runtime_error("Conflicting valid IPF sectors.");std::copy(payload.begin(),payload.end(),disk.bytes.begin()+at);disk.valid[s]=1;
   }
  }
 }return disk;
}
inline void patchEdition(const std::vector<uint8_t>& patch,std::vector<uint8_t>& master,std::vector<uint8_t>& disk){
 if(patch.size()<8||std::memcmp(patch.data(),"GOALPAT1",8))throw std::runtime_error("Invalid edition patch.");size_t at=8;auto word=[&](){if(at+4>patch.size())throw std::runtime_error("Truncated edition patch.");uint32_t v=0;for(unsigned i=0;i<4;i++)v|=uint32_t(patch[at++])<<(i*8);return v;};
 for(auto dest:{&master,&disk}){auto size=word(),count=word();if(size!=dest->size()||count>200000)throw std::runtime_error("Invalid edition geometry.");uint32_t end=0;for(uint32_t i=0;i<count;i++){auto offset=word(),length=word();if(offset<end||offset>size||length>size-offset||at+length>patch.size())throw std::runtime_error("Invalid edition patch range.");std::copy(patch.begin()+at,patch.begin()+at+length,dest->begin()+offset);at+=length;end=offset+length;}}
 if(at!=patch.size())throw std::runtime_error("Unexpected edition patch data.");
}
using Files=std::vector<std::pair<std::string,std::vector<uint8_t>>>;
// Private source-generation import. It validates the original image identities and
// decodes them locally, but does not apply the release edition patch or write data
// into the normal game installation. The public import path below stays strict.
inline Files prepare_original(std::vector<uint8_t> a,std::vector<uint8_t> b,const fs::path& decoder){
 auto ha=GoalHash::sha256(a),hb=GoalHash::sha256(b);if(ha==GoalImportExpected::ipf[1]&&hb==GoalImportExpected::ipf[0]){a.swap(b);std::swap(ha,hb);}
 if(ha!=GoalImportExpected::ipf[0]||hb!=GoalImportExpected::ipf[1])throw std::runtime_error("Image verification failed. Select both unmodified Goal! v1.1 (1993), SPS 1817 IPF disks. Other versions are not supported.");
 Caps api(decoder);auto d1=decode(api,a),d2=decode(api,b);std::vector<uint8_t> master(d1.bytes.begin()+6*512,d1.bytes.begin()+6*512+161654);
 return {{"original/disk1/master.dex",std::move(master)},{"original/sector-images/disk1.adf",std::move(d1.bytes)},{"original/sector-images/disk2.partial.bin",std::move(d2.bytes)},{"original/sector-images/disk1.valid",std::move(d1.valid)},{"original/sector-images/disk2.valid",std::move(d2.valid)}};
}
inline Files prepare(std::vector<uint8_t> a,std::vector<uint8_t> b,const std::vector<uint8_t>& patch,const fs::path& decoder){
 auto ha=GoalHash::sha256(a),hb=GoalHash::sha256(b);if(ha==GoalImportExpected::ipf[1]&&hb==GoalImportExpected::ipf[0]){a.swap(b);std::swap(ha,hb);}
 if(ha!=GoalImportExpected::ipf[0]||hb!=GoalImportExpected::ipf[1])throw std::runtime_error("Image verification failed. Select both unmodified Goal! v1.1 (1993), SPS 1817 IPF disks. Other versions are not supported.");
 Caps api(decoder);auto d1=decode(api,a),d2=decode(api,b);std::vector<uint8_t> master(d1.bytes.begin()+6*512,d1.bytes.begin()+6*512+161654),modernMaster=master,modernDisk=d1.bytes;patchEdition(patch,modernMaster,modernDisk);
 Files files={{"original/disk1/master.dex",std::move(master)},{"original/sector-images/disk1.adf",std::move(d1.bytes)},{"original/sector-images/disk2.partial.bin",std::move(d2.bytes)},{"original/sector-images/disk1.valid",std::move(d1.valid)},{"original/sector-images/disk2.valid",std::move(d2.valid)},{"modern/master.dex",std::move(modernMaster)},{"modern/disk1.adf",std::move(modernDisk)}};
 for(unsigned i=0;i<files.size();i++)if(GoalHash::sha256(files[i].second)!=GoalImportExpected::files[i])throw std::runtime_error("Decoded game data failed verification; no installation was changed.");return files;
}
inline void install(const Files& files,const fs::path& destination){
 if(destination.empty()||destination==destination.root_path())throw std::runtime_error("Invalid game data directory.");
 if(fs::exists(destination)){
  for(auto& entry:files)if(!fs::exists(destination/entry.first)||read(destination/entry.first)!=entry.second)throw std::runtime_error("Destination contains different or incomplete game data. Choose a new installation directory.");return;
 }
 auto pending=destination;pending+=".pending";fs::create_directories(pending);
 for(auto& entry:files){auto path=pending/entry.first;fs::create_directories(path.parent_path());std::ofstream f(path,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(entry.second.data()),entry.second.size());f.flush();f.close();if(!f)throw std::runtime_error("Could not write game data. Check available storage.");}
 fs::rename(pending,destination);
}
}
