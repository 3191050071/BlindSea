#include "cli.h"
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 SetThreadExecutionState(ES_CONTINUOUS);
 int ac=0;auto args=CommandLineToArgvW(GetCommandLineW(),&ac);
 bool command=ac>1&&wcsncmp(args[1],L"--",2)==0;
 std::ofstream log;
 int result=0;
 try{
    if(command){
       auto path=fs::exists(L"checks")?fs::path(L"checks"):fs::temp_directory_path();
       wstring name=args[1];
       if(name.find_first_not_of(L"-abcdefghijklmnopqrstuvwxyz")!=wstring::npos)name=L"--unknown";
       log.open(path/(L"BlindSea"+name+L".log"));
       result=proof::run(h,ac,args,log);
    }else{
       auto app=std::make_unique<App>();
       app->open(h,false);result=app->go();
    }
 }catch(std::exception& e){
    if(command)log<<"FAILED "<<e.what()<<std::endl;
    else MessageBoxW(nullptr,(wstring(L"无法启动或继续运行《盲海》。\n\n")+wide(e.what())).c_str(),L"盲海 · SOUNDINGS",MB_ICONERROR|MB_OK);
    result=1;
 }
 LocalFree(args);CoUninitialize();return result;
}