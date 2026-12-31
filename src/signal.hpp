#include "language.hpp"
#pragma once
enum class Signal { Text, Replay, Recording, Recorded, MicOn, MicOff, BufferOn, BufferOff, Saving, ReplayFailed };
inline const wchar_t* caption(Signal kind){
 switch(kind){
  case Signal::Saving:return ncLang::pick(L"Сохраняю повтор…",L"Saving replay…");
  case Signal::ReplayFailed:return ncLang::pick(L"Ошибка сохранения",L"Could not save replay");
  case Signal::Recording:return ncLang::pick(L"Запись началась",L"Recording started");
  case Signal::Recorded:return ncLang::pick(L"Запись сохранена",L"Recording saved");
  case Signal::MicOn:return ncLang::pick(L"Микрофон включён",L"Microphone on");
  case Signal::MicOff:return ncLang::pick(L"Микрофон выключен",L"Microphone off");
  case Signal::BufferOn:return ncLang::pick(L"Повтор включён",L"Replay on");
  case Signal::BufferOff:return ncLang::pick(L"Повтор выключен",L"Replay off");
  default:return ncLang::pick(L"Повтор сохранён",L"Replay saved");
 }
}
