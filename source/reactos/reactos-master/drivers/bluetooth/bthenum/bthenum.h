/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth enumerator scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Safe PnP boundary for future paired-device enumeration.
 */
#pragma once

#include <ntddk.h>

#define BTHENUM_MAX_DEVICE_NAME 248
#define BTHENUM_MAX_CLASS_OF_DEVICE 3

typedef struct _BTHENUM_DEVICE_ID
{
    ULONGLONG BluetoothAddress;
    ULONG ClassOfDevice;
    WCHAR Name[BTHENUM_MAX_DEVICE_NAME];
} BTHENUM_DEVICE_ID, *PBTHENUM_DEVICE_ID;

typedef struct _BTHENUM_FDO_STATE
{
    PDEVICE_OBJECT PhysicalDeviceObject;
    PDEVICE_OBJECT LowerDeviceObject;
    BOOLEAN Started;
    BOOLEAN RemovePending;
} BTHENUM_FDO_STATE, *PBTHENUM_FDO_STATE;

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD BthEnumUnload;
