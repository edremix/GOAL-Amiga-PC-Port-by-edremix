#pragma once
#include "data_schema.hpp"
#include <vector>
#include <string>
#include <map>
#include <array>
#include <stdexcept>
#include <algorithm>
#include <cstdint>
namespace GoalData {
inline unsigned word(const std::vector<uint8_t>& d,size_t p){if(p+2>d.size())throw std::runtime_error("Datensatz: Dateigrenze.");return (d[p]<<8)|d[p+1];}
inline unsigned pointer(const std::vector<uint8_t>& d,size_t p){return (word(d,p)<<16)|word(d,p+2);}
inline std::string name(const std::vector<uint8_t>& d,size_t p,unsigned n){if(p+n>d.size())throw std::runtime_error("Datensatz: Namensgrenze.");unsigned i=0;while(i<n&&d[p+i])++i;return {d.begin()+p,d.begin()+p+i};}
inline void label(std::string s,unsigned capacity){if(s.empty()||s.size()>capacity||std::any_of(s.begin(),s.end(),[](unsigned char c){return c<32||c>126;}))throw std::runtime_error("Name muss aus 1 bis "+std::to_string(capacity)+" ASCII-Zeichen bestehen (Akzente bitte ausschreiben).");}
inline unsigned number(const std::string& s,unsigned maximum){if(s.empty()||s.size()>5||std::any_of(s.begin(),s.end(),[](char c){return c<'0'||c>'9';}))throw std::runtime_error("Ungueltige Zahl.");unsigned n=unsigned(std::stoul(s));if(n>maximum)throw std::runtime_error("Zahl ausserhalb des erlaubten Bereichs.");return n;}
inline std::vector<std::string> row(const std::string& s){
 std::vector<std::string> out;std::string cell;bool quoted=false,closed=false;
 for(size_t i=0;i<s.size();++i){char c=s[i];if(quoted){if(c=='"'){if(i+1<s.size()&&s[i+1]=='"'){cell+='"';++i;}else{quoted=false;closed=true;}}else cell+=c;}
 else if(c==';'){out.push_back(cell);cell.clear();closed=false;}else if(c=='"'&&cell.empty()&&!closed)quoted=true;else{if(closed)throw std::runtime_error("Zeichen nach CSV-Anfuehrungszeichen.");cell+=c;}}
 if(quoted)throw std::runtime_error("Nicht geschlossenes CSV-Anfuehrungszeichen.");out.push_back(cell);return out;
}
struct Team {std::string label;std::array<unsigned,6> kit;};
struct Player {std::string label;std::array<unsigned,8> profile;};
inline bool apply(const std::vector<uint8_t>& bytes,std::vector<uint8_t>& master,std::vector<uint8_t>& disk){
 if(bytes.empty()||bytes.size()>1024*1024||master.size()!=161654||disk.size()!=901120)throw std::runtime_error("Datendatei oder Originalgroesse ungueltig.");
 std::string text(bytes.begin(),bytes.end());if(text.compare(0,3,"\xef\xbb\xbf")==0)text.erase(0,3);
 std::map<unsigned,Team> teams;std::map<std::pair<unsigned,std::string>,Player> players;std::map<unsigned,std::string> refs;
 size_t pos=0;unsigned line=0;bool header=false;
 while(pos<text.size()){
  size_t end=text.find('\n',pos);if(end==std::string::npos)end=text.size();std::string s=text.substr(pos,end-pos);pos=end+1;++line;if(!s.empty()&&s.back()=='\r')s.pop_back();if(s.empty()||s[0]=='#')continue;
  try{
   if(s.size()>4096||line>5000)throw std::runtime_error("Zu viele oder zu lange Zeilen.");auto c=row(s);
   if(!header){if(c!=std::vector<std::string>{"META","GOALDATA","1"})throw std::runtime_error("Erste Datenzeile muss META;GOALDATA;1 sein.");header=true;continue;}
   if(c[0]=="TEAM"&&c.size()==9){unsigned id=number(c[1],31);label(c[2],19);Team t{c[2],{}};for(unsigned i=0;i<6;i++)t.kit[i]=number(c[i+3],i==2||i==5?5:15);if(!teams.emplace(id,t).second)throw std::runtime_error("Doppelte TEAM-ID.");}
   else if(c[0]=="PLAYER"&&c.size()==12){unsigned id=number(c[1],31);label(c[2],15);label(c[3],15);Player p{c[3],{}};for(unsigned i=0;i<8;i++)p.profile[i]=number(c[i+4],99);if(!players.emplace(std::make_pair(id,c[2]),p).second)throw std::runtime_error("Doppelter PLAYER-Schluessel.");}
   else if(c[0]=="REF"&&c.size()==3){unsigned id=number(c[1],15);label(c[2],GoalDataSchema::refs[id].capacity);if(!refs.emplace(id,c[2]).second)throw std::runtime_error("Doppelte REF-ID.");}
   else throw std::runtime_error("Zeilentyp oder Spaltenzahl ungueltig.");
  }catch(const std::exception& e){throw std::runtime_error("Datenpaket.csv, Zeile "+std::to_string(line)+": "+e.what());}
 }
 if(!header)throw std::runtime_error("Leeres Datenpaket.");
 auto updated=disk;auto code=master;std::map<std::pair<unsigned,std::string>,bool> found;for(auto& p:players)found[p.first]=false;
 auto put=[](std::vector<uint8_t>& d,size_t at,unsigned size,const std::string& s){if(at+size>d.size()||s.size()>=size)throw std::runtime_error("Namensfeld ungueltig.");std::fill(d.begin()+at,d.begin()+at+size,0);std::copy(s.begin(),s.end(),d.begin()+at);};
 constexpr unsigned bounds[8][2]={{114,196},{112,200},{114,192},{23,187},{110,194},{80,191},{100,192},{10,197}};
 for(auto& pack:GoalDataSchema::packs){
  size_t base=size_t(pack.sector)*512;if(base+pack.size>disk.size()||pointer(disk,base)!=pack.count)throw std::runtime_error("Original-Teamstruktur ungueltig.");
  for(unsigned i=0;i<pack.count;i++){
   unsigned id=pack.clubs[i];size_t at=base+pointer(disk,base+4+i*32);if(at<base||at+50>base+pack.size)throw std::runtime_error("Original-Teamzeiger ungueltig.");
   auto t=teams.find(id);if(t!=teams.end()){put(updated,base+8+i*32,28,t->second.label);put(updated,at,20,t->second.label);for(unsigned k=0;k<6;k++)updated[at+44+k]=uint8_t(t->second.kit[k]);}
   unsigned count=word(disk,at+42);if(count<13||count>28||at+50+count*28>base+pack.size)throw std::runtime_error("Original-Kadergroesse ungueltig.");
   for(unsigned j=0;j<count;j++){
    size_t p=at+50+j*28;auto key=std::make_pair(id,name(disk,p,16));auto entry=players.find(key);if(entry==players.end())continue;found[key]=true;put(updated,p,16,entry->second.label);
    for(unsigned k=0;k<8;k++)updated[p+19+k]=uint8_t(bounds[k][0]+(entry->second.profile[k]*(bounds[k][1]-bounds[k][0])+49)/99);
   }
   std::map<std::string,bool> unique;for(unsigned j=0;j<count;j++)if(!unique.emplace(name(updated,at+50+j*28,16),true).second)throw std::runtime_error("Doppelte Spielernamen nach Anwendung des Datenpakets.");
  }
 }
 for(auto& p:found)if(!p.second)throw std::runtime_error("Unbekannter PLAYER-Schluessel: "+std::to_string(p.first.first)+" / "+p.first.second);
 for(auto& ref:refs){auto field=GoalDataSchema::refs[ref.first];if(field.offset+field.capacity>=code.size()||code[field.offset+field.capacity]!=0)throw std::runtime_error("Original-Schiedsrichterfeld ungueltig.");std::fill(code.begin()+field.offset,code.begin()+field.offset+field.capacity,' ');std::copy(ref.second.begin(),ref.second.end(),code.begin()+field.offset);}
 bool changed=updated!=disk||code!=master;disk.swap(updated);master.swap(code);return changed;
}
}
