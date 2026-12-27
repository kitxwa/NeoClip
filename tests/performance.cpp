#include "../src/performance.hpp"
#include "../src/preferences.hpp"
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 gd::GdiplusStartupInput input;ULONG_PTR token;
 if(gd::GdiplusStartup(&token,&input,nullptr)!=gd::Ok)return 1;
 int rc=0;
 try{
  auto dir=(home()/L"../../../build/test"/stamp()).lexically_normal();
  fs::create_directories(dir);
  Preferences old;old.file=dir/"config.ini";
  {std::ofstream f(old.file);f<<"[NeoClip]\nnew_frames_only=0\nduration=30\nfps=120\n";}
  old.loadPrefs();
  check(old.seconds==30&&old.fps==120&&old.separate&&old.micMono,"migration");
  old.fpsMode=1;old.separate=false;old.micMono=false;check(old.persist(),"preferences write");
  Preferences reload;reload.file=old.file;reload.loadPrefs();check(reload.fpsMode==1&&!reload.separate&&!reload.micMono,"explicit choices");
  performance::Session s;s.begin(10000,60,0);
  for(int n=0;n<11;n++)s.add({n,60,n==6?82:170,0,85,124},13);
  s.add({11,60,38,0,95,177},15);
  check(s.dips.size()==1&&s.dips.front().second==6&&s.rows.back().focusChanged,"alt tab");
  s.add({12,32,0,16,96,178},0);
  check(s.dips.size()==2&&s.highMemory==96&&s.missed==16&&s.dips.back().second==12,"report");
  auto csv=dir/"FPS.csv";s.write(csv);check(fs::file_size(csv)>300,"CSV");
  performance::Hud hud;
  auto display=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
  MONITORINFO mi{sizeof(mi)};check(GetMonitorInfoW(display,&mi),"monitor");
  for(int corner=0;corner<4;corner++){
   hud.update(display,corner,s,1000+1000*corner,false,false,false);
   RECT pos{};check(IsWindowVisible(hud.window)&&GetWindowRect(hud.window,&pos),"HUD");
   check((corner&1?mi.rcWork.right-pos.right:pos.left-mi.rcWork.left)<50&&
    (corner&2?mi.rcWork.bottom-pos.bottom:pos.top-mi.rcWork.top)<50,"wrong corner");
   check(GetForegroundWindow()!=hud.window&&SendMessageW(hud.window,WM_NCHITTEST,0,0)==HTTRANSPARENT,"overlay input");
  }
  auto paints=hud.paints;auto image=hud.image;
  for(int n=0;n<10;++n)hud.update(display,3,s,4100+n*100,false,true,false);
  check(paints==hud.paints&&image==hud.image,"idle HUD redraw");
  for(int mode=0;mode<3;++mode)hud.update(display,3,s,5200+mode*100,false,false,false,mode);
  check(hud.paints==paints+2&&hud.image==image,"mode redraw");
  hud.hide();
  s.begin(25000,120,0);check(s.rows.empty()&&!s.highMemory&&!s.missed,"reset");
  for(ULONGLONG ms=0;ms<=125200;ms+=195){
   if(s.due(25000+ms))s.record(25000+ms,120,0,true,-1,271,17,true,5);
  }
  check(s.rows.size()==125&&s.rows.back().second==124,"sampling drift");
  s.clip(L"Replay_20261226_000001_123.mp4",26000,1);
  auto report=dir/"Drift.csv";s.write(report);
  std::ifstream in(report);std::string first,second;
  std::getline(in,first);std::getline(in,second);

  check(second.find(";HUD;5;")!=string::npos&&second.find("Replay_")==string::npos,"source");
  s.clip(L"Replay_20261226_000002_456.mp4",27000,1);
  auto copy=dir/"Anchors.csv";s.write(copy);
  std::ifstream rows(copy);std::getline(rows,first);std::getline(rows,second);
  check(second.find("Replay_20261226_000002_456.mp4;170")!=string::npos,"replay anchor");
  s.record(156000,120,0,true,-1,30,17,true,5);
  check(!s.rows.back().gameDrop&&s.rows.back().second==130,"sample gap");
  counter::Consensus readings;
  check(!readings.accept(343,0)&&readings.accept(343,125)==343,"confirm adjacent readings");
  check(!readings.accept(843,250)&&!readings.accept(343,375)&&readings.accept(343,500)==343,"single false peak");
  check(!readings.accept(98,625)&&!readings.accept(98,750)&&readings.accept(98,875)==98,"confirmed sharp drop");
  check(!readings.accept(190,1100)&&!readings.accept(190,2000),"expired match");
  counter::Feed feed;feed.target(9);feed.at=500;
  feed.result=(feed.request.load()&0xffffffff00000000ull)|280;
  check(feed.latest(9,1000)==280&&feed.latest(9,1600)==0,"stale HUD");
  feed.target(0);feed.target(9);check(!feed.latest(9,1100),"target switch");
  std::cout<<"Preferences, CSV, 125 s clock, marker, dips, Alt+Tab, HUD cache, transparency OK"<<std::endl;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;rc=1;}
 gd::GdiplusShutdown(token);return rc;
}
