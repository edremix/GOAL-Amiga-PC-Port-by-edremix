#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <iostream>
#include <streambuf>
struct HostOutput : std::streambuf {HANDLE handle; explicit HostOutput(DWORD id):handle(GetStdHandle(id)){} std::streamsize xsputn(const char* p,std::streamsize n)override{DWORD written=0;if(handle&&handle!=INVALID_HANDLE_VALUE)WriteFile(handle,p,DWORD(n),&written,nullptr);return n;} int overflow(int c)override{if(c!=traits_type::eof()){char ch=char(c);xsputn(&ch,1);}return c;} };
int wmain(int,wchar_t**);
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
 HostOutput output(STD_OUTPUT_HANDLE),errors(STD_ERROR_HANDLE);auto oldOut=std::cout.rdbuf(&output),oldErr=std::cerr.rdbuf(&errors);
 int argc=0;wchar_t** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(!argv)return 1;int result=wmain(argc,argv);LocalFree(argv);std::cout.rdbuf(oldOut);std::cerr.rdbuf(oldErr);return result;
}
