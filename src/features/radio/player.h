#pragma once
#include "runtime/log_callback.h"

#include <filesystem>
#include <memory>
#include <string_view>

namespace edui_plus::radio {

// Normal-thread lifetime. The owner keeps the player alive across panel
// changes and sends Stop on leaving play. Never destroy it inside DllMain.
class Player {
public:
  explicit Player(std::filesystem::path ini, runtime::log_callback log = nullptr,
                  std::filesystem::path journal_directory = {});
  ~Player();
  Player(Player const &) = delete;
  Player &operator=(Player const &) = delete;

  // Coalesces refreshes. Only the worker touches the INI and music folders.
  void refresh() noexcept;

  // Numeric UI bridge. Sources are 1 (stations), 2 (tracks). Indices and
  // UTF-16 chunks are zero based. Play.source.index[.revision] returns 1
  // when accepted. A supplied stale revision or invalid request returns 0.
  double call(std::string_view op) noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace edui_plus::radio
