#pragma once

#include "runtime/log_callback.h"

#include <windows.h>

namespace edui_plus::search_keyboard {

bool initialize(HMODULE image, HMODULE plugin, runtime::log_callback log) noexcept;

} // namespace edui_plus::search_keyboard
