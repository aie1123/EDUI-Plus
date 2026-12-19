#pragma once

#include <cstddef>
#include <string_view>

namespace edui_plus::market_search {
// Called on opening the search field. A missing or partial snapshot clears old aliases.
std::size_t refresh(wchar_t const *snapshot = nullptr) noexcept;
bool matches(std::string_view label_and_query) noexcept;
}
