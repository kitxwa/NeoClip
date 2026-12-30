#include "neon.inl"
 void button(Canvas &p,int id,wstring text,float x,float y,float w,float ht,bool primary=false,bool enabled=true,wchar_t icon=0){
  if(enabled)hit(id,x,y,w,ht);
  float over=enabled?focus(id):0,press=enabled?pressed(id):0;
  y+=press*2-over;x+=press*2;w-=press*4;
  if(primary&&enabled)lightButton(p,x,y,w,ht,11,over);
  else p.rect(x,y,w,ht,12,enabled?tint(soft,accent,.115f*over):panel,enabled?tint(border,accent,over*.7f):border);
  DWORD ink=!enabled?0xff929295:primary&&!violet()?black:white;
  p.txt(text,x+(icon?25:0),y,w-(icon?25:0),ht,15,ink,1,true);
  if(icon)p.icon(icon,x+22,y+ht/2,ink);
 }
 void field(Canvas&p,int id,wstring label,wstring text,float x,float y,float w,bool enabled=true){
  if(enabled)hit(id,x,y,w,66);
  float a=enabled?focus(id):0;
  p.txt(label,x,y,w,18,13,muted);
  y+=enabled?pressed(id):0;
  p.rect(x,y+24,w,41,10,tint(rail,tint(soft,accent,.1f),a),tint(border,accent,a));
  p.txt(text,x+10,y+23,w-37,42,14,enabled?white:muted,0,true);
  p.icon(0xe76c,x+w-19,y+45+2*a,tint(muted,white,a),11);
 }
 void toggle(Canvas&p,int id,wstring label,float x,float y,float w,bool on,bool enabled=true,wchar_t icon=0){
  if(enabled)hit(id,x,y,w,35);
  float a=enabled?focus(id):0,b=state(id,on),d=enabled?pressed(id):0;
  if(icon)p.icon(icon,x+11,y+17,tint(muted,white,b));
  p.txt(label,x+(icon?30:0),y,w-56-(icon?30:0),34,(tab==PrefsTab&&page==VideoPage)?18:16,enabled?white:muted);
  if(b>.01f)p.glow(x+w-26,y+17,42,23,keyColor(),.23f*b);
  p.fade(x+w-52,y+4,52,27,13.5f,tint(tint(0xff454557,0xff61616a,a),tint(accent,white,.10f*a),b),tint(0xff444451,violet()?0xff7436ef:tint(accent,rail,.26f),b),25);
  p.circle(x+w-38+24*b,y+18.5,11,opacity(black,.20f));p.circle(x+w-38+24*b,y+17.5,10.5f+.5f*a-d,white);
 }
 void supportButton(Canvas&p,int x,int y,int id=AuthorCredit){
  float t=motion.value(id,hover(id)?1.f:0.f,150);
  hit(id,x,y,192,42);
  p.rect(x,y,192,42,10,opacity(accent,.09f+.1f*t));
  p.icon(0xeb51,x+17,y+21,tint(accent,white,t),15);
  p.txt(ncLang::pick(L"Поддержать проект",L"Support the project"),x+31,y,137,42,14,tint(white,accent,t),0,true);
  p.icon(0xe8a7,x+175+t*2,y+21-t*2,tint(muted,accent,t),12);
 }
 void top(Canvas&p){
  p.rect(0,0,W,72,0,rail);
  p.glow(92,30,145,73,keyColor(),.085f);
  p.line(0,72,W,72,tint(border,bg,.31f));
  p.logo(32,16,1.27f,accent);p.wordmark(84,15,28,motion.allowed?float(fmod(motion.now,8400.)/8400.):0);
  const int ids[]={MainTab,FilesTab,PrefsTab};
  constexpr wchar_t icons[]={0xe7f4,0xe8b2,0xe713};
  const wchar_t* labels[]={ncLang::pick(L"Запись",L"Recording"),ncLang::pick(L"Клипы",L"Clips"),ncLang::pick(L"Настройки",L"Settings")};
  constexpr int left[]={374,517,652},width[]={141,133,173};
  int selected=tab==FilesTab?1:tab==PrefsTab?2:0;
  // Keep the tabs on the same baseline as the window controls.
  float x=motion.value(1900,float(left[selected]),285),w=motion.value(1901,float(width[selected]),285);
  float signal=tab==MainTab?captureMix:0;
  auto glow=tint(keyColor(),captureRed,signal);
  p.glow(x+w*.5f,62,w*.59f,36,glow,.19f+.095f*signal);
  p.fade(x+14,69,w-28,3,1.5f,tint(accent,captureRed,signal),tint(glow,white,.15f),8);
  for(int j=0;j<3;j++){
   int id=ids[j];float a=focus(id),b=state(id,selected==j);
   hit(id,left[j],15,width[j],41);
   p.rect(left[j],16,width[j],39,11,opacity(white,.055f*a));
   float y=35+pressed(id)*1.6f;
   p.icon(icons[j],left[j]+30,y,tint(tint(muted,white,a),tint(accent,white,.43f),b),18);
   p.txt(labels[j],left[j]+49,y-20,width[j]-55,40,17,tint(tint(muted,white,a),white,b),0,true);
  }
  float k=focus(QuickBtn),dy=pressed(QuickBtn)*1.5f;
  auto shortcut=key(5);
  int extra=std::clamp(int(shortcut.size())*7-42,0,66);
  hit(QuickBtn,914-extra,16,166+extra,40);
  p.rect(914-extra,16+dy,166+extra,40,12,tint(panel,accent,.085f*k),tint(border,accent,.66f*k));
  p.icon(0xe8a7,936-extra,36+dy,accent,16);p.txt(ncLang::pick(L"Панель",L"Panel"),954-extra,16+dy,67,39,15,white,0,true);
  p.rect(1017-extra,23+dy,56+extra,26,7,opacity(white,.08f));
  p.txt(shortcut.empty()?L"—":shortcut,1018-extra,22+dy,54+extra,27,shortcut.size()>12?11:13,white,1,true);
  for(int id:{MinBtn,ExitBtn}){
   float px=id==MinBtn?1120:1164;hit(id,px-19,16,38,38);
   p.rect(px-19,16,38,38,10,opacity(id==ExitBtn?red:white,focus(id)*(id==ExitBtn?.72f:.13f)));
   if(id==MinBtn)p.line(px-7,35,px+7,35,white,1.6f);else{p.line(px-6,29,px+6,41,white,1.6f);p.line(px-6,41,px+6,29,white,1.6f);}
  }
 }
