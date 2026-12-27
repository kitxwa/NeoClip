// Exercise the real button routing without touching any audio device or starting a worker.
#include "../src/paint.hpp"
#include <mmsystem.h>
static std::vector<const void*> clicks;
static BOOL fakeSound(LPCWSTR data,HMODULE,DWORD){
 if(data)clicks.push_back(data);
 return TRUE;
}
#define PlaySoundW fakeSound
#include "../src/app.cpp"
#undef PlaySoundW
int main(){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;
 if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
 int rc=0;
 try{
  App a;a.c.byWindow=true;a.c.window="fixture";a.c.uiSounds=true;a.c.cuesDuringCapture=true;
  auto reset=[&](bool record,bool replay){
   a.s.ready=a.s.source=true;a.s.record=record;a.s.buffer=replay;
   a.s.busy=a.s.waiting=a.s.saving=false;
   a.feedback.until=0;clicks.clear();
  };
  auto single=[](const void*expected){
   check(clicks.size()==1&&clicks[0]==expected,"missing, wrong or duplicate click");
  };
  reset(false,false);a.activateControl(PrefsTab);single(ui_samples::A3);
  reset(false,false);a.quickCommand(8);single(ui_samples::A3);
  int cases=0;
  for(bool toast:{false,true})for(bool sound:{false,true})
   for(bool recording:{false,true})for(bool replay:{false,true})
    for(int origin:{0,1,2})for(bool buffer:{false,true}){
     a.c.notifications=toast;a.c.sound=sound;
     reset(recording,replay);
     if(origin==0)a.activateControl(buffer?BufBtn:RecBtn);
     if(origin==1)a.quickCommand(buffer?5:1);
     if(origin==2)a.fireKey(buffer?0:2);
     if(sound&&toast){
      check(clicks.empty(),"button and notification overlap");
      a.notificationCue(buffer?(replay?Signal::BufferOff:Signal::BufferOn):
                                (recording?Signal::Recorded:Signal::Recording));
     }
     single(buffer?(replay?ui_samples::A3:ui_samples::C1):(recording?ui_samples::A3:ui_samples::B2));
     cases++;
    }
  a.c.sound=false;a.c.cuesDuringCapture=false;
  reset(false,false);a.quickCommand(5);check(clicks.empty(),"capture-only mute");
  reset(true,false);a.activateControl(PrefsTab);check(clicks.empty(),"muted tap");
  a.c.uiSounds=false;reset(false,false);a.activateControl(MainTab);check(clicks.empty(),"sound disabled");
  std::cout<<cases<<" audio routes OK, tray-independent mute OK"<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;rc=2;}
 gd::GdiplusShutdown(token);OleUninitialize();return rc;
}
