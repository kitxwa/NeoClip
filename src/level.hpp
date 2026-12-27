#pragma once
#include "runtime.hpp"
#include <cmath>
// libobs provides stereo peak levels in dB. No audio samples are retained.
struct Level {
 api::P handle=nullptr;
 std::atomic<float> peak{-100.f};
 std::atomic<ULONGLONG> at{0},signal{0};
 static void update(void*ctx,const float*,const float*peaks,const float*){
  auto& v=*static_cast<Level*>(ctx);
  const auto t=GetTickCount64();
  float db=std::max(peaks[0],peaks[1]);
  if(!std::isfinite(db))db=-100.f;
  v.peak=std::max(db,v.value()-.85f);v.at=t;
  if(db>-60.f)v.signal=t;
 }
 float value()const{return GetTickCount64()-at.load()<350?peak.load():-100.f;}
 void connect(api::P source){
  close();handle=api::obs_volmeter_create(0);
  if(!handle)return;
  api::obs_volmeter_add_callback(handle,update,this);
  if(!api::obs_volmeter_attach_source(handle,source))close();
 }
 void close(){
  if(handle){api::obs_volmeter_remove_callback(handle,update,this);api::obs_volmeter_destroy(handle);handle=nullptr;}
  peak=-100.f;at=0;signal=0;
 }
 ~Level(){close();}
};
