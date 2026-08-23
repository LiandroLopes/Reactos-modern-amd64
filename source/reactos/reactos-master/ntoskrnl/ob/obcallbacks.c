/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:         ReactOS Kernel
 * LICENSE:         GPL - See COPYING in the top level directory
 * FILE:            ntoskrnl/ob/obcallbacks.c
 * PURPOSE:         Object Manager callback contract validation
 */

#include <ntoskrnl.h>
#define NDEBUG
#include <debug.h>

/*
 * The Object Manager in this tree does not yet have a callback dispatcher
 * wired into handle create/duplicate paths.  Keep the public ABI honest:
 * validate registrations, never manufacture a registration handle, and
 * return an explicit unsupported status until dispatch and rundown exist.
 */
NTSTATUS
NTAPI
ObRegisterCallbacks(
    _In_ POB_CALLBACK_REGISTRATION CallbackRegistration,
    _Outptr_ PVOID *RegistrationHandle)
{
    USHORT i;

    if (!RegistrationHandle)
        return STATUS_INVALID_PARAMETER;

    *RegistrationHandle = NULL;

    if (!CallbackRegistration ||
        CallbackRegistration->Version != OB_FLT_REGISTRATION_VERSION ||
        CallbackRegistration->OperationRegistrationCount == 0 ||
        !CallbackRegistration->OperationRegistration ||
        !CallbackRegistration->Altitude.Buffer ||
        CallbackRegistration->Altitude.Length == 0 ||
        (CallbackRegistration->Altitude.Length & (sizeof(WCHAR) - 1)) ||
        CallbackRegistration->Altitude.Length >
        CallbackRegistration->Altitude.MaximumLength)
    {
        return STATUS_INVALID_PARAMETER;
    }

    for (i = 0; i < CallbackRegistration->OperationRegistrationCount; i++)
    {
        POB_OPERATION_REGISTRATION Operation;

        Operation = &CallbackRegistration->OperationRegistration[i];
        if (!Operation->ObjectType ||
            !(Operation->Operations &
              (OB_OPERATION_HANDLE_CREATE | OB_OPERATION_HANDLE_DUPLICATE)) ||
            (Operation->Operations &
             ~(OB_OPERATION_HANDLE_CREATE | OB_OPERATION_HANDLE_DUPLICATE)) ||
            (!Operation->PreOperation && !Operation->PostOperation))
        {
            return STATUS_INVALID_PARAMETER;
        }
    }

    DPRINT1("ObRegisterCallbacks: dispatcher is not implemented\n");
    return STATUS_NOT_SUPPORTED;
}

VOID
NTAPI
ObUnRegisterCallbacks(
    _In_ PVOID RegistrationHandle)
{
    /* No handle is issued while registration is unsupported. */
    UNREFERENCED_PARAMETER(RegistrationHandle);
}

USHORT
NTAPI
ObGetFilterVersion(VOID)
{
    return OB_FLT_REGISTRATION_VERSION;
}
