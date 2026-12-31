#include "language.hpp"
#pragma once
#include "motion.hpp"
#include "signal.hpp"
#include <shellscalingapi.h>
inline wstring tracksLabel(int n){
 return n==1?ncLang::pick(L"1 аудиодорожка",L"1 audio track"):num(n)+(n>4?ncLang::pick(L" аудиодорожек",L" audio tracks"):ncLang::pick(L" аудиодорожки",L" audio tracks"));
}
inline wstring saveDetails(double seconds,int fps,int){
 return (seconds>0?clipTime(seconds):L"MP4")+L"   ·   "+num(fps)+L" FPS";
}
struct ReplayToast {
 static constexpr int width=376,height=112;
 HWND win=nullptr;
 int x=0,y=0,w=0,h=0;
 double start=0,lastPaint=-1;bool manual=false,animate=true;
 int theme=6;
 Signal kind=Signal::Replay;
 bool continuing=false;
 double entryStart=0;
 void close(){if(win){KillTimer(win,tickId);ShowWindow(win,SW_HIDE);}}
 wstring detail;
 static constexpr UINT tickId=52;
 static void render(gd::Graphics&g,float progress,float rest,const wstring& detail,Signal kind=Signal::Replay,int themeId=6,float phase=0){
  Canvas p(g);
  // A minimized window may still have the previous theme in its transition.
  const auto& pal=palettes[std::clamp(themeId,0,6)];
  const DWORD bg=pal.base,panel=pal.card,accent=pal.accent,border=panel+0x202022;
  const bool pending=kind==Signal::Saving;
  for(int j=6;j>=1;j--)p.rect(9-j,9-j,358+2*j,90+2*j,17+j,0x0b000000);
  bool mic=kind==Signal::MicOn||kind==Signal::MicOff;
  bool rec=kind==Signal::Recording;
  bool loop=kind==Signal::BufferOn||kind==Signal::BufferOff;
  DWORD ink=rec?red:(loop||pending||kind==Signal::Replay)?accent:kind==Signal::MicOn?0xff61dfff:kind==Signal::MicOff?0xffffa778:green;
  p.fade(9,8,358,90,19,tint(panel,ink,.13f),tint(bg,panel,.36f),29);
  p.rect(9,8,358,90,19,0,tint(border,ink,.5f));
  float k=1-std::pow(1-progress,3.f),pulse=sinf(progress*3.141593f);
  p.glow(53,52,42,42,ink,.34f+.15f*pulse);
  p.arc(53,52,27+2*pulse,140,175*k,opacity(ink,.42f),1);
  p.circle(53,52,21,tint(bg,ink,.11f));
  if(pending){
   p.arc(53,52,21,-90,359.98f,opacity(ink,.20f),2);
   p.arc(53,52,21,phase-90,106,ink,2);
   p.icon(0xe74e,53,52,ink,18);
  }else p.arc(53,52,21,-90,359.98f*k,ink,2);
  if(mic){
   p.icon(0xe720,53,52,ink,16+4*k);
   if(kind==Signal::MicOff)p.line(43,42,43+20*k,42+20*k,ink,2.4f);
  }else if(rec){
   p.circle(53,52,10+3*pulse,opacity(red,.22f));p.circle(53,52,8*k,0xffff5979);
  }else if(loop)p.icon(0xe72c,53,52,ink,16+4*k);
  else if(!pending){
   float a=std::clamp((progress-.2f)*3.f,0.f,1.f);
   float b=std::clamp((progress-.5f)*2.5f,0.f,1.f);
   if(a>0)p.line(44,52,44+6*a,52+6*a,ink,3.2f);
   if(b>0)p.line(50,58,50+12*b,58-13*b,ink,3.2f);
  }
  p.txt(caption(kind),92,20,226,32,19,white,0,true);
  p.txt(detail,93,52,261,24,14,tint(muted,white,.43f));
  p.logo(319,25,.82f,accent);
  if(!pending){
   p.line(33,91,343,91,opacity(muted,.19f),2);
   p.line(33,91,33+310*rest,91,ink,2);
  }
 }
 static LRESULT CALLBACK windowProc(HWND hwnd,UINT m,WPARAM wp,LPARAM lp){
  auto self=(ReplayToast*)GetWindowLongPtr(hwnd,GWLP_USERDATA);
  if(m==WM_NCCREATE){self=(ReplayToast*)((CREATESTRUCT*)lp)->lpCreateParams;SetWindowLongPtr(hwnd,GWLP_USERDATA,(LONG_PTR)self);}
  if(m==WM_NCHITTEST)return HTTRANSPARENT;
  if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  if(m==WM_TIMER&&self){if(!self->frame()){KillTimer(hwnd,tickId);ShowWindow(hwnd,SW_HIDE);}return 0;}
  return DefWindowProc(hwnd,m,wp,lp);
 }
 bool frame(){
  auto elapsed=float(preciseMs()-start);
  const bool pending=kind==Signal::Saving;
  if(!pending&&elapsed>=3200){KillTimer(win,tickId);ShowWindow(win,SW_HIDE);return true;}
  if(lastPaint>=0&&(!animate||(elapsed>470&&(pending||elapsed<2920)&&elapsed-lastPaint<32)))return true;
  lastPaint=elapsed;
  float t=animate?float(elapsed)/3200.f:0;
  const float entryMs=float(preciseMs()-entryStart);
  float show=(continuing||pending)?std::min(1.f,(entryMs+72)/180.f):std::min(1.f,(elapsed+8)/320.f);
  float leave=pending?0.f:std::clamp((elapsed-2920.f)/280.f,0.f,1.f);
  float visibility=!animate?1.f:(1-std::pow(1-show,3.f))*(1-leave*leave);
  HDC desktop=GetDC(nullptr),dc=CreateCompatibleDC(desktop);void* pixels=nullptr;
  BITMAPINFO info{};auto &b=info.bmiHeader;b.biSize=sizeof(b);b.biWidth=w;b.biHeight=-h;
  b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
  HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
  bool ok=false;
  if(pixels&&image){
   HGDIOBJ old=SelectObject(dc,image);
   {
    gd::Bitmap bmp(w,h,w*4,PixelFormat32bppPARGB,(BYTE*)pixels);
    gd::Graphics g(&bmp);g.Clear(gd::Color(0,0,0,0));g.ScaleTransform(w/float(width),h/float(height));
    render(g,animate?std::min(1.f,float(elapsed)/440.f):1.f,1-t,detail,kind,theme,animate?std::fmod(elapsed*.36f,360.f):0.f);
   }
   POINT pos{x+LONG((1-visibility)*w*.45f),y},origin{};
   SIZE sz{w,h};BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(255*visibility),AC_SRC_ALPHA};
   ok=UpdateLayeredWindow(win,desktop,&pos,&sz,dc,&origin,0,&blend,ULW_ALPHA);
   SelectObject(dc,old);
  }
  if(image)DeleteObject(image);DeleteDC(dc);ReleaseDC(nullptr,desktop);
  return ok;
 }
 bool show(HMONITOR display,const wstring &subtitle,Signal event=Signal::Replay,bool animated=true,int themeId=6){
  continuing=event==Signal::Replay&&kind==Signal::Saving&&win&&IsWindowVisible(win);
  theme=themeId;
  kind=event;animate=animated;lastPaint=-1;
  if(!win){
   WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=windowProc;cls.lpszClassName=L"NeoClipToast";
   RegisterClassW(&cls);
   win=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
    cls.lpszClassName,L"",WS_POPUP,0,0,width,height,nullptr,nullptr,cls.hInstance,this);
   if(!win)return false;
   SetWindowDisplayAffinity(win,0x11);
  }
  MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoW(display,&mi))return false;
  auto &area=mi.rcWork;
  UINT dx=96,dy=96;GetDpiForMonitor(display,MDT_EFFECTIVE_DPI,&dx,&dy);
  float scale=std::min(dx/96.f,(area.right-area.left-16)/float(width));
  w=int(width*scale);h=int(height*scale);
  x=area.right-w-int(16*scale);y=area.top+int(16*scale);
  start=preciseMs();if(!continuing)entryStart=start;
  detail=subtitle;
  if(!frame())return false;
  if(!SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW))return false;
  // Window creation and the first GDI+ render may block on a cold start.
  start=preciseMs();
  if(!manual&&!SetTimer(win,tickId,16,nullptr)){ShowWindow(win,SW_HIDE);return false;}
  return true;
 }
 ~ReplayToast(){if(win)DestroyWindow(win);}
};
