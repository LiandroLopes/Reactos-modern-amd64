/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth HID scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "bthhid.h"

#define NDEBUG
#include <debug.h>

VOID
NTAPI
BthHidUnload(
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

    DriverObject->DriverUnload = BthHidUnload;

    /*
     * Do not register a HID PDO with incomplete authentication and report
     * routing. A partial input stack could expose stale or attacker-crafted
     * reports to win32k and input consumers.
     */
    DPRINT1("BTHHID scaffold present; HID report transport is disabled\n");
    return STATUS_NOT_SUPPORTED;
}
