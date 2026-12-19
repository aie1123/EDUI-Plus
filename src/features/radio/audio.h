#pragma once
#include "runtime/log_callback.h"
#include <cstdint>
#include <memory>
#include <string>

namespace edui_plus::radio {

struct AudioStatus {
  std::uint64_t current{}, pending{}, failed{};
  bool paused{}, ended{};
  unsigned volume{35};
  long error{}; // HRESULT. Source names and addresses stay private.
  // Whole seconds rounded up for the current local file. Unknown or live = 0.
  unsigned remaining_seconds{}, duration_seconds{};
};

// Construct in normal application code. Destroy outside DllMain, as destruction
// joins the audio thread. Playback never begins until play() is requested.
class Audio {
public:
  explicit Audio(runtime::log_callback log = nullptr);
  ~Audio();
  Audio(Audio const &) = delete;
  Audio &operator=(Audio const &) = delete;

  // Nonzero IDs identify items in the caller's own list. A failed switch
  // leaves the previous item selected. Only local items support pause.
  // Resume seekable local files only. Invalid or near-end positions start
  // from zero. Live stations always connect at the current broadcast.
  void play(std::wstring source, std::uint64_t id, unsigned resume_seconds = 0);
  // On disembark, discard an unconfirmed replacement without losing the
  // current track or racing a simultaneous successful handoff.
  AudioStatus cancel_pending();
  void stop();
  void pause(bool paused);
  void volume(unsigned percent);
  AudioStatus status() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace edui_plus::radio
