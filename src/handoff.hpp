#include "language.hpp"
#pragma once
#include "motion.hpp"
#include <shobjidl.h>
#include <windowsx.h>

// Files stay on this PC until the user chooses the chat or drops them on a site.
namespace handoff {
using Files=std::vector<fs::path>;
inline const wchar_t* web(int profile){
 switch(profile){
  case 1:return L"https://web.telegram.org/";
  case 2:return L"https://www.youtube.com/upload";
  case 3:return L"https://www.instagram.com/";
  case 4:return L"https://www.tiktok.com/tiktokstudio/upload";
  case 5:return L"https://discord.com/channels/@me";
  default:return nullptr;
 }
}
inline wstring args(const Files& files){
 wstring result=L"--";
 for(auto&file:files)result+=L" \""+file.wstring()+L"\"";
 return result;
}
inline bool valid(const Files&files){
 if(files.empty())return false;
 for(auto&f:files){
  auto name=f.filename().wstring();
  if(!f.is_absolute()||f.extension()!=L".mp4"||name.find_first_of(L"\":")!=wstring::npos||
     !(name.starts_with(L"Clip_")||name.starts_with(L"Replay_")||name.starts_with(L"Recording_")))return false;
  auto attr=GetFileAttributesW(f.c_str());
  if(attr==INVALID_FILE_ATTRIBUTES||(attr&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
 }
 return true;
}
inline ComPtr<IDataObject> fileObject(const Files& files){
 // Shell creates a standard CF_HDROP data object, including Unicode paths.
 ComPtr<IDataObject> out;
 if(!valid(files))return out;
 std::vector<PIDLIST_ABSOLUTE> items(files.size(),nullptr);
 bool ok=true;
 for(size_t i=0;i<items.size();i++)if(FAILED(SHParseDisplayName(files[i].c_str(),nullptr,&items[i],0,nullptr))){ok=false;break;}
 ComPtr<IShellItemArray> list;
 std::vector<PCIDLIST_ABSOLUTE> refs(items.begin(),items.end());
 if(ok&&SUCCEEDED(SHCreateShellItemArrayFromIDLists(UINT(refs.size()),refs.data(),list.GetAddressOf())))
  list->BindToHandler(nullptr,BHID_DataObject,IID_PPV_ARGS(out.GetAddressOf()));
 for(auto item:items)CoTaskMemFree(item);
 return out;
}
inline bool launch(HWND owner,const wchar_t*target,const wchar_t*params=nullptr){
 SHELLEXECUTEINFOW info{sizeof(info)};info.hwnd=owner;
 info.fMask=SEE_MASK_FLAG_NO_UI|SEE_MASK_NOASYNC;
 info.lpVerb=L"open";info.lpFile=target;info.lpParameters=params;info.nShow=SW_SHOWNORMAL;
 return ShellExecuteExW(&info)!=FALSE;
}
struct Card{
 HWND win{};Files files;wstring title;int profile=0;float scale=1;bool dragging=false,failed=false;
 static constexpr int width=346,height=88;
 void hide(){if(win){KillTimer(win,1);ShowWindow(win,SW_HIDE);}files.clear();}
 void render(gd::Graphics&g){
  Canvas p(g);g.Clear(gd::Color(bg));
  p.fade(0,0,width,height,10,tint(panel,accent,.19f),bg,28);
  p.rect(.5f,.5f,width-1,height-1,12,0,accent);
  p.glow(33,44,33,37,accent,.33f);p.icon(0xe74a,33,44,white,22);
  p.txt(title+(files.size()>1?L"   ·   "+num(int(files.size()))+L" MP4":L"   ·   MP4"),59,9,241,28,16,white,0,true);
  p.txt(failed?ncLang::pick(L"Файл недоступен",L"File unavailable"):profile==3?ncLang::pick(L"Создать → Публикация",L"Create → Post"):profile==1||profile==5?ncLang::pick(L"Откройте нужный чат",L"Open the chat"):ncLang::pick(L"Откройте форму загрузки",L"Open the upload page"),59,36,275,20,13,failed?red:muted);
  p.txt(ncLang::pick(L"Перетащите отсюда ",L"Drag from here: ")+wstring(files.size()>1?ncLang::pick(L"файлы",L"files"):ncLang::pick(L"видео",L"video")),59,55,272,23,14,accent,0,true);
  p.icon(0xe711,width-23,24,white,14);
 }
 static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){
  auto self=(Card*)GetWindowLongPtr(h,GWLP_USERDATA);
  if(m==WM_NCCREATE){self=(Card*)((CREATESTRUCT*)lp)->lpCreateParams;SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)self);}
  if(!self)return DefWindowProc(h,m,wp,lp);
  if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  if(m==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,IDC_HAND));return TRUE;}
  if(m==WM_CLOSE||m==WM_TIMER){if(!self->dragging)self->hide();return 0;}
  if(m==WM_LBUTTONDOWN&&!self->dragging){
   if(GET_X_LPARAM(lp)>(width-47)*self->scale&&GET_Y_LPARAM(lp)<48*self->scale){self->hide();return 0;}
   auto obj=fileObject(self->files);
   if(!obj){self->failed=true;InvalidateRect(h,nullptr,FALSE);return 0;}
   self->dragging=true;DWORD effect=0;
   HRESULT status=SHDoDragDrop(h,obj.Get(),nullptr,DROPEFFECT_COPY,&effect);
   self->dragging=false;
   if(status==DRAGDROP_S_DROP&&effect)self->hide();
   return 0;
  }
  if(m==WM_PAINT){
   PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);
   {gd::Graphics g(dc);g.ScaleTransform(self->scale,self->scale);self->render(g);}
   EndPaint(h,&ps);return 0;
  }
  return DefWindowProc(h,m,wp,lp);
 }
 bool show(HWND owner){
  if(!win){
   WNDCLASSW cls{};cls.hInstance=GetModuleHandle(nullptr);cls.lpfnWndProc=proc;cls.lpszClassName=L"NeoClipFileDrop";RegisterClassW(&cls);
   win=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,cls.lpszClassName,L"",WS_POPUP,0,0,0,0,nullptr,nullptr,cls.hInstance,this);
   if(!win)return false;
   SetWindowDisplayAffinity(win,0x11);
  }
  MONITORINFO mi{sizeof(mi)};
  if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTOPRIMARY),&mi))return false;
  scale=GetDpiForWindow(owner)/96.f;
  int w=int(width*scale),h=int(height*scale);
  auto region=CreateRoundRectRgn(0,0,w+1,h+1,int(24*scale),int(24*scale));
  if(!SetWindowRgn(win,region,FALSE))DeleteObject(region);
  failed=false;
  SetTimer(win,1,120000,nullptr);InvalidateRect(win,nullptr,FALSE);
  return SetWindowPos(win,HWND_TOPMOST,mi.rcWork.right-w-22,mi.rcWork.bottom-h-40,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW)!=FALSE;
 }
 void send(HWND owner,int target,const wstring&name,const Files&paths){
  check(!dragging&&web(target)&&valid(paths),ncLang::pick("Клип недоступен","Clip unavailable"));
  hide();files=paths;profile=target;title=name;
  if(target==1){
   wchar_t dir[MAX_PATH]{};
   if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,dir))){
    auto exe=fs::path(dir)/L"Telegram Desktop"/L"Telegram.exe";
    auto params=args(paths);
    if(params.size()<31000&&GetFileAttributesW(exe.c_str())!=INVALID_FILE_ATTRIBUTES&&launch(owner,exe.c_str(),params.c_str()))return;
   }
  }
  bool opened=false;
  if(target==5){
   DWORD bytes=0;
   if(RegGetValueW(HKEY_CLASSES_ROOT,L"discord\\shell\\open\\command",nullptr,RRF_RT_REG_SZ,nullptr,nullptr,&bytes)==ERROR_SUCCESS&&bytes>2)
    opened=launch(owner,L"discord://-/channels/@me");
  }
  check(opened||launch(owner,web(target)),ncLang::pick("Не удалось открыть приложение или браузер. Используйте «Скопировать».","Could not open the app or browser. Use Copy."));
  check(show(owner),ncLang::pick("Перетаскивание недоступно. Используйте кнопку «Скопировать».","Drag and drop unavailable. Use Copy."));
 }
 ~Card(){if(win)DestroyWindow(win);}
};
}
