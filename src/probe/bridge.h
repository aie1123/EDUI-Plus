#pragma once

// Optional connection from an existing, reviewed Scaleform entry point.
// Only bounded, copied metadata crosses this interface. No borrowed game pointers.
#include <windows.h>
#include <bcrypt.h>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace edui_plus::probe {
enum class state { ready, unsupported };
enum class stage : std::uint32_t { observed, replaced };
namespace detail {
enum class role : std::uint32_t { standalone, subscriber };
enum class kind : std::uint32_t { session, status, locale, event, panel };
enum class format : std::uint32_t { unknown, cfx, gfx };
struct record {
  kind type{};
  char name[96]{};
  stage phase{};
  format encoding{};
  std::uint32_t size{};
  BYTE digest[32]{};
  std::uint32_t hashed{};
};

struct observer {
  bool (WINAPI *needs_digest)(record const *) noexcept;
  void (WINAPI *publish)(record const *) noexcept;
};
using subscribe_fn = observer const *(WINAPI *)(std::uint32_t, std::uint32_t, role) noexcept;
inline constexpr std::uint32_t protocol = 1;
inline std::atomic<observer const *> sink{};

inline bool panel_key(std::string_view key) noexcept {
  if (key.size() <= 4 || key.size() >= sizeof(record::name) ||
      _strnicmp(key.data() + key.size() - 4, ":gfx", 4)) return false;
  for (char c : key.substr(0, key.size() - 4)) {
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
  }
  return true;
}

inline bool permitted(kind type, std::string_view name) noexcept {
  switch (type) {
    case kind::session: return name == "standalone" || name == "subscriber";
    case kind::status: return name == "ready" || name == "unsupported";
    case kind::locale:
      return name == "en-GB" || name == "fr-FR" || name == "de-DE" || name == "es-ES" ||
             name == "pt-BR" || name == "ru-RU" || name == "zh-CN";
    case kind::event:
      return name == "ExternalOnPanel" || name == "InternalOnPanel" || name == "SelectFilters" ||
             name == "ResetFilters" || name == "ShowGalaxyMap" || name == "ShowSystemMap" ||
             name == "ShowPlanetaryMap" || name == "LocationSelected";
    case kind::panel: return panel_key(name);
  }
  return false;
}

inline void notify(kind type, std::string_view name) noexcept {
  auto *out = sink.load(std::memory_order_acquire);
  if (!out || !permitted(type, name)) return;
  record row{type};
  std::memcpy(row.name, name.data(), name.size());
  out->publish(&row);
}
} // namespace detail

// Called once by the normal edloader initialization path, never in DllMain.
// Look up only an already loaded DLL. Missing Probe means zero player dependencies.
inline bool connect() noexcept {
  using namespace detail;
  HMODULE module = GetModuleHandleW(L"EDUI-Probe.dll");
  if (!module) return false;
  auto address = GetProcAddress(module, "EDUIProbeSubscribeV1");
  if (!address) return false;
  subscribe_fn subscribe{};
  static_assert(sizeof(subscribe) == sizeof(address));
  std::memcpy(&subscribe, &address, sizeof(subscribe));
#ifdef EDUI_PROBE_ONLY
  constexpr auto mode = role::standalone;
#else
  constexpr auto mode = role::subscriber;
#endif
  auto *out = subscribe(protocol, sizeof(record), mode);
  if (!out || !out->publish || !out->needs_digest) return false;
  sink.store(out, std::memory_order_release);
  return true;
}

inline bool active() noexcept { return detail::sink.load(std::memory_order_acquire) != nullptr; }
inline void status(state value) noexcept {
  detail::notify(detail::kind::status, value == state::ready ? "ready" : "unsupported");
}
inline void locale(std::string_view language) noexcept {
  detail::notify(detail::kind::locale, language);
}
inline void event(char const *name) noexcept {
  if (active() && name) detail::notify(detail::kind::event, {name, strnlen_s(name, 32)});
}

// The caller validates readability before passing the buffer. A name-only
// observation is useful before resource data becomes available.
inline void panel(std::string_view key, void const *bytes, std::size_t size, stage phase) noexcept {
  using namespace detail;
  auto *out = sink.load(std::memory_order_acquire);
  if (!out || !panel_key(key)) return;
  record row{kind::panel};
  std::memcpy(row.name, key.data(), key.size());
  row.phase = phase;
  if (bytes && size >= 8 && size <= 8 * 1024 * 1024) {
    if (!std::memcmp(bytes, "CFX", 3)) row.encoding = format::cfx;
    if (!std::memcmp(bytes, "GFX", 3)) row.encoding = format::gfx;
    if (row.encoding != format::unknown) {
      row.size = static_cast<std::uint32_t>(size);
      if (out->needs_digest(&row)) {
        row.hashed = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                                static_cast<PUCHAR>(const_cast<void *>(bytes)),
                                row.size, row.digest, sizeof(row.digest)) >= 0;
      }
    }
  }
  out->publish(&row);
}
} // namespace edui_plus::probe
