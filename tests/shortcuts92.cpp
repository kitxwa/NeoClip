#include "../src/app.cpp"
#include <iostream>
int main(){
 try{
  App a;
  auto hidden=[](){return CreateWindowExW(0,L"STATIC",L"NeoClip test",WS_POPUP,0,0,140,100,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);};
  a.h=hidden();auto other=hidden();check(a.h&&other,"hidden window");
  auto folder=(home()/L"../../../build").lexically_normal();fs::create_directories(folder);
  a.c.file=folder/L"test-keys.ini";
  a.c.keys[5]={MOD_ALT,'Z'};a.s.ready=true;a.s.buffer=true;
  bool simulated=RegisterHotKey(other,77,MOD_ALT,'Z')!=0;
  a.hotkeys();
  auto&k=a.c.keys[5];std::cout<<"Alt+Z registered elsewhere ("<<(simulated?"controlled":"existing")<<"), fallback="<<a.fallback[5]<<std::endl;
  check(k.bound&&a.fallback[5],"fallback activation");
  a.click(KeyBtn+5);check(a.keyEdit==5,"editing during replay");
  a.bind('Y',MOD_CONTROL|MOD_SHIFT);check(k.key=='Y'&&k.bound,"rebind");
  a.click(PanelDefault);check(k.key=='Z'&&k.bound&&a.fallback[5],"restore Alt+Z");
  a.click(KeyBtn+5);a.bind(VK_F10,MOD_ALT);check(k.key=='Z',"reject duplicate internal bind");
  if(simulated){
   UnregisterHotKey(other,77);a.retryKeys=0;a.pollKeys();
   check(k.bound&&!a.fallback[5],"native reacquisition");
  }
  a.c.preview=true;DWORD flags=1;
  a.refreshPrivacy();
  check(GetWindowDisplayAffinity(a.h,&flags)&&!flags,"screen visible");
  a.click(CapturePrivacy);
  check(GetWindowDisplayAffinity(a.h,&flags)&&flags==0x11,"hidden on request");
  a.click(PreviewSetting);
  check(GetWindowDisplayAffinity(a.h,&flags)&&flags==0x11,"preview independent");
  a.click(CapturePrivacy);
  check(GetWindowDisplayAffinity(a.h,&flags)&&!flags,"capture restored");
  Preferences settings;settings.file=a.c.file;settings.loadPrefs();
  check(!settings.hideCapture&&settings.keys[5].key=='Z',"persistence");
  a.tab=FilesTab;a.editing.audio=2;a.editing.names={L"Система",L"Микрофон"};
  for(int id:{1,3,2,4,5,0}){a.applyOption(EditAudio,1);a.applyOption(ExportPrefs,id);check(a.plan.audio==1,"profile leaked track");}
  DestroyWindow(other);DestroyWindow(a.h);std::cout<<"Bindings, capture privacy, audio profile regression OK"<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
