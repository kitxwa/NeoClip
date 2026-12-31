// Real worker and toast renderer, synthetic frames. Keep the layered window
// hidden: exercise its first frame without showing UI or registering shortcuts.
#include "../src/worker.hpp"
#include "../src/paint.hpp"
#include "../src/motion.hpp"
#include <shellscalingapi.h>
static int shows=0;
static bool shown=false;
static BOOL noShow(HWND win,HWND,int,int,int,int,UINT flags){
 if(!(flags&SWP_NOACTIVATE)||IsWindowVisible(win))return FALSE;
 ++shows;shown=true;return TRUE;
}
#define SetWindowPos noShow
#define IsWindowVisible(handle) (shown)
#define ShowWindow(handle,cmd) (shown=false)
#include "../src/toast.hpp"
#undef SetWindowPos
#undef IsWindowVisible
#undef ShowWindow
#include "../src/app.cpp"
int main(int argc,char**){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;
 if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
 int rc=0;
 try{
  App a;
  a.h=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
  check(a.h!=nullptr,"no message window");
  a.testing=true;a.toast.manual=true;a.motion.allowed=true;
  a.c.generated=true;a.c.mic=true;a.c.sound=false;a.c.theme=5;a.c.seconds=argc>1?180:4;
  a.c.folder=(home()/L"../../../build"/(L"toast-"+num(GetCurrentProcessId()))).lexically_normal();
  check(fs::create_directory(a.c.folder),"fixture already exists");
  a.c.file=a.c.folder/L"test.ini";
  a.worker.open(a.h);
  int completed=0;
  auto until=[&](auto condition,int ms=12000){
   auto start=preciseMs();
   while(preciseMs()-start<ms){
    MSG msg;
    while(PeekMessage(&msg,a.h,RESULT,RESULT,PM_REMOVE)){
     std::unique_ptr<Notice> n((Notice*)msg.lParam);
     check(!n->problem,utf(n->message));
     if(n->signal==Signal::Replay)++completed;
     a.savedNotice(*n);
    }
    a.s=a.worker.snapshot();if(!a.s.busy&&condition())return;
    Sleep(4);
   }
   throw std::runtime_error("timeout");
  };
  until([&]{return a.s.ready;});
  a.handle(WM_HOTKEY,11,0);check(!shown,"buffer off");
  a.command(ToggleBuffer);
  until([&]{return a.s.source&&a.s.buffer&&a.s.uptime>a.c.seconds+.3;},a.c.seconds*1000+12000);
  auto save=[&](int action){
   auto prev=a.s.last;int count=completed;
   int before=shows;double start=preciseMs();
   if(!action)a.handle(WM_HOTKEY,11,0);
   else if(action==1)a.quickCommand(0);
   else a.click(SaveBtn);
   double elapsed=preciseMs()-start;
   check(a.s.saving&&a.message==caption(Signal::Saving),"no immediate acknowledgment");
   check(a.s.last==prev,"premature publication");
   if(a.c.notifications){
    check(shows==before+1&&a.toast.kind==Signal::Saving&&a.toast.theme==5,"wrong pending frame");
    check(!IsWindowVisible(a.toast.win)&&a.toast.detail==saveDetails(0,60,2),"preview");
   }else check(shows==before,"disabled alerts");
   check(!a.worker.send(SaveClip,a.c),"accepted duplicate");
   until([&]{return completed>count&&!a.s.saving&&a.s.last!=prev;});
   double saved=preciseMs()-start;
   auto file=a.s.last;
   auto info=verifyMp4(file,2);auto duration=interval::videoDuration(file,info.seconds);
   check(a.s.buffer&&duration>0&&duration<=a.c.seconds+.05&&a.s.audioCount==2,"bad clip");
   check(a.message.find(caption(Signal::Replay))!=wstring::npos,"no success");
   if(a.c.notifications){
    check(a.toast.kind==Signal::Replay&&a.toast.continuing&&a.toast.theme==5&&shows==before+2,"duplicate or missing transition");
    check(a.toast.detail==saveDetails(duration,60,2),"duration");
   }else check(shows==before,"unexpected success overlay");
   std::cout<<"action "<<action<<" first frame ms "<<elapsed<<" file ready ms "<<saved<<" length "<<duration<<" s, bytes "<<fs::file_size(file)<<std::endl;
  };
  std::cout<<"Input "<<a.c.height<<"p "<<a.c.fps<<" FPS "<<a.c.bitrate<<" Mbps"<<std::endl;
  save(0);auto first=a.s.last;auto bytes=fs::file_size(first);
  a.command(ToggleRecording);until([&]{return a.s.record&&a.s.elapsed>1.3;});
  ncLang::english=true;a.motion.allowed=false;save(1);
  check(a.s.record&&a.s.buffer&&fs::file_size(first)==bytes,"interrupted recording or changed first clip");
  a.command(ToggleRecording);until([&]{return !a.s.record&&a.s.buffer;});
  a.c.notifications=false;Sleep(950);save(2);
  a.c.notifications=true;
  a.statusNotice(Signal::Saving);
  a.toast.start-=4500;check(a.toast.frame()&&shown,"slow disk");
  a.savedNotice({L"test",true,{},Signal::ReplayFailed});
  check(!shown&&a.problem&&a.message==L"test","pending not cleared on failure");
  check(completed==3,"wrong number of clips");
  a.worker.send(CloseApp,a.c);
  KillTimer(a.h,1);DestroyWindow(a.h);
  std::cout<<"Replay notifications OK"<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;rc=2;}
 gd::GdiplusShutdown(token);OleUninitialize();return rc;
}
