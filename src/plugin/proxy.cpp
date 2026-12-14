#include "runtime/runtime.h"

#include <windows.h>

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    DisableThreadLibraryCalls(module);
    edui_plus::runtime::set_module(module);
  }
  return TRUE;
}

extern "C" HRESULT WINAPI edui_plus_D3D11CreateDevice(
    IDXGIAdapter *adapter,
    D3D_DRIVER_TYPE driver_type,
    HMODULE software,
    UINT flags,
    D3D_FEATURE_LEVEL const *feature_levels,
    UINT feature_level_count,
    UINT sdk_version,
    ID3D11Device **device,
    D3D_FEATURE_LEVEL *feature_level,
    ID3D11DeviceContext **context) {
  auto create = edui_plus::runtime::create_device();
  if (!create) {
    return E_FAIL;
  }
  HRESULT result = create(adapter, driver_type, software, flags, feature_levels, feature_level_count, sdk_version, device,
                          feature_level, context);
  edui_plus::runtime::note_device_created(result, device ? *device : nullptr, context ? *context : nullptr);
  return result;
}

extern "C" HRESULT WINAPI edui_plus_D3D11CreateDeviceAndSwapChain(
    IDXGIAdapter *adapter,
    D3D_DRIVER_TYPE driver_type,
    HMODULE software,
    UINT flags,
    D3D_FEATURE_LEVEL const *feature_levels,
    UINT feature_level_count,
    UINT sdk_version,
    DXGI_SWAP_CHAIN_DESC const *swap_chain_desc,
    IDXGISwapChain **swap_chain,
    ID3D11Device **device,
    D3D_FEATURE_LEVEL *feature_level,
    ID3D11DeviceContext **context) {
  auto create = edui_plus::runtime::create_device_and_swap_chain();
  if (!create) {
    return E_FAIL;
  }
  HRESULT result = create(adapter, driver_type, software, flags, feature_levels, feature_level_count, sdk_version,
                          swap_chain_desc, swap_chain, device, feature_level, context);
  edui_plus::runtime::note_device_created(result, device ? *device : nullptr, context ? *context : nullptr);
  return result;
}
