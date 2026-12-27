 void segments(Canvas&p,int id,int selected,const std::vector<std::pair<int,wstring>>&values,float x,float y,float width,bool enabled){
  float w=(width-8-(values.size()-1)*4)/values.size();
  p.rect(x,y,width,46,13,tint(rail,bg,.5f),border);
  for(auto&entry:values){
   int target=InlineOpt+int(rowLinks.size());
   rowLinks.push_back({id,entry.first});bool on=selected==entry.first;
   float a=enabled?focus(target):0.f,b=state(target,on),d=enabled?pressed(target):0;
   float pos=x+4;
   if(enabled)hit(target,pos,y+4,w,38);
   p.rect(pos,y+4+d,w,38,9,tint(tint(bg,soft,a),tint(tint(panel,accent,.26f),tint(soft,accent,.32f),a),b),
          opacity(accent,b*.52f));
   p.txt(entry.second,pos+1,y+3+d,w-2,39,14,tint(tint(muted,white,a),enabled?white:muted,b),1,true);
   x+=w+4;
  }
 }
 void settingsRow(Canvas&p,int id,wstring title,wstring value,int y,bool active=true,wchar_t ico=0){
  if(active)hit(id,282,y,664,50);
  float a=active?focus(id):0;
  p.rect(282,y,664,50,11,tint(panel,tint(soft,accent,.1f),a),tint(border,accent,a*.75f));
  if(ico)p.icon(ico,309,y+25,accent,17);
  p.txt(title,ico?337:300,y,250,49,16,active?white:muted,0,true);
  p.txt(value,541,y,361,49,15,active?tint(white,accent,.42f):muted,2,true);
  p.icon(0xe76c,921+a*3,y+25,muted,12);
 }
 void sheetTransition(Canvas&p){
  bool closing=!sheet;
  float t=motion.allowed?(closing?1-std::clamp(float(motion.now-closedAt)/160,0.f,1.f):std::clamp(float(motion.now-openedAt)/220,0.f,1.f)):closing?0.f:1.f;
  if(closing&&(!lastSheet||t==0||!p.d)){lastSheet=0;return;}
  if(t>0&&t<1)motion.repaint=true;
  size_t hits=targets.size();
  if(closing){
   sheet=lastSheet;firstRow=lastFirst;selection=lastSelection;options.swap(lastOptions);
   sheetTitle.swap(lastTitle);sheetHint.swap(lastHint);
  }
  bool fade=p.d&&t<1;
  if(fade)p.d->rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(),nullptr,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,D2D1::IdentityMatrix(),t*t*(3-2*t)),nullptr);
  drawSheet(p,t);
  if(fade)p.d->rt->PopLayer();
  if(closing){
   sheet=0;firstRow=0;selection=-1;options.swap(lastOptions);
   sheetTitle.swap(lastTitle);sheetHint.swap(lastHint);targets.resize(hits);
  }
 }
 void drawSheet(Canvas&p,float t){
  bool dir=sheet==FolderBtn,quickMenu=sheet==QuickBtn;
  bool contextual=sheet==ExportPrefs||sheet==SourceBtn||sheet==InputID||sheet==OutputID||sheet==EditAudio||sheet==Adapters||sheet==Method||sheet==Codecs;
  int count=std::min(pageRows,int(options.size()));
  bool paged=options.size()>pageRows;
  float w=dir?650:quickMenu?381:contextual?522:432;
  float ht=sheet==DeleteAsk?211:dir?(naming?235:475):quickMenu?386:82+std::max(1,count)*48+(paged?53:0);
  if(sheet==CustomAudio)ht+=55;
  float x=(W-w)*.5f,y=(H-ht)*.5f;
  if(quickMenu){x=882-w;y=68;}
  else if(sheet==SortClips){x=1050-w;y=142;}
  else if(tab==MainTab){x=sheet==SourceBtn?48:1143-w;y=std::clamp(sheet==SourceBtn?157.f:477.f,48.f,H-ht-38.f);}
  else if(tab==PrefsTab&&!dir)x=1121-w;
  float ease=1-(1-t)*(1-t)*(1-t);
  if(t<1)motion.repaint=true;
  y+=(quickMenu?-12:12)*(1-ease);
  p.rect(0,0,W,H,0,opacity(0xff04050b,.31f*ease));
  for(int j=10;j>0;--j)p.rect(x-j,y-j+4,w+2*j,ht+2*j,17+j,opacity(0xff03030a,.045f*ease));
  p.fade(x,y,w,ht,17,tint(panel,accent,.09f),rail,78);
  p.rect(x,y,w,ht,17,0,tint(border,accent,.28f));
  p.txt(sheetTitle,x+20,y+10,w-78,42,18,white,0,true);
  hit(ChoiceBack,x+w-50,y+11,34,34);
  p.rect(x+w-50,y+11,34,34,9,opacity(white,.065f*focus(ChoiceBack)));
  p.icon(0xe711,x+w-33,y+28,tint(muted,white,focus(ChoiceBack)),14);
  float left=x+14,top=y+60,rw=w-28;
  if(sheet==DeleteAsk){
   p.icon(0xe74d,left+24,top+14,red,19);
   p.txt(shortName(pendingClip),left+47,top,rw-54,29,16,white,0,true);
   p.txt(ncLang::pick(L"Переместить файл в корзину Windows?",L"Move this file to the Recycle Bin?"),left+10,top+36,rw-20,28,15,muted);
   button(p,ChoiceBack,ncLang::pick(L"Отмена",L"Cancel"),left+6,top+85,178,45);
   hit(DeleteYes,left+192,top+85,rw-198,45);
   p.fade(left+192,top+85+pressed(DeleteYes),rw-198,45,11,tint(0xffcb2849,red,focus(DeleteYes)),0xffaa183b,12);
   p.txt(ncLang::pick(L"В корзину",L"Move to bin"),left+192,top+85,rw-198,45,16,white,1,true);
  }else if(quickMenu){
   bool ready=s.ready&&!s.busy&&!leaving;
   auto row=[&](int i,int id,wstring title,int k,bool enabled,DWORD color,wchar_t icon){
    float py=top+52*i;if(enabled)hit(id,left,py,rw,46);
    float a=enabled?focus(id):0;
    p.rect(left,py,rw,46,10,tint(panel,tint(soft,accent,.1f),a),opacity(color,.09f+a*.42f));
    p.icon(icon,left+23,py+23,enabled?color:muted,16);
    p.txt(title,left+45,py,rw-140,46,15,enabled?white:muted,0,true);
    if(k>=0)p.txt(key(k).empty()?ncLang::pick(L"Занято",L"Busy"):key(k),left+rw-95,py,80,46,13,muted,2);
    else p.icon(0xe76c,left+rw-23,py+23,muted,12);
   };
   row(0,RecBtn,s.record?ncLang::pick(L"Остановить запись",L"Stop recording"):ncLang::pick(L"Начать запись",L"Start recording"),2,ready&&!s.waiting,red,0xe7c8);
   row(1,BufBtn,s.buffer?ncLang::pick(L"Выключить повтор",L"Turn off replay"):ncLang::pick(L"Включить повтор",L"Turn on replay"),0,ready&&!s.saving,green,0xe72c);
   row(2,SaveBtn,s.saving?ncLang::pick(L"Сохранение…",L"Saving…"):ncLang::pick(L"Сохранить повтор",L"Save replay"),1,ready&&s.buffer&&s.source&&!s.saving,accent,0xe74e);
   row(3,MicBtn,c.mic&&(!live()||!s.muted)?ncLang::pick(L"Отключить микрофон",L"Mute microphone"):ncLang::pick(L"Включить микрофон",L"Unmute microphone"),3,ready&&(!live()||c.mic)&&!s.waiting,accent,0xe720);
   row(4,FilesTab,ncLang::pick(L"Мои клипы",L"My clips"),-1,true,accent,0xe8b2);
   row(5,PrefsTab,ncLang::pick(L"Настройки",L"Settings"),-1,true,accent,0xe713);
  }else if(dir&&naming){
   p.txt(ncLang::pick(L"Имя новой папки",L"New folder name"),left+7,top,rw-14,27,15,muted);
   p.rect(left,top+36,rw,45,10,soft,accent);
   p.txt(draft+L"│",left+15,top+36,rw-30,45,16);
   button(p,FolderNew,ncLang::pick(L"Отмена",L"Cancel"),left,y+ht-62,128,44);
   button(p,FolderApply,ncLang::pick(L"Создать",L"Create"),left+rw-148,y+ht-62,148,44,true);
  }else{
   if(dir){
    auto path=sheetHint;if(path.size()>75)path=L"…"+path.substr(path.size()-74);
    p.txt(path,left+4,y+49,rw-8,30,14,muted);
    button(p,FolderRoots,ncLang::pick(L"Диски",L"Drives"),left,y+89,82,35);
    button(p,FolderParent,ncLang::pick(L"Выше",L"Up"),left+90,y+89,81,35,false,!directory.empty());
    button(p,FolderPaste,ncLang::pick(L"Вставить путь",L"Paste path"),left+179,y+89,131,35);
    button(p,FolderNew,ncLang::pick(L"Новая папка",L"New folder"),left+318,y+89,124,35,false,!directory.empty());
    button(p,FolderApply,ncLang::pick(L"Сохранять сюда",L"Save here"),left+452,y+89,170,35,true,!directory.empty());top=y+136;
   }
   if(options.empty())p.txt(dir?ncLang::pick(L"Нет вложенных папок",L"No subfolders"):ncLang::pick(L"Нет доступных устройств или окон",L"No devices or windows available"),left,top,rw,43,15,muted,1);
   float step=dir?45:48;
   for(int j=0;j<count&&j+firstRow<int(options.size());++j){
    auto&item=options[j+firstRow];int id=Opt+j;
    bool on=sheet==CustomAudio?(mixDraft&(1u<<j)):firstRow+j==selection,mark=cursorRow==firstRow+j;
    float a=focus(id),py=top+step*j+pressed(id),rh=step-5,cy=py+rh*.5f;
    hit(id,left,top+j*step,rw,rh);
    p.rect(left,py,rw,rh,10,tint(on?tint(panel,accent,.19f):panel,tint(soft,accent,.1f),a),tint(on?accent:mark?tint(border,accent,.5f):border,accent,a*.75f));
    if(sheet==ExportPrefs){
     profileSign(p,item.value,left+25,cy);
     p.txt(item.name,left+49,py,177,rh,15,white,0,true);
     p.txt(item.help,left+222,py,rw-265,rh,13.5f,on?white:muted,2);
     if(on)p.icon(0xe73e,left+rw-22,cy,green,15);
     else p.icon(0xe76c,left+rw-22+a*2,cy,tint(muted,white,a),11);
     continue;
    }
    if(dir)p.icon(0xe838,left+21,cy,accent);
    else if(on){p.circle(left+21,cy,9,accent);p.line(left+17,cy,left+20,cy+3,white,1.7);p.line(left+20,cy+3,left+25,cy-3,white,1.7);}
    else p.arc(left+21,cy,7,0,360,0xff55566b,1.5);
    float space=item.help.empty()?rw-56:(rw-52)*.49f;
    p.txt(item.name,left+41,py,space,rh,14.5,white,0,true);
    if(!item.help.empty())p.txt(item.help,left+42+space,py,rw-space-54,rh,13,on?white:muted,2);
   }
   if(sheet==CustomAudio)button(p,ConfirmAudio,ncLang::pick(L"Применить",L"Apply"),left,y+ht-62,rw,44,true,mixDraft!=0);
   if(paged){
    button(p,ChoicePrev,ncLang::pick(L"Назад",L"Back"),left,y+ht-55,102,38,false,firstRow>0);
    button(p,ChoiceNext,ncLang::pick(L"Далее",L"Next"),left+rw-102,y+ht-55,102,38,false,firstRow+pageRows<int(options.size()));
    p.txt(num(firstRow/pageRows+1)+L" / "+num((int(options.size())+pageRows-1)/pageRows),left+108,y+ht-55,rw-216,38,14,muted,1);
   }
  }
  hit(SheetMask,x,y,w,ht);
  if(t<1&&!p.d)p.rect(x,y,w,ht,17,opacity(0xff191a22,.65f*(1-ease)));
 }
