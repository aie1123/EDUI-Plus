#pragma once

#include <d3d11.h>
#include <windows.h>

namespace edui_plus::runtime {

using create_device_fn = HRESULT(WINAPI *)(
    IDXGIAdapter *,
    D3D_DRIVER_TYPE,
    HMODULE,
    UINT,
    D3D_FEATURE_LEVEL const *,
    UINT,
    UINT,
    ID3D11Device **,
    D3D_FEATURE_LEVEL *,
    ID3D11DeviceContext **);

using create_device_swap_fn = HRESULT(WINAPI *)(
    IDXGIAdapter *,
    D3D_DRIVER_TYPE,
    HMODULE,
    UINT,
    D3D_FEATURE_LEVEL const *,
    UINT,
    UINT,
    DXGI_SWAP_CHAIN_DESC const *,
    IDXGISwapChain **,
    ID3D11Device **,
    D3D_FEATURE_LEVEL *,
    ID3D11DeviceContext **);

void set_module(HMODULE module) noexcept;
void ensure_initialized() noexcept;

create_device_fn create_device() noexcept;
create_device_swap_fn create_device_and_swap_chain() noexcept;

void note_device_created(HRESULT result, ID3D11Device *device, ID3D11DeviceContext *context) noexcept;

} // namespace edui_plus::runtime
