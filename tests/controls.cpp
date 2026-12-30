// Real window procedure and worker, synthetic source, isolated output.
// Inject WM_HOTKEY only into our test window. Leave global shortcuts alone.
#include "../src/app.cpp"
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;
 if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
 int rc=0;
 try{
  App a;a.testing=true;a.c.generated=true;a.c.mic=true;a.c.seconds=4;
  a.c.folder=(home()/L"../../../build/test").lexically_normal();
  a.c.file=a.c.folder/L"test-prefs.ini";
  fs::create_directories(a.c.folder);
  Preferences legacy;legacy.file=a.c.folder/L"migration.ini";
  WritePrivateProfileStringW(L"NeoClip",L"theme",L"5",legacy.file.c_str());
  WritePrivateProfileStringW(L"NeoClip",L"ui_scale",nullptr,legacy.file.c_str());
  legacy.loadPrefs();check(legacy.theme==6,"migration");
  WritePrivateProfileStringW(L"NeoClip",L"ui_scale",L"90",legacy.file.c_str());
  legacy.loadPrefs();check(legacy.theme==5&&legacy.zoomUI==90,"saved choice");
  WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=winproc;cls.lpszClassName=L"NeoClipControlsTest";
  RegisterClassW(&cls);
  HWND h=CreateWindowExW(0,cls.lpszClassName,L"",WS_POPUP,0,0,W,H,nullptr,nullptr,cls.hInstance,&a);
  check(h,"no window");
  auto wait=[&](auto condition){
   for(int i=0;i<600;i++){
    MSG msg;
    while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    check(!a.problem,utf(a.message));if(condition())return;Sleep(20);
   }
   throw std::runtime_error("timeout "+utf(a.message));
  };
  auto clickAt=[&](int x,int y,int expected){
   gd::Bitmap frame(W,H,PixelFormat32bppARGB);
   {gd::Graphics g(&frame);a.paint(g,W,H);}
   check(a.at(x,y)==expected,"wrong target");
   SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
   SendMessageW(h,WM_LBUTTONUP,0,MAKELPARAM(x,y));
  };
  wait([&]{return a.initialized;});
  // Drive the real hit map and window procedure. Never edit the user's INI.
  fs::create_directories(a.c.folder);
  auto press=[&](int id){
   gd::Bitmap frame(W,H,PixelFormat32bppARGB);
   {gd::Graphics g(&frame);a.paint(g,W,H);}
   auto it=std::find_if(a.targets.begin(),a.targets.end(),[&](auto &v){return v.id==id;});
   check(it!=a.targets.end(),"missing button "+std::to_string(id));
   clickAt(int(it->x+it->w*.5),int(it->y+it->h*.5),id);
  };
  auto esc=[&]{SendMessageW(h,WM_KEYDOWN,VK_ESCAPE,0);};
  check(std::wstring(a.projectURL(AuthorLink))==L"https://kitxwa.com/","homepage");
  check(std::wstring(a.projectURL(AuthorCredit))==L"https://kitxwa.com/support","support URL");
  {gd::Bitmap frame(W,H,PixelFormat32bppARGB);gd::Graphics g(&frame);a.paint(g,W,H);}
  check(std::none_of(a.targets.begin(),a.targets.end(),[](auto &v){return v.id==AuthorLink;}),"hidden header link");
  for(int id:{SlideSystem,SlideVoice}){
   auto target=std::find_if(a.targets.begin(),a.targets.end(),[&](auto &v){return v.id==id;});
   check(target!=a.targets.end(),"missing mixer");
   const int x=App::sliderX(id==SlideVoice),y=int(target->y+20);
   clickAt(x+68,y,id);
   check((id==SlideVoice?a.c.micGain:a.c.systemGain)==50,"mixer 50%");
   SendMessageW(h,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(x+68,y));
   SendMessageW(h,WM_LBUTTONUP,0,MAKELPARAM(x+68,y));
   check((id==SlideVoice?a.c.micGain:a.c.systemGain)==100,"mixer 100%");
  }
  press(MicBtn);check(!a.c.mic,"mute before reset");
  SendMessageW(h,WM_LBUTTONDBLCLK,MK_LBUTTON,MAKELPARAM(App::sliderX(true)+25,616));
  check(!a.c.mic&&a.c.micGain==100,"reset must preserve mute");press(MicBtn);
  check(!a.c.preview,"unexpected capture preview on launch");press(PreviewSetting);
  check(a.c.preview,"preview did not open");esc();check(!a.c.preview,"preview did not close");
  press(SourceBtn);check(!a.quick&&a.sheet==SourceBtn,"panel escaped client area");esc();
  press(PrefsTab);
  auto ruKey=a.panelKey();
  press(LanguageEN);
  check(ncLang::english&&a.panelKey()!=ruKey&&wstring(a.profiles[0].name)==L"Original","English panel and profiles");
  ncLang::english=false;a.c.loadLanguage();
  check(ncLang::english&&wstring(caption(Signal::Replay))==L"Replay saved","English restart");
  check(clipTime(7.5)==L"7.50 s","English decimal");
  press(LanguageRU);a.c.loadLanguage();
  check(!ncLang::english&&wstring(a.profiles[0].name)==L"Оригинал","Russian restart");
  press(FpsBtn);press(Opt+3);check(a.c.fps==120&&a.c.bitrate==60,"120 FPS profile");
  press(FpsBtn);press(Opt+1);check(a.c.fps==60&&a.c.bitrate==40,"60 FPS profile");
  press(Quality);press(Opt);check(a.c.bitrate==20,"economy");
  press(Quality);press(Opt+1);press(Quality);press(Opt+3);check(a.sheet==RateBtn,"advanced bitrate");
  press(ChoicePrev);press(ChoiceNext);press(Opt);check(a.c.preset==3&&a.c.bitrate==40,"manual bitrate");
  press(Quality);press(Opt+1);
  press(StoragePage);press(FolderBtn);check(a.sheet==FolderBtn&&a.directory==a.c.folder,"folder picker");
  press(FolderNew);SendMessageW(h,WM_CHAR,L'A',0);check(a.draft==L"A","folder input");esc();
  press(FolderApply);check(!a.sheet,"folder confirm");
  press(FolderBtn);press(FolderParent);press(FolderRoots);check(!a.options.empty(),"drive picker");esc();
  press(VideoPage);press(DurBtn);press(Opt+4);check(a.c.seconds==180,"3 minutes");
  check(a.c.separate,"new frames by default");press(SeparateBtn);check(!a.c.separate,"full buffer");
  Preferences optOut;optOut.file=a.c.file;optOut.loadPrefs();check(!optOut.separate,"explicit full mode lost");
  press(SeparateBtn);
  press(AdvancedPage);press(AuthorLink);
  check(a.tab==PrefsTab&&a.page==AdvancedPage,"studio link changed settings");
  press(AuthorCredit);
  press(GeneralPage);press(AuthorLink);press(AuthorCredit);
  check(a.tab==PrefsTab&&a.page==GeneralPage,"footer links changed settings");
  press(AdvancedPage);
  press(Method);press(Opt+1);check(a.c.method==1,"capture method");press(Method);press(Opt);
  for(int id:{Codecs,Adapters,RateBtn,Limit}){press(id);check(id==a.sheet,"technical panel");esc();}
  press(Limit);press(Opt+4);check(!a.c.automaticMemory,"fixed limit");
  press(Limit);press(Opt);check(a.c.automaticMemory,"auto memory");
  press(FpsPage);press(InlineOpt+5);check(a.c.corner==2,"overlay position");
  press(FpsOverlay);check(a.c.fpsHud,"HUD toggle");a.hud.preview=0;
  for(int mode:{1,2,0}){press(InlineOpt+(mode+2)%3);check(a.c.fpsMode==mode,"FPS mode");}
  a.hud.preview=0;
  press(AudioPage);
  check(a.c.uiSounds,"UI feedback disabled by default");
  bool oldSound=a.c.sound;press(InlineOpt+3);
  check(a.c.uiSounds&&!a.c.cuesDuringCapture,"quiet capture");
  press(InlineOpt+4);
  Preferences quiet;quiet.file=a.c.file;quiet.loadPrefs();
  check(!quiet.uiSounds&&quiet.sound==oldSound,"UI sound opt-out not independent/persisted");
  press(InlineOpt+2);check(a.c.uiSounds&&a.c.cuesDuringCapture&&a.c.sound==oldSound,"UI sound enable");
  check(!a.canPlayCue(),"tests must not play audio");
  check(a.c.micMono,"mono by default");press(MicMono);
  Preferences stereo;stereo.file=a.c.file;stereo.loadPrefs();check(!stereo.micMono,"stereo not persisted");
  press(MicMono);
  for(int id:{MicVol,OutVol,InputID,OutputID}){press(id);check(id==a.sheet,"audio selector");esc();}
  press(MicVol);SendMessageW(h,WM_KEYDOWN,VK_HOME,0);SendMessageW(h,WM_KEYDOWN,VK_RETURN,0);
  check(a.c.micGain==10,"keyboard selection");
  press(OutVol);SendMessageW(h,WM_MOUSEWHEEL,MAKEWPARAM(0,-WHEEL_DELTA),0);press(Opt+1);check(a.c.systemGain==125,"scroll selection");
  press(ThemePage);press(ScaleUI);press(Opt+4);check(a.c.zoomUI==125,"scale");
  Preferences resized;resized.file=a.c.file;resized.loadPrefs();check(resized.zoomUI==125,"scale persistence");
  press(ScaleUI);press(Opt+2);press(ThemeFirst+6);check(a.c.theme==6,"ultraviolet");press(ThemeFirst+2);check(a.c.theme==2&&accent==palettes[2].accent,"theme");press(ThemeFirst);
  press(VideoPage);for(int id:{Quality,ResBtn,FpsBtn}){press(id);check(id==a.sheet,"main option");esc();}
  press(MainTab);press(SourceBtn);esc();check(!a.quick&&a.c.separate,"unexpected extra window");
  Preferences restored;restored.file=a.c.file;restored.loadPrefs();
  check(restored.fpsHud&&restored.corner==2&&restored.micMono&&restored.separate&&restored.preset==1&&restored.automaticMemory&&restored.seconds==180&&restored.micGain==10&&restored.systemGain==125,"INI state");
  a.c.seconds=4;
  press(MicBtn);check(!a.c.mic&&a.toast.kind==Signal::MicOff,"mute alert");
  SendMessageW(h,WM_HOTKEY,13,0);check(a.c.mic&&a.toast.kind==Signal::MicOn,"voice alert");
  a.toast.close();
  a.tray=true;
  SendMessageW(h,WM_CLOSE,0,0);
  check(!a.leaving&&!IsWindowVisible(h),"idle close must keep running in tray");
  SendMessageW(h,TrayMsg,0,WM_LBUTTONUP);
  check(IsWindowVisible(h),"tray restore");
  press(QuickBtn);wait([&]{return IsWindowVisible(a.quick)&&GetTickCount64()-a.qStart>300;});
  auto qpress=[&](int x,int y){
   auto p=MAKELPARAM(int(x*a.qscale),int(y*a.qscale));
   SendMessageW(a.quick,WM_LBUTTONDOWN,MK_LBUTTON,p);
   SendMessageW(a.quick,WM_LBUTTONUP,0,p);
  };
  qpress(316,333);
  check(!a.c.fpsHud&&IsWindowVisible(a.quick),"Alt+Z FPS switch");
  qpress(316,333);check(a.c.fpsHud,"FPS switch restores preference");
  // A click without movement never triggers capture. A drag snaps, persists and
  // reopens relative to the work area, even on a negative desktop origin.
  qpress(148,24);check(!a.s.record&&!a.s.buffer,"header click");
  auto grid=a.gridFor(MonitorFromWindow(a.quick,MONITOR_DEFAULTTONEAREST));
  for(RECT work:{RECT{-1920,-100,0,980},RECT{0,0,1280,720},RECT{0,0,1080,1920}}){
   App::DockGrid fixture{work,1.25f};
   for(int i=0;i<9;i++){
    auto p=fixture.at(i);
    check(p.x>=work.left&&p.x+fixture.width()<=work.right&&p.y>=work.top&&p.y+fixture.height()<=work.bottom&&
          fixture.nearest({p.x+8,p.y-6})==i,"dock geometry");
   }
  }
  for(int slot:{2,5,8,7,6,3,4,0}){
   auto p=grid.at(slot);int x=std::lround(132*a.qscale),y=std::lround(28*a.qscale);
   SendMessageW(a.quick,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
   SendMessageW(a.quick,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(p.x+5-a.qx+x,p.y+6-a.qy+y));
   SendMessageW(a.quick,WM_LBUTTONUP,0,MAKELPARAM(x,y));
   check(a.c.panelSlot==slot&&!a.qGrab&&a.qx==p.x&&a.qy==p.y,"snapped panel");
   a.quickStart-=300;SendMessageW(a.quick,WM_TIMER,2,0);
  }
  Preferences dock;dock.file=a.c.file;dock.loadPrefs();check(dock.panelSlot==0,"panel position persisted");
  qpress(350,28);check(!IsWindowVisible(a.quick)&&!a.leaving,"panel close");
  a.toggleQuick();auto reopened=grid.at(0);
  check(a.qx==reopened.x&&a.qy==reopened.y,"panel reopened in wrong corner");
  a.quickHide();
  auto popup=a.createTrayMenu();
  check(popup&&GetMenuItemCount(popup)==5&&GetMenuItemID(popup,0)==App::TrayOpen&&
        GetMenuItemID(popup,1)==App::TrayPrefs&&GetMenuItemID(popup,2)==App::TrayFolder&&
        GetMenuItemID(popup,4)==App::TrayExit,"dedicated tray menu");
  DestroyMenu(popup);
  a.trayAction(App::TrayPrefs);check(a.tab==PrefsTab&&!IsWindowVisible(a.quick),"tray settings");
  a.quickHide();
  check(a.quickAt(int(82*a.qscale),int(124*a.qscale))==0,"save first");
  a.qscale=1;for(int n=0;n<6;n++)check(a.quickAt(a.rowX[n]+a.rowW[n]/2,a.rowY[n]+9)==n,"quick action");
  a.quickCommand(3);check(a.tab==FilesTab,"clips shortcut");
  a.quickCommand(4);check(a.tab==PrefsTab,"preferences shortcut");
  press(MainTab);
  std::cout<<"Embedded settings, folder, keys, tray OK"<<std::endl;
  SendMessageW(h,WM_HOTKEY,15,0);
  wait([&]{return IsWindowVisible(a.quick)&&GetTickCount64()-a.qStart>350;});
  check(GetForegroundWindow()!=a.quick,"quick panel stole focus");
  SendMessageW(h,WM_HOTKEY,15,0);
  check(!IsWindowVisible(a.quick),"quick panel still visible");
  auto switchReplay=[&]{
   SendMessageW(h,WM_HOTKEY,15,0);
   wait([&]{return IsWindowVisible(a.quick)&&GetTickCount64()-a.qStart>350;});
   auto pt=MAKELPARAM(int(130*a.qscale),int((a.rowY[5]+20)*a.qscale));
   SendMessageW(a.quick,WM_LBUTTONDOWN,MK_LBUTTON,pt);SendMessageW(a.quick,WM_LBUTTONUP,0,pt);
  };
  switchReplay();
  wait([&]{return a.s.buffer&&a.s.age>1;});
  qpress(310,333);check(!a.c.fpsHud&&!IsWindowVisible(a.hud.window)&&a.s.buffer,"live FPS off");
  qpress(310,333);check(a.c.fpsHud&&a.report.active,"live FPS on");
  press(RecBtn);
  wait([&]{return a.s.record&&a.s.elapsed>1&&a.s.uptime>5;});
  check(a.toast.kind==Signal::Recording,"recording toast");
  a.click(LanguageEN);
  check(ncLang::english&&a.s.buffer&&a.s.record,"live language change");
  a.tray=true;
  SendMessageW(h,WM_CLOSE,0,0);
  check(!a.leaving&&!IsWindowVisible(h),"tray close");
  SendMessageW(h,WM_HOTKEY,11,0);
  wait([&]{return a.s.buffer&&a.s.record&&a.s.audioCount==2&&IsWindowVisible(a.toast.win)&&a.toast.kind==Signal::Replay;});
  check(a.s.last.filename().wstring().starts_with(L"Replay_"),"missing replay");
  check(a.message.find(L"Replay saved")!=wstring::npos,"English replay notification");
  auto checkNotice=[&]{
   auto duration=interval::videoDuration(a.s.last,0);check(duration>0,"zero video duration");
   check(a.toast.detail.find(L"дорож")==wstring::npos&&a.message.find(L"дорож")==wstring::npos,"track count");
   check(a.toast.detail==saveDetails(duration,60,2)&&a.message.find(clipTime(duration))!=wstring::npos,"inconsistent duration");
  };
  checkNotice();
  a.click(LanguageRU);
  auto firstPath=a.s.last;auto firstBytes=fs::file_size(firstPath);
  std::cout<<"Replay saved with recording in progress: "<<path8(a.s.last)<<std::endl;
  SendMessageW(h,WM_HOTKEY,12,0);
  wait([&]{return !a.s.record&&a.s.buffer&&!a.s.busy;});
  check(a.toast.kind==Signal::Recorded&&a.s.last.filename().wstring().starts_with(L"Recording_"),"missing recording");
  checkNotice();
  std::cout<<"Recording saved, replay still active: "<<path8(a.s.last)<<std::endl;
  SendMessageW(h,WM_HOTKEY,15,0);
  wait([&]{return IsWindowVisible(a.quick)&&GetTickCount64()-a.qStart>360;});
  const auto point=MAKELPARAM(int(130*a.qscale),int(124*a.qscale));
  SendMessageW(a.quick,WM_LBUTTONDOWN,MK_LBUTTON,point);
  SendMessageW(a.quick,WM_LBUTTONUP,0,point);
  wait([&]{return !IsWindowVisible(a.quick)&&!a.s.saving&&a.s.last.filename().wstring().starts_with(L"Replay_");});
  checkNotice();
  check(interval::videoDuration(a.s.last,0)<3,"wrong interval in overlay");
  check(firstPath!=a.s.last&&fs::file_size(firstPath)==firstBytes,"overwritten replay");
  std::cout<<"Quick panel saved: "<<path8(a.s.last)<<std::endl;
  switchReplay();
  wait([&]{return !a.s.buffer&&!a.s.busy;});
  wait([&]{return !a.report.active&&!IsWindowVisible(a.hud.window);});
  check(a.report.rows.size()<=1&&a.report.clips.empty(),"FPS history retained");
  check(!IsWindowVisible(a.hud.window),"hud stuck");
  press(PrefsTab);press(AdvancedPage);press(FpsPage);press(FpsOverlay);
  check(!a.c.fpsHud,"HUD off");
  press(FilesTab);
  for(int chosen:{1,2,3,0}){
   press(SortClips);press(Opt+chosen);check(a.c.clipOrder==chosen&&!a.sheet,"clip sort menu");
   check(a.files.size()>=2,"test clips missing");
   for(size_t i=1;i<a.files.size();i++){
    auto &left=a.files[i-1],&right=a.files[i];
    check(chosen==1?left.date<=right.date:chosen==2?left.bytes>=right.bytes:
          chosen==3?left.bytes<=right.bytes:left.date>=right.date,"sort order");
   }
  }
  press(FilterRecords);press(SortClips);press(Opt+1);
  check(!a.files.empty()&&a.files[0].file.filename().wstring().starts_with(L"Recording_"),"recordings sort");
  Preferences sorted;sorted.file=a.c.file;sorted.loadPrefs();check(sorted.clipOrder==1,"sort persistence");
  a.trayAction(App::TrayExit);
  wait([&]{return !IsWindow(h);});
  std::cout<<"Controls OK"<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;rc=2;}
 gd::GdiplusShutdown(token);OleUninitialize();return rc;
}
