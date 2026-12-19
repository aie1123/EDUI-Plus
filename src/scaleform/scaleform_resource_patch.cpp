#include "scaleform_resource_patch.h"
#include "features/navigation_search/search_keyboard.h"
#include "compatibility/ui_compatibility.h"
#include "probe/bridge.h"

#include <windows.h>
#include <MinHook.h>
#ifndef EDUI_PROBE_ONLY
#include "localization/locale.h"
#include <libdeflate.h>
#include <memory>
#include <vector>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>

namespace edui_plus::scaleform_resource_patch {
namespace {

struct cobra_string {
  std::uint64_t length;
  std::uint64_t capacity;
  std::uint32_t ref_count;
  char characters[1];
};

struct resource_entry {
  std::uint64_t reserved;
  std::uint64_t data_ptr;
};

using find_resource_fn = resource_entry *(__fastcall *)(void *, cobra_string **, std::uint32_t);
find_resource_fn original_find{};
runtime::log_callback log_line{};

// The read-only lookup entry can be mapped. Movie data must be private,
// and patching still requires a writable header AND a writable buffer.
enum class access_kind { entry, inspect, replace };

bool accessible(void const *address, size_t size, access_kind access) noexcept {
  MEMORY_BASIC_INFORMATION info{};
  if (!address || VirtualQuery(address, &info, sizeof(info)) != sizeof(info) ||
      info.State != MEM_COMMIT || (info.Protect & PAGE_GUARD)) return false;
  if (access != access_kind::entry && info.Type != MEM_PRIVATE) return false;
  const auto protection = info.Protect & 0xff;
  if (access == access_kind::replace && protection != PAGE_READWRITE) return false;
  if (!(protection & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY))) return false;
  const auto offset = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(info.BaseAddress);
  return offset <= info.RegionSize && size <= info.RegionSize - offset;
}

void observe_panel(std::string_view key, resource_entry const *entry) noexcept {
  auto raw = accessible(entry, sizeof(*entry), access_kind::entry) ? entry->data_ptr : 0;
  auto *header = reinterpret_cast<std::uint8_t const *>(raw);
  if (raw && !(raw & 7)) {
    for (size_t offset = 0; offset <= 48; offset += 8) {
      if (!accessible(header, offset + 12, access_kind::inspect)) break;
      DWORD size{};
      std::memcpy(&size, header + offset + 8, sizeof(size));
      if (size < 8 || size > 8 * 1024 * 1024) continue;
      void const *movie{};
      std::memcpy(&movie, header + offset, sizeof(movie));
      if (accessible(movie, size, access_kind::inspect) &&
          (!std::memcmp(movie, "CFX", 3) || !std::memcmp(movie, "GFX", 3))) {
        probe::panel(key, movie, size, probe::stage::observed);
        return;
      }
    }
  }
  probe::panel(key, nullptr, 0, probe::stage::observed);
}

#ifndef EDUI_PROBE_ONLY
using compatibility::digest_matches;
constexpr std::size_t stock_size = 630274;
constexpr char stock_sha256[] = "aa06a5415d343fad25e876f7b341f20b5f5c90d357fb41ae4006b899d9196c3e";
std::vector<std::uint8_t> cfx_bytes;
SRWLOCK resource_lock = SRWLOCK_INIT;
std::atomic_flag logged_success{}, logged_lookup{}, logged_gfx{};
std::atomic_uint logged_skips{};

struct Segment {
  bool literal;
  std::uint32_t offset;
  std::uint32_t length;
};
#include "panel_delta.h"
static_assert(original_length > 8 && target_length > 8 && target_length < 8 * 1024 * 1024);

using Bytes = std::vector<std::uint8_t>;

struct PanelRecipe {
  std::size_t stock_size;
  char const *stock_sha;
  std::size_t original_length;
  std::size_t target_length;
  char const *target_sha;
  std::span<const Segment> segments;
  std::span<const std::uint8_t> literals;
};

constexpr PanelRecipe cockpit_recipe{
    stock_size, stock_sha256, original_length, target_length, target_sha256, segments, literals};

#if __has_include("market_delta.h")
#define EDUI_PLUS_MARKET_RESOURCE
namespace market_delta {
#include "market_delta.h"
}
static_assert(market_delta::original_length > 8 && market_delta::target_length > 8 &&
              market_delta::target_length < 8 * 1024 * 1024);
constexpr PanelRecipe market_recipe{
    369877, "c372fbb12cf9cc63e9721af65366cceced1adfd9d91cdab1bd2abced05e4c088",
    market_delta::original_length, market_delta::target_length, market_delta::target_sha256,
    market_delta::segments, market_delta::literals};
Bytes market_bytes;
std::atomic_flag logged_market_lookup{}, logged_market_success{};
std::atomic_uint logged_market_skips{};
#endif
namespace radio_delta {
#include "locales/en-GB/radio/radio_delta.h"
}
static_assert(radio_delta::original_length > 8 && radio_delta::target_length > 8 &&
              radio_delta::target_length < 8 * 1024 * 1024);
constexpr PanelRecipe radio_recipe{
    581675, "9f5742ce1c4e8ed517ae03429736d483464f294d0dca3dada165953efe4f299c",
    radio_delta::original_length, radio_delta::target_length, radio_delta::target_sha256,
    radio_delta::segments, radio_delta::literals};
Bytes radio_bytes;
std::atomic_flag logged_radio_lookup{}, logged_radio_success{};
std::atomic_uint logged_radio_skips{};
#include "panel_locales.h"

bool unpack(std::span<const std::uint8_t> movie, Bytes &raw) {
  if (movie.size() <= 8 || raw.size() <= 8 || std::memcmp(movie.data(), "CFX", 3)) return false;
  std::unique_ptr<libdeflate_decompressor, decltype(&libdeflate_free_decompressor)>
      codec(libdeflate_alloc_decompressor(), libdeflate_free_decompressor);
  if (!codec) return false;
  std::memcpy(raw.data(), movie.data(), 8);
  size_t consumed = 0;
  return libdeflate_zlib_decompress_ex(codec.get(), movie.data()+8, movie.size()-8,
              raw.data()+8, raw.size()-8, &consumed, nullptr) == LIBDEFLATE_SUCCESS &&
         consumed == movie.size()-8;
}

bool apply_delta(std::span<const std::uint8_t> original, std::span<const Segment> recipe,
                 std::span<const std::uint8_t> changes, Bytes &output,
                 char const *expected_sha = target_sha256) noexcept {
  size_t cursor = 0;
  for (const auto &part : recipe) {
    auto source = part.literal ? changes : original;
    if (part.offset > source.size() || part.length > source.size()-part.offset ||
        part.length > output.size()-cursor) return false;
    std::memcpy(output.data()+cursor, source.data()+part.offset, part.length);
    cursor += part.length;
  }
  return cursor == output.size() &&
         digest_matches(output.data(), static_cast<ULONG>(output.size()), expected_sha);
}

// Called once under resource_lock after authenticating the original panel.
// All work stays in temporary buffers until both the recipe and repack pass.
bool reconstruct_panel(std::span<const std::uint8_t> stock, PanelRecipe const &recipe = cockpit_recipe,
                       Bytes &cache = cfx_bytes, bool *over_capacity = nullptr) noexcept {
  try {
    Bytes original(recipe.original_length), modified(recipe.target_length);
    if (!unpack(stock, original) ||
        !apply_delta(original, recipe.segments, recipe.literals, modified, recipe.target_sha)) return false;
    std::unique_ptr<libdeflate_compressor, decltype(&libdeflate_free_compressor)>
        codec(libdeflate_alloc_compressor(12), libdeflate_free_compressor);
    if (!codec) return false;
    Bytes packed(recipe.stock_size);
    std::memcpy(packed.data(), modified.data(), 8);
    const size_t size = libdeflate_zlib_compress(codec.get(), modified.data()+8, modified.size()-8,
                                                packed.data()+8, packed.size()-8);
    if (!size) {
      if (over_capacity) *over_capacity = true;
      return false;
    }
    packed.resize(size+8);
    original.resize(recipe.target_length);
    if (!unpack(packed, original) || original != modified) return false;
    cache.swap(packed);
    return true;
  } catch (...) {
    return false;
  }
}

bool writable(void const *address, size_t size) noexcept {
  return accessible(address, size, access_kind::replace);
}

enum class result { not_ready, bad_header, no_matching_length, unwritable,
                    content_mismatch, reconstruction_failed, insufficient_capacity, current, changed };

void log_skip(result status, std::atomic_uint &reported, wchar_t const *panel) noexcept {
  constexpr wchar_t const *reasons[] = {
    L"entry not ready", L"invalid or unwritable header", L"no matching buffer length",
    L"buffer not writable", L"buffer content mismatch", L"local panel reconstruction failed",
    L"reconstructed panel exceeds original capacity"
  };
  const auto index = static_cast<unsigned>(status);
  if (!log_line || index >= std::size(reasons)) return;
  const unsigned bit = 1u << index;
  if (reported.fetch_or(bit) & bit) return;
  wchar_t line[200]{};
  swprintf_s(line, L"resource: %ls skipped (%ls), will retry on lookup", panel, reasons[index]);
  log_line(line);
}

result replace_movie(resource_entry *entry, PanelRecipe const &recipe = cockpit_recipe,
                     Bytes &cache = cfx_bytes) noexcept {
  if (!accessible(entry, sizeof(*entry), access_kind::entry) || !entry->data_ptr) return result::not_ready;
  if (cache.size() > recipe.stock_size) return result::reconstruction_failed;
  const auto raw = entry->data_ptr;
  if (raw & 7) return result::bad_header;
  auto *header = reinterpret_cast<unsigned char *>(raw);
  auto reason = result::no_matching_length;
  // The pointer and byte count form a pair. Check the count before touching the buffer.
  for (size_t offset = 0; offset <= 48; offset += 8) {
    if (!writable(header, offset + 12)) return offset ? reason : result::bad_header;
    DWORD size{};
    memcpy(&size, header + offset + 8, sizeof(size));
    if (size != recipe.stock_size && (cache.empty() || size != cache.size())) continue;
    void *data{};
    memcpy(&data, header + offset, sizeof(data));
    if (!writable(data, size)) {
      if (reason == result::no_matching_length) reason = result::unwritable;
      continue;
    }
    if (size == cache.size() && !memcmp(data, cache.data(), size)) return result::current;
    if (size != recipe.stock_size || !digest_matches(data, size, recipe.stock_sha)) {
      reason = result::content_mismatch;
      continue;
    }
    bool over_capacity{};
    if (cache.empty() && !reconstruct_panel({static_cast<const std::uint8_t *>(data), size}, recipe, cache,
                                             &over_capacity))
      return over_capacity ? result::insufficient_capacity : result::reconstruction_failed;
    size = static_cast<DWORD>(cache.size());
    memcpy(data, cache.data(), size);
    memcpy(header + offset + 8, &size, sizeof(size));
    return result::changed;
  }
  return reason;
}
#endif

resource_entry *__fastcall hook_find_resource(void *domain, cobra_string **name_ptr, std::uint32_t hash) {
  auto *entry = original_find(domain, name_ptr, hash);
  auto *name = name_ptr ? *name_ptr : nullptr;
  if (!name || name->length < 4 || name->length > 512) return entry;
  auto *chars = reinterpret_cast<char const *>(name) + offsetof(cobra_string, characters);
  const size_t n = name->length;
  if (_strnicmp(chars + n - 4, ":gfx", 4)) return entry;
#ifdef EDUI_PROBE_ONLY
  if (probe::active()) observe_panel({chars, n}, entry);
#else
  if (!logged_gfx.test_and_set()) log_line(L"resource: observed GFx lookup");
  auto patch = [&](PanelRecipe const &recipe, Bytes &cache, std::atomic_flag &success,
                   std::atomic_uint &skips, wchar_t const *panel, wchar_t const *message) {
    auto const &selected = localized_recipe(recipe);
    AcquireSRWLockExclusive(&resource_lock);
    if (probe::active()) observe_panel({chars, n}, entry);
    const auto status = replace_movie(entry, selected, cache);
    ReleaseSRWLockExclusive(&resource_lock);
    if (status == result::changed) {
      if (probe::active()) probe::panel({chars, n}, cache.data(), cache.size(), probe::stage::replaced);
      if (!success.test_and_set()) log_line(message);
    }
    log_skip(status, skips, panel);
  };
#ifdef EDUI_PLUS_MARKET_RESOURCE
  constexpr char market_key[] = "TradeCargoMenu2:gfx";
  if (n == sizeof(market_key) - 1 && _strnicmp(chars, market_key, n) == 0) {
    if (!logged_market_lookup.test_and_set()) log_line(L"resource: TradeCargoMenu2:gfx requested");
    patch(market_recipe, market_bytes, logged_market_success, logged_market_skips, L"TradeCargoMenu2:gfx",
          L"resource: replaced TradeCargoMenu2:gfx with native commodity SEARCH panel CFX");
    return entry;
  }
#endif
  constexpr char radio_key[] = "CockpitInternalPanel2:gfx";
  if (n == sizeof(radio_key) - 1 && _strnicmp(chars, radio_key, n) == 0) {
    if (!logged_radio_lookup.test_and_set()) log_line(L"resource: CockpitInternalPanel2:gfx requested");
    patch(radio_recipe, radio_bytes, logged_radio_success, logged_radio_skips, L"CockpitInternalPanel2:gfx",
          L"resource: replaced CockpitInternalPanel2:gfx with native radio panel CFX");
    return entry;
  }
  constexpr char key[] = "CockpitExternalPanel:gfx";
  if (n == sizeof(key) - 1 && _strnicmp(chars, key, n) == 0) {
    if (!logged_lookup.test_and_set()) log_line(L"resource: CockpitExternalPanel:gfx requested");
    patch(cockpit_recipe, cfx_bytes, logged_success, logged_skips, L"CockpitExternalPanel:gfx",
          L"resource: replaced CockpitExternalPanel:gfx with native SEARCH panel CFX");
  } else if (probe::active()) {
    observe_panel({chars, n}, entry);
  }
#endif
  return entry;
}

// Stage the resource hook, then install the UI bridge before the resource
// hook can ever publish a SEARCH panel. Undo only hooks owned by this plugin.
bool install_hooks(HMODULE image, HMODULE plugin, void *lookup,
                   compatibility::game_build_profile const &build) noexcept {
  if (MH_CreateHook(lookup, reinterpret_cast<void *>(&hook_find_resource),
                    reinterpret_cast<void **>(&original_find)) != MH_OK) {
    log_line(L"resource: resource lookup hook creation failed, patch skipped");
    return false;
  }
  if (!search_keyboard::initialize(image, plugin, build.communication_dispatch_rva,
                                   build.get_generic_param_method, log_line)) {
    MH_RemoveHook(lookup);
    log_line(L"search: keyboard bridge could not be installed, original panels retained");
    return false;
  }
  if (MH_EnableHook(lookup) != MH_OK) {
    search_keyboard::shutdown();
    MH_RemoveHook(lookup);
    log_line(L"resource: resource lookup hook installation failed, bridge rolled back");
    return false;
  }
  return true;
}

} // namespace

