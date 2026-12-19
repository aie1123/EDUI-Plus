#include "locale.h"

#include "probe/bridge.h"
#include <shellapi.h>
#include <shlobj.h>
#include <yyjson.h>

#include <array>
#include <chrono>
#include <fstream>
#include <memory>
#include <string>

namespace edui_plus::localization {
namespace fs = std::filesystem;
namespace {
using namespace std::literals;
std::wstring preference = L"en-GB";
runtime::log_callback logger{};

std::string_view tag(std::string_view value) {
  const auto prefix = value.substr(0, value.find_first_of("/-_ "));
  constexpr std::pair<std::string_view, std::string_view> names[]{
      {"english","en-GB"}, {"french","fr-FR"}, {"german","de-DE"}, {"russian","ru-RU"},
      {"spanish","es-ES"}, {"portuguese","pt-BR"}, {"brazilian","pt-BR"}, {"chinese","zh-CN"}};
  for (auto [name, code] : names) {
    if (prefix == name || prefix == code.substr(0, 2)) return code;
  }
  return {};
}

template <class Char>
std::string lower(std::basic_string_view<Char> input) {
  std::string result;
  for (auto c : input) {
    if (static_cast<unsigned>(c) > 127) return {};
    result.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c));
  }
  return result;
}

bool active_chinese(fs::path const &dir, fs::file_time_type started) {
  std::error_code ec;
  if (dir.empty() || !fs::is_regular_file(dir / L"mods/edchs.mod", ec)) return false;
  auto path = dir / L"edmodlib.log";
  if (fs::last_write_time(path, ec) < started || ec) return false;
  // EDModHost resets its log on launch. Never persist or report log contents.
  std::ifstream stream(path, std::ios::binary);
  std::array<char, 16384> head{};
  stream.read(head.data(), head.size());
  std::string_view data(head.data(), static_cast<size_t>(stream.gcount()));
  auto start = data.rfind("[EDModHost] Log started");
  if (start == data.npos) return false;
  auto session = data.substr(start);
  return session.find("zh_CN.json") != data.npos &&
         session.find("[edchs][INF] EDChsMod initialized successfully") != data.npos;
}

std::string_view journal_language(fs::path const &folder, fs::file_time_type started) {
  if (folder.empty()) return {};
  std::error_code ec;
  fs::path current_file;
  fs::file_time_type newest = started;
  for (fs::directory_iterator it(folder, ec), last; !ec && it != last; it.increment(ec)) {
    const auto &path = it->path();
    if (!path.filename().native().starts_with(L"Journal.") || path.extension() != L".log") continue;
    std::error_code error;
    auto stamp = it->last_write_time(error);
    if (!error && stamp >= newest) {
      newest = stamp;
      current_file = path;
    }
  }
  if (current_file.empty()) return {};
  std::ifstream file(current_file, std::ios::binary);
  std::array<char, 2048> first{};
  if (!file.getline(first.data(), first.size())) return {};
  std::string_view line(first.data());
  if (line.starts_with("\xef\xbb\xbf")) line.remove_prefix(3);
  std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
      yyjson_read(line.data(), line.size(), 0), yyjson_doc_free);
  if (!doc) return {};
  auto *root = yyjson_doc_get_root(doc.get());
  const char *event = yyjson_get_str(yyjson_obj_get(root, "event"));
  const char *value = yyjson_get_str(yyjson_obj_get(root, "language"));
  if (!event || std::string_view(event) != "Fileheader" || !value) return {};
  return tag(lower(std::string_view(value)));
}

std::wstring language_argument() {
  int count{};
  auto args = CommandLineToArgvW(GetCommandLineW(), &count);
  if (!args) return {};
  std::unique_ptr<void, decltype(&LocalFree)> release(args, LocalFree);
  for (int i = 1; i < count; ++i) {
    std::wstring_view item(args[i]);
    if (!item.starts_with(L'/') && !item.starts_with(L'-')) continue;
    item.remove_prefix(1);
    if (item.starts_with(L'-')) item.remove_prefix(1);
    const auto end = item.find_first_of(L"=:");
    if (lower(item.substr(0, end)) != "language") continue;
    if (end != item.npos) return std::wstring(item.substr(end + 1));
    if (i + 1 < count) return args[i+1];
  }
  return {};
}

Selection detect() {
  if (!preference.empty() && lower(std::wstring_view(preference)) != "auto")
    return resolve(preference, {}, {}, {}, {});
  FILETIME created{}, exited{}, kernel{}, user{};
  if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
    return {"en-GB", "fallback"};
  // On MSVC the filesystem clock uses 100 ns ticks from the Windows FILETIME epoch.
  const auto ticks = (static_cast<std::uint64_t>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
  const auto started = fs::file_time_type(fs::file_time_type::duration(ticks));
  wchar_t game[MAX_PATH * 4]{};
  DWORD n = GetModuleFileNameW(nullptr, game, static_cast<DWORD>(std::size(game)));
  fs::path directory;
  if (n && n < std::size(game)) directory = fs::path(game).parent_path();
  fs::path journals;
  PWSTR saved{};
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_SavedGames, KF_FLAG_DONT_VERIFY, nullptr, &saved))) {
    std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> release(saved, CoTaskMemFree);
    journals = fs::path(saved) / L"Frontier Developments/Elite Dangerous";
  }
  return resolve(preference, directory, journals, started, language_argument());
}
} // namespace

Selection resolve(std::wstring_view setting, fs::path const &game_dir, fs::path const &journals,
                  fs::file_time_type started, std::wstring_view launcher_language) {
  const auto requested = lower(setting);
  if (!setting.empty() && requested != "auto") {
    auto explicit_tag = tag(requested);
    if (!explicit_tag.empty() && (requested == lower(explicit_tag) || requested == explicit_tag.substr(0, 2)))
      return {explicit_tag, "ini"};
    return {"en-GB", "invalid language setting"};
  }
  if (active_chinese(game_dir, started)) return {"zh-CN", "EDChs"};
  if (auto code = tag(lower(launcher_language)); !code.empty()) return {code, "launcher"};
  if (auto code = journal_language(journals, started); !code.empty()) return {code, "journal"};
  return {"en-GB", "fallback"};
}

void configure(std::wstring_view setting, runtime::log_callback log) {
  preference = setting;
  logger = log;
}

std::string_view current() noexcept {
  static const Selection language = []() noexcept -> Selection {
    try {
      auto result = detect();
      probe::locale(result.code);
      if (logger) {
        std::string text = "language: " + std::string(result.code) + " (" + std::string(result.source) + ")";
        logger(std::wstring(text.begin(), text.end()));
      }
      return result;
    } catch (...) {
      if (logger) logger(L"language: en-GB (fallback)");
      return {"en-GB", "fallback"};
    }
  }();
  return language.code;
}
} // namespace edui_plus::localization
