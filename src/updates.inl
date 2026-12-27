 // Only normal interactive launches may contact the release channel.
 HANDLE updating=nullptr;
 bool updateReady=false,checkRequested=false,installOnExit=false,interactiveUpdates=false;
 ULONGLONG nextUpdate=0;
 bool canUpdate()const{return !locked()&&!s.saving&&!s.waiting&&!library.busy&&!recycling;}
 HANDLE runUpdater(wstring args){
  if(!interactiveUpdates||testing)return nullptr;
  auto path=packageRoot()/L"NeoClip.Update.exe";
  auto line=L"\""+path.wstring()+L"\" "+args;
  STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
  if(!CreateProcessW(path.c_str(),line.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW|BELOW_NORMAL_PRIORITY_CLASS,nullptr,packageRoot().c_str(),&si,&pi))return nullptr;
  CloseHandle(pi.hThread);return pi.hProcess;
 }
 void checkRelease(bool manual){
  if(!interactiveUpdates||testing||updating||!canUpdate())return;
  nextUpdate=GetTickCount64()+86400000;
  checkRequested=manual;updating=runUpdater(manual?L"check":L"daily");
  if(!updating&&manual)notify(ncLang::pick(L"Не удалось запустить проверку",L"Could not start check"),true);
  redraw();
 }
 void updateTick(){
  if(!interactiveUpdates||testing||leaving)return;
  if(updating){
   DWORD code=2;
   if(GetExitCodeProcess(updating,&code)&&code==STILL_ACTIVE)return;
   CloseHandle(updating);updating=nullptr;
   updateReady=code==10;
   if(canUpdate()){
    if(updateReady&&(checkRequested||c.autoUpdates))notify(c.autoUpdates?ncLang::pick(L"Обновление готово. Установится при выходе через трей",L"Update ready. Exit from the tray to install."):ncLang::pick(L"Обновление готово к установке",L"Update ready to install"));
    else if(checkRequested)notify(code==0?ncLang::pick(L"Установлена последняя версия",L"You’re up to date"):ncLang::pick(L"Не удалось проверить обновления",L"Could not check for updates"),code!=0);
   }
   redraw();
  }else if(c.autoUpdates&&!updateReady&&GetTickCount64()>=nextUpdate&&canUpdate())checkRelease(false);
 }
 void finishUpdates(){
  if(updating){CloseHandle(updating);updating=nullptr;}
  if(installOnExit&&updateReady){
   HANDLE p=runUpdater(L"apply "+std::to_wstring(GetCurrentProcessId()));
   if(p)CloseHandle(p);
  }
 }
