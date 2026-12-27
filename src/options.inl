 // All choices are drawn in the existing client area. Only explicit "open"
 // actions launch an external player or Explorer.
 struct Option {wstring name,help;int value;};
 struct RowLink{int id,value;};
 unsigned mixDraft=0;
 double openedAt=0,closedAt=0;
 int lastSheet=0,lastFirst=0,lastSelection=-1;
 std::vector<Option> lastOptions;
 wstring lastTitle,lastHint;
 int sheet=0,selection=-1,firstRow=0,cursorRow=-1;
 static constexpr int pageRows=6;
 std::vector<Option> options;
 std::vector<Choice> devices;
 std::vector<RowLink> rowLinks;
 wstring sheetTitle,sheetHint;
 fs::path directory;
 std::vector<fs::path> paths;
 bool naming=false;
 wstring draft;
 void savePrefs(){
  if(!c.persist())notify(ncLang::pick(L"Не удалось сохранить настройки",L"Could not save settings"),true);
  redraw();
 }
 wstring qualityName()const{
  return std::array<wstring,4>{ncLang::pick(L"Экономное",L"Economy"),ncLang::pick(L"Высокое",L"High"),ncLang::pick(L"Максимум",L"Maximum"),ncLang::pick(L"Вручную",L"Custom")}[c.preset];
 }
 wstring sizeHint(int mbps,int seconds)const{
  auto mb=((mbps*1000+c.tracks()*Config::audioKbps)*seconds+4000)/8000;
  if(mb<1000)return num(mb)+ncLang::pick(L" МБ",L" MB");
  int tenth=(mb+50)/100;
  return num(tenth/10)+ncLang::pick(L",",L".")+num(tenth%10)+ncLang::pick(L" ГБ",L" GB");
 }
 void closeSheet(){
  if(sheet&&motion.allowed&&!testing){
   lastSheet=sheet;lastFirst=firstRow;lastSelection=selection;
   lastOptions=std::move(options);lastTitle=sheetTitle;lastHint=sheetHint;closedAt=preciseMs();
  }
  sheet=0;selection=-1;cursorRow=-1;firstRow=0;hot=down=0;
  options.clear();devices.clear();paths.clear();directory.clear();naming=false;draft.clear();redraw();
 }
 void putOption(wstring text,int n,bool selected,wstring hint=L""){
  if(selected)selection=int(options.size());
  options.push_back({std::move(text),std::move(hint),n});
 }
 void directories(fs::path dir){
  std::error_code ec;
  std::vector<fs::path> list;
  if(dir.empty()){
   DWORD bits=GetLogicalDrives();
   for(int i=0;i<26;i++)if(bits&(1u<<i))list.emplace_back(wstring(1,wchar_t(L'A'+i))+L":\\");
  }else{
   if(!dir.is_absolute()||!fs::is_directory(dir,ec)){notify(ncLang::pick(L"Папка не найдена или нет доступа",L"Folder not found or inaccessible"),true);return;}
   fs::directory_iterator it(dir,ec),end;
   while(!ec&&it!=end){
    auto path=it->path();auto flags=GetFileAttributesW(path.c_str());
    if(flags!=INVALID_FILE_ATTRIBUTES&&(flags&FILE_ATTRIBUTE_DIRECTORY)&&!(flags&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM)))list.push_back(path);
    it.increment(ec);
   }
   if(ec){notify(ncLang::pick(L"Не удалось прочитать папку",L"Could not read folder"),true);return;}
   std::sort(list.begin(),list.end(),[](auto&a,auto&b){return _wcsicmp(a.c_str(),b.c_str())<0;});
  }
  directory=dir;paths=std::move(list);options.clear();firstRow=0;selection=-1;cursorRow=-1;
  sheetHint=dir.empty()?ncLang::pick(L"Этот компьютер",L"This PC"):dir.wstring();
  for(size_t i=0;i<paths.size();i++)putOption(dir.empty()?paths[i].wstring():paths[i].filename().wstring(),int(i),false);
  redraw();
 }
 void pasteFolder(){
  if(!OpenClipboard(h))return;
  auto handle=GetClipboardData(CF_UNICODETEXT);wstring path;
  if(handle){auto p=(const wchar_t*)GlobalLock(handle);if(p){path=p;GlobalUnlock(handle);}}
  CloseClipboard();
  if(path.size()>=2&&path.front()==L'"'&&path.back()==L'"')path=path.substr(1,path.size()-2);
  if(path.empty()){notify(ncLang::pick(L"Скопируйте путь к папке",L"Copy a folder path"),true);return;}
  directories(fs::path(path).lexically_normal());
 }
 void addDirectory(){
  if(!naming)return;
  if(draft.empty()||draft.back()==L'.'||draft.back()==L' '||draft.find_first_of(L"\\/:*?\"<>|")!=wstring::npos){
   notify(ncLang::pick(L"Введите допустимое имя папки",L"Enter a valid folder name"),true);return;
  }
  std::error_code ec;auto next=directory/draft;
  if(!fs::create_directory(next,ec)){notify(ncLang::pick(L"Не удалось создать папку. Проверьте имя и права доступа.",L"Could not create folder. Check the name and permissions."),true);return;}
  naming=false;draft.clear();directories(next);
 }
 void openSheet(int id){
  closeSheet();lastSheet=0;openedAt=preciseMs();sheet=id;sheetTitle=sheetHint=L"";
  switch(id){
   case SortClips:{
    sheetTitle=ncLang::pick(L"Сортировка",L"Sort by");
    for(int i=0;i<4;i++)putOption(orderName(i),i,c.clipOrder==i);
    break;
   }
   case DeleteAsk:sheetTitle=ncLang::pick(L"Удалить клип?",L"Delete clip?");return;
   case ExportPrefs:{
    sheetTitle=ncLang::pick(L"Экспорт",L"Export");
    for(int i:{0,1,3,2,4,5}){
     const auto& choice=profiles[i];
     putOption(choice.name,i,plan.profile==i,choice.note);
    }
    break;
   }
   case EditAudio:{
    sheetTitle=ncLang::pick(L"Звук в копии",L"Audio in copy");putOption(ncLang::pick(L"Оставить раздельно",L"Keep separate"),0,!plan.audio);
    auto mask=defaultMix(editing);
    if(editing.audio>1)putOption(ncLang::pick(L"Свести в одну дорожку",L"Mix into one track"),int(mask),plan.audio==mask);
    for(int i=0;i<editing.audio;i++)putOption(editing.names[i],1<<i,plan.audio==(1u<<i),ncLang::pick(L"Только эта дорожка",L"This track only"));
    if(editing.audio>2)putOption(ncLang::pick(L"Выбрать несколько…",L"Select multiple…"),-1,plan.audio&&selection<0);
    break;
   }
   case CustomAudio:{
    sheetTitle=ncLang::pick(L"Свести дорожки",L"Mix tracks");mixDraft=plan.audio?plan.audio:defaultMix(editing);
    for(int i=0;i<editing.audio;i++)putOption(editing.names[i],i,false);
    break;
   }
   case QuickBtn:sheetTitle=ncLang::pick(L"Быстрые действия",L"Quick actions");sheetHint=ncLang::pick(L"Панель поверх других окон открывается сочетанием ",L"Open the overlay with ")+(key(5).empty()?ncLang::pick(L"из настроек клавиш",L"from hotkey settings"):key(5));return;
   case FolderBtn:{
    sheetTitle=ncLang::pick(L"Куда сохранять клипы",L"Clips folder");directories({});
    std::error_code ec;
    auto folder=c.folder;
    if(!fs::is_directory(folder,ec))folder=folder.parent_path();
    if(fs::is_directory(folder,ec))directories(folder);
    return;
   }
   case SourceBtn:case InputID:case OutputID:{
    if(id==SourceBtn&&!pickingWindow)refresh();
    sheetTitle=id==SourceBtn?(pickingWindow?ncLang::pick(L"Выберите окно",L"Select a window"):ncLang::pick(L"Выберите монитор",L"Select a monitor")):id==InputID?ncLang::pick(L"Микрофон",L"Microphone"):ncLang::pick(L"Системный звук",L"System audio");
    sheetHint=id==SourceBtn?(pickingWindow?ncLang::pick(L"Запишется только выбранное окно.",L"Only the selected window will be recorded."):ncLang::pick(L"На видео попадёт всё, что видно на этом экране.",L"Everything visible on this screen will be recorded.")):
              id==InputID?ncLang::pick(L"Выберите, откуда записывать ваш голос.",L"Choose your microphone."):ncLang::pick(L"Выберите устройство, через которое вы слышите игру.",L"Choose the device you use to hear the game.");
    devices=id==SourceBtn?(pickingWindow?choices("window_capture","window"):monitors):choices(id==InputID?"wasapi_input_capture":"wasapi_output_capture","device_id");
    auto value=id==SourceBtn?(pickingWindow?c.window:c.monitor.id):id==InputID?c.micID:c.systemID;
    if(id==SourceBtn)putOption(pickingWindow?ncLang::pick(L"Выбрать монитор…",L"Select monitor…"):ncLang::pick(L"Выбрать окно…",L"Select window…"),-2,false);
    int i=0;
    for(auto &o:devices){
     auto label=o.id=="default"?ncLang::pick(L"Как в Windows",L"Windows default"):o.label;
     if(o.width)label+=L"   ·   "+num(o.width)+L" × "+num(o.height)+L"   ·   "+num(o.hz)+ncLang::pick(L" Гц",L" Hz");
     putOption(label,i++,o.id==value);
    }
    break;
   }
   case AppOne:case AppTwo:case AppThree:case AppFour:{
    sheetTitle=ncLang::pick(L"Звук приложения",L"App audio");
    devices=choices("window_capture","window");
    int slot=id-AppOne;putOption(ncLang::pick(L"Не записывать",L"Do not record"),-1,slot>=int(c.apps.size()));
    std::vector<string> seen;
    for(int j=0;j<int(devices.size());j++){
     auto name=applicationName(devices[j].id);
     if(name.empty()||name.starts_with("NeoClip")||std::find(seen.begin(),seen.end(),name)!=seen.end())continue;
     auto it=std::find(c.apps.begin(),c.apps.end(),name);
     if(it!=c.apps.end()&&it-c.apps.begin()!=slot)continue;
     seen.push_back(name);putOption(wide(name),j,it!=c.apps.end());
    }
    if(seen.empty())notify(ncLang::pick(L"Откройте игру или приложение и повторите выбор",L"Open the game or app and try again"));
    break;
   }
   case ResBtn:
    sheetTitle=ncLang::pick(L"Разрешение",L"Resolution");sheetHint=ncLang::pick(L"Чем больше изображение, тем больше файл при автоматическом выборе качества.",L"Higher resolutions produce larger files with automatic quality.");
    if(!c.byWindow)putOption(ncLang::pick(L"Как на экране",L"Native"),0,!c.height);
    for(int v:{720,1080,1440,2160})putOption(num(v)+L"p",v,c.height==v,v==1080?ncLang::pick(L"Рекомендуется для Full HD",L"Recommended for Full HD"):L"");
    break;
   case ScaleUI:
    sheetTitle=ncLang::pick(L"Масштаб интерфейса",L"Interface scale");
    for(int v:{80,90,100,110,125,150})putOption(num(v)+L" %",v,c.zoomUI==v,v==100?ncLang::pick(L"По умолчанию",L"Default"):L"");break;
   case DurBtn:
    sheetTitle=ncLang::pick(L"Длина повтора",L"Replay length");
    for(int v:{15,30,60,120,180,300,600})putOption(durationName(v),v,c.seconds==v);
    break;
   case FpsBtn:
    sheetTitle=ncLang::pick(L"Кадров в секунду",L"Frames per second");sheetHint=ncLang::pick(L"60 подходит для большинства игр. 120 пригодится для плавного замедления.",L"60 works well for most games. Use 120 for smoother slow motion.");
    for(int v:{30,60,90,120,144,240})putOption(num(v)+ncLang::pick(L" кадров/с",L" FPS"),v,c.fps==v,!c.byWindow&&c.monitor.hz&&v>c.monitor.hz?ncLang::pick(L"Выше частоты монитора",L"Above monitor refresh rate"):L"");
    break;
   case Quality:
    sheetTitle=ncLang::pick(L"Качество видео",L"Video quality");sheetHint=ncLang::pick(L"Примерный размер минуты записи для текущего разрешения и частоты кадров.",L"Estimated size per minute at this resolution and frame rate.");
    for(int i=0;i<3;i++)putOption(i==0?ncLang::pick(L"Экономное",L"Economy"):i==1?ncLang::pick(L"Высокое",L"High"):ncLang::pick(L"Максимум",L"Maximum"),i,c.preset==i,(i?L"≈ ":ncLang::pick(L"Легче для ПК  ·  ≈ ",L"Lower load  ·  ≈ "))+sizeHint(c.qualityRate(i),60)+ncLang::pick(L" / мин",L" / min"));
    putOption(ncLang::pick(L"Вручную",L"Custom"),3,c.preset==3,ncLang::pick(L"Выбрать точный битрейт",L"Set exact bitrate"));break;
   case RateBtn:
    sheetTitle=ncLang::pick(L"Битрейт видео",L"Video bitrate");sheetHint=ncLang::pick(L"Более высокое значение сохраняет больше деталей в движении, но увеличивает размер файлов.",L"Higher bitrates preserve more detail in motion and increase file size.");
    for(int n:{6,10,15,20,25,30,40,50,60,80,100,120,150})putOption(num(n)+ncLang::pick(L" Мбит/с",L" Mbps"),n,n==c.bitrate,L"≈ "+sizeHint(n,60)+ncLang::pick(L" / мин",L" / min"));
    break;
   case Limit:
    sheetTitle=ncLang::pick(L"Память для повтора",L"Replay memory");sheetHint=ncLang::pick(L"Для ваших настроек нужно около ",L"Your settings need about ")+num(c.estimateMB())+ncLang::pick(L" МБ. Автоматический режим подбирает запас сам.",L" MB. Auto adds headroom.");
    putOption(ncLang::pick(L"Автоматически",L"Automatic"),0,c.automaticMemory,ncLang::pick(L"Рекомендуется",L"Recommended"));
    for(int n:{256,512,1024,1536,2048,3072,4096,6144,8192})putOption(num(n)+ncLang::pick(L" МБ",L" MB"),n,!c.automaticMemory&&n==c.limit,n<c.estimateMB()?ncLang::pick(L"Не хватит для повтора",L"Too little for replay"):L"");
    break;
   case Adapters:
    sheetTitle=ncLang::pick(L"Чем кодировать видео",L"Video encoder");sheetHint=ncLang::pick(L"Оставьте автоматический выбор, если запись работает нормально.",L"Keep Auto if recording works correctly.");
    putOption(ncLang::pick(L"Автоматически",L"Automatic"),0,!c.adapter,ncLang::pick(L"Рекомендуется",L"Recommended"));
    putOption(L"NVIDIA NVENC",1,c.adapter==1,ncLang::pick(L"Видеокарта NVIDIA",L"NVIDIA GPU"));
    putOption(L"AMD AMF",2,c.adapter==2,ncLang::pick(L"Видеокарта AMD",L"AMD GPU"));
    putOption(L"Intel Quick Sync",3,c.adapter==3,ncLang::pick(L"Графика Intel",L"Intel graphics"));
    putOption(ncLang::pick(L"Процессор  ·  x264",L"CPU  ·  x264"),4,c.adapter==4,ncLang::pick(L"Только H.264, высокая нагрузка",L"H.264 only, high CPU load"));
    break;
   case Codecs:
    sheetTitle=ncLang::pick(L"Формат видео",L"Video format");sheetHint=ncLang::pick(L"Все клипы сохраняются в MP4. Выбирайте по поддержке в плеере и редакторе.",L"All clips use MP4. Choose a codec your player and editor support.");
    putOption(L"H.264",0,c.codec==0,ncLang::pick(L"Лучшая совместимость",L"Best compatibility"));
    putOption(L"HEVC",1,c.codec==1,ncLang::pick(L"Для современных устройств",L"For newer devices"));
    putOption(L"AV1",2,c.codec==2,ncLang::pick(L"Нужна поддержка AV1",L"Requires AV1 support"));
    break;
   case Method:
    sheetTitle=ncLang::pick(L"Способ захвата",L"Capture method");sheetHint=ncLang::pick(L"Смените способ, если вместо видео получаете чёрный экран или зависшую картинку.",L"Switch if the picture freezes or turns black.");
    putOption(ncLang::pick(L"Автоматически",L"Automatic"),0,!c.method,ncLang::pick(L"Рекомендуется",L"Recommended"));
    putOption(c.byWindow?ncLang::pick(L"Совместимый режим",L"Compatibility mode"):ncLang::pick(L"Прямой захват экрана",L"Direct screen capture"),1,c.method==1,c.byWindow?ncLang::pick(L"Для обычных окон",L"For standard windows"):ncLang::pick(L"Для игр и рабочего стола",L"For games and desktop"));
    putOption(ncLang::pick(L"Захват средствами Windows",L"Windows capture"),2,c.method==2,ncLang::pick(L"Если пропало изображение",L"If video disappears"));
    break;
   case MicVol:case OutVol:{
    bool mic=id==MicVol;sheetTitle=mic?ncLang::pick(L"Громкость микрофона",L"Microphone volume"):ncLang::pick(L"Громкость системного звука",L"System volume");
    sheetHint=ncLang::pick(L"100 % сохраняет исходный уровень. При усилении проверьте, чтобы индикатор не уходил в красную зону.",L"100% keeps the original level. Avoid the red zone when boosting volume.");
    for(int n:{10,25,50,75,90,100,110,125,150,175,200})putOption(num(n)+L" %",n,(mic?c.micGain:c.systemGain)==n,n==100?ncLang::pick(L"Без усиления",L"No boost"):L"");
    break;
   }
   default:closeSheet();return;
  }
  cursorRow=selection;
  if(selection>=0)firstRow=(selection/pageRows)*pageRows;
 }
 void applyOption(int id,int n){
  if(id==SortClips){
   c.clipOrder=std::clamp(n,0,3);closeSheet();scan(true);savePrefs();cue();return;
  }
  if(id==UiSounds){
   c.uiSounds=n!=2;c.cuesDuringCapture=n==0;
   if(canPlayCue())cue();else feedback.cancel();
   savePrefs();return;
  }
  if(id==ScaleUI){c.zoomUI=n;closeSheet();sizeToScreen();savePrefs();return;}
  if(id==FpsSource){c.fpsMode=std::clamp(n,0,2);hud.preview=GetTickCount64()+3500;hud.shown=0;savePrefs();return;}
  if(id==FpsCorner){c.corner=std::clamp(n,0,3);hud.preview=GetTickCount64()+3500;hud.shown=0;savePrefs();return;}
  if(id==CustomAudio){
   if(n<0||n>=editing.audio)return;
   auto bit=1u<<n;mixDraft^=bit;
   if(editing.names.front()==ncLang::pick(L"Общая",L"Mix")&&(mixDraft&bit)){
    if(n==0)mixDraft=1;else mixDraft&=~1u;
   }
   redraw();return;
  }
  if(id==EditAudio){if(n<0){openSheet(CustomAudio);return;}touched();plan.audio=unsigned(n);if(!n){plan.levels.fill(100);plan.master=100;}closeSheet();return;}
  if(id==EditFormat||id==EditLimit||id==FramePosition||id==ExportPrefs){
   touched();
   if(id==EditFormat){plan.shape=n;if(autoCrop)plan.position=autoPos;if(n&&!plan.audio)plan.audio=defaultMix(editing);}
   if(id==EditLimit){plan.limit=n;if(n&&!plan.audio)plan.audio=defaultMix(editing);}
   if(id==FramePosition){autoCrop=n<0;plan.position=autoCrop?autoPos:n*.01;}
   if(id==ExportPrefs&&n>=0&&n<int(profiles.size())){
    if(!n&&plan.audio==defaultMix(editing)&&plan.master==100&&std::all_of(plan.levels.begin(),plan.levels.end(),[](int g){return g==100;}))plan.audio=0;
    plan.profile=n;plan.shape=profiles[n].shape;autoCrop=true;plan.position=autoPos;plan.limit=profiles[n].limit;
    // An explicit track choice must survive platform changes.
    if(!plan.audio&&n)plan.audio=defaultMix(editing);
   }
   closeSheet();redraw();return;
  }
  if(locked()){closeSheet();return;}
  switch(id){
   case ResBtn:c.height=n;break;
   case FpsBtn:c.fps=n;break;
   case Quality:if(n==3){openSheet(RateBtn);return;}c.preset=n;break;
   case RateBtn:c.preset=3;c.bitrate=n;break;
   case RouteMode:c.applications=n==1;if(c.applications)c.system=true;break;
   case AppOne:case AppTwo:case AppThree:case AppFour:{
    int slot=id-AppOne;
    if(n<0){if(slot<int(c.apps.size()))c.apps.erase(c.apps.begin()+slot);}
    else{
     auto name=applicationName(devices.at(n).id);
     if(slot<int(c.apps.size()))c.apps[slot]=name;
     else if(c.apps.size()<4)c.apps.push_back(name);
     c.system=true;
    }
    break;
   }
   case DurBtn:c.seconds=n;break;
   case SeparateBtn:c.separate=n!=0;break;
   case MicVol:c.micGain=n;break;
   case OutVol:c.systemGain=n;break;
   case Limit:c.automaticMemory=n==0;if(n)c.limit=n;break;
   case Method:c.method=n;break;
   case Codecs:
    if(availableEncoder(n,c.adapter).empty()){notify(ncLang::pick(L"Этот формат недоступен. Выберите H.264 или смените устройство в «Обработке видео».",L"Format unavailable. Select H.264 or change your video encoder."),true);return;}
    c.codec=n;break;
   case Adapters:
    if(n!=0&&availableEncoder(c.codec,n).empty()){notify(ncLang::pick(L"На этом ПК выбранный вариант не поддерживает текущий формат. Попробуйте H.264.",L"This device does not support the selected format. Try H.264."),true);return;}
    c.adapter=n;break;
   case FolderBtn:directories(paths.at(n));return;
   case SourceBtn:case InputID:case OutputID:{
    if(n==-2&&id==SourceBtn){pickingWindow=!pickingWindow;openSheet(SourceBtn);return;}
    auto &o=devices.at(n);
    if(id==SourceBtn&&pickingWindow!=c.byWindow){c.method=0;c.byWindow=pickingWindow;if(c.byWindow&&!c.height)c.height=1080;}
    if(id==InputID){c.micID=o.id;inputCache={o.id,o.label};}
    else if(id==OutputID){c.systemID=o.id;outputCache={o.id,o.label};}
    else if(c.byWindow){c.window=o.id;winLabel=o.label;}
    else c.monitor=o;
    break;
   }
   default:return;
  }
  if(id==Quality||id==FpsBtn||id==ResBtn||id==SourceBtn)c.updateQuality();
  closeSheet();savePrefs();
 }
 void scrollOptions(int step){
  int end=std::max(0,(int(options.size())-1)/pageRows)*pageRows;
  firstRow=std::clamp(firstRow+step*pageRows,0,end);
  cursorRow=firstRow;hot=0;redraw();
 }
 bool keyOption(UINT vk){
  if(!sheet)return false;
  if(vk==VK_ESCAPE){if(naming){naming=false;draft.clear();redraw();}else closeSheet();return true;}
  if(naming){
   if(vk==VK_RETURN)addDirectory();
   else if(vk==VK_BACK&&!draft.empty())draft.pop_back();
   redraw();return true;
  }
  if(sheet==FolderBtn&&vk=='V'&&(GetKeyState(VK_CONTROL)&0x8000)){pasteFolder();return true;}
  if(sheet==FolderBtn&&vk==VK_BACK){directories(directory==directory.root_path()?fs::path():directory.parent_path());return true;}
  if(options.empty())return false;
  if(vk==VK_NEXT||vk==VK_PRIOR)scrollOptions(vk==VK_PRIOR?-1:1);
  else if(vk==VK_UP||vk==VK_DOWN||vk==VK_HOME||vk==VK_END){
   cursorRow=vk==VK_HOME?0:vk==VK_END?int(options.size())-1:std::clamp(cursorRow+(vk==VK_UP?-1:1),0,int(options.size())-1);
   firstRow=cursorRow/pageRows*pageRows;redraw();
  }else if(vk==VK_RETURN&&cursorRow>=0&&cursorRow<int(options.size()))applyOption(sheet,options[cursorRow].value);
  else return false;
  return true;
 }
