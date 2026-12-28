#include "ipf_import.hpp"
#include <iostream>
int wmain(int argc,wchar_t** argv){try{
 if(argc!=6){std::cerr<<"Usage: Import-Game-Images.exe disk1.ipf disk2.ipf edition.patch decoder.dll destination\n";return 2;}
 auto files=GoalImport::prepare(GoalImport::read(argv[1]),GoalImport::read(argv[2]),GoalImport::read(argv[3]),argv[4]);GoalImport::install(files,argv[5]);std::cout<<"Both images verified. Game data installed.\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
