/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Direct2D compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "d2d1_private.h"

HRESULT WINAPI
D2D1CreateFactory(
    UINT FactoryType,
    REFIID Riid,
    const void *FactoryOptions,
    void **Factory)
{
    UNREFERENCED_PARAMETER(FactoryType);
    UNREFERENCED_PARAMETER(Riid);
    UNREFERENCED_PARAMETER(FactoryOptions);

    if (!Factory)
        return E_INVALIDARG;

    *Factory = NULL;
    return E_NOTIMPL;
}
