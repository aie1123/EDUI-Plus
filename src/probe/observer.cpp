#include "probe/bridge.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

namespace edui_plus::probe {
namespace {
using namespace detail;

// The probe is pinned once a subscription succeeds. A single background work
// item drains snapshots. No locks are held across file I/O or hashing.
struct counter {
  record row{};
  unsigned count{};
  bool digest_requested{};
  bool dirty{};
};
constexpr unsigned capacity = 256;
counter counters[capacity]{};
unsigned used{};
SRWLOCK guard = SRWLOCK_INIT;
bool scheduled{};
HANDLE output = INVALID_HANDLE_VALUE;
PTP_WORK writer{};
unsigned long long session{};

void write_row(counter const &sample) noexcept {
  auto const &row = sample.row;
  constexpr char const *kinds[]{"session", "status", "locale", "event", "panel"};
  char panel_details[220]{};
  if (row.type == kind::panel) {
    char digest[65]{};
    if (row.hashed) {
      for (size_t i = 0; i < sizeof(row.digest); ++i)
        std::snprintf(digest + i * 2, 3, "%02x", static_cast<unsigned>(row.digest[i]));
    }
    const char *encoding = row.encoding == format::cfx ? "CFX" :
                           row.encoding == format::gfx ? "GFX" : "unknown";
    std::snprintf(panel_details, sizeof(panel_details),
                  R"(,"stage":"%s","format":"%s","bytes":%u,"sha256":"%s")",
                  row.phase == stage::observed ? "observed" : "replaced", encoding, row.size, digest);
  }
  char line[512]{};
  int n = std::snprintf(line, sizeof(line),
      "{\"schema\":%u,\"session\":\"%llu\",\"kind\":\"%s\",\"name\":\"%s\",\"count\":%u%s}\n",
      protocol, session, kinds[static_cast<unsigned>(row.type)], row.name, sample.count, panel_details);
  if (n > 0 && static_cast<size_t>(n) < sizeof(line)) {
    DWORD written{};
    WriteFile(output, line, static_cast<DWORD>(n), &written, nullptr);
  }
}

void CALLBACK drain(PTP_CALLBACK_INSTANCE, void *, PTP_WORK) noexcept {
  for (;;) {
    AcquireSRWLockExclusive(&guard);
    unsigned i{};
    while (i < used && !counters[i].dirty) ++i;
    if (i == used) {
      scheduled = false;
      ReleaseSRWLockExclusive(&guard);
      return;
    }
    counter snapshot = counters[i];
    counters[i].dirty = false;
    ReleaseSRWLockExclusive(&guard);
    write_row(snapshot);
  }
}

// Keys never contain event arguments, search strings or personal paths. The
// observer independently checks the producer's metadata before serialization.
counter *find(record const &row) noexcept {
  const auto length = strnlen_s(row.name, sizeof(row.name));
  if (length == sizeof(row.name) || !permitted(row.type, {row.name, length})) return nullptr;
  for (unsigned i = 0; i < used; ++i) {
    auto const &key = counters[i].row;
    if (row.type == key.type && row.phase == key.phase && row.size == key.size &&
        row.encoding == key.encoding && !std::strcmp(row.name, key.name)) return &counters[i];
  }
  // A long play session can visit hundreds of screens before the first market.
  // Reserve space for our panels and actions even if discovery has filled up.
  if (used == capacity) return nullptr;
  if (used >= capacity - 32 && row.type == kind::panel &&
      _stricmp(row.name, "CockpitExternalPanel:gfx") &&
      _stricmp(row.name, "CockpitInternalPanel2:gfx") &&
      _stricmp(row.name, "TradeCargoMenu2:gfx")) return nullptr;
  counters[used].row = row;
  return &counters[used++];
}

bool WINAPI needs_digest(record const *row) noexcept {
  if (!row || row->type != kind::panel) return false;
  AcquireSRWLockExclusive(&guard);
  auto *entry = find(*row);
  bool first = entry && !entry->digest_requested;
  if (entry) entry->digest_requested = true;
  ReleaseSRWLockExclusive(&guard);
  return first;
}

void WINAPI publish(record const *row) noexcept {
  if (!row) return;
  AcquireSRWLockExclusive(&guard);
  if (auto *entry = find(*row)) {
    if (row->hashed) entry->row = *row;
    if (entry->count < UINT_MAX) ++entry->count;
    // Report the first occurrence and powers of two. A busy frame can coalesce
    // several samples. This bounds both file growth and the writer backlog.
    if (row->hashed || !(entry->count & (entry->count - 1))) {
      entry->dirty = true;
      if (!scheduled) {
        scheduled = true;
        SubmitThreadpoolWork(writer);
      }
    }
  }
  ReleaseSRWLockExclusive(&guard);
}

constexpr observer interface_v1{needs_digest, publish};

// Only the documented, unambiguous installation forms opt in. edloader's
// '+' loads a DLL without calling it. Never claim an interface twice, even
// when both DLLs were accidentally listed as ordinary chain elements.
bool permitted_mode(std::filesystem::path const &root, role mode) {
  std::ifstream list(root / L"edloader.txt", std::ios::binary);
  std::string line;
  unsigned probes{}, passive{}, players{};
  while (std::getline(list, line)) {
    std::string_view name = line;
    if (name.starts_with("\xef\xbb\xbf")) name.remove_prefix(3);
    name = name.substr(0, name.find_first_of("#;"));
    auto start = name.find_first_not_of(" \t\r");
    if (start == name.npos) continue;
    name = name.substr(start, name.find_last_not_of(" \t\r") + 1 - start);
    const bool plus = name.starts_with('+');
    auto first = name.find_first_not_of("+^! \t");
    if (first == name.npos) continue;
    name.remove_prefix(first);
    auto file = name.substr(name.find_last_of("/\\") + 1);
    if (file.size() == sizeof("EDUI-Probe.dll") - 1 && !_strnicmp(file.data(), "EDUI-Probe.dll", file.size())) {
      ++probes;
      if (plus) ++passive;
    }
    if (!plus && file.size() == sizeof("EDUI-Plus.dll") - 1 && !_strnicmp(file.data(), "EDUI-Plus.dll", file.size()))
      ++players;
  }
  if (!list.eof() || probes != 1) return false;
  auto player = GetModuleHandleW(L"EDUI-Plus.dll");
  if (mode == role::standalone) return !player && !players && !passive;
  return mode == role::subscriber && player && players == 1 && passive == 1;
}
} // namespace

extern "C" __declspec(dllexport) detail::observer const *WINAPI EDUIProbeSubscribeV1(
    std::uint32_t version, std::uint32_t bytes, detail::role mode) noexcept {
  if (version != detail::protocol || bytes != sizeof(detail::record)) return nullptr;
  static std::atomic_flag attempted{};
  if (attempted.test_and_set()) return nullptr;
  try {
    wchar_t config[1024]{}, logs[1024]{};
    auto c = GetEnvironmentVariableW(L"EDLOADER_CONFIG_DIR", config, 1024);
    auto l = GetEnvironmentVariableW(L"EDLOADER_LOG_DIR", logs, 1024);
    if (!c || c >= 1024 || !l || l >= 1024 ||
        !permitted_mode(std::filesystem::path(config).parent_path(), mode)) return nullptr;
    auto file = std::filesystem::path(logs) / L"EDUI-Probe.jsonl";
    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                            reinterpret_cast<LPCWSTR>(&EDUIProbeSubscribeV1), &pinned)) return nullptr;
    output = CreateFileW(file.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (output == INVALID_HANDLE_VALUE) return nullptr;
    writer = CreateThreadpoolWork(drain, nullptr, nullptr);
    if (!writer) {
      CloseHandle(output);
      return nullptr;
    }
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    session = (static_cast<unsigned long long>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
    detail::record start{detail::kind::session};
    strcpy_s(start.name, mode == detail::role::standalone ? "standalone" : "subscriber");
    publish(&start);
    return &interface_v1;
  } catch (...) {
    return nullptr;
  }
}
} // namespace edui_plus::probe
