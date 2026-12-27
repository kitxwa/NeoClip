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
  if(!c.persist())notify(L"Не удалось сохранить настройки",true);
  redraw();
 }
 wstring qualityName()const{
  return std::array<wstring,4>{L"Экономное",L"Высокое",L"Максимум",L"Вручную"}[c.preset];
 }
 wstring sizeHint(int mbps,int seconds)const{
  auto mb=((mbps*1000+c.tracks()*Config::audioKbps)*seconds+4000)/8000;
  if(mb<1000)return num(mb)+L" МБ";
  int tenth=(mb+50)/100;
  return num(tenth/10)+L","+num(tenth%10)+L" ГБ";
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
   if(!dir.is_absolute()||!fs::is_directory(dir,ec)){notify(L"Папка не найдена или нет доступа",true);return;}
   fs::directory_iterator it(dir,ec),end;
   while(!ec&&it!=end){
    auto path=it->path();auto flags=GetFileAttributesW(path.c_str());
    if(flags!=INVALID_FILE_ATTRIBUTES&&(flags&FILE_ATTRIBUTE_DIRECTORY)&&!(flags&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM)))list.push_back(path);
    it.increment(ec);
   }
   if(ec){notify(L"Не удалось прочитать папку",true);return;}
   std::sort(list.begin(),list.end(),[](auto&a,auto&b){return _wcsicmp(a.c_str(),b.c_str())<0;});
  }
  directory=dir;paths=std::move(list);options.clear();firstRow=0;selection=-1;cursorRow=-1;
  sheetHint=dir.empty()?L"Этот компьютер":dir.wstring();
  for(size_t i=0;i<paths.size();i++)putOption(dir.empty()?paths[i].wstring():paths[i].filename().wstring(),int(i),false);
  redraw();
 }
 void pasteFolder(){
  if(!OpenClipboard(h))return;
  auto handle=GetClipboardData(CF_UNICODETEXT);wstring path;
  if(handle){auto p=(const wchar_t*)GlobalLock(handle);if(p){path=p;GlobalUnlock(handle);}}
  CloseClipboard();
  if(path.size()>=2&&path.front()==L'"'&&path.back()==L'"')path=path.substr(1,path.size()-2);
  if(path.empty()){notify(L"Скопируйте путь к папке",true);return;}
  directories(fs::path(path).lexically_normal());
 }
 void addDirectory(){
  if(!naming)return;
  if(draft.empty()||draft.back()==L'.'||draft.back()==L' '||draft.find_first_of(L"\\/:*?\"<>|")!=wstring::npos){
   notify(L"Введите допустимое имя папки",true);return;
  }
  std::error_code ec;auto next=directory/draft;
  if(!fs::create_directory(next,ec)){notify(L"Не удалось создать папку. Проверьте имя и права доступа.",true);return;}
  naming=false;draft.clear();directories(next);
 }
 void openSheet(int id){
  closeSheet();lastSheet=0;openedAt=preciseMs();sheet=id;sheetTitle=sheetHint=L"";
  switch(id){
   case SortClips:{
    sheetTitle=L"Сортировка";
    for(int i=0;i<4;i++)putOption(orderName(i),i,c.clipOrder==i);
    break;
   }
   case DeleteAsk:sheetTitle=L"Удалить клип?";return;
   case ExportPrefs:{
    sheetTitle=L"Экспорт";
    for(int i:{0,1,3,2,4,5}){
     const auto& choice=profiles[i];
     putOption(choice.name,i,plan.profile==i,choice.note);
    }
    break;
   }
   case EditAudio:{
    sheetTitle=L"Звук в копии";putOption(L"Оставить раздельно",0,!plan.audio);
    auto mask=defaultMix(editing);
    if(editing.audio>1)putOption(L"Свести в одну дорожку",int(mask),plan.audio==mask);
    for(int i=0;i<editing.audio;i++)putOption(editing.names[i],1<<i,plan.audio==(1u<<i),L"Только эта дорожка");
    if(editing.audio>2)putOption(L"Выбрать несколько…",-1,plan.audio&&selection<0);
    break;
   }
   case CustomAudio:{
    sheetTitle=L"Свести дорожки";mixDraft=plan.audio?plan.audio:defaultMix(editing);
    for(int i=0;i<editing.audio;i++)putOption(editing.names[i],i,false);
    break;
   }
   case QuickBtn:sheetTitle=L"Быстрые действия";sheetHint=L"Панель поверх других окон открывается сочетанием "+(key(5).empty()?L"из настроек клавиш":key(5));return;
   case FolderBtn:{
    sheetTitle=L"Куда сохранять клипы";directories({});
    std::error_code ec;
    auto folder=c.folder;
    if(!fs::is_directory(folder,ec))folder=folder.parent_path();
    if(fs::is_directory(folder,ec))directories(folder);
    return;
   }
   case SourceBtn:case InputID:case OutputID:{
    if(id==SourceBtn&&!pickingWindow)refresh();
    sheetTitle=id==SourceBtn?(pickingWindow?L"Выберите окно":L"Выберите монитор"):id==InputID?L"Микрофон":L"Системный звук";
    sheetHint=id==SourceBtn?(pickingWindow?L"Запишется только выбранное окно.":L"На видео попадёт всё, что видно на этом экране."):
              id==InputID?L"Выберите, откуда записывать ваш голос.":L"Выберите устройство, через которое вы слышите игру.";
    devices=id==SourceBtn?(pickingWindow?choices("window_capture","window"):monitors):choices(id==InputID?"wasapi_input_capture":"wasapi_output_capture","device_id");
    auto value=id==SourceBtn?(pickingWindow?c.window:c.monitor.id):id==InputID?c.micID:c.systemID;
    if(id==SourceBtn)putOption(pickingWindow?L"Выбрать монитор…":L"Выбрать окно…",-2,false);
    int i=0;
    for(auto &o:devices){
     auto label=o.id=="default"?L"Как в Windows":o.label;
     if(o.width)label+=L"   ·   "+num(o.width)+L" × "+num(o.height)+L"   ·   "+num(o.hz)+L" Гц";
     putOption(label,i++,o.id==value);
    }
    break;
   }
   case AppOne:case AppTwo:case AppThree:case AppFour:{
    sheetTitle=L"Звук приложения";
    devices=choices("window_capture","window");
    int slot=id-AppOne;putOption(L"Не записывать",-1,slot>=int(c.apps.size()));
    std::vector<string> seen;
    for(int j=0;j<int(devices.size());j++){
     auto name=applicationName(devices[j].id);
     if(name.empty()||name.starts_with("NeoClip")||std::find(seen.begin(),seen.end(),name)!=seen.end())continue;
     auto it=std::find(c.apps.begin(),c.apps.end(),name);
     if(it!=c.apps.end()&&it-c.apps.begin()!=slot)continue;
     seen.push_back(name);putOption(wide(name),j,it!=c.apps.end());
    }
    if(seen.empty())notify(L"Откройте игру или приложение и повторите выбор");
    break;
   }
   case ResBtn:
    sheetTitle=L"Разрешение";sheetHint=L"Чем больше изображение, тем больше файл при автоматическом выборе качества.";
    if(!c.byWindow)putOption(L"Как на экране",0,!c.height);
    for(int v:{720,1080,1440,2160})putOption(num(v)+L"p",v,c.height==v,v==1080?L"Рекомендуется для Full HD":L"");
    break;
   case ScaleUI:
    sheetTitle=L"Масштаб интерфейса";
    for(int v:{80,90,100,110,125,150})putOption(num(v)+L" %",v,c.zoomUI==v,v==100?L"По умолчанию":L"");break;
   case DurBtn:
    sheetTitle=L"Длина повтора";
    for(int v:{15,30,60,120,180,300,600})putOption(durationName(v),v,c.seconds==v);
    break;
   case FpsBtn:
    sheetTitle=L"Кадров в секунду";sheetHint=L"60 подходит для большинства игр. 120 пригодится для плавного замедления.";
    for(int v:{30,60,90,120,144,240})putOption(num(v)+L" кадров/с",v,c.fps==v,!c.byWindow&&c.monitor.hz&&v>c.monitor.hz?L"Выше частоты монитора":L"");
    break;
   case Quality:
    sheetTitle=L"Качество видео";sheetHint=L"Примерный размер минуты записи для текущего разрешения и частоты кадров.";
    for(int i=0;i<3;i++)putOption(i==0?L"Экономное":i==1?L"Высокое":L"Максимум",i,c.preset==i,(i?L"≈ ":L"Легче для ПК  ·  ≈ ")+sizeHint(c.qualityRate(i),60)+L" / мин");
    putOption(L"Вручную",3,c.preset==3,L"Выбрать точный битрейт");break;
   case RateBtn:
    sheetTitle=L"Битрейт видео";sheetHint=L"Более высокое значение сохраняет больше деталей в движении, но увеличивает размер файлов.";
    for(int n:{6,10,15,20,25,30,40,50,60,80,100,120,150})putOption(num(n)+L" Мбит/с",n,n==c.bitrate,L"≈ "+sizeHint(n,60)+L" / мин");
    break;
   case Limit:
    sheetTitle=L"Память для повтора";sheetHint=L"Для ваших настроек нужно около "+num(c.estimateMB())+L" МБ. Автоматический режим подбирает запас сам.";
    putOption(L"Автоматически",0,c.automaticMemory,L"Рекомендуется");
    for(int n:{256,512,1024,1536,2048,3072,4096,6144,8192})putOption(num(n)+L" МБ",n,!c.automaticMemory&&n==c.limit,n<c.estimateMB()?L"Не хватит для повтора":L"");
    break;
   case Adapters:
    sheetTitle=L"Чем кодировать видео";sheetHint=L"Оставьте автоматический выбор, если запись работает нормально.";
    putOption(L"Автоматически",0,!c.adapter,L"Рекомендуется");
    putOption(L"NVIDIA NVENC",1,c.adapter==1,L"Видеокарта NVIDIA");
    putOption(L"AMD AMF",2,c.adapter==2,L"Видеокарта AMD");
    putOption(L"Intel Quick Sync",3,c.adapter==3,L"Графика Intel");
    putOption(L"Процессор  ·  x264",4,c.adapter==4,L"Только H.264, высокая нагрузка");
    break;
   case Codecs:
    sheetTitle=L"Формат видео";sheetHint=L"Все клипы сохраняются в MP4. Выбирайте по поддержке в плеере и редакторе.";
    putOption(L"H.264",0,c.codec==0,L"Лучшая совместимость");
    putOption(L"HEVC",1,c.codec==1,L"Для современных устройств");
    putOption(L"AV1",2,c.codec==2,L"Нужна поддержка AV1");
    break;
   case Method:
    sheetTitle=L"Способ захвата";sheetHint=L"Смените способ, если вместо видео получаете чёрный экран или зависшую картинку.";
    putOption(L"Автоматически",0,!c.method,L"Рекомендуется");
    putOption(c.byWindow?L"Совместимый режим":L"Прямой захват экрана",1,c.method==1,c.byWindow?L"Для обычных окон":L"Для игр и рабочего стола");
    putOption(L"Захват средствами Windows",2,c.method==2,L"Если пропало изображение");
    break;
   case MicVol:case OutVol:{
    bool mic=id==MicVol;sheetTitle=mic?L"Громкость микрофона":L"Громкость системного звука";
    sheetHint=L"100 % сохраняет исходный уровень. При усилении проверьте, чтобы индикатор не уходил в красную зону.";
    for(int n:{10,25,50,75,90,100,110,125,150,175,200})putOption(num(n)+L" %",n,(mic?c.micGain:c.systemGain)==n,n==100?L"Без усиления":L"");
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
   if(editing.names.front()==L"Общая"&&(mixDraft&bit)){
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
    if(availableEncoder(n,c.adapter).empty()){notify(L"Этот формат недоступен. Выберите H.264 или смените устройство в «Обработке видео».",true);return;}
    c.codec=n;break;
   case Adapters:
    if(n!=0&&availableEncoder(c.codec,n).empty()){notify(L"На этом ПК выбранный вариант не поддерживает текущий формат. Попробуйте H.264.",true);return;}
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
