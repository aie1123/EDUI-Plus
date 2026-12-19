#include "bridge.h"
#include "player.h"

#include <mutex>
#include <utility>

namespace edui_plus::radio::bridge {
namespace {
// The resource hook pins this module for the lifetime of the process.
// Avoid a static Player destructor, which would join workers under loader lock.
std::mutex guard;
std::wstring_view path;
runtime::log_callback logger{};
Player *player{};

bool supported(std::string_view op) {
  constexpr std::string_view names[] = {
    "Version", "Refresh", "Loading", "Revision", "Default", "Count.1", "Count.2",
    "Source", "Index", "State", "Failed", "Remaining", "Duration", "Volume",
    "VolumeUp", "VolumeDown", "Stop", "Toggle", "Prev", "Next",
    "Restart", "LocalMode", "NextMode", "ResumeLocal", "ToggleResume",
    "PlayOnFoot", "ToggleOnFoot",
    "Browse.0", "Browse.1", "Browse.2", "Last.1", "Last.2"
  };
  for (auto name : names) if (op == name) return true;
  // Keep unknown methods in the game's dispatcher. Player checks numeric
  // ranges and the optional catalog revision before accepting a selection.
  for (std::string_view prefix : {"Now.", "Title.", "Play."}) {
    if (op.starts_with(prefix)) {
      auto args = op.substr(prefix.size());
      return !args.empty() && args.find_first_not_of("0123456789.") == args.npos;
    }
  }
  return false;
}
} // namespace

void configure(std::wstring_view ini_path, runtime::log_callback log) noexcept {
  std::lock_guard lock(guard);
  path = ini_path;
  logger = log;
}

bool request(std::string_view op, double &result) noexcept {
  if (!supported(op)) return false;
  std::lock_guard lock(guard);
  if (path.empty()) return false;
  result = 0;
  if (op == "Version") {
    result = 1;
    return true;
  }
  try {
    if (!player) player = new Player(path, logger);
    if (op == "Refresh") {
      player->refresh();
      if (logger) logger(L"radio: native panel requested a catalog refresh");
      result = 1;
    } else {
      result = player->call(op);
      if (logger && op.starts_with("Play.") && result)
        logger(L"radio: playback request accepted");
    }
  } catch (...) {
    if (logger) logger(L"radio: player initialization failed");
  }
  return true;
}

void stop_for_exit() noexcept {
  std::lock_guard lock(guard);
  if (player && player->call("State") && player->call("Stop") && logger)
    logger(L"radio: stopped for confirmed quit");
}

void shutdown() noexcept {
  Player *retired{};
  {
    std::lock_guard lock(guard);
    path = {};
    logger = nullptr;
    retired = std::exchange(player, nullptr);
  }
  delete retired;
}
} // namespace edui_plus::radio::bridge
