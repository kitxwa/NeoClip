#include "../src/instance.hpp"
// A copy on a different desktop may still own 0.8's session-wide lock.
int main(){
 HANDLE old=CreateMutexW(nullptr,FALSE,L"Local\\NeoClipDesktop04");
 instance::Guard guard;
 if(!old||guard.acquire(false)!=0)return 1;
 WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=instance::windowClass;
 cls.lpfnWndProc=[](HWND h,UINT m,WPARAM a,LPARAM b)->LRESULT{
  if(m==instance::activate){instance::present(h,true);return 1;}
  return DefWindowProcW(h,m,a,b);
 };
 RegisterClassW(&cls);
 HWND h=CreateWindowExW(WS_EX_APPWINDOW,instance::windowClass,L"NeoClip startup test",WS_POPUP,-32000,-32000,520,320,nullptr,nullptr,cls.hInstance,nullptr);
 if(!h||IsWindowVisible(h))return 2;
 instance::Guard second;
 if(second.acquire(false)!=1||!IsWindowVisible(h)||IsIconic(h)||!MonitorFromWindow(h,MONITOR_DEFAULTTONULL))return 3;
 ShowWindow(h,SW_MINIMIZE);
 if(second.acquire(false)!=1||IsIconic(h)||!IsWindowVisible(h))return 5;
 ShowWindow(h,SW_HIDE);
 if(second.acquire(true)!=1||IsWindowVisible(h))return 4;
 DestroyWindow(h);CloseHandle(old);
 std::cout<<"Visible on repeated manual launch, tray on login, legacy mutex ignored"<<std::endl;
}
