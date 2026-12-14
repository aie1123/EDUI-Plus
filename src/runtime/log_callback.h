#pragma once

#include <string_view>

namespace edui_plus::runtime {

using log_callback = void (*)(std::wstring_view) noexcept;

} // namespace edui_plus::runtime
