#pragma once
#include "runtime/session_journal.h"
#include <yyjson.h>

#include <array>
#include <chrono>
#include <string_view>
#include <utility>

namespace edui_plus::radio {
// The catalog worker alone owns this read-only handle. Some exit paths do
// not go through the pause menu. Never act on a previous session's last line.
class ShutdownWatch {
  std::filesystem::path directory_, path_;
  std::unique_ptr<void, decltype(&CloseHandle)> file_{nullptr, CloseHandle};
  LONGLONG size_{};
  std::chrono::steady_clock::time_point check_at_{};

public:
  explicit ShutdownWatch(std::filesystem::path directory) : directory_(std::move(directory)) {}

  void attach() noexcept try {
    if (directory_.empty()) directory_ = runtime::journal::directory();
    auto path = runtime::journal::latest(directory_, runtime::journal::process_start());
    if (path.empty() || path == path_) return;
    auto handle = CreateFileW(path.c_str(), GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (handle == INVALID_HANDLE_VALUE) return;
    decltype(file_) candidate(handle, CloseHandle);
    LARGE_INTEGER end{};
    if (!GetFileSizeEx(handle, &end)) return;
    file_ = std::move(candidate);
    path_ = std::move(path);
    size_ = end.QuadPart;
  } catch (...) {
    // An unavailable Journal must not prevent playback.
  }

  bool shutdown() noexcept {
    const auto now = std::chrono::steady_clock::now();
    if (!file_ || now < check_at_) return false;
    check_at_ = now + std::chrono::milliseconds(80);
    LARGE_INTEGER end{};
    if (!GetFileSizeEx(file_.get(), &end) || end.QuadPart == size_) return false;
    if (end.QuadPart < size_) {
      size_ = end.QuadPart;
      return false;
    }
    // The game terminates its Journal with one small JSON line. Only read
    // the bounded tail on growth, including a line split across two writes.
    std::array<char, 1024> tail;
    LARGE_INTEGER start{};
    if (end.QuadPart > static_cast<LONGLONG>(tail.size())) start.QuadPart = end.QuadPart - tail.size();
    const auto count = static_cast<DWORD>(end.QuadPart - start.QuadPart);
    DWORD read{};
    if (!SetFilePointerEx(file_.get(), start, nullptr, FILE_BEGIN) ||
        !ReadFile(file_.get(), tail.data(), count, &read, nullptr) || read != count) return false;
    size_ = end.QuadPart;
    std::string_view line(tail.data(), read);
    if (!line.ends_with('\n')) return false;
    line.remove_suffix(1);
    auto split = line.rfind('\n');
    if (split != line.npos) line.remove_prefix(split + 1);
    else if (start.QuadPart) return false;
    if (line.find("Shutdown") == line.npos) return false;
    std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
        yyjson_read(line.data(), line.size(), 0), yyjson_doc_free);
    return doc && yyjson_equals_str(yyjson_obj_get(yyjson_doc_get_root(doc.get()), "event"), "Shutdown");
  }
};
} // namespace edui_plus::radio
