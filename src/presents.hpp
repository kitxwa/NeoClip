#pragma once
#include "runtime.hpp"
#include <evntrace.h>
#include <evntcons.h>
#include <deque>
#include <thread>
#include <cmath>
#include <array>
#include <condition_variable>
#include "telemetry.hpp"

namespace performance {
// Count DXGI Present calls from one foreground process only. No hooks, input
// events, ETL files, elevated restarts or attempts to change Windows policy.
struct Presents {
 static constexpr GUID dxgi={0xca11c036,0x0102,0x4a2d,{0xa6,0xad,0xf0,0x3c,0xfe,0xd5,0xd3,0xc9}};
 struct Properties{EVENT_TRACE_PROPERTIES p;wchar_t id[128];} props{};
 std::wstring name;
 TRACEHANDLE session=0,stream=INVALID_PROCESSTRACE_HANDLE;
 DWORD pid=0;ULONG error=0;
 std::thread consumer;
 struct Chain{uint64_t id=0;std::deque<int64_t> times;};
 std::array<Chain,8> chains;
 std::mutex guard;
 LARGE_INTEGER hz{};
 Presents(){QueryPerformanceFrequency(&hz);}
 void push(uint64_t chain,int64_t stamp){
  std::lock_guard lock(guard);
  auto slot=&chains[0];
  for(auto&c:chains){
   if(c.id==chain||c.times.empty()){slot=&c;break;}
   if(c.times.back()<slot->times.back())slot=&c;
  }
  if(slot->id!=chain){slot->times.clear();slot->id=chain;}
  if(!slot->times.empty()&&stamp<=slot->times.back())return;
  slot->times.push_back(stamp);
  while(slot->times.size()>2048||slot->times.front()<stamp-hz.QuadPart)slot->times.pop_front();
 }
 static void WINAPI event(EVENT_RECORD*r){
  auto self=static_cast<Presents*>(r->UserContext);
  if(!self||r->EventHeader.ProcessId!=self->pid||r->EventHeader.EventDescriptor.Id!=42||
      !IsEqualGUID(r->EventHeader.ProviderId,dxgi))return;
  unsigned ptr=(r->EventHeader.Flags&EVENT_HEADER_FLAG_32_BIT_HEADER)?4:8;
  if(r->UserDataLength<ptr+4)return;
  auto bytes=static_cast<const unsigned char*>(r->UserData);
  if(bytes[ptr]&1)return; // DXGI_PRESENT_TEST
  uint64_t chain=0;memcpy(&chain,bytes,ptr);
  try{self->push(chain,r->EventHeader.TimeStamp.QuadPart);}catch(...){}
 }
 int rate(){
  std::lock_guard lock(guard);
  LARGE_INTEGER now;QueryPerformanceCounter(&now);
  int best=0;
  for(auto&chain:chains){
   auto&t=chain.times;
   if(t.size()<3||now.QuadPart-t.back()>hz.QuadPart*18/10||t.back()-t.front()<hz.QuadPart/3)continue;
   int value=int(std::lround((t.size()-1)*double(hz.QuadPart)/(t.back()-t.front())));
   if(value<=2000)best=std::max(best,value);
  }
  return best;
 }
 void stop(){
  if(session){ControlTraceW(session,nullptr,&props.p,EVENT_TRACE_CONTROL_STOP);session=0;}
  if(stream!=INVALID_PROCESSTRACE_HANDLE){CloseTrace(stream);stream=INVALID_PROCESSTRACE_HANDLE;}
  if(consumer.joinable())consumer.join();
  pid=0;std::lock_guard reset(guard);for(auto&c:chains)c.times.clear();
 }
 void start(DWORD target){
  if(!target||target==pid||error==ERROR_ACCESS_DENIED)return;
  stop();pid=target;props={};
  auto &p=props.p;p.Wnode.BufferSize=sizeof(props);p.Wnode.Flags=WNODE_FLAG_TRACED_GUID;
  p.Wnode.ClientContext=1;p.LogFileMode=EVENT_TRACE_REAL_TIME_MODE;p.FlushTimer=1;
  p.BufferSize=16;p.LoggerNameOffset=offsetof(Properties,id);
  name=L"NeoClipFPS-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
  TRACEHANDLE handle{};
  error=StartTraceW(&handle,name.c_str(),&p);
  if(error!=ERROR_SUCCESS){pid=0;return;}
  session=handle;
  // EVENT_FILTER_TYPE_PID, EVENT_FILTER_TYPE_EVENT_ID (Windows 10+).
  struct Events{BYTE include,reserved;USHORT count,id;} ids{1,0,1,42};
  EVENT_FILTER_DESCRIPTOR filter[]={{ULONGLONG(&pid),sizeof(pid),0x80000004u},{ULONGLONG(&ids),sizeof(ids),0x80000200u}};
  ENABLE_TRACE_PARAMETERS params{};params.Version=2;params.EnableFilterDesc=filter;params.FilterDescCount=2;
  error=EnableTraceEx2(session,&dxgi,EVENT_CONTROL_CODE_ENABLE_PROVIDER,TRACE_LEVEL_VERBOSE,0,0,0,&params);
  if(error!=ERROR_SUCCESS){stop();return;}
  EVENT_TRACE_LOGFILEW log{};log.LoggerName=name.data();log.Context=this;
  log.ProcessTraceMode=PROCESS_TRACE_MODE_REAL_TIME|PROCESS_TRACE_MODE_EVENT_RECORD|PROCESS_TRACE_MODE_RAW_TIMESTAMP;
  log.EventRecordCallback=event;stream=OpenTraceW(&log);
  if(stream==INVALID_PROCESSTRACE_HANDLE){error=GetLastError();stop();return;}
  try{consumer=std::thread([reader=stream]()mutable{ProcessTrace(&reader,1,nullptr,nullptr);});}
  catch(...){error=ERROR_NOT_ENOUGH_MEMORY;stop();}
 }
 ~Presents(){stop();}
};
// StartTrace/ControlTrace may block. Serialize them away from both the
// window procedure and the OBS render thread. Never restart on every tick.
struct Monitor {
 Presents trace;
 std::mutex lock;
 std::condition_variable changed;
 std::thread control;
 DWORD desired=0;
 bool quit=false;
 std::atomic<DWORD> running{0},error{0};
 std::atomic<bool> cs2{false};
 static bool isCS2(DWORD pid){
  auto process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  if(!process)return false;
  wchar_t file[2048]{};DWORD len=2048;
  auto ok=QueryFullProcessImageNameW(process,0,file,&len);CloseHandle(process);
  auto name=wcsrchr(file,L'\\');
  return ok&&name&&_wcsicmp(name+1,L"cs2.exe")==0;
 }
 void run(){
  DWORD done=0;
  for(;;){
   DWORD id;
   {
    std::unique_lock guard(lock);
    changed.wait(guard,[&]{return quit||done!=desired;});
    if(quit)break;
    id=desired;
   }
   running=0;trace.stop();done=id;
   cs2=id&&isCS2(id);
   if(id)trace.start(id);
   error=trace.error;running=id;
  }
  trace.stop();
 }
 void select(DWORD id){
  if(id==desired)return;
  counter::feed.target(0);
  {
   std::lock_guard guard(lock);
   if(!control.joinable()){
    try{control=std::thread([this]{run();});}
    catch(...){error=ERROR_NOT_ENOUGH_MEMORY;return;}
   }
   desired=id;
  }
  changed.notify_one();
 }
 int rate(DWORD pid,ULONGLONG now,bool& optical){
  optical=false;
  if(!pid||running.load()!=pid||desired!=pid)return 0;
  int fps=error?0:trace.rate();
  if(!fps&&cs2){
   counter::feed.target(pid);
   fps=counter::feed.latest(pid,now);optical=fps>0;
  }else counter::feed.target(0);
  return fps;
 }
 ~Monitor(){
  counter::feed.target(0);
  {std::lock_guard guard(lock);quit=true;}
  changed.notify_one();
  if(control.joinable())control.join();
 }
};
inline DWORD foregroundTarget(HMONITOR display,const string& selected={}){
 auto window=GetForegroundWindow();
 if(!window||window==GetShellWindow()||IsIconic(window)||MonitorFromWindow(window,MONITOR_DEFAULTTONULL)!=display)return 0;
 DWORD process=0;GetWindowThreadProcessId(window,&process);
 if(!process||process==GetCurrentProcessId())return 0;
 if(!selected.empty()){
  auto proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,process);
  if(!proc)return 0;
  wchar_t path[2048]{};DWORD len=2048;
  auto ok=QueryFullProcessImageNameW(proc,0,path,&len);CloseHandle(proc);
  auto name=wcsrchr(path,L'\\');
  if(!ok||!name||_wcsicmp(name+1,wide(selected).c_str()))return 0;
  return process;
 }
 RECT r{};MONITORINFO info{sizeof(info)};
 if(!GetWindowRect(window,&r)||!GetMonitorInfoW(display,&info))return 0;
 auto&m=info.rcMonitor;
 if((r.right-r.left)*10<(m.right-m.left)*9||(r.bottom-r.top)*10<(m.bottom-m.top)*9)return 0;
 return process;
}
}
