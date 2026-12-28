#include "data_overrides.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

static std::vector<uint8_t> read(const char* path,size_t expected=0){
 std::ifstream f(path,std::ios::binary);if(!f)throw std::runtime_error(std::string("Cannot open: ")+path);
 std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
 if(f.bad()||(!expected?bytes.empty():bytes.size()!=expected))throw std::runtime_error(std::string("Unexpected file size: ")+path);
 return bytes;
}
static void put32(std::vector<uint8_t>& out,uint32_t value){for(unsigned n=0;n<4;n++)out.push_back(uint8_t(value>>(n*8)));}
static void append_delta(std::vector<uint8_t>& out,const std::vector<uint8_t>& original,const std::vector<uint8_t>& updated){
 if(original.size()!=updated.size())throw std::runtime_error("Image sizes differ.");
 put32(out,uint32_t(original.size()));uint32_t count=0;
 for(size_t p=0;p<original.size();){if(original[p]==updated[p]){++p;continue;}++count;while(p<original.size()&&original[p]!=updated[p])++p;}
 put32(out,count);
 for(size_t p=0;p<original.size();){if(original[p]==updated[p]){++p;continue;}size_t begin=p;while(p<original.size()&&original[p]!=updated[p])++p;put32(out,uint32_t(begin));put32(out,uint32_t(p-begin));out.insert(out.end(),updated.begin()+begin,updated.begin()+p);}
}
int main(int argc,char** argv){
 if(argc!=5){std::cerr<<"Usage: Make-Goal-Edition-Patch.exe original-master.dex original-disk1.adf Datenpaket.csv edition.patch\n";return 2;}
 try{
  auto master=read(argv[1],161654),disk=read(argv[2],901120),pack=read(argv[3]);
  const auto original_master=master,original_disk=disk;GoalData::apply(pack,master,disk);
  std::vector<uint8_t> patch{'G','O','A','L','P','A','T','1'};append_delta(patch,original_master,master);append_delta(patch,original_disk,disk);
  std::ofstream out(argv[4],std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(patch.data()),std::streamsize(patch.size()));if(!out)throw std::runtime_error("Cannot write patch output.");
  std::cout<<"Wrote local edition patch ("<<patch.size()<<" bytes). Keep it outside the repository.\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}
}
