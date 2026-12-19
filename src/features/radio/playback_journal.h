#pragma once
#include "runtime/session_journal.h"
#include <yyjson.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <string_view>
#include <utility>

namespace edui_plus::radio {
enum class PlaybackEvent { none, disembark, embark, reset, shutdown };

// Only the catalog worker reads the current session's appended records.
class PlaybackJournal {
  std::filesystem::path directory_, path_;
  std::unique_ptr<void, decltype(&CloseHandle)> file_{nullptr, CloseHandle};
  LONGLONG size_{};
  std::chrono::steady_clock::time_point check_at_{};
  std::array<char, 2048> line_{};
  size_t used_{};

  static PlaybackEvent parse(std::string_view line) noexcept {
    if (line.find("Disembark") == line.npos && line.find("Embark") == line.npos &&
        line.find("Shutdown") == line.npos && line.find("Died") == line.npos &&
        line.find("LoadGame") == line.npos && line.find("Resurrect") == line.npos)
      return PlaybackEvent::none;
    std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
        yyjson_read(line.data(), line.size(), 0), yyjson_doc_free);
    if (!doc) return PlaybackEvent::none;
    auto *root = yyjson_doc_get_root(doc.get());
    auto *event = yyjson_obj_get(root, "event");
    if (yyjson_equals_str(event, "Shutdown")) return PlaybackEvent::shutdown;
    if (yyjson_equals_str(event, "Died") || yyjson_equals_str(event, "LoadGame") ||
        yyjson_equals_str(event, "Resurrect")) return PlaybackEvent::reset;
    // Disembark from either ship or SRV means boots on the ground.
    // LaunchSRV, DockSRV, LaunchFighter and DockFighter are not walking.
    if (yyjson_equals_str(event, "Disembark")) return PlaybackEvent::disembark;
    if (yyjson_equals_str(event, "Embark") && !yyjson_is_true(yyjson_obj_get(root, "Taxi")))
      return PlaybackEvent::embark;
    return PlaybackEvent::none;
  }

public:
  explicit PlaybackJournal(std::filesystem::path directory) : directory_(std::move(directory)) {}

  void attach(bool idle) noexcept try {
    if (directory_.empty()) directory_ = runtime::journal::directory();
    auto path = runtime::journal::latest(directory_, runtime::journal::process_start());
    if (path.empty() || (!idle && path == path_)) return;
    auto handle = CreateFileW(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return;
    decltype(file_) candidate(handle, CloseHandle);
    LARGE_INTEGER end{};
    if (!GetFileSizeEx(handle, &end)) return;
    file_ = std::move(candidate);
    path_ = std::move(path);
    size_ = end.QuadPart;
    used_ = 0;
  } catch (...) {
    // An unavailable Journal must not prevent playback.
  }

  PlaybackEvent poll() noexcept {
    const auto now = std::chrono::steady_clock::now();
    if (!file_ || now < check_at_) return PlaybackEvent::none;
    check_at_ = now + std::chrono::milliseconds(80);
    LARGE_INTEGER end{};
    if (!GetFileSizeEx(file_.get(), &end) || end.QuadPart == size_) return PlaybackEvent::none;
    if (end.QuadPart < size_) {
      size_ = end.QuadPart;
      used_ = 0;
      return PlaybackEvent::none;
    }
    // Music, loadout and backpack records can immediately follow Disembark.
    // Bound each tick and skip oversized records up to their next newline.
    std::array<char, 32768> bytes;
    LARGE_INTEGER start{};
    start.QuadPart = size_;
    const auto count = static_cast<DWORD>((std::min<LONGLONG>)(end.QuadPart - size_, bytes.size()));
    DWORD read{};
    if (!SetFilePointerEx(file_.get(), start, nullptr, FILE_BEGIN) ||
        !ReadFile(file_.get(), bytes.data(), count, &read, nullptr)) return PlaybackEvent::none;
    size_ += read;
    auto result = PlaybackEvent::none;
    for (char c : std::string_view(bytes.data(), read)) {
      if (c != '\n') {
        if (used_ < line_.size()) line_[used_++] = c;
        continue;
      }
      if (used_ && used_ < line_.size()) {
        const auto event = parse({line_.data(), used_});
        if (event == PlaybackEvent::shutdown ||
            (event != PlaybackEvent::none && result != PlaybackEvent::reset && result != PlaybackEvent::shutdown))
          result = event;
      }
      used_ = 0;
    }
    return result;
  }
};
} // namespace edui_plus::radio
