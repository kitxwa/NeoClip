#include "../src/toast.hpp"
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 gd::GdiplusStartupInput input;ULONG_PTR token;
 if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
 int result=0;
 {
  ReplayToast toast;
  auto m=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
  MONITORINFO mi{sizeof(mi)};
  if(!GetMonitorInfoW(m,&mi)||!toast.show(m,L"Тест NeoClip   /   02:00"))result=2;
  else{
   RECT first{};GetWindowRect(toast.win,&first);
   printf("First displayed at %.2f ms\n",preciseMs()-toast.start);bool shown=false;
   while(preciseMs()-toast.start<3500){
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    if(GetForegroundWindow()==toast.win)result=3;
    auto t=preciseMs()-toast.start;
    if(t>=500&&t<=2600){
     RECT r{};GetWindowRect(toast.win,&r);

     if(!shown)printf("Visible %d first X %ld rect %ld %ld %ld %ld target %d %d area %ld %ld %ld %ld\n",IsWindowVisible(toast.win),first.left,r.left,r.top,r.right,r.bottom,toast.x,toast.y,mi.rcWork.left,mi.rcWork.top,mi.rcWork.right,mi.rcWork.bottom);
     if(!IsWindowVisible(toast.win)||r.left>=first.left||r.left!=toast.x||r.top!=toast.y||
        r.right>mi.rcWork.right||r.top<mi.rcWork.top)result=4;
     shown=true;
    }
    Sleep(8);
   }
   if(!shown||IsWindowVisible(toast.win))result=5;
  }
 }
 gd::GdiplusShutdown(token);
 printf("Toast test %d\n",result);
 return result;
}
