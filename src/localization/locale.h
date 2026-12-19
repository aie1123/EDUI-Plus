#pragma once

#include "runtime/log_callback.h"

#include <filesystem>
#include <string_view>

namespace edui_plus::localization {

struct Selection {
  std::string_view code;
  std::string_view source;
};

// Only evidence from this launch can select an automatic language.
Selection resolve(std::wstring_view setting, std::filesystem::path const &game_dir,
                  std::filesystem::path const &journals, std::filesystem::file_time_type started,
                  std::wstring_view launcher_language);

// Configure before enabling the resource lookup. Resolve once, on the first
// relevant panel request, as the game creates the Journal after D3D startup.
void configure(std::wstring_view setting, runtime::log_callback log);
std::string_view current() noexcept;

} // namespace edui_plus::localization
