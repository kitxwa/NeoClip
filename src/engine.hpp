#include "language.hpp"
#pragma once
#include "runtime.hpp"
#include "level.hpp"
#include "telemetry.hpp"
#include "interval.hpp"
#include <thread>
#include <condition_variable>
#include <array>
#include <iomanip>
#include <sstream>
using namespace api;
struct Choice {string id; wstring label; int width=0,height=0,hz=0;bool primary=false;int x=0,y=0;};
inline std::vector<Choice> choices(S type,S field){
 std::vector<Choice> rows;
 auto props=obs_get_source_properties(type);
 if(!props)return rows;
 auto p=obs_properties_get(props,field);
 for(size_t i=0;p && i<obs_property_list_item_count(p);++i){
  auto id=safe(obs_property_list_item_string(p,i));
  auto label=wide(safe(obs_property_list_item_name(p,i)));
  if(id.empty()||id=="DUMMY")continue;
  Choice item{id,label};
  if(string(field)=="monitor_id"){
   auto start=label.rfind(L": ");int x=0,y=0;
   if(start==wstring::npos || swscanf(label.c_str()+start+2,L"%dx%d @ %d,%d",&item.width,&item.height,&x,&y)!=4)continue;
   item.label=label.substr(0,start);
   item.primary=x==0&&y==0;item.x=x;item.y=y;
   MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);
   if(GetMonitorInfoW(MonitorFromPoint({x+1,y+1},MONITOR_DEFAULTTONULL),&mi)){
    DEVMODEW mode{};mode.dmSize=sizeof(mode);
    if(EnumDisplaySettingsW(mi.szDevice,ENUM_CURRENT_SETTINGS,&mode))item.hz=mode.dmDisplayFrequency;
   }
  }
  rows.push_back(item);
 }
 obs_properties_destroy(props);
 return rows;
}
inline string availableEncoder(int codec,int adapter=0){
 const char* ids[][4]={{"obs_nvenc_h264_tex","h264_texture_amf","obs_qsv11_v2","obs_x264"},{"obs_nvenc_hevc_tex","h265_texture_amf","obs_qsv11_hevc",nullptr},{"obs_nvenc_av1_tex","av1_texture_amf","obs_qsv11_av1",nullptr}};
 for(int j=0;j<4;j++){
  if(adapter && adapter!=j+1)continue;
  if(j==3&&adapter==0)continue;
  auto name=ids[std::clamp(codec,0,2)][j];if(!name)continue;
  S enc;for(size_t i=0;obs_enum_encoder_types(i,&enc);i++)if(string(enc)==name)return enc;
 }
 return "";
}
inline string stamp(){
 SYSTEMTIME t;GetLocalTime(&t);char buf[64];snprintf(buf,sizeof(buf),"%04u%02u%02u_%02u%02u%02u_%03u",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);return buf;
}
inline std::atomic<bool> debugLog=false;
// OBS 31 can fail its external NVENC probe even when the device is available.
// Only retry this diagnostic, before capture. Never restart a running encoder.
inline thread_local bool probingNvenc=false,nvProbeCrashed=false;
inline bool initNvenc(P mod){
 for(int i=0;i<3;i++){
  probingNvenc=true;nvProbeCrashed=false;
  bool ok=obs_init_module(mod);
  probingNvenc=false;
  if(ok||!nvProbeCrashed||i==2)return ok;
  if(debugLog)fprintf(stderr,"Retry NVENC probe %d\n",i+1);
  Sleep(80*(i+1));
 }
 return false;
}
inline void logger(int lvl,S fmt,va_list args,P){
 if((!debugLog&&!probingNvenc)||lvl>300)return;
 char buf[2048]{};vsnprintf(buf,sizeof(buf),fmt,args);
 if(probingNvenc&&strstr(buf,"NVENC test subprocess crashed"))nvProbeCrashed=true;
 if(!debugLog)return;
 if(lvl<=200||strstr(buf,"capture")||strstr(buf,"Capture")||strstr(buf,"method")||strstr(buf,"duplicat")||strstr(buf,"NVENC")||strstr(buf,"output '")||strstr(buf,"Output '")||strstr(buf,"frames")||strstr(buf,"mux"))fprintf(stderr,"%s\n",buf);
}
struct Core{
 bool up=false;
 void init(){
  load();base_set_log_handler(logger,nullptr);
  // No persistent plugin configuration or downloaded compatibility tables.
  auto config=path8(home()/L"offline.config");
  check(obs_startup("en-US",config.c_str(),nullptr),ncLang::pick("Ошибка запуска libobs","Could not start libobs"));up=true;
  Audio info;check(obs_reset_audio(&info),ncLang::pick("Ошибка запуска аудиосистемы","Could not start audio"));
  Video v;v.fps=15;v.w=v.bw=640;v.h=v.bh=360;check(obs_reset_video(&v)==0,ncLang::pick("Недоступен Direct3D 11","Direct3D 11 unavailable"));
  for(auto id:{"obs-outputs","obs-ffmpeg","obs-nvenc","obs-qsv11","obs-x264","win-capture","win-wasapi","image-source"}){
   bool ok=module(id,strcmp(id,"obs-nvenc")==0?initNvenc:nullptr);if(string(id)=="obs-ffmpeg"||string(id)=="win-capture")check(ok,string(ncLang::pick("Не загружен модуль ","Could not load module "))+id);
  }
  obs_post_load_modules();
 }
 ~Core(){if(up)obs_shutdown();}
};
inline string applicationName(const string &id){
 auto colon=id.rfind(':');return colon==string::npos?id:id.substr(colon+1);
}
struct Config {
 static constexpr int audioKbps=320;
 bool automaticMemory=true;
 Choice monitor;
 string window,micID="default",systemID="default";
 string encoder;
 fs::path folder;
 int preset=1;
 int fps=60, bitrate=40, seconds=180, limit=1536, height=1080, codec=0,adapter=0;
 bool byWindow=false,system=true,mic=false,cursor=true,generated=false,processAudio=false;
 int span()const{return seconds;}
 int micGain=100,systemGain=100;
 int method=0;
 bool mix=false,micMono=true,separate=true,startMuted=false;
 bool applications=false;
 std::vector<string> apps;
 int sources()const{return (system?(applications?int(apps.size()):1):0)+int(mic);}
 bool mixed()const{return mix&&sources()>1;}
 int tracks()const{return std::max(1,sources()+int(mixed()));}
 uint32_t mask(bool microphone,int slot=0)const{
  int index=microphone?sources()-1:slot;
  return (1u<<(std::max(index,0)+int(mixed())))|uint32_t(mixed());
 }
 std::vector<string> names()const{
  std::vector<string> out;
  if(mixed())out.emplace_back("Mix");
  if(system){
   if(applications){for(auto&id:apps)out.push_back(applicationName(id));}
   else out.emplace_back(processAudio&&byWindow?"Window":"System");
  }
  if(mic)out.emplace_back("Microphone");
  if(out.empty())out.emplace_back("Silence");
  return out;
 }
 int estimateMB()const{return (bitrate*1000+tracks()*audioKbps+100)*(span()+1)/8000+12;}
 std::pair<int,int> size()const{
  int w=byWindow?1920:monitor.width,h=byWindow?1080:monitor.height;
  if(!w||!h){w=1920;h=1080;}
  if(height>0){double r=double(height)/std::min(w,h);w=std::lround(w*r/2)*2;h=std::lround(h*r/2)*2;}
  return {w,h};
 }
};
#ifdef NEOCLIP_TEST_SOURCE_LOSS
inline std::atomic<bool> simulateLoss=false;
#endif
struct Capture {
 P sc=nullptr,src=nullptr,sys=nullptr,mic=nullptr,v=nullptr,buf=nullptr,rec=nullptr;
 std::array<P,6> audio{};std::array<P,3> extra{};std::array<Level,3> extraLevel;
 float desktopPeak()const{
  float peak=desktopLevel.value();for(auto&meter:extraLevel)peak=std::max(peak,meter.value());return peak;
 }
 counter::Reader reader;
 bool prepared=false; Config cfg;
 interval::Boundary lastCut;int64_t savedFrame=0;
 Media latestInfo;Level desktopLevel,micLevel;
 steady_clock::time_point since,startRec,requested;
 fs::path current,latest;
 std::atomic<bool> saved=false;
 bool saving=false;
 uint32_t firstFrame=0,firstLag=0;
 // The owner outlives Capture. Wake the worker when the muxer finishes.
 std::condition_variable* saveWake=nullptr;
 static void onSaved(P self,Call*){
  auto cap=static_cast<Capture*>(self);
  auto wake=cap->saveWake;
  cap->saved=true;
  if(wake)wake->notify_one();
 }
 bool replay()const{return buf&&obs_output_active(buf);}
 bool recording()const{return rec&&obs_output_active(rec);}
 bool live()const{return replay()||recording();}
 bool sourceReady()const{
#ifdef NEOCLIP_TEST_SOURCE_LOSS
  if(cfg.generated&&simulateLoss)return false;
#endif
  return src&&obs_source_get_width(src)>0&&obs_source_get_height(src)>0;}
 double age()const{return std::min<double>(cfg.span(),duration<double>(steady_clock::now()-since).count());}
 void attach(P out){
  check(out!=nullptr,ncLang::pick("Ошибка создания выхода","Could not create output"));
  obs_output_set_video_encoder(out,v);
  for(unsigned i=0;i<audio.size()&&audio[i];i++)obs_output_set_audio_encoder(out,audio[i],i);
 }
 P audioEncoder(int i,S name){
  Data d;d.num("bitrate",Config::audioKbps);auto e=obs_audio_encoder_create("ffmpeg_aac",name,d.p,i,nullptr);
  check(e,ncLang::pick("Нет кодировщика AAC","AAC encoder unavailable")); obs_encoder_set_audio(e,obs_get_audio());return e;
 }
 void route(P source,bool isMic,float gain,int slot=0){
  // libobs 31, OBS_SOURCE_FLAG_FORCE_MONO. Apply before routing so
  // both the isolated voice and the optional mix use the same centred input.
  constexpr uint32_t forceMono=1u<<1;
  if(isMic&&cfg.micMono)obs_source_set_flags(source,obs_source_get_flags(source)|forceMono);
  obs_source_set_audio_mixers(source,cfg.mask(isMic,slot));
  obs_source_set_volume(source,gain);
  (isMic?micLevel:slot?extraLevel[slot-1]:desktopLevel).connect(source);
  obs_set_output_source(isMic?5:1+slot,source);
 }
 P input(S kind,S label,string id,bool microphone,float gain,int slot=0){
  Data d;
  if(string(kind)=="wasapi_process_output_capture"){d.str("window",id);d.num("priority",cfg.applications?2:0);}
  else d.str("device_id",id);
  auto s=obs_source_create_private(kind,label,d.p);
  check(s,ncLang::pick("Не удалось открыть аудиоустройство","Could not open audio device"));if(microphone&&cfg.startMuted)obs_source_set_muted(s,true);route(s,microphone,gain,slot);return s;
 }
 uintmax_t validateStorage()const {
  check(!cfg.folder.empty() && cfg.folder.is_absolute(),ncLang::pick("Выберите папку для клипов","Choose a clips folder"));
  fs::create_directories(cfg.folder);
  const auto available=fs::space(cfg.folder).available;
  check(available>uint64_t(150)*1024*1024,ncLang::pick("Недостаточно места в папке клипов","Not enough space in the clips folder"));
  return available;
 }
 void prepare(const Config &conf){
  if(live())return;
  clear();cfg=conf;
  try{
   validateStorage();
   check(!cfg.byWindow||!cfg.window.empty(),ncLang::pick("Сначала выберите окно","Select a window first"));
   check(cfg.byWindow||cfg.generated||!cfg.monitor.id.empty(),ncLang::pick("Сначала выберите монитор","Select a monitor first"));
   if(cfg.encoder.empty())cfg.encoder=availableEncoder(cfg.codec,cfg.adapter);
   check(!cfg.encoder.empty(),ncLang::pick("Кодировщик недоступен. Выберите другой кодек или адаптер.","Encoder unavailable. Try another codec or adapter."));
   auto [w,h]=cfg.size();
   Video video;video.bw=video.w=w;video.bh=video.h=h;video.fps=cfg.fps;
   check(obs_reset_video(&video)==0,ncLang::pick("Ошибка видеорежима Direct3D","Direct3D video mode error"));
   prepared=true;
   if(w==1920&&h==1080)reader.start();
   Data d;
   if(cfg.generated){
    d.num("width",w);d.num("height",h);d.num("color",0xff733919);
    src=obs_source_create_private("color_source_v3","Test pattern",d.p);
   }else if(cfg.byWindow){
    d.str("window",cfg.window);d.num("method",cfg.method==1?1:2);d.num("priority",0);d.flag("cursor",cfg.cursor);d.flag("client_area",true);d.flag("capture_audio",false);d.flag("force_sdr",true);
    src=obs_source_create_private("window_capture","Window",d.p);
   }else{
    d.str("monitor_id",cfg.monitor.id);d.num("method",cfg.method);d.flag("capture_cursor",cfg.cursor);d.flag("force_sdr",true);
    src=obs_source_create_private("monitor_capture","Monitor",d.p);
   }
   check(src,ncLang::pick("Не удалось создать источник","Could not create source"));
   sc=obs_scene_create_private("NeoClip");check(sc,ncLang::pick("Не удалось создать сцену","Could not create scene"));
   auto item=obs_scene_add(sc,src);check(item,ncLang::pick("Не удалось подключить источник","Could not connect source"));
   Vec dim{float(w),float(h)};obs_sceneitem_set_bounds_type(item,2);obs_sceneitem_set_bounds(item,&dim);
   obs_set_output_source(0,obs_scene_get_source(sc));
   if(cfg.system&&cfg.applications){
    check(!cfg.apps.empty()&&cfg.apps.size()<=4,ncLang::pick("Выберите от одного до четырёх приложений в настройках звука","Select one to four apps in audio settings"));
    if(!cfg.generated){
     auto list=choices("window_capture","window");
     for(size_t j=0;j<cfg.apps.size();++j){
      auto name=applicationName(cfg.apps[j]);
      auto row=std::find_if(list.begin(),list.end(),[&](auto &v){return applicationName(v.id)==name;});
      check(row!=list.end(),ncLang::pick("Откройте ","Open ")+name+ncLang::pick(" или уберите его из дорожек в настройках звука"," or remove it from audio settings"));
      (j?extra[j-1]:sys)=input("wasapi_process_output_capture",name.c_str(),row->id,false,cfg.systemGain/100.f,int(j));
     }
    }
   }else if(!cfg.generated && cfg.system){
    bool app=cfg.processAudio&&cfg.byWindow;
    sys=input(app?"wasapi_process_output_capture":"wasapi_output_capture","Desktop",app?cfg.window:cfg.systemID,false,cfg.systemGain/100.f);
   }
   if(!cfg.generated&&cfg.mic)mic=input("wasapi_input_capture","Microphone",cfg.micID,true,cfg.micGain/100.f);
   Data enc;enc.num("bitrate",cfg.bitrate*1000);enc.num("keyint_sec",1);
   bool nv=cfg.encoder.find("nvenc")!=string::npos;
   enc.str("rate_control",nv?"cbr":"CBR");
   if(nv){
    const char*speed=cfg.preset==0?"p2":"p4";
    enc.str("preset",speed);enc.str("preset2",speed);enc.str("multipass","disabled");enc.flag("lookahead",false);enc.num("bf",0);}
   if(cfg.encoder=="obs_x264")enc.str("preset","veryfast");
   v=obs_video_encoder_create(cfg.encoder.c_str(),"Video",enc.p,nullptr);
   check(v,ncLang::pick("Не удалось создать видеокодировщик","Could not create video encoder"));obs_encoder_set_video(v,obs_get_video());
   auto names=cfg.names();
   for(int i=0;i<int(names.size());++i)audio.at(i)=audioEncoder(i,names[i].c_str());
   firstFrame=obs_get_total_frames();firstLag=obs_get_lagged_frames();
  }catch(...){clear();throw;}
 }
 void launch(P out){
  if(!obs_output_start(out))throw std::runtime_error(ncLang::pick("Не удалось запустить запись. ","Could not start recording. ")+safe(obs_output_get_last_error(out)));
 }
 static void halt(P& out){
  if(!out)return;
  if(obs_output_active(out)){
   obs_output_stop(out);
   for(int i=0;i<350&&obs_output_active(out);i++)Sleep(10);
   if(obs_output_active(out))obs_output_force_stop(out);
  }
  obs_output_release(out);out=nullptr;
 }
 void beginBuffer(const Config &c){
  if(replay())return;
  prepare(c);
  try{
   auto need=uint64_t(cfg.estimateMB());
   if(cfg.automaticMemory)cfg.limit=std::clamp(int(need*11/10+32),256,8192);
   check(need<=uint64_t(cfg.limit),ncLang::pick("Сократите длину повтора или снизьте качество видео. Проверьте дополнительные настройки.","Shorten the replay or lower video quality. Check advanced settings."));
   MEMORYSTATUSEX mem{sizeof(mem)};GlobalMemoryStatusEx(&mem);
   check(mem.ullAvailPhys/1048576>need+512,ncLang::pick("Не хватает свободной памяти. Выберите более короткий повтор или закройте другие программы.","Low memory. Shorten the replay or close other apps."));
   Data d;d.str("directory",path8(cfg.folder));d.str("format","Pending_"+stamp()+"_"+std::to_string(GetCurrentProcessId())+"_%CCYY%MM%DD_%hh%mm%ss");d.str("extension","mp4");
   d.num("max_time_sec",cfg.span()+1);d.num("max_size_mb",cfg.limit);d.flag("allow_spaces",false);
   buf=obs_output_create("replay_buffer","Replay",d.p,nullptr);
   attach(buf);saved=false;saving=false;lastCut.reset();
   signal_handler_connect(obs_output_get_signal_handler(buf),"saved",onSaved,this);
   launch(buf);since=steady_clock::now();
  }catch(...){halt(buf);if(!recording())clear();throw;}
 }
 // Activate an in-memory output before creating any file. Some sources only
 // expose dimensions after the render loop starts. Never switch source scope.
 void beginChecked(const Config&c,bool wantReplay){
  if(live()){
   check(sourceReady(),ncLang::pick("Источник не передаёт изображение","No video from source"));
   if(wantReplay)beginBuffer(c);else beginRecord(c);return;
  }
  Config warm=c;
  if(!wantReplay){warm.seconds=2;}
  for(int pass=0;pass<2;pass++){
   if(pass){if(c.method!=0)break;warm.method=c.byWindow?1:2;}
   try{
    beginBuffer(warm);
    for(int i=0;i<36&&!sourceReady();i++)Sleep(60);
    if(sourceReady()){
     since=steady_clock::now();
     if(!wantReplay){cfg.seconds=c.seconds;beginRecord(c);stopBuffer();}
     return;
    }
    clear();
   }catch(...){clear();throw;}
  }
  throw std::runtime_error(c.byWindow?ncLang::pick("Нет изображения из окна. Разверните его или выберите другое.","No video from window. Restore it or choose another."):ncLang::pick("Нет доступа к монитору. Проверьте разрешения Windows или выберите окно.","Monitor unavailable. Check Windows permissions or select a window."));
 }
 void beginRecord(const Config &c){
  if(recording())return;
  prepare(c);
  try{
   validateStorage();
   current=cfg.folder/("Recording_"+stamp()+".mp4");
   Data d;d.str("path",path8(current));d.str("muxer_settings","movflags=frag_keyframe+empty_moov+default_base_moof");
   rec=obs_output_create("ffmpeg_muxer","Recording",d.p,nullptr);attach(rec);launch(rec);startRec=steady_clock::now();
  }catch(...){halt(rec);if(!replay())clear();throw;}
 }
 // OBS names snapshots to the second. Publish a finished clip only once
 // the edit and verification have completed, with no overwrite on collision.
 string requestStamp;
 static fs::path publishReplay(const fs::path&staged,const string&time){
  for(int n=0;n<100;n++){
   auto dest=staged.parent_path()/("Replay_"+time+(n?"_"+std::to_string(n):"")+".mp4");
   if(MoveFileExW(staged.c_str(),dest.c_str(),MOVEFILE_WRITE_THROUGH))return dest;
   DWORD e=GetLastError();if(e!=ERROR_ALREADY_EXISTS&&e!=ERROR_FILE_EXISTS)break;
  }
  throw std::runtime_error(ncLang::pick("Не удалось переименовать повтор. Файл в папке клипов: ","Could not rename replay. File in clips folder: ")+path8(staged.filename()));
 }
 int requestedSpan=0;
 void save(int seconds=0){
  check(replay(),ncLang::pick("Буфер выключен","Buffer off"));check(!saving,ncLang::pick("Клип ещё сохраняется","Clip is still saving"));
  requestedSpan=seconds>0?std::min(seconds,cfg.span()):cfg.seconds;
  if(cfg.separate&&!lastCut.samples.empty())
   check(obs_output_get_total_frames(buf)-lastCut.counter>=std::max(2,cfg.fps/10),ncLang::pick("Дождитесь новых кадров","Wait for new frames"));
  check(obs_output_get_total_frames(buf)>0,ncLang::pick("Буфер заполняется","Filling buffer"));
  const auto available=validateStorage();
  auto temp=age(),tail=std::min(temp,double(requestedSpan));
  if(temp+1<requestedSpan&&(!cfg.separate||lastCut.samples.empty()))tail=0;
  if(cfg.separate&&!lastCut.samples.empty())
   tail=std::min(tail,1.+std::max(0.,double(obs_output_get_total_frames(buf)-lastCut.counter)/cfg.fps));
  auto bytes=uint64_t((temp+tail)*(cfg.bitrate*1000+cfg.tracks()*Config::audioKbps+100)*140);
  check(available>bytes+32000000,ncLang::pick("Мало места для сохранения повтора","Not enough space to save replay"));
  requestStamp=stamp();
  Call c; saved=false;savedFrame=obs_output_get_total_frames(buf);
  bool ok=proc_handler_call(obs_output_get_proc_handler(buf),"save",&c);bfree(c.data);
  check(ok,ncLang::pick("Ошибка команды сохранения","Save command failed"));saving=true;requested=steady_clock::now();
 }
 bool poll(){
  if(!saving)return false;
  if(!saved){
   if(steady_clock::now()-requested>seconds(45)){saving=false;throw std::runtime_error(ncLang::pick("Не получено подтверждение сохранения","Save not confirmed"));}
   return false;
  }
  Call d;S p=nullptr;
  proc_handler_call(obs_output_get_proc_handler(buf),"get_last_replay",&d);
  calldata_get_string(&d,"path",&p);
  latest=wide(safe(p));bfree(d.data);saving=false;
  check(!latest.empty()&&fs::is_regular_file(latest)&&fs::file_size(latest)>1024,ncLang::pick("Файл повтора не найден","Replay file not found"));
  latestInfo=verifyMp4(latest,cfg.tracks());
  if(!cfg.separate)latestInfo.seconds=interval::videoDuration(latest,latestInfo.seconds);
  auto next=cfg.separate?lastCut:interval::Boundary{};
  if(cfg.separate||latestInfo.seconds>requestedSpan+.001){
   try{latestInfo=interval::finish(latest,latestInfo,next,savedFrame,requestedSpan);}
   catch(const std::exception&e){
    latest=publishReplay(latest,requestStamp);
    throw std::runtime_error(string(ncLang::pick("Сохранён полный повтор. ","Full replay saved. "))+e.what());
   }
  }
  latest=publishReplay(latest,requestStamp);
  lastCut=std::move(next);
  return true;
 }
 void stopBuffer(){
  check(!saving,ncLang::pick("Дождитесь сохранения","Wait for saving to finish"));halt(buf);if(!rec)clear();
 }
 void stopRecord(){
  halt(rec);if(!buf)clear();
  check(fs::is_regular_file(current)&&fs::file_size(current)>1024,ncLang::pick("Проверьте файл записи","Check the recording file"));latest=current;
  latestInfo=verifyMp4(latest,cfg.tracks());
  latestInfo.seconds=interval::videoDuration(latest,latestInfo.seconds);
 }
 void clear(){
  halt(rec);halt(buf);saving=false;
  if(!prepared)return;
  reader.stop();
  desktopLevel.close();micLevel.close();
  for(auto &meter:extraLevel)meter.close();
  for(unsigned i=0;i<6;i++)obs_set_output_source(i,nullptr);
  if(sc){obs_scene_release(sc);sc=nullptr;}
  for(auto ptr:{&src,&sys,&mic})if(*ptr){obs_source_release(*ptr);*ptr=nullptr;}
  for(auto &ptr:extra)if(ptr){obs_source_release(ptr);ptr=nullptr;}
  if(v){obs_encoder_release(v);v=nullptr;}
  for(auto &ptr:audio)if(ptr){obs_encoder_release(ptr);ptr=nullptr;}
  prepared=false;
  Video idle;idle.fps=15;idle.w=idle.bw=640;idle.h=idle.bh=360;obs_reset_video(&idle);
 }
 ~Capture(){clear();}
};
