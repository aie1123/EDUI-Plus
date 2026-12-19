#pragma once

#include "game_builds.h"

#include <windows.h>
#include <winver.h>
#include <bcrypt.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <span>
#include <string>
#include <vector>

namespace edui_plus::compatibility {

// These checks are specific to Elite's reviewed 4.5 Scaleform layout. They
// only read the mapped game image. Neither matches nor misses modify it.
using bytes = std::span<std::uint8_t const>;

inline bool digest_matches(void const *data, ULONG count, char const *expected) noexcept {
  std::array<UCHAR, 32> digest{};
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                 static_cast<PUCHAR>(const_cast<void *>(data)), count, digest.data(), 32) < 0) return false;
  char hex[65]{};
  for (size_t i = 0; i < digest.size(); ++i)
    sprintf_s(hex + 2 * i, 3, "%02x", static_cast<unsigned>(digest[i]));
  return _stricmp(hex, expected) == 0;
}

inline game_build_profile const *identify_game_build(
    wchar_t const *path, std::span<const game_build_profile> profiles = supported_game_builds) noexcept {
  HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
  if (file == INVALID_HANDLE_VALUE) return nullptr;
  LARGE_INTEGER length{};
  HANDLE mapping{};
  if (GetFileSizeEx(file, &length) && length.QuadPart > 0 && length.QuadPart <= MAXDWORD &&
      std::any_of(profiles.begin(), profiles.end(), [&](auto const &build) {
        return build.executable_size == static_cast<std::uint64_t>(length.QuadPart);
      }))
    mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr);
  CloseHandle(file);
  if (!mapping) return nullptr;
  void *view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
  CloseHandle(mapping);
  if (!view) return nullptr;
  game_build_profile const *found{};
  for (auto const &build : profiles) {
    if (build.executable_size == static_cast<std::uint64_t>(length.QuadPart) &&
        digest_matches(view, static_cast<ULONG>(length.QuadPart), build.executable_sha256.data())) {
      found = &build;
      break;
    }
  }
  UnmapViewOfFile(view);
  return found;
}

// Only consider other revisions of the same client. Version metadata is a
// precondition for the additional checks, never permission to apply a patch.
inline bool odyssey_client(wchar_t const *path) {
  auto const *slash = std::wcsrchr(path, L'\\');
  if (_wcsicmp(slash ? slash + 1 : path, L"EliteDangerous64.exe")) return false;
  DWORD dummy{};
  const auto size = GetFileVersionInfoSizeW(path, &dummy);
  if (!size || size > 1024 * 1024) return false;
  std::vector<std::uint8_t> info(size);
  if (!GetFileVersionInfoW(path, 0, size, info.data())) return false;

  void *value{};
  UINT length{};
  if (!VerQueryValueW(info.data(), L"\\", &value, &length) || length < sizeof(VS_FIXEDFILEINFO)) return false;
  auto const *version = static_cast<VS_FIXEDFILEINFO const *>(value);
  // The Odyssey 4.5.0.2 version resource uses VFT_UNKNOWN. Also check the
  // executable flag and reject DLLs when reading the actual mapped image.
  if (version->dwSignature != VS_FFI_SIGNATURE ||
      (version->dwFileType != VFT_APP && version->dwFileType != VFT_UNKNOWN) ||
      version->dwProductVersionMS != MAKELONG(5, 4)) return false;
  if (!VerQueryValueW(info.data(), L"\\VarFileInfo\\Translation", &value, &length) || length < 4) return false;
  auto const *translation = static_cast<WORD const *>(value);
  auto matches = [&](wchar_t const *key, std::wstring_view expected) {
    wchar_t query[96]{};
    swprintf_s(query, L"\\StringFileInfo\\%04x%04x\\%ls", translation[0], translation[1], key);
    return VerQueryValueW(info.data(), query, &value, &length) && length == expected.size() + 1 &&
           std::wstring_view(static_cast<wchar_t const *>(value), length - 1) == expected;
  };
  return matches(L"ProductName", L"Elite Dangerous: Odyssey") &&
         matches(L"CompanyName", L"Frontier Developments plc");
}

struct section {
  std::uint32_t rva{};
  bytes data{};
  bytes at(std::int64_t position, std::size_t count) const noexcept {
    if (position < rva || static_cast<std::uint64_t>(position - rva) > data.size()) return {};
    const auto offset = static_cast<std::size_t>(position - rva);
    return count <= data.size() - offset ? data.subspan(offset, count) : bytes{};
  }
};

