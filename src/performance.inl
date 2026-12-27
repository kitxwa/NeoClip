 performance::Session report;
 performance::Monitor presents;
 ULONGLONG nextFocus=0;
 performance::Hud hud;
 ULONGLONG lastBackground=0;
 bool hudEntering=false;
 void performanceTick(){
  auto now=GetTickCount64();
  bool tracking=live()&&c.fpsHud;
  if(!tracking&&report.active){report.active=false;hud.preview=0;presents.select(0);redraw();}
  if(hudEntering&&(!hud.shown||now-hud.shown>=445||(!tracking&&now>=hud.preview))){
   KillTimer(h,8);hudEntering=false;
  }
  if(!tracking&&now>=hud.preview){hud.hide();return;}
  HMONITOR display=c.byWindow?MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY):
    MonitorFromPoint({c.monitor.x+1,c.monitor.y+1},MONITOR_DEFAULTTOPRIMARY);
  if(tracking){
   if(!report.active){report.begin(now,c.fps,s.lag);nextFocus=0;}
   bool measure=c.fpsMode!=2&&s.source&&!testing;
   if(!measure)presents.select(0);
   if(measure&&(now>=nextFocus||report.due(now))){
    nextFocus=now+450;
    auto id=performance::foregroundTarget(display,c.byWindow?applicationName(c.window):string{});
    presents.select(id);
    // Warm up the async reader as soon as the game is detected.
    if(!report.due(now)){bool ignored;presents.rate(id,now,ignored);}
   }
   if(report.due(now)){
    auto id=presents.desired;bool optical=false;
    int game=presents.rate(id,now,optical);
    // The HUD only needs a single reading. Do not retain a session log.
    performance::Sample sample;sample.optical=optical;sample.game=s.source?game:0;
    sample.render=s.source?std::max(0,int(std::lround(s.fps))):0;
    sample.lost=!s.source;sample.captureDrop=s.lag>report.previous;
    report.previous=s.lag;report.rows.assign(1,sample);report.last=now;
    report.next=report.start+((now-report.start)/1000+1)*1000;
   }
  }
  if(tracking||now<hud.preview){
   if(!tracking)report.target=c.fps;
   hud.update(display,c.corner,report,now,!tracking,motion.allowed,toast.win&&IsWindowVisible(toast.win),c.fpsMode);
   if(!hudEntering&&motion.allowed&&hud.shown&&now-hud.shown<445)hudEntering=bool(SetTimer(h,8,16,nullptr));
  }else hud.hide();
 }
 void performancePage(Canvas&p){
  toggle(p,FpsOverlay,L"Показывать FPS при захвате",284,179,658,c.fpsHud,true,0xe9d9);
  p.txt(L"Что показывать",284,232,644,34,16,muted,0,true);
  segments(p,FpsSource,c.fpsMode,{{1,L"Игра"},{2,L"Захват"},{0,L"Игра и захват"}},282,269,664,true);
  p.txt(L"Положение на экране",284,331,356,35,16,muted,0,true);
  button(p,ShowSample,L"Пример на экране",731,328,211,39,false,true,0xe7b3);
  p.fade(284,382,658,189,15,tint(rail,accent,.07f),bg,33);
  p.rect(284,382,658,189,15,0,border);
  wave(p,309,473,606,116,opacity(accent,.15f),16);
  p.glow(615,472,146,69,keyColor(),.13f);
  p.icon(0xe7f4,614,474,opacity(accent,.6f),33);
  for(int j=0;j<4;j++){
   int id=InlineOpt+int(rowLinks.size());
   rowLinks.push_back({FpsCorner,j});
   float a=focus(id),b=state(id,c.corner==j);
   int x=j&1?726:302,y=j&2?494:397;
   hit(id,x,y,198,62);
   if(c.corner!=j)p.rect(x,y,198,62,11,tint(tint(panel,soft,a),tint(panel,accent,.12f),b),tint(tint(border,accent,.35f*a),accent,b));
   if(c.corner==j){
    performance::Session example;example.target=c.fps;
    performance::Hud::draw(p,example,true,0,c.fpsMode,x+3,y-4);
   }else{
    auto label=j==0?L"Слева вверху":j==1?L"Справа вверху":j==2?L"Слева внизу":L"Справа внизу";
    p.txt(label,x,y,198,62,15,tint(muted,white,a),1,true);
   }
  }
  p.txt(c.fpsMode==2?L"Счётчик показывает частоту записи.":L"Прочерк появится, если FPS игры недоступен.",284,580,656,36,15,muted);
 }
