#pragma once
#include <dwmapi.h>
// Independent of libobs. At most one scaled desktop readback is outstanding.
// Window mode always uses the selected HWND, never the desktop behind it.
struct Viewfinder {
 struct Area {int x,y,w,h;int left=0,top=0,right=0,bottom=0;bool operator==(const Area&)const=default;};
 std::thread thread;std::mutex guard;std::condition_variable cv;
 bool closed=false,busy=false,pending=false,ready=false;
 Area request{},sample{};studio::Shot picture;
 HTHUMBNAIL thumb{};HWND source{};string windowID;ULONGLONG retry=0;
 void detach(){if(thumb)DwmUnregisterThumbnail(thumb);thumb=nullptr;source=nullptr;windowID.clear();}
 ~Viewfinder(){
  detach();{std::lock_guard lk(guard);closed=true;}cv.notify_one();
  if(thread.joinable())thread.join();
 }
 static studio::Shot read(Area a){
  studio::Shot s;if(a.w<=0||a.h<=0)return s;
  double ratio=std::min({560./a.w,315./a.h,1.});
  int w=std::max(2,int(a.w*ratio)),h=std::max(2,int(a.h*ratio));
  auto pixels=std::make_shared<std::vector<unsigned char>>(w*h*4);
  HDC desktop=GetDC(nullptr);if(!desktop)return s;
  HDC dc=CreateCompatibleDC(desktop);
  BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};void*bits=nullptr;
  auto bm=CreateDIBSection(desktop,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
  if(bm&&dc){
   auto old=SelectObject(dc,bm);SetStretchBltMode(dc,COLORONCOLOR);
   if(StretchBlt(dc,0,0,w,h,desktop,a.x,a.y,a.w,a.h,SRCCOPY|CAPTUREBLT)){
    // Break the screen-in-screen mirror inside the small preview only.
    // The recorder and Windows screenshots still see the entire window.
    if(a.right>a.left&&a.bottom>a.top){
     RECT inner{MulDiv(a.left-a.x,w,a.w)-1,MulDiv(a.top-a.y,h,a.h)-1,
                MulDiv(a.right-a.x,w,a.w)+1,MulDiv(a.bottom-a.y,h,a.h)+1};
     SetDCBrushColor(dc,RGB(23,22,38));FillRect(dc,&inner,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    GdiFlush();memcpy(pixels->data(),bits,w*h*4);s.w=w;s.h=h;s.pixels=pixels;
   }
   SelectObject(dc,old);
  }
  if(bm)DeleteObject(bm);if(dc)DeleteDC(dc);ReleaseDC(nullptr,desktop);return s;
 }
 void run(){
  SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
  for(;;){
   std::unique_lock lk(guard);cv.wait(lk,[&]{return pending||closed;});if(closed)return;
   auto r=request;pending=false;lk.unlock();studio::Shot next;
   try{next=read(r);}catch(...){}
   lk.lock();picture=std::move(next);sample=r;ready=true;busy=false;
  }
 }
 bool poll(const Choice&choice,studio::Shot&result,bool schedule,RECT screen={}){
  std::unique_lock lk(guard);Area target{choice.x,choice.y,choice.width,choice.height};
  target.left=screen.left;target.top=screen.top;target.right=screen.right;target.bottom=screen.bottom;
  bool update=ready&&target==sample;
  if(update)result=std::move(picture);ready=false;
  if(schedule&&!busy&&target.w>0){
   if(!thread.joinable())thread=std::thread([this]{run();});
   request=target;pending=busy=true;cv.notify_one();
  }
  return update;
 }
 static BOOL CALLBACK find(HWND win,LPARAM ctx){
  auto self=(Viewfinder*)ctx;
  if(!IsWindowVisible(win))return TRUE;
  wchar_t title[1024]{},cls[256]{};GetWindowTextW(win,title,1024);GetClassNameW(win,cls,256);
  auto escape=[](wstring text){string v=utf(text),out;for(char c:v)if(c==':')out+="#3A";else if(c=='#')out+="#22";else out+=c;return out;};
  auto prefix=escape(title)+":"+escape(cls)+":";
  if(!self->windowID.starts_with(prefix))return TRUE;
  DWORD pid{};GetWindowThreadProcessId(win,&pid);if(pid==GetCurrentProcessId())return TRUE;
  auto proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!proc)return TRUE;
  wchar_t file[32768]{};DWORD len=32768;bool ok=QueryFullProcessImageNameW(proc,0,file,&len);CloseHandle(proc);
  if(!ok||_wcsicmp(fs::path(file).filename().c_str(),wide(self->windowID.substr(prefix.size())).c_str()))return TRUE;
  self->source=win;return FALSE;
 }
 bool attach(HWND owner,const string&id,RECT box){
  if(windowID!=id||(source&&!IsWindow(source))){detach();retry=0;}
  if(id.empty())return false;
  if(!thumb&&GetTickCount64()>=retry){
   windowID=id;retry=GetTickCount64()+900;EnumWindows(find,LPARAM(this));
   if(source)DwmRegisterThumbnail(owner,source,&thumb);
  }
  if(!thumb)return false;
  SIZE size{};if(FAILED(DwmQueryThumbnailSourceSize(thumb,&size))||!size.cx||!size.cy){detach();return false;}
  int w=box.right-box.left,h=box.bottom-box.top;
  float r=std::min(w/float(size.cx),h/float(size.cy));int dx=int((w-size.cx*r)/2),dy=int((h-size.cy*r)/2);
  DWM_THUMBNAIL_PROPERTIES p{};p.dwFlags=DWM_TNP_RECTDESTINATION|DWM_TNP_VISIBLE|DWM_TNP_SOURCECLIENTAREAONLY;
  p.fVisible=TRUE;p.fSourceClientAreaOnly=TRUE;p.rcDestination={box.left+dx,box.top+dy,box.right-dx,box.bottom-dy};
  return SUCCEEDED(DwmUpdateThumbnailProperties(thumb,&p));
 }
};
