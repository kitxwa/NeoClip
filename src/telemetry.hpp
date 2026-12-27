#pragma once
#include "runtime.hpp"
#include "counter.hpp"

namespace counter {
// A request is scoped to the current foreground PID. A generation prevents
// stale samples after Alt+Tab, changing FPS mode or losing the source.
struct Feed {
 std::atomic<uint64_t> request{0},result{0};
 std::atomic<ULONGLONG> at{0};
 void target(DWORD pid){
  uint64_t old=request.load();
  if(DWORD(old)!=pid)request.store(((old+0x100000000ull)&0xffffffff00000000ull)|pid);
 }
 int latest(DWORD pid,ULONGLONG now)const{
  auto id=request.load(),value=result.load();
  if(!pid||DWORD(id)!=pid||DWORD(value>>32)!=DWORD(id>>32))return 0;
  auto stamp=at.load();
  return now>=stamp&&now-stamp<=850?int(DWORD(value)):0;
 }
};
inline Feed feed;

// The CS2 counter updates more slowly than the video. A single high-
// confidence digit error must not turn into a peak or a spurious dip.
struct Consensus {
 int candidate=0,count=0,previous=0;
 ULONGLONG since=0,last=0;
 int accept(int value,ULONGLONG now){
  if(!value)return 0;
  if(value!=candidate||now-since>380){
   candidate=value;count=0;since=now;
  }
  bool jump=previous&&now-last<1500&&(value*10>previous*16||value*16<previous*10);
  if(++count<(jump?3:2))return 0;
  previous=value;last=since=now;return value;
 }
};

// Work only on the already selected libobs output. Copy a 96x32 corner
// into a tiny GPU texture, then map two frames later, never a full frame.
struct Reader {
 using P=api::P;
 P texture=nullptr,stage=nullptr;
 int format=0,pending=0;uint64_t token=0;
 Consensus confirm;
 ULONGLONG next=0;
 bool attached=false;
 using Callback=void(*)(void*);
 void (*add)(Callback,P)=nullptr,(*remove)(Callback,P)=nullptr;
 void (*enter)()=nullptr,(*leave)()=nullptr;
 P (*mainTexture)()=nullptr;
 uint32_t (*width)(P)=nullptr,(*height)(P)=nullptr;
 int (*color)(P)=nullptr;
 P (*make)(uint32_t,uint32_t,int,uint32_t,const uint8_t**,uint32_t)=nullptr;
 P (*surface)(uint32_t,uint32_t,int)=nullptr;
 void (*copy)(P,uint32_t,uint32_t,P,uint32_t,uint32_t,uint32_t,uint32_t)=nullptr;
 void (*transfer)(P,P)=nullptr;
 bool (*map)(P,uint8_t**,uint32_t*)=nullptr;
 void (*unmap)(P)=nullptr,(*release)(P)=nullptr,(*destroy)(P)=nullptr;
 static void frame(P self){static_cast<Reader*>(self)->read();}
 void start(){
  if(attached)return;
  // Optional: a runtime without these symbols still records normally.
  #define LOAD(field,name) field=reinterpret_cast<decltype(field)>(GetProcAddress(api::dll,#name));if(!field)return
  LOAD(add,obs_add_main_rendered_callback);LOAD(remove,obs_remove_main_rendered_callback);
  LOAD(enter,obs_enter_graphics);LOAD(leave,obs_leave_graphics);
  LOAD(mainTexture,obs_get_main_texture);LOAD(width,gs_texture_get_width);LOAD(height,gs_texture_get_height);
  LOAD(color,gs_texture_get_color_format);LOAD(make,gs_texture_create);LOAD(surface,gs_stagesurface_create);
  LOAD(copy,gs_copy_texture_region);LOAD(transfer,gs_stage_texture);LOAD(map,gs_stagesurface_map);
  LOAD(unmap,gs_stagesurface_unmap);LOAD(release,gs_texture_destroy);LOAD(destroy,gs_stagesurface_destroy);
  #undef LOAD
  attached=true;add(frame,this);
 }
 void freeTextures(){
  if(texture)release(texture);if(stage)destroy(stage);
  texture=stage=nullptr;pending=format=0;
 }
 void read(){
  auto id=feed.request.load();
  if(!DWORD(id)){pending=0;return;}
  if(id!=token){token=id;pending=0;next=0;confirm={};}
  if(pending){
   if(--pending)return;
   uint8_t*data=nullptr;uint32_t stride=0;
   if(map(stage,&data,&stride)){
    auto fps=recognize(data,stride);unmap(stage);
    auto stamp=GetTickCount64();
    if(confirm.accept(fps,stamp)){
     feed.at.store(stamp);feed.result.store((id&0xffffffff00000000ull)|uint32_t(fps));
    }
   }
   return;
  }
  auto now=GetTickCount64();if(now<next)return;next=now+115;
  auto main=mainTexture();
  if(!main||width(main)!=1920||height(main)!=1080)return;
  int fmt=color(main);
  if(fmt<3||fmt>5)return; // GS_RGBA, GS_BGRX, GS_BGRA (8-bit SDR)
  if(fmt!=format){
   freeTextures();
   texture=make(96,32,fmt,1,nullptr,0);stage=surface(96,32,fmt);
   if(!texture||!stage){freeTextures();next=now+5000;return;}
   format=fmt;
  }
  copy(texture,0,0,main,1920-96,0,96,32);transfer(stage,texture);pending=2;
 }
 void stop(){
  if(!attached)return;
  remove(frame,this);enter();freeTextures();leave();
  attached=false;next=0;confirm={};feed.result.store(0);
 }
 ~Reader(){stop();}
};
}
