#include "../src/app.cpp"
int main(){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 try{
  App a;a.testing=true;a.silent=true;a.c.generated=true;a.c.mic=true;
  a.c.folder=(home()/L"../../../build/test").lexically_normal();
  auto test=a.c.folder/L"Studio";
  test/=stamp();fs::create_directories(test);
  int n=0;std::error_code ec;
  for(auto&entry:fs::directory_iterator(a.c.folder)){
   if(entry.path().extension()!=L".mp4"||!entry.path().filename().wstring().starts_with(L"Replay_"))continue;
   auto pic=inspectMp4(entry.path());if(pic.audio!=2||pic.seconds<3||pic.seconds>8)continue;
   fs::copy_file(entry.path(),test/(n?L"Replay_20990202_211152.mp4":L"Replay_20990202_211153.mp4"),fs::copy_options::overwrite_existing);
   if(++n==2)break;
  }
  check(n==2,"no test inputs");a.c.folder=test;a.c.file=test/L"editor.ini";
  WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=winproc;cls.lpszClassName=L"NeoClipEditorTest";RegisterClassW(&cls);
  HWND h=CreateWindowExW(0,cls.lpszClassName,L"",WS_POPUP,0,0,W,H,nullptr,nullptr,cls.hInstance,&a);
  check(h,"no window");a.motion.allowed=false;
  auto wait=[&](auto condition,int ms=12000){
   auto end=GetTickCount64()+ms;
   while(GetTickCount64()<end){
    MSG msg;while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
    check(!a.problem,utf(a.message));if(condition())return;Sleep(8);
   }
   throw std::runtime_error("timeout "+utf(a.message));
  };
  auto paint=[&]{
   gd::Bitmap frame(W,H,PixelFormat32bppARGB);gd::Graphics g(&frame);a.paint(g,W,H);
  };
  auto press=[&](int id){
   paint();auto it=std::find_if(a.targets.begin(),a.targets.end(),[&](auto &v){return v.id==id;});
   check(it!=a.targets.end(),"missing "+std::to_string(id));
   auto pt=MAKELPARAM(int(it->x+it->w*((id>=PickFile&&id<PickFile+6)?.2:.5)),int(it->y+it->h*.5));
   check(a.at(GET_X_LPARAM(pt),GET_Y_LPARAM(pt))==id,"hit test "+std::to_string(id));
   SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,pt);SendMessageW(h,WM_LBUTTONUP,0,pt);
  };
  wait([&]{return a.initialized;});
  press(SourceBtn);paint();check(a.sheet==SourceBtn&&a.at(350,32)==0,"modal leaked through");
  SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(350,32));check(!a.sheet,"outside click");
  press(PrefsTab);press(KeysPage);
  check(a.c.keys.size()==6&&a.c.seconds==180&&a.c.separate,"one replay length");
  for(int id:{16,17})SendMessageW(h,WM_HOTKEY,id,0);
  check(!a.problem,"legacy quick keys");
  press(VideoPage);press(DurBtn);press(Opt+3);check(a.c.seconds==120,"duration");
  Preferences saved;saved.file=a.c.file;saved.loadPrefs();check(saved.seconds==120,"prefs");
  press(AdvancedPage);press(GeneralPage);press(ToggleTray);check(a.c.startHidden,"tray preference");press(ToggleTray);
  press(QuietAlert);check(a.c.audioWarnings,"audio alert");press(QuietAlert);
  press(AudioPage);press(InlineOpt+1);check(a.c.applications,"per-app sound");press(InlineOpt);
  press(FilesTab);paint();
  wait([&]{return a.files.size()>=2&&a.files[0].pic.pixels&&a.files[1].pic.pixels;});
  press(SearchFiles);for(wchar_t ch:std::wstring(L"211152"))SendMessageW(h,WM_CHAR,ch,0);check(a.files.size()==1,"cached search");
  press(SearchFiles);paint();wait([&]{return a.files.size()==2&&a.files[0].pic.pixels&&a.files[1].pic.pixels;});
  press(PickFile);press(TrashChosen);check(a.sheet==DeleteAsk,"no confirm");SendMessageW(h,WM_KEYDOWN,VK_ESCAPE,0);
  check(fs::exists(a.files.front().file),"cancel deleted");
  press(QueueExport);check(!a.sheet,"cluttered");press(ClipOptions);press(ExportPrefs);check(a.sheet==ExportPrefs&&a.options.size()==6,"export selector");
  press(Opt+2);check(a.plan.profile==3&&a.plan.shape==1&&a.plan.audio==3,"Reels");
  press(ExportPrefs);press(Opt+4);check(a.plan.profile==4&&a.plan.shape==1,"TikTok");
  press(ExportPrefs);press(Opt+5);check(a.plan.profile==5&&a.plan.limit==10,"Discord");
  press(ExportPrefs);press(Opt+1);check(a.plan.profile==1&&a.plan.limit==25,"Telegram");
  press(EditDone);
  press(FileBtn);check(a.player.active,"video did not play");
  wait([&]{return a.cursor>.3;});
  press(PlayPause);check(!a.player.active,"pause");
  press(ClipReturn);press(EditPreview);check(a.plan.from>.25,"in point");
  a.seekPreview(std::min(a.editing.duration,1.8));press(EditSave);check(a.plan.to<=1.8,"out point");
  press(ClipOptions);press(ExportPrefs);press(Opt+3);check(a.plan.profile==2&&a.plan.shape==1&&a.plan.audio==3,"Shorts");
  press(ClipSound);press(EditAudio);press(Opt+2);check(a.plan.audio==1,"selected soundtrack");
  auto slider=[&](int id){
   auto bar=std::find_if(a.targets.begin(),a.targets.end(),[&](const auto &v){return v.id==id;});
   check(bar!=a.targets.end(),"missing volume control");
   int x=int(std::lround(bar->x+7+(bar->w-14)*.25f)),y=int(bar->y+bar->h*.5f);
   check(a.at(x,y)==id,"volume slider hit");
   auto pt=MAKELPARAM(x,y);SendMessageW(h,WM_LBUTTONDOWN,MK_LBUTTON,pt);SendMessageW(h,WM_LBUTTONUP,0,pt);
  };
  paint();slider(TrackLevel);check(a.plan.levels[0]==50,"track gain");press(SoundReturn);press(SoundReturn);
  paint();slider(SoundLevel);check(a.plan.master==50,"master gain");
  press(ExportNow);
  wait([&]{return !a.library.busy&&!a.finishedCopy.empty();},25000);
  paint();
  check(a.shareProfile==2&&a.exports.size()==1&&a.exports.front()==a.finishedCopy&&
   std::any_of(a.targets.begin(),a.targets.end(),[](auto&r){return r.id==SendSite+2;}),"share destination");
  auto result=studio::preview(a.finishedCopy);check(result.height>result.width&&result.audio==1,"portrait");
  std::cout<<"Editor preview / seek / single export OK "<<path8(a.finishedCopy)<<std::endl;
  press(EditDone);paint();wait([&]{return a.files[0].pic.pixels&&a.files[1].pic.pixels;});
  press(PickFile);press(PickFile+1);press(QueueExport);press(ClipOptions);press(ExportPrefs);press(Opt);press(SoundReturn);
  auto before=a.files.size();
  press(ExportNow);wait([&]{return !a.library.busy&&a.files.size()>=before+2;},24000);
  check(a.library.completed==2&&a.exports.size()==2&&handoff::fileObject(a.exports),"batch");
  std::cout<<"Batch OK"<<std::endl;
  press(EditDone);
  paint();wait([&]{return bool(a.files.front().pic.pixels);});
  auto toDelete=a.files.front().file;
  press(PickFile);press(TrashChosen);press(DeleteYes);check(!fs::exists(toDelete)&&a.files.size()==before+1,"remove fixture");
  std::cout<<"Recycled selected test copy"<<std::endl;
  press(FilesTab);paint();wait([&]{return !a.files.empty()&&a.files[0].pic.pixels;});
  press(FilterReplays);paint();wait([&]{return !a.files.empty()&&a.files[0].pic.pixels;});
  auto original=a.files.front().file;
  auto bytes=fs::file_size(original);
  press(EditBtn);paint();check(a.side==SharePicker&&a.plan.audio==3,"share first with all audio");
  for(int i=1;i<=5;i++)check(std::any_of(a.targets.begin(),a.targets.end(),[&](auto&r){return r.id==SendSite+i;}),"missing site");
  press(SendSite+4);wait([&]{return !a.library.busy&&a.shareCard.profile==4;},25000);
  auto mix=a.shareCard.files.at(0);auto pic=studio::preview(mix);
  check(mix!=original&&pic.pixels&&pic.audio==1&&std::abs(pic.duration-a.editing.duration)<.1,"default share mix");
  check(fs::file_size(original)==bytes&&pic.width==a.editing.width,"original or video altered");
  press(EditDone);press(FilterAll);paint();wait([&]{return !a.files.empty()&&a.files[0].pic.pixels;});
  check(a.files.front().file==mix,"missing copy");
  press(ShareBtn);press(SendSite+1);
  check(!a.library.busy&&a.shareCard.files.at(0)==mix&&a.shareCard.profile==1,"original fast path");
  press(EditDone);press(MainTab);paint();
  press(FilesTab);paint();wait([&]{return !a.files.empty()&&a.files.front().pic.pixels;});
  press(ShareBtn);paint();check(a.side==SharePicker&&a.editing.path==mix,"gallery share");
  press(EditDone);press(FilterReplays);paint();wait([&]{return !a.files.empty()&&a.files[0].pic.pixels;});
  press(EditBtn);press(SendSite+5);
  wait([&]{return !a.library.busy&&a.shareCard.profile==5;},30000);
  check(fs::file_size(a.shareCard.files.at(0))<=10000000,"Discord size");
  press(ClipReturn);press(ClipOptions);press(ExportPrefs);press(Opt+4);press(SoundReturn);
  press(ExportNow);press(EditCancel);wait([&]{return !a.library.busy;});
  check(fs::file_size(original)==bytes&&a.pendingDest==0,"cancel changed source");
  std::cout<<"Clip to share / direct MP4 / mix / Discord size / cancel OK"<<std::endl;
  a.beginExit();wait([&]{return !IsWindow(h);});
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 gd::GdiplusShutdown(token);OleUninitialize();
}