void initialize(runtime::log_callback logger) noexcept {
  log_line = logger;
  auto unavailable = [](std::wstring_view reason) noexcept {
    if (log_line) log_line(reason);
    probe::status(probe::state::unsupported);
  };
  if (!logger) return unavailable(L"resource: no log callback");
  try {
    wchar_t path[1024]{};
    const auto len = GetModuleFileNameW(nullptr, path, 1024);
    if (!len || len >= 1024) return unavailable(L"resource: client path unavailable, patch skipped");
    auto image = GetModuleHandleW(nullptr);
    auto checked = compatibility::inspect(path, image);
    if (!checked)
      return unavailable(std::wstring(L"resource: ") + compatibility::failure_text(checked.reason) + L", patch skipped");
    auto const &build = checked.profile;
    log_line(L"compatibility: verified " + std::wstring(build.version.begin(), build.version.end()));

    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&initialize), &pinned))
      return unavailable(L"resource: cannot pin plugin, skipped");
    MH_STATUS const init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED)
      return unavailable(L"resource: MinHook initialization failed, patch skipped");
    if (!install_hooks(image, pinned, reinterpret_cast<std::uint8_t *>(image) + build.resource_lookup_rva, build)) {
      probe::status(probe::state::unsupported);
      return;
    }
    log_line(L"resource: Odyssey 4.5 resource lookup hook is active");
#ifndef EDUI_PROBE_ONLY
    log_line(L"search: keyboard bridge installed");
#endif
    probe::status(probe::state::ready);
  } catch (...) {
    unavailable(L"resource: initialization failed, panel patch skipped");
  }
}

} // namespace edui_plus::scaleform_resource_patch