struct ui_image {
  section code;
  section names;
  section globals;
  std::span<RUNTIME_FUNCTION const> functions;
};

// Bound each read by both the virtual image layout and committed regions of
// the same mapped file. Refuse guarded, inaccessible or malformed sections.
inline ui_image read_ui_image(HMODULE image) noexcept {
  if (!image) return {};
  auto *base = reinterpret_cast<std::uint8_t const *>(image);
  auto mapped = [&](size_t rva, size_t count) {
    const auto last = rva + count;
    while (rva < last) {
      MEMORY_BASIC_INFORMATION info{};
      if (VirtualQuery(base + rva, &info, sizeof(info)) != sizeof(info) ||
          info.AllocationBase != image || info.Type != MEM_IMAGE || info.State != MEM_COMMIT ||
          !(info.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                            PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) ||
          (info.Protect & PAGE_GUARD)) return false;
      rva = reinterpret_cast<std::uintptr_t>(info.BaseAddress) -
            reinterpret_cast<std::uintptr_t>(image) + info.RegionSize;
    }
    return true;
  };
  if (!mapped(0, sizeof(IMAGE_DOS_HEADER))) return {};
  auto *dos = reinterpret_cast<IMAGE_DOS_HEADER const *>(base);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 ||
      dos->e_lfanew > 65536 || !mapped(dos->e_lfanew, sizeof(IMAGE_NT_HEADERS64))) return {};
  auto *nt = reinterpret_cast<IMAGE_NT_HEADERS64 const *>(base + dos->e_lfanew);
  auto const &file = nt->FileHeader;
  auto const &header = nt->OptionalHeader;
  if (nt->Signature != IMAGE_NT_SIGNATURE || file.Machine != IMAGE_FILE_MACHINE_AMD64 ||
      (file.Characteristics & (IMAGE_FILE_DLL | IMAGE_FILE_EXECUTABLE_IMAGE)) != IMAGE_FILE_EXECUTABLE_IMAGE ||
      file.SizeOfOptionalHeader != sizeof(IMAGE_OPTIONAL_HEADER64) ||
      header.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC || header.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_EXCEPTION ||
      file.NumberOfSections > 96 || !mapped(dos->e_lfanew + sizeof(*nt),
                                           file.NumberOfSections * sizeof(IMAGE_SECTION_HEADER))) return {};
  auto read = [&](DWORD rva, DWORD size) -> bytes {
    if (!size || rva >= header.SizeOfImage || size > header.SizeOfImage - rva || !mapped(rva, size)) return {};
    return {base + rva, size};
  };
  ui_image out{};
  auto *s = reinterpret_cast<IMAGE_SECTION_HEADER const *>(nt + 1);
  for (unsigned i = 0; i < file.NumberOfSections; ++i, ++s) {
    if (!std::memcmp(s->Name, ".text\0\0", 8) && (s->Characteristics & IMAGE_SCN_MEM_EXECUTE))
      out.code = {s->VirtualAddress, read(s->VirtualAddress, s->Misc.VirtualSize)};
    if (!std::memcmp(s->Name, ".rdata\0", 8) && !(s->Characteristics & IMAGE_SCN_MEM_WRITE))
      out.names = {s->VirtualAddress, read(s->VirtualAddress, s->Misc.VirtualSize)};
    if (!std::memcmp(s->Name, ".data\0\0", 8) && (s->Characteristics & IMAGE_SCN_MEM_WRITE))
      out.globals = {s->VirtualAddress, read(s->VirtualAddress, s->Misc.VirtualSize)};
  }
  const auto &dir = header.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
  if (dir.Size % sizeof(RUNTIME_FUNCTION) || dir.VirtualAddress % alignof(RUNTIME_FUNCTION)) return {};
  const auto table = read(dir.VirtualAddress, dir.Size);
  if (table.empty() || out.code.data.empty() || out.names.data.empty()) return {};
  out.functions = {reinterpret_cast<RUNTIME_FUNCTION const *>(table.data()), table.size() / sizeof(RUNTIME_FUNCTION)};
  return out;
}

// This 62-byte pattern was found once in the installed 4.5.0.0 executable.
inline constexpr std::array<std::int16_t, 62> kFindPattern{
    0x40, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xec, 0x30, 0x48, 0x8d, 0x6c, 0x24, 0x20,
    0x48, 0x89, 0x5d, 0x30, 0x48, 0x89, 0x75, 0x38, 0x48, 0x89, 0x7d, 0x40,
    0x48, 0x8b, 0x05, -1, -1, -1, -1,
    0x48, 0x33, 0xc5, 0x48, 0x89, 0x45, 0x00, 0x4c, 0x8b, 0x0a,
    0x48, 0x8d, 0x3d, -1, -1, -1, -1,
    0x33, 0xdb, 0x45, 0x8b, 0xf8, 0x48, 0x8b, 0xf2, 0x4c, 0x8b, 0xf1};

