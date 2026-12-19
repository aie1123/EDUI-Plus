#include "probe/bridge.h"
#include "runtime/runtime.h"
#include "scaleform/scaleform_resource_patch.h"

namespace edui_plus::runtime {
namespace {
INIT_ONCE once = INIT_ONCE_STATIC_INIT;
create_device_fn next_create{};
create_device_swap_fn next_swap{};

// Free-form diagnostics could contain paths. Only typed compatibility results
// and the allowlisted events pass through the observer.
void ignore(std::wstring_view) noexcept {}

BOOL CALLBACK initialize(PINIT_ONCE, void *, void **) noexcept {
  wchar_t config[1024]{};
  const DWORD size = GetEnvironmentVariableW(L"EDLOADER_CONFIG_DIR", config, 1024);
  const bool chained = size && size < 1024;
  HMODULE next = chained ? LoadLibraryW(L"d3d11.dll") :
                            LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (next) {
    next_create = reinterpret_cast<create_device_fn>(GetProcAddress(next, "D3D11CreateDevice"));
    next_swap = reinterpret_cast<create_device_swap_fn>(GetProcAddress(next, "D3D11CreateDeviceAndSwapChain"));
  }
  // When loaded with '+', only the player's subscription runs. If both are
  // ordinary proxies, forward without observing to avoid a second UI owner.
  if (next_create && next_swap && chained && !GetModuleHandleW(L"EDUI-Plus.dll") && probe::connect()) {
    scaleform_resource_patch::initialize(ignore);
  }
  return TRUE;
}
} // namespace

void set_module(HMODULE) noexcept {}
void ensure_initialized() noexcept { InitOnceExecuteOnce(&once, initialize, nullptr, nullptr); }
create_device_fn create_device() noexcept {
  ensure_initialized();
  return next_create;
}
create_device_swap_fn create_device_and_swap_chain() noexcept {
  ensure_initialized();
  return next_swap;
}
void note_device_created(HRESULT, ID3D11Device *, ID3D11DeviceContext *) noexcept {}
} // namespace edui_plus::runtime