#include "dashboard.inl"
#include "controls.inl"
 std::pair<string,wstring> inputCache,outputCache;
 void cacheDevice(bool input){
  auto id=input?c.micID:c.systemID;if(id=="default")return;
  for(auto &v:choices(input?"wasapi_input_capture":"wasapi_output_capture","device_id"))
   if(v.id==id){(input?inputCache:outputCache)={id,v.label};break;}
 }
 wstring device(bool input){
  auto id=input?c.micID:c.systemID;if(id=="default")return ncLang::pick(L"Как в Windows",L"Windows default");
  auto &cache=input?inputCache:outputCache;
  if(cache.first==id)return cache.second;
  return ncLang::pick(L"Устройство отключено",L"Device disconnected");
 }
 void prefs(Canvas&p){
  bool idle=!locked();
  auto surface=[&](int x,int y,int w,int ht){
   p.fade(x,y,w,ht,19,tint(bg,panel,.82f),tint(bg,panel,.42f),48);
   p.rect(x,y,w,ht,19,0,tint(border,bg,.17f));
  };
  surface(78,92,331,571);
  if(page==VideoPage){surface(421,92,793,298);surface(421,404,793,213);}
  else surface(421,92,793,571);
  p.txt(ncLang::pick(L"Настройки",L"Settings"),107,100,178,51,30,white,0,true);
  p.rect(289,108,104,36,10,rail,border);
  for(int i=0;i<2;++i){
   int id=i?LanguageEN:LanguageRU,x=292+i*49;
   float on=state(id,ncLang::english.load()==bool(i));
   p.rect(x,111,49,30,8,tint(tint(rail,panel,focus(id)),accent,.28f*on));
   p.txt(i?L"EN":L"RU",x,111,49,30,15,tint(muted,white,on),1,true);
   hit(id,x,108,49,36);
  }
  int y=161;
  bool advanced=page==AdvancedPage||page==GeneralPage||page==FpsPage||page==ReplayPage;
  for(auto [id,label,ico]:std::initializer_list<std::tuple<int,const wchar_t*,wchar_t>>{
    {VideoPage,ncLang::pick(L"Основные",L"General"),0xe713},{AudioPage,ncLang::pick(L"Звук",L"Audio"),0xe767},{KeysPage,ncLang::pick(L"Горячие клавиши",L"Hotkeys"),0xe765},
    {StoragePage,ncLang::pick(L"Хранение",L"Storage"),0xeda2},{ThemePage,ncLang::pick(L"Оформление",L"Appearance"),0xe790},{AdvancedPage,ncLang::pick(L"Дополнительно",L"Advanced"),0xe9e9}}){
   bool current=page==id||(id==AdvancedPage&&advanced);
   auto a=focus(id),b=state(id,current);DWORD ink=tint(tint(muted,white,a),white,b);
   if(current){
    float yy=motion.value(1902,float(y));
    p.fade(94,yy,299,52,12,tint(panel,accent,.30f),tint(panel,accent,.11f),5);
    p.rect(94,yy,299,52,12,0,opacity(accent,.25f));
    p.rect(94,yy+13,3,26,2,accent);
   }
   p.rect(94,y,299,52,12,opacity(accent,.08f*a));
   p.icon(ico,121,y+26,tint(ink,accent,b),20);
   p.txt(label,152,y,237,52,18,ink,0,true);hit(id,94,y,299,52);y+=55;
  }
  if(advanced){
   int ids[]={AdvancedPage,FpsPage,ReplayPage,GeneralPage};
   const wchar_t* labels[]={ncLang::pick(L"Кодирование",L"Encoding"),ncLang::pick(L"Счётчик FPS",L"FPS counter"),ncLang::pick(L"Уведомления",L"Notifications"),ncLang::pick(L"Приложение",L"App")};
   p.rect(438,107,748,46,10,rail,border);
   for(int i=0;i<4;i++){
    int x=442+185*i,id=ids[i];float active=state(515+i,id==page);
    p.rect(x,111,183,38,8,tint(tint(rail,panel,focus(id)),soft,active));
    p.txt(labels[i],x,111,183,38,16,tint(white,accent,active),1,true);hit(id,x,111,183,38);
   }
  }
  bool frozen=(locked()&&page!=KeysPage&&page!=ThemePage&&page!=GeneralPage&&page!=FpsPage);
  p.line(109,502,388,502,border);
  float by=focus(AuthorLink);
  hit(AuthorLink,100,508,293,42);
  p.rect(100,508,293,42,10,opacity(accent,.08f*by));
  p.txt(ncLang::pick(L"Сделано",L"Made by"),109,508,76,42,15,tint(muted,white,by));
  p.studio(182,520,155,tint(tint(muted,white,.70f),accent,by));
  p.icon(0xe8a7,357+by,529-by,tint(muted,accent,by),13);
  if(page!=GeneralPage){
   supportButton(p,109,558);
   p.txt(L"1.0",316,562,72,35,16,muted,2);
  }
  p.icon(frozen?0xe72e:0xe73e,122,632,frozen?muted:green,16);
  p.txt(frozen?ncLang::pick(L"Захват активен",L"Capture active"):ncLang::pick(L"Сохранено",L"Saved"),142,612,232,40,15,muted);
  auto heading=[&](int y,wchar_t icon,const wchar_t* name){
   p.rect(445,y,36,36,10,opacity(accent,.13f));
   p.icon(icon,463,y+18,accent,19);
   p.txt(name,494,y-3,645,42,23,white,0,true);
  };
  if(page==VideoPage){
   heading(107,0xe714,ncLang::pick(L"Видео",L"Video"));
   auto row=[&](int id,int cy,wstring label,wstring value){
    p.txt(label,448,cy-24,390,48,18,white);
    drop(p,id,value,900,cy-20,287,40,idle);
    p.line(448,cy+30,1187,cy+30,border);
   };
   row(ResBtn,175,ncLang::pick(L"Разрешение",L"Resolution"),resLabel());row(FpsBtn,235,ncLang::pick(L"Частота кадров",L"Frame rate"),num(c.fps)+L" FPS");row(Quality,295,ncLang::pick(L"Качество",L"Quality"),qualityName());
   toggle(p,Cursor,ncLang::pick(L"Показывать курсор",L"Show cursor"),448,337,739,c.cursor,idle);
   heading(422,0xe81c,ncLang::pick(L"Мгновенный повтор",L"Instant replay"));
   row(DurBtn,499,ncLang::pick(L"Максимальная длина клипа",L"Maximum clip length"),durationName(c.seconds));
   toggle(p,SeparateBtn,ncLang::pick(L"Сохранять только новые кадры",L"Save only new frames"),448,546,739,c.separate,idle);
   p.txt(c.separate?ncLang::pick(L"В следующем клипе не будет дублей.",L"Overlapping footage is skipped."):ncLang::pick(L"Сохраняется весь доступный повтор.",L"The full available replay is saved."),448,578,675,30,15,muted);
   if(c.estimateMB()>(c.automaticMemory?8192:c.limit))p.txt(ncLang::pick(L"Не хватит памяти. Уменьшите длину или качество.",L"Low memory. Reduce length or quality."),437,626,725,36,15,red);
   else if(!c.byWindow&&c.monitor.hz&&c.fps>c.monitor.hz)p.txt(ncLang::pick(L"Частота монитора ниже выбранных ",L"Monitor refresh rate is below ")+num(c.fps)+L" FPS.",437,626,725,36,15,muted);
  }else if(page==StoragePage){
   heading(107,0xeda2,ncLang::pick(L"Хранение",L"Storage"));p.txt(ncLang::pick(L"Папка с клипами",L"Clips folder"),458,173,640,43,20,white,0,true);
   drop(p,FolderBtn,c.folder.wstring(),458,226,716,50,idle);
   button(p,OpenFolder,ncLang::pick(L"Открыть папку",L"Open folder"),458,300,215,48,false,true,0xe8b7);
   p.line(458,384,1174,384,border);
   p.txt(ncLang::pick(L"Размер записи за минуту",L"Recording size per minute"),458,409,424,45,19);p.txt(L"≈ "+sizeHint(c.bitrate,60),882,409,290,45,19,accent,2,true);
   p.txt(ncLang::pick(L"Память на повтор до ",L"Replay memory for ")+spanLabel(c.seconds),458,466,420,45,19);p.txt(L"≈ "+num(c.estimateMB())+ncLang::pick(L" МБ",L" MB"),882,466,290,45,19,accent,2,true);
  }else if(page==ThemePage){
   heading(107,0xe790,ncLang::pick(L"Оформление",L"Appearance"));
   for(int i=6;i>=0;i--){
    auto &theme=palettes[i];int id=ThemeFirst+i;
    int x=i==6?458:458+i%3*247,y=i==6?158:257+i/3*114,w=i==6?718:224,ht=i==6?84:99;
    auto b=state(id,c.theme==i);hit(id,x,y,w,ht);
    p.fade(x,y,w,ht,14,tint(theme.card,theme.accent,i==6?.17f:.09f),theme.base,35);
    p.rect(x,y,w,ht,14,0,tint(tint(border,theme.accent,.55f*focus(id)),theme.accent,b));
    float hover=focus(id),offset=hover*3;
    if(i==6){
     p.glow(x+540,y+42,145,42,0xff8440fe,.55f);
     p.glow(x+445,y+42,102,42,rose,.35f);
     wave(p,x+290,y+44-offset,362,59,opacity(theme.accent,.37f),17);
     wave(p,x+290,y+44+offset,223,40,opacity(rose,.24f));
     p.logo(x+20,y+26,1.08f,theme.accent);
     p.txt(ncLang::pick(theme.name,theme.englishName),x+72,y,220,ht,20,white,0,true);
    }else{
     p.glow(x+145,y+35,78,34,theme.accent,.16f+.15f*hover);
     wave(p,x+58,y+34-offset,139,36,opacity(theme.accent,.40f),14);
     p.logo(x+16,y+17,.94f,theme.accent);
     p.txt(ncLang::pick(theme.name,theme.englishName),x+15,y+51,177,41,16,white,0,true);
    }
    if(b>0)p.icon(0xe73e,x+w-24,y+(i==6?42:72),opacity(theme.accent,b),16);
   }
   p.txt(ncLang::pick(L"Масштаб интерфейса",L"Interface scale"),458,503,420,43,17,white,0,true);
   drop(p,ScaleUI,num(c.zoomUI)+L" %",998,502,175,41,true);
   toggle(p,ReduceMotion,ncLang::pick(L"Плавные анимации",L"Smooth animations"),458,571,716,c.animations&&effectsAllowed,effectsAllowed);
   p.txt(effectsAllowed?ncLang::pick(L"Цвет меняется и в панели Alt+Z.",L"The Alt+Z panel follows your theme."):ncLang::pick(L"Анимации отключены в параметрах Windows.",L"Animations are disabled in Windows."),458,610,718,36,16,muted);
  }else{
   shift(p,201,advanced?-4:-65,[&]{otherSettings(p,idle);});
  }
 }
 void otherSettings(Canvas&p,bool idle){
  if(page==ReplayPage){
   p.txt(ncLang::pick(L"Уведомления",L"Notifications"),284,169,525,52,28,white,0,true);
   toggle(p,Alerts,ncLang::pick(L"О записи, повторе и микрофоне",L"Recording, replay and microphone"),287,258,654,c.notifications,true,0xe7f4);
   toggle(p,Sound,ncLang::pick(L"Сигнал уведомления",L"Notification sound"),287,324,654,c.sound,c.notifications,0xe767);
   button(p,TestToast,ncLang::pick(L"Проверить уведомление",L"Test notification"),284,418,265,50,false,true,0xe7e7);
  }else if(page==FpsPage){performancePage(p);
  }else if(page==GeneralPage){
   p.txt(ncLang::pick(L"Запуск",L"Startup"),283,174,500,35,18,white,0,true);
   toggle(p,ToggleStartup,ncLang::pick(L"Запускать вместе с Windows",L"Start with Windows"),284,226,658,startup,true,0xe7f4);
   toggle(p,ToggleTray,ncLang::pick(L"Сворачивать в трей при входе в Windows",L"Minimize to tray at sign-in"),284,277,658,c.startHidden,true,0xe8a7);
   p.line(284,334,943,334,border);
   toggle(p,AutoUpdates,ncLang::pick(L"Автообновление при выходе",L"Auto-update on exit"),284,346,658,c.autoUpdates,true,0xe895);
   p.txt(L"NeoClip   1.0",284,403,260,36,19,accent,0,true);supportButton(p,751,400,AboutLink);
   button(p,CheckUpdate,updating?ncLang::pick(L"Проверяю…",L"Checking…"):updateReady?ncLang::pick(L"Обновить и выйти",L"Update and exit"):ncLang::pick(L"Проверить обновления",L"Check for updates"),470,400,272,42,false,canUpdate()&&!updating);
   toggle(p,QuietAlert,ncLang::pick(L"Предупреждать, если долго нет звука",L"Warn about prolonged silence"),284,459,658,c.audioWarnings,true,0xe7f4);
   toggle(p,PreviewSetting,ncLang::pick(L"Предпросмотр на главной",L"Home screen preview"),284,511,658,c.preview,true,0xe7f4);
   toggle(p,CapturePrivacy,ncLang::pick(L"Скрывать NeoClip и Alt+Z на видео и снимках",L"Hide NeoClip and Alt+Z from capture"),284,563,658,c.hideCapture,true,0xe7f4);
   p.txt(c.hideCapture?ncLang::pick(L"Окна скрыты для поддерживаемых способов захвата Windows.",L"Hidden when using supported Windows capture methods."):ncLang::pick(L"Окно и панель видны на снимках и при записи монитора.",L"Visible in screenshots and monitor recordings."),284,600,681,38,14,muted);
  }else if(page==AdvancedPage){
   p.txt(ncLang::pick(L"Расширенные настройки",L"Advanced settings"),282,173,550,33,18,white,0,true);
   p.txt(ncLang::pick(L"Если всё работает, оставьте автоматический выбор.",L"Keep automatic settings if everything works."),282,209,655,27,15,muted);
   settingsRow(p,Adapters,ncLang::pick(L"Обработка видео",L"Video encoder"),std::array<wstring,5>{ncLang::pick(L"Авто · ",L"Auto · ")+encoderName(),L"NVIDIA NVENC",L"AMD AMF",L"Intel Quick Sync",ncLang::pick(L"Процессор · x264",L"CPU · x264")}[c.adapter],249,idle);
   settingsRow(p,Codecs,ncLang::pick(L"Формат видео",L"Video format"),codec(),308,idle);
   settingsRow(p,Method,ncLang::pick(L"Способ захвата",L"Capture method"),c.method==0?ncLang::pick(L"Автоматически",L"Automatic"):c.method==1?(c.byWindow?ncLang::pick(L"Совместимый режим",L"Compatibility mode"):ncLang::pick(L"Прямой захват экрана",L"Direct screen capture")):ncLang::pick(L"Средствами Windows",L"Windows capture"),367,idle);
   settingsRow(p,RateBtn,ncLang::pick(L"Битрейт видео",L"Video bitrate"),num(c.bitrate)+ncLang::pick(L" Мбит/с",L" Mbps"),426,idle);
   settingsRow(p,Limit,ncLang::pick(L"Память для повтора",L"Replay memory"),c.automaticMemory?ncLang::pick(L"Авто · нужно около ",L"Auto · about ")+num(c.estimateMB())+ncLang::pick(L" МБ",L" MB"):num(c.limit)+ncLang::pick(L" МБ",L" MB"),485,idle);
   button(p,CopyStats,ncLang::pick(L"Скопировать диагностику",L"Copy diagnostics"),282,553,251,46,false,s.ready);
   bool low=!c.automaticMemory&&c.estimateMB()>c.limit;
   p.txt(low?ncLang::pick(L"Мало памяти для выбранной длины",L"Low memory for this length"):s.frames?num(s.lag)+ncLang::pick(L" пропусков из ",L" dropped out of ")+num(s.frames)+ncLang::pick(L" кадров",L" frames"):ncLang::pick(L"Статистика появится после записи",L"Stats will appear after recording"),538,553,407,46,14,low?red:muted,2);
  }else if(page==AudioPage){
   p.txt(ncLang::pick(L"Звук",L"Audio"),282,173,200,30,21,white,0,true);
   p.txt(ncLang::pick(L"AAC   ·   48 кГц   ·   ",L"AAC   ·   48 kHz   ·   ")+num(Config::audioKbps)+ncLang::pick(L" кбит/с на дорожку",L" kbps per track"),469,173,476,30,14,accent,2,true);
   segments(p,RouteMode,c.applications,{{0,ncLang::pick(L"Весь звук",L"All audio")},{1,ncLang::pick(L"По приложениям",L"By app")}},282,212,664,idle);
   if(c.applications){
    for(int i=0;i<4;i++){
     auto name=i<int(c.apps.size())?wide(c.apps[i]):ncLang::pick(L"+  Выбрать приложение",L"+  Choose app");
     field(p,AppOne+i,ncLang::pick(L"Дорожка ",L"Track ")+num(1+i+c.mixed()),name,284+(i%2)*334,272+(i/2)*78,324,idle&&i<=int(c.apps.size()));
    }
   }else{
    field(p,OutputID,ncLang::pick(L"Наушники или колонки",L"Headphones or speakers"),device(false),284,278,438,idle);
    field(p,OutVol,ncLang::pick(L"Громкость",L"Volume"),num(c.systemGain)+L" %",740,278,202,idle);
    toggle(p,OnlyWindow,ncLang::pick(L"Записывать звук только выбранного окна",L"Only record audio from the selected window"),284,371,658,c.processAudio,idle);
   }
   field(p,InputID,ncLang::pick(L"Микрофон",L"Microphone"),device(true),284,424,438,idle);
   field(p,MicVol,ncLang::pick(L"Громкость голоса",L"Voice volume"),num(c.micGain)+L" %",740,424,202,idle);
   toggle(p,MicMono,ncLang::pick(L"Микрофон в моно",L"Mono microphone"),284,507,310,c.micMono,idle);
   toggle(p,MixBtn,ncLang::pick(L"Общая дорожка",L"Mixed track"),632,507,310,c.mix,idle);
   p.txt(hover(MicMono)?ncLang::pick(L"Голос будет в обоих наушниках. Звук игры останется стерео.",L"Hear your voice in both ears. Game audio stays in stereo."):hover(MixBtn)?ncLang::pick(L"К отдельным дорожкам добавится ещё одна со всем звуком.",L"Adds a mixed track alongside the separate tracks."):audioSummary(),284,562,652,35,15,muted,0,true);
   p.line(284,606,942,606,border);
   p.icon(0xe767,295,638,accent,18);p.txt(ncLang::pick(L"Звуки интерфейса",L"Interface sounds"),315,616,204,44,16,white,0,true);
   segments(p,UiSounds,!c.uiSounds?2:c.cuesDuringCapture?0:1,{{0,ncLang::pick(L"Всегда",L"Always")},{1,ncLang::pick(L"Вне захвата",L"Outside capture")},{2,ncLang::pick(L"Выкл.",L"Off")}},522,615,420,true);
   auto note=!c.uiSounds?ncLang::pick(L"Сигнал уведомлений настраивается отдельно.",L"Notification sounds are set separately."):c.cuesDuringCapture?
    ncLang::pick(L"При записи всего звука ПК щелчки могут попасть в клип.",L"Clicks may be recorded when capturing all PC audio."):ncLang::pick(L"Во время записи и мгновенного повтора нажатия беззвучны.",L"Clicks are muted during recording and replay.");
   p.txt(note,284,665,658,31,15,muted);
  }else{
   p.txt(ncLang::pick(L"Горячие клавиши",L"Hotkeys"),284,167,320,40,21,white,0,true);
   p.txt(keyEdit>=0?ncLang::pick(L"Esc для отмены",L"Esc to cancel"):ncLang::pick(L"Нажмите на сочетание, чтобы изменить",L"Click a shortcut to change it"),589,170,355,36,14,muted,2);
   int i=0;
   for(auto label:{ncLang::pick(L"Включить или выключить повтор",L"Toggle replay"),ncLang::pick(L"Сохранить повтор",L"Save replay"),ncLang::pick(L"Начать или остановить запись",L"Start or stop recording"),ncLang::pick(L"Микрофон",L"Microphone"),ncLang::pick(L"Открыть NeoClip",L"Open NeoClip"),ncLang::pick(L"Быстрая панель",L"Quick panel")}){
    int row=221+63*i;
    p.txt(wstring(label),287,row,420,43,16,i==1?accent:white,0,true);
    if(keyEdit<0&&(!c.keys[i].bound||fallback[i]))p.txt(fallback[i]?ncLang::pick(L"Совместно",L"Shared"):ncLang::pick(L"Недоступно",L"Unavailable"),673,row,98,43,14,fallback[i]?accent:red,2);
    button(p,KeyBtn+i,keyEdit==i?ncLang::pick(L"Нажмите…",L"Press keys…"):keyString(c.keys[i]),787,row,156,43,keyEdit==i,!leaving);
    if(++i<6)p.line(286,row+53,943,row+53,border);
   }
   button(p,PanelDefault,ncLang::pick(L"Панель · Alt+Z",L"Panel · Alt+Z"),786,607,158,40,false,!leaving);
   p.txt(std::any_of(fallback.begin(),fallback.end(),[](bool f){return f;})?ncLang::pick(L"При нажатии может сработать и другая программа.",L"Another app may also respond to this shortcut."):ncLang::pick(L"Esc отменяет смену сочетания.",L"Press Esc to cancel."),287,605,483,44,15,muted);
  }
 }
