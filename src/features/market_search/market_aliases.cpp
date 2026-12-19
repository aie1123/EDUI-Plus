#include "market_aliases.h"

#include <windows.h>
#include <shlobj.h>
#include <yyjson.h>

#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace edui_plus::market_search {
namespace {
using Aliases = std::unordered_map<std::string, std::string>;
Aliases aliases;
std::mutex aliases_mutex;

// Journal symbols omit spaces and punctuation, e.g. "$powergenerators_name;".
std::string normalize(std::string_view text) {
  std::string result;
  for (char ch : text) {
    if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) result += ch;
  }
  return result;
}

std::string symbol(std::string_view key) {
  if (key.size() < 8 || key.size() > 180 || key.front() != '$' ||
      _strnicmp(key.data() + key.size() - 6, "_name;", 6)) return {};
  auto value = normalize(key.substr(1, key.size() - 7));
  // Some English names differ from their Journal symbols. Keep both searchable.
  static constexpr std::pair<std::string_view, std::string_view> synonyms[] = {
    {"OPAL", "VOIDOPAL"}, {"LOWTEMPERATUREDIAMOND", "LOWTEMPDIAMONDS"},
    {"HAZARDOUSENVIRONMENTSUITS", "HESUITS"}, {"AGRICULTURALMEDICINES", "AGRIMEDICINES"},
    {"HELIOSTATICFURNACES", "MICROBIALFURNACES"}, {"MARINESUPPLIES", "MARINEEQUIPMENT"},
    {"TERRAINENRICHMENTSYSTEMS", "LANDENRICHMENTSYSTEMS"},
    {"ATMOSPHERICEXTRACTORS", "ATMOSPHERICPROCESSORS"}, {"POWERGRIDASSEMBLY", "ENERGYGRIDASSEMBLY"},
    {"POWERTRANSFERCONDUITS", "POWERTRANSFERBUS"}, {"COOLINGHOSES", "MICROWEAVECOOLINGHOSES"},
    {"DIAGNOSTICSENSOR", "HARDWAREDIAGNOSTICSENSOR"}, {"UNKNOWNARTIFACT", "THARGOIDSENSOR"},
    {"UNKNOWNARTIFACT2", "THARGOIDPROBE"}, {"ANCIENTRELIC", "GUARDIANRELIC"},
    {"SKIMERCOMPONENTS", "SKIMMERCOMPONENTS"}, {"UNOCUPPIEDESCAPEPOD", "UNOCCUPIEDESCAPEPOD"},
  };
  for (auto [token, alias] : synonyms) {
    if (value == token) {
      value += '|';
      value += alias;
      break;
    }
  }
  return value;
}

std::filesystem::path market_path() {
  PWSTR saved{};
  if (FAILED(SHGetKnownFolderPath(FOLDERID_SavedGames, KF_FLAG_DONT_VERIFY, nullptr, &saved))) return {};
  std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> release(saved, CoTaskMemFree);
  return std::filesystem::path(saved) / L"Frontier Developments" / L"Elite Dangerous" / L"Market.json";
}

Aliases read_snapshot(std::filesystem::path const &path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  const std::streamoff bytes = file.tellg();
  if (bytes <= 0 || bytes > 2 * 1024 * 1024) return {};
  std::string json(static_cast<std::size_t>(bytes), '\0');
  if (!file.seekg(0).read(json.data(), bytes)) return {};
  if (json.starts_with("\xef\xbb\xbf")) json.erase(0, 3);
  std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)> doc(
      yyjson_read(json.data(), json.size(), 0), yyjson_doc_free);
  if (!doc) return {};
  auto *items = yyjson_obj_get(yyjson_doc_get_root(doc.get()), "Items");
  if (!yyjson_is_arr(items) || yyjson_arr_size(items) > 4096) return {};
  auto field = [](yyjson_val *item, const char *name) -> std::string_view {
    auto *value = yyjson_obj_get(item, name);
    if (!yyjson_is_str(value)) return {};
    return {yyjson_get_str(value), yyjson_get_len(value)};
  };
  Aliases result;
  auto it = yyjson_arr_iter_with(items);
  while (auto *item = yyjson_arr_iter_next(&it)) {
    auto key = symbol(field(item, "Name"));
    auto localized = field(item, "Name_Localised");
    if (localized.empty() || localized.size() > 512 || key.empty()) continue;
    auto [existing, added] = result.emplace(localized, key);
    // Ambiguous localized names cannot identify a particular row.
    if (!added && existing->second != key) existing->second.clear();
  }
  std::erase_if(result, [](auto const &entry) { return entry.second.empty(); });
  return result;
}
} // namespace

std::size_t refresh(wchar_t const *snapshot) noexcept {
  Aliases next;
  try {
    next = read_snapshot(snapshot ? std::filesystem::path(snapshot) : market_path());
  } catch (...) {
    // The game may still be writing the file. Raw tokens remain usable.
  }
  std::lock_guard guard(aliases_mutex);
  aliases.swap(next);
  return aliases.size();
}

Match lookup(std::string_view request) noexcept {
  const auto split = request.find('|');
  if (split == 0 || split > 512 || request.size() - split - 1 > 80) return Match::none;
  try {
    auto printable = [](std::string_view value) {
      for (unsigned char c : value) if (c < 32 || c > 126) return false;
      return true;
    };
    auto text = request.substr(split + 1);
    if (text.empty() || !printable(text)) return Match::none;
    auto query = normalize(text);
    auto label = request.substr(0, split);
    auto contains = [&](std::string_view key) {
      return !query.empty() && key.find(query) != std::string::npos ? Match::alias : Match::none;
    };
    if (label.front() == '$') return contains(symbol(label));
    std::lock_guard guard(aliases_mutex);
    auto found = aliases.find(std::string(label));
    if (found != aliases.end()) return contains(found->second);
    return printable(label) ? Match::literal : Match::none;
  } catch (...) {
    return Match::none;
  }
}
} // namespace edui_plus::market_search
