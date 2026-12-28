#pragma once
#include "runtime.hpp"
#include <deque>
#include <algorithm>
// The original callback 0x74e4 edits a supplied string through keyboard IRQs.
// Match its saved caller/argument frame, not pixels or arbitrary RAM strings.
namespace HumanNames {
inline uint32_t word(const std::vector<uint8_t>& m,uint32_t p){return p<=m.size()&&m.size()-p>=2?(uint32_t(m[p])<<8)|m[p+1]:0;}
inline uint32_t pointer(const std::vector<uint8_t>& m,uint32_t p){return p<=m.size()&&m.size()-p>=4?(word(m,p)<<16)|word(m,p+2):0;}
inline uint32_t active(const CPU& c,const std::vector<uint8_t>& m){
 uint32_t sp=c.a[7];if(sp>=m.size()||m.size()-sp<64)return 0;
 for(uint32_t off=0;off<512&&sp+off+64<=m.size();off+=2){uint32_t s=sp+off;if(pointer(m,s)!=0x7532||pointer(m,s+52)!=0x2ccd8)continue;auto name=pointer(m,s+36),caller=pointer(m,s+60);
  if((name==0x2ba14&&caller==0xdaf6)||(name==0x2ba28&&caller==0xdb04))return name;
 }return 0;
}
inline std::string text(const std::vector<uint8_t>& m,uint32_t at){std::string s;if(at!=0x2ba14&&at!=0x2ba28)throw std::runtime_error("Inactive name field.");for(unsigned i=0;i<19&&at+i<m.size()&&m[at+i];i++)s+=char(m[at+i]);return s;}
class Keyboard {
 std::deque<uint8_t> serial;
 static uint8_t encode(unsigned raw){return uint8_t(~((raw<<1)|(raw>>7)));}
 static void key(std::deque<uint8_t>& q,unsigned raw){q.push_back(encode(raw));q.push_back(encode(raw|128));}
public:
 bool busy()const{return !serial.empty();}
 void clear(){serial.clear();}
 void replace(const CPU& c,const std::vector<uint8_t>& m,uint32_t token,std::string value,bool cancel){
  if(active(c,m)!=token||!token||busy())throw std::runtime_error("Name field is no longer ready.");
  if(value.size()>19)throw std::runtime_error("Names are limited to 19 characters.");std::deque<uint8_t> next;
  if(!cancel){
   unsigned layout=word(m,0x2cd24);if(layout>6)throw std::runtime_error("Unknown keyboard layout.");uint32_t plain=pointer(m,0x2b236+layout*8),shift=pointer(m,0x2b23a+layout*8);if(plain>m.size()||m.size()-plain<96||shift>m.size()||m.size()-shift<96)throw std::runtime_error("Invalid original keyboard table.");
   key(next,0x46); // Original Delete handler clears the entire field.
   for(unsigned char ch:value){if(ch>='A'&&ch<='Z')ch+=32;
    const std::string allowed=" !\"'()*+,-./0123456789:;<=>?@abcdefghijklmnopqrstuvwxyz";if(allowed.find(ch)==std::string::npos)throw std::runtime_error("Use letters, numbers and simple ASCII punctuation.");
    unsigned raw=96;bool shifted=false;for(unsigned i=0;i<96;i++)if(m[plain+i]==ch){raw=i;break;}
    if(raw==96){for(unsigned i=0;i<96;i++)if(m[shift+i]==ch){raw=i;shifted=true;break;}}
    if(raw==96)throw std::runtime_error("Character not supported by the original keyboard layout: "+std::string(1,char(ch)));
    if(shifted)next.push_back(encode(0x60));key(next,raw);if(shifted)next.push_back(encode(0xe0));
   }
  }
  key(next,0x44);serial.swap(next);
 }
 void deliver(Devices& d,const std::vector<uint8_t>& m){
  if(serial.empty()||(d.ciaa_pending&8)||pointer(m,0x2cd1a)!=0)return;
  d.ciaa[12]=serial.front();serial.pop_front();d.ciaa_pending|=8;
 }
};
}
