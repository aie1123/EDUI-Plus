#include "catalog.h"
#include <windows.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdint>
#include <map>
#include <memory>

namespace edui_plus::radio {
namespace {
namespace fs = std::filesystem;
using Fields = std::map<std::wstring, std::wstring>;
using Sections = std::map<unsigned, Fields>;

constexpr DWORD max_bytes = 1024 * 1024;
constexpr std::wstring_view modes[] = {L"sequential", L"shuffle", L"repeat_all", L"repeat_one"};

struct Station {
  const wchar_t *title;
  const wchar_t *url;
};
constexpr Station default_stations[] = {
    {L"Radio Sidewinder", L"https://radiosidewinder.out.airtime.pro/radiosidewinder_a"},
    {L"Hutton Orbital Radio", L"https://quincy.torontocast.com/hutton"},
    {L"SomaFM - Deep Space One", L"https://ice6.somafm.com/deepspaceone-128-mp3"},
    {L"SomaFM - Space Station Soma", L"https://ice6.somafm.com/spacestation-128-mp3"},
    {L"SomaFM - Mission Control", L"https://ice4.somafm.com/missioncontrol-128-mp3"},
    {L"SomaFM - Groove Salad", L"https://ice6.somafm.com/groovesalad-128-mp3"},
};

std::wstring_view trim(std::wstring_view s) {
  auto first = s.find_first_not_of(L" \t\r");
  if (first == s.npos) return {};
  return s.substr(first, s.find_last_not_of(L" \t\r") + 1 - first);
}

std::wstring lower(std::wstring_view value) {
  std::wstring s(value);
  for (auto &ch : s)
    if (ch >= L'A' && ch <= L'Z') ch = wchar_t(ch + (L'a' - L'A'));
  return s;
}

bool number(std::wstring_view s, unsigned &value) {
  if (s.empty() || s.size() > 9) return false;
  value = 0;
  for (wchar_t ch : s) {
    if (ch < L'0' || ch > L'9') return false;
    value = value * 10 + (ch - L'0');
  }
  return true;
}

struct File {
  HANDLE handle{INVALID_HANDLE_VALUE};
  File() = default;
  File(File const &) = delete;
  File &operator=(File const &) = delete;
  ~File() { close(); }
  void close() noexcept {
    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
    handle = INVALID_HANDLE_VALUE;
  }
};

// Allow readers while preparing an update. Keep the original open until
// the replacement is ready, so an editor cannot overwrite it mid-merge.
bool read_utf8(fs::path const &ini, std::wstring &text, File &file, bool saving) {
  file.handle = CreateFileW(ini.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                            OPEN_EXISTING, saving ? FILE_FLAG_OPEN_REPARSE_POINT : 0, nullptr);
  if (file.handle == INVALID_HANDLE_VALUE) {
    auto error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || (!saving && error == ERROR_PATH_NOT_FOUND);
  }
  BY_HANDLE_FILE_INFORMATION info{};
  if (!GetFileInformationByHandle(file.handle, &info) || info.nFileSizeHigh || info.nFileSizeLow > max_bytes)
    return false;
  if (saving && (info.nNumberOfLinks != 1 || (info.dwFileAttributes &
      (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_DIRECTORY)))) return false;
  std::string bytes(info.nFileSizeLow, '\0');
  if (bytes.empty()) return true;
  DWORD got{};
  if (!ReadFile(file.handle, bytes.data(), info.nFileSizeLow, &got, nullptr) ||
      got != info.nFileSizeLow || bytes.find('\0') != bytes.npos) return false;
  int n = static_cast<int>(bytes.size());
  int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), n, nullptr, 0);
  if (!count) return false;
  text.resize(count);
  return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(), n, text.data(), count) == count;
}

bool station_url(std::wstring const &url) {
  if (lower(url.substr(0, 8)) != L"https://" || url.find_first_of(L" \t\\\"") != url.npos) return false;
  auto host = url.substr(8, url.find_first_of(L"/?#", 8) - 8);
  return !host.empty() && host.front() != L':' && host.find(L'@') == host.npos;
}

struct Parsed {
  Catalog catalog;
  Sections folders;
  bool include_default_stations{true};
  // Views into the original text exclude surrounding quotes, spaces and comments.
  std::wstring_view volume, source, mode, resume, on_foot;
  size_t header_end{std::wstring_view::npos};
};

