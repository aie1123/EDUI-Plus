#include "scaleform_resource_patch.h"
#include "features/navigation_search/search_keyboard.h"
#include "compatibility/game_builds.h"

#include <windows.h>
#include <bcrypt.h>
#include <libdeflate.h>
#include <memory>
#include <span>
#include <MinHook.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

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

constexpr std::size_t stock_size = 630274;
constexpr char stock_sha256[] = "aa06a5415d343fad25e876f7b341f20b5f5c90d357fb41ae4006b899d9196c3e";

// This 62-byte pattern was found once in the installed 4.5.0.0 executable.
constexpr std::array<std::int16_t, 62> kFindPattern{
    0x40, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8d, 0x6c, 0x24, 0x20,
    0x48, 0x89, 0x5d, 0x30, 0x48, 0x89, 0x75, 0x38, 0x48, 0x89, 0x7d, 0x40,
    0x48, 0x8b, 0x05, -1, -1, -1, -1,
    0x48, 0x33, 0xc5, 0x48, 0x89, 0x45, 0x00, 0x4c, 0x8b, 0x0a,
    0x48, 0x8d, 0x3d, -1, -1, -1, -1,
    0x33, 0xdb, 0x45, 0x8b, 0xf8, 0x48, 0x8b, 0xf2, 0x4c, 0x8b, 0xf1};

std::vector<std::uint8_t> cfx_bytes;
find_resource_fn original_find{};
runtime::log_callback log_line{};
SRWLOCK resource_lock = SRWLOCK_INIT;
std::atomic_flag logged_success{}, logged_lookup{}, logged_gfx{};
std::atomic_uint logged_skips{};

bool digest_matches(void const *bytes, ULONG count, char const *expected) noexcept {
  std::array<UCHAR, 32> digest{};
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                 static_cast<PUCHAR>(const_cast<void *>(bytes)), count, digest.data(), 32) < 0) return false;
  char hex[65]{};
  for (size_t i = 0; i < digest.size(); ++i)
    sprintf_s(hex + 2 * i, 3, "%02x", static_cast<unsigned>(digest[i]));
  return _stricmp(hex, expected) == 0;
}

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
                       Bytes &cache = cfx_bytes) noexcept {
  try {
    Bytes original(recipe.original_length), modified(recipe.target_length);
    if (!unpack(stock, original) ||
        !apply_delta(original, recipe.segments, recipe.literals, modified, recipe.target_sha)) return false;
    std::unique_ptr<libdeflate_compressor, decltype(&libdeflate_free_compressor)>
        codec(libdeflate_alloc_compressor(9), libdeflate_free_compressor);
    if (!codec) return false;
    Bytes packed(recipe.stock_size);
    std::memcpy(packed.data(), modified.data(), 8);
    const size_t size = libdeflate_zlib_compress(codec.get(), modified.data()+8, modified.size()-8,
                                                packed.data()+8, packed.size()-8);
    if (!size) return false;
    packed.resize(size+8);
    original.resize(recipe.target_length);
    if (!unpack(packed, original) || original != modified) return false;
    cache.swap(packed);
    return true;
  } catch (...) {
    return false;
  }
}
compatibility::game_build_profile const *identify_game_build(wchar_t const *path) noexcept {
  HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (file == INVALID_HANDLE_VALUE) return nullptr;
  LARGE_INTEGER length{};
  HANDLE mapping{};
  const bool known_size = GetFileSizeEx(file, &length) && length.QuadPart > 0 &&
      std::any_of(compatibility::supported_game_builds.begin(), compatibility::supported_game_builds.end(),
                  [&](auto const &build) { return build.executable_size == static_cast<std::uint64_t>(length.QuadPart); });
  if (known_size)
    mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr);
  CloseHandle(file);
  if (!mapping) return nullptr;
  void *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
  CloseHandle(mapping);
  if (!view) return nullptr;
  std::array<UCHAR, 32> digest{};
  const bool hashed = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, static_cast<PUCHAR>(view),
                                 static_cast<ULONG>(length.QuadPart), digest.data(),
                                 static_cast<ULONG>(digest.size())) >= 0;
  UnmapViewOfFile(view);
  if (!hashed) return nullptr;
  char hex[65]{};
  for (size_t i = 0; i < digest.size(); ++i)
    sprintf_s(hex + 2 * i, 3, "%02x", static_cast<unsigned>(digest[i]));
  return compatibility::find_game_build(static_cast<std::uint64_t>(length.QuadPart), hex);
}

std::uintptr_t locate_find_function(HMODULE image, std::uintptr_t expected_rva) {
  auto *base = reinterpret_cast<std::uint8_t *>(image);
  auto *dos = reinterpret_cast<IMAGE_DOS_HEADER *>(base);
  if (!base || dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
  auto *nt = reinterpret_cast<IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);
  if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return 0;

  auto *section = IMAGE_FIRST_SECTION(nt);
  std::uint8_t *text{};
  std::size_t text_size{};
  for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
    if (std::memcmp(section->Name, ".text", 5) == 0) {
      text = base + section->VirtualAddress;
      text_size = section->Misc.VirtualSize;
      break;
    }
  }
  if (!text || text_size < kFindPattern.size()) return 0;

  std::uintptr_t match{};
  unsigned matches{};
  for (std::size_t at = 0; at + kFindPattern.size() <= text_size; ++at) {
    bool found = true;
    for (std::size_t j = 0; j < kFindPattern.size(); ++j) {
      if (kFindPattern[j] >= 0 && text[at + j] != static_cast<std::uint8_t>(kFindPattern[j])) {
        found = false;
        break;
      }
    }
    if (found) {
      match = reinterpret_cast<std::uintptr_t>(text + at);
      if (++matches > 1) return 0;
    }
  }
  return matches == 1 && match == reinterpret_cast<std::uintptr_t>(base) + expected_rva ? match : 0;
}

