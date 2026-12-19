#pragma once
#include "runtime/log_callback.h"

namespace edui_plus::radio {

// Owned by the playback worker. Only release a mute requested by this player.
class GameMusic {
public:
  explicit GameMusic(runtime::log_callback log) noexcept;
  ~GameMusic() { update(false); }
  GameMusic(GameMusic const &) = delete;
  GameMusic &operator=(GameMusic const &) = delete;

  void update(bool audible) noexcept;

private:
  bool (*initialized_)(){};
  bool (*muted_)(){};
  void (*mute_)(bool){};
  runtime::log_callback log_{};
  bool playing_{}, owned_{}, confirmed_{};
};

} // namespace edui_plus::radio
