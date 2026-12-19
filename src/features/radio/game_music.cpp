#include "game_music.h"
#include <windows.h>
#include <cstring>

namespace edui_plus::radio {
namespace {
template<class Fn>
void resolve(HMODULE module, const char *name, Fn &fn) noexcept {
  const auto address = GetProcAddress(module, name);
  static_assert(sizeof(address) == sizeof(fn));
  std::memcpy(&fn, &address, sizeof(fn));
}
} // namespace

GameMusic::GameMusic(runtime::log_callback log) noexcept : log_(log) {
  // Match the exact ABI of the optional Wwise functions exported by the game.
  // No game addresses, settings files or system mixer controls are involved.
  if (auto host = GetModuleHandleW(nullptr)) {
    resolve(host, "?IsInitialized@SoundEngine@AK@@YA_NXZ", initialized_);
    resolve(host, "?GetBackgroundMusicMute@SoundEngine@AK@@YA_NXZ", muted_);
    resolve(host, "?MuteBackgroundMusic@SoundEngine@AK@@YAX_N@Z", mute_);
  }
  if (!initialized_ || !muted_ || !mute_) {
    initialized_ = nullptr;
    if (log_) log_(L"radio: game music control unavailable, leaving mix unchanged");
  }
}

void GameMusic::update(bool audible) noexcept {
  if (!initialized_) return;
  if (playing_ == audible) {
    // Wwise processes the request asynchronously. Check the flag without
    // reasserting a mute if another component later changes it.
    if (owned_ && !confirmed_ && initialized_() && muted_()) {
      confirmed_ = true;
      if (log_) log_(L"radio: Wwise background music mute flag confirmed");
    }
    return;
  }
  playing_ = audible;
  if (!audible) {
    // Queue the matching release even if a fast stop beat the first readback.
    if (owned_ && initialized_()) {
      mute_(false);
      if (log_) log_(L"radio: released background music mute");
    }
    owned_ = confirmed_ = false;
    return;
  }
  if (!initialized_() || muted_()) return;
  mute_(true);
  owned_ = true;
  if (log_) log_(L"radio: requested background music mute");
}

} // namespace edui_plus::radio
