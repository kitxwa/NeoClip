 wstring timeHMS(int secs){
  auto hours=secs/3600;
  return (hours<10?L"0":L"")+num(hours)+L":"+clockText(secs%3600);
 }
 wstring audioSummary(){
  if(c.system&&c.applications){
   if(c.apps.empty())return ncLang::pick(L"Выберите приложения в настройках звука",L"Select apps in audio settings");
   return tracksLabel(c.tracks())+(c.mixed()?ncLang::pick(L"  ·  С общим звуком",L"  ·  Mixed audio"):ncLang::pick(L"  ·  По приложениям",L"  ·  By app"));
  }
  if(!c.system&&!c.mic)return ncLang::pick(L"Запись без звука",L"No audio");
  if(!c.mic)return ncLang::pick(L"Только системный звук  ·  1 дорожка",L"System audio only  ·  1 track");
  if(!c.system)return ncLang::pick(L"Только микрофон  ·  1 дорожка",L"Microphone only  ·  1 track");
  return c.mix?ncLang::pick(L"Общая + 2 раздельные дорожки",L"Mix + 2 separate tracks"):ncLang::pick(L"2 отдельные дорожки",L"2 separate tracks");
 }
 wstring spanLabel(int seconds){return seconds%60?num(seconds)+ncLang::pick(L" с",L" s"):num(seconds/60)+ncLang::pick(L" мин",L" min");}
 void replayIcon(Canvas&p,float x,float y,DWORD color){
  p.arc(x,y+1,8,183,300,color,1.9f);
  p.line(x-8,y,x-8,y-7,color,1.9f);p.line(x-8,y,x-1,y,color,1.9f);
 }
 wstring resLabel()const{return c.height==2160?L"4K":c.height?num(c.height)+L"p":ncLang::pick(L"Как на экране",L"Native");}
 wstring durationName(int seconds)const{
  if(seconds%60)return num(seconds)+ncLang::pick(L" секунд",L" seconds");
  int m=seconds/60;return num(m)+(m==1?ncLang::pick(L" минута",L" minute"):m>=2&&m<5?ncLang::pick(L" минуты",L" minutes"):ncLang::pick(L" минут",L" minutes"));
 }
 void drop(Canvas&p,int id,wstring value,int x,int y,int w,int h,bool enabled,wchar_t icon=0){
  if(enabled)hit(id,x,y,w,h);
  float a=enabled?focus(id):0;
  p.rect(x,y,w,h,11,tint(tint(bg,panel,.37f),soft,a),tint(border,accent,a*.82f));
  if(icon)p.icon(icon,x+25,y+h/2,accent,19);
  p.txt(value,x+(icon?49:13),y,w-(icon?89:48),h,w<200?14:16,enabled?white:muted);
  p.icon(0xe70d,x+w-22,y+h*.5f+2*a,white,13);
 }
 static constexpr int sliderX(bool voice){return voice?788:220;}
 static constexpr int sliderWidth=270;
 void sliderMove(int px){
  bool voice=down==SlideVoice;
  auto&gain=voice?c.micGain:c.systemGain;
  gain=std::clamp(int(std::lround(((px-ox)/scale-sliderX(voice))*200/sliderWidth)),0,200);redraw();
 }
 void audioLine(Canvas&p,bool voice,int y){
  int id=voice?MicBtn:SystemBtn,slide=voice?SlideVoice:SlideSystem,x=sliderX(voice);
  bool on=voice?c.mic&&(!live()||!s.muted):c.system;
  int value=voice?c.micGain:c.systemGain;
  bool enabled=voice?(!live()||c.mic):!locked();
  if(enabled&&!s.busy)hit(id,x-147,y-23,141,46);
  if(!s.busy&&(!live()||(voice?c.mic:c.system)))hit(slide,x-7,y-23,sliderWidth+14,46);
  auto ink=tint(on?white:muted,accent,focus(id));
  p.icon(voice?(on?0xe720:0xec54):(on?0xe767:0xe74f),x-134,y,on?accent:muted,21);
  p.txt(voice?ncLang::pick(L"Микрофон",L"Microphone"):c.applications?ncLang::pick(L"Приложения",L"Apps"):c.byWindow&&c.processAudio?ncLang::pick(L"Звук окна",L"Window audio"):ncLang::pick(L"Звук ПК",L"PC audio"),x-111,y-21,107,42,c.applications&&!voice?14:16,ink);
  float f=focus(slide);
  float end=x+sliderWidth*value/200.f;
  p.txt(num(value)+L" %",x+sliderWidth+13,y-22,67,44,16,tint(muted,white,f),2,true);
  p.line(x,y,x+sliderWidth,y,tint(border,muted,.16f),5);
  if(value)p.line(x,y,end,y,on?(violet()?0xff9556ff:accent):muted,5);
  p.glow(end,y,17,17,accent,on?.24f+.18f*focus(slide):0.f);p.circle(end,y,7+2*focus(slide),on?white:muted);
  if(on&&live()){
   int i=0;
   for(float amplitude:levels[voice]){
    float u=x+5+11.25f*i++,half=.6f+5.4f*amplitude;
    p.line(u,y+15-half,u,y+15+half,amplitude>.965f?red:opacity(accent,.23f+amplitude*.77f),2.6f);
   }
  }
 }
 void rawTile(Canvas&p,Clip&file,float x,float y,float w,float h){
  if(!file.requested&&s.ready&&!leaving){library.request(file.file);file.requested=true;}
  p.rect(x,y,w,h,10,panel);
  if(file.pic.pixels){
   picture(p,file.pic,x,y,w,h,true,.5,10);
   p.rect(x,y,w,h,10,0,opacity(white,.22f));
   auto stamp=clipClock(file.pic.duration);float span=stamp.size()>5?84:58;
   p.rect(x+w-span-8,y+h-35,span,27,6,0xc0060607);p.txt(stamp,x+w-span-8,y+h-36,span,27,15,white,1,true);
  }else p.txt(file.pic.interrupted?ncLang::pick(L"Восстановить",L"Recover"):file.pic.error.empty()?L"…":ncLang::pick(L"Недоступно",L"Unavailable"),x,y,w,h,16,muted,1);
 }
 void previewTile(Canvas&p){
  constexpr int x=previewLeft,y=previewTop,w=previewWidth,ht=previewHeight;
  p.rect(x,y,w,ht,12,black,opacity(accent,.4f));
  if(c.byWindow){
   auto rect=RECT{LONG(ox+x*scale),LONG(oy+y*scale),LONG(ox+(x+w)*scale),LONG(oy+(y+ht)*scale)};
   if(!h||sheet||!finder.attach(h,c.window,rect))p.txt(c.window.empty()?ncLang::pick(L"Выберите окно",L"Select a window"):ncLang::pick(L"Предпросмотр недоступен",L"Preview unavailable"),x,y,w,ht,16,muted,1);
  }else if(monitorFrame.pixels&&frameSource==c.monitor.id)picture(p,monitorFrame,x,y,w,ht,false,.5,10);
  else p.txt(c.monitor.width?ncLang::pick(L"Предпросмотр экрана",L"Screen preview"):ncLang::pick(L"Выберите монитор",L"Select a monitor"),x,y,w,ht,16,muted,1);
 }
 void sourcePanel(Canvas&p){
  if(c.preview){
   p.fade(32,93,706,461,18,tint(panel,tint(keyColor(),captureRed,captureMix),.12f),rail,37);
   previewTile(p);
  }else sourceBackdrop(p);
  p.rect(32,93,706,461,18,0,tint(tint(border,accent,.24f),captureRed,(c.preview?.86f:.45f)*captureMix));
  bool enabled=!locked();
  float pick=enabled?focus(SourceBtn):0;
  if(enabled)hit(SourceBtn,51,101,399,48);
  auto source=c.byWindow?(winLabel.empty()?ncLang::pick(L"Выбрать окно",L"Choose window"):winLabel):ncLang::pick(L"Монитор",L"Monitor");
  p.rect(51,101,399,48,11,opacity(accent,.08f*pick));
  p.icon(c.byWindow?0xe737:0xe7f4,76,125,accent,22);
  p.txt(source,102,100,c.byWindow?294:124,48,c.byWindow?20:23,tint(white,accent,.3f*pick),0,true);
  if(enabled)p.icon(0xe70d,c.byWindow?422:229,126+pick*3,accent,16);
  hit(PreviewSetting,526,104,192,42);
  float a=focus(PreviewSetting),b=state(PreviewSetting,c.preview),y=104+pressed(PreviewSetting)*1.5f;
  p.rect(526,y,192,42,11,tint(panel,accent,.055f+.12f*b+.08f*a),tint(border,accent,.24f+.39f*a+.25f*b));
  p.icon(c.preview?0xed1a:0xe7b3,552,y+21,tint(white,accent,b),18);
  p.txt(c.preview?ncLang::pick(L"Скрыть превью",L"Hide preview"):ncLang::pick(L"Предпросмотр",L"Preview"),575,y,140,42,16,white,0,true);
  p.rect(32,572,1136,89,16,tint(panel,rail,.42f),tint(border,bg,.24f));
  p.line(600,592,600,641,border);
  audioLine(p,false,616);audioLine(p,true,616);
 }
 void transport(Canvas&p,bool rec,int y){
  const int id=rec?RecBtn:s.buffer?SaveBtn:EnableReplay;
  const bool active=rec?s.record:s.buffer,ready=s.ready&&!s.busy&&!leaving;
  bool enabled=ready&&(rec?!s.waiting:!s.saving&&(!active||(!s.waiting&&s.source)));
  float f=enabled?focus(id):0,press=enabled?pressed(id):0;
  auto color=rec?rose:accent;
  auto edge=rec?0xffff285d:keyColor();
  float level=motion.value(rec?1980:1981,active?1.f:0.f,375);
  float ring=motion.value(rec?1982:1983,active?1.f:0.f,580);
  float burst=4*ring*(1-ring);
  float pulse=motion.allowed&&active?.5f+.5f*std::sin(float(std::fmod(motion.now,2600.)*.00241661)):0;
  p.fade(758,y,410,222,18,tint(panel,edge,.045f+.09f*level),tint(rail,panel,.37f),58);
  p.rect(758,y,410,222,18,0,tint(border,color,.14f+.28f*level+.26f*burst));
  if(burst>.01f)p.arc(805,y+45,23+15*ring,0,360,opacity(color,.64f*burst),1.6f);
  p.glow(805,y+45,47,45,edge,.16f+.15f*f+.19f*level+.1f*pulse+.28f*burst);
  p.fade(782,y+22,46,46,15,tint(panel,edge,.36f),tint(rail,edge,.085f),75);
  p.rect(782,y+22,46,46,15,0,opacity(color,.46f));
  if(rec){
   p.arc(805,y+45,12,0,360,opacity(rose,.97f),1.6f);
   p.rect(798+2*level,y+38+2*level,14-4*level,14-4*level,7-5*level,rose);
  }else{
   p.arc(805,y+45,11,198,301-142*burst,accent,2.4f);
   p.line(794,y+42,794,y+34,accent,2.4f);p.line(794,y+42,802,y+42,accent,2.4f);
   p.polygon(803,y+41,1,white,{{0,0},{0,8},{6,4}});
   toggle(p,BufBtn,L"",1090,y+24,52,s.buffer,ready&&!s.saving);
  }
  p.txt(rec?ncLang::pick(L"Запись экрана",L"Screen recording"):ncLang::pick(L"Мгновенный повтор",L"Instant replay"),846,y+16,241,32,21,white,0,true);
  wstring stateText=!s.ready?ncLang::pick(L"Запуск…",L"Starting…"):s.waiting?ncLang::pick(L"Ожидание источника",L"Waiting for source"):rec?
    (active?timeHMS(int(s.elapsed)):ncLang::pick(L"Готово к записи",L"Ready to record")):(active?ncLang::pick(L"Работает в фоне",L"Running in the background"):ncLang::pick(L"Выключен",L"Off"));
  DWORD status=s.waiting?0xfff5ba66:active?(rec?rose:green):muted;
  if(level>0)p.glow(851,y+61,13,13,status,.41f*level);
  p.circle(851,y+61,3.8f,status);p.txt(stateText,865,y+47,264,28,15,active?white:muted,0,active);
  const float top=y+88-f+press*2+2*burst;
  if(enabled){hit(id,782,y+87,238,46);lightButton(p,782,top,238,44,12,f,rec);}
  else p.rect(782,top,238,44,12,soft,border);
  DWORD ink=enabled?(rec||violet()?white:black):muted;
  auto label=rec?(active?ncLang::pick(L"Остановить запись",L"Stop recording"):ncLang::pick(L"Начать запись",L"Start recording")):
    s.saving?ncLang::pick(L"Сохранение…",L"Saving…"):s.waiting?ncLang::pick(L"Жду источник",L"Waiting for source"):active?ncLang::pick(L"Сохранить повтор",L"Save replay"):ncLang::pick(L"Включить повтор",L"Turn on replay");
  p.txt(label,785,top,232,44,17,ink,1,true);
  auto binding=key(rec?2:active?1:0);
  int span=std::clamp(int(binding.size())*8+23,80,113);
  p.rect(1142-span,y+94,span,32,8,tint(bg,panel,.37f),border);
  p.txt(binding.empty()?ncLang::pick(L"Не задано",L"Not set"):binding,1143-span,y+94,span-2,32,binding.size()>12?11:14,muted,1,true);
  int option=rec?VideoPage:DurBtn;
  bool allow=rec||!locked();
  float highlight=allow?focus(option):0;
  p.line(782,y+154,1143,y+154,opacity(white,.10f));
  if(allow)hit(option,776,y+160,376,54);
  p.rect(776,y+160,376,54,10,opacity(accent,.08f*highlight));
  p.icon(rec?0xe9e9:0xe823,795,y+187,accent,17);
  p.txt(rec?resLabel()+L"   ·   "+num(c.fps)+L" FPS   ·   "+codec():ncLang::pick(L"Длина клипа   ·   ",L"Clip length   ·   ")+durationName(c.seconds),
        819,y+165,292,43,16,tint(muted,white,highlight),0,true);
  if(allow)p.icon(0xe76c,1129+3*highlight,y+187,muted,15);
 }
 void dashboard(Canvas&p){
  transport(p,true,93);transport(p,false,332);
  sourcePanel(p);
 }
