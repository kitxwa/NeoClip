 struct Profile {const wchar_t *name,*note;int shape,limit;};
 static std::array<Profile,6> profileList(){return {{
  {ncLang::pick(L"Оригинал",L"Original"),ncLang::pick(L"Сохранить качество и дорожки",L"Keep quality and tracks"),0,0},
  {L"Telegram",ncLang::pick(L"Весь кадр  ·  до 25 МБ",L"Full frame  ·  up to 25 MB"),0,25},
  {L"YouTube Shorts",ncLang::pick(L"9:16  ·  16 Мбит/с",L"9:16  ·  16 Mbps"),1,0},
  {L"Instagram Reels",ncLang::pick(L"9:16  ·  12 Мбит/с",L"9:16  ·  12 Mbps"),1,0},
  {L"TikTok",ncLang::pick(L"9:16  ·  10 Мбит/с",L"9:16  ·  10 Mbps"),1,0},
  {L"Discord",ncLang::pick(L"Весь кадр  ·  до 10 МБ",L"Full frame  ·  up to 10 MB"),0,10}
 }};}
 std::array<Profile,6> profiles=profileList();
 void profileSign(Canvas&p,int index,float x,float y){
  constexpr DWORD base[]={0xff9576ff,0xff38b6ff,0xffff475c,0xffa053fc,0xff292536,0xff7c8bff};
  constexpr DWORD bottom[]={0xff47339f,0xff087ed3,0xffb40031,0xffff5b40,0xff060711,0xff5146d9};
  p.fade(x-14,y-14,28,28,9,base[index],bottom[index],69);
  if(index==3){
   p.rect(x-7,y-7,14,14,4,0,white);p.arc(x,y,3.4f,0,360,white,1.4f);p.circle(x+4,y-4,1,white);
  }else if(index==4){
   p.icon(0xe8d6,x-1,y,0xff41f7eb,15);p.icon(0xe8d6,x+1,y+1,0xffff4f80,15);p.icon(0xe8d6,x,y,white,15);
  }else if(index==5){
   p.rect(x-8,y-6,16,12,5,white);
   p.circle(x-3,y,1.6f,bottom[5]);p.circle(x+3,y,1.6f,bottom[5]);
  }else p.icon(index==0?0xe74e:index==1?0xe724:0xe768,x,y,white,14);
 }
 // Vector marks keep the platform buttons sharp at every display scale.
 void destinationMark(Canvas&p,int index,float x,float y,DWORD face,DWORD bgColor){
  if(index==1){
   p.polygon(x,y,1,face,{{-17,-2},{16,-15},{11,14},{-3,5},{10,-8},{-8,3}});
   p.polygon(x,y,1,face,{{-6,5},{-5,12},{-1,8}});
  }else if(index==5){
   p.polygon(x,y,1,face,{{-18,8},{-17,0},{-13,-10},{-6,-13},{-5,-10},{5,-10},{6,-13},{13,-10},{17,0},{18,8},{10,13},{7,9},{12,6},{6,8},{-6,8},{-12,6},{-7,9},{-10,13}});
   p.circle(x-6,y,3.1f,bgColor);p.circle(x+6,y,3.1f,bgColor);
  }else if(index==4){
   auto note=[&](float a,float b,DWORD ink){
    p.arc(a-5,b+6,6,0,360,ink,4.7f);
    p.line(a+1,b+6,a+1,b-13,ink,4.8f);p.arc(a+10,b-14,9,90,90,ink,4.8f);
   };
   note(x-2,y-1,0xff38f4f4);note(x+2,y+1,0xffff2455);note(x,y,white);
  }else if(index==2){
   p.line(x-6,y-3,x+5,y-9,0xffff123a,16);p.line(x-5,y+9,x+6,y+3,0xffff123a,16);
   p.polygon(x,y,1,white,{{-3,-5},{6,0},{-3,5}});
  }else if(index==3){
   p.fade(x-15,y-15,30,30,9,0xff922bf5,0xffff832b,70);
   p.rect(x-10,y-10,20,20,6,0,white);p.rect(x-9,y-9,18,18,5,0,white);
   p.arc(x,y,4.7f,0,360,white,2);p.circle(x+5,y-5,1.3f,white);
  }
 }
 fs::path pendingClip;
 uintmax_t pendingSize=0;
 uint64_t pendingDate{};
 bool recycling=false;
 void askDelete(const fs::path& path){
  if(library.busy||recycling)return;
  auto it=std::find_if(files.begin(),files.end(),[&](auto&clip){return clip.file==path;});
  if(it==files.end()||path==s.recordingPath||!recycle::ordinary(path)){notify(ncLang::pick(L"Клип недоступен",L"Clip unavailable"),true);return;}
  player.stop();pendingClip=path;pendingSize=it->bytes;pendingDate=it->date;openSheet(DeleteAsk);
 }
 void confirmDelete(){
  if(sheet!=DeleteAsk||library.busy||recycling)return;
  const auto file=pendingClip;closeSheet();
  WIN32_FILE_ATTRIBUTE_DATA attrs{};
  if(file.empty()||file.parent_path()!=c.folder||file==s.recordingPath||
    !GetFileAttributesExW(file.c_str(),GetFileExInfoStandard,&attrs)||
    (attrs.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||
    ((uint64_t(attrs.nFileSizeHigh)<<32)|attrs.nFileSizeLow)!=pendingSize||stampValue(attrs.ftLastWriteTime)!=pendingDate){
   notify(ncLang::pick(L"Файл изменился. Обновите список клипов.",L"File changed. Refresh your clips."),true);return;
  }
  library.reset();recycling=true;
  bool removed=recycle::send(file);recycling=false;
  if(!removed){notify(ncLang::pick(L"Не удалось переместить клип в корзину. Проверьте доступ к файлу.",L"Could not move clip to the Recycle Bin. Check file access."),true);return;}
  if(editing.path==file)editing={};
  if(finishedCopy==file)finishedCopy.clear();
  std::erase_if(chosen,[&](auto&v){return v.path==file;});
  int first=offset;scan();offset=std::min(first,std::max(0,int(files.size())-1)/6*6);
  notify(ncLang::pick(L"Клип в корзине Windows",L"Clip moved to Recycle Bin"));
 }
 studio::Library library;
 studio::Player player;bool silent=false;
 void play(){
  if(player.active){player.stop();redraw();return;}
  if(editing.path.empty()||library.busy)return;
  auto playPlan=plan;playPlan.monoVoice=c.micMono;
  if(!playPlan.audio)playPlan.audio=defaultMix(editing);
  if(cursor>=plan.from&&cursor<plan.to-.08)playPlan.from=cursor;
  player.play(h,playPlan,silent);redraw();
 }
 void playerFrame(){
  std::lock_guard lock(player.guard);
  if(!player.error.empty()){notify(player.error,true);player.error.clear();}
  auto &pic=player.pending;
  if(pic.pixels&&pic.path==editing.path){
   editing.w=pic.w;editing.h=pic.h;editing.pixels=std::move(pic.pixels);cursor=pic.second;
  }
  redraw();
 }
 studio::Shot editing;
 studio::Plan plan;
 std::vector<studio::Shot> chosen;
 fs::path finishedCopy,pendingImport;
 int pendingDest=0;
 void importClip(const fs::path&path){
  if(library.busy||!s.ready||path.empty()||path==s.recordingPath||!recycle::ordinary(path)){notify(ncLang::pick(L"Файл пока недоступен",L"File unavailable"),true);return;}
  if(_wcsicmp(path.extension().c_str(),L".mp4")){notify(ncLang::pick(L"Выберите файл MP4",L"Select an MP4 file"),true);return;}
  click(FilesTab);pendingImport=path;library.request(path,-1,true);redraw();
 }
 handoff::Card shareCard;
 handoff::Files exports;
 int shareProfile=0;
 double cursor=0,autoPos=.5;bool autoCrop=true;
 int dragging=0;
 static unsigned defaultMix(const studio::Shot&v){
  auto bits=(1u<<v.audio)-1;
  return v.audio>1&&!v.names.empty()&&v.names.front()==ncLang::pick(L"Общая",L"Mix")?bits&~1u:bits;
 }
 static wstring moment(double sec){
  return clipTime(sec,true);
 }
 static wstring sizeLabel(uintmax_t bytes){
  return bytes<1000000?ncLang::pick(L"< 1 МБ",L"< 1 MB"):bytes<1000000000?num(int(bytes/1000000))+ncLang::pick(L" МБ",L" MB"):num(int(bytes/1000000000))+ncLang::pick(L",",L".")+num(int(bytes/100000000%10))+ncLang::pick(L" ГБ",L" GB");
 }
 static wstring shortName(const fs::path&path){
  auto file=path.stem().wstring();
  if(!file.starts_with(L"Clip_")&&!file.starts_with(L"Recording_")&&!file.starts_with(L"Replay_"))return file;
  if(file.starts_with(L"Clip_Auto_"))file.erase(5,5);
  auto i=file.find(L'_');
  auto type=file.starts_with(L"Clip_")?ncLang::pick(L"Копия",L"Copy"):file.starts_with(L"Replay_")?ncLang::pick(L"Повтор",L"Replay"):ncLang::pick(L"Запись",L"Recording");
  if(i==wstring::npos||file.size()<i+16)return file;
  auto t=file.substr(i+1);
  return wstring(type)+L"   ·   "+t.substr(6,2)+L"."+t.substr(4,2)+L"   "+t.substr(9,2)+L":"+t.substr(11,2)+L":"+t.substr(13,2);
 }
 void copyFiles(const handoff::Files&items){
  check(!items.empty(),ncLang::pick("Нет файлов","No files"));
  wstring path;
  for(const auto&file:items){check(recycle::ordinary(file),ncLang::pick("Файл недоступен","File unavailable"));path+=file.wstring();path.push_back(0);}
  auto length=(path.size()+1)*sizeof(wchar_t);
  auto block=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DROPFILES)+length);
  check(block,ncLang::pick("Мало памяти","Low memory"));auto drop=(DROPFILES*)GlobalLock(block);
  if(!drop){GlobalFree(block);throw std::runtime_error(ncLang::pick("Не удалось скопировать клип","Could not copy clip"));}
  drop->pFiles=sizeof(DROPFILES);drop->fWide=TRUE;memcpy(drop+1,path.c_str(),length-2);GlobalUnlock(block);
  bool ok=false;if(OpenClipboard(h)){if(EmptyClipboard())ok=SetClipboardData(CF_HDROP,block)!=nullptr;CloseClipboard();}
  if(!ok){GlobalFree(block);notify(ncLang::pick(L"Буфер обмена занят",L"Clipboard busy"),true);}else notify(ncLang::pick(L"Скопировано. Вставьте с помощью Ctrl+V",L"Copied. Press Ctrl+V to paste"));
 }
 void copyFile(const fs::path&file){copyFiles({file});}
 // The QA harness checks the exact file list without ever contacting a service.
 void deliver(int dest,const handoff::Files&paths){
  try{
   check(handoff::web(dest)&&handoff::valid(paths),ncLang::pick("Файл недоступен","File unavailable"));
   if(testing){shareCard.profile=dest;shareCard.files=paths;return;}
   shareCard.send(h,dest,profiles.at(dest).name,paths);
  }catch(const std::exception&e){notify(wide(e.what()),true);}
 }
 uintmax_t inputBytes=0,preparedBytes=0;
 bool nativeClip=false;
 bool discordShrink()const{
  return plan.limit==0&&(finishedCopy.empty()?inputBytes>10000000:exports.size()==1&&preparedBytes>10000000);
 }
 bool needsCopy() const{
  return plan.shape||plan.limit||plan.profile||plan.from>.00001||plan.to<editing.duration-.00001||
   plan.audio||plan.master!=100||!nativeClip;
 }
 void shareNow(int dest){
  if(library.busy||editing.path.empty())return;
  bool shrink=dest==5&&discordShrink();
  if(!finishedCopy.empty()&&!shrink){if(dest)deliver(dest,exports);else copyFiles(exports);return;}
  if(!needsCopy()&&!shrink){if(dest)deliver(dest,{editing.path});else copyFile(editing.path);return;}
  auto out=plan;out.directory=c.folder;out.monoVoice=c.micMono;
  if(shrink)out.limit=10;
  if(out.master!=100&&!out.audio)out.audio=defaultMix(editing);
  player.stop();pendingDest=dest?dest:-1;library.submit({out});redraw();
 }
 void collect(){
  bool changed=library.busy;
  for(auto &item:library.take()){
   changed=true;
   if(item.done){
    bool here=tab==FilesTab&&editing.path==item.source;
    int dest=pendingDest;pendingDest=0;
    if(here&&item.error.empty()){
     finishedCopy=item.file;exports=std::move(item.outputs);shareProfile=item.profile;side=SharePicker;
     std::error_code ec;preparedBytes=fs::file_size(item.file,ec);if(ec)preparedBytes=0;
     if(dest&&!leaving&&(testing||GetForegroundWindow()==h)){
      if(dest>0)deliver(dest,exports);
      else try{copyFiles(exports);}catch(const std::exception&e){notify(wide(e.what()),true);}
     }else if(dest)notify(ncLang::pick(L"Копия готова. Выберите, куда отправить.",L"Copy ready. Choose where to send it."));
    }
    chosen.clear();scan();
    if(here&&item.error.empty())continue;
    if(item.error.empty())notify(item.saved>1?ncLang::pick(L"Готово копий   ·   ",L"Copies ready   ·   ")+num(item.saved):ncLang::pick(L"Копия сохранена   ·   ",L"Copy saved   ·   ")+shortName(item.file));
    else notify(item.error+(item.saved?ncLang::pick(L"   ·   Сохранено ",L"   ·   Saved ")+num(item.saved):L""),!library.feedback.cancel);
   }else if(item.editor&&item.frame.path==pendingImport&&!pendingImport.empty()){
    pendingImport.clear();
    if(item.frame.pixels&&tab==FilesTab)startEditor(item.frame);
    else notify(item.frame.error,true);
   }else if(item.editor){
    if(!player.active&&item.frame.path==editing.path&&item.frame.pixels&&std::abs(cursor-item.frame.second)<.0001)editing=std::move(item.frame);
   }else for(int i=offset;i<std::min(offset+6,int(files.size()));++i)
     if(files[i].file==item.frame.path){files[i].pic=std::move(item.frame);break;}
  }
  if(changed)redraw();
 }
 void startEditor(const studio::Shot&shot){
  if(!shot.pixels){notify(shot.error.empty()?ncLang::pick(L"Подождите, загружаю кадр",L"Loading frame…"):shot.error,true);return;}
  player.stop();if(!testing)silent=false;side=returnSide=0;searching=false;editing=shot;autoPos=studio::framing(shot);autoCrop=true;plan={};plan.source=shot.path;plan.to=shot.duration;
  std::error_code ec;inputBytes=fs::file_size(shot.path,ec);if(ec)inputBytes=0;
  plan.directory=c.folder;nativeClip=shot.path.parent_path()==c.folder&&handoff::valid({shot.path});
  if(chosen.size()<2){
   side=SharePicker;
   if(shot.audio>1)plan.audio=defaultMix(shot);
  }
  finishedCopy.clear();exports.clear();pendingDest=0;
  cursor=0;library.request(shot.path,cursor,true);hot=down=0;redraw();
 }
 void seekPreview(double time){
  if(player.active)player.stop();
  cursor=std::clamp(time,0.,editing.duration);
  library.request(editing.path,cursor,true);redraw();
 }
 static constexpr int timelineX=130,timelineW=656;
 bool resumeAfterDrag=false;
 int side=0,returnSide=0;
 int trackX=0,trackWidth=0;
 void touched(){
  finishedCopy.clear();exports.clear();
 }
 void gainAt(int px){
  bool master=down==SoundLevel;
  int level=std::clamp(int(std::lround(200*((px-ox)/scale-contentOffset-trackX)/trackWidth)),0,200);
  if(master){plan.master=level;silent=false;player.gain=level;}
  else if(down>=TrackLevel&&down<TrackLevel+6){
   plan.levels[down-TrackLevel]=level;
  }else return;
  if(!plan.audio)plan.audio=defaultMix(editing);
  touched();redraw();
 }
 bool mixerDown()const{return down==SoundLevel||(down>=TrackLevel&&down<TrackLevel+6);}
 void drag(int px){
  if(editing.path.empty()||library.busy)return;
  auto time=std::clamp(((px-ox)/scale-contentOffset-timelineX)/timelineW,0.f,1.f)*editing.duration;
  double minimum=std::min(.2,editing.duration);
  if(dragging==EditFrom){time=plan.from=std::clamp(time,0.,std::max(0.,plan.to-minimum));touched();}
  if(dragging==EditTo){time=plan.to=std::clamp(time,std::min(editing.duration,plan.from+minimum),editing.duration);touched();}
  seekPreview(time);
 }
 bool editorKey(UINT key){
  if(key==VK_DELETE&&tab==FilesTab&&chosen.size()<2){askDelete(editing.path);return true;}
  if(key==VK_SPACE){play();return true;}
  if(key=='C'&&(GetKeyState(VK_CONTROL)&0x8000)&&side==SharePicker){click(EditCopy);return true;}
  if(key==VK_ESCAPE){player.stop();if(side==ClipSound)side=returnSide;else if(side==ClipOptions)side=0;else if(!side&&chosen.size()<2)side=SharePicker;else click(EditDone);redraw();return true;}
  if(key==VK_LEFT||key==VK_RIGHT){seekPreview(cursor+(key==VK_LEFT?-1:1)*((GetKeyState(VK_SHIFT)&0x8000)?1.:1./std::max(1,editing.fps)));return true;}
  return false;
 }
 bool galleryAction(int id){
  if(tab!=FilesTab)return false;
  if(id==ClipSound||id==ClipOptions||id==SoundReturn){
   if(id==ClipSound)returnSide=side;
   if(id==SoundReturn)side=side==ClipSound?returnSide:0;
   else side=id;
   redraw();return true;
  }
  if(id==VolumeReset){
   plan.levels.fill(100);plan.master=100;silent=false;player.gain=100;
   plan.audio=plan.shape||plan.profile||plan.limit||editing.audio>1?defaultMix(editing):0;touched();redraw();return true;
  }
  if(id>=SendSite&&id<SendSite+6){
   int profile=id-SendSite;
   if(profile)shareNow(profile);
   return true;
  }
  if(id==ShareChosen){if(chosen.size()==1){auto one=chosen.front();chosen.clear();startEditor(one);}return true;}
  if(id==SharePicker){side=SharePicker;redraw();return true;}
  if(id==ClipReturn){touched();side=0;redraw();return true;}
  if(id==DeleteYes){confirmDelete();return true;}
  if(id==EditorDelete){askDelete(editing.path);return true;}
  if(id>=TrashBtn&&id<TrashBtn+6){
   int i=offset+id-TrashBtn;if(i<int(files.size()))askDelete(files[i].file);return true;
  }
  if(id==ExportPrefs){if(!library.busy)openSheet(ExportPrefs);return true;}
  if(id>=ShareBtn&&id<ShareBtn+6){
   int i=offset+id-ShareBtn;
   if(!library.busy&&i<int(files.size())&&files[i].pic.pixels){
    chosen.clear();startEditor(files[i].pic);
   }
   return true;
  }
  if(id==AppMix){plan.audio=plan.audio?0:defaultMix(editing);touched();redraw();return true;}
  if(id==PlayPause){play();return true;}
  if(id==PreviewAudio){silent=!silent;player.gain=silent?0:plan.master;redraw();return true;}
  if(id==EditCancel){pendingDest=0;library.feedback.cancel=true;return true;}
  if(id==EditDone){player.stop();pendingDest=0;editing={};chosen.clear();finishedCopy.clear();exports.clear();redraw();return true;}
  if(id==EditOpen){open(editing.path);return true;}
  if(id==EditCopy){shareNow(0);return true;}
  if(id==EditShow){open(finishedCopy.empty()?editing.path:finishedCopy,true);return true;}
  if(id==EditAudio&&!library.busy){openSheet(EditAudio);return true;}
  if(id==EditReset||id==EditPreview||id==EditSave)touched();
  if(id==EditReset){plan.from=0;plan.to=editing.duration;seekPreview(0);return true;}
  if(id==EditPreview){plan.from=std::min(cursor,std::max(0.,plan.to-.2));redraw();return true;}
  if(id==EditSave){plan.to=std::max(cursor,std::min(editing.duration,plan.from+.2));redraw();return true;}
  if(id==ExportNow&&!library.busy){
   player.stop();
   plan.monoVoice=c.micMono;
   if(plan.master!=100||std::any_of(plan.levels.begin(),plan.levels.end(),[](int g){return g!=100;}))
    if(!plan.audio)plan.audio=defaultMix(editing);
   std::vector<studio::Plan> jobs;
   if(chosen.size()>1)for(auto&item:chosen){
    auto job=plan;job.source=item.path;job.to=item.duration;job.from=0;
    if(autoCrop)job.position=studio::framing(item);
    if(job.audio)job.audio=defaultMix(item);jobs.push_back(job);
   }else jobs.push_back(plan);
   finishedCopy.clear();library.submit(std::move(jobs));redraw();return true;
  }
  if(id==QueueExport&&!chosen.empty()){startEditor(chosen.front());side=0;return true;}
  if((id>=EditBtn&&id<EditBtn+6)||(id>=CopyBtn&&id<CopyBtn+6)||(id>=PickFile&&id<PickFile+6)){
   int i=offset+(id>=PickFile?id-PickFile:id>=CopyBtn?id-CopyBtn:id-EditBtn);
   if(i>=int(files.size()))return true;
   auto&clip=files[i];
   if(id>=PickFile){
    auto it=std::find_if(chosen.begin(),chosen.end(),[&](auto&v){return v.path==clip.file;});
    if(it!=chosen.end())chosen.erase(it);else if(clip.pic.pixels)chosen.push_back(clip.pic);
    redraw();
   }else if(id>=CopyBtn)copyFile(clip.file);
   else if(clip.pic.interrupted){
    studio::Plan salvage;salvage.source=clip.file;salvage.recovery=true;finishedCopy.clear();library.submit({salvage});
   }else{chosen.clear();startEditor(clip.pic);}
   return true;
  }
  return false;
 }
 void picture(Canvas&p,const studio::Shot&v,float x,float y,float w,float h,bool cover=false,double pos=.5,float radius=0,bool alpha=false,float cropY=-1,float zoom=1.f,float alphaScale=1.f){
  if(!v.pixels||!v.w||!v.h)return;
  float ratio=cover?std::max(w/v.w,h/v.h):std::min(w/v.w,h/v.h);
  ratio*=zoom;
  float dw=std::min(w,ratio*v.w),dh=std::min(h,ratio*v.h);
  float fw=std::min(1.f,dw/ratio/v.w),fh=std::min(1.f,dh/ratio/v.h);
  float left=float((1-fw)*pos),top=float((1-fh)*(cropY<0?pos:cropY));
  x+=(w-dw)*.5f;y+=(h-dh)*.5f;
  gd::GraphicsState saved{};ComPtr<ID2D1RoundedRectangleGeometry> mask;
  if(radius>0){
   if(p.d){
    D2D1_ROUNDED_RECT box{{x,y,x+dw,y+dh},radius,radius};
    if(SUCCEEDED(p.d->factory->CreateRoundedRectangleGeometry(box,mask.GetAddressOf())))
     p.d->rt->PushLayer(D2D1::LayerParameters({x,y,x+dw,y+dh},mask.Get()),nullptr);
   }else{
    saved=p.g.Save();gd::GraphicsPath path;rounded(path,x,y,dw,dh,radius);p.g.SetClip(&path,gd::CombineModeIntersect);
   }
  }
  if(p.d)p.d->image(v.pixels,v.w,v.h,x,y,dw,dh,left,top,fw,fh,alpha,alphaScale);
  else{
   gd::Bitmap bmp(v.w,v.h,v.w*4,alpha?PixelFormat32bppPARGB:PixelFormat32bppRGB,v.pixels->data());
   if(alphaScale>=1)p.g.DrawImage(&bmp,gd::RectF(x,y,dw,dh),left*v.w,top*v.h,fw*v.w,fh*v.h,gd::UnitPixel);
   else{
    gd::ColorMatrix mat{};for(int i=0;i<5;i++)mat.m[i][i]=i==3?alphaScale:1.f;
    gd::ImageAttributes attr;attr.SetColorMatrix(&mat);
    p.g.DrawImage(&bmp,gd::RectF(x,y,dw,dh),left*v.w,top*v.h,fw*v.w,fh*v.h,gd::UnitPixel,&attr);
   }
  }
  if(mask)p.d->rt->PopLayer();else if(radius&&!p.d)p.g.Restore(saved);
 }
 void progress(Canvas&p,float x,float y,float w){
  int value=library.percent();
  p.rect(x,y,w,45,11,panel,tint(border,accent,.5f));
  p.txt(ncLang::pick(L"Экспорт  ",L"Export  ")+num(value)+L" %",x+12,y,w-12,35,14,white,0,true);
  p.rect(x+11,y+34,(w-22)*std::max(.01f,value*.01f),3,1,accent);
  p.icon(0xe711,x+w-23,y+19,white,14);hit(EditCancel,x+w-43,y,43,44);
 }
 void smallButton(Canvas&p,int id,int x,int y,wchar_t icon,wstring name,bool enabled=true){
  if(enabled)hit(id,x,y,36,35);
  float over=enabled?focus(id):0;
  bool danger=id==TrashChosen||id==EditorDelete||(id>=TrashBtn&&id<TrashBtn+6);
  p.rect(x,y,36,35,9,tint(soft,danger?0xff662039:tint(soft,accent,.1f),over),tint(border,danger?red:accent,over*.75f));
  p.icon(icon,x+18,y+18+(enabled?pressed(id):0),tint(danger?0xffff92a7:muted,white,over),15);
  if(hover(id)&&enabled)hint=name;
 }
 wstring hint;
 static const wchar_t* orderName(int i){
  const wchar_t* order[]={ncLang::pick(L"Сначала новые",L"Newest first"),ncLang::pick(L"Сначала старые",L"Oldest first"),ncLang::pick(L"Сначала крупные",L"Largest first"),ncLang::pick(L"Сначала маленькие",L"Smallest first")};
  return order[std::clamp(i,0,3)];
 }
 void gallery(Canvas&p){
  hint.clear();int count=int(files.size());
  p.txt(ncLang::pick(L"Клипы",L"Clips"),78,80,209,62,32,white,0,true);
  p.rect(202,98,63,29,14,opacity(accent,.12f));
  p.txt(num(count),202,98,63,29,15,accent,1,true);
  p.rect(330,91,371,45,14,panel,border);
  float fg[]={333,426,565},fw[]={89,135,133};
  const wchar_t* labels[]={ncLang::pick(L"Все",L"All"),ncLang::pick(L"Повторы",L"Replays"),ncLang::pick(L"Записи",L"Recordings")};
  p.fade(motion.value(751,fg[filter]),96,motion.value(752,fw[filter]),35,10,violet()?0xff9148ff:accent,violet()?0xff6723dd:tint(accent,white,.1f),23);
  for(int j=0;j<3;j++){
   int id=FilterAll+j;hit(id,fg[j],94,fw[j],40);
   auto t=state(id,filter==j);p.txt(labels[j],fg[j],95,fw[j],35,17,tint(tint(muted,white,focus(id)),violet()?white:black,t),1,true);
  }
  int sx=searching?991:744,sw=searching?59:306;
  float hi=focus(SortClips);
  hit(SortClips,sx,92,sw,43);
  p.rect(sx,92,sw,43,11,tint(panel,soft,hi),tint(border,accent,hi));
  p.icon(0xe8cb,sx+(searching?29:23),114,accent,17);
  if(!searching){
   p.txt(orderName(c.clipOrder),sx+49,91,sw-89,43,16,white,0,true);
   p.icon(0xe70d,sx+sw-24,114+2*hi,muted,15);
  }
  if(searching){
   p.rect(721,92,258,43,9,panel,accent);
   p.txt(query.empty()?ncLang::pick(L"Поиск по названию",L"Search by name"):query+L"│",733,92,240,42,16,query.empty()?muted:white);
  }
  for(int j=0;j<2;j++){
   int id=j?SearchFiles:OpenFolder,x=j?1149:1067;hit(id,x,92,65,43);
   p.rect(x,92,65,43,10,tint(panel,soft,focus(id)),tint(border,accent,focus(id)));
   p.icon(j?(searching?0xe711:0xe721):0xe838,x+32,114,white,19);
  }
  if(!count){
   p.glow(646,318,208,112,accent,.11f);
   p.rect(602,278,88,77,21,tint(panel,accent,.12f),opacity(accent,.37f));
   p.icon(0xe8b2,646,317,accent,38);
   bool filtered=filter||searching;
   p.txt(filtered?ncLang::pick(L"Ничего не найдено",L"No results"):ncLang::pick(L"Здесь будут ваши клипы",L"Your clips will appear here"),165,373,962,48,24,white,1,true);
   if(!filtered)button(p,MainTab,ncLang::pick(L"Перейти к записи",L"Go to recording"),526,441,240,46,true,true,0xe714);
  }
  for(int j=0;j<6&&offset+j<count;++j){
   auto&clip=files[offset+j];int x=78+(j%3)*384,y=157+(j/3)*227,w=368,h=163;
   bool selected=std::any_of(chosen.begin(),chosen.end(),[&](auto&v){return v.path==clip.file;});
   float a=std::max(focus(PickFile+j),focus(EditBtn+j)),b=state(PickFile+j,selected);
   p.rect(x,y,w,h+50,13,tint(panel,accent,.055f*a),tint(border,accent,std::max(a*.62f,b)));
   rawTile(p,clip,x,y,w,h);
   if(!library.busy){
    if(clip.pic.pixels){
     hit(FileBtn+j,x+10,y+h-53,45,43);
     hit(PickFile+j,x+5,y+5,37,37);hit(EditBtn+j,x,y,w,h);
    }else if(clip.pic.interrupted)hit(EditBtn+j,x,y,w,h);
   }
   if(clip.pic.pixels&&(a>0||b>0||hover(FileBtn+j)||!chosen.empty())){
    p.rect(x,y,w,h,10,opacity(black,.1f*a),opacity(accent,std::max(b,a*.7f)));
    if(b>.5f)p.rect(x+1,y+1,w-2,h-2,9,0,accent);
    p.rect(x+11,y+10,25,25,6,selected?accent:0xb0141416,selected?accent:muted);
    if(selected)p.icon(0xe73e,x+24,y+23,black,16);
    if(a>.1f||hover(FileBtn+j)){p.circle(x+32,y+h-32,19,0xba111114);p.icon(0xe768,x+32,y+h-32,white,17);}
   }
   p.txt(shortName(clip.file),x+14,y+h,w-68,49,16,white,0,true);
   smallButton(p,ShareBtn+j,x+w-44,y+h+7,0xe72d,ncLang::pick(L"Поделиться",L"Share"),!library.busy&&bool(clip.pic.pixels));
  }
  p.line(78,609,1214,609,border);
  p.txt(chosen.empty()?ncLang::pick(L"Клипов   ",L"Clips   ")+num(count):ncLang::pick(L"Выбрано   ",L"Selected   ")+num(int(chosen.size())),78,619,185,50,17,white);
  if(chosen.size()==1)smallButton(p,TrashChosen,276,626,0xe74d,ncLang::pick(L"В корзину",L"Move to bin"),!library.busy);
  if(count>6){
   smallButton(p,Prev,456,626,0xe76b,ncLang::pick(L"Назад",L"Back"),offset>0);
   p.txt(num(offset/6+1)+L" / "+num((count+5)/6),497,622,115,41,16,muted,1);
   smallButton(p,Next,618,626,0xe76c,ncLang::pick(L"Далее",L"Next"),offset+6<count);
  }
  if(library.busy)progress(p,796,622,383);
  else{
   if(chosen.empty())p.txt(hint.empty()?(count?ncLang::pick(L"Откройте клип, чтобы поделиться",L"Open a clip to share it"):L""):hint,740,620,474,46,15,muted,2);
   else{
    button(p,QueueExport,ncLang::pick(L"Сделать копию",L"Make a copy"),767,622,193,46,false,true,0xe74e);
    if(chosen.size()==1)button(p,ShareChosen,ncLang::pick(L"Поделиться",L"Share"),974,622,206,46,true,true,0xe72d);
   }
  }
 }
#include "editor.inl"
