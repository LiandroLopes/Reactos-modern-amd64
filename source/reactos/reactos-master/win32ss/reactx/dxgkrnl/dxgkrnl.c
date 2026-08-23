/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS DXGK/WDDM boundary scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "dxgkrnl.h"

#define NDEBUG
#include <debug.h>

NTSTATUS
DxgkScaffoldValidateAllocation(
    _In_ PDXGK_SCAFFOLD_ALLOCATION_DESC Allocation)
{
    if (!Allocation)
        return STATUS_INVALID_PARAMETER;

    if (Allocation->Size == 0 ||
        Allocation->Size > DXGK_SCAFFOLD_MAX_ALLOCATION_SIZE)
        return STATUS_INVALID_PARAMETER;

    if (Allocation->Alignment == 0 ||
        (Allocation->Alignment & (Allocation->Alignment - 1)) != 0)
        return STATUS_INVALID_PARAMETER;

    return STATUS_NOT_SUPPORTED;
}

VOID
NTAPI
DxgkScaffoldUnload(
    _In_ PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);
}

NTSTATUS
NTAPI
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath)
{
    UNREFERENCED_PARAMETER(RegistryPath);

    DriverObject->DriverUnload = DxgkScaffoldUnload;

    /*
     * A WDDM miniport, scheduler, memory manager and present path are not
     * implemented yet. Do not publish a partial GPU interface to win32k.
     */
    DPRINT1("DXGK scaffold present; WDDM adapter start is disabled\n");
    return STATUS_NOT_SUPPORTED;
}
