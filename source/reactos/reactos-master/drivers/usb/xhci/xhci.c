/*
 * PROJECT:     ReactOS USB xHCI scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Validated capability parser and ring contracts
 * UPDATE PROVENANCE: Liandro Lopes
 */

#include "xhci.h"

#define NDEBUG
#include <debug.h>

#ifndef XHCI_ENABLE_EXPERIMENTAL
#define XHCI_ENABLE_EXPERIMENTAL 0
#endif

static
BOOLEAN
XhciRangeFits(
    _In_ ULONG RegisterLength,
    _In_ ULONG Offset,
    _In_ ULONG Width)
{
    return (Offset <= RegisterLength &&
            Width <= RegisterLength - Offset);
}

static
ULONG
XhciRead32(
    _In_ PVOID Registers,
    _In_ ULONG Offset)
{
    return READ_REGISTER_ULONG((PULONG)((PUCHAR)Registers + Offset));
}

NTSTATUS
NTAPI
XhciParseCapabilityRegisters(
    _In_reads_bytes_(RegisterLength) PVOID Registers,
    _In_ ULONG RegisterLength,
    _Out_ PXHCI_SCAFFOLD_STATE State)
{
    UCHAR CapabilityLength;
    ULONG HcStructuralParameters1;
    ULONG HcStructuralParameters2;
    ULONG HcCapabilityParameters1;
    ULONG DoorbellOffset;
    ULONG RuntimeOffset;

    if (!Registers || !State ||
        RegisterLength < XHCI_CAPABILITY_MIN_LENGTH)
    {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(State, sizeof(*State));
    CapabilityLength = READ_REGISTER_UCHAR((PUCHAR)Registers);
    if (CapabilityLength < XHCI_CAPABILITY_MIN_LENGTH ||
        CapabilityLength > RegisterLength ||
        (CapabilityLength & 0x3) != 0)
    {
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }

    HcStructuralParameters1 = XhciRead32(Registers, 0x04);
    HcStructuralParameters2 = XhciRead32(Registers, 0x08);
    if (!XhciRangeFits(RegisterLength, 0x0C, sizeof(ULONG)) ||
        !XhciRangeFits(RegisterLength, 0x10, sizeof(ULONG)) ||
        !XhciRangeFits(RegisterLength, 0x14, sizeof(ULONG)) ||
        !XhciRangeFits(RegisterLength, 0x18, sizeof(ULONG)) ||
        !XhciRangeFits(RegisterLength, 0x1C, sizeof(ULONG)))
    {
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }

    HcCapabilityParameters1 = XhciRead32(Registers, 0x10);
    DoorbellOffset = XhciRead32(Registers, 0x14);
    RuntimeOffset = XhciRead32(Registers, 0x18);

    if (DoorbellOffset < CapabilityLength ||
        (DoorbellOffset & (XHCI_DOORBELL_ALIGNMENT - 1)) != 0 ||
        DoorbellOffset >= RegisterLength ||
        RuntimeOffset < CapabilityLength ||
        (RuntimeOffset & (XHCI_RUNTIME_ALIGNMENT - 1)) != 0 ||
        RuntimeOffset >= RegisterLength)
    {
        return STATUS_DEVICE_CONFIGURATION_ERROR;
    }

    State->CapabilityLength = CapabilityLength;
    State->InterfaceVersion = READ_REGISTER_USHORT(
        (PUSHORT)((PUCHAR)Registers + 0x02));
    State->HcStructuralParameters1 = HcStructuralParameters1;
    State->HcStructuralParameters2 = HcStructuralParameters2;
    State->HcStructuralParameters3 = XhciRead32(Registers, 0x0C);
    State->HcCapabilityParameters1 = HcCapabilityParameters1;
    State->DoorbellOffset = DoorbellOffset;
    State->RuntimeRegisterSpaceOffset = RuntimeOffset;
    State->MaxSlots = (UCHAR)(HcStructuralParameters1 &
                              XHCI_HCSPARAMS1_MAXSLOTS_MASK);
    State->MaxInterrupters = (USHORT)((HcStructuralParameters1 &
                                       XHCI_HCSPARAMS1_MAXINTR_MASK) >> 8);
    State->MaxPorts = (UCHAR)((HcStructuralParameters1 &
                              XHCI_HCSPARAMS1_MAXPORTS_MASK) >> 24);
    State->MaxScratchpadBuffers = (UCHAR)(((HcStructuralParameters2 &
                                            XHCI_HCSPARAMS2_MAXSCRATCH_MASK) >>
                                           XHCI_HCSPARAMS2_MAXSCRATCH_SHIFT) |
                                          ((HcStructuralParameters2 >> 27) &
                                           0x1F));
    State->Controller64Bit = (HcCapabilityParameters1 &
                               XHCI_HCCPARAMS1_AC64) != 0;
    State->ContextSize64 = (HcCapabilityParameters1 &
                            XHCI_HCCPARAMS1_CSZ) != 0;
    State->UaspAdvertised = FALSE;
    State->Functional = FALSE;
    State->RingsPrepared = FALSE;

    if (State->MaxSlots == 0 || State->MaxPorts == 0 ||
        !State->Controller64Bit)
    {
        return STATUS_NOT_SUPPORTED;
    }

    return STATUS_SUCCESS;
}

BOOLEAN
NTAPI
XhciValidateRingContract(
    _In_ PHYSICAL_ADDRESS PhysicalAddress,
    _In_ ULONG EntryCount,
    _Out_ PXHCI_RING_CONTRACT Ring)
{
    ULONGLONG Length;

    if (!Ring ||
        PhysicalAddress.QuadPart == 0 ||
        (PhysicalAddress.QuadPart & 0x3FULL) != 0 ||
        EntryCount < 2 ||
        EntryCount > XHCI_MAX_RING_TRBS)
    {
        return FALSE;
    }

    Length = (ULONGLONG)EntryCount * XHCI_TRB_SIZE;
    if (Length > MAXULONG)
        return FALSE;

    RtlZeroMemory(Ring, sizeof(*Ring));
    Ring->PhysicalAddress = PhysicalAddress;
    Ring->Length = (ULONG)Length;
    Ring->EntryCount = EntryCount;
    Ring->CycleState = 1;
    Ring->DmaReady = FALSE;
    return TRUE;
}

VOID
NTAPI
XhciUnload(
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

    DriverObject->DriverUnload = XhciUnload;

#if !XHCI_ENABLE_EXPERIMENTAL
    /* USB 2.0 remains the production fallback. */
    DPRINT1("xHCI scaffold present; functional support is disabled\n");
    return STATUS_NOT_SUPPORTED;
#else
    /* The parser and ring contracts are opt-in; USBPORT hand-off is pending. */
    DPRINT1("xHCI experimental contracts enabled; hand-off is not implemented\n");
    return STATUS_NOT_SUPPORTED;
#endif
}
