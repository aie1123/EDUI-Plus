#include "history.h"
#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <charconv>
#include <fstream>

namespace edui_plus::radio {
namespace {
namespace fs = std::filesystem;
constexpr unsigned limit = 20;
constexpr std::string_view header = "[Radio.History.v1]\ncount=";
constexpr char hex[] = "0123456789abcdef";

fs::path history_path(fs::path ini) {
  ini.replace_extension(L".radio-history.ini");
  return ini;
}

bool valid_key(std::string_view key) {
  return key.size() == 64 && key.find_first_not_of(hex) == key.npos;
}

bool seen(History const &items, std::string_view key) {
  return std::any_of(items.begin(), items.end(), [&](auto const &item) { return item.key == key; });
}

bool consume(std::string_view &text, std::string_view prefix) {
  if (!text.starts_with(prefix)) return false;
  text.remove_prefix(prefix.size());
  return true;
}

bool number_line(std::string_view &text, unsigned &value) {
  const auto end = text.data() + text.size();
  auto result = std::from_chars(text.data(), end, value);
  if (result.ec != std::errc{} || result.ptr == end || *result.ptr != '\n') return false;
  text.remove_prefix(result.ptr + 1 - text.data());
  return true;
}

bool replace_file(fs::path const &target, std::string const &contents) {
  // Never truncate an existing file. Stage on the same volume before renaming.
  auto temp = target;
  temp += L".tmp." + std::to_wstring(GetCurrentProcessId()) + L"." +
          std::to_wstring(GetCurrentThreadId()) + L"." + std::to_wstring(GetTickCount64());
  auto handle = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) return false;
  DWORD written{};
  const bool ready = WriteFile(handle, contents.data(), static_cast<DWORD>(contents.size()), &written, nullptr) &&
                     written == contents.size() && FlushFileBuffers(handle);
  if (CloseHandle(handle) && ready &&
      MoveFileExW(temp.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
  DeleteFileW(temp.c_str());
  return false;
}
} // namespace

std::string media_key(Item const &item) {
  static_assert(sizeof(wchar_t) == 2);
  if (item.source.empty() || item.source.size() > MAXDWORD / sizeof(wchar_t)) return {};
  const auto size = static_cast<ULONG>(item.source.size() * sizeof(wchar_t));
  UCHAR hash[32]{};
  auto data = reinterpret_cast<PUCHAR>(const_cast<wchar_t *>(item.source.data()));
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, data, size, hash, sizeof(hash)) < 0) return {};
  std::string result;
  result.reserve(64);
  for (auto byte : hash) {
    result += hex[byte >> 4];
    result += hex[byte & 15];
  }
  return result;
}

History read_history(fs::path const &ini) noexcept try {
  if (!ini.has_filename()) return {};
  std::ifstream file(history_path(ini), std::ios::binary | std::ios::ate);
  const std::streamoff size = file.tellg();
  if (size <= 0 || size > 4096) return {};
  std::string bytes(static_cast<size_t>(size), '\0');
  if (!file.seekg(0).read(bytes.data(), size)) return {};
  std::string_view text(bytes);
  unsigned count{};
  if (!consume(text, header) || !number_line(text, count) || count > limit) return {};
  History result;
  for (unsigned i = 1; i <= count; ++i) {
    if (!consume(text, std::to_string(i) + "=")) return {};
    Source source;
    if (consume(text, "network,")) source = Source::network;
    else if (consume(text, "local,")) source = Source::local;
    else return {};
    auto key = text.substr(0, 64);
    if (!valid_key(key)) return {};
    text.remove_prefix(key.size());
    unsigned seconds{};
    if (!consume(text, ",") || !number_line(text, seconds)) return {};
    if (!seen(result, key)) result.push_back({source, std::string(key), seconds});
  }
  if (!text.empty()) return {};
  return result;
} catch (...) {
  return {};
}

bool write_history(fs::path const &ini, History const &items) noexcept try {
  if (!ini.has_filename()) return false;
  History unique;
  for (auto const &item : items) {
    if ((item.source != Source::network && item.source != Source::local) || !valid_key(item.key)) return false;
    if (!seen(unique, item.key)) unique.push_back(item);
    if (unique.size() == limit) break;
  }
  std::string text = std::string(header) + std::to_string(unique.size()) + "\n";
  unsigned index{};
  for (auto const &item : unique) {
    text += std::to_string(++index) + (item.source == Source::network ? "=network," : "=local,");
    text += item.key + "," + std::to_string(item.seconds) + "\n";
  }
  return replace_file(history_path(ini), text);
} catch (...) {
  return false;
}

} // namespace edui_plus::radio
