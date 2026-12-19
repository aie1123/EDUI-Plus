#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace edui_plus::radio {

enum class Source { network, local, galnet };
// The numeric order also drives the native panel's mode selector.
enum class LocalMode { sequential, shuffle, repeat_all, repeat_one };

struct Item {
  std::wstring title;
  std::wstring source;  // Local path or HTTPS URL. Never send this field to the UI.
  std::wstring folder;  // Optional playlist name, empty for live stations.
  bool operator==(Item const &) const = default;
};

struct Catalog {
  Source default_source{Source::network};
  unsigned volume{35};
  LocalMode local_mode{LocalMode::sequential};
  bool resume_local{true};
  bool play_on_foot{};
  std::vector<Item> stations, tracks;
  bool operator==(Catalog const &) const = default;
};

// Worker thread only. A missing file uses defaults. A malformed file leaves
// the previous snapshot untouched. This never starts playback or contacts a station.
bool refresh_catalog(std::filesystem::path const &ini, Catalog &catalog) noexcept;

// Worker thread only. Merge requested values into the current UTF-8 INI.
// Leave unrelated settings and user comments intact. False means no save.
bool save_preferences(std::filesystem::path const &ini, std::optional<unsigned> volume,
                      std::optional<Source> source, std::optional<LocalMode> mode = {},
                      std::optional<bool> resume = {}, std::optional<bool> on_foot = {}) noexcept;

// Zero-based chunk index, 3 UTF-16 units per double, first unit in the low bits.
// Zero terminates the string. Append all units before rendering, as a surrogate
// pair can cross a chunk boundary. Use Number arithmetic rather than AS3 bit shifts.
double title_chunk(std::wstring_view title, std::size_t index) noexcept;

} // namespace edui_plus::radio
