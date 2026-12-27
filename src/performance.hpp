#include "language.hpp"
#pragma once
#include "presents.hpp"
#include "motion.hpp"
#include <shellscalingapi.h>
#include <psapi.h>
namespace performance {
struct Sample{
 int second=0,render=0,game=0,missed=0,memory=0,mb=0,record=-1;
 bool gameDrop=false,captureDrop=false,lost=false,focusChanged=false;
 bool optical=false;
 ULONGLONG ms=0;
 uint32_t clockMs=0,dxgiStatus=0;
 bool dip()const{return captureDrop||gameDrop||lost;}
};
struct Session{
 std::deque<Sample> rows;
 ULONGLONG start=0,last=0,next=0;
 struct Clip{string name;int64_t end,length;};
 std::deque<Clip> clips;
 void clip(const wstring&name,ULONGLONG when,double seconds){
  if(when<start||seconds<=0||!name.starts_with(L"Replay_"))return;
  auto clean=utf(name);if(clean.find_first_of(";\r\n\"")!=string::npos)return;
  clips.push_back({clean,int64_t(when-start),std::llround(seconds*1000)});
  if(clips.size()>2048)clips.pop_front();
 }
 bool due(ULONGLONG now)const{return active&&now>=next;}
 uint32_t previous=0;
 int target=0;
 DWORD process=0;
 int highMemory=0,missed=0;
 bool active=false;
 std::deque<Sample> dips;
 void begin(ULONGLONG now,int fps,uint32_t lag){
  *this=Session{};active=true;target=fps;start=last=now;next=now+1000;previous=lag;
 }
 void add(Sample s,DWORD foreground){
  if(!s.lost)s.captureDrop=s.missed>0||(s.render>0&&s.render<target*.85);
  s.focusChanged=!rows.empty()&&process!=foreground;
  if(s.game>0&&process==foreground&&foreground&&!rows.empty()&&s.second==rows.back().second+1){
   int count=0,sum=0;
   for(auto i=rows.rbegin();i!=rows.rend()&&i->game&&i->optical==s.optical&&i->second==s.second-1-count&&count<5;++i){sum+=i->game;++count;if(i->focusChanged)break;}
   s.gameDrop=count>=2&&s.game*count<sum*.75;
  }
  process=foreground;highMemory=std::max(highMemory,s.memory);missed+=s.missed;
  if(s.dip()){
   if(!rows.empty()&&rows.back().dip()&&!dips.empty()&&dips.back().lost==s.lost&&dips.back().gameDrop==s.gameDrop&&rows.back().second+1==s.second&&!s.focusChanged){
    auto &d=dips.back();
    if(s.missed>d.missed||(s.gameDrop?s.game<d.game:s.render<d.render))d=s;
   }else dips.push_back(s);
   if(dips.size()>128)dips.pop_front();
  }
  rows.push_back(s);if(rows.size()>86400)rows.pop_front();
 }
 void record(ULONGLONG now,double fps,uint32_t lag,bool ready,double elapsed,int game,DWORD foreground,bool optical=false,DWORD status=0){
  auto count=int(lag>=previous?lag-previous:lag);
  previous=lag;
  Sample s;
  // Deadlines stay anchored to session start. Skip entire stalled seconds,
  // never backfill invented readings after a long pause.
  last=now;s.ms=now-start;s.second=std::max(0,int(s.ms/1000)-1);
  next=start+(s.ms/1000+1)*1000;s.optical=optical;s.dxgiStatus=status;
  SYSTEMTIME local{};GetLocalTime(&local);
  s.clockMs=((local.wHour*60+local.wMinute)*60+local.wSecond)*1000+local.wMilliseconds;
  s.render=ready?std::max(0,int(std::lround(fps))):0;s.missed=count;s.lost=!ready;
  s.game=game;s.record=elapsed<0?-1:std::max(0,int(elapsed)-1);
  MEMORYSTATUSEX mem{sizeof(mem)};if(GlobalMemoryStatusEx(&mem))s.memory=int(mem.dwMemoryLoad);
  PROCESS_MEMORY_COUNTERS pm{};
  if(GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm)))s.mb=int(pm.WorkingSetSize>>20);
  add(s,foreground);
 }
 void write(const fs::path&path)const{
  check(!rows.empty(),ncLang::pick("Пока нет замеров FPS","No FPS samples yet"));
  std::ostringstream data;
  data<<"\xef\xbb\xbf"<<ncLang::pick("Секунда сеанса;Секунда записи;FPS захвата;FPS игры;Пропусков;Занято ОЗУ (%);NeoClip (МБ);Просадка захвата;Просадка игры;Нет источника;Смена активного окна;Время замера;От старта (мс);Источник FPS игры;Код DXGI;Повтор;Позиция в повторе (мс)\r\n","Session second;Recording second;Capture FPS;Game FPS;Dropped;RAM used (%);NeoClip (MB);Capture dip;Game dip;No source;Focus changed;Sample time;Elapsed (ms);Game FPS source;DXGI code;Replay;Replay position (ms)\r\n");
  size_t firstClip=0;
  for(auto&s:rows){
   data<<s.second<<';';if(s.record>=0)data<<s.record;
   data<<';'<<s.render<<';';if(s.game)data<<s.game;
   data<<';'<<s.missed<<';'<<s.memory<<';'<<s.mb<<';'<<s.captureDrop<<';'<<s.gameDrop<<';'<<s.lost<<';'<<s.focusChanged<<';';
   unsigned m=s.clockMs;char time[32];
   std::snprintf(time,sizeof(time),"%02u:%02u:%02u.%03u",m/3600000,m/60000%60,m/1000%60,m%1000);
   data<<time<<';'<<s.ms<<';'<<(s.optical?"HUD":s.game?"DXGI":"")<<';';
   if(s.dxgiStatus)data<<s.dxgiStatus;
   int64_t tick=int64_t(s.ms);
   while(firstClip<clips.size()&&clips[firstClip].end<tick)++firstClip;
   string names,offsets;
   for(size_t k=firstClip;k<clips.size()&&clips[k].end-tick<=601000;++k){
    auto &cut=clips[k];auto offset=tick-cut.end+cut.length;
    if(offset<0)continue;
    if(!names.empty()){names+=" | ";offsets+=" | ";}
    names+=cut.name;offsets+=std::to_string(offset);
   }
   data<<';'<<names<<';'<<offsets<<"\r\n";
  }
  auto text=data.str();
  auto file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  check(file!=INVALID_HANDLE_VALUE,ncLang::pick("Не удалось создать отчёт","Could not create report"));
  DWORD n=0;bool ok=WriteFile(file,text.data(),DWORD(text.size()),&n,nullptr)&&n==text.size();
  CloseHandle(file);if(!ok)DeleteFileW(path.c_str());
  check(ok,ncLang::pick("Ошибка записи отчёта","Could not write report"));
 }
};
inline void chart(Canvas&p,const Session&session,float x,float y,float w,float h,bool game,int length,int commonPeak=0){
 auto&rows=session.rows;
 if(rows.empty())return;
 int first=std::max(0,int(rows.size())-length),peak=commonPeak?commonPeak:game?1:std::max(1,session.target);
 auto val=[game](const Sample&s){return game?s.game:s.render;};
 for(int i=first;i<int(rows.size());i++)peak=std::max(peak,val(rows[i]));
 float dx=w/(length-1),prev=0;
 bool started=false;
 for(int i=first;i<int(rows.size());i++){
  const auto&s=rows[i];int fps=val(s);
  bool bad=game?s.gameDrop:s.captureDrop||s.lost;
  if((game&&s.focusChanged)||(i>0&&rows[i-1].second+1!=s.second))started=false;
  if(game&&!fps){started=false;continue;}
  if(rows.back().second-s.second>=length){started=false;continue;}
  float px=x+w-dx*(rows.back().second-s.second),py=y+h-h*fps/float(std::max(1,peak));
  DWORD color=bad?red:game?green:accent;
  if(started)p.line(px-dx,prev,px,py,color,1.9f);
  if(bad||i+1==int(rows.size())){p.glow(px,py,9,9,color,.33f);p.circle(px,py,2.7f,color);}
  prev=py;started=true;
 }
}
struct Hud{
 static constexpr int width=192,height=70;
 HWND window=nullptr;ULONGLONG shown=0,lastPaint=0,preview=0;
 static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
  if(m==WM_NCHITTEST)return HTTRANSPARENT;
  if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  return DefWindowProcW(w,m,a,b);
 }
 // 0 = game + capture, 1 = game only, 2 = capture only
 static void draw(Canvas&p,const Session&session,bool example,float pulse,int mode=0,int x=0,int y=0){
  Sample row=session.rows.empty()?Sample{}:session.rows.back();
  auto value=[&](bool game){return example?(game?144:session.target):(game?row.game:row.render);};
  auto ink=[&](bool game){return game?(value(true)?green:muted):(!example&&(row.captureDrop||row.lost)?red:accent);};
  auto color=ink(mode!=2);
  p.fade(x+6,y+7,180,56,13,tint(rail,color,.115f),bg,30);
  p.rect(x+6,y+7,180,56,13,0,opacity(color,.44f));
  auto column=[&](int cx,bool game){
   auto hue=ink(game);int n=value(game);
   p.txt(n?num(n):L"—",cx,y+11,82,28,21,white,1,true);
   p.txt(game?ncLang::pick(L"ИГРА",L"GAME"):ncLang::pick(L"ЗАХВАТ",L"CAPTURE"),cx,y+38,82,17,11,hue,1,true);
  };
  if(!mode){
   column(x+11,true);column(x+99,false);p.line(x+96,y+18,x+96,y+52,border);
  }else{
   int n=value(mode==1);
   p.glow(x+24,y+35,15,18,color,.21f+.16f*pulse);
   p.circle(x+24,y+35,3.8f,color);
   p.txt(n?num(n):L"—",x+36,y+9,69,51,26,white,1,true);
   p.txt(mode==1?ncLang::pick(L"ИГРА",L"GAME"):ncLang::pick(L"ЗАХВАТ",L"CAPTURE"),x+105,y+12,72,23,12,color,1,true);
   p.txt(L"FPS",x+105,y+33,72,22,12,muted,1,true);
  }
  if(example&&!x&&!y){
   p.rect(67,0,58,14,6,rail,opacity(color,.42f));
   p.txt(ncLang::pick(L"ПРИМЕР",L"SAMPLE"),67,0,58,14,9,white,1,true);
  }
 }
 HDC dc=nullptr;HBITMAP image=nullptr;HGDIOBJ original=nullptr;
 int cachedW=0,cachedH=0;void*raw=nullptr;
 HMONITOR displayLast=nullptr;int cornerLast=-1,modeLast=-1;
 bool exampleLast=false,toastLast=false,settled=false;
 ULONGLONG sampleLast=0;unsigned paints=0;
 void release(){
  if(original)SelectObject(dc,original);
  if(image)DeleteObject(image);if(dc)DeleteDC(dc);
  image=nullptr;dc=nullptr;raw=original=nullptr;
 }
 bool allocate(int w,int h){
  if(raw&&cachedW==w&&cachedH==h)return true;
  release();
  BITMAPINFO info{};auto&b=info.bmiHeader;b.biSize=sizeof(b);b.biWidth=w;b.biHeight=-h;
  b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
  dc=CreateCompatibleDC(nullptr);
  if(dc)image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&raw,nullptr,0);
  if(!dc||!image||!raw){release();return false;}
  original=SelectObject(dc,image);cachedW=w;cachedH=h;return true;
 }
 void hide(){if(window&&IsWindowVisible(window))ShowWindow(window,SW_HIDE);shown=0;}
 void update(HMONITOR display,int corner,const Session&session,ULONGLONG now,bool example,bool animate,bool toast,int mode=0){
  if(!window){
   WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=proc;cls.lpszClassName=L"NeoClipFPS";RegisterClassW(&cls);
   window=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"",WS_POPUP,0,0,width,height,nullptr,nullptr,cls.hInstance,this);
   if(!window)return;
   SetWindowDisplayAffinity(window,0x11);
  }
  MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoW(display,&mi)){hide();return;}
  if(!shown){shown=now;settled=false;}
  if(settled&&sampleLast==session.last&&display==displayLast&&cornerLast==corner&&mode==modeLast&&
     toast==toastLast&&exampleLast==example&&now-lastPaint<1500)return;
  if(!settled&&now-lastPaint<12)return;
  lastPaint=now;
  auto t=animate?std::min(1.f,(now-shown+70)/425.f):1.f;t=1-(1-t)*(1-t)*(1-t);
  UINT dpi=96,dy=96;GetDpiForMonitor(display,MDT_EFFECTIVE_DPI,&dpi,&dy);
  float scale=dpi/96.f;int w=int(width*scale),h=int(height*scale),gap=int(14*scale);
  auto r=mi.rcWork;
  POINT pos{corner&1?r.right-w-gap:r.left+gap,corner&2?r.bottom-gap-h:r.top+gap};
  if(corner==1)pos.y+=int((toast?108:mode!=2?17:0)*scale);
  pos.y+=LONG((corner&2?12:-12)*(1-t)*scale);
  if(!allocate(w,h))return;
  {
   gd::Bitmap bmp(w,h,w*4,PixelFormat32bppPARGB,(BYTE*)raw);
   gd::Graphics g(&bmp);g.Clear(gd::Color(0,0,0,0));g.ScaleTransform(scale,scale);Canvas p(g);
   draw(p,session,example,.5f+.5f*sinf(t*3.141593f),mode);
  }
  POINT origin{};SIZE size{w,h};BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(t*255),AC_SRC_ALPHA};
  if(UpdateLayeredWindow(window,nullptr,&pos,&size,dc,&origin,0,&blend,ULW_ALPHA)){
   ++paints;if(!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
   sampleLast=session.last;displayLast=display;cornerLast=corner;modeLast=mode;
   toastLast=toast;exampleLast=example;settled=t>=1;
  }
 }
 ~Hud(){release();if(window)DestroyWindow(window);}
};
}
