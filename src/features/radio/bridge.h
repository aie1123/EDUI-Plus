#pragma once
#include "runtime/log_callback.h"

namespace edui_plus::radio::bridge {

// The immutable path is borrowed from runtime state until shutdown. Configure
// before publishing the hook. No worker starts until the panel sends Refresh.
void configure(std::wstring_view ini_path, runtime::log_callback log) noexcept;

// A false return leaves the game's GetGenericParam and its result untouched.
bool request(std::string_view op, double &result) noexcept;

// Cancel playback without starting a player or joining a worker on the UI thread.
void stop_for_exit() noexcept;

// Rollback and isolated fixtures only. Never join the workers in DllMain.
void shutdown() noexcept;
} // namespace edui_plus::radio::bridge
