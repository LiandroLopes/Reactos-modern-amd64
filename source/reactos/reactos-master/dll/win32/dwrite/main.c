/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS DirectWrite compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "dwrite_private.h"

HRESULT WINAPI
DWriteCreateFactory(
    UINT FactoryType,
    REFIID Riid,
    void **Factory)
{
    UNREFERENCED_PARAMETER(FactoryType);
    UNREFERENCED_PARAMETER(Riid);

    if (!Factory)
        return E_INVALIDARG;

    *Factory = NULL;
    return E_NOTIMPL;
}