#include "gallery.inl"
 template<class Fn>void shift(Canvas&p,float x,float y,Fn draw){
  auto saved=p.g.Save();auto first=targets.size();D2D1_MATRIX_3X2_F old{};
  p.g.TranslateTransform(x,y);if(p.d){p.d->rt->GetTransform(&old);auto next=old;next._31+=scale*x;next._32+=scale*y;p.d->rt->SetTransform(next);}
  draw();p.g.Restore(saved);if(p.d)p.d->rt->SetTransform(old);
  for(;first<targets.size();++first){targets[first].x+=x;targets[first].y+=y;}
 }
 void paint(gd::Graphics&g,int width,int height,Surface*gpu=nullptr){
  motion.begin();ambient=false;updateCaptureTint();
  if(paletteStart>=0){
   auto t=std::clamp(float(motion.now-paletteStart)/255.f,0.f,1.f);
   if(t>=1||!motion.allowed){usePalette(c.theme);paletteStart=-1000;}
   else{
    float k=t*t*(3-2*t);auto pal=palettes[c.theme];
    bg=tint(priorTheme.base,pal.base,k);accent=tint(priorTheme.accent,pal.accent,k);
    rail=tint(priorTheme.side,pal.side,k);panel=tint(priorTheme.card,pal.card,k);
    soft=panel+0x050505;border=panel+0x202022;motion.repaint=true;
   }
  }
  g.Clear(gd::Color(bg));scale=std::min(width/float(W),height/float(H));ox=(width-W*scale)*.5f;oy=(height-H*scale)*.5f;
  g.TranslateTransform(ox,oy);g.ScaleTransform(scale,scale);
  if(gpu){gpu->rt->Clear(gpu->color(bg));gpu->rt->SetTransform(D2D1::Matrix3x2F(scale,0,0,scale,ox,oy));}
  Canvas p(g,gpu);targets.clear();rowLinks.clear();top(p);
  int activeTab=tab==PrefsTab?page:tab==FilesTab&&!editing.path.empty()?EditBtn:tab;
  if(previousView!=activeTab){previousView=activeTab;viewStart=motion.now;}
  float enter=motion.allowed?std::max(0.f,1.f-float(motion.now-viewStart)/275.f):0.f;enter*=enter;
  if(enter>.001f)motion.repaint=true;
  if(tab!=MainTab||sheet||!c.preview||!c.byWindow||!IsWindowVisible(h))finder.detach();
  shift(p,tab==MainTab?0:contentOffset,6*enter,[&]{
   if(tab==MainTab)dashboard(p);
   else if(tab==PrefsTab)prefs(p);
   else if(editing.path.empty())gallery(p);
   else editor(p);
  });

  if(enter>.001f)p.rect(0,74,W,H-74,0,opacity(bg,.19f*enter));
  if(!sheet&&(!message.empty()||!s.status.empty())){
   auto text=s.status.empty()?message:s.status;
   float w=std::clamp(float(text.size()*9+54),230.f,875.f),x=(W-w)*.5f;
   p.rect(x,622,w,48,13,0xfb202023,problem?red:border);p.txt(text,x+13,622,w-26,48,15,problem?red:white,1,true);
  }
  if(sheet||!focused())clearFocus();
  if(keyboardId){
   auto r=targets[keyboardIndex];float radius=r.y<60&&r.w>100&&r.x<860?22.f:12.f;
   p.rect(r.x-2,r.y-2,r.w+4,r.h+4,radius,0,white);
   p.rect(r.x-3,r.y-3,r.w+6,r.h+6,radius+1,0,accent);
  }
  if(sheet)targets.clear();
  if(sheet||lastSheet)sheetTransition(p);
  if(sheet){
   if(problem&&!message.empty()){
    p.rect(87,637,826,38,10,0xff3f222e,0xff653146);p.txt(message,102,637,796,38,14,0xffffcad2,1,true);
   }
  }
  p.rect(.75f,.75f,W-1.5f,H-1.5f,11,0,opacity(accent,.34f));
  // Finite exit transitions must settle even if the pointer left the window.
  // Continuous animation is limited to the visible foreground dashboard.
  if(!ambient)lastWave=0;
  // Preview replaces the wave. Limit the small wordmark shimmer to 30 Hz there.
  if(!ambient&&tab==MainTab&&c.preview&&motion.allowed&&!sheet&&!lastSheet&&h&&
     GetForegroundWindow()==h&&IsWindowVisible(h)&&!IsIconic(h)){
   ambient=true;ambientPeriod=1000./30;
  }
  ambientOnly=ambient&&!motion.repaint;
  motion.repaint|=ambient;
  motion.finish(h);
 }
