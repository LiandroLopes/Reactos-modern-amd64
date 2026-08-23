/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct3D 11 compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "d3d11_private.h"

#ifndef DXGI_ERROR_UNSUPPORTED
#define DXGI_ERROR_UNSUPPORTED ((HRESULT)0x887A0004L)
#endif

HRESULT WINAPI
D3D11CreateDevice(
    void *Adapter,
    UINT DriverType,
    HMODULE Software,
    UINT Flags,
    const void *FeatureLevels,
    UINT FeatureLevelsCount,
    UINT SDKVersion,
    void **Device,
    void *FeatureLevel,
    void **ImmediateContext)
{
    UNREFERENCED_PARAMETER(Adapter);
    UNREFERENCED_PARAMETER(DriverType);
    UNREFERENCED_PARAMETER(Software);
    UNREFERENCED_PARAMETER(Flags);
    UNREFERENCED_PARAMETER(FeatureLevels);
    UNREFERENCED_PARAMETER(FeatureLevelsCount);
    UNREFERENCED_PARAMETER(SDKVersion);
    UNREFERENCED_PARAMETER(FeatureLevel);

    if (Device)
        *Device = NULL;
    if (ImmediateContext)
        *ImmediateContext = NULL;

    return DXGI_ERROR_UNSUPPORTED;
}
