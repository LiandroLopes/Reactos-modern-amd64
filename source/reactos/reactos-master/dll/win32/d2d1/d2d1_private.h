/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct2D compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     ABI boundary until a complete Direct2D implementation exists.
 */
#pragma once

#include <windows.h>

HRESULT WINAPI
D2D1CreateFactory(
    _In_ UINT FactoryType,
    _In_ REFIID Riid,
    _In_opt_ const void *FactoryOptions,
    _Out_ void **Factory);
