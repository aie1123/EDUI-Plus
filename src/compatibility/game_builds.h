#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace edui_plus::compatibility {

struct game_build_profile {
  std::string_view version;
  std::uint64_t executable_size;
  std::string_view executable_sha256;
  std::uintptr_t resource_lookup_rva;
  std::uintptr_t communication_dispatch_rva;
  unsigned get_generic_param_method;
};

inline constexpr std::array<game_build_profile, 3> supported_game_builds{{
    {"Odyssey 4.5.0.0 (r337337/r0)", 104330752,
     "acfbf3b2e497bb93390756dbb8c8e763982a22b14e790574a0f249bb1cbb18fd",
     0x6F71E0, 0x45BF460, 27},
    {"Odyssey 4.5.0.1 (r337574/r0)", 104332800,
     "ab682e9ac14c595729e260b7ee952b396672b0865a4a841f6782c51ed26d229e",
     0x6F7280, 0x45BF740, 27},
    {"Odyssey 4.5.0.2 (r337764/r0)", 104334336,
     "b1e9c86ca6c3d7ea693cc86972562cedd6251702b19d1e1565b37108378ae8ae",
     0x6F7240, 0x45BFB00, 27},
}};

inline game_build_profile const *find_game_build(std::uint64_t size, std::string_view sha256) noexcept {
  for (auto const &build : supported_game_builds) {
    if (build.executable_size == size && build.executable_sha256 == sha256) return &build;
  }
  return nullptr;
}

} // namespace edui_plus::compatibility
