/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct3D 11 compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */
#pragma once

#include <windows.h>

HRESULT WINAPI
D3D11CreateDevice(
    _In_opt_ void *Adapter,
    _In_ UINT DriverType,
    _In_opt_ HMODULE Software,
    _In_ UINT Flags,
    _In_opt_ const void *FeatureLevels,
    _In_ UINT FeatureLevelsCount,
    _In_ UINT SDKVersion,
    _Out_opt_ void **Device,
    _Out_opt_ void *FeatureLevel,
    _Out_opt_ void **ImmediateContext);
