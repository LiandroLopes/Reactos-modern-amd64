/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth HID scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     HID report boundary for future BTHPORT integration.
 */
#pragma once

#include <ntddk.h>

#define BTHHID_MAX_REPORT_DESCRIPTOR 4096
#define BTHHID_MAX_INPUT_REPORT 1024

typedef struct _BTHHID_REPORT_CHANNEL
{
    USHORT Psm;
    USHORT ReportLength;
    PUCHAR Report;
} BTHHID_REPORT_CHANNEL, *PBTHHID_REPORT_CHANNEL;

typedef struct _BTHHID_DEVICE_STATE
{
    PDEVICE_OBJECT PhysicalDeviceObject;
    BOOLEAN Started;
    BOOLEAN HasReportDescriptor;
    BOOLEAN InputConnected;
    BOOLEAN OutputConnected;
} BTHHID_DEVICE_STATE, *PBTHHID_DEVICE_STATE;

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD BthHidUnload;