bool parse(std::wstring const &text, Parsed &result, bool saving) {
  std::wstring_view input(text);
  if (input.starts_with(L'\ufeff')) input.remove_prefix(1);
  Fields settings;
  Sections stations;
  Fields *section = nullptr;
  bool in_section = false;
  while (!input.empty()) {
    auto nl = input.find(L'\n');
    auto raw = input.substr(0, nl);
    input.remove_prefix(nl == input.npos ? input.size() : nl + 1);
    if (nl != input.npos && raw.ends_with(L'\r')) raw.remove_suffix(1);
    if (saving && raw.find(L'\r') != raw.npos) return false;
    auto line = trim(raw);
    if (line.empty() || line.front() == L';' || line.front() == L'#') continue;
    if (line.front() == L'[') {
      if (line.back() != L']') return false;
      auto key = lower(trim(line.substr(1, line.size() - 2)));
      if (saving && (key.empty() || key.find_first_of(L"[]") != key.npos)) return false;
      in_section = true;
      section = nullptr;
      if (key == L"radio") {
        if (result.header_end != input.npos) return false;
        result.header_end = static_cast<size_t>(raw.data() - text.data()) + raw.size();
        section = &settings;
      } else if (key.starts_with(L"radio.")) {
        constexpr std::wstring_view station_prefix = L"radio.station.";
        constexpr std::wstring_view folder_prefix = L"radio.folder.";
        bool station = key.starts_with(station_prefix);
        if (!station && !key.starts_with(folder_prefix)) return false;
        unsigned index;
        auto prefix = station ? station_prefix : folder_prefix;
        if (!number(key.substr(prefix.size()), index) || !index) return false;
        auto [it, added] = (station ? stations : result.folders).try_emplace(index);
        if (!added) return false;
        section = &it->second;
      }
      continue;
    }
    auto pos = line.find(L'=');
    if (!section) {
      if (saving && (!in_section || pos == line.npos || !pos)) return false;
      continue;
    }
    if (pos == line.npos) return false;
    auto key = lower(trim(line.substr(0, pos)));
    auto value = trim(line.substr(pos + 1));
    if (section == &settings) {
      // A trailing comment on a preference must never consume URL fragments.
      auto mark = value.find_first_of(L";#");
      if (mark != value.npos && mark && (value[mark - 1] == L' ' || value[mark - 1] == L'\t'))
        value = trim(value.substr(0, mark));
    }
    if (value.size() >= 2 && value.front() == L'"' && value.back() == L'"')
      value = value.substr(1, value.size() - 2);
    if (key.empty() || value.empty() || value.size() > 32760 ||
        std::any_of(value.begin(), value.end(), [](wchar_t c) { return c < 32; }) ||
        !section->emplace(key, value).second) return false;
    if (section == &settings) {
      if (key == L"default_source") {
        result.source = value;
        auto source = lower(value);
        if (source == L"local") result.catalog.default_source = Source::local;
        else if (source == L"galnet") result.catalog.default_source = Source::galnet;
        else if (source != L"network") return false;
      } else if (key == L"volume") {
        result.volume = value;
        if (!number(value, result.catalog.volume) || result.catalog.volume > 100) return false;
      } else if (key == L"include_default_stations") {
        if (value != L"0" && value != L"1") return false;
        result.include_default_stations = value == L"1";
      } else if (key == L"local_mode") {
        auto option = std::ranges::find(modes, lower(value));
        if (option == std::end(modes)) return false;
        result.mode = value;
        result.catalog.local_mode = static_cast<LocalMode>(option - modes);
      } else if (key == L"resume_local") {
        if (value != L"0" && value != L"1") return false;
        result.resume = value;
        result.catalog.resume_local = value == L"1";
      } else if (key == L"play_on_foot") {
        if (value != L"0" && value != L"1") return false;
        result.on_foot = value;
        result.catalog.play_on_foot = value == L"1";
      } else return false;
    }
  }
  for (auto const &[id, fields] : stations) {
    if (fields.size() != 2 || !fields.contains(L"name") || !fields.contains(L"url") ||
        !station_url(fields.at(L"url"))) return false;
    result.catalog.stations.push_back({fields.at(L"name"), L"https://" + fields.at(L"url").substr(8), {}});
  }
  for (auto const &[id, fields] : result.folders) {
    if (!fields.contains(L"path") || fields.size() != 1 + fields.count(L"name")) return false;
    fs::path path(fields.at(L"path"));
    auto root = path.root_name().native();
    if (!path.is_absolute() || root.size() != 2 || root[1] != L':' ||
        GetDriveTypeW(path.root_path().c_str()) == DRIVE_REMOTE) return false;
  }
  return true;
}