inline std::uint32_t resource_rva(section text) noexcept {
  std::uint32_t match{};
  auto tail = text.data;
  while (tail.size() >= kFindPattern.size()) {
    auto *start = static_cast<std::uint8_t const *>(std::memchr(
        tail.data(), kFindPattern.front(), tail.size() - kFindPattern.size() + 1));
    if (!start) break;
    if (std::equal(kFindPattern.begin(), kFindPattern.end(), start,
                   [](int pattern, int value) { return pattern < 0 || pattern == value; })) {
      if (match) return 0;
      match = text.rva + static_cast<std::uint32_t>(start - text.data.data());
    }
    tail = tail.subspan(static_cast<std::size_t>(start - tail.data()) + 1);
  }
  return match;
}

// 4.5.0.2 reviewed function bodies, in x64 unwind order. Normalize only the
// four-byte address operands listed here. Instructions, field offsets, slot
// IDs, argument counts and return types remain covered by the fingerprints.
inline constexpr std::uint16_t lookup_refs[]{30, 47, 136, 226};
inline constexpr std::uint16_t dispatch_refs[]{
    36, 58, 71, 105, 113, 155, 219, 227, 252, 266, 347, 401, 425, 430, 443, 456,
    646, 683, 701, 719, 880, 922, 935, 948, 961, 974, 987, 1016, 1031, 1038, 1069, 1123,
    1217, 1230, 1243, 1256, 1269, 1417, 1425, 1432, 1443, 1450, 1458, 1523, 1552, 1560,
    1567, 1575, 1638, 1689, 1697, 1704, 1760, 1810, 1818, 1825, 1868, 1934, 1975, 2001,
    2009, 2019, 2029, 2060, 2073, 2094};
inline constexpr std::uint16_t binding_refs[]{
    137, 160, 212, 235, 287, 310, 362, 385, 437, 460, 512, 535, 587, 610, 662, 685, 751,
    760, 812, 835, 887, 910, 962, 985, 1037, 1060, 1112, 1135, 1187, 1210, 1262, 1285,
    1337, 1360, 1412, 1435, 1487, 1510, 1562, 1585, 1637, 1660, 1712, 1735, 1787, 1810,
    1862, 1885, 1937, 1960, 2012, 2035, 2087, 2110, 2180, 2185, 2237, 2260, 2312, 2335,
    2387, 2410, 2462, 2485, 2541, 2560, 2587};

inline std::uint32_t word_at(bytes block, size_t offset) noexcept {
  std::uint32_t word{};
  if (offset <= block.size() && block.size() - offset >= sizeof(word))
    std::memcpy(&word, block.data() + offset, sizeof(word));
  return word;
}

inline bool matches_body(ui_image const &image, std::uint32_t start, size_t length,
                         std::span<std::uint16_t const> address_fields, char const *digest,
                         bool dispatch = false) noexcept {
  auto body = image.code.at(start, length);
  std::array<std::uint8_t, 2607> normalized{};
  if (body.empty() || body.size() > normalized.size()) return false;
  std::copy(body.begin(), body.end(), normalized.begin());
  for (auto offset : address_fields) {
    if (offset + sizeof(DWORD) > body.size()) return false;
    // Include the *target section* in the digest. References may move but
    // an invalid reference or a change of section must fail verification.
    const auto word = word_at(body, offset);
    const std::int64_t target = dispatch && offset == 58 ? word :
        static_cast<std::int64_t>(start) + offset + 4 + static_cast<std::int32_t>(word);
    std::uint32_t section_id{};
    if (!image.code.at(target, 1).empty()) section_id = 1;
    else if (!image.names.at(target, 1).empty()) section_id = 2;
    else if (!image.globals.at(target, 1).empty()) section_id = 3;
    else if (target != 0) return false;
    std::memcpy(normalized.data() + offset, &section_id, sizeof(section_id));
  }
  if (dispatch) {
    // The 34 method branches must still refer to exactly the same cases in
    // this dispatcher, including the numeric response for GetGenericParam.
    if (body.size() != 0x850 + 34 * 4 || word_at(body, 58) != start + 0x850) return false;
    for (size_t pos = 0x850; pos < body.size(); pos += 4) {
      const auto target = word_at(body, pos) - start;
      if (target >= 0x850) return false;
      std::memcpy(normalized.data() + pos, &target, 4);
    }
  }
  return digest_matches(normalized.data(), static_cast<ULONG>(body.size()), digest);
}

