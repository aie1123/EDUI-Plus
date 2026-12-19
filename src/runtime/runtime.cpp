#include "runtime.h"
#include "scaleform/scaleform_resource_patch.h"
#include "localization/locale.h"
#include "probe/bridge.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

namespace edui_plus::runtime {
namespace {

struct state_t {
  HMODULE self{};
  HMODULE system{};
  HMODULE next{};
  create_device_fn system_create{};
  create_device_swap_fn system_create_swap{};
  create_device_fn next_create{};
  create_device_swap_fn next_create_swap{};
  std::wstring module_dir;
  std::wstring config_dir;
  std::wstring log_dir;
  std::wstring ini_path;
  HANDLE log_file{INVALID_HANDLE_VALUE};
  bool enabled{true};
  std::atomic<unsigned> devices{};
};

state_t state;
INIT_ONCE init_once = INIT_ONCE_STATIC_INIT;
std::mutex log_mutex;

std::wstring environment(std::wstring_view name) {
  DWORD size = GetEnvironmentVariableW(std::wstring(name).c_str(), nullptr, 0);
  if (size == 0) {
    return {};
  }

  std::wstring value(size, L'\0');
  DWORD written = GetEnvironmentVariableW(std::wstring(name).c_str(), value.data(), size);
  if (written == 0) {
    return {};
  }
  value.resize(written);
  return value;
}

std::wstring module_path(HMODULE module) {
  std::vector<wchar_t> buffer(MAX_PATH);
  for (;;) {
    DWORD length = GetModuleFileNameW(module, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0) {
      return {};
    }
    if (length < buffer.size() - 1) {
      return std::wstring(buffer.data(), length);
    }
    buffer.resize(buffer.size() * 2);
  }
}

std::wstring directory_of(std::wstring const &path) {
  std::size_t slash = path.find_last_of(L"\\/");
  return slash == std::wstring::npos ? std::wstring{} : path.substr(0, slash);
}

std::wstring join(std::wstring const &directory, std::wstring_view name) {
  if (directory.empty()) {
    return std::wstring(name);
  }
  if (directory.back() == L'\\' || directory.back() == L'/') {
    return directory + std::wstring(name);
  }
  return directory + L"\\" + std::wstring(name);
}

void make_directory(std::wstring const &path) noexcept {
  if (!path.empty()) {
    (void)CreateDirectoryW(path.c_str(), nullptr);
  }
}

std::wstring system_d3d11_path() {
  std::vector<wchar_t> buffer(MAX_PATH);
  DWORD length = GetSystemDirectoryW(buffer.data(), static_cast<DWORD>(buffer.size()));
  if (length == 0) {
    return L"d3d11.dll";
  }
  if (length >= buffer.size()) {
    buffer.resize(length + 1);
    length = GetSystemDirectoryW(buffer.data(), static_cast<DWORD>(buffer.size()));
  }
  return join(std::wstring(buffer.data(), length), L"d3d11.dll");
}

std::wstring loaded_module_path(HMODULE module) {
  return module_path(module);
}

std::string utf8(std::wstring_view text) {
  if (text.empty()) {
    return {};
  }
  int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
  if (size <= 0) {
    return {};
  }
  std::string result(static_cast<std::size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
  return result;
}

void log_line(std::wstring_view message) noexcept {
  try {
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t prefix[64]{};
    _snwprintf_s(prefix, _TRUNCATE, L"[%04u-%02u-%02u %02u:%02u:%02u.%03u] ", now.wYear, now.wMonth, now.wDay,
                 now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    std::wstring wide_line{prefix};
    wide_line.append(message);
    wide_line.push_back(L'\n');
    OutputDebugStringW(wide_line.c_str());

    std::lock_guard lock(log_mutex);
    if (state.log_file == INVALID_HANDLE_VALUE) {
      return;
    }
    std::string line = utf8(wide_line);
    DWORD written{};
    WriteFile(state.log_file, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
  } catch (...) {
    // Logging must never affect a game's render call.
  }
}

std::wstring ini_value(std::wstring_view key) {
  wchar_t buffer[512]{};
  GetPrivateProfileStringW(L"EDUI-Plus", std::wstring(key).c_str(), L"", buffer, 512, state.ini_path.c_str());
  return buffer;
}

bool same_module_path(HMODULE module, std::wstring const &path) {
  if (!module || path.empty()) {
    return false;
  }
  return _wcsicmp(module_path(module).c_str(), path.c_str()) == 0;
}

void load_system_renderer() noexcept {
  state.system = LoadLibraryW(system_d3d11_path().c_str());
  if (!state.system) {
    log_line(L"system: could not load Windows d3d11.dll");
    return;
  }
  state.system_create = reinterpret_cast<create_device_fn>(GetProcAddress(state.system, "D3D11CreateDevice"));
  state.system_create_swap = reinterpret_cast<create_device_swap_fn>(GetProcAddress(state.system, "D3D11CreateDeviceAndSwapChain"));
  log_line(state.system_create && state.system_create_swap ? L"system: D3D11 entry points ready" : L"system: D3D11 entry point missing");
}

void load_next_renderer() noexcept {
  std::wstring requested = ini_value(L"next_dll");
  std::wstring loader_config = environment(L"EDLOADER_CONFIG_DIR");
  bool under_loader = !loader_config.empty();

  if (requested.empty() && under_loader) {
    requested = L"d3d11.dll";
  }

  if (requested.empty()) {
    state.next_create = state.system_create;
    state.next_create_swap = state.system_create_swap;
    log_line(L"chain: no next_dll configured, using Windows d3d11.dll");
    return;
  }

  std::wstring path = requested;
  bool by_name = _wcsicmp(path.c_str(), L"d3d11.dll") == 0;
  if (!by_name && path.find(L':') == std::wstring::npos && path.find(L'\\') == std::wstring::npos && path.find(L'/') == std::wstring::npos) {
    path = join(state.module_dir, path);
  }

  HMODULE loaded = LoadLibraryW(path.c_str());
  if (!loaded || loaded == state.self || same_module_path(loaded, module_path(state.self))) {
    log_line(L"chain: next renderer could not be loaded, using Windows d3d11.dll");
    if (loaded && loaded != state.self) {
      FreeLibrary(loaded);
    }
    state.next_create = state.system_create;
    state.next_create_swap = state.system_create_swap;
    return;
  }

  create_device_fn create = reinterpret_cast<create_device_fn>(GetProcAddress(loaded, "D3D11CreateDevice"));
  create_device_swap_fn create_swap = reinterpret_cast<create_device_swap_fn>(GetProcAddress(loaded, "D3D11CreateDeviceAndSwapChain"));
  if (!create) {
    log_line(L"chain: next renderer has no D3D11CreateDevice, using Windows d3d11.dll");
    FreeLibrary(loaded);
    state.next_create = state.system_create;
    state.next_create_swap = state.system_create_swap;
    return;
  }

  state.next = loaded;
  state.next_create = create;
  state.next_create_swap = create_swap ? create_swap : state.system_create_swap;
  std::wstring loaded_path = loaded_module_path(loaded);
  log_line(L"chain: next renderer " + (loaded_path.empty() ? path : loaded_path));
}

BOOL CALLBACK initialize_once(PINIT_ONCE, PVOID, PVOID *) noexcept {
  try {
    state.module_dir = directory_of(module_path(state.self));
    state.config_dir = environment(L"EDLOADER_CONFIG_DIR");
    if (state.config_dir.empty()) {
      state.config_dir = state.module_dir;
    }
    state.log_dir = environment(L"EDLOADER_LOG_DIR");
    if (state.log_dir.empty()) {
      state.log_dir = state.module_dir;
    }
    make_directory(state.config_dir);
    make_directory(state.log_dir);
    state.ini_path = join(state.config_dir, L"EDUI-Plus.ini");
    state.enabled = GetPrivateProfileIntW(L"EDUI-Plus", L"enabled", 1, state.ini_path.c_str()) != 0;

    std::wstring log_path = join(state.log_dir, L"EDUI-Plus.log");
    state.log_file = CreateFileW(log_path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                 nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    log_line(L"EDUI-Plus " EDUI_PLUS_VERSION L": native Navigation search");
    log_line(L"config: " + state.ini_path);
    log_line(state.enabled ? L"config: enabled" : L"config: disabled, forwarding only");

    load_system_renderer();
    load_next_renderer();
    if (state.enabled && environment(L"EDLOADER_CONFIG_DIR").empty()) {
      log_line(L"EDUI-Plus requires edloader, forwarding only");
    } else if (state.enabled) {
      log_line(L"compatibility mode: auto");
      if (probe::connect()) log_line(L"probe: optional observer connected");
      localization::configure(ini_value(L"language"), log_line);
      scaleform_resource_patch::initialize(log_line);
    }
  } catch (...) {
    state.next_create = state.system_create;
    state.next_create_swap = state.system_create_swap;
    log_line(L"startup: initialization failed, forwarding to Windows d3d11.dll");
  }
  return TRUE;
}

} // namespace

void set_module(HMODULE module) noexcept {
  state.self = module;
}

void ensure_initialized() noexcept {
  InitOnceExecuteOnce(&init_once, initialize_once, nullptr, nullptr);
}

create_device_fn create_device() noexcept {
  ensure_initialized();
  return state.next_create ? state.next_create : state.system_create;
}

create_device_swap_fn create_device_and_swap_chain() noexcept {
  ensure_initialized();
  return state.next_create_swap ? state.next_create_swap : state.system_create_swap;
}

void note_device_created(HRESULT result, ID3D11Device *device, ID3D11DeviceContext *context) noexcept {
  if (FAILED(result)) {
    log_line(L"device: creation failed");
    return;
  }
  // A capability probe can succeed with S_FALSE and no device output.
  if (!device) {
    return;
  }
  unsigned count = state.devices.fetch_add(1, std::memory_order_relaxed) + 1;
  if (count == 1) {
    D3D_FEATURE_LEVEL level = device->GetFeatureLevel();
    wchar_t line[160]{};
    _snwprintf_s(line, _TRUNCATE, L"device: first D3D11 device ready, feature level 0x%04X, context %s", static_cast<unsigned>(level),
                 context ? L"present" : L"missing");
    log_line(line);
  }
}

} // namespace edui_plus::runtime
