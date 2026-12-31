#include "language.hpp"
#pragma once
#include "studio.hpp"
#include "signal.hpp"
#include <condition_variable>
#include <deque>
struct State {
 fs::path recordingPath;
 bool ready=false,busy=false,buffer=false,waiting=false,record=false,saving=false,source=false,muted=false;
 double fps=0,age=0,elapsed=0,uptime=0;
 float desktopDb=-100,voiceDb=-100;bool micQuiet=false;int audioCount=0;unsigned quiet=0;
 uint32_t lag=0,frames=0;
 int method=0;wstring status;string encoder;fs::path last;
};
enum Job { ToggleBuffer=1, SaveClip, ToggleRecording, ToggleMic, CloseApp, SetGain };
constexpr UINT RESULT=WM_APP+10,FINISH=WM_APP+11;
struct Notice{wstring message;bool problem;Media replay{};Signal signal=Signal::Text;ULONGLONG requested=0;};
class Worker {
 HWND h;std::mutex mu;std::condition_variable cv;std::deque<std::pair<Job,Config>> tasks;
 std::thread thread; State shared;bool exiting=false;
 void announce(wstring s,bool err=false,Media media={},Signal kind=Signal::Text,ULONGLONG requested=0){
  auto p=new Notice{s,err,media,kind,requested};if(!PostMessageW(h,RESULT,0,(LPARAM)p))delete p;
 }
 void publish(const State &s){
  std::lock_guard lock(mu);shared=s;
  // A poll can finish after the UI enqueued another capture command.
  shared.saving|=std::any_of(tasks.begin(),tasks.end(),[](auto&v){return v.first==SaveClip;});
  shared.busy|=std::any_of(tasks.begin(),tasks.end(),[](auto&v){return v.first!=SetGain;});
 }
 void run(){
  try{
   Core core;core.init();
   Capture cap;cap.saveWake=&cv;State st;st.ready=true;publish(st);
   steady_clock::time_point start{},lost{};bool quitting=false,attempted=false;
   steady_clock::time_point advancing{},nextTry{};int encoded=-1;
   bool requested=false;Config resume;ULONGLONG saveTime=0;
   auto disconnected=[&](wstring reason){
    bool wasRecording=cap.rec!=nullptr;
    if(wasRecording){
     try{cap.stopRecord();studio::remember(cap.latest,cap.cfg.names());st.last=cap.latest;st.audioCount=cap.latestInfo.audio;}
     catch(...){reason+=ncLang::pick(L" Проверьте файл записи.",L" Check the recording file.");}
    }
    bool interrupted=cap.saving;
    cap.clear();encoded=-1;lost={};
    if(wasRecording)reason+=ncLang::pick(L" Запись остановлена.",L" Recording stopped.");
    if(requested){
     nextTry=steady_clock::now()+seconds(3);
     reason+=ncLang::pick(L" Повтор включён, жду источник.",L" Replay on, waiting for source.");
    }
    announce(reason,true,{},interrupted?Signal::ReplayFailed:Signal::Text);
   };
   while(true){
    std::pair<Job,Config> task{};
    {
     std::unique_lock lock(mu);
     auto ready=[&]{return !tasks.empty()||(cap.saving&&cap.saved.load());};
     if(!cap.live()&&!requested&&!quitting)cv.wait(lock,ready);
     else cv.wait_for(lock,milliseconds(cap.saving?55:background?185:90),ready);
     if(!tasks.empty()){task=tasks.front();tasks.pop_front();if(task.first!=SetGain)shared.busy=true;}
    }
    try{
     if(task.first==CloseApp)quitting=true;
     try{if(cap.poll()){studio::remember(cap.latest,cap.cfg.names());st.last=cap.latest;st.audioCount=cap.latestInfo.audio;announce(st.last.filename().wstring(),false,cap.latestInfo,Signal::Replay,saveTime);}}
     catch(const std::exception&e){announce(wide(e.what()),true,{},Signal::ReplayFailed);}
     if(quitting&&!cap.saving){
      if(cap.recording()){cap.stopRecord();studio::remember(cap.latest,cap.cfg.names());}
      cap.clear();break;
     }
     const auto &c=task.second;
     if(requested&&!cap.replay()&&!cap.buf){
      if(task.first==ToggleBuffer){requested=false;task.first=Job{};announce(ncLang::pick(L"Повтор выключен",L"Replay off"),false,{},Signal::BufferOff);}
      else if(task.first!=Job{})throw std::runtime_error(ncLang::pick("Дождитесь восстановления источника или выключите повтор","Wait for the source or turn off replay"));
      else if(!quitting&&steady_clock::now()>=nextTry){
       try{
        // Never widen a window capture to a monitor, or select a different device.
        if(!resume.generated){
         auto rows=resume.byWindow?choices("window_capture","window"):choices("monitor_capture","monitor_id");
         auto row=std::find_if(rows.begin(),rows.end(),[&](auto& r){return r.id==(resume.byWindow?resume.window:resume.monitor.id);});
         check(row!=rows.end(),ncLang::pick("Источник недоступен","Source unavailable"));
         if(!resume.byWindow)resume.monitor=*row;
        }
        resume.startMuted=st.muted;
        cap.beginChecked(resume,true);encoded=-1;advancing=steady_clock::now();lost={};attempted=false;
       }catch(const std::exception&){nextTry=steady_clock::now()+seconds(5);}
      }
     }
     if(task.first==ToggleBuffer||task.first==ToggleRecording){
      bool replay=task.first==ToggleBuffer;
      if(replay&&requested){cap.stopBuffer();requested=false;announce(ncLang::pick(L"Повтор выключен",L"Replay off"),false,{},Signal::BufferOff);}
      else if(!replay&&cap.recording()){cap.stopRecord();studio::remember(cap.latest,cap.cfg.names());st.last=cap.latest;st.audioCount=cap.latestInfo.audio;announce(st.last.filename().wstring(),false,cap.latestInfo,Signal::Recorded);}
      else{
       if(!cap.live()){
        attempted=false;st.muted=false;lost={};
        if(c.byWindow){
         auto rows=choices("window_capture","window");
         check(std::any_of(rows.begin(),rows.end(),[&](auto &v){return v.id==c.window;}),ncLang::pick("Выберите открытое окно","Choose an open window"));
        }
       }
       cap.beginChecked(c,replay);
       if(replay){requested=true;resume=c;}
       auto kind=replay?Signal::BufferOn:Signal::Recording;announce(caption(kind),false,{},kind);
       encoded=-1;advancing=steady_clock::now();
       start=steady_clock::now();
      }
     }
     if(task.first==SaveClip){
      check(cap.sourceReady(),ncLang::pick("Источник пока не передаёт изображение","No video from source yet"));
      auto when=GetTickCount64();cap.save();saveTime=when;
     }
     if(task.first==SetGain&&cap.live()){
      if(cap.sys)obs_source_set_volume(cap.sys,c.systemGain/100.f);
      for(auto e:cap.extra)if(e)obs_source_set_volume(e,c.systemGain/100.f);
      if(cap.mic)obs_source_set_volume(cap.mic,c.micGain/100.f);
      resume.systemGain=cap.cfg.systemGain=c.systemGain;resume.micGain=cap.cfg.micGain=c.micGain;
     }
     if(task.first==ToggleMic){
      check(cap.mic,ncLang::pick("Включите микрофон перед стартом","Enable the microphone before starting"));st.muted=!st.muted;
      obs_source_set_muted(cap.mic,st.muted);auto kind=st.muted?Signal::MicOff:Signal::MicOn;announce(caption(kind),false,{},kind);
     }
     if(cap.rec&&!cap.recording()){
      Capture::halt(cap.rec);if(!cap.buf)cap.clear();
      announce(ncLang::pick(L"Запись прервана. Проверьте место на диске.",L"Recording interrupted. Check disk space."),true);
     }
     if(cap.buf&&!cap.replay())disconnected(ncLang::pick(L"Буфер прерван.",L"Buffer interrupted."));
     if(cap.live()){
      auto now=steady_clock::now();
      int frames=obs_output_get_total_frames(cap.recording()?cap.rec:cap.buf);
      if(frames!=encoded){advancing=now;encoded=frames;}
      else if(now-advancing>seconds(5)&&!cap.saving)disconnected(ncLang::pick(L"Кодировщик не выдаёт кадры.",L"Encoder is not producing frames."));
      if(cap.sourceReady()){
       lost={};
       if(!st.source&&st.waiting)announce(ncLang::pick(L"Захват возобновлён",L"Capture resumed"));
      }else if(cap.live()&&!cap.saving){
       if(!lost.time_since_epoch().count())lost=now;
       if(now-lost>milliseconds(2600) && !attempted && cap.cfg.method==0){
        Data settings;settings.num("method",cap.cfg.byWindow?1:2);
        obs_source_update(cap.src,settings.p);
        cap.cfg.method=cap.cfg.byWindow?1:2;attempted=true;lost=now;
       }else if(now-lost>seconds(6)){
        disconnected(ncLang::pick(L"Нет изображения.",L"No video."));
       }
      }
      if(cap.recording()&&now-start>seconds(3)){
       start=now;std::error_code ec;
       auto space=fs::space(cap.cfg.folder,ec);
       if(ec||space.available<150ull*1024*1024){cap.stopRecord();throw std::runtime_error(ncLang::pick("Запись остановлена. Проверьте свободное место","Recording stopped. Check disk space"));}
      }
     }
    }catch(const std::exception&e){announce(wide(e.what()),true,{},task.first==SaveClip?Signal::ReplayFailed:Signal::Text);}
    st.buffer=requested;st.waiting=requested&&!cap.replay();st.record=cap.recording();st.recordingPath=st.record?cap.current:fs::path{};st.saving=cap.saving;
    st.busy=quitting;st.source=cap.sourceReady();st.encoder=cap.cfg.encoder;st.method=cap.cfg.method;
    st.age=cap.replay()?cap.age():0;
    st.uptime=cap.replay()?duration<double>(steady_clock::now()-cap.since).count():0;
    st.desktopDb=cap.desktopPeak();st.voiceDb=st.muted?-100.f:cap.micLevel.value();
    st.quiet=0;
    if(cap.live()&&cap.cfg.system&&std::max(st.uptime,st.elapsed)>12){
     for(unsigned j=0;j<(cap.cfg.applications?cap.cfg.apps.size():1);++j)
      if(GetTickCount64()-(j?cap.extraLevel[j-1]:cap.desktopLevel).signal.load()>12000)st.quiet|=1u<<j;
    }
    st.micQuiet=cap.live()&&cap.cfg.mic&&!st.muted&&std::max(st.uptime,st.elapsed)>8&&
                GetTickCount64()-cap.micLevel.signal.load()>8000;
    st.elapsed=st.record?duration<double>(steady_clock::now()-cap.startRec).count():0;
    st.fps=cap.live()?obs_get_active_fps():0;
    if(cap.live()){st.frames=obs_get_total_frames()-cap.firstFrame;st.lag=obs_get_lagged_frames()-cap.firstLag;}
    publish(st);
   }
  }catch(const std::exception&e){
   State st;st.status=wide(e.what());publish(st);announce(st.status,true,{},Signal::ReplayFailed);
   std::unique_lock lock(mu);cv.wait(lock,[&]{return exiting;});
  }
  PostMessageW(h,FINISH,0,0);
 }
public:
 std::atomic<bool> background{false};
 void open(HWND wnd){h=wnd;thread=std::thread([this]{run();});}
 State snapshot(){std::lock_guard lock(mu);return shared;}
 bool send(Job job,const Config&c){
  std::lock_guard lock(mu);if(exiting)return false;
  if(job==CloseApp)exiting=true;
  else if(!shared.ready)return false;
  else if(job==SetGain){
   // A volume drag must not consume the next record or save shortcut.
   if(!tasks.empty()&&tasks.back().first==SetGain){tasks.back().second=c;return true;}
  }else if(job==SaveClip){
   if(!shared.buffer||shared.waiting||shared.saving)return false;
  }else if(shared.busy)return false;
  tasks.emplace_back(job,c);
  if(job==SaveClip)shared.saving=true;
  if(job!=SetGain)shared.busy=true;
  cv.notify_one();return true;
 }
 ~Worker(){if(thread.joinable()){send(CloseApp,{});thread.join();}}
};