inline bool registered_names(ui_image const &image, std::uint32_t registration) noexcept {
  auto matches = [&](unsigned disp, std::string_view expected) {
    const auto op = image.code.at(static_cast<std::int64_t>(registration) + disp, 4);
    if (op.empty()) return false;
    const auto literal = static_cast<std::int64_t>(registration) + disp + 4 +
                         static_cast<std::int32_t>(word_at(op, 0));
    const auto name = image.names.at(literal, expected.size() + 1);
    return !name.empty() && name.back() == 0 && !std::memcmp(name.data(), expected.data(), expected.size());
  };
  // The IDs immediately preceding these names are part of the binding hash.
  return matches(437, "SendEventToGame") && matches(2180, "GetGenericParam") && matches(2237, "GetMappedFontName");
}

enum class failure { none, client, image, resource, dispatcher, methods };

struct report {
  game_build_profile profile{};
  failure reason{};
  explicit operator bool() const noexcept { return reason == failure::none && profile.resource_lookup_rva; }
  report(failure why) : reason(why) {}
  report(game_build_profile const &ready) : profile(ready) {}
};

inline report check_interfaces(ui_image const &image, game_build_profile const *known = nullptr) noexcept {
  if (image.code.data.empty() || image.names.data.empty() || image.functions.empty()) return failure::image;
  const auto resource = resource_rva(image.code);
  if (!resource || (known && resource != known->resource_lookup_rva)) return failure::resource;
  if (known) {
    // Exact file hash + pinned resource RVA. The keyboard bridge separately
    // validates the dispatcher's in-memory entry before installing anything.
    if (image.code.at(known->communication_dispatch_rva, 12).empty()) return failure::dispatcher;
    return *known;
  }

  bool lookup_verified{};
  std::uint32_t dispatcher{}, registration{}, previous_end{};
  for (auto const &range : image.functions) {
    const auto start = range.BeginAddress;
    const auto length = range.EndAddress - start;
    if (start < previous_end || !length || image.code.at(start, length).empty()) return failure::image;
    previous_end = range.EndAddress;
    if (start == resource)
      lookup_verified = length == 408 && matches_body(image, start, length, lookup_refs,
          "f7f4f59ab1a5c9b5482e0c0807bbd6d244f2708ae3774212f1c7d101b4a700fa");
    // MSVC emits three consecutive unwind regions for the dispatch function.
    if (length == 28 && word_at(image.code.at(start, length), 0) == 0x56415740 &&
        matches_body(image, start, 0x850 + 34 * 4, dispatch_refs,
          "9afb7fb7e507237f52b9df3beae929ceab6cba5107dc16a35007008b8d615643", true)) {
      if (dispatcher) return failure::dispatcher;
      dispatcher = start;
    }
    if (length == 2607 && matches_body(image, start, length, binding_refs,
          "804886c168d0bb50d7966f660915e1cd22ad3cb54aedcc86d7fbc4e5e9f58f29")) {
      if (registration) return failure::methods;
      registration = start;
    }
  }
  if (!lookup_verified) return failure::resource;
  if (!dispatcher) return failure::dispatcher;
  if (!registration || !registered_names(image, registration)) return failure::methods;
  return game_build_profile{"Odyssey 4.5 (compatible UI)", 0, {}, resource, dispatcher, 27};
}

inline report inspect(wchar_t const *path, HMODULE image,
                      std::span<const game_build_profile> profiles = supported_game_builds) {
  auto const *known = identify_game_build(path, profiles);
  if (!known && !odyssey_client(path)) return failure::client;
  return check_interfaces(read_ui_image(image), known);
}

inline wchar_t const *failure_text(failure reason) noexcept {
  switch (reason) {
    case failure::client: return L"expected Elite Dangerous Odyssey 4.5 client";
    case failure::image: return L"cannot validate the client image";
    case failure::resource: return L"resource lookup missing, ambiguous or incompatible";
    case failure::dispatcher: return L"UI dispatcher missing, ambiguous or incompatible";
    case failure::methods: return L"UI method bindings missing, ambiguous or incompatible";
    default: return L"interfaces unavailable";
  }
}

} // namespace edui_plus::compatibility
