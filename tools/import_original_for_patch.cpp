#include "ipf_import.hpp"
#include <iostream>
int wmain(int argc,wchar_t** argv){try{
 if(argc!=5){std::cerr<<"Usage: Import-Original-For-Patch.exe disk1.ipf disk2.ipf decoder.dll private-destination\n";return 2;}
 auto files=GoalImport::prepare_original(GoalImport::read(argv[1]),GoalImport::read(argv[2]),argv[3]);GoalImport::install(files,argv[4]);
 std::cout<<"Original images verified and decoded privately. Keep this output local.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