fs::path music_folder() {
  PWSTR path{};
  HRESULT result = SHGetKnownFolderPath(FOLDERID_Music, KF_FLAG_DONT_VERIFY, nullptr, &path);
  std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> cleanup(path, CoTaskMemFree);
  return SUCCEEDED(result) && path ? fs::path(path) : fs::path{};
}

bool scan(fs::path directory, std::wstring const &folder, std::vector<Item> &tracks) {
  // Only ordinary absolute local paths. Do not follow mapped drives, UNC,
  // directory junctions, symbolic links or offline cloud placeholders.
  auto root = directory.root_name().native();
  if (!directory.is_absolute() || root.size() != 2 || root[1] != L':') return false;
  directory = directory.lexically_normal().make_preferred();
  auto drive = GetDriveTypeW(directory.root_path().c_str());
  if (drive == DRIVE_REMOTE) return false;
  if (drive != DRIVE_FIXED && drive != DRIVE_REMOVABLE) return true;
  auto path = fs::path(L"\\\\?\\" + directory.root_path().native());
  for (auto const &part : directory.relative_path()) {
    path /= part;
    auto flags = GetFileAttributesW(path.c_str());
    if (flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_REPARSE_POINT)) return true;
  }
  std::error_code ec;
  std::size_t begin = tracks.size();
  for (fs::directory_iterator it(path, ec), end; !ec && it != end; it.increment(ec)) {
    auto const &file = it->path();
    auto extension = lower(file.extension().native());
    if (extension != L".mp3" && extension != L".wav") continue;
    auto flags = GetFileAttributesW(file.c_str());
    if (flags == INVALID_FILE_ATTRIBUTES ||
        (flags & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_OFFLINE))) continue;
    // Keep the extended path prefix internal to enumeration. The player accepts drive paths.
    tracks.push_back({file.filename().native(), file.native().substr(4), folder});
    if (tracks.size() > 10000) return false;
  }
  std::sort(tracks.begin() + begin, tracks.end(), [](Item const &a, Item const &b) {
    int order = CompareStringOrdinal(a.title.c_str(), -1, b.title.c_str(), -1, TRUE);
    return order == CSTR_EQUAL ? a.title < b.title : order == CSTR_LESS_THAN;
  });
  return true;
}

bool same_file(HANDLE original, fs::path const &ini) noexcept {
  File current;
  current.handle = CreateFileW(ini.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                               OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  BY_HANDLE_FILE_INFORMATION a{}, b{};
  return GetFileInformationByHandle(original, &a) && GetFileInformationByHandle(current.handle, &b) &&
         a.dwVolumeSerialNumber == b.dwVolumeSerialNumber && a.nFileIndexHigh == b.nFileIndexHigh &&
         a.nFileIndexLow == b.nFileIndexLow && b.nNumberOfLinks == 1;
}

bool publish(fs::path const &ini, File &original, std::wstring const &text) {
  if (text.empty() || text.size() > max_bytes) return false;
  int count = static_cast<int>(text.size());
  int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), count, nullptr, 0, nullptr, nullptr);
  if (n <= 0 || n > static_cast<int>(max_bytes)) return false;
  std::string bytes(static_cast<size_t>(n), '\0');
  if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), count, bytes.data(), n, nullptr, nullptr) != n)
    return false;
  auto temp = ini.native() + L"." + std::to_wstring(GetCurrentProcessId()) +
              L"." + std::to_wstring(GetCurrentThreadId()) + L"." + std::to_wstring(GetTickCount64()) + L".tmp";
  File out;
  out.handle = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (out.handle == INVALID_HANDLE_VALUE) return false;
  DWORD written{};
  bool flushed = WriteFile(out.handle, bytes.data(), static_cast<DWORD>(n), &written, nullptr) &&
                 written == bytes.size() && FlushFileBuffers(out.handle);
  out.close();
  bool existed = original.handle != INVALID_HANDLE_VALUE;
  bool unchanged = !existed || same_file(original.handle, ini);
  // Windows requires the destination handle to be closed for MoveFileEx.
  original.close();
  if (flushed && unchanged &&
      MoveFileExW(temp.c_str(), ini.c_str(), MOVEFILE_WRITE_THROUGH | (existed ? MOVEFILE_REPLACE_EXISTING : 0)))
    return true;
  DeleteFileW(temp.c_str());
  return false;
}
} // namespace

