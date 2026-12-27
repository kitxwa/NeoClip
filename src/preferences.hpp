#pragma once
#include "engine.hpp"
#include <array>
struct Key {UINT mods,key;bool bound=false;};
inline wstring keyString(const Key &k){
 wstring s;if(k.mods&MOD_CONTROL)s+=L"Ctrl+";if(k.mods&MOD_ALT)s+=L"Alt+";if(k.mods&MOD_SHIFT)s+=L"Shift+";
 if(k.key>=VK_F1&&k.key<=VK_F24)return s+L"F"+std::to_wstring(k.key-VK_F1+1);
 if(k.key>=48&&k.key<=90)return s+wchar_t(k.key);return L"—";
}
struct Preferences:Config{
 std::array<Key,6>keys{{{MOD_ALT,VK_F8},{MOD_ALT,VK_F10},{MOD_ALT,VK_F9},{MOD_ALT,'M'},{MOD_ALT,'N'},{MOD_ALT,'Z'}}};
 fs::path file=packageRoot()/L"NeoClip.ini";
 int zoomUI=100;int theme=6;bool preview=false,hideCapture=false;
 int clipOrder=0;bool cuesDuringCapture=true;
 int panelSlot=5; // Top-left through bottom-right. Default right centre.
 bool fpsHud=false;int corner=1,fpsMode=0;
 bool autoUpdates=true,notifications=true,sound=false,uiSounds=true,startHidden=false,animations=true,audioWarnings=false;
 static constexpr const wchar_t*runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
 wstring legacyCommand()const{return L"\""+(file.parent_path()/L"NeoClip.exe").wstring()+L"\"";}
 wstring runCommand()const{return legacyCommand()+L" --login";}
 bool atLogin()const{
  wchar_t data[32768]{};DWORD len=sizeof(data);
  return RegGetValueW(HKEY_CURRENT_USER,runKey,L"NeoClip",RRF_RT_REG_SZ,nullptr,data,&len)==ERROR_SUCCESS&&(runCommand()==data||legacyCommand()==data);
 }
 bool changeLogin(bool enable)const{
  if(!enable&&!atLogin())return false;
  HKEY k{};if(RegCreateKeyExW(HKEY_CURRENT_USER,runKey,0,nullptr,0,KEY_SET_VALUE|KEY_QUERY_VALUE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return false;
  auto cmd=runCommand();LONG result=ERROR_ACCESS_DENIED;
  if(!enable)result=RegDeleteValueW(k,L"NeoClip");
  else if(RegQueryValueExW(k,L"NeoClip",nullptr,nullptr,nullptr,nullptr)==ERROR_FILE_NOT_FOUND)
   result=RegSetValueExW(k,L"NeoClip",0,REG_SZ,(const BYTE*)cmd.c_str(),DWORD((cmd.size()+1)*2));
  RegCloseKey(k);return result==ERROR_SUCCESS;
 }
 int qualityRate(int level)const{
  int lines=height?height:std::min(monitor.width,monitor.height);
  int base=lines>=2160?85:lines>=1440?55:lines>0&&lines<=720?20:40;
  if(fps>=90)base=base*3/2;else if(fps<=30)base=base*3/4;
  return std::clamp(level==0?base/2:level==2?base*3/2:base,6,150);
 }
 void updateQuality(){if(preset<3)bitrate=qualityRate(preset);}
 wstring read(const wchar_t*k,wstring fallback=L""){
  wchar_t b[4096]{};GetPrivateProfileStringW(L"NeoClip",k,fallback.c_str(),b,4096,file.c_str());return b;
 }
 int val(const wchar_t*k,int def,int lo,int hi){
  auto i=(int)GetPrivateProfileIntW(L"NeoClip",k,def,file.c_str());return i>=lo&&i<=hi?i:def;
 }
 // The installer can set the language without rewriting any recorder preferences.
 void loadLanguage()const{
  std::ifstream in(file.parent_path()/L"NeoClip.lang",std::ios::binary);
  char code[3]{};
  in.read(code,3);
  ncLang::english=in.gcount()==2&&code[0]=='e'&&code[1]=='n';
 }
 bool setLanguage(bool en)const{
  auto path=file.parent_path()/L"NeoClip.lang";
  auto tmp=path;tmp+=L".tmp-"+std::to_wstring(GetCurrentProcessId());
  HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
  if(f==INVALID_HANDLE_VALUE)return false;
  DWORD count=0;
  bool ok=WriteFile(f,en?"en":"ru",2,&count,nullptr)&&count==2&&FlushFileBuffers(f);
  CloseHandle(f);
  if(!ok||!MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
   DeleteFileW(tmp.c_str());return false;
  }
  ncLang::english=en;return true;
 }
 void loadPrefs(){
  loadLanguage();
  zoomUI=val(L"ui_scale",100,80,150);
  hideCapture=val(L"hide_capture",0,0,1);
  preview=val(L"preview_on_home",0,0,1);theme=val(L"theme",6,0,6);
  // Legacy preferences predate both the scale selector and the neon skin.
  // Show the new look on upgrade. Explicit choices in 0.9.1 always win.
  if(!val(L"ui_scale",0,80,150))theme=6;
  folder=read(L"folder",(file.parent_path()/L"Clips").wstring());if(!folder.is_absolute())folder=file.parent_path()/L"Clips";
  monitor.id=utf(read(L"monitor"));systemID=utf(read(L"output",L"default"));micID=utf(read(L"input",L"default"));
  // 0.8.2 wrote new_frames_only=0 on any preferences change. Migrate
  // once to non-overlapping saves, then honour either explicit choice.
  separate=!val(L"replay_mode_version",0,0,1)||val(L"new_frames_only",1,0,1);
  micMono=val(L"mic_mono",1,0,1);
  mix=val(L"mix",0,0,1);mic=val(L"mic",0,0,1);system=val(L"system",1,0,1);byWindow=val(L"window",0,0,1);
  autoUpdates=val(L"auto_updates",1,0,1);panelSlot=val(L"panel_slot",5,0,8);
  fpsHud=val(L"fps_hud",0,0,1);corner=val(L"fps_corner",1,0,3);fpsMode=val(L"fps_mode",0,0,2);
  startHidden=val(L"tray",0,0,1);animations=val(L"motion",1,0,1);audioWarnings=val(L"audio_warnings",0,0,1);
  applications=val(L"applications",0,0,1);apps.clear();
  for(int j=0;j<4;++j){
   auto name=utf(read((L"app"+std::to_wstring(j)).c_str()));if(!name.empty()&&std::find(apps.begin(),apps.end(),name)==apps.end())apps.push_back(name);
  }
  processAudio=val(L"app_audio",0,0,1);micGain=val(L"mic_vol",100,0,200);systemGain=val(L"volume",100,0,200);
  fps=val(L"fps",60,24,240);bitrate=val(L"mbps",40,4,150);height=val(L"height",1080,0,2160);
  seconds=val(L"duration",180,5,600);limit=val(L"memory",1536,256,8192);
  automaticMemory=val(L"auto_memory",limit==1536?1:0,0,1);
  preset=val(L"quality",3,0,3);
  if(preset==3&&read(L"quality").empty())
   for(int i=0;i<3;i++)if(bitrate==qualityRate(i)){preset=i;break;}
  codec=val(L"codec",0,0,2);adapter=val(L"adapter",0,0,4);method=val(L"method",0,0,2);
  cursor=val(L"cursor",1,0,1);notifications=val(L"alerts",1,0,1);sound=val(L"sound",0,0,1);uiSounds=val(L"ui_sounds",1,0,1);
  cuesDuringCapture=val(L"ui_capture_sounds",1,0,1);clipOrder=val(L"clip_order",0,0,3);
  for(unsigned i=0;i<keys.size();i++){
   auto &k=keys[i];auto v=val((L"key"+std::to_wstring(i)).c_str(),k.mods*256+k.key,0,2047);
   k.mods=v/256;k.key=v%256;
  }
 }
 bool persist(){
  auto tmp=file;tmp+=L".tmp";
  std::wofstream out;
  std::wstring s=L"[NeoClip]\r\n";
  auto field=[&](wstring k,wstring value){s+=k+L"="+value+L"\r\n";};
  auto n=[&](wstring k,int value){field(k,std::to_wstring(value));};
  field(L"folder",folder.wstring());field(L"monitor",wide(monitor.id));field(L"output",wide(systemID));field(L"input",wide(micID));
  n(L"ui_scale",zoomUI);n(L"preview_on_home",preview);n(L"hide_capture",hideCapture);n(L"theme",theme);
  n(L"auto_updates",autoUpdates);n(L"panel_slot",panelSlot);
  n(L"fps_hud",fpsHud);n(L"fps_corner",corner);n(L"fps_mode",fpsMode);
  n(L"tray",startHidden);n(L"motion",animations);n(L"audio_warnings",audioWarnings);
  n(L"applications",applications);
  for(int j=0;j<int(apps.size());++j)field(L"app"+std::to_wstring(j),wide(applicationName(apps[j])));
  n(L"mic_mono",micMono);
  n(L"replay_mode_version",1);n(L"new_frames_only",separate);n(L"mix",mix);n(L"mic",mic);n(L"system",system);n(L"window",byWindow);n(L"app_audio",processAudio);n(L"mic_vol",micGain);n(L"volume",systemGain);
  n(L"quality",preset);n(L"auto_memory",automaticMemory);
  n(L"fps",fps);n(L"mbps",bitrate);n(L"height",height);n(L"duration",seconds);n(L"memory",limit);n(L"codec",codec);
  n(L"adapter",adapter);n(L"method",method);n(L"cursor",cursor);n(L"alerts",notifications);n(L"sound",sound);n(L"ui_sounds",uiSounds);
  n(L"ui_capture_sounds",cuesDuringCapture);n(L"clip_order",clipOrder);
  for(unsigned i=0;i<keys.size();i++)n(L"key"+std::to_wstring(i),keys[i].mods*256+keys[i].key);
  std::ofstream f(tmp,std::ios::binary|std::ios::trunc);f.write("\xff\xfe",2);f.write((char*)s.data(),s.size()*2);f.close();
  return bool(f)&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 }
};
