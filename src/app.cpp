#include "language.hpp"
#include "worker.hpp"
#include "recycle.hpp"
#include "instance.hpp"
#include "library.hpp"
#include "player.hpp"
#include "paint.hpp"
#include "preferences.hpp"
#include "toast.hpp"
#include "handoff.hpp"
#include "performance.hpp"
#include "motion.hpp"
#include "preview.hpp"
#include "feedback.hpp"
#include <commdlg.h>
#include <windowsx.h>
#include <psapi.h>
#include <functional>
constexpr int W=1200,H=686;
constexpr UINT TrayMsg=WM_APP+33;
enum UI {MainTab=100,FilesTab,PrefsTab,ReplayPage,SeparateBtn,MixBtn,TestToast,QuickBtn,MinBtn,ExitBtn,BufBtn,SaveBtn,RecBtn,MonBtn,WinBtn,SourceBtn,DurBtn,ResBtn,FpsBtn,SystemBtn,MicBtn,OpenFolder,Codecs,Adapters,Quality,Limit,Method,Cursor,FolderBtn,Sound,Alerts,InputID,OutputID,MicVol,OutVol,OnlyWindow,CopyStats,RefreshFiles,AudioPage,VideoPage,KeysPage,Prev,Next,AdvancedPage,RateBtn,ChoiceBack,ChoicePrev,ChoiceNext,FolderParent,FolderRoots,FolderApply,FolderPaste,FolderNew,QuickExit,FolderHome,Opt=160,InlineOpt=180,FileBtn=200,ShowBtn=220,KeyBtn=240,RouteMode=257,AppOne,AppTwo,AppThree,AppFour,AppSetup,ClosePanel,EditBtn=270,CopyBtn=280,ExportNow=290,EditRange,EditFrom,EditTo,EditPreview,EditSave,EditAudio,EditFormat,EditLimit,EditReset,EditOpen,EditCopy,EditShow,EditCancel,EditDone,AppMix,ExportPrefs,AudioFirst=320,PickFile=330,QueueExport=340,ImageFit,FramePosition,ToggleTray,ToggleStartup,SheetMask=360,PlayPause,PreviewAudio,GeneralPage,ReduceMotion,CustomAudio,ConfirmAudio,QuietAlert,AppColor,OptionalSound,DeleteAsk,DeleteYes,EditorDelete,MicMono,ShareExport,FpsPage,FpsOverlay,FpsCorner,ShowSample,TrashBtn=380,ShareBtn=390,FpsSource=400,ThemePage=411,StoragePage,ThemeFirst=420,SearchFiles=430,FilterAll,FilterReplays,FilterRecords,TrashChosen,SlideSystem=460,SlideVoice,PreviewSetting=481,ScaleUI,SoundLevel,ClipSound,ClipOptions,SharePicker,TrackLevel=530,SendSite=540,VolumeReset=550,ClipReturn,SoundReturn,AdjustSound,CapturePrivacy,PanelDefault,ShareChosen,EnableReplay,AuthorLink,UiSounds,AuthorCredit,SortClips,AutoUpdates,CheckUpdate,LanguageRU,LanguageEN};
struct Hit{int id;float x,y,w,h;};
struct ClipEntry{fs::path file;uintmax_t bytes;uint64_t date;};
struct Clip{fs::path file;uintmax_t bytes;uint64_t date;studio::Shot pic{};bool requested=false;};
struct App{
 Viewfinder finder;studio::Shot monitorFrame;string frameSource;ULONGLONG nextPreview=0;
 bool pickingWindow=false,searching=false,dirtyGallery=true;
 wstring query;int filter=0;
 double paletteStart=-1000;Palette priorTheme{};
 void changeTheme(int next){
  priorTheme={nullptr,accent,bg,rail,panel};
  c.theme=next;usePalette(next);
  paletteStart=motion.allowed&&!testing?preciseMs():-1000;
 }
 static constexpr int previewLeft=45,previewTop=157,previewWidth=680,previewHeight=383;
 std::array<std::array<float,24>,2> levels{};
 void sampleLevels(bool show){
  for(int voice=0;voice<2;voice++){
   auto &bars=levels[voice];
   if(!show||!(voice?c.mic&&!s.muted:c.system)){bars.fill(0);continue;}
   float db=voice?s.voiceDb:s.desktopDb;
   std::move(bars.begin()+1,bars.end(),bars.begin());
   bars.back()=db>-55?std::min(1.f,(db+55)/55.f):0.f;
  }
 }
 Motion motion;int previousView=-1;double viewStart=0;
 Surface surface;
 std::unique_ptr<gd::Bitmap> scratch;
 std::unique_ptr<gd::Graphics> helper;
 double period=1000./60;
 void displayRate(){
  MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);DEVMODEW mode{};mode.dmSize=sizeof(mode);
  if(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi)&&EnumDisplaySettingsW(mi.szDevice,ENUM_CURRENT_SETTINGS,&mode))
   period=1000./std::clamp(int(mode.dmDisplayFrequency),60,180);
 }
 HWND h{};ReplayToast toast;Worker worker;State s;Preferences c;
 std::vector<Hit> targets;
 int keyboardIndex=-1,keyboardId=0;
 void clearFocus(){keyboardIndex=-1;keyboardId=0;}
 bool focused()const{return keyboardIndex>=0&&keyboardIndex<int(targets.size())&&targets[keyboardIndex].id==keyboardId;}
 bool tabFocus(bool back){
  int n=int(targets.size());
  int index=focused()?keyboardIndex:back?0:-1;
  for(int i=0;i<n;++i){
   index=(index+(back?n-1:1))%n;
   int id=targets[index].id;
   // Mouse-only handles use the player's existing arrow key bindings.
   if(id==EditRange||id==EditFrom||id==EditTo||id==SoundLevel||(id>=TrackLevel&&id<TrackLevel+6))continue;
   keyboardIndex=index;keyboardId=id;hot=0;redraw();return true;
  }
  clearFocus();return false;
 }
 std::vector<Clip> files;
 std::vector<Choice> monitors;
 int tab=MainTab,page=VideoPage,hot=0,down=0,keyEdit=-1,offset=0;
 UINT tickMs=105;
 bool quietAnnounced=false,startup=false,effectsAllowed=true;
 bool testing=false,initialized=false,leaving=false,problem=false,tray=false;
 wstring message,winLabel;ULONGLONG until=0;
 float scale=1,ox=0,oy=0;
 const int trayPixels=std::max(16,GetSystemMetrics(SM_CXSMICON));
 HICON normal=mark(0,std::max(32,GetSystemMetrics(SM_CXICON))),small=mark(0,trayPixels);
 HICON running=mark(green,trayPixels),writing=mark(red,trayPixels),waiting=mark(0xffffb552,trayPixels);
 int trayState=-1;
 UINT trayRestored=RegisterWindowMessageW(L"TaskbarCreated");
 bool live()const{return s.buffer||s.record;}
 UiFeedback feedback;
 bool ambientOnly=false;
 bool canPlayCue()const{
  return c.uiSounds&&!testing&&!leaving&&!player.active&&(c.cuesDuringCapture||(!live()&&!s.busy&&!s.waiting&&!s.saving));
 }
 static UiFeedback::Tone toneFor(Signal signal){
  if(signal==Signal::Recording)return UiFeedback::Record;
  if(signal==Signal::BufferOn)return UiFeedback::Replay;
  return UiFeedback::Tap;
 }
 UiFeedback::Tone buttonTone(Job job)const{
  if(job==ToggleRecording&&!s.record)return toneFor(Signal::Recording);
  if(job==ToggleBuffer&&!s.buffer)return toneFor(Signal::BufferOn);
  return UiFeedback::Tap;
 }
 void cue(UiFeedback::Tone tone=UiFeedback::Tap){if(canPlayCue())feedback.play(tone);}
 void notificationCue(Signal signal=Signal::Text){
  if(c.sound&&!testing&&!leaving)feedback.play(toneFor(signal));
 }
 bool locked()const{return live()||s.busy||!s.ready||leaving;}
 void redraw(){if(!IsIconic(h)&&IsWindowVisible(h))InvalidateRect(h,nullptr,FALSE);}
 // Windows can reserve a chord before it reaches WM_SYSKEYDOWN. Watch only
 // configured, unavailable shortcuts. Never swallow events in another app.
 std::array<bool,6> fallback{},pressedKey{};
 ULONGLONG retryKeys=0;
 static bool held(UINT vk){return (GetAsyncKeyState(vk)&0x8000)!=0;}
 static UINT modifiers(){
  return (held(VK_MENU)?MOD_ALT:0)|(held(VK_CONTROL)?MOD_CONTROL:0)|(held(VK_SHIFT)?MOD_SHIFT:0)|
         ((held(VK_LWIN)||held(VK_RWIN))?MOD_WIN:0);
 }
 static bool bindable(UINT vk){
  return (vk>=VK_F1&&vk<=VK_F24)||(vk>=48&&vk<=57)||(vk>=65&&vk<=90);
 }
 void armKey(int i){
  auto&k=c.keys[i];fallback[i]=k.bound=false;
  if(!k.mods||!bindable(k.key))return;
  for(int j=0;j<i;j++)if(c.keys[j].key==k.key&&c.keys[j].mods==k.mods)return;
  if(RegisterHotKey(h,10+i,k.mods|MOD_NOREPEAT,k.key))k.bound=true;
  else if(GetLastError()==ERROR_HOTKEY_ALREADY_REGISTERED){fallback[i]=true;k.bound=true;}
  pressedKey[i]=held(k.key);
 }
 void keyTimer(){
  if(!h||testing)return;
  if(keyEdit>=0||std::any_of(fallback.begin(),fallback.end(),[](bool f){return f;}))SetTimer(h,11,16,nullptr);
  else KillTimer(h,11);
 }
 void hotkeys(){
  for(int i=0;i<int(c.keys.size());i++)if(!fallback[i]&&c.keys[i].bound)UnregisterHotKey(h,10+i);
  fallback.fill(false);
  for(int i=0;i<int(c.keys.size());i++){c.keys[i].bound=false;if(keyEdit<0)armKey(i);}
  retryKeys=GetTickCount64()+4000;keyTimer();
 }
 void fireKey(int i){
  if(leaving||keyEdit>=0)return;
  if(i==5)toggleQuick();else if(i==4)show();else if(i>=0&&i<4)command(Job(i+1));
 }
 void pollKeys(){
  if(leaving)return;
  auto mod=modifiers();
  if(keyEdit>=0){
   if(GetForegroundWindow()==h&&mod&&!(mod&MOD_WIN)&&held('Z'))bind('Z',mod);
   return;
  }
  bool retry=GetTickCount64()>=retryKeys;
  for(int i=0;i<int(c.keys.size());++i)if(fallback[i]){
   auto& k=c.keys[i];bool downNow=held(k.key);
   bool fire=downNow&&!pressedKey[i]&&k.mods==mod;
   pressedKey[i]=downNow;
   if(fire)fireKey(i);
   else if(retry&&!downNow)armKey(i);
  }
  if(retry){retryKeys=GetTickCount64()+4000;keyTimer();redraw();}
 }
 void refreshPrivacy(){
  if(testing)return;
  if(h&&!SetWindowDisplayAffinity(h,c.hideCapture?0x11:0)&&c.hideCapture)
   notify(ncLang::pick(L"Windows не смогла скрыть окно из захвата",L"Windows could not hide the window from capture"),true);
  if(quick)SetWindowDisplayAffinity(quick,c.hideCapture?0x11:0);
 }
 void notify(wstring msg,bool fail=false){
  message=msg;problem=fail;until=GetTickCount64()+(fail?6400:3100);
  if(tray&&(fail||c.notifications)&&(GetForegroundWindow()!=h||IsIconic(h)||!IsWindowVisible(h))){
   NOTIFYICONDATAW t{sizeof(t)};t.hWnd=h;t.uID=1;t.uFlags=NIF_INFO;
   wcsncpy_s(t.szInfoTitle,L"NeoClip",_TRUNCATE);wcsncpy_s(t.szInfo,msg.c_str(),_TRUNCATE);
   t.dwInfoFlags=(fail?NIIF_ERROR:NIIF_INFO)|NIIF_NOSOUND;
   if(Shell_NotifyIconW(NIM_MODIFY,&t))notificationCue();
  }
  redraw();
 }
 void statusNotice(Signal kind,const Media& media={},wstring label=L""){
  if(kind==Signal::Recorded||kind==Signal::Replay){
   wstring text=caption(kind);
   if(media.seconds>0)text+=L"   ·   "+clipTime(media.seconds);
   label=label.empty()?text:text+L"   ·   "+label;
  }else if(label.empty())label=caption(kind);
  problem=false;message=label;until=GetTickCount64()+2700;redraw();
  if(!c.notifications||leaving){
   if(kind==Signal::Replay&&toast.kind==Signal::Saving)toast.close();
   return;
  }
  auto mon=c.byWindow||!live()?MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY):
    MonitorFromPoint({c.monitor.x+1,c.monitor.y+1},MONITOR_DEFAULTTOPRIMARY);
  wstring detail;
  if(kind==Signal::Saving||kind==Signal::Recorded||kind==Signal::Replay){
   detail=saveDetails(media.seconds,c.fps,media.audio);
  }else if(kind==Signal::Recording){
   detail=(c.height?num(c.height)+L"p":ncLang::pick(L"Исходное",L"Original"))+L"   /   "+num(c.fps)+L" FPS   /   "+(c.mic&&(!live()||!s.muted)?ncLang::pick(L"С микрофоном",L"With microphone"):ncLang::pick(L"Без микрофона",L"Without microphone"));
  }else if(kind==Signal::BufferOn){
   detail=key(1).empty()?ncLang::pick(L"Работает в фоне",L"Running in the background"):ncLang::pick(L"Сохранить повтор   ·   ",L"Save replay   ·   ")+key(1);
  }else if(kind==Signal::BufferOff)detail=ncLang::pick(L"Сохранение повторов отключено",L"Replay saving is off");
  else detail=live()?(kind==Signal::MicOn?ncLang::pick(L"Голос попадёт в видео",L"Your voice will be recorded"):ncLang::pick(L"Голос не записывается",L"Voice recording is off")):ncLang::pick(L"Для следующей записи и повтора",L"For the next recording and replay");
  if(!toast.show(mon,detail,kind,motion.allowed,c.theme)){
   toast.close();if(kind!=Signal::Saving)notify(label);return;
  }
  if(kind!=Signal::Saving)notificationCue(kind);
 }
 void savedNotice(const Notice& n){
  if(n.signal==Signal::ReplayFailed&&toast.kind==Signal::Saving)toast.close();
  if(n.problem||n.signal==Signal::Text){notify(n.message,n.problem);return;}

  statusNotice(n.signal,n.replay,n.message);
 }
 void syncTray(){
  if(testing)return;
  int n=s.waiting?3:s.record?2:s.buffer?1:0;if(tray&&n==trayState)return;
  trayState=n;NOTIFYICONDATAW t{sizeof(t)};t.hWnd=h;t.uID=1;t.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;t.uCallbackMessage=TrayMsg;
  t.hIcon=n==3?waiting:n==2?writing:n==1?running:small;
  wcsncpy_s(t.szTip,n==3?ncLang::pick(L"NeoClip • Ожидание источника",L"NeoClip • Waiting for source"):n==2?ncLang::pick(L"NeoClip • Идёт запись",L"NeoClip • Recording"):n==1?ncLang::pick(L"NeoClip • Повтор активен",L"NeoClip • Replay active"):L"NeoClip",_TRUNCATE);
  tray=Shell_NotifyIconW(tray?NIM_MODIFY:NIM_ADD,&t);
 }
 void show(bool center=false){
  quickHide();
  instance::present(h,center);
  // Centering may move the window to a different work area at the same DPI.
  // Refit both dimensions together even if no WM_DPICHANGED was sent.
  sizeToScreen(0,nullptr,false);
  redraw();
 }
 static uint64_t stampValue(FILETIME time){return (uint64_t(time.dwHighDateTime)<<32)|time.dwLowDateTime;}
 std::vector<ClipEntry> catalog;
 fs::path catalogFolder;
 int orderedBy=-1;
 void scan(bool reuse=false){
  library.reset();auto old=std::move(files);files.clear();
  if(!reuse||catalogFolder!=c.folder||dirtyGallery){
   // Find data contains size and timestamp. Avoid a stat per video on every keypress.
   catalog.clear();orderedBy=-1;catalogFolder=c.folder;dirtyGallery=false;
   WIN32_FIND_DATAW entry{};
   auto pattern=c.folder/L"*.mp4";
   struct Search{
    HANDLE handle;
    ~Search(){if(handle!=INVALID_HANDLE_VALUE)FindClose(handle);}
   } search{FindFirstFileExW(pattern.c_str(),FindExInfoBasic,&entry,FindExSearchNameMatch,nullptr,FIND_FIRST_EX_LARGE_FETCH)};
   if(search.handle!=INVALID_HANDLE_VALUE)do{
    if(entry.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))continue;
    std::wstring_view name(entry.cFileName);
    if(!name.ends_with(L".mp4")||!(name.starts_with(L"Replay_")||name.starts_with(L"Recording_")||name.starts_with(L"Clip_")))continue;
    auto file=c.folder/entry.cFileName;
    if(file!=s.recordingPath)catalog.push_back({std::move(file),(uint64_t(entry.nFileSizeHigh)<<32)|entry.nFileSizeLow,stampValue(entry.ftLastWriteTime)});
   }while(FindNextFileW(search.handle,&entry));
  }
  if(orderedBy!=c.clipOrder)std::sort(catalog.begin(),catalog.end(),[this](const ClipEntry&a,const ClipEntry&b){
   switch(c.clipOrder){
    case 1:return a.date!=b.date?a.date<b.date:a.file<b.file;
    case 2:if(a.bytes!=b.bytes)return a.bytes>b.bytes;break;
    case 3:if(a.bytes!=b.bytes)return a.bytes<b.bytes;break;
   }
   return a.date!=b.date?a.date>b.date:a.file>b.file;
  });
  orderedBy=c.clipOrder;
  std::map<fs::path,Clip*> cache;
  for(auto&clip:old)if(clip.pic.pixels)cache[clip.file]=&clip;
  for(auto&entry:catalog){
   if(tab==FilesTab&&(filter||!query.empty())){
    auto name=entry.file.filename().wstring();
    if((filter==1&&!name.starts_with(L"Replay_"))||(filter==2&&!name.starts_with(L"Recording_")))continue;
    if(!query.empty()){
     auto text=shortName(entry.file)+L" "+name;
     if(FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,text.c_str(),-1,query.c_str(),-1,nullptr,nullptr,nullptr,0)<0)continue;
    }
   }
   files.push_back({entry.file,entry.bytes,entry.date});
   auto it=cache.find(entry.file);
   if(it!=cache.end()&&it->second->date==entry.date&&it->second->bytes==entry.bytes){
    files.back().pic=std::move(it->second->pic);files.back().requested=true;
   }
  }
  offset=0;
 }
 void refresh(){
  monitors=choices("monitor_capture","monitor_id");
  for(auto &v:monitors)if(v.id==c.monitor.id){c.monitor=v;return;}
  if(!c.monitor.id.empty()){c.monitor.label=ncLang::pick(L"Монитор отключён",L"Monitor disconnected");c.monitor.width=0;return;}
  if(!monitors.empty()){c.monitor=monitors.front();for(auto&v:monitors)if(v.primary)c.monitor=v;}
 }
