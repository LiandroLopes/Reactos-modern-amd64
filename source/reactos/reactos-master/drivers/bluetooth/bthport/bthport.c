/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth port scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "bthport.h"

#define NDEBUG
#include <debug.h>

VOID
NTAPI
BthPortUnload(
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

    DriverObject->DriverUnload = BthPortUnload;

    /*
     * Do not expose a partial protocol stack as a working Bluetooth port.
     * L2CAP/SDP need packet reassembly, channel lifetime, cancellation,
     * authentication and transport error propagation before PnP can bind.
     */
    DPRINT1("BTHPORT scaffold present; L2CAP/SDP binding is disabled\n");
    return STATUS_NOT_SUPPORTED;
}
