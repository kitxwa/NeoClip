#include "../src/engine.hpp"
#include <mmsystem.h>
#include <cmath>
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
  std::vector<short> samples(48000);
  for(unsigned i=0;i<samples.size();i++)samples[i]=short(sin(i*.057595865)*164);
  HWAVEOUT wave{};WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,48000,96000,2,16,0};
  WAVEHDR buf{};buf.lpData=(char*)samples.data();buf.dwBufferLength=DWORD(samples.size()*2);buf.dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP;buf.dwLoops=10;
  if(!waveOutOpen(&wave,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)){waveOutPrepareHeader(wave,&buf,sizeof(buf));waveOutWrite(wave,&buf,sizeof(buf));}
  auto end=GetTickCount64()+12500;
  while(GetTickCount64()<end&&IsWindow(h)){
   MSG m;while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){DispatchMessage(&m);}
   InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);Sleep(6);
  }if(wave){waveOutReset(wave);waveOutUnprepareHeader(wave,&buf,sizeof(buf));waveOutClose(wave);}return 0;
 }
 try{
  Core core;debugLog=true;core.init();
  Config cfg;cfg.folder=(home()/L"../../../build/test").lexically_normal();cfg.system=false;cfg.method=2;
  Capture cap;
  STARTUPINFOW st{sizeof(st)};PROCESS_INFORMATION pi{};
  wchar_t line[]=L"apptrack.exe child";
  check(CreateProcessW((home()/L"apptrack.exe").c_str(),line,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&st,&pi),"test surface launch");
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
  Sleep(500);
  cfg.method=0;cfg.byWindow=true;cfg.height=1080;cfg.fps=120;cfg.bitrate=30;cfg.seconds=3;
  for(auto &d:choices("window_capture","window"))if(d.id.find("NeoClip Window Test 91207")!=string::npos && d.id.find("apptrack.exe")!=string::npos)cfg.window=d.id;
  check(!cfg.window.empty(),"Test window unavailable");
  cfg.system=true;cfg.applications=true;cfg.apps={"apptrack.exe"};
  cap.beginChecked(cfg,false);
  cap.beginBuffer(cfg);
  for(int i=0;i<30&&!cap.sourceReady();i++)Sleep(100);
  check(cap.sourceReady(),"Window capture returned zero dimensions");
  std::cerr<<"Window ready "<<obs_source_get_width(cap.src)<<"x"<<obs_source_get_height(cap.src)<<"\n";
  Sleep(3900);std::cout<<"Audio timestamp "<<cap.desktopLevel.signal<<" peak "<<cap.desktopLevel.value()<<std::endl;check(cap.desktopLevel.signal>0,"No audio from test app");cap.save();
  while(!cap.poll())Sleep(50);
  std::cerr<<path8(cap.latest)<<"\n";
  cap.stopBuffer();cap.stopRecord();
  PostMessageW(FindWindowW(L"NeoClipCalibration",L"NeoClip Window Test 91207"),WM_CLOSE,0,0);
  return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
