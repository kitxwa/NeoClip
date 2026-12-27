#pragma once
#include <atomic>
namespace ncLang {
 inline std::atomic<bool> english{false};
 template<class Char> inline const Char* pick(const Char* ru,const Char* en) noexcept {
  return english.load(std::memory_order_relaxed)?en:ru;
 }
}
