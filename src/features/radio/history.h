#pragma once

#include "catalog.h"

namespace edui_plus::radio {

struct HistoryEntry {
  Source source;
  std::string key;
  unsigned seconds;
  bool operator==(HistoryEntry const &) const = default;
};
using History = std::vector<HistoryEntry>;

// Lowercase SHA-256 of the exact UTF-16LE source, empty on failure.
std::string media_key(Item const &item);

// Worker only. Pass the configuration path. Only the adjacent .radio-history.ini
// is read or replaced. Supply newest first, keeping the first progress per key.
History read_history(std::filesystem::path const &ini) noexcept;
bool write_history(std::filesystem::path const &ini, History const &items) noexcept;

} // namespace edui_plus::radio
