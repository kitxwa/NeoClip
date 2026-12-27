#pragma once
#include <array>
#include "paint.hpp"

inline DWORD tint(DWORD a,DWORD b,float w){
 auto channel=[&](int i){return DWORD(std::lround(float((a>>i)&255)*(1-w)+float((b>>i)&255)*w))<<i;};
 return channel(24)|channel(16)|channel(8)|channel(0);
}
inline DWORD opacity(DWORD color,float amount){
 return (color&0xffffff)|(DWORD(std::clamp(amount,0.f,1.f)*255)<<24);
}
struct Motion {
 struct Curve {float from=0,to=0;double start=0;bool set=false;};
 std::array<Curve,2400> curves{};
 double now=0;
 bool manual=false,repaint=false,running=false,allowed=true;
 void begin(){now=preciseMs();repaint=false;}
 float value(unsigned id,float target,float ms=235){
  auto&c=curves.at(id);
  if(!c.set||!allowed){c={target,target,now,true};return target;}
  float t=std::clamp(float(now-c.start)/ms,0.f,1.f);
  // Immediate response to a new pointer target, then settle without snapping.
  float eased=1-(1-t)*(1-t)*(1-t)*(1+.52f*t);
  float out=c.from+(c.to-c.from)*eased;
  if(c.to!=target)c={out,target,now,true};
  if(std::abs(out-target)>.001f)repaint=true;
  return out;
 }
 void finish(HWND window){
  if(manual){running=repaint;return;}
  if(!window||!IsWindowVisible(window)||IsIconic(window))return;
  if(repaint&&!running)running=SetTimer(window,3,16,nullptr)!=0;
  if(!repaint&&running){KillTimer(window,3);running=false;}
 }
 void pause(HWND window){if(running)KillTimer(window,3);running=false;}
};