// Never change access permissions or replace the allocation owned by GFx.
bool writable(void const *address, size_t size) noexcept {
  MEMORY_BASIC_INFORMATION info{};
  if (!address || VirtualQuery(address, &info, sizeof(info)) != sizeof(info) ||
      info.State != MEM_COMMIT || info.Type != MEM_PRIVATE || (info.Protect & PAGE_GUARD) ||
      (info.Protect & 0xff) != PAGE_READWRITE) return false;
  const auto offset = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(info.BaseAddress);
  return offset <= info.RegionSize && size <= info.RegionSize - offset;
}

enum class result { not_ready, bad_header, no_matching_length, unwritable,
                    content_mismatch, reconstruction_failed, current, changed };

void log_skip(result status, std::atomic_uint &reported, wchar_t const *panel) noexcept {
  constexpr wchar_t const *reasons[] = {
    L"entry not ready", L"invalid or unwritable header", L"no matching buffer length",
    L"buffer not writable", L"buffer content mismatch", L"local panel reconstruction failed"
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
  if (!entry || !entry->data_ptr) return result::not_ready;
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
    if (cache.empty() && !reconstruct_panel({static_cast<const std::uint8_t *>(data), size}, recipe, cache)) {
      return result::reconstruction_failed;
    }
    size = static_cast<DWORD>(cache.size());
    memcpy(data, cache.data(), size);
    memcpy(header + offset + 8, &size, sizeof(size));
    return result::changed;
  }
  return reason;
}

resource_entry *__fastcall hook_find_resource(void *domain, cobra_string **name_ptr, std::uint32_t hash) {
  auto *entry = original_find(domain, name_ptr, hash);
  auto *name = name_ptr ? *name_ptr : nullptr;
  if (!name || name->length < 4 || name->length > 512) return entry;
  auto *chars = reinterpret_cast<char const *>(name) + offsetof(cobra_string, characters);
  size_t n = name->length;
  if (_strnicmp(chars + n - 4, ":gfx", 4)) return entry;
  if (!logged_gfx.test_and_set()) log_line(L"resource: observed GFx lookup");
#ifdef EDUI_PLUS_MARKET_RESOURCE
  constexpr char market_key[] = "TradeCargoMenu2:gfx";
  if (n == sizeof(market_key) - 1 && _strnicmp(chars, market_key, n) == 0) {
    if (!logged_market_lookup.test_and_set()) log_line(L"resource: TradeCargoMenu2:gfx requested");
    AcquireSRWLockExclusive(&resource_lock);
    auto status = replace_movie(entry, market_recipe, market_bytes);
    ReleaseSRWLockExclusive(&resource_lock);
    if (status == result::changed && !logged_market_success.test_and_set())
      log_line(L"resource: replaced TradeCargoMenu2:gfx with native commodity SEARCH panel CFX");
    log_skip(status, logged_market_skips, L"TradeCargoMenu2:gfx");
    return entry;
  }
#endif
  constexpr char key[] = "CockpitExternalPanel:gfx";
  if (n != sizeof(key) - 1 || _strnicmp(chars, key, n)) return entry;
  if (!logged_lookup.test_and_set()) log_line(L"resource: CockpitExternalPanel:gfx requested");
  AcquireSRWLockExclusive(&resource_lock);
  auto status = replace_movie(entry);
  ReleaseSRWLockExclusive(&resource_lock);
  if (status == result::changed && !logged_success.test_and_set())
    log_line(L"resource: replaced CockpitExternalPanel:gfx with native SEARCH panel CFX");
  log_skip(status, logged_skips, L"CockpitExternalPanel:gfx");
  return entry;
}

} // namespace

void initialize(runtime::log_callback logger) noexcept {
  log_line = logger;
  try {
    wchar_t path[1024]{};
    auto len = GetModuleFileNameW(nullptr, path, 1024);
    auto const *build = !len || len >= 1024 ? nullptr : identify_game_build(path);
    if (!build) {
      if (log_line) log_line(L"resource: game executable is not a reviewed Odyssey build, patch skipped");
      return;
    }
    if (log_line) log_line(L"compatibility: verified " + std::wstring(build->version.begin(), build->version.end()));

    HMODULE const image = GetModuleHandleW(nullptr);
    std::uintptr_t const find_address = locate_find_function(image, build->resource_lookup_rva);
    if (!find_address) {
      if (log_line) log_line(L"resource: resource lookup signature was missing, ambiguous, or moved, patch skipped");
      return;
    }

    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&initialize), &pinned)) {
      log_line(L"resource: cannot pin plugin, skipped");
      return;
    }
    MH_STATUS const init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
      if (log_line) log_line(L"resource: MinHook initialization failed, patch skipped");
      return;
    }
    if (MH_CreateHook(reinterpret_cast<void *>(find_address), reinterpret_cast<void *>(&hook_find_resource),
                      reinterpret_cast<void **>(&original_find)) != MH_OK ||
        MH_EnableHook(reinterpret_cast<void *>(find_address)) != MH_OK) {
      if (log_line) log_line(L"resource: resource lookup hook installation failed, patch skipped");
      return;
    }
    if (log_line) log_line(L"resource: Odyssey 4.5 resource lookup hook is active");
    if (log_line) {
      log_line(search_keyboard::initialize(image, pinned, build->communication_dispatch_rva,
                                           build->get_generic_param_method, log_line)
                   ? L"search: keyboard bridge installed"
                   : L"search: keyboard bridge could not be installed");
    }
  } catch (...) {
    if (log_line) log_line(L"resource: initialization failed, panel patch skipped");
  }
}

} // namespace edui_plus::scaleform_resource_patch
