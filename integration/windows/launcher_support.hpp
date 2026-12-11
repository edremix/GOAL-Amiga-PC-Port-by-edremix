#pragma once
#include "ipf_import.hpp"
#include <iostream>
#include <functional>
#include <commdlg.h>
namespace GoalLauncher {
namespace fs=std::filesystem;
struct Options {fs::path install,data,disc1,disc2;bool prepare=false,managed=false,explicit_data=false;};
inline std::wstring environment(const wchar_t* name){DWORD n=GetEnvironmentVariableW(name,nullptr,0);if(!n)return {};std::wstring value(n,L'\0');DWORD read=GetEnvironmentVariableW(name,value.data(),n);value.resize(read);return value;}
inline Options options(int argc,wchar_t** argv){Options o;o.install=fs::absolute(argv[0]).parent_path();o.managed=environment(L"RECOMPLAUNCHER")==L"1";auto data=environment(L"RECOMPLAUNCHER_DATA");if(!data.empty()){o.data=data;o.explicit_data=true;}
 for(int i=1;i<argc;i++){std::wstring a=argv[i];if(a==L"--prepare")o.prepare=true;for(auto item:{std::pair<const wchar_t*,fs::path*>{L"--data",&o.data},{L"--disc1",&o.disc1},{L"--disc2",&o.disc2}}){std::wstring key=item.first;if(a==key){if(i+1==argc)throw std::runtime_error("Missing path after launcher argument.");*item.second=argv[++i];if(key==L"--data")o.explicit_data=true;break;}if(a.rfind(key+L"=",0)==0){*item.second=a.substr(key.size()+1);if(key==L"--data")o.explicit_data=true;break;}}}
 if(o.data.empty())o.data=o.install;o.data=fs::absolute(o.data).lexically_normal();if(o.data==o.data.root_path())throw std::runtime_error("The data directory cannot be a drive root.");if(o.data.filename().empty())o.data=o.data.parent_path();return o;
}
inline const char* names[]={"original/disk1/master.dex","original/sector-images/disk1.adf","original/sector-images/disk2.partial.bin","original/sector-images/disk1.valid","original/sector-images/disk2.valid","modern/master.dex","modern/disk1.adf"};
inline bool verified(const fs::path& dir,unsigned count){try{for(unsigned i=0;i<count;i++)if(GoalHash::sha256(GoalImport::read(dir/names[i]))!=GoalImportExpected::files[i])return false;return true;}catch(...){return false;}}
inline void removeOwned(const fs::path& path,const Options& o){if(path.parent_path()!=o.data||path.filename().wstring().rfind(L"game-data.",0)!=0)throw std::runtime_error("Unsafe interrupted import directory.");if(!fs::exists(path))return;if(GetFileAttributesW(path.c_str())&FILE_ATTRIBUTE_REPARSE_POINT)throw std::runtime_error("Import directory cannot be a link or junction.");fs::remove_all(path);}
inline void recover(const Options& o){fs::create_directories(o.data);auto root=o.data/L"game-data",old=o.data/L"game-data.old";if(!fs::exists(root)&&fs::exists(old))fs::rename(old,root);for(auto suffix:{L"game-data.next",L"game-data.next.pending"})removeOwned(o.data/suffix,o);}
inline void marker(const Options& o){std::ofstream f(o.data/L"prepared-v1.txt",std::ios::trunc);f<<"GOAL-IPF-IMPORT-1\n";for(auto hash:GoalImportExpected::files)f<<hash<<'\n';f.flush();if(!f)throw std::runtime_error("Cannot write setup completion marker.");}
inline int prepare(const Options& o){try{
 recover(o);auto root=o.data/L"game-data";std::cout<<"progress 0.05 Checking game data"<<std::endl;
 bool retained=verified(root,5);
 for(auto slot:{std::pair<const char*,const fs::path*>{"disc1",&o.disc1},{"disc2",&o.disc2}}){if(slot.second->empty()||(retained&&!fs::exists(*slot.second)))continue;unsigned index=std::string(slot.first)=="disc1"?0:1;try{if(GoalHash::sha256(GoalImport::read(*slot.second))!=GoalImportExpected::ipf[index])throw std::runtime_error("Choose the unmodified Goal! v1.1 SPS 1817 IPF for this disc.");}catch(const std::exception& e){std::cerr<<"wrong-input "<<slot.first<<' '<<e.what()<<std::endl;return 2;}}
 if(verified(root,7)){marker(o);removeOwned(o.data/L"game-data.old",o);std::cout<<"progress 1 Already built"<<std::endl;return 0;}
 std::error_code ec;fs::remove(o.data/L"prepared-v1.txt",ec);GoalImport::Files files;
 if(verified(root,5)){
  std::cout<<"progress 0.3 Refreshing edition from retained game data"<<std::endl;
  for(unsigned i=0;i<5;i++)files.emplace_back(names[i],GoalImport::read(root/names[i]));auto master=files[0].second,disk=files[1].second;GoalImport::patchEdition(GoalImport::read(o.install/L"modern/edition.patch"),master,disk);files.emplace_back(names[5],std::move(master));files.emplace_back(names[6],std::move(disk));
 }else{
  for(auto item:{std::pair<const char*,const fs::path*>{"disc1",&o.disc1},{"disc2",&o.disc2}})if(item.second->empty()){std::cerr<<"wrong-input "<<item.first<<" Select your original Goal! v1.1 SPS 1817 IPF image."<<std::endl;return 2;}
  std::cout<<"progress 0.25 Decoding both IPF discs"<<std::endl;files=GoalImport::prepare(GoalImport::read(o.disc1),GoalImport::read(o.disc2),GoalImport::read(o.install/L"modern/edition.patch"),o.install/L"capsimg.dll");
 }
 for(unsigned i=0;i<7;i++)if(GoalHash::sha256(files[i].second)!=GoalImportExpected::files[i])throw std::runtime_error("Prepared game data failed verification.");
 std::cout<<"progress 0.85 Committing verified game data"<<std::endl;auto next=o.data/L"game-data.next",old=o.data/L"game-data.old";GoalImport::install(files,next);removeOwned(old,o);if(fs::exists(root))fs::rename(root,old);fs::rename(next,root);marker(o);removeOwned(old,o);std::cout<<"progress 1 Game data ready"<<std::endl;return 0;
 }catch(const std::exception& e){std::cerr<<"Game setup failed: "<<e.what()<<std::endl;return 3;}}
inline bool pick(fs::path& target,const wchar_t* title){wchar_t file[32768]{};OPENFILENAMEW dialog{};dialog.lStructSize=sizeof(dialog);dialog.lpstrTitle=title;dialog.lpstrFilter=L"IPF game images (*.ipf)\0*.ipf\0All files\0*.*\0";dialog.lpstrFile=file;dialog.nMaxFile=32768;dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&dialog))return false;target=file;return true;}
}
