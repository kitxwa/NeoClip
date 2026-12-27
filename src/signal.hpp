#pragma once
enum class Signal { Text, Replay, Recording, Recorded, MicOn, MicOff, BufferOn, BufferOff };
inline const wchar_t* caption(Signal kind){
 switch(kind){
  case Signal::Recording:return L"Запись началась";
  case Signal::Recorded:return L"Запись сохранена";
  case Signal::MicOn:return L"Микрофон включён";
  case Signal::MicOff:return L"Микрофон выключен";
  case Signal::BufferOn:return L"Повтор включён";
  case Signal::BufferOff:return L"Повтор выключен";
  default:return L"Повтор сохранён";
 }
}
