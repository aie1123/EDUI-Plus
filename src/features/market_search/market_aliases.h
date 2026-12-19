#pragma once

#include <cstddef>
#include <string_view>

namespace edui_plus::market_search {
// Called on opening the search field. A missing or partial snapshot clears old aliases.
std::size_t refresh(wchar_t const *snapshot = nullptr) noexcept;
// Only raw rows without an English symbol need the panel's literal fallback.
enum class Match { none = 0, alias = 1, literal = 2 };
Match lookup(std::string_view label_and_query) noexcept;
inline bool matches(std::string_view request) noexcept { return lookup(request) == Match::alias; }
}
