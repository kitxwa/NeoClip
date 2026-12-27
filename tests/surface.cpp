#include "../src/engine.hpp"
// Draw a numbered, non-activating moving test surface. Never sample other windows.
LRESULT CALLBACK surfaceProc(HWND h,UINT m,WPARAM a,LPARAM b){
 if(m==WM_PAINT){
  PAINTSTRUCT p;auto dc=BeginPaint(h,&p); RECT rc;GetClientRect(h,&rc);
  auto t=(int)(GetTickCount64()/7);auto bg=CreateSolidBrush(RGB(27,25,48));FillRect(dc,&rc,bg);DeleteObject(bg);
  RECT block{(t*3)%300,0,(t*3)%300+20,180};
  auto ink=CreateSolidBrush(RGB(144,125,255));FillRect(dc,&block,ink);DeleteObject(ink);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(246,246,255));
  auto s=L"NeoClip  /  Video test    "+std::to_wstring(t);
  DrawTextW(dc,s.c_str(),-1,&rc,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
  EndPaint(h,&p);return 0;
 }
 return DefWindowProc(h,m,a,b);
}
int main(int argc,char**argv){
 if(argc>1){
  WNDCLASSW c{};c.lpfnWndProc=surfaceProc;c.lpszClassName=L"NeoClipCalibration";c.hInstance=GetModuleHandle(nullptr);
  RegisterClassW(&c);
  HWND h=CreateWindowExW(WS_EX_NOACTIVATE,c.lpszClassName,L"NeoClip Window Test 91207",WS_OVERLAPPEDWINDOW|WS_VISIBLE,30,30,320,180,nullptr,nullptr,c.hInstance,nullptr);
  auto end=GetTickCount64()+12500;
  while(GetTickCount64()<end&&IsWindow(h)){
   MSG m;while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){DispatchMessage(&m);}
   InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);Sleep(6);
  }return 0;
 }
 try{
  Core core;debugLog=true;core.init();
  Config cfg;cfg.folder=(home()/L"../../../build/test").lexically_normal();cfg.system=false;cfg.method=2;
  Capture cap;
  if(argc==1&&getenv("NEO_TEST_MONITORS"))for(auto &d:choices("monitor_capture","monitor_id")){
   cfg.monitor=d;cfg.height=0;
   cfg.seconds=1;cap.beginBuffer(cfg);for(int i=0;i<30&&!cap.sourceReady();i++)Sleep(100);
   std::cerr<<utf(d.label)<<" ready="<<cap.sourceReady()<<" size "<<obs_source_get_width(cap.src)<<"x"<<obs_source_get_height(cap.src)<<"\n";
   cap.stopBuffer();
  }
  STARTUPINFOW st{sizeof(st)};PROCESS_INFORMATION pi{};
  wchar_t line[]=L"surface.exe child";
  check(CreateProcessW((home()/L"surface.exe").c_str(),line,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&st,&pi),"test surface launch");
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  Sleep(500);
  cfg.method=0;cfg.byWindow=true;cfg.height=1080;cfg.fps=120;cfg.bitrate=30;cfg.seconds=3;
  for(auto &d:choices("window_capture","window"))if(d.id.find("NeoClip Window Test 91207")!=string::npos && d.id.find("surface.exe")!=string::npos)cfg.window=d.id;
  check(!cfg.window.empty(),"Test window unavailable");
  cap.beginChecked(cfg,false);
  cap.beginBuffer(cfg);
  for(int i=0;i<30&&!cap.sourceReady();i++)Sleep(100);
  check(cap.sourceReady(),"Window capture returned zero dimensions");
  std::cerr<<"Window ready "<<obs_source_get_width(cap.src)<<"x"<<obs_source_get_height(cap.src)<<"\n";
  Sleep(4800);cap.save();
  while(!cap.poll())Sleep(50);
  std::cerr<<path8(cap.latest)<<"\n";
  cap.stopBuffer();cap.stopRecord();
  PostMessageW(FindWindowW(L"NeoClipCalibration",L"NeoClip Window Test 91207"),WM_CLOSE,0,0);
  return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
