#pragma once
#include "runtime.hpp"

// FindWindow and hotkeys are scoped to a Windows desktop. A session-wide
// singleton used to block startup even if its window could not be reached.
namespace instance {
constexpr wchar_t windowClass[]=L"NeoClipDesktop081";
constexpr UINT activate=WM_APP+71;
inline wstring objectName(HANDLE object){
 DWORD size=0;GetUserObjectInformationW(object,UOI_NAME,nullptr,0,&size);
 if(!size||size>65536)return {};
 std::vector<wchar_t> text(size/sizeof(wchar_t)+1);
 return GetUserObjectInformationW(object,UOI_NAME,text.data(),size,&size)?wstring(text.data()):L"";
}
inline wstring name(){
 return L"Local\\NeoClip.081."+objectName(GetProcessWindowStation())+L"."+objectName(GetThreadDesktop(GetCurrentThreadId()));
}
inline void present(HWND h,bool center=false){
 ShowWindow(h,IsIconic(h)?SW_RESTORE:SW_SHOW);
 RECT r{};GetWindowRect(h,&r);
 if(center||!MonitorFromRect(&r,MONITOR_DEFAULTTONULL)){
  POINT pt{};GetCursorPos(&pt);MONITORINFO info{sizeof(info)};
  if(GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTOPRIMARY),&info)){
   auto a=info.rcWork;int w=std::min(r.right-r.left,a.right-a.left),height=std::min(r.bottom-r.top,a.bottom-a.top);
   SetWindowPos(h,HWND_TOP,a.left+(a.right-a.left-w)/2,a.top+(a.bottom-a.top-height)/2,w,height,SWP_SHOWWINDOW);
  }
 }
 BringWindowToTop(h);
 if(!SetForegroundWindow(h)){
  FLASHWINFO flash{sizeof(flash),h,FLASHW_TRAY|FLASHW_TIMERNOFG,3,0};FlashWindowEx(&flash);
 }
}
struct Guard{
 HANDLE handle=nullptr;
 ~Guard(){if(handle)CloseHandle(handle);}
 // 0 owns the new window, 1 activated an existing one, 2 explicit failure.
 int acquire(bool login){
  const auto deadline=GetTickCount64()+4800;
  while(GetTickCount64()<deadline){
   SetLastError(0);
   handle=CreateMutexW(nullptr,FALSE,name().c_str());
   DWORD err=GetLastError();
   if(!handle)return 2;
   if(err!=ERROR_ALREADY_EXISTS)return 0;
   CloseHandle(handle);handle=nullptr;
   HWND other=FindWindowW(windowClass,nullptr);
   if(other){
    if(login)return 1;
    DWORD pid=0;GetWindowThreadProcessId(other,&pid);if(pid)AllowSetForegroundWindow(pid);
    DWORD_PTR ok=0;
    auto now=GetTickCount64();if(now>=deadline)break;
    auto wait=UINT(std::min<ULONGLONG>(deadline-now,1800));
    if(SendMessageTimeoutW(other,activate,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK|SMTO_ERRORONEXIT,wait,&ok)&&ok)return 1;
    if(IsWindow(other)&&IsHungAppWindow(other))return 2;
   }
   Sleep(50);
  }
  return 2;
 }
};
}
