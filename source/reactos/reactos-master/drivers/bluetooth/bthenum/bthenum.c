/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth enumerator scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "bthenum.h"

#define NDEBUG
#include <debug.h>

VOID
NTAPI
BthEnumUnload(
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

    DriverObject->DriverUnload = BthEnumUnload;

    /*
     * PDO creation is intentionally disabled. A paired-device enumerator
     * must own address validation, instance IDs, removal relations and
     * synchronization with BTHPORT before it can publish child devices.
     */
    DPRINT1("BTHENUM scaffold present; dynamic PDO creation is disabled\n");
    return STATUS_NOT_SUPPORTED;
}
