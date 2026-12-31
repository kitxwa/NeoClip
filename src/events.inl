 static const wchar_t* projectURL(int id){
  return id==AuthorLink?L"https://kitxwa.com/":L"https://kitxwa.com/support";
 }
 void open(fs::path f,bool select=false){
  if(!fs::exists(f)){notify(ncLang::pick(L"Файл недоступен",L"File unavailable"),true);scan();return;}
  auto param=L"/select,\""+f.wstring()+L"\"";
  wchar_t sys[MAX_PATH];GetWindowsDirectoryW(sys,MAX_PATH);auto exe=fs::path(sys)/L"explorer.exe";
  if((INT_PTR)ShellExecuteW(h,L"open",select?exe.c_str():f.c_str(),select?param.c_str():nullptr,nullptr,SW_SHOW)<=32)notify(ncLang::pick(L"Не удалось открыть файл",L"Could not open file"),true);
 }
 void diagnostic(){
  PROCESS_MEMORY_COUNTERS pm{};GetProcessMemoryInfo(GetCurrentProcess(),&pm,sizeof(pm));
  auto [w,ht]=c.size();
  auto txt=L"NeoClip 1.0 • kitxwa • libobs "+wide(obs_get_version_string())+L"\r\n"+encoderName()+L" / "+codec()+L" / "+num(c.bitrate)+ncLang::pick(L" Мбит/с\r\n",L" Mbps\r\n")+num(w)+L"×"+num(ht)+L" @ "+num(c.fps)+L" FPS\r\n"+(c.byWindow?ncLang::pick(L"Окно",L"Window"):ncLang::pick(L"Монитор",L"Monitor"))+ncLang::pick(L", метод ",L", method ")+num(s.method)+ncLang::pick(L"\r\nFPS рендера ",L"\r\nRender FPS ")+num(int(s.fps+.5))+ncLang::pick(L", кадры ",L", frames ")+num(s.frames)+ncLang::pick(L", пропуски рендера ",L", missed frames ")+num(s.lag)+ncLang::pick(L"\r\nПамять процесса ",L"\r\nProcess memory ")+num(int(pm.WorkingSetSize>>20))+ncLang::pick(L" МБ\r\nБуфер ",L" MB\r\nBuffer ")+clockText(int(s.age))+L" / "+clockText(c.seconds)+L"\r\n";
  txt+=ncLang::pick(L"Система ",L"System ")+num(c.system)+ncLang::pick(L", микрофон ",L", microphone ")+num(c.mic)+ncLang::pick(L", микс ",L", mix ")+num(c.mix)+ncLang::pick(L", дорожек в последнем MP4 ",L", tracks in last MP4 ")+num(s.audioCount)+L"\r\n";
  txt+=ncLang::pick(L"Моно микрофона ",L"Mono microphone ")+num(c.micMono)+ncLang::pick(L", только новые кадры ",L", new frames only ")+num(c.separate)+ncLang::pick(L", счётчик FPS ",L", FPS counter ")+num(c.fpsHud)+ncLang::pick(L", режим FPS ",L", FPS mode ")+num(c.fpsMode)+ncLang::pick(L", код DXGI ",L", DXGI code ")+num(int(presents.error.load()))+L"\r\n";
  if(OpenClipboard(h)){size_t len=(txt.size()+1)*2;auto mem=GlobalAlloc(GMEM_MOVEABLE,len);
   if(mem){if(auto p=GlobalLock(mem)){memcpy(p,txt.c_str(),len);GlobalUnlock(mem);EmptyClipboard();if(SetClipboardData(CF_UNICODETEXT,mem))notify(ncLang::pick(L"Диагностика скопирована",L"Diagnostics copied"));else GlobalFree(mem);}else GlobalFree(mem);}CloseClipboard();}
 }
 void sizeToScreen(UINT dpi=0,const RECT*requested=nullptr,bool warn=true){
  if(!h||testing||IsIconic(h))return;
  RECT r{};if(requested)r=*requested;else GetWindowRect(h,&r);
  MONITORINFO m{sizeof(m)};if(!GetMonitorInfoW(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&m))return;
  auto a=m.rcWork;
  const double wanted=(dpi?dpi:GetDpiForWindow(h))*c.zoomUI/9600.;
  const double k=std::min({wanted,(a.right-a.left-20)/double(W),(a.bottom-a.top-20)/double(H)});
  if(k<=0)return;
  LONG w=std::lround(W*k),ht=std::lround(H*k);
  LONG x=std::clamp((r.left+r.right-w)/2,a.left,a.right-w);
  LONG y=std::clamp((r.top+r.bottom-ht)/2,a.top,a.bottom-ht);
  SetWindowPos(h,nullptr,x,y,w,ht,SWP_NOACTIVATE|SWP_NOZORDER);
  if(warn&&wanted>k+.001)notify(ncLang::pick(L"Размер окна ограничен рабочей областью экрана.",L"Window size is limited by the screen work area."));
 }
 bool focusKey(UINT vk,bool repeat){
  if(sheet||keyEdit>=0||down||dragging||searching||(quick&&IsWindowVisible(quick)))return false;
  if(vk==VK_TAB)return tabFocus(GetKeyState(VK_SHIFT)<0);
  if(!focused())return false;
  if(keyboardId==SlideSystem||keyboardId==SlideVoice){
   if(vk!=VK_LEFT&&vk!=VK_RIGHT)return false;
   int &gain=keyboardId==SlideVoice?c.micGain:c.systemGain;
   gain=std::clamp(gain+(vk==VK_RIGHT?5:-5),0,200);
   savePrefs();if(live())worker.send(SetGain,c);redraw();return true;
  }
  if(vk!=VK_RETURN)return false;
  if(!repeat){
   int id=keyboardId;clearFocus();activateControl(id);redraw();
  }
  return true;
 }
 void activateControl(int id){
  // Internal transitions, drags and hover changes never produce clicks.
  switch(id){
   case MainTab:case FilesTab:case PrefsTab:
   case VideoPage:case AudioPage:case KeysPage:case ReplayPage:case AdvancedPage:
   case GeneralPage:case FpsPage:case StoragePage:case ThemePage:
   case SystemBtn:case PreviewSetting:case FpsOverlay:case ReduceMotion:
   case SourceBtn:case SortClips:case SearchFiles:case FilterAll:case FilterReplays:case FilterRecords:
   case ShareChosen:case EditCopy:case EditSave:case OpenFolder:case AuthorLink:case AuthorCredit:
   case DurBtn:case ResBtn:case FpsBtn:case Quality:case ScaleUI:case ShowSample:cue();break;
   default:
    if((id>=ThemeFirst&&id<ThemeFirst+7)||(id>=ShareBtn&&id<ShareBtn+6))cue();
    break;
  }
  click(id);
 }
 void click(int id){
  if(leaving||recycling)return;
  if(keyEdit>=0){keyEdit=-1;hotkeys();}
  if(id!=PlayPause&&id!=PreviewAudio&&player.active)player.stop();
  if(id==LanguageRU||id==LanguageEN){
   bool en=id==LanguageEN;
   if(en==ncLang::english.load())return;
   if(!c.setLanguage(en)){notify(ncLang::pick(L"Не удалось сохранить язык",L"Could not save language"),true);return;}
   profiles=profileList();trayState=-1;syncTray();qKey.clear();hud.shown=0;
   if(quick&&IsWindowVisible(quick))quickRefresh();
   cue();redraw();return;
  }
  if(id==SortClips){openSheet(id);return;}
  if(id==AuthorLink||id==AuthorCredit){
   if(!testing&&(INT_PTR)ShellExecuteW(h,L"open",projectURL(id),nullptr,nullptr,SW_SHOWNORMAL)<=32)
    notify(std::wstring(ncLang::pick(L"Откройте в браузере ",L"Open in your browser "))+projectURL(id),true);
   return;
  }
  if(id==QuickBtn){toggleQuick();return;}
  if(id==ExitBtn){closeButton();return;}
  if(id==MinBtn){quickHide();ShowWindow(h,SW_MINIMIZE);return;}
  if(id==MainTab||id==PrefsTab||id==FilesTab){
   closeSheet();tab=id;pendingDest=0;pendingImport.clear();side=0;finishedCopy.clear();
   editing={};chosen.clear();filter=offset=0;searching=false;query.clear();hot=down=0;
   if(tab==FilesTab)scan();
   redraw();return;
  }
  if(id==VideoPage||id==AudioPage||id==KeysPage||id==ReplayPage||id==AdvancedPage||id==GeneralPage||id==FpsPage||id==StoragePage||id==ThemePage){closeSheet();page=id;tab=PrefsTab;redraw();return;}
  if(id>=ThemeFirst&&id<ThemeFirst+7){
   changeTheme(id-ThemeFirst);qKey.clear();savePrefs();
   if(quick&&IsWindowVisible(quick))quickRefresh();return;
  }
  if(id==TrashChosen){if(chosen.size()==1)askDelete(chosen[0].path);return;}
  if(id==SearchFiles||id>=FilterAll&&id<=FilterRecords){
   if(id==SearchFiles){searching=!searching;query.clear();}else filter=id-FilterAll;
   chosen.clear();scan(true);redraw();return;
  }
  if(id==FpsOverlay){c.fpsHud=!c.fpsHud;hud.preview=c.fpsHud?GetTickCount64()+3500:0;savePrefs();performanceTick();quickRefresh();return;}
  if(id==ShowSample){hud.shown=0;hud.preview=GetTickCount64()+4000;return;}
  if(id==ConfirmAudio&&mixDraft){applyOption(EditAudio,int(mixDraft));return;}
  if(id==SheetMask)return;
  if(id==ChoiceBack){closeSheet();return;}
  if(id==QuickExit){beginExit();return;}
  if(id==ChoicePrev||id==ChoiceNext){scrollOptions(id==ChoicePrev?-1:1);return;}
  if(id>=InlineOpt&&id<InlineOpt+int(rowLinks.size())){auto row=rowLinks[id-InlineOpt];applyOption(row.id,row.value);return;}
  if(id>=Opt&&id<Opt+pageRows&&sheet){
   int i=firstRow+id-Opt;
   if(i<int(options.size()))applyOption(sheet,options[i].value);return;
  }
  if(sheet==FolderBtn&&!locked()){
   if(id==FolderParent){directories(directory==directory.root_path()?fs::path():directory.parent_path());return;}
   if(id==FolderRoots){directories({});return;}
   if(id==FolderPaste){pasteFolder();return;}
   if(id==FolderNew){naming=!naming;draft.clear();redraw();return;}
   if(id==FolderApply){
    if(naming){addDirectory();return;}
    std::error_code ec;
    if(directory.empty()||!fs::is_directory(directory,ec)){notify(ncLang::pick(L"Выберите доступную папку",L"Select an accessible folder"),true);return;}
    c.folder=directory;closeSheet();dirtyGallery=true;savePrefs();return;
   }
  }
  if(id==EnableReplay){if(!s.buffer)command(ToggleBuffer);return;}
  if(id==BufBtn||id==SaveBtn||id==RecBtn){command(id==BufBtn?ToggleBuffer:id==SaveBtn?SaveClip:ToggleRecording);return;}
  if(id==OpenFolder){std::error_code ec;fs::create_directories(c.folder,ec);open(c.folder);return;}
  if(galleryAction(id))return;
  if(id>=FileBtn&&id<ShowBtn+6){
   int i=offset+(id>=ShowBtn?id-ShowBtn:id-FileBtn);
   if(i<int(files.size())){
    if(id>=ShowBtn)open(files[i].file,true);
    else if(!library.busy){chosen.clear();startEditor(files[i].pic);if(!editing.path.empty())play();}
   }return;
  }
  if(id==Prev||id==Next){
   library.reset();
   for(int i=offset;i<std::min(offset+6,int(files.size()));++i){files[i].pic={};files[i].requested=false;}
   offset=std::max(0,offset+(id==Prev?-6:6));redraw();return;
  }
  if(id==CopyStats){diagnostic();return;}
  if(id==TestToast){if(!toast.show(MonitorFromWindow(h,MONITOR_DEFAULTTOPRIMARY),ncLang::pick(L"Пример   ·   ",L"Sample   ·   ")+clipTime(7.5)+L"   ·   "+num(c.fps)+L" FPS",Signal::Replay,motion.allowed,c.theme))notify(ncLang::pick(L"Оверлей недоступен",L"Overlay unavailable"),true);return;}
  if(id==MicBtn){command(ToggleMic);return;}
  if(id==ScaleUI){openSheet(id);return;}
  if(id==CapturePrivacy){c.hideCapture=!c.hideCapture;refreshPrivacy();savePrefs();return;}
  if(id==PreviewSetting){
   c.preview=!c.preview;monitorFrame={};frameSource.clear();finder.detach();nextPreview=0;
   savePrefs();return;
  }
  if(id==ToggleStartup){
   if(!testing&&c.changeLogin(!startup))startup=c.atLogin();
   else notify(ncLang::pick(L"Автозапуск недоступен или принадлежит другой копии NeoClip",L"Startup unavailable or used by another NeoClip installation"),true);
   redraw();return;
  }
  if(id==AutoUpdates){c.autoUpdates=!c.autoUpdates;savePrefs();redraw();return;}
  if(id==CheckUpdate){
   if(!canUpdate()||updating)return;
   if(updateReady&&interactiveUpdates&&!testing){installOnExit=true;beginExit();}
   else checkRelease(true);
   return;
  }
  if(id==ToggleTray||id==ReduceMotion||id==QuietAlert){
   if(id==ToggleTray)c.startHidden=!c.startHidden;
   if(id==QuietAlert)c.audioWarnings=!c.audioWarnings;
   if(id==ReduceMotion){c.animations=!c.animations;motion.allowed=effectsAllowed&&c.animations;}
   savePrefs();return;
  }
  if(id>=KeyBtn&&id<KeyBtn+int(c.keys.size())){keyEdit=id-KeyBtn;hotkeys();redraw();return;}
  if(id==PanelDefault){keyEdit=5;bind('Z',MOD_ALT);return;}
  if(locked()&&id!=Alerts&&id!=Sound)return;
  if(id>=AppOne&&id<=AppFour){openSheet(id);return;}
  switch(id){
   case MonBtn:case WinBtn:if(c.byWindow!=(id==WinBtn))c.method=0;c.byWindow=id==WinBtn;if(c.byWindow&&!c.height)c.height=1080;c.updateQuality();break;
   case SourceBtn:pickingWindow=c.byWindow;openSheet(id);return;
   case DurBtn:case InputID:case OutputID:case ResBtn:case FpsBtn:case Quality:
   case MicVol:case OutVol:case Limit:case RateBtn:case Codecs:case Adapters:case Method:case FolderBtn:
    openSheet(id);return;
   case SystemBtn:c.system=!c.system;break;
   case OnlyWindow:c.processAudio=!c.processAudio;break;case Cursor:c.cursor=!c.cursor;break;
   case SeparateBtn:c.separate=!c.separate;break;
   case MicMono:c.micMono=!c.micMono;break;
   case MixBtn:c.mix=!c.mix;break;
   case Alerts:c.notifications=!c.notifications;break;case Sound:c.sound=!c.sound;break;
   default:return;
  }
  savePrefs();
 }
 void closeButton(){
  quickHide();
  player.stop();
  if(!tray)syncTray();
  // Never strand a hidden process or end a recording if Explorer is restarting.
  if(tray){motion.pause(h);ShowWindow(h,SW_HIDE);}
  else if(testing)beginExit();
  else ShowWindow(h,SW_MINIMIZE);
 }
 enum TrayAction:UINT{TrayOpen=1,TrayPrefs,TrayFolder,TrayExit};
 HMENU createTrayMenu(){
  auto menu=CreatePopupMenu();
  if(!menu)return nullptr;
  AppendMenuW(menu,MF_STRING,TrayOpen,ncLang::pick(L"Открыть NeoClip",L"Open NeoClip"));
  AppendMenuW(menu,MF_STRING,TrayPrefs,ncLang::pick(L"Настройки",L"Settings"));
  AppendMenuW(menu,MF_STRING,TrayFolder,ncLang::pick(L"Папка с клипами",L"Clips folder"));
  AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
  AppendMenuW(menu,MF_STRING,TrayExit,ncLang::pick(L"Выход",L"Exit"));
  SetMenuDefaultItem(menu,TrayOpen,FALSE);
  return menu;
 }
 void trayAction(UINT id){
  if(leaving)return;
  switch(id){
   case TrayOpen:show();break;
   case TrayPrefs:click(PrefsTab);show();break;
   case TrayFolder:click(OpenFolder);break;
   case TrayExit:installOnExit=c.autoUpdates&&updateReady;beginExit();break;
  }
 }
 void trayMenu(){
  quickHide();POINT pos{};GetCursorPos(&pos);
  auto menu=createTrayMenu();
  if(!menu){show();return;}
  SetForegroundWindow(h);
  UINT id=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|TPM_BOTTOMALIGN,
                           pos.x,pos.y,h,nullptr);
  DestroyMenu(menu);PostMessageW(h,WM_NULL,0,0);
  trayAction(id);
 }
 void bind(UINT vk,UINT forced=0){
  if(keyEdit<0)return;
  UINT mod=(GetKeyState(VK_MENU)<0?MOD_ALT:0)|(GetKeyState(VK_CONTROL)<0?MOD_CONTROL:0)|(GetKeyState(VK_SHIFT)<0?MOD_SHIFT:0);
  if(forced)mod=forced;
  bool ok=bindable(vk)&&mod;
  if(vk!=VK_ESCAPE&&!ok)return;
  auto old=c.keys[keyEdit];int i=keyEdit;keyEdit=-1;
  if(ok)c.keys[i]={mod,vk};
  hotkeys();
  if(ok&&(!c.keys[i].bound||std::count_if(c.keys.begin(),c.keys.end(),[&](Key k){return k.mods==mod&&k.key==vk;})>1)){
   c.keys[i]=old;hotkeys();notify(ncLang::pick(L"Сочетание уже назначено в NeoClip или недоступно",L"Shortcut already assigned in NeoClip or unavailable"),true);
  }else if(ok){
   savePrefs();
   if(fallback[i])notify(keyString(c.keys[i])+ncLang::pick(L" сохранено. Может сработать и другая программа.",L" saved. Another app may also respond."));
  }
  redraw();
 }
 LRESULT handle(UINT m,WPARAM a,LPARAM b){
  if(m==trayRestored&&m){tray=false;syncTray();return 0;}
  switch(m){
   case instance::activate:{
    if(leaving)return 0;
    show(true);
    return IsWindowVisible(h)&&!IsIconic(h);
   }
   case WM_CREATE:{
    BOOL enable=TRUE;
    if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enable,0))effectsAllowed=enable!=FALSE;
    motion.allowed=effectsAllowed&&c.animations;startup=c.atLogin();
    DragAcceptFiles(h,TRUE);
    refreshPrivacy();
    displayRate();worker.open(h);SetTimer(h,1,105,nullptr);syncTray();return 0;}
   case WM_TIMER:if(a==11){pollKeys();return 0;}if(a==8){performanceTick();return 0;}if(a==6){KillTimer(h,6);if(!quick&&!leaving)warmQuick();return 0;}if(a==3){if(IsIconic(h)||!IsWindowVisible(h))motion.pause(h);else redraw();}else tick();return 0;
   case studio::FRAME_READY:playerFrame();return 0;
   case WM_DROPFILES:{
    wchar_t file[32768]{};auto drop=HDROP(a);DragQueryFileW(drop,0,file,32768);DragFinish(drop);
    if(!leaving&&!sheet&&*file)importClip(file);return 0;
   }
   case WM_SHOWWINDOW:if(!a){finder.detach();player.stop();motion.pause(h);}else dirtyGallery=true;break;
   case WM_HOTKEY:if(a>=10&&a<=15&&(!b||c.keys[a-10].key==HIWORD(b))&&!fallback[a-10])fireKey(int(a)-10);return 0;
   case WM_SYSKEYDOWN:case WM_KEYDOWN:
    if(m==WM_KEYDOWN&&focusKey(UINT(a),(b&(1LL<<30))!=0))return 0;
    if(!sheet&&a==VK_ESCAPE&&searching){click(SearchFiles);return 0;}
    if(!sheet&&a==VK_ESCAPE&&tab==MainTab&&c.preview){click(PreviewSetting);return 0;}
    if(!sheet&&tab==FilesTab&&editing.path.empty()&&a==VK_DELETE&&chosen.size()==1){askDelete(chosen.front().path);return 0;}
    if(a==VK_ESCAPE&&quick&&IsWindowVisible(quick)){quickHide();return 0;}if(!sheet&&tab==FilesTab&&!editing.path.empty()&&editorKey(UINT(a)))return 0;if(sheet&&keyOption(UINT(a)))return 0;if(keyEdit>=0){bind(UINT(a));return 0;}break;
   case WM_CHAR:
    if(!sheet&&tab==FilesTab&&searching&&editing.path.empty()){
     auto &v=query;
     if(a==VK_BACK&&!v.empty())v.pop_back();else if(a>=32&&a<65536&&v.size()<32)v.push_back(wchar_t(a));else return 0;
     if(searching){chosen.clear();scan(true);}redraw();return 0;
    }
    if(naming&&a>=32&&a<65536&&draft.size()<100){draft.push_back(wchar_t(a));redraw();return 0;}break;
   case WM_MOUSEWHEEL:if(!sheet&&tab==FilesTab&&editing.path.empty()){
    if(GET_WHEEL_DELTA_WPARAM(a)>0){if(offset)click(Prev);}else if(offset+6<int(files.size()))click(Next);return 0;
   }if(sheet&&!naming&&options.size()>pageRows){scrollOptions(GET_WHEEL_DELTA_WPARAM(a)>0?-1:1);return 0;}break;
   case WM_KILLFOCUS:if(keyboardId){clearFocus();redraw();}if(keyEdit>=0){keyEdit=-1;hotkeys();redraw();}break;
   case WM_EXITSIZEMOVE:displayRate();return 0;
   case WM_DISPLAYCHANGE:sizeToScreen();displayRate();if(s.ready&&!live())refresh();redraw();break;
   case WM_MOUSEMOVE:{
    if(down==SlideVoice||down==SlideSystem){sliderMove(GET_X_LPARAM(b));return 0;}
    if(mixerDown()){gainAt(GET_X_LPARAM(b));return 0;}
    if(dragging){drag(GET_X_LPARAM(b));return 0;}
    int r=at(GET_X_LPARAM(b),GET_Y_LPARAM(b));if(hot!=r||keyboardId){clearFocus();hot=r;redraw();}SetCursor(LoadCursor(nullptr,r?IDC_HAND:IDC_ARROW));
    TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,h,0};TrackMouseEvent(&t);return 0;}
   case WM_MOUSELEAVE:hot=0;redraw();return 0;
   case WM_ACTIVATE:if(LOWORD(a)==WA_INACTIVE)hot=0;redraw();break;
   case WM_LBUTTONDBLCLK:{
    const int id=at(GET_X_LPARAM(b),GET_Y_LPARAM(b));
    if(id==SlideVoice||id==SlideSystem){
     clearFocus();down=0;
     (id==SlideVoice?c.micGain:c.systemGain)=100;
     savePrefs();if(live())worker.send(SetGain,c);cue();redraw();return 0;
    }
    [[fallthrough]];
   }
   case WM_LBUTTONDOWN:{
    clearFocus();
    down=at(GET_X_LPARAM(b),GET_Y_LPARAM(b));
    if(mixerDown()){
     trackX=down==SoundLevel?552:852;trackWidth=down==SoundLevel?171:253;
     resumeAfterDrag=down!=SoundLevel&&player.active;if(resumeAfterDrag)player.stop();
     gainAt(GET_X_LPARAM(b));SetCapture(h);return 0;
    }
    if(down==SlideVoice||down==SlideSystem){sliderMove(GET_X_LPARAM(b));SetCapture(h);return 0;}if(sheet&&!down){closeSheet();return 0;}if(down==EditRange||down==EditFrom||down==EditTo){resumeAfterDrag=player.active&&down==EditRange;dragging=down;drag(GET_X_LPARAM(b));}redraw();if(!down&&GET_Y_LPARAM(b)<oy+71*scale)SendMessage(h,WM_NCLBUTTONDOWN,HTCAPTION,0);else SetCapture(h);return 0;}
   case WM_LBUTTONUP:{
    if(down==SlideVoice||down==SlideSystem){
     sliderMove(GET_X_LPARAM(b));down=0;ReleaseCapture();savePrefs();if(live())worker.send(SetGain,c);return 0;
    }
    if(dragging||mixerDown()){
     if(dragging)drag(GET_X_LPARAM(b));else gainAt(GET_X_LPARAM(b));
     bool resume=resumeAfterDrag;resumeAfterDrag=false;dragging=down=0;ReleaseCapture();if(resume)play();return 0;
    }
    int id=down;down=0;ReleaseCapture();redraw();if(id&&at(GET_X_LPARAM(b),GET_Y_LPARAM(b))==id)activateControl(id);return 0;}
   case WM_CAPTURECHANGED:resumeAfterDrag=false;dragging=0;down=0;redraw();return 0;
   case WM_ERASEBKGND:return 1;
   case WM_DPICHANGED:sizeToScreen(HIWORD(a),(RECT*)b);displayRate();return 0;
   case WM_SIZE:if(a!=SIZE_MINIMIZED)redraw();else{finder.detach();motion.pause(h);player.stop();}return 0;
   case WM_PAINT:{
    PAINTSTRUCT pp;HDC dc=BeginPaint(h,&pp);RECT rc;GetClientRect(h,&rc);
    if(rc.right>0&&rc.bottom>0){
     if(surface.start(h,rc.right,rc.bottom)){
      if(!helper){scratch=std::make_unique<gd::Bitmap>(1,1,PixelFormat32bppPARGB);helper=std::make_unique<gd::Graphics>(scratch.get());}
      auto state=helper->Save();paint(*helper,rc.right,rc.bottom,&surface);helper->Restore(state);
      bool success=surface.end();EndPaint(h,&pp);if(!success)redraw();return 0;
     }
     gd::Bitmap frame(rc.right,rc.bottom,PixelFormat32bppPARGB);
     {gd::Graphics g(&frame);paint(g,rc.right,rc.bottom);}
     gd::Graphics dest(dc);dest.DrawImage(&frame,0,0,rc.right,rc.bottom);
    }
    EndPaint(h,&pp);return 0;}
   case TrayMsg:if(b==WM_LBUTTONUP||b==NIN_KEYSELECT)trayAction(TrayOpen);
    else if(b==WM_RBUTTONUP||b==WM_CONTEXTMENU)trayMenu();return 0;
   case RESULT:{std::unique_ptr<Notice> notice((Notice*)b);savedNotice(*notice);return 0;}
   case WM_CLOSE:closeButton();return 0;
   case FINISH:DestroyWindow(h);return 0;
   case WM_DESTROY:{
    hud.hide();shareCard.hide();
    if(quick){DestroyWindow(quick);quick=nullptr;}
    KillTimer(h,11);for(int i=0;i<int(c.keys.size());i++)if(!fallback[i])UnregisterHotKey(h,10+i);
    NOTIFYICONDATAW t{sizeof(t)};t.hWnd=h;t.uID=1;Shell_NotifyIconW(NIM_DELETE,&t);PostQuitMessage(0);return 0;}
  }
  return DefWindowProcW(h,m,a,b);
 }
 ~App(){DestroyIcon(normal);DestroyIcon(small);DestroyIcon(running);DestroyIcon(writing);DestroyIcon(waiting);}
};
LRESULT CALLBACK winproc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto app=(App*)GetWindowLongPtr(h,GWLP_USERDATA);
 if(m==WM_NCCREATE){app=(App*)((CREATESTRUCT*)l)->lpCreateParams;app->h=h;SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)app);}
 if(app){try{return app->handle(m,w,l);}catch(std::exception&e){app->notify(wide(e.what()),true);return 0;}}
 return DefWindowProc(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR args,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 OleInitialize(nullptr);
 SetCurrentProcessExplicitAppUserModelID(L"NeoClip.Desktop");
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 int exitCode=0;
 {
  App app;app.c.loadPrefs();app.profiles=app.profileList();usePalette(app.c.theme);
  if(wstring(args)==L"--preview"){
   Core core;core.init();app.s.ready=true;app.refresh();
   for(auto &k:app.c.keys)k.bound=true;
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
   app.scan();
   for(int i=0;i<14;i++){
    app.motion={};app.motion.allowed=false;
    app.tab=i<3?MainTab+i:i==5||i==6?MainTab:PrefsTab;
    if(i>=7){app.s.buffer=app.s.source=app.s.record=false;app.closeSheet();}
    if(i==8)app.page=AdvancedPage;
    if(i==9)app.openSheet(Method);
    if(i==10)app.openSheet(Adapters);
    if(i==11)app.openSheet(Quality);
    if(i==12)app.openSheet(QuickBtn);
    if(i==13)app.openSheet(FolderBtn);
    if(i==6){app.s.record=true;app.s.elapsed=183;}
    if(i==7)app.page=KeysPage;
    if(i==3)app.page=ReplayPage;
    if(i==4)app.page=AudioPage;
    if(i==5){app.s.buffer=app.s.source=true;app.s.age=app.c.seconds;app.s.uptime=2345;app.s.fps=60;app.s.encoder="nvenc";app.s.desktopDb=-14;app.s.voiceDb=-25;app.c.mic=true;}gd::Bitmap frame(W,H,PixelFormat32bppARGB);
    {gd::Graphics g(&frame);app.paint(g,W,H);}
    auto path=home()/L"../../../build"/(L"ui"+num(i)+L".png");frame.Save(path.c_str(),&png,nullptr);
   }
   gd::Bitmap mini(App::qw,App::qh,PixelFormat32bppARGB);
   {gd::Graphics g(&mini);app.s.record=false;app.s.buffer=app.s.source=true;app.paintQuick(g);}
   mini.Save((home()/L"../../../build/quick.png").c_str(),&png,nullptr);
   gd::Bitmap preview(ReplayToast::width,ReplayToast::height,PixelFormat32bppARGB);
   {gd::Graphics g(&preview);g.Clear(gd::Color(bg));ReplayToast::render(g,1,.75f,saveDetails(7.5,60,2),Signal::Replay,app.c.theme);}
   preview.Save((home()/L"../../../build/toast.png").c_str(),&png,nullptr);
  }else{
   app.testing=wstring(args)==L"--check";
   bool login=wstring(args)==L"--login";
   instance::Guard single;
   if(!app.testing){
    int result=single.acquire(login);
    if(result==1)return 0;
    if(result==2){
     MessageBoxW(nullptr,ncLang::pick(L"Не удалось открыть окно уже запущенной NeoClip. Проверьте значок в трее или повторите запуск через несколько секунд.",L"Could not open the running NeoClip window. Check the tray or try again in a few seconds."),L"NeoClip 1.0",MB_OK|MB_ICONWARNING);
     return 0;
    }
   }
   WNDCLASSW cls{};cls.style=CS_DBLCLKS;cls.hInstance=inst;cls.lpfnWndProc=winproc;cls.hIcon=app.normal;
   cls.hCursor=LoadCursor(nullptr,IDC_ARROW);cls.lpszClassName=app.testing?L"NeoClipCheck":instance::windowClass;RegisterClassW(&cls);
   RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
   float dpi=GetDpiForSystem()/96.f;int w=int((W+16)*dpi),height=int((H+16)*dpi);
   HWND h=CreateWindowExW(WS_EX_APPWINDOW,cls.lpszClassName,L"NeoClip",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,
    (work.right-w+work.left)/2,(work.bottom-height+work.top)/2,w,height,nullptr,nullptr,inst,&app);
   if(!h)return 1;
   SendMessageW(h,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(app.small));
   SendMessageW(h,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(app.normal));
   app.sizeToScreen();
   int style=2;DwmSetWindowAttribute(h,33,&style,sizeof(style));BOOL dark=TRUE;DwmSetWindowAttribute(h,20,&dark,sizeof(dark));
   if(!app.testing){app.interactiveUpdates=true;app.nextUpdate=GetTickCount64()+25000;if(!login||!app.c.startHidden||!app.tray)app.show(true);}
   else SetTimer(h,4,5000,[](HWND win,UINT,UINT_PTR id,DWORD){KillTimer(win,id);PostMessage(win,WM_CLOSE,0,0);});
   // One high-resolution wakeup per animated frame. No frame clock while hidden or idle.
   HANDLE timer=CreateWaitableTimerExW(nullptr,nullptr,2,TIMER_ALL_ACCESS);
   app.motion.manual=app.qMotion.manual=app.toast.manual=timer!=nullptr;
   MSG msg{};double due=0;
   while(true){
    if(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
     if(msg.message==WM_QUIT)break;
     TranslateMessage(&msg);DispatchMessageW(&msg);continue;
    }
    bool mainFrame=app.motion.running&&IsWindowVisible(h)&&!IsIconic(h);
    bool quickFrame=app.quick&&IsWindowVisible(app.quick)&&(app.quickMoving||app.qMotion.running);
    bool toastFrame=app.toast.win&&IsWindowVisible(app.toast.win);
    bool animate=timer&&(mainFrame||quickFrame||toastFrame);
    double framePeriod=mainFrame&&app.ambientOnly&&!quickFrame&&!toastFrame?app.ambientPeriod:app.period;
    if(animate){
     double now=preciseMs();if(!due||now-due>framePeriod||due-now>framePeriod)due=now+framePeriod;
     LARGE_INTEGER delay;delay.QuadPart=-std::max<LONGLONG>(1,LONGLONG((due-now)*10000));
     if(!SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE)){app.motion.manual=app.qMotion.manual=app.toast.manual=false;app.motion.running=false;app.quickMoving=false;app.toast.close();CloseHandle(timer);timer=nullptr;app.redraw();continue;}
    }else due=0;
    auto r=MsgWaitForMultipleObjectsEx(animate?1:0,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    if(animate&&r==WAIT_OBJECT_0){
     if(mainFrame)app.redraw();
     if(quickFrame)SendMessageW(app.quick,WM_TIMER,app.quickMoving?2:3,0);
     if(toastFrame&&!app.toast.frame())app.toast.close();
     due+=framePeriod;
    }
   }
   if(timer)CloseHandle(timer);
   app.finishUpdates();
   if(app.testing&&!app.initialized)exitCode=2;
  }
 }
 gd::GdiplusShutdown(token);OleUninitialize();return exitCode;
}
