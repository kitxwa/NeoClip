#include "../src/app.cpp"
#include <wincodec.h>
#include "../src/ui_samples.hpp"
int main(){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 try{
  check(clipClock(20.8)==L"00:21"&&clipClock(3599.8)==L"1:00:00"&&clipClock(.42)==L"00:00,42","clip clocks");
  auto verifyCue=[](const auto &wave){
   auto word=[&](size_t i){return int(wave[i])+(int(wave[i+1])<<8);};
   int peak=0;
   for(size_t i=44;i<wave.size();i+=2)peak=std::max(peak,std::abs(int(int16_t(word(i)))));
   check(word(22)==1&&word(24)==48000&&word(34)==16&&word(40)+44==wave.size(),"incorrect UI wave format");
   check(peak>4000&&peak<8000&&!word(44)&&!word(wave.size()-2),"UI click level or edges");
  };
  auto tap=UiFeedback::render(),rec=UiFeedback::render(UiFeedback::Record),rep=UiFeedback::render(UiFeedback::Replay);
  verifyCue(tap);verifyCue(rec);verifyCue(rep);
  check(tap.size()==3884&&tap.data()==ui_samples::A3&&rec.size()==8178&&rec.data()==ui_samples::B2&&
        rep.size()==9416&&rep.data()==ui_samples::C1,"approved sound mapping");
  Core core;core.init();
  App a;a.testing=true;a.s.ready=true;a.c.loadPrefs();a.c.theme=6;usePalette(6);a.c.byWindow=false;a.refresh();a.motion.allowed=false;
  for(bool recording:{false,true})for(bool replay:{false,true}){
   a.s.record=recording;a.s.buffer=replay;
   check(a.buttonTone(ToggleRecording)==(recording?UiFeedback::Tap:UiFeedback::Record),"record click");
   check(a.buttonTone(ToggleBuffer)==(replay?UiFeedback::Tap:UiFeedback::Replay),"replay click");
   check(a.buttonTone(SaveClip)==UiFeedback::Tap,"save click");
  }
  a.s.record=a.s.buffer=false;
  a.testing=false;a.c.uiSounds=true;check(a.canPlayCue(),"idle feedback");
  a.s.buffer=true;check(a.canPlayCue(),"replay silenced sounds");a.s.buffer=false;
  a.c.cuesDuringCapture=false;
  for(bool *busy:{&a.s.record,&a.s.buffer,&a.s.busy,&a.s.saving,&a.s.waiting,&a.leaving}){
   *busy=true;check(!a.canPlayCue(),"UI sound during capture");*busy=false;
  }
  a.c.uiSounds=false;check(!a.canPlayCue(),"UI sounds disabled");a.c.uiSounds=true;a.testing=true;
  a.motion.allowed=true;a.motion.now=1000;a.updateCaptureTint();
  check(a.captureMix==0,"capture starts idle");
  a.s.buffer=true;a.updateCaptureTint();a.motion.now+=130;a.updateCaptureTint();
  check(a.captureMix>0&&a.captureMix<1,"replay fades in");
  a.s.record=true;a.motion.now+=800;a.updateCaptureTint();
  a.s.buffer=false;a.updateCaptureTint();
  check(a.captureMix==1,"recording stays red after replay ends");
  a.s.record=false;a.updateCaptureTint();a.motion.now+=130;a.updateCaptureTint();
  float before=a.captureMix;
  a.s.buffer=true;a.updateCaptureTint();
  check(before>0&&before<1&&a.captureMix==before,"no jump if restarted mid-transition");
  a.s.buffer=false;a.motion.allowed=false;a.updateCaptureTint();
  check(a.captureMix==0,"motion disabled resets immediately");
  a.c.folder=(home()/L"../../../build/qa09").lexically_normal();
  auto build=a.c.folder.parent_path();
  for(auto&k:a.c.keys)k.bound=true;
  a.scan();
  for(int j=0;j<std::min(6,int(a.files.size()));j++){
   auto&clip=a.files[j];clip.pic=studio::preview(clip.file);clip.requested=true;
  }
  check(a.files.size()>=2,"test videos required");
  a.files.back().pic=studio::preview(a.files.back().file,0,896);
  check(a.files.back().pic.pixels!=nullptr,"source unavailable");
  ComPtr<IWICImagingFactory> factory;ComPtr<IWICBitmap> bitmap;
  check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf()))),"WIC");
  check(SUCCEEDED(factory->CreateBitmap(W,H,GUID_WICPixelFormat32bppBGR,WICBitmapCacheOnLoad,bitmap.GetAddressOf())),"WIC bitmap");
  gd::Bitmap bmp(1,1,PixelFormat32bppPARGB);gd::Graphics g(&bmp);
  a.c.file=build/L"qa09/check.ini";
  a.c.fps=240;a.c.height=2160;a.c.preset=2;a.c.seconds=180;a.c.mic=true;
  a.s.buffer=a.s.source=true;
  a.monitorFrame=a.files.back().pic;a.frameSource=a.c.monitor.id;
  auto backup=a.files;
  // Primary actions should be distinct from the artwork, and easy to click.
  {
   gd::Bitmap frame(W,H,PixelFormat32bppARGB);
   gd::Graphics fallback(&frame);a.paint(fallback,W,H);
   for(int id:{RecBtn,SaveBtn}){
    auto r=std::find_if(a.targets.begin(),a.targets.end(),[&](auto &v){return v.id==id;});
    check(r!=a.targets.end()&&r->w<=260&&r->h>=40&&r->h<=48,"oversized or missing action");
   }
  }
  // The GDI+ fallback must render large Cyrillic labels too.
  {
   gd::Bitmap frame(W,H,PixelFormat32bppARGB);
   {gd::Graphics fallback(&frame);a.paint(fallback,W,H);}
   auto glyphs=[&](int x,int y,int w,int ht){
    int ink=0;
    for(int u=x;u<x+w;u+=2)for(int v=y;v<y+ht;v+=2){
     gd::Color c;frame.GetPixel(u,v,&c);
     if(c.GetRed()>210&&c.GetGreen()>210&&c.GetBlue()>210)++ink;
    }
    return ink>55;
   };
   check(glyphs(81,12,150,43)&&glyphs(96,101,140,48)&&glyphs(840,109,270,46),"missing GDI+ headings");
  }
  for(int i=0;i<25;i++){
   a.closeSheet();a.tab=MainTab;
   a.editing={};a.hot=0;
   if(i==2||i==3||i==14){a.tab=FilesTab;a.chosen.clear();a.startEditor(a.files.back().pic);if(i==3)a.side=0;if(i==14)a.side=ClipSound;}
   if(i==1){a.tab=FilesTab;a.chosen={a.files.front().pic};}
   if(i==15){a.tab=FilesTab;a.startEditor(a.files.back().pic);a.side=ClipSound;}
   if(i==16){a.tab=FilesTab;a.startEditor(a.files.back().pic);a.side=ClipOptions;}
   if(i==18){a.s.buffer=false;a.c.preview=false;}
   if(i==19){a.s.buffer=true;a.c.preview=true;a.s.record=true;a.changeTheme(0);}
   if(i==20){a.s.buffer=false;a.c.preview=false;a.s.record=false;a.changeTheme(6);}
   if(i>=4&&i<12){a.tab=PrefsTab;int pages[]={VideoPage,ThemePage,KeysPage,AudioPage,FpsPage,StoragePage,ReplayPage,AdvancedPage};a.page=pages[i-4];a.s.buffer=false;}
   if(i==12){a.tab=PrefsTab;a.page=VideoPage;a.openSheet(DurBtn);}
   if(i==13){a.tab=FilesTab;a.chosen.clear();a.startEditor(a.files.front().pic);a.applyOption(ExportPrefs,4);}
   if(i==22||i==23||i==24){
    a.tab=MainTab;a.s.buffer=false;a.c.preview=false;a.files.resize(24-i);a.changeTheme(i==22?0:i==23?2:6);
   }
   if(i==21){a.tab=PrefsTab;a.page=GeneralPage;}
   if(i==17){a.tab=PrefsTab;a.page=KeysPage;a.fallback[5]=true;}
   check(a.surface.start(nullptr,W,H,bitmap.Get()),"D2D init failed");auto save=g.Save();a.paint(g,W,H,&a.surface);g.Restore(save);check(a.surface.end(),"D2D paint failed");
   if(i==0){
    WICRect title{84,18,111,36};
    std::vector<BYTE> px(title.Width*title.Height*4);
    check(SUCCEEDED(bitmap->CopyPixels(&title,title.Width*4,UINT(px.size()),px.data())),"title pixels");
    int lilac=0;
    for(size_t n=0;n<px.size();n+=4)if(px[n]>190&&px[n]>px[n+1]+24)lilac++;
    check(lilac>36,"NeoClip title lacks the theme gradient");
   }
   for(auto &r:a.targets){
    check(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=W+1&&r.y+r.h<=H+1,"off-canvas action screen "+std::to_string(i)+" id "+std::to_string(r.id));
   }
   if(i==0){
    check(a.at(441,34)==MainTab&&a.at(567,34)==FilesTab&&a.at(742,34)==PrefsTab&&a.at(989,34)==QuickBtn,"navigation");
    check(a.tabFocus(false)&&a.keyboardId==MainTab&&a.tabFocus(false)&&a.keyboardId==FilesTab,"tab order");
    check(a.tabFocus(true)&&a.keyboardId==MainTab,"shift tab");
    a.clearFocus();
    check(a.at(250,616)==SlideSystem&&a.at(801,616)==SlideVoice,"mixer targets");
    a.down=SlideVoice;a.sliderMove(788);check(a.c.micGain==0,"min gain");
    a.sliderMove(1058);check(a.c.micGain==200,"max gain");
    a.sliderMove(923);a.down=0;check(a.c.micGain==100,"middle gain");
    a.s.voiceDb=-11;a.sampleLevels(true);check(a.levels[1].back()>.79f,"microphone level");
    a.s.muted=true;a.sampleLevels(true);check(a.levels[1].back()==0&&a.levels[1][22]==0,"clear muted meter");a.s.muted=false;
    check(a.at(850,202)==RecBtn&&a.at(851,438)==SaveBtn,"record and save actions");
    check(a.at(1120,372)==BufBtn&&a.at(578,119)==PreviewSetting,"replay and preview switches");
   }
   if(i==1)check(a.at(809,116)==SortClips&&a.at(52,176)==PickFile&&a.at(181,226)==EditBtn&&a.at(370,344)==ShareBtn,"gallery");
   if(a.tab==PrefsTab&&!a.sheet){
    check(a.at(70,632)==AuthorLink&&a.at(203,632)==AuthorLink,"studio credit and mark");
    check(a.at(246,632)==AuthorCredit&&a.at(329,632)==AuthorCredit,"support icon and label");
    check(!a.at(223,632)&&!a.at(155,529)&&!a.at(140,578),"stale or overlapping footer target");
   }
   if(i==4)check(a.at(1130,175)==ResBtn&&a.at(1055,501)==DurBtn,"capture options");
   if(i==5)check(a.at(481,296)==ThemeFirst&&a.at(1040,520)==ScaleUI,"appearance");
   if(i==7)check(a.at(711,457)==MicMono,"translated microphone control");
   if(i==18)check(a.at(860,431)==EnableReplay,"explicit replay start");
   if(i>=22)check(a.at(130,496)==0,"unexpected recent clip on home");
   if(i==2){
    int y=187;
    for(int id:{1,5,4,2,3}){
     check(a.at(878,y)==SendSite+id&&a.at(1105,y)==SendSite+id,"share destination");
     y+=74;
    }
    check(a.at(980,579)==EditCopy&&a.at(640,642)==ClipReturn,"copy and trim");
    check(a.at(721,642)==ClipSound,"clip audio");
    int option=a.at(269,644)-InlineOpt;
    check(option>=0&&option<int(a.rowLinks.size())&&a.rowLinks[option].id==EditFormat&&a.rowLinks[option].value==1,"portrait preset");
   }
   std::vector<BYTE> pixels(W*H*4);
   check(SUCCEEDED(bitmap->CopyPixels(nullptr,4*W,UINT(pixels.size()),pixels.data())),"readback");
   gd::Bitmap output(W,H,W*4,PixelFormat32bppRGB,pixels.data());
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
   output.Save((build/(L"qa09/screen"+num(i)+L".png")).c_str(),&png,nullptr);
  }
  {
   gd::Bitmap sample(App::qw,App::qh,PixelFormat32bppARGB);
   a.s.buffer=a.s.source=true;a.s.voiceDb=-22;
   {gd::Graphics device(&sample);a.paintQuick(device);}
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
   sample.Save((build/L"qa09/panel.png").c_str(),&png,nullptr);
   for(int i=0;i<7;i++)check(a.quickAt(a.rowX[i]+a.rowW[i]/2,a.rowY[i]+a.rowH[i]/2)==i,"wrong panel action");
   a.click(ThemeFirst+2);Preferences settings;settings.file=a.c.file;settings.loadPrefs();
   check(settings.theme==2&&settings.fps==240&&accent==palettes[2].accent,"theme persistence");
   a.click(ThemeFirst);
  }
  a.files=backup;a.tab=MainTab;a.side=0;a.fallback[5]=false;
  // Compare only the waveform, without labels or the recording clock.
  auto waveFrame=[&](double phase,bool animations){
   a.waveClock=phase;a.motion.allowed=animations;a.c.preview=false;
   a.previousView=MainTab;a.viewStart=0;
   check(a.surface.start(nullptr,W,H,bitmap.Get()),"wave capture");
   auto matrix=g.Save();a.paint(g,W,H,&a.surface);g.Restore(matrix);
   check(a.surface.end(),"wave finish");
   WICRect rect={58,189,642,338};
   std::vector<BYTE> pixels(rect.Width*rect.Height*4);
   check(SUCCEEDED(bitmap->CopyPixels(&rect,4*rect.Width,UINT(pixels.size()),pixels.data())),"wave readback");
   return pixels;
  };
  a.s.buffer=a.s.record=false;
  auto still=waveFrame(0,false);
  auto redPixels=[](const auto &frame){
   int n=0;
   for(size_t i=0;i<frame.size();i+=4)
    if(frame[i+2]>166&&frame[i+2]>frame[i]+77&&frame[i+2]>frame[i+1]+92)++n;
   return n;
  };
  a.s.buffer=true;auto active=waveFrame(0,false);
  check(redPixels(active)>redPixels(still)+850,"replay did not turn the foreground wave red");
  a.s.record=true;check(waveFrame(0,false)==active,"both modes changed capture color");
  a.s.buffer=false;check(waveFrame(0,false)==active,"recording alone lost capture color");
  a.s.record=false;check(waveFrame(0,false)==still,"idle theme not restored");
  check(still==waveFrame(1900,false),"motion preference");
  check(still!=waveFrame(1900,true),"wave not moving");
  auto retained=a.ribbons[0].pixels;waveFrame(4000,true);
  check(retained==a.ribbons[0].pixels,"wave not cached");
  a.motion.now=1000;a.hot=0;a.motion.value(AuthorCredit,0.f,120);
  a.motion.now=1300;a.motion.value(AuthorCredit,1.f,120);
  a.motion.now=1500;check(a.motion.value(AuthorCredit,0.f,120)>.9f,"credit hover");
  a.motion.now=1560;float midway=a.motion.value(AuthorCredit,0.f,120);
  a.motion.now=1630;check(midway>0&&midway<1&&a.motion.value(AuthorCredit,0.f,120)==0,"credit release");
  a.surface.discard();
  HWND hidden=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,0,0,W,H,nullptr,nullptr,nullptr,nullptr);
  a.tab=MainTab;a.motion.allowed=true;a.s.source=a.s.buffer=true;
  std::vector<double> times;
  for(int i=0;i<40;i++){
   if(!i){a.openSheet(SourceBtn);a.testing=false;}
   if(i==20)a.closeSheet();
   check(a.surface.start(hidden,W,H),"overlay GPU init");
   auto k=g.Save();a.paint(g,W,H,&a.surface);g.Restore(k);check(a.surface.end(),"popover paint");Sleep(12);
  }
  check(!a.sheet&&!a.lastSheet,"transition did not finish");
  for(int i=0;i<220;i++){
   a.hot=i%50<25?RecBtn:SaveBtn;auto start=preciseMs();
   check(a.surface.start(hidden,W,H),"GPU init");auto k=g.Save();a.paint(g,W,H,&a.surface);g.Restore(k);check(a.surface.end(),"GPU paint");
   if(i>=20)times.push_back(preciseMs()-start);
  }
  std::sort(times.begin(),times.end());std::cout<<"Offscreen HWND CPU submit ms p50="<<times[100]<<" p95="<<times[190]<<" max="<<times.back()<<std::endl;
  DestroyWindow(hidden);
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 gd::GdiplusShutdown(token);OleUninitialize();
}