bool refresh_catalog(std::filesystem::path const &ini, Catalog &catalog) noexcept try {
  std::wstring text;
  Parsed parsed;
  {
    File file;
    if (!read_utf8(ini, text, file, false) || !parse(text, parsed, false)) return false;
  }
  auto &next = parsed.catalog;
  // Keep configured names and order. Presets live only in the in-memory list.
  if (parsed.include_default_stations) {
    for (auto const &station : default_stations) {
      if (std::ranges::find(next.stations, station.url, &Item::source) == next.stations.end())
        next.stations.push_back({station.title, station.url, {}});
    }
  }
  if (parsed.folders.empty()) {
    auto dir = music_folder();
    if (!dir.empty() && !scan(dir, {}, next.tracks)) next.tracks.clear();
  }
  for (auto &[id, fields] : parsed.folders) {
    if (!scan(fields.at(L"path"), fields[L"name"], next.tracks)) return false;
  }
  if (catalog != next) catalog = std::move(next);
  return true;
} catch (...) {
  return false;
}

bool save_preferences(std::filesystem::path const &ini, std::optional<unsigned> volume,
                      std::optional<Source> source, std::optional<LocalMode> mode,
                      std::optional<bool> resume, std::optional<bool> on_foot) noexcept try {
  if (!volume && !source && !mode && !resume && !on_foot) return true;
  if (mode && static_cast<size_t>(*mode) >= std::size(modes)) return false;
  if ((volume && *volume > 100) || (source && *source != Source::galnet &&
      *source != Source::network && *source != Source::local)) return false;
  File original;
  std::wstring text;
  Parsed parsed;
  if (!read_utf8(ini, text, original, true) || !parse(text, parsed, true)) return false;

  const auto first_lf = text.find(L'\n');
  std::wstring newline = first_lf == text.npos || (first_lf && text[first_lf - 1] == L'\r') ? L"\r\n" : L"\n";
  std::wstring additions;
  struct Edit { size_t offset, count; std::wstring value; };
  std::vector<Edit> edits;
  auto set = [&](std::wstring_view current, std::wstring const &key, std::wstring const &value) {
    if (current.empty()) additions += newline + key + L" = " + value;
    else edits.push_back({static_cast<size_t>(current.data() - text.data()), current.size(), value});
  };
  if (source && (parsed.source.empty() || parsed.catalog.default_source != *source))
    set(parsed.source, L"default_source", *source == Source::local ? L"local" :
                                         *source == Source::galnet ? L"galnet" : L"network");
  if (volume && (parsed.volume.empty() || parsed.catalog.volume != *volume))
    set(parsed.volume, L"volume", std::to_wstring(*volume));
  if (mode && (parsed.mode.empty() || parsed.catalog.local_mode != *mode))
    set(parsed.mode, L"local_mode", std::wstring(modes[static_cast<size_t>(*mode)]));
  if (resume && (parsed.resume.empty() || parsed.catalog.resume_local != *resume))
    set(parsed.resume, L"resume_local", *resume ? L"1" : L"0");
  if (on_foot && (parsed.on_foot.empty() || parsed.catalog.play_on_foot != *on_foot))
    set(parsed.on_foot, L"play_on_foot", *on_foot ? L"1" : L"0");
  if (edits.empty() && additions.empty()) return true;
  // Apply replacements from back to front. Missing keys go after the header,
  // so they cannot change offsets of the original values.
  std::sort(edits.begin(), edits.end(), [](auto const &a, auto const &b) { return a.offset > b.offset; });
  for (auto const &e : edits) text.replace(e.offset, e.count, e.value);
  if (parsed.header_end != text.npos) {
    text.insert(parsed.header_end, additions);
  } else {
    bool trailing = text.empty() || text == L"\ufeff" || text.ends_with(L'\n');
    if (!trailing) text += newline;
    text += L"[Radio]" + additions;
    if (trailing) text += newline;
  }
  return publish(ini, original, text);
} catch (...) {
  return false;
}

double title_chunk(std::wstring_view title, std::size_t index) noexcept {
  static_assert(sizeof(wchar_t) == 2);
  if (title.empty() || index > (title.size() - 1) / 3) return 0;
  auto part = title.substr(index * 3, 3);
  std::uint64_t value{};
  for (size_t n = 0; n < part.size(); ++n)
    value |= static_cast<std::uint64_t>(part[n]) << (16 * n);
  return static_cast<double>(value);
}
} // namespace edui_plus::radio
