 // A normal Windows tool window. No hooks into the game or its renderer.
 static constexpr int qw=382,qh=431;
 HWND quick=nullptr;float qscale=1;
 int qHot=-1,qDown=-1,qx=0,qy=0;ULONGLONG qStart=0;
 Motion qMotion;bool quickMoving=false;double quickStart=0;
 std::unique_ptr<gd::Bitmap> qImage;
 // The layered window can move and fade without rasterising all rows per frame.
 unsigned qPaints=0;
 wstring qKey;
 wstring panelKey(){
  wstring v=ncLang::pick(L"ru",L"en");
  for(bool f:{qGrab,c.fpsHud,s.record,s.source,s.buffer,s.ready,s.saving,s.waiting,s.busy,s.muted,c.mic,c.separate,leaving,motion.allowed})v+=f?L'1':L'0';
  for(int i=0;i<6;i++)v+=L"|"+key(i);
  return v+num(int(accent))+num(c.theme)+L"/"+num(c.height)+L"/"+num(c.fps)+L"/"+num(c.byWindow)+L"/"+num(int(std::clamp((s.voiceDb+57)/8,0.f,7.f)))+L"|"+num(qHot)+L"|"+num(qDown);
 }
 void prepareQuick(int w,int height){
  auto signature=panelKey();
  if(!qImage||qImage->GetWidth()!=UINT(w)||qImage->GetHeight()!=UINT(height)){
   qImage=std::make_unique<gd::Bitmap>(w,height,PixelFormat32bppPARGB);qKey.clear();
  }
  if(qKey==signature&&!qMotion.running)return;
  qKey=signature;++qPaints;
  gd::Graphics g(qImage.get());g.ScaleTransform(w/float(qw),height/float(qh));paintQuick(g);
 }
 struct QuickSurface {
  HDC dc{};HBITMAP bmp{};HGDIOBJ old{};void*bits{};int w=0,h=0;unsigned serial=0;
  void reset(){if(old)SelectObject(dc,old);if(bmp)DeleteObject(bmp);if(dc)DeleteDC(dc);dc=nullptr;old=nullptr;bmp=nullptr;bits=nullptr;serial=0;}
  ~QuickSurface(){reset();}
  bool sync(gd::Bitmap& image,unsigned id){
   int width=image.GetWidth(),height=image.GetHeight();
   if(width!=w||height!=h||!bmp){
    reset();w=width;h=height;
    BITMAPINFO info{};info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    dc=CreateCompatibleDC(nullptr);bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!bmp||!dc){reset();return false;}old=SelectObject(dc,bmp);
   }
   if(serial!=id){
    gd::BitmapData data{};gd::Rect area(0,0,w,h);
    if(image.LockBits(&area,gd::ImageLockModeRead,PixelFormat32bppPARGB,&data)!=gd::Ok)return false;
    for(int i=0;i<h;i++)memcpy((BYTE*)bits+i*w*4,(BYTE*)data.Scan0+i*data.Stride,w*4);
    image.UnlockBits(&data);serial=id;
   }
   return true;
  }
 } qSurface;
 // A slot is relative to the work area, so it survives resolution/DPI changes.
 struct DockGrid{
  RECT work;float scale;
  int width()const{return std::lround(qw*scale);}
  int height()const{return std::lround(qh*scale);}
  POINT at(int slot)const{
   int gutter=std::lround(20*scale);
   auto coord=[&](LONG lo,LONG hi,int size,int pos)->LONG{
    if(pos==0)return lo+gutter;
    if(pos==2)return hi-size-gutter;
    return lo+(hi-lo-size)/2;
   };
   return {coord(work.left,work.right,width(),slot%3),coord(work.top,work.bottom,height(),slot/3)};
  }
  int nearest(POINT pos)const{
   int best=0;double distance=1.e30;
   for(int i=0;i<9;i++){
    auto p=at(i);double dx=p.x-pos.x,dy=p.y-pos.y,d=dx*dx+dy*dy;
    if(d<distance){best=i;distance=d;}
   }
   return best;
  }
 };
 static DockGrid gridFor(HMONITOR mon){
  MONITORINFO info{sizeof(info)};UINT dx=96,dy=96;
  if(!GetMonitorInfoW(mon,&info))return {};
  auto a=info.rcWork;GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dx,&dy);
  return {a,std::min({dx/96.f,(a.right-a.left)/float(qw+50),(a.bottom-a.top)/float(qh+50)})};
 }
 bool qGrab=false,qDragged=false;
 POINT qPress{};
 float qGrabX=0,qGrabY=0;
 int qOffsetY=0,qSlideX=0,qSlideY=0;
 BYTE qInitial=255;
 void slidePanel(int dx,int dy,BYTE alpha){
  quickStart=preciseMs();
  quickMoving=motion.allowed&&(dx||dy||alpha<255);
  if(quickMoving&&!qMotion.manual&&!SetTimer(quick,2,16,nullptr))quickMoving=false;
  qSlideX=qOffset=quickMoving?dx:0;qSlideY=qOffsetY=quickMoving?dy:0;
  qInitial=qAlpha=quickMoving?alpha:255;
 }
 void dragPanel(POINT pt,bool finish){
  if(!qGrab)return;
  if(!qDragged&&std::abs(pt.x-qPress.x)+std::abs(pt.y-qPress.y)<std::max(4,int(5*qscale)))return;
  auto grid=gridFor(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST));
  if(grid.scale<=0)return;
  qDragged=true;
  const auto& a=grid.work;
  bool resized=qscale!=grid.scale;qscale=grid.scale;
  qx=std::clamp(pt.x-std::lround(qGrabX*qscale),a.left,a.right-grid.width());
  qy=std::clamp(pt.y-std::lround(qGrabY*qscale),a.top,a.bottom-grid.height());
  if(resized)prepareQuick(grid.width(),grid.height());
  if(finish){
   int slot=grid.nearest({qx,qy});
   auto end=grid.at(slot);
   slidePanel(qx-end.x,qy-end.y,255);
   qx=end.x;qy=end.y;
   if(c.panelSlot!=slot){c.panelSlot=slot;savePrefs();}
  }
  quickPresent();
 }
 BYTE qAlpha=255;int qOffset=0;
 bool quickPresent(){
  if(!quick||!qImage||!qSurface.sync(*qImage,qPaints))return false;
  POINT dst{qx+qOffset,qy+qOffsetY},src{};SIZE sz{qSurface.w,qSurface.h};
  BLENDFUNCTION blend{AC_SRC_OVER,0,qAlpha,AC_SRC_ALPHA};
  return UpdateLayeredWindow(quick,nullptr,&dst,&sz,qSurface.dc,&src,0,&blend,ULW_ALPHA);
 }
 void quickRefresh(){
  if(quick&&IsWindowVisible(quick)){prepareQuick(int(std::lround(qw*qscale)),int(std::lround(qh*qscale)));quickPresent();}
 }
 void warmQuick(){
  if(!ensureQuick())return;
  qscale=GetDpiForWindow(h)/96.f;
  qMotion.allowed=motion.allowed;prepareQuick(int(qw*qscale),int(qh*qscale));
 }
 void paintQuick(gd::Graphics&g){
  Canvas p(g);g.Clear(gd::Color(0,0,0,0));qMotion.begin();
  p.fade(1,1,qw-2,qh-2,22,tint(rail,accent,.076f),bg,77);
  p.rect(1,1,qw-2,qh-2,22,0,tint(border,accent,.53f));
  p.rect(2,2,qw-4,qh-4,21,0,opacity(white,.07f));
  p.logo(19,12,1.04f,accent);p.wordmark(61,7,22,0);
  p.txt(resLabel()+L"  ·  "+num(c.fps)+L" FPS",179,9,144,38,13,muted,2,true);
  for(int j=0;j<3;j++)for(int k=0;k<2;k++)
   p.circle(166+k*5,23+j*5,1.35f,opacity(muted,qGrab?.98f:.54f));
  float close=qMotion.value(10,qHot==8?1.f:0.f,140);
  p.rect(335,13,30,30,9,tint(soft,0xff882840,close),opacity(white,.10f+.12f*close));
  p.line(346,24,354,32,white,1.6f);p.line(346,32,354,24,white,1.6f);
  bool mic=c.mic&&(!live()||!s.muted);
  bool ready=s.ready&&!s.busy&&!leaving;
  bool save=ready&&!s.waiting&&s.buffer&&s.source&&!s.saving;
  auto over=[&](int i,bool enabled=true){return qMotion.value(i,enabled&&qHot==i?1.f:0.f,180);};
  auto offset=[&](int i){return qMotion.value(20+i,qDown==i?1.5f:0.f,98);};
  auto keycap=[&](int i,float cy,DWORD ink){
   auto k=key(i);
   int w=std::clamp(int(k.size())*7+18,66,100);
   p.rect(346-w,cy-12,w,24,7,opacity(black,.17f),opacity(ink,.23f));
   p.txt(k.empty()?ncLang::pick(L"Занято",L"Busy"):k,347-w,cy-13,w-2,25,k.size()>10?10:13,ink,1,true);
  };
  // Only painted when the state changes. Opening and closing reuse the bitmap.
  const float sw=over(5,ready&&!s.saving),on=qMotion.value(32,s.buffer?1.f:0.f,200);
  p.fade(15,57,352,119,16,tint(panel,keyColor(),.24f+.06f*sw),tint(rail,keyColor(),.11f),45);
  p.rect(15,57,352,119,16,0,opacity(accent,.3f+.2f*sw));
  wave(p,196,86,145,30,opacity(accent,.12f),9);
  float sy=83+offset(5);
  p.circle(37,sy,4.5f,s.waiting?0xffffba67:s.buffer?green:muted);
  auto binding=key(0);
  if(binding.size()>8){
   p.txt(ncLang::pick(L"Мгновенный повтор",L"Instant replay"),52,sy-23,226,25,16,white,0,true);
   p.txt(binding,52,sy+1,231,20,12,muted,0,true);
  }else{
   p.txt(ncLang::pick(L"Мгновенный повтор",L"Instant replay"),52,sy-19,180,38,17,white,0,true);
   p.txt(binding,226,sy-18,64,36,12,muted,2,true);
  }
  p.fade(301,sy-12,48,25,12.5f,tint(0xff50505e,accent,on),tint(0xff464653,keyColor(),on),30);
  p.circle(313.5f+23*on,sy+.5f,9.5f,white);
  float y=111+offset(0),a=over(0,save);
  if(save){
   p.fade(24,y,334,55,12,violet()?tint(0xff975cff,white,.1f*a):accent,violet()?0xff6824e5:tint(accent,rail,.16f),15);
   p.rect(24,y,334,55,12,0,opacity(white,.25f+.2f*a));
  }else p.rect(24,y,334,55,12,opacity(black,.30f),opacity(white,.09f));
  DWORD ink=save?(violet()?white:black):muted;
  replayIcon(p,46,y+27,ink);
  p.txt(!s.buffer?ncLang::pick(L"Повтор выключен",L"Replay off"):s.saving?ncLang::pick(L"Сохранение…",L"Saving…"):s.waiting||!s.source?ncLang::pick(L"Ожидание сигнала",L"Waiting for signal"):ncLang::pick(L"Сохранить повтор",L"Save replay"),69,y,187,54,17,ink,0,true);
  keycap(1,y+27,ink);
  float r=over(1,ready&&!s.waiting);
  y=rowY[1]+offset(1);
  p.fade(15,y,352,rowH[1],14,tint(panel,rose,(s.record?.32f:.14f)+.10f*r),tint(panel,rose,.045f),16);
  p.rect(15,y,352,rowH[1],14,0,opacity(rose,.32f+.25f*r));
  p.glow(46,y+27,26,25,rose,.47f+.12f*r);
  p.arc(46,y+27,11,0,360,rose,1.6f);
  if(s.record)p.rect(41,y+22,10,10,2,white);else p.circle(46,y+27,6,rose);
  ink=ready&&!s.waiting?white:muted;
  p.txt(s.record?ncLang::pick(L"Остановить запись",L"Stop recording"):ncLang::pick(L"Начать запись",L"Start recording"),69,y,182,54,17,ink,0,true);
  keycap(2,y+27,ink);
  y=rowY[2]+offset(2);
  bool micAllowed=ready&&!s.waiting&&(!live()||c.mic);
  p.rect(15,y,352,rowH[2],13,tint(panel,accent,.115f*over(2,micAllowed)),border);
  p.icon(mic?0xe720:0xec54,46,y+25,mic?accent:muted,20);
  p.txt(ncLang::pick(L"Микрофон",L"Microphone"),69,y,132,50,16,micAllowed?white:muted,0,true);
  int level=mic?int(std::clamp((s.voiceDb+57)/8,0.f,7.f)):0;
  if(!mic||!live())p.txt(mic?ncLang::pick(L"Вкл.",L"On"):ncLang::pick(L"Выкл.",L"Off"),182,y,61,50,13,mic?accent:muted,2);
  else for(int j=0;j<7;j++){
   int ht=8+2*(3-std::abs(3-j));
   p.rect(201+j*6,y+25-ht/2,3,ht,1.5f,j<level?accent:0xff666477);
  }
  keycap(3,y+25,micAllowed?white:muted);
  y=rowY[6]+offset(6);
  float meter=qMotion.value(33,c.fpsHud?1.f:0.f,185);
  p.rect(15,y,352,rowH[6],13,tint(panel,accent,.115f*over(6)),border);
  p.icon(0xe9d9,46,y+24,tint(muted,accent,meter),20);
  p.txt(ncLang::pick(L"Показывать FPS при захвате",L"Show FPS during capture"),69,y,228,48,15,white,0,true);
  p.fade(301,y+12,48,25,12.5f,tint(0xff50505e,accent,meter),tint(0xff464653,keyColor(),meter),30);
  p.circle(313.5f+23*meter,y+24.5f,9.5f,white);
  for(int i=3;i<5;i++){
   float x=rowX[i],v=over(i),py=rowY[i]+offset(i);
   p.rect(x,py,rowW[i],rowH[i],13,tint(rail,accent,.07f+.12f*v),tint(border,accent,.52f*v));
   p.icon(i==3?0xe8b2:0xe713,x+28,py+26,tint(muted,accent,v),19);
   p.txt(i==3?ncLang::pick(L"Мои клипы",L"My clips"):ncLang::pick(L"Настройки",L"Settings"),x+50,py,120,rowH[i],15,white,0,true);
  }
  qMotion.finish(quick);
 }
 static constexpr int rowX[]={24,15,15,15,196,15,15},rowY[]={111,186,249,365,365,57,308};
 static constexpr int rowW[]={334,352,352,171,171,352,352},rowH[]={55,54,50,51,51,54,48};
 int quickAt(int x,int y){
  float u=x/qscale,v=y/qscale;
  if(u>=333&&u<367&&v>=11&&v<46)return 8;
  for(int j=0;j<7;j++)if(u>=rowX[j]&&u<rowX[j]+rowW[j]&&v>=rowY[j]&&v<rowY[j]+rowH[j])return j;
  return -1;
 }
 void quickHide(){
  if(!quick)return;
  quickMoving=qGrab=qDragged=false;KillTimer(quick,4);
  if(GetCapture()==quick)ReleaseCapture();
  if(qHot>=0||qDown>=0||qMotion.running){qMotion.curves={};qKey.clear();}
  qMotion.pause(quick);KillTimer(quick,2);ShowWindow(quick,SW_HIDE);qHot=qDown=-1;
 }
 void quickCommand(int i){
  if(i==8){cue();quickHide();return;}
  if(i>=0&&(i<3||i==5)&&(!s.ready||s.busy||leaving))return;
  if(i==5){if(!s.saving)command(ToggleBuffer);quickRefresh();return;}
  if(i==6){activateControl(FpsOverlay);return;}
  if(i==3||i==4){cue();quickHide();click(i==3?FilesTab:PrefsTab);show();return;}
  if(i==0&&s.source&&s.buffer&&!s.saving&&!s.waiting){command(SaveClip);quickHide();}
  if(i==1&&!s.waiting)command(ToggleRecording);
  if(i==2&&(!live()||c.mic)&&!s.waiting)command(ToggleMic);
  else if(i==2&&live()&&!c.mic)notify(ncLang::pick(L"Для переключения микрофона включите его до запуска захвата.",L"Enable the microphone before starting capture to toggle it."));
 }
 LRESULT quickEvent(HWND win,UINT m,WPARAM a,LPARAM b){
  auto screen=[&]{POINT p{GET_X_LPARAM(b),GET_Y_LPARAM(b)};ClientToScreen(win,&p);return p;};
  auto target=[&]{return quickAt(GET_X_LPARAM(b),GET_Y_LPARAM(b));};
  auto header=[&]{return GET_Y_LPARAM(b)>=0&&GET_Y_LPARAM(b)<54*qscale&&target()==-1;};
  auto release=[&](POINT pt){
   dragPanel(pt,true);qGrab=qDragged=false;KillTimer(win,4);
   if(GetCapture()==win)ReleaseCapture();
  };
  switch(m){
   case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
   case WM_ERASEBKGND:return 1;
   case WM_CLOSE:quickHide();return 0;
   case WM_LBUTTONDOWN:{
    qDown=target();
    if(header()){
     qGrab=true;qDragged=false;qPress=screen();
     qGrabX=GET_X_LPARAM(b)/qscale;qGrabY=GET_Y_LPARAM(b)/qscale;
     qx+=qOffset;qy+=qOffsetY;quickMoving=false;KillTimer(win,2);
     qOffset=qOffsetY=0;qAlpha=255;qHot=-1;
     // An inactive tool window may not receive mouse events outside its bounds.
     if(!testing)SetTimer(win,4,16,nullptr);
    }
    SetCapture(win);quickRefresh();return 0;
   }
   case WM_LBUTTONUP:{
    if(qGrab){release(screen());return 0;}
    int pick=qDown;qDown=-1;ReleaseCapture();if(pick>=0&&pick==target())quickCommand(pick);quickRefresh();return 0;}
   case WM_CANCELMODE:case WM_CAPTURECHANGED:{
    qDown=-1;
    if(qGrab){POINT cursor{};GetCursorPos(&cursor);release(cursor);}
    return 0;}
   case WM_MOUSEMOVE:{
    if(qGrab){dragPanel(screen(),false);SetCursor(LoadCursor(nullptr,IDC_SIZEALL));return 0;}
    if(qHot!=target()){qHot=target();quickRefresh();}
    SetCursor(LoadCursor(nullptr,qHot>=0?IDC_HAND:header()?IDC_SIZEALL:IDC_ARROW));
    TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,win,0};TrackMouseEvent(&track);return 0;}
   case WM_MOUSELEAVE:qHot=-1;quickRefresh();return 0;
   case WM_TIMER:{
    if(a==4&&qGrab){
     POINT pt{};GetCursorPos(&pt);
     if(GetAsyncKeyState(VK_LBUTTON)&0x8000)dragPanel(pt,false);else release(pt);
     return 0;
    }
    if(a==2){
     float t=std::clamp(float(preciseMs()-quickStart)/235.f,0.f,1.f),d=(1-t)*(1-t)*(1-t);
     qOffset=std::lround(qSlideX*d);qOffsetY=std::lround(qSlideY*d);
     qAlpha=BYTE(255-(255-qInitial)*d);
     if(t>=1){KillTimer(win,2);quickMoving=false;}
     if(!qMotion.running){quickPresent();return 0;}
    }
    quickRefresh();return 0;
   }
   case WM_PAINT:{PAINTSTRUCT pp;BeginPaint(win,&pp);EndPaint(win,&pp);return 0;}
  }
  return DefWindowProcW(win,m,a,b);
 }
 static LRESULT CALLBACK quickProc(HWND win,UINT m,WPARAM a,LPARAM b){
  auto app=(App*)GetWindowLongPtr(win,GWLP_USERDATA);
  if(m==WM_NCCREATE){app=(App*)((CREATESTRUCT*)b)->lpCreateParams;SetWindowLongPtr(win,GWLP_USERDATA,(LONG_PTR)app);}
  try{return app?app->quickEvent(win,m,a,b):DefWindowProcW(win,m,a,b);}
  catch(...){if(app)app->quickHide();return 0;}
 }
 bool ensureQuick(){
  if(!quick){
   WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=quickProc;cls.lpszClassName=L"NeoClipQuick";
   cls.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&cls);
   quick=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,cls.lpszClassName,L"NeoClip",WS_POPUP,0,0,qw,qh,nullptr,nullptr,cls.hInstance,this);
   if(!quick)return false;
   int corner=1;DwmSetWindowAttribute(quick,33,&corner,sizeof(corner));
   if(c.hideCapture)SetWindowDisplayAffinity(quick,0x11);
  }
  return true;
 }
 void toggleQuick(){
  if(quick&&IsWindowVisible(quick)){cue();quickHide();return;}
  if(!ensureQuick()){notify(ncLang::pick(L"Не удалось открыть панель",L"Could not open panel"),true);return;}
  auto grid=gridFor(MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY));
  if(grid.scale<=0)return;
  qscale=grid.scale;
  auto where=grid.at(c.panelSlot);qx=where.x;qy=where.y;
  qMotion.allowed=motion.allowed;
  prepareQuick(int(std::lround(qw*qscale)),int(std::lround(qh*qscale)));
  slidePanel((c.panelSlot%3-1)*int(10*qscale),0,182);
  if(!quickPresent()){notify(ncLang::pick(L"Не удалось показать панель",L"Could not show panel"),true);return;}
  cue();
  SetWindowPos(quick,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
  qStart=GetTickCount64();
 }
