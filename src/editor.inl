 void trackSlider(Canvas&p,int id,int x,int y,int width,int value,bool enabled){
  if(enabled)hit(id,x-7,y-14,width+14,28);
  float k=enabled?focus(id):0,at=x+width*value/200.f;
  p.line(x,y,x+width,y,border,4);if(value)p.line(x,y,at,y,enabled?accent:muted,4);
  p.circle(x+width/2,y,2,opacity(white,.65f));p.circle(at,y,6+2*k,enabled?white:muted);
  p.txt(num(value)+L" %",x+width+4,y-15,62,30,15,enabled?white:muted,2,true);
 }
 void transport(Canvas&p,bool batch){
  int x=114,y=151,w=690,h=386;
  bool active=!library.busy;
  p.rect(x,y,w,h+69,13,tint(rail,panel,.37f),tint(border,white,.21f));
  p.rect(x+1,y+1,w-2,h,12,black);
  bool portrait=plan.shape||editing.height>editing.width;
  if(portrait){
   if(plan.shape){p.rect(350,y,218,h,3,black);picture(p,editing,350,y,218,h,plan.shape==1,plan.position);}
   else picture(p,editing,x,y,w,h);
  }else picture(p,editing,x,y,w,h,false,.5,12);
  if(active)hit(PlayPause,x,y,w,h);
  if(hover(PlayPause)&&active){
   p.circle(459,344,30,0xb70c0c0d);p.icon(player.active?0xe769:0xe768,459,344,white,23);
  }
  double len=std::max(.01,editing.duration);auto coord=[&](double v){return timelineX+float(std::clamp(v/len,0.,1.))*timelineW;};
  float start=coord(plan.from),end=coord(plan.to),pos=coord(cursor);int bar=546;
  p.line(timelineX,bar,timelineX+timelineW,bar,border,6);
  p.line(start,bar,end,bar,opacity(accent,.55f),6);
  if(pos>start)p.line(start,bar,std::min(pos,end),bar,accent,6);
  if(!batch&&side==0){
   for(int id:{EditFrom,EditTo}){
    float px=id==EditFrom?start-5:end+5;
    p.rect(px-5,bar-12,10,24,4,tint(accent,white,focus(id)*.6f));
    p.line(px,bar-5,px,bar+5,black,1.3);
    if(active)hit(id,px-8,bar-17,16,34);
   }
  }
  p.circle(pos,bar,6+focus(EditRange),white);
  if(active)hit(EditRange,timelineX,bar-15,timelineW,30);
  p.icon(player.active?0xe769:0xe768,143,575,hover(PlayPause)?accent:white,21);
  if(active)hit(PlayPause,119,558,47,42);
  bool precise=side==0||dragging;
  auto timeLabel=[&](double v){
   if(precise||editing.duration<1)return moment(v);
   return clipClock(v>=editing.duration-.001?editing.duration:std::floor(v));
  };
  p.txt(timeLabel(cursor)+L"  /  "+timeLabel(editing.duration),173,553,320,45,18,white,0,true);
  p.icon(silent||!plan.master?0xe74f:0xe767,518,575,hover(PreviewAudio)?accent:white,19);
  hit(PreviewAudio,497,557,40,40);trackSlider(p,SoundLevel,552,575,171,plan.master,active);
 }
 void sectionHeading(Canvas&p,wstring title){
  smallButton(p,SoundReturn,833,144,0xe72b,L"Назад");
  p.txt(title,882,137,297,48,24,white,0,true);
 }
 void soundPanel(Canvas&p){
  sectionHeading(p,L"Звук клипа");
  int y=197;
  if(editing.audio>1){
   wstring v=plan.audio==0?L"Раздельные дорожки":plan.audio==defaultMix(editing)?L"Общая дорожка":L"Выбранные дорожки";
   drop(p,EditAudio,v,834,y,344,43,true,0xe8d6);y+=55;
  }
  auto mask=plan.audio?plan.audio:defaultMix(editing);
  for(int j=0;j<editing.audio;j++){
   if(!(mask&(1u<<j)))continue;
   wstring name=j<int(editing.names.size())?editing.names[j]:L"Дорожка "+num(j+1);
   p.txt(name,838,y,333,22,15,white,0,true);
   trackSlider(p,TrackLevel+j,852,y+36,253,plan.levels[j],true);y+=54;
  }
  if(y<453){
   p.line(836,y+19,1177,y+19,border);
   p.txt(L"Громкость копии",837,y+32,333,37,17,white,0,true);
   p.txt(L"Ползунок под видео меняет общий уровень.",837,y+69,340,26,14,muted);
   p.txt(L"При изменении громкости звук сводится.",837,y+95,340,26,14,muted);
  }
  button(p,VolumeReset,L"Сбросить",834,582,133,48,false,true,0xe72c);
  button(p,SoundReturn,L"Готово",980,582,198,48,true);
 }
 void morePanel(Canvas&p){
  sectionHeading(p,L"Экспорт");
  p.txt(L"Профиль",834,201,340,31,16,muted);
  drop(p,ExportPrefs,profiles[plan.profile].name,834,237,344,46,true);
  p.txt(L"Размер файла, МБ",834,299,340,30,16,muted);
  segments(p,EditLimit,plan.limit,{{0,L"Авто"},{10,L"10"},{25,L"25"},{50,L"50"},{100,L"100"}},834,335,344,true);
  if(plan.shape==1){
   p.txt(L"Что оставить в кадре",834,398,340,30,16,muted);
   segments(p,FramePosition,autoCrop?-1:int(plan.position*100),{{-1,L"Авто"},{0,L"Слева"},{50,L"Центр"},{100,L"Справа"}},834,432,344,true);
  }
  if(chosen.size()>1)toggle(p,AppMix,L"Свести звук в одну дорожку",834,515,344,plan.audio!=0,true);
  else button(p,ClipSound,L"Дорожки и громкость",834,511,344,46,false,true,0xe767);
  button(p,SoundReturn,L"Готово",834,582,344,48,true);
 }
 void sharePanel(Canvas&p){
  const bool multiple=exports.size()>1;
  p.txt(L"Поделиться",846,91,334,51,28,white,0,true);
  int y=156;
  // The accent follows the hovered destination; Telegram is the initial suggestion.
  int target=keyboardId?keyboardId:hot;
  int hovered=target>SendSite&&target<SendSite+6?target-SendSite:1;
  for(int j:{1,5,4,2,3}){
   int id=SendSite+j;hit(id,846,y,333,63);
   float a=focus(id),sel=state(id,j==hovered);
   float shiftY=pressed(id)*1.8f;
   auto face=tint(tint(panel,bg,.31f),accent,.09f*a);
   auto left=tint(face,violet()?0xff9453ff:tint(accent,black,.55f),sel);
   auto right=tint(face,violet()?0xff7031ed:tint(accent,black,.68f),sel);
   if(sel>.01f)p.glow(1012,y+31,179,50,accent,.15f*sel);
   p.fade(846,y+shiftY,333,63,12,left,right,18);
   p.rect(846,y+shiftY,333,63,12,0,tint(tint(border,white,.065f),accent,sel));
   auto mark=j==5?0xffa295ff:j==1?0xff51bcff:white;
   p.rect(860,y+10+shiftY,44,43,12,opacity(mark,.069f*(1.f-sel)));
   destinationMark(p,j,882,y+31+shiftY,tint(mark,white,sel),left);
   p.txt(profiles[j].name,918,y+shiftY,226,63,20,white,0,true);
   if(j==5&&discordShrink())p.txt(L"до 10 МБ",1026,y+shiftY,102,63,14,tint(muted,white,sel),2);
   p.icon(0xe76c,1151+2*a,y+32+shiftY,white,17);
   y+=74;
  }
  p.line(847,531,1178,531,border);
  hit(EditCopy,846,550,333,56);
  p.rect(846,550+pressed(EditCopy),333,56,12,tint(soft,accent,.14f*focus(EditCopy)),tint(border,accent,focus(EditCopy)));
  p.icon(0xe8c8,880,578,white,22);
  p.txt(multiple?L"Скопировать файлы":L"Скопировать файл",910,550,257,56,18,white,0,true);
  if(!multiple){
   segments(p,EditFormat,plan.shape,{{0,L"Исходный"},{1,L"9:16"},{2,L"С полями"}},114,621,404,true);
   button(p,ClipReturn,L"Длина и размер",530,621,187,46,false,true,0xe8b1);
   button(p,ClipSound,L"",729,621,75,46,false,editing.audio>0);
   p.icon(0xe9e9,766,644,editing.audio?white:muted,21);
   if(hover(ClipSound))hint=L"Громкость и дорожки";
  }else p.txt(num(int(exports.size()))+L" клипов готово",115,621,460,46,18,white);
  button(p,EditShow,L"В папке",846,621,333,46,false,true,0xe838);
  if(!hint.empty()&&message.empty()){
   p.rect(554,485,240,37,8,panel,border);p.txt(hint,559,485,230,37,15,white,1,true);hint.clear();
  }
 }
 void editHeader(Canvas&p,bool batch){
  hint.clear();
  const bool ready=!finishedCopy.empty();
  const bool share=side==SharePicker&&!library.busy;
  smallButton(p,EditDone,114,94,0xe72b,L"К списку клипов",true);
  if(share){
   p.circle(187,112,17,green);p.line(180,112,185,117,black,3);p.line(185,117,195,106,black,3);
   auto title=ready?(exports.size()>1?L"Копии готовы":L"Копия готова"):nativeClip?L"Клип сохранён":L"Клип открыт";
   p.txt(title,219,83,417,56,30,white,0,true);
  }else p.txt(batch?L"Экспорт   ·   "+num(int(chosen.size())):shortName(editing.path),166,84,498,54,23,white,0,true);
  if(!batch&&editing.path.parent_path()==c.folder)smallButton(p,EditorDelete,713,94,0xe74d,L"В корзину",!library.busy);
  smallButton(p,EditOpen,768,94,0xe8a7,L"Открыть файл",!library.busy);
  p.fade(817,85,392,592,19,tint(panel,accent,.038f),tint(panel,bg,.58f),62);
  p.rect(817,85,392,592,19,0,border);
 }
 void trimPanel(Canvas&p,bool batch){
  p.txt(L"Формат",834,136,275,42,22,white,0,true);smallButton(p,ClipOptions,1141,140,0xe9e9,L"Профиль и размер файла");
  segments(p,EditFormat,plan.shape,{{0,L"Исходный"},{1,L"9:16"},{2,L"С полями"}},834,192,344,true);
  if(!batch){
   p.txt(L"Длина",834,255,140,41,20,white,0,true);
   p.txt(moment(plan.to-plan.from),964,255,213,41,19,accent,2,true);
   button(p,EditPreview,L"С "+moment(plan.from),834,310,141,42);
   button(p,EditSave,L"До "+moment(plan.to),984,310,145,42);
   smallButton(p,EditReset,1142,314,0xe72c,L"Сбросить границы");
   p.txt(L"Потяните за края полосы под видео.",836,360,342,29,15,muted);
   button(p,ClipSound,L"Звук и громкость",834,406,344,46,false,true,0xe767);
  }else{
   p.txt(L"Клипы сохранятся отдельными файлами.",834,265,344,48,15,muted);
   toggle(p,AppMix,L"Свести звук в одну дорожку",834,331,344,plan.audio!=0);
  }
  p.line(834,481,1178,481,border);
  if(!batch)button(p,SharePicker,L"Поделиться",834,506,344,49,false,true,0xe72d);
  button(p,ExportNow,batch?L"Сохранить копии":L"Сохранить копию",834,573,344,56,true,true,0xe74e);
  if(hover(EditPreview)||hover(EditSave))hint=L"Поставить границу на текущем кадре";
 }
 void editor(Canvas&p){
  bool batch=chosen.size()>1;editHeader(p,batch);transport(p,batch);
  if(library.busy){p.txt(L"Сохраняю копию",834,261,344,61,24,white,0,true);progress(p,834,354,344);}
  else if(side==ClipSound)soundPanel(p);
  else if(side==ClipOptions)morePanel(p);
  else if(side==SharePicker||!finishedCopy.empty())sharePanel(p);
  else trimPanel(p,batch);
  if(!hint.empty()&&message.empty())p.txt(hint,114,637,690,33,14,muted,1);
 }
