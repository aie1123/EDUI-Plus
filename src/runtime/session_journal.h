#pragma once
#include <windows.h>
#include <shlobj.h>
#include <cstdint>
#include <filesystem>
#include <memory>

namespace edui_plus::runtime::journal {
namespace fs = std::filesystem;

inline fs::file_time_type process_start() {
  FILETIME created{}, exited{}, kernel{}, user{};
  if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
    return fs::file_time_type::max();
  // MSVC's filesystem clock uses 100 ns ticks from the Windows FILETIME epoch.
  const auto ticks = (static_cast<std::uint64_t>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
  return fs::file_time_type(fs::file_time_type::duration(ticks));
}

inline fs::path directory() {
  PWSTR saved{};
  if (FAILED(SHGetKnownFolderPath(FOLDERID_SavedGames, KF_FLAG_DONT_VERIFY, nullptr, &saved))) return {};
  std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> release(saved, CoTaskMemFree);
  return fs::path(saved) / L"Frontier Developments/Elite Dangerous";
}

inline fs::path latest(fs::path const &folder, fs::file_time_type started) {
  if (folder.empty()) return {};
  std::error_code ec;
  fs::path current;
  auto newest = started;
  for (fs::directory_iterator it(folder, ec), last; !ec && it != last; it.increment(ec)) {
    const auto &path = it->path();
    if (!path.filename().native().starts_with(L"Journal.") || path.extension() != L".log") continue;
    std::error_code error;
    auto stamp = it->last_write_time(error);
    if (!error && stamp >= newest) {
      newest = stamp;
      current = path;
    }
  }
  return current;
}
} // namespace edui_plus::runtime::journal
