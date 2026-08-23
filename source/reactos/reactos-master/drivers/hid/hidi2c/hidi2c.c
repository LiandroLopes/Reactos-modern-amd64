/*
 * ReactOS HID over I2C boundary.
 *
 * The transport contract is validated in hidi2c.h, but this driver does not
 * claim hardware support until an I2C bus backend, descriptor reads and report
 * completion path are available.
 *
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 */

#include "hidi2c.h"

#define NDEBUG
#include <debug.h>

CODE_SEG("INIT")
NTSTATUS
NTAPI
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath)
{
    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);

    DPRINT1("hidi2c.sys Release 3.0 boundary is not promoted without an I2C backend\n");
    return STATUS_NOT_SUPPORTED;
}
