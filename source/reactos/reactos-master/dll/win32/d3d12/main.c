/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct3D 12 compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "d3d12_private.h"

#ifndef DXGI_ERROR_UNSUPPORTED
#define DXGI_ERROR_UNSUPPORTED ((HRESULT)0x887A0004L)
#endif

HRESULT WINAPI
D3D12CreateDevice(
    void *Adapter,
    UINT MinimumFeatureLevel,
    REFIID Riid,
    void **Device)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(MinimumFeatureLevel);
    UNREFERENCED_PARAMETER(Riid);

    if (!Device)
        return E_INVALIDARG;

    *Device = NULL;
    return DXGI_ERROR_UNSUPPORTED;
}
