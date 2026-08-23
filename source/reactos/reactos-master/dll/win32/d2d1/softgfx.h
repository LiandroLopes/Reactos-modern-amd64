/*
 * PROJECT:     ReactOS Direct2D compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Bounded CPU rasterization boundary for the D2D1 scaffold.
 * CONTRIBUTOR: Liandro Lopes <anjoleandrolopes@gmail.com>
 *              Release 2.1 Module 6 software backend increment.
 */
#pragma once

#include <windows.h>

typedef struct _REACTOS_D2D1_SOFTWARE_SURFACE
{
    PVOID Bits;
    SIZE_T Size;
    ULONG Width;
    ULONG Height;
    ULONG Stride;
} REACTOS_D2D1_SOFTWARE_SURFACE, *PREACTOS_D2D1_SOFTWARE_SURFACE;

HRESULT
D2D1SoftwareValidateSurface(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface);

HRESULT
D2D1SoftwareClear(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface,
    _In_ DWORD Color);

HRESULT
D2D1SoftwareFillRect(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface,
    _In_ const RECT *Rect,
    _In_ DWORD Color);
