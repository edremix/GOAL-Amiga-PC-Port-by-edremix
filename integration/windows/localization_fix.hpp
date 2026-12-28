#pragma once
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>
#include <cstdint>
namespace GoalLocale {
inline uint32_t be32(const std::vector<uint8_t>& m,size_t p){if(p>m.size()||m.size()-p<4)return 0;return uint32_t(m[p])<<24|uint32_t(m[p+1])<<16|uint32_t(m[p+2])<<8|m[p+3];}
inline uint16_t be16(const std::vector<uint8_t>& m,size_t p){if(p>m.size()||m.size()-p<2)return 0;return uint16_t(m[p]<<8|m[p+1]);}
inline void put16(std::vector<uint8_t>& m,size_t p,unsigned v){m.at(p)=uint8_t(v>>8);m.at(p+1)=uint8_t(v);}
inline void put32(std::vector<uint8_t>& m,size_t p,uint32_t v){for(unsigned i=0;i<4;i++)m.at(p+i)=uint8_t(v>>(24-i*8));}
inline bool disk(std::vector<uint8_t>& data){
 if(data.size()!=901120)throw std::runtime_error("Unsupported disk geometry for localization.");
 for(size_t dir=0x400;dir+16<=0xc00;dir+=16){if(!std::equal(data.begin()+dir,data.begin()+dir+9,"text.ger\0"))continue;
  uint32_t packed=be32(data,dir+12);size_t start=size_t(packed>>20)*512,size=packed&0xfffff;if(start>data.size()||size>data.size()-start||size>16384)throw std::runtime_error("Invalid German text entry.");
  std::string source(data.begin()+start,data.begin()+start+size),fixed,section,previous;unsigned duplicates=0;bool changed=false;
  for(size_t at=0;at<source.size();){size_t end=source.find('\n',at);if(end==std::string::npos)end=source.size();std::string line=source.substr(at,end-at);at=end==source.size()?end:end+1;
   if(!line.empty()&&line[0]=='!')section=line;
   if(section=="!InGameMessages"&&line.size()>100&&line==previous){duplicates++;changed=true;continue;}
   previous=line;if(section=="!MatchState"&&line==std::string("Schied. \x03")){line="SCHIRI \x03";changed=true;}
   fixed+=line;if(end<source.size())fixed+='\n';
  }
  if(duplicates>1||fixed.size()>size)throw std::runtime_error("Unexpected German localization layout.");if(!changed)return false;
  std::fill(data.begin()+start,data.begin()+start+size,0);std::copy(fixed.begin(),fixed.end(),data.begin()+start);put32(data,dir+12,(packed&0xfff00000)|uint32_t(fixed.size()));return true;
 }throw std::runtime_error("Original German text file not found.");
}
inline std::string readString(const std::vector<uint8_t>& m,size_t p,size_t limit=1024){std::string s;for(size_t i=0;i<limit&&p+i<m.size();i++){if(!m[p+i])return s;s+=char(m[p+i]);}return {};}
// Migrate already-loaded original German string tables without moving strings:
// mark the duplicate as an ignored header, then remove its offset entry.
inline bool state(std::vector<uint8_t>& m){
 constexpr size_t a5=0x2ccd8;size_t base=be32(m,a5+0x8a8),table=be32(m,a5+0x8ac);unsigned count=be16(m,a5+0x8b0);if(!base||!table||count<200||count>1000||base>=m.size()||table>m.size()||count*2>m.size()-table)return false;
 bool changed=false;std::string previous;unsigned removed=0,removedIndex=0;
 for(unsigned i=0;i<count;i++){size_t at=base+be16(m,table+i*2);auto text=readString(m,at);
  if(text.size()>100&&text==previous&&text.find("Du hast wahrscheinlich Deinen Joystick")==0){removedIndex=i;m.at(at)='!';for(unsigned j=i;j+1<count;j++)put16(m,table+j*2,be16(m,table+(j+1)*2));--count;put16(m,a5+0x8b0,count);removed++;changed=true;--i;continue;}previous=text;
 }
 if(removed>1)throw std::runtime_error("Unexpected loaded German text table.");
 // The original menu loader relocates section-relative labels into absolute
 // string IDs at the packed (odd) offset 11 of each 68-byte GUI node.
 // Existing snapshots therefore need the same relocation as the string table.
 if(removed==1){
  std::vector<size_t> pending,seen;
  for(size_t off:{size_t(0x17b8),size_t(0x17b4),size_t(0x17bc),size_t(0x17b0)})pending.push_back(be32(m,a5-off));
  while(!pending.empty()&&seen.size()<4096){size_t node=pending.back();pending.pop_back();
   if(!node||node>m.size()||m.size()-node<68||std::find(seen.begin(),seen.end(),node)!=seen.end())continue;
   seen.push_back(node);unsigned type=be16(m,node+0x40);if(type!=0&&type!=2&&type!=4)continue;
   for(size_t link:{size_t(0),size_t(4)}){size_t next=be32(m,node+link);if(next&&next<=m.size()-68&&be32(m,next+(link?0:4))==node)pending.push_back(next);}
   if(type==0){unsigned id=be16(m,node+11);if(id>=removedIndex&&id<=count)put16(m,node+11,id-1);}
  }
 }
 for(unsigned i=0;i<count;i++){size_t at=base+be16(m,table+i*2);if(readString(m,at,32)==std::string("Schied. \x03")){const char label[]="SCHIRI \x03 ";std::copy(label,label+sizeof(label),m.begin()+at);changed=true;}}
 // Repair only the untouched original default pair from old kickoff snapshots.
 if(removed==1&&readString(m,0x2ba14,20)=="Computer"&&readString(m,0x2ba28,20)=="Verlassen"&&be16(m,0x281b4)==1&&be16(m,0x281b6)==0){
  for(auto field:{std::pair<size_t,const char*>{0x2ba14,"Spieler 1"},{0x2ba28,"Computer"}}){std::fill(m.begin()+field.first,m.begin()+field.first+20,0);std::copy(field.second,field.second+std::char_traits<char>::length(field.second),m.begin()+field.first);}
 }
 return changed;
}
}
