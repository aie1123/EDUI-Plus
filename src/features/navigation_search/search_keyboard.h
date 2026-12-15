#pragma once

#include "runtime/log_callback.h"

#include <windows.h>

namespace edui_plus::search_keyboard {

bool initialize(HMODULE image, HMODULE plugin, std::uintptr_t dispatch_rva, unsigned generic_param_method,
                runtime::log_callback log) noexcept;

} // namespace edui_plus::search_keyboard
