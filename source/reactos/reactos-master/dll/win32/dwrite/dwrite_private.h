/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS DirectWrite compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     ABI boundary until a complete text layout engine exists.
 */
#pragma once

#include <windows.h>

HRESULT WINAPI
DWriteCreateFactory(
    _In_ UINT FactoryType,
    _In_ REFIID Riid,
    _Out_ void **Factory);
