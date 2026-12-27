#include "language.hpp"
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
#include <chrono>
#include <algorithm>
#include <memory>
#include <atomic>
#include <mutex>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using std::string;
using std::wstring;
using namespace std::chrono;
// The installed app lives at the package root. Test utilities also run from bin/64bit.
inline const fs::path& packageRoot(){
 static const fs::path base=[]{
  wchar_t filename[32768]{};GetModuleFileNameW(nullptr,filename,32768);
  auto dir=fs::path(filename).parent_path();
  if(_wcsicmp(dir.filename().c_str(),L"64bit")==0&&_wcsicmp(dir.parent_path().filename().c_str(),L"bin")==0
     &&_wcsicmp(fs::path(filename).filename().c_str(),L"NeoClip.exe")!=0)
   return dir.parent_path().parent_path();
  return dir;
 }();
 return base;
}
inline fs::path home(){return packageRoot()/L"bin/64bit";}
inline string utf(const wstring &s){
 int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
 string r(n,0); WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),r.data(),n,nullptr,nullptr); return r;
}
inline wstring wide(const string&s){
 int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
 wstring r(n,0); MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),r.data(),n); return r;
}
inline string path8(const fs::path&p){return utf(p.generic_wstring());}
inline string safe(const char*s){return s?s:"";}
inline void check(bool yes,const string&what){if(!yes) throw std::runtime_error(what);}
inline fs::path runtimeDir(){
 for(auto d:{packageRoot(),fs::path(L"C:/Program Files/obs-studio")})
  if(fs::is_regular_file(d/L"bin/64bit/obs.dll")) return fs::absolute(d).lexically_normal();
 throw std::runtime_error(ncLang::pick("Не найдена библиотека obs.dll. Нужен комплект NeoClip или OBS Studio 31 x64.","Missing obs.dll. Install NeoClip or OBS Studio 31 x64."));
}
// libobs 31 public C interface, Windows x64. Keep native objects opaque.
namespace api {
using P=void*;
using S=const char*;
struct Video {S module="libobs-d3d11.dll"; uint32_t fps=60,den=1,bw=1920,bh=1080,w=1920,h=1080; int format=2; uint32_t adapter=0; bool gpu=true; int color=2, range=1, scale=4;};
struct Audio {uint32_t rate=48000; int speakers=2;};
struct Call {uint8_t*data=nullptr; size_t len=0,cap=0; bool fixed=false;};
struct Vec {float x,y;};
using VolumeFn=void(*)(P,const float*,const float*,const float*);
using Logger=void(*)(int,S,va_list,P);
inline HMODULE dll=nullptr;
inline fs::path root;
inline FARPROC sym(S id){auto f=GetProcAddress(dll,id);check(f!=nullptr,string("libobs API: ")+id);return f;}
#define BIND(r,n,...) inline r(*n)(__VA_ARGS__)=nullptr;
#define OBS_FUNCTIONS \
 F(uint32_t,obs_get_version) F(S,obs_get_version_string) F(void,base_set_log_handler,Logger,P) \
 F(bool,obs_startup,S,S,P) F(void,obs_shutdown) F(int,obs_reset_video,Video*) F(bool,obs_reset_audio,Audio*) \
 F(int,obs_open_module,P*,S,S) F(bool,obs_init_module,P) F(void,obs_post_load_modules) \
 F(bool,obs_enum_encoder_types,size_t,S*) F(bool,obs_enum_output_types,size_t,S*) F(bool,obs_enum_input_types,size_t,S*) \
 F(P,obs_encoder_defaults,S) F(P,obs_get_source_defaults,S) F(P,obs_output_defaults,S) \
 F(P,obs_data_create) F(void,obs_data_release,P) F(void,obs_data_set_string,P,S,S) F(void,obs_data_set_int,P,S,long long) \
 F(void,obs_data_set_bool,P,S,bool) F(S,obs_data_get_json_with_defaults,P) F(S,obs_data_get_string,P,S) F(int64_t,obs_data_get_int,P,S) \
 F(P,obs_get_source_properties,S) F(P,obs_properties_get,P,S) F(void,obs_properties_destroy,P) \
 F(size_t,obs_property_list_item_count,P) F(S,obs_property_list_item_name,P,size_t) F(S,obs_property_list_item_string,P,size_t) \
 F(P,obs_properties_first,P) F(bool,obs_property_next,P*) F(S,obs_property_name,P) F(int,obs_property_get_type,P) \
 F(P,obs_source_create_private,S,S,P) F(void,obs_source_release,P) F(void,obs_set_output_source,uint32_t,P) \
 F(uint32_t,obs_source_get_width,P) F(uint32_t,obs_source_get_height,P) F(void,obs_source_update,P,P) \
 F(uint32_t,obs_source_get_flags,P) F(void,obs_source_set_flags,P,uint32_t) \
 F(void,obs_source_set_audio_mixers,P,uint32_t) F(void,obs_source_set_volume,P,float) F(void,obs_source_set_muted,P,bool) \
 F(P,obs_volmeter_create,int) F(void,obs_volmeter_destroy,P) F(bool,obs_volmeter_attach_source,P,P) \
 F(void,obs_volmeter_add_callback,P,VolumeFn,P) F(void,obs_volmeter_remove_callback,P,VolumeFn,P) \
 F(P,obs_scene_create_private,S) F(P,obs_scene_get_source,P) F(P,obs_scene_add,P,P) F(void,obs_scene_release,P) \
 F(void,obs_sceneitem_set_bounds_type,P,int) F(void,obs_sceneitem_set_bounds,P,const Vec*) F(void,obs_sceneitem_set_alignment,P,uint32_t) \
 F(P,obs_video_encoder_create,S,S,P,P) F(P,obs_audio_encoder_create,S,S,P,size_t,P) F(void,obs_encoder_release,P) \
 F(void,obs_encoder_set_video,P,P) F(void,obs_encoder_set_audio,P,P) F(P,obs_get_video) F(P,obs_get_audio) \
 F(P,obs_output_create,S,S,P,P) F(void,obs_output_release,P) F(void,obs_output_set_video_encoder,P,P) \
 F(void,obs_output_set_audio_encoder,P,P,size_t) F(bool,obs_output_start,P) F(void,obs_output_stop,P) F(void,obs_output_force_stop,P) \
 F(bool,obs_output_active,P) F(void,obs_output_pause,P,bool) F(bool,obs_output_paused,P) F(int,obs_output_get_total_frames,P) \
 F(S,obs_output_get_last_error,P) F(P,obs_output_get_proc_handler,P) F(bool,proc_handler_call,P,S,Call*) F(void,bfree,P) \
 F(bool,calldata_get_string,const Call*,S,S*) F(double,obs_get_active_fps) F(uint32_t,obs_get_total_frames) F(uint32_t,obs_get_lagged_frames) \
 F(P,obs_output_get_signal_handler,P) F(void,signal_handler_connect,P,S,void(*)(P,Call*),P)
#define F BIND
OBS_FUNCTIONS
#undef F
#undef BIND
inline void load(){
 if(dll)return;
 root=runtimeDir();
 auto bin=root/L"bin/64bit";
 check(SetCurrentDirectoryW(bin.c_str())!=0,"OBS runtime directory");
 check(SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)&&AddDllDirectory(bin.c_str()),"OBS DLL directory");
 // OBS resolves its encoder probes and muxer beside the host executable.
 // Their dependent DLLs stay in bin/64bit. Never change the system PATH.
 DWORD count=GetEnvironmentVariableW(L"PATH",nullptr,0);
 std::vector<wchar_t> path(count?count:1);
 if(count)check(GetEnvironmentVariableW(L"PATH",path.data(),count)<count,"Read process PATH");
 auto env=bin.wstring()+(count?wstring(L";")+path.data():L"");
 check(SetEnvironmentVariableW(L"PATH",env.c_str())!=0,"OBS helper path");
 dll=LoadLibraryW((bin/L"obs.dll").c_str());
 check(dll!=nullptr,ncLang::pick("Не удалось загрузить libobs, код ","Could not load libobs, code ")+std::to_string(GetLastError()));
 #define F(r,n,...) n=reinterpret_cast<decltype(n)>(sym(#n));
 OBS_FUNCTIONS
 #undef F
 check((obs_get_version()>>24)==31,ncLang::pick("Для этой сборки нужна версия libobs 31.x","This build requires libobs 31.x"));
}
inline bool module(S id,bool (*init)(P)=nullptr){
 P mod=nullptr;
 auto file=path8(root/L"obs-plugins/64bit"/(string(id)+".dll"));
 auto data=path8(root/L"data/obs-plugins"/id);
 int code=obs_open_module(&mod,file.c_str(),data.c_str());
 return code==0 && mod && (init?init(mod):obs_init_module(mod));
}
struct Data {
 P p;
 explicit Data(P ptr=obs_data_create()):p(ptr){}
 Data(const Data&)=delete;
 ~Data(){if(p)obs_data_release(p);}
 void str(S k,const string &v){obs_data_set_string(p,k,v.c_str());}
 void num(S k,int64_t v){obs_data_set_int(p,k,v);}
 void flag(S k,bool v){obs_data_set_bool(p,k,v);}
};
}
