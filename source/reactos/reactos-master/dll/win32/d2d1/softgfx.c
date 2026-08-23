/*
 * PROJECT:     ReactOS Direct2D compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Bounded CPU rasterization boundary for the D2D1 scaffold.
 * CONTRIBUTOR: Liandro Lopes <anjoleandrolopes@gmail.com>
 *              Release 2.1 Module 4 software backend increment.
 */

#include "d2d1_private.h"
#include "softgfx.h"

static
BOOLEAN
D2D1SoftwareRectInsideSurface(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface,
    _In_ const RECT *Rect)
{
    if (Rect->left < 0 || Rect->top < 0)
        return FALSE;

    if ((ULONG)Rect->right > Surface->Width ||
        (ULONG)Rect->bottom > Surface->Height)
    {
        return FALSE;
    }

    return Rect->right > Rect->left && Rect->bottom > Rect->top;
}

HRESULT
D2D1SoftwareValidateSurface(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface)
{
    SIZE_T MinimumStride;

    if (!Surface || !Surface->Bits || !Surface->Size ||
        !Surface->Width || !Surface->Height || !Surface->Stride)
    {
        return E_INVALIDARG;
    }

    if ((SIZE_T)Surface->Width > ((SIZE_T)-1 / sizeof(DWORD)))
        return E_INVALIDARG;

    MinimumStride = (SIZE_T)Surface->Width * sizeof(DWORD);
    if ((SIZE_T)Surface->Stride < MinimumStride)
        return E_INVALIDARG;

    if ((SIZE_T)Surface->Height > Surface->Size / Surface->Stride)
        return E_INVALIDARG;

    return S_OK;
}

HRESULT
D2D1SoftwareClear(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface,
    _In_ DWORD Color)
{
    ULONG Row;
    HRESULT Status;

    Status = D2D1SoftwareValidateSurface(Surface);
    if (FAILED(Status))
        return Status;

    for (Row = 0; Row < Surface->Height; ++Row)
    {
        PDWORD Pixels;
        ULONG Column;

        Pixels = (PDWORD)((PUCHAR)Surface->Bits +
                          ((SIZE_T)Row * Surface->Stride));
        for (Column = 0; Column < Surface->Width; ++Column)
            Pixels[Column] = Color;
    }

    return S_OK;
}

HRESULT
D2D1SoftwareFillRect(
    _In_ const REACTOS_D2D1_SOFTWARE_SURFACE *Surface,
    _In_ const RECT *Rect,
    _In_ DWORD Color)
{
    ULONG Row;
    HRESULT Status;

    Status = D2D1SoftwareValidateSurface(Surface);
    if (FAILED(Status) || !Rect)
        return E_INVALIDARG;

    if (!D2D1SoftwareRectInsideSurface(Surface, Rect))
        return E_INVALIDARG;

    for (Row = (ULONG)Rect->top; Row < (ULONG)Rect->bottom; ++Row)
    {
        PDWORD Pixels;
        ULONG Column;

        Pixels = (PDWORD)((PUCHAR)Surface->Bits +
                          ((SIZE_T)Row * Surface->Stride));
        for (Column = (ULONG)Rect->left;
             Column < (ULONG)Rect->right;
             ++Column)
        {
            Pixels[Column] = Color;
        }
    }

    return S_OK;
}