#include "performance.inl"
 #include "updates.inl"
 void tick(){
  auto before=s;s=worker.snapshot();collect();performanceTick();updateTick();
  if(quick&&IsWindowVisible(quick)&&qKey!=panelKey())quickRefresh();
  if(s.ready&&!initialized){initialized=true;refresh();cacheDevice(true);cacheDevice(false);if(testing)return;
   hotkeys();SetTimer(h,6,400,nullptr);
   for(int i=0;i<int(c.keys.size());i++)if(!c.keys[i].bound){notify(keyString(c.keys[i])+ncLang::pick(L" недоступно  •  Настройки → Горячие клавиши",L" unavailable  •  Settings → Hotkeys"),true);break;}
  }
  // The gallery is populated on entry. Don't enumerate every MP4 in
  // the library during gameplay, including after a background replay save.
  if(s.last!=before.last)dirtyGallery=true;
  if(s.buffer!=before.buffer||s.record!=before.record||s.waiting!=before.waiting||s.saving!=before.saving||s.busy!=before.busy)redraw();
  bool visible=IsWindowVisible(h)&&!IsIconic(h)&&!leaving&&!testing;
  sampleLevels(visible&&tab==MainTab&&live()&&!sheet);
  if(visible&&initialized&&dirtyGallery&&tab==FilesTab&&editing.path.empty()&&!sheet&&GetForegroundWindow()==h){scan();redraw();}
  if(visible&&initialized&&tab==MainTab&&!sheet&&c.preview&&!c.byWindow&&GetForegroundWindow()==h){
   if(c.monitor.id!=frameSource){monitorFrame={};frameSource=c.monitor.id;}
   auto now=GetTickCount64();bool due=now>=nextPreview;
   if(due)nextPreview=now+(live()?360:165);
   RECT inner{};
   if(!c.hideCapture){
    POINT origin{};ClientToScreen(h,&origin);
    inner={LONG(origin.x+ox+previewLeft*scale),LONG(origin.y+oy+previewTop*scale),LONG(origin.x+ox+(previewLeft+previewWidth)*scale),LONG(origin.y+oy+(previewTop+previewHeight)*scale)};
   }
   if(finder.poll(c.monitor,monitorFrame,due,inner))redraw();
  }
  bool active=GetForegroundWindow()==h||bool(quick&&IsWindowVisible(quick));
  worker.background=!active;
  UINT cadence=!initialized||s.busy||s.saving||leaving||testing||library.busy||player.active?105:
      active?(live()||c.preview||tab==FilesTab?105:240):live()?245:700;
  if(cadence!=tickMs&&SetTimer(h,1,cadence,nullptr))tickMs=cadence;
  if((s.buffer!=before.buffer||s.record!=before.record||s.waiting!=before.waiting)||!tray)syncTray();
  if(live()&&c.audioWarnings&&!c.generated){
   bool fault=s.quiet||s.micQuiet;
   if(!fault)quietAnnounced=false;
   else if(!quietAnnounced){
    quietAnnounced=true;
    notify(s.micQuiet?ncLang::pick(L"Микрофон молчит. Проверьте устройство или отключите его.",L"No microphone input. Check your device or turn it off."):ncLang::pick(L"На одной из звуковых дорожек тишина. Проверьте источник.",L"An audio track is silent. Check the source."));
   }
  }else quietAnnounced=false;
  if(until&&GetTickCount64()>until){until=0;message.clear();redraw();}
  if(live()&&!sheet&&GetForegroundWindow()!=h&&before.busy==s.busy&&before.source==s.source&&before.record==s.record&&before.buffer==s.buffer&&GetTickCount64()-lastBackground<950)return;
  lastBackground=GetTickCount64();
  if(live()||before.saving!=s.saving||before.busy!=s.busy||before.ready!=s.ready||before.record!=s.record||before.buffer!=s.buffer||leaving)redraw();
 }
 void beginExit(){if(!leaving){leaving=true;player.stop();library.close();worker.send(CloseApp,c);redraw();}}
 void command(Job job){
  if(!s.ready||leaving||(s.busy&&job!=SaveClip))return;
  if(s.waiting&&job!=ToggleBuffer){notify(ncLang::pick(L"Ожидание источника. Повтор возобновится автоматически.",L"Waiting for source. Replay will resume automatically."));return;}
  if(!live()&&job==ToggleMic){if(!(c.sound&&c.notifications))cue();c.mic=!c.mic;statusNotice(c.mic?Signal::MicOn:Signal::MicOff);savePrefs();return;}
  if(job==SaveClip&&s.saving&&worker.snapshot().saving){
   if(toast.kind==Signal::Saving&&toast.win&&IsWindowVisible(toast.win))return;
   notify(ncLang::pick(L"Предыдущий повтор ещё сохраняется",L"Still saving the previous replay"));return;}
  if(job==SaveClip&&!s.buffer){notify(ncLang::pick(L"Сначала включите повтор",L"Turn on replay first"));return;}
  if(job==ToggleBuffer||job==ToggleRecording){
   if(!live()&&c.byWindow&&c.window.empty()){notify(ncLang::pick(L"Выберите окно игры или приложения",L"Select a game or app window"),true);return;}
   if(!live()&&!c.byWindow){refresh();c.updateQuality();if(!c.monitor.width){notify(ncLang::pick(L"Выберите подключённый монитор",L"Select a connected monitor"),true);return;}}
  }
  if(sheet&&sheet!=QuickBtn&&job!=ToggleMic)closeSheet();
  if(tickMs!=105&&SetTimer(h,1,105,nullptr))tickMs=105;
  if((job==ToggleBuffer||job==ToggleRecording)&&!c.cuesDuringCapture)feedback.cancel();
  else if(!(c.sound&&c.notifications)&&(job==ToggleRecording||job==ToggleBuffer||job==ToggleMic||job==SaveClip))cue(buttonTone(job));
  const bool accepted=worker.send(job,c);
  s=worker.snapshot();
  // Acknowledge a queued request now. Only the verified MP4 earns a check mark.
  if(job==SaveClip&&accepted)statusNotice(Signal::Saving);
  redraw();
 }
 void hit(int id,float x,float y,float w,float h){targets.push_back({id,x,y,w,h});}
 int at(int x,int y){float a=(x-ox)/scale,b=(y-oy)/scale;for(auto&r:targets)if(a>=r.x&&a<r.x+r.w&&b>=r.y&&b<r.y+r.h)return r.id;return 0;}
 bool hover(int id){return hot==id||down==id||keyboardId==id;}
 float focus(int id){return motion.value(id,hover(id)?1.f:0.f,155);}
 float pressed(int id){return motion.value(600+id,down==id?1.f:0.f,95);}
 float state(int id,bool on){return motion.value(1250+id,on?1.f:0.f,210);}
 wstring key(int n){return c.keys[n].bound?keyString(c.keys[n]):L"";}
 wstring codec(){return c.codec==0?L"H.264":c.codec==1?L"HEVC":L"AV1";}
 wstring encoderName(){
  string e=s.ready?(live()?s.encoder:availableEncoder(c.codec,c.adapter)):"";
  return !s.ready?L"…":e.find("nvenc")!=string::npos?L"NVENC":e.find("amf")!=string::npos?L"AMD AMF":e.find("qsv")!=string::npos?L"Intel QSV":e=="obs_x264"?L"x264 · CPU":ncLang::pick(L"Недоступен",L"Unavailable");
 }
#include "options.inl"
#include "views.inl"
#include "quick.inl"
#include "events.inl"
