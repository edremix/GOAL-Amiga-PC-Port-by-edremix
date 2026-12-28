#pragma once
#include <windows.h>
#include <algorithm>
#include <climits>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <sstream>
#include <utility>
#include <string>
#include <vector>

namespace GoalDisplayConfig {
inline std::wstring trim(std::wstring value){
 const auto first=value.find_first_not_of(L" \t\r\n\v\f");
 if(first==std::wstring::npos)return {};
 const auto last=value.find_last_not_of(L" \t\r\n\v\f");
 return value.substr(first,last-first+1);
}
inline std::wstring decode(const std::vector<uint8_t>& bytes){
 if(bytes.size()>=2&&bytes[0]==0xff&&bytes[1]==0xfe){std::wstring out;for(size_t i=2;i+1<bytes.size();i+=2)out.push_back(wchar_t(bytes[i]|(unsigned(bytes[i+1])<<8)));return out;}
 if(bytes.size()>=2&&bytes[0]==0xfe&&bytes[1]==0xff){std::wstring out;for(size_t i=2;i+1<bytes.size();i+=2)out.push_back(wchar_t((unsigned(bytes[i])<<8)|bytes[i+1]));return out;}
 size_t offset=bytes.size()>=3&&bytes[0]==0xef&&bytes[1]==0xbb&&bytes[2]==0xbf?3:0;
 if(bytes.size()-offset>size_t(INT_MAX))return {};
 if(offset<bytes.size()){
  int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,reinterpret_cast<const char*>(bytes.data()+offset),int(bytes.size()-offset),nullptr,0);
  if(count>0){std::wstring out(size_t(count),L'\0');MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,reinterpret_cast<const char*>(bytes.data()+offset),int(bytes.size()-offset),out.data(),count);return out;}
 }
 if(bytes.size()-offset>size_t(INT_MAX))return {};
 int count=MultiByteToWideChar(CP_ACP,0,reinterpret_cast<const char*>(bytes.data()+offset),int(bytes.size()-offset),nullptr,0);
 if(count<=0)return {};std::wstring out(size_t(count),L'\0');MultiByteToWideChar(CP_ACP,0,reinterpret_cast<const char*>(bytes.data()+offset),int(bytes.size()-offset),out.data(),count);return out;
}
inline unsigned integer(const wchar_t* section,const wchar_t* key,unsigned fallback,unsigned minimum,unsigned maximum,const std::wstring& path){
 try{
  std::ifstream file(path,std::ios::binary);if(!file)return fallback;
  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});auto text=decode(bytes);if(text.empty())return fallback;
  std::wstring current;size_t start=0;
  while(start<=text.size()){
   auto end=text.find_first_of(L"\r\n",start);auto line=trim(text.substr(start,end==std::wstring::npos?end:end-start));
   if(!line.empty()&&line[0]!=L';'&&line[0]!=L'#'){
    if(line.front()==L'['&&line.back()==L']')current=trim(line.substr(1,line.size()-2));
    else if(_wcsicmp(current.c_str(),section)==0){auto equal=line.find(L'=');if(equal!=std::wstring::npos&&_wcsicmp(trim(line.substr(0,equal)).c_str(),key)==0){auto value=trim(line.substr(equal+1));if(value.size()>=2&&((value.front()==L'"'&&value.back()==L'"')||(value.front()==L'\''&&value.back()==L'\'')))value=value.substr(1,value.size()-2);wchar_t* after=nullptr;long parsed=wcstol(value.c_str(),&after,10);if(after!=value.c_str()&&trim(after).empty())return unsigned(std::clamp<long>(parsed,minimum,maximum));return fallback;}}
   }
   if(end==std::wstring::npos)break;start=end+1;if(start<text.size()&&text[end]==L'\r'&&text[start]==L'\n')++start;
  }
 }catch(...){}
 return fallback;
}
inline bool write_integers(const std::wstring& path,const wchar_t* section,const std::vector<std::pair<std::wstring,unsigned>>& values){
 try{
  std::vector<uint8_t> bytes;{std::ifstream file(path,std::ios::binary);if(file)bytes.assign(std::istreambuf_iterator<char>(file),{});}
  auto text=decode(bytes);std::vector<std::wstring> lines;std::wistringstream input(text);std::wstring line;while(std::getline(input,line)){if(!line.empty()&&line.back()==L'\r')line.pop_back();lines.push_back(line);}
  bool inside=false,section_seen=false;std::vector<bool> written(values.size(),false);std::vector<std::wstring> output;
  auto append_missing=[&](){for(size_t i=0;i<values.size();i++)if(!written[i]){output.push_back(values[i].first+L"="+std::to_wstring(values[i].second));written[i]=true;}};
  for(const auto& current:lines){auto clean=trim(current);if(clean.size()>=2&&clean.front()==L'['&&clean.back()==L']'){
    if(inside)append_missing();inside=_wcsicmp(trim(clean.substr(1,clean.size()-2)).c_str(),section)==0;section_seen=section_seen||inside;output.push_back(current);continue;
   }
   if(inside){auto equal=clean.find(L'=');if(equal!=std::wstring::npos){auto key=trim(clean.substr(0,equal));for(size_t i=0;i<values.size();i++)if(_wcsicmp(key.c_str(),values[i].first.c_str())==0){output.push_back(values[i].first+L"="+std::to_wstring(values[i].second));written[i]=true;key.clear();break;}if(key.empty())continue;}}
   output.push_back(current);
  }
  if(inside)append_missing();if(!section_seen){if(!output.empty()&&!output.back().empty())output.push_back(L"");output.push_back(L"["+std::wstring(section)+L"]");inside=true;append_missing();}
  std::wstring encoded;for(const auto& row:output){encoded+=row;encoded+=L"\r\n";}
  if(encoded.size()>size_t(INT_MAX))return false;int count=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,encoded.data(),int(encoded.size()),nullptr,0,nullptr,nullptr);if(!encoded.empty()&&count<=0)return false;
  std::string utf8(size_t(count),0);if(count&&!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,encoded.data(),int(encoded.size()),utf8.data(),count,nullptr,nullptr))return false;
  std::ofstream file(path,std::ios::binary|std::ios::trunc);if(!file)return false;const char bom[]={char(0xef),char(0xbb),char(0xbf)};file.write(bom,3);file.write(utf8.data(),std::streamsize(utf8.size()));return bool(file);
 }catch(...){return false;}
}
}
