/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS DXGK/WDDM boundary scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Keep 64-bit adapter/allocation contracts isolated until a
 *              real scheduler and display miniport are available.
 */
#pragma once

#include <ntddk.h>

#define DXGK_SCAFFOLD_INTERFACE_VERSION 0x00010000u
#define DXGK_SCAFFOLD_MAX_ALLOCATION_SIZE ((ULONGLONG)0x7FFFFFFFFFFFFFFFULL)

typedef ULONGLONG DXGK_ADAPTER_HANDLE;
typedef ULONGLONG DXGK_ALLOCATION_HANDLE;

typedef struct _DXGK_SCAFFOLD_ALLOCATION_DESC
{
    ULONGLONG Size;
    ULONGLONG Alignment;
    ULONG Flags;
    ULONG Reserved;
} DXGK_SCAFFOLD_ALLOCATION_DESC, *PDXGK_SCAFFOLD_ALLOCATION_DESC;

typedef struct _DXGK_SCAFFOLD_ADAPTER_DESC
{
    ULONG Size;
    ULONG InterfaceVersion;
    ULONG VendorId;
    ULONG DeviceId;
    ULONG RevisionId;
    ULONG Reserved;
} DXGK_SCAFFOLD_ADAPTER_DESC, *PDXGK_SCAFFOLD_ADAPTER_DESC;

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD DxgkScaffoldUnload;

NTSTATUS
DxgkScaffoldValidateAllocation(
    _In_ PDXGK_SCAFFOLD_ALLOCATION_DESC Allocation);
