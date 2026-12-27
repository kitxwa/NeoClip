#pragma once
#include <windows.h>
#include <mmsystem.h>
#include <span>
#include "ui_samples.hpp"

struct UiFeedback {
 enum Tone { Tap, Record, Replay };
 static std::span<const unsigned char> render(Tone tone=Tap){
  switch(tone){
   case Record:return ui_samples::B2;
   case Replay:return ui_samples::C1;
   default:return ui_samples::A3;
  }
 }
 ULONGLONG until=0;
 Tone previous=Tap;
 void play(Tone tone=Tap){
  auto now=GetTickCount64();
  if(now<until&&previous==tone)return;
  auto bytes=render(tone);
  if(PlaySoundW(reinterpret_cast<LPCWSTR>(bytes.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT)){
   previous=tone;
   until=now+(tone==Tap?68:100);
  }
 }
 void cancel(){
  if(until>GetTickCount64())PlaySoundW(nullptr,nullptr,0);
  until=0;
 }
};
