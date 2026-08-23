/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct3D 12 compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */
#pragma once

#include <windows.h>

HRESULT WINAPI
D3D12CreateDevice(
    _In_opt_ void *Adapter,
    _In_ UINT MinimumFeatureLevel,
    _In_ REFIID Riid,
    _Out_ void **Device);
