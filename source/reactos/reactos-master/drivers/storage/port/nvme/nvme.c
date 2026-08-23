/*
 * PROJECT:     ReactOS NVMe StorPort miniport scaffold
 * LICENSE:     GPL-2.0+ (https://spdx.org/licenses/GPL-2.0+)
 * PURPOSE:     Safe discovery and controlled Admin Identify path
 * UPDATE PROVENANCE: Liandro Lopes
 */

#include "nvme.h"

#define NDEBUG
#include <debug.h>

#ifndef NVME_ENABLE_EXPERIMENTAL
#define NVME_ENABLE_EXPERIMENTAL 0
#endif

static
BOOLEAN
NvmeIsCompatibleController(
    _In_ PPCI_COMMON_CONFIG PciConfig)
{
    return (PciConfig->BaseClass == NVME_PCI_BASE_CLASS_STORAGE &&
            PciConfig->SubClass == NVME_PCI_SUBCLASS_NVM &&
            PciConfig->ProgIf == NVME_PCI_PROGIF_NVM_EXPRESS);
}

static
BOOLEAN
NvmeValidateQueueLayout(
    _In_ ULONG EntryCount,
    _In_ ULONG EntrySize,
    _Out_ PNVME_QUEUE_LAYOUT Layout)
{
    ULONG Length;

    if (!Layout ||
        EntryCount < NVME_MIN_QUEUE_ENTRIES ||
        EntrySize == 0 ||
        EntryCount > MAXULONG / EntrySize)
    {
        return FALSE;
    }

    Length = EntryCount * EntrySize;
    if (Length > MAXULONG - (NVME_QUEUE_ALIGNMENT - 1))
        return FALSE;

    Length = (Length + (NVME_QUEUE_ALIGNMENT - 1)) &
             ~(NVME_QUEUE_ALIGNMENT - 1);

    RtlZeroMemory(Layout, sizeof(*Layout));
    Layout->Length = Length;
    Layout->EntryCount = EntryCount;
    Layout->EntrySize = EntrySize;
    Layout->Phase = 1;
    Layout->DmaReady = FALSE;
    return TRUE;
}

static
BOOLEAN
NvmeValidateRegisterWindow(
    _In_ PHYSICAL_ADDRESS Address,
    _In_ ULONG Length)
{
    if (Address.QuadPart < PAGE_SIZE ||
        (Address.QuadPart & (PAGE_SIZE - 1)) != 0 ||
        Length < NVME_MIN_REGISTER_WINDOW)
    {
        return FALSE;
    }

    if ((ULONGLONG)Length > (~(ULONGLONG)0) - Address.QuadPart)
        return FALSE;

    return TRUE;
}

static
BOOLEAN
NvmeValidatePhysicalPage(
    _In_ PHYSICAL_ADDRESS Address)
{
    return (Address.QuadPart >= PAGE_SIZE &&
            (Address.QuadPart & (PAGE_SIZE - 1)) == 0);
}

static
BOOLEAN
NvmeGetRegisterBar(
    _In_ PPCI_COMMON_CONFIG PciConfig,
    _Out_ PPHYSICAL_ADDRESS Address)
{
    ULONG Bar0;
    ULONG Bar1;

    if (!Address)
        return FALSE;

    Address->QuadPart = 0;
    Bar0 = PciConfig->u.type0.BaseAddresses[0];

    /* NVMe controllers require a memory BAR, never an I/O BAR. */
    if ((Bar0 & 0x1UL) != 0)
        return FALSE;

    Address->QuadPart = (ULONGLONG)(Bar0 & ~0xFUL);

    /* A memory BAR with type 10b is 64-bit and must preserve BAR1. */
    if ((Bar0 & 0x6UL) == 0x4UL)
    {
        Bar1 = PciConfig->u.type0.BaseAddresses[1];
        Address->QuadPart |= ((ULONGLONG)Bar1 << 32);
    }

    return NvmeValidateRegisterWindow(*Address, NVME_MIN_REGISTER_WINDOW);
}

static
PULONG
NvmeRegisterPointer(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ ULONG Offset)
{
    if (!Extension || !Extension->Registers ||
        Offset > Extension->RegistersLength - sizeof(ULONG))
    {
        return NULL;
    }

    return (PULONG)((PUCHAR)Extension->Registers + Offset);
}

static
BOOLEAN
NvmeReadRegister32(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ ULONG Offset,
    _Out_ PULONG Value)
{
    PULONG Register;

    if (!Value)
        return FALSE;

    Register = NvmeRegisterPointer(Extension, Offset);
    if (!Register)
        return FALSE;

    *Value = StorPortReadRegisterUlong(Extension, Register);
    return TRUE;
}

static
BOOLEAN
NvmeWriteRegister32(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ ULONG Offset,
    _In_ ULONG Value)
{
    PULONG Register;

    Register = NvmeRegisterPointer(Extension, Offset);
    if (!Register)
        return FALSE;

    StorPortWriteRegisterUlong(Extension, Register, Value);
    return TRUE;
}

static
BOOLEAN
NvmeReadRegister64(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ ULONG Offset,
    _Out_ PULONGLONG Value)
{
    ULONG Low;
    ULONG High;

    if (!Value || Offset > Extension->RegistersLength - (2 * sizeof(ULONG)) ||
        !NvmeReadRegister32(Extension, Offset, &Low) ||
        !NvmeReadRegister32(Extension, Offset + sizeof(ULONG), &High))
    {
        return FALSE;
    }

    *Value = ((ULONGLONG)High << 32) | Low;
    return TRUE;
}

static
BOOLEAN
NvmeWriteRegister64(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ ULONG Offset,
    _In_ PHYSICAL_ADDRESS Value)
{
    if (!NvmeWriteRegister32(Extension,
                             Offset,
                             (ULONG)(Value.QuadPart & 0xFFFFFFFFUL)) ||
        !NvmeWriteRegister32(Extension,
                             Offset + sizeof(ULONG),
                             (ULONG)(Value.QuadPart >> 32)))
    {
        return FALSE;
    }

    return TRUE;
}

static
BOOLEAN
NvmeCaptureRegisterSnapshot(
    _Inout_ PNVME_CONTROLLER_EXTENSION Extension)
{
    NVME_REGISTER_SNAPSHOT *Snapshot;

    if (!Extension)
        return FALSE;

    Snapshot = &Extension->RegisterSnapshot;
    RtlZeroMemory(Snapshot, sizeof(*Snapshot));

    if (!NvmeReadRegister64(Extension, NVME_REG_CAP, &Snapshot->Capabilities) ||
        !NvmeReadRegister32(Extension, NVME_REG_VS, &Snapshot->Version) ||
        !NvmeReadRegister32(Extension, NVME_REG_CC, &Snapshot->Control) ||
        !NvmeReadRegister32(Extension, NVME_REG_CSTS, &Snapshot->Status) ||
        !NvmeReadRegister32(Extension,
                            NVME_REG_AQA,
                            &Snapshot->AdminQueueAttributes) ||
        !NvmeReadRegister64(Extension,
                            NVME_REG_ASQ,
                            (PULONGLONG)&Snapshot->AdminSubmissionQueue.QuadPart) ||
        !NvmeReadRegister64(Extension,
                            NVME_REG_ACQ,
                            (PULONGLONG)&Snapshot->AdminCompletionQueue.QuadPart))
    {
        return FALSE;
    }

    Extension->Capabilities = Snapshot->Capabilities;
    Extension->Version = Snapshot->Version;
    Extension->DoorbellStride = (UCHAR)((Snapshot->Capabilities >> 32) & 0x0FUL);
    Extension->DoorbellStrideBytes = 4UL << Extension->DoorbellStride;
    Extension->MaximumQueueEntries =
        (ULONG)((Snapshot->Capabilities & 0xFFFFULL) + 1ULL);

    if (Extension->Capabilities == 0 ||
        Extension->Capabilities == ~(ULONGLONG)0 ||
        Extension->Version == 0 ||
        Extension->Version == MAXULONG ||
        Extension->MaximumQueueEntries < NVME_MIN_QUEUE_ENTRIES ||
        Extension->DoorbellStride > 15)
    {
        return FALSE;
    }

    return TRUE;
}

static
BOOLEAN
NvmePrepareDiscoveryState(
    _Out_ PNVME_CONTROLLER_EXTENSION Extension)
{
    if (!Extension)
        return FALSE;

    /* Arithmetic contracts are valid even when the default build does not
       allocate physical backing pages. */
    if (!NvmeValidateQueueLayout(NVME_DEFAULT_ADMIN_QUEUE_ENTRIES,
                                 NVME_ADMIN_SUBMISSION_ENTRY_SIZE,
                                 &Extension->AdminSubmissionQueue) ||
        !NvmeValidateQueueLayout(NVME_DEFAULT_ADMIN_QUEUE_ENTRIES,
                                 NVME_ADMIN_COMPLETION_ENTRY_SIZE,
                                 &Extension->AdminCompletionQueue))
    {
        Extension->ControllerState = NvmeControllerStateFailed;
        return FALSE;
    }

    Extension->ControllerState = NvmeControllerStateDiscovered;
    Extension->AdminQueueReady = FALSE;
    Extension->IoQueuesReady = FALSE;
    Extension->RegistersMapped = FALSE;
    return TRUE;
}

#if NVME_ENABLE_EXPERIMENTAL
static
BOOLEAN
NvmePrepareAdminQueues(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ PPORT_CONFIGURATION_INFORMATION ConfigInfo)
{
    ULONG TotalLength;
    ULONG PhysicalLength;
    PUCHAR Base;

    if (!Extension || !ConfigInfo ||
        Extension->AdminSubmissionQueue.Length > PAGE_SIZE ||
        Extension->AdminCompletionQueue.Length > PAGE_SIZE)
    {
        return FALSE;
    }

    /* Each queue and the Identify buffer receive a private page. */
    TotalLength = 3 * PAGE_SIZE;
    Extension->UncachedExtension =
        StorPortGetUncachedExtension(Extension, ConfigInfo, TotalLength);
    if (!Extension->UncachedExtension)
        return FALSE;

    Extension->UncachedExtensionLength = TotalLength;
    Base = (PUCHAR)Extension->UncachedExtension;
    if (((ULONG_PTR)Base & (NVME_QUEUE_ALIGNMENT - 1)) != 0)
        return FALSE;

    RtlZeroMemory(Base, TotalLength);
    Extension->AdminSubmissionQueue.VirtualAddress = Base;
    Extension->AdminCompletionQueue.VirtualAddress = Base + PAGE_SIZE;
    Extension->IdentifyBuffer = Base + (2 * PAGE_SIZE);

    PhysicalLength = PAGE_SIZE;
    Extension->AdminSubmissionQueue.PhysicalAddress =
        StorPortGetPhysicalAddress(Extension,
                                   NULL,
                                   Extension->AdminSubmissionQueue.VirtualAddress,
                                   &PhysicalLength);
    if (PhysicalLength < PAGE_SIZE ||
        !NvmeValidatePhysicalPage(Extension->AdminSubmissionQueue.PhysicalAddress))
    {
        return FALSE;
    }

    PhysicalLength = PAGE_SIZE;
    Extension->AdminCompletionQueue.PhysicalAddress =
        StorPortGetPhysicalAddress(Extension,
                                   NULL,
                                   Extension->AdminCompletionQueue.VirtualAddress,
                                   &PhysicalLength);
    if (PhysicalLength < PAGE_SIZE ||
        !NvmeValidatePhysicalPage(Extension->AdminCompletionQueue.PhysicalAddress))
    {
        return FALSE;
    }

    PhysicalLength = PAGE_SIZE;
    Extension->IdentifyPhysicalAddress =
        StorPortGetPhysicalAddress(Extension,
                                   NULL,
                                   Extension->IdentifyBuffer,
                                   &PhysicalLength);
    if (PhysicalLength < PAGE_SIZE ||
        !NvmeValidatePhysicalPage(Extension->IdentifyPhysicalAddress))
    {
        return FALSE;
    }

    Extension->AdminSubmissionQueue.DmaReady = TRUE;
    Extension->AdminCompletionQueue.DmaReady = TRUE;
    Extension->AdminQueueReady = TRUE;
    Extension->ControllerState = NvmeControllerStateAdminQueuePrepared;
    return TRUE;
}

static
BOOLEAN
NvmeWaitForReady(
    _In_ PNVME_CONTROLLER_EXTENSION Extension,
    _In_ BOOLEAN DesiredReady)
{
    ULONG Elapsed;
    ULONG Status;

    for (Elapsed = 0; Elapsed < NVME_ADMIN_TIMEOUT_US; Elapsed += 1000)
    {
        if (!NvmeReadRegister32(Extension, NVME_REG_CSTS, &Status))
            return FALSE;

        if ((Status & NVME_CSTS_CFS) != 0)
            return FALSE;

        if (((Status & NVME_CSTS_RDY) != 0) == DesiredReady)
            return TRUE;

        StorPortStallExecution(1000);
    }

    return FALSE;
}

static
BOOLEAN
NvmeProgramAdminQueues(
    _In_ PNVME_CONTROLLER_EXTENSION Extension)
{
    ULONG Attributes;

    if (!Extension->AdminQueueReady ||
        !Extension->AdminSubmissionQueue.DmaReady ||
        !Extension->AdminCompletionQueue.DmaReady)
    {
        return FALSE;
    }

    Attributes = ((Extension->AdminCompletionQueue.EntryCount - 1) << 16) |
                (Extension->AdminSubmissionQueue.EntryCount - 1);

    if (!NvmeWriteRegister32(Extension, NVME_REG_AQA, Attributes) ||
        !NvmeWriteRegister64(Extension,
                             NVME_REG_ASQ,
                             Extension->AdminSubmissionQueue.PhysicalAddress) ||
        !NvmeWriteRegister64(Extension,
                             NVME_REG_ACQ,
                             Extension->AdminCompletionQueue.PhysicalAddress))
    {
        return FALSE;
    }

    Extension->RegisterSnapshot.AdminQueueAttributes = Attributes;
    Extension->RegisterSnapshot.AdminSubmissionQueue =
        Extension->AdminSubmissionQueue.PhysicalAddress;
    Extension->RegisterSnapshot.AdminCompletionQueue =
        Extension->AdminCompletionQueue.PhysicalAddress;
    return TRUE;
}

static
BOOLEAN
NvmeEnableController(
    _In_ PNVME_CONTROLLER_EXTENSION Extension)
{
    ULONG Control;

    if (!NvmeReadRegister32(Extension, NVME_REG_CC, &Control) ||
        (Control & NVME_CC_ENABLE) != 0 ||
        !NvmeProgramAdminQueues(Extension))
    {
        /* Do not reset a controller owned by another stack. */
        return FALSE;
    }

    Control = NVME_CC_ENABLE | NVME_CC_IOSQES | NVME_CC_IOCQES;
    KeMemoryBarrier();
    if (!NvmeWriteRegister32(Extension, NVME_REG_CC, Control) ||
        !NvmeWaitForReady(Extension, TRUE))
    {
        return FALSE;
    }

    Extension->RegisterSnapshot.Control = Control;
    Extension->ControllerState = NvmeControllerStateControllerEnabled;
    return TRUE;
}

static
BOOLEAN
NvmeSubmitIdentify(
    _In_ PNVME_CONTROLLER_EXTENSION Extension)
{
    PNVME_COMMAND Command;
    PNVME_COMPLETION Completion;
    ULONG Elapsed;
    ULONG Status;
    ULONG DoorbellOffset;

    if (!Extension->IdentifyBuffer ||
        Extension->ControllerState != NvmeControllerStateControllerEnabled)
    {
        return FALSE;
    }

    Command = (PNVME_COMMAND)Extension->AdminSubmissionQueue.VirtualAddress;
    Completion = (PNVME_COMPLETION)Extension->AdminCompletionQueue.VirtualAddress;
    RtlZeroMemory(Command, sizeof(*Command));
    RtlZeroMemory(Completion, sizeof(*Completion));
    RtlZeroMemory(Extension->IdentifyBuffer, NVME_IDENTIFY_CONTROLLER_SIZE);

    Command->Dword0 = NVME_ADMIN_OPCODE_IDENTIFY | (1UL << 16);
    Command->Prp1 = Extension->IdentifyPhysicalAddress.QuadPart;
    Command->Prp2 = 0;
    Command->Cdw10 = NVME_IDENTIFY_CONTROLLER_CNS;
    Extension->LastAdminCommandId = 1;
    Extension->IdentifySubmitted = TRUE;

    KeMemoryBarrier();
    DoorbellOffset = NVME_REG_ADMIN_SQ_DOORBELL;
    if (!NvmeWriteRegister32(Extension, DoorbellOffset, 1))
        return FALSE;

    for (Elapsed = 0; Elapsed < NVME_ADMIN_TIMEOUT_US; Elapsed += 1000)
    {
        KeMemoryBarrier();
        Status = Completion->Dword3;
        if ((Status & 1UL) != 0)
        {
            Extension->LastCompletionStatus = (USHORT)((Status >> 1) & 0x7FFF);
            Extension->IdentifyCompleted =
                Extension->LastCompletionStatus == 0;
            KeMemoryBarrier();
            if (!NvmeWriteRegister32(Extension,
                                     NVME_REG_ADMIN_CQ_DOORBELL,
                                     1))
            {
                return FALSE;
            }
            return Extension->IdentifyCompleted;
        }

        StorPortStallExecution(1000);
    }

    return FALSE;
}
#endif /* NVME_ENABLE_EXPERIMENTAL */

ULONG
NTAPI
NvmeHwFindAdapter(
    _In_ PVOID DeviceExtension,
    _In_ PVOID HwContext,
    _In_ PVOID BusInformation,
    _In_ PCHAR ArgumentString,
    _Inout_ PPORT_CONFIGURATION_INFORMATION ConfigInfo,
    _Out_ PBOOLEAN Again)
{
    PNVME_CONTROLLER_EXTENSION Extension;
    PCI_COMMON_CONFIG PciConfig;
    ULONG BytesRead;

    UNREFERENCED_PARAMETER(HwContext);
    UNREFERENCED_PARAMETER(BusInformation);
    UNREFERENCED_PARAMETER(ArgumentString);

    if (Again)
        *Again = FALSE;

    if (!DeviceExtension || !ConfigInfo)
        return SP_RETURN_NOT_FOUND;

    Extension = (PNVME_CONTROLLER_EXTENSION)DeviceExtension;
    RtlZeroMemory(Extension, sizeof(*Extension));

    RtlZeroMemory(&PciConfig, sizeof(PciConfig));
    BytesRead = StorPortGetBusData(DeviceExtension,
                                   PCIConfiguration,
                                   ConfigInfo->SystemIoBusNumber,
                                   ConfigInfo->SlotNumber,
                                   &PciConfig,
                                   sizeof(PciConfig));
    if (BytesRead < FIELD_OFFSET(PCI_COMMON_CONFIG, u.type0.BaseAddresses) +
                    sizeof(PciConfig.u.type0.BaseAddresses))
    {
        return SP_RETURN_NOT_FOUND;
    }

    if (!NvmeIsCompatibleController(&PciConfig))
        return SP_RETURN_NOT_FOUND;

    Extension->SystemIoBusNumber = ConfigInfo->SystemIoBusNumber;
    Extension->SlotNumber = ConfigInfo->SlotNumber;
    Extension->VendorId = PciConfig.VendorID;
    Extension->DeviceId = PciConfig.DeviceID;
    Extension->RevisionId = PciConfig.RevisionID;
    Extension->RegistersLength = NVME_MIN_REGISTER_WINDOW;
    Extension->ExperimentalPathEnabled = NVME_ENABLE_EXPERIMENTAL != 0;

    if (!NvmeGetRegisterBar(&PciConfig,
                            &Extension->RegistersPhysicalAddress) ||
        !NvmePrepareDiscoveryState(Extension))
    {
        return SP_RETURN_BAD_CONFIG;
    }

#if !NVME_ENABLE_EXPERIMENTAL
    /* The safe default does not bind an incomplete adapter. */
    return SP_RETURN_NOT_FOUND;
#else
    ConfigInfo->Master = TRUE;
#ifdef SCSI_DMA64_MINIPORT_FULL64BIT_SUPPORTED
    ConfigInfo->Dma64BitAddresses = SCSI_DMA64_MINIPORT_FULL64BIT_SUPPORTED;
#else
    /* This SDK exposes the legacy 64-bit miniport capability bit only. */
    ConfigInfo->Dma64BitAddresses = SCSI_DMA64_MINIPORT_SUPPORTED;
#endif
    Extension->Registers = StorPortGetDeviceBase(DeviceExtension,
                                                 PCIBus,
                                                 Extension->SystemIoBusNumber,
                                                 Extension->RegistersPhysicalAddress,
                                                 Extension->RegistersLength,
                                                 FALSE);
    if (!Extension->Registers)
        return SP_RETURN_BAD_CONFIG;

    Extension->RegistersMapped = TRUE;
    Extension->ControllerState = NvmeControllerStateRegistersMapped;
    if (!NvmeCaptureRegisterSnapshot(Extension) ||
        !NvmePrepareAdminQueues(Extension, ConfigInfo))
    {
        Extension->ControllerState = NvmeControllerStateFailed;
        return SP_RETURN_BAD_CONFIG;
    }

    return SP_RETURN_FOUND;
#endif
}

BOOLEAN
NTAPI
NvmeHwInitialize(
    _In_ PVOID DeviceExtension)
{
    PNVME_CONTROLLER_EXTENSION Extension;

    Extension = (PNVME_CONTROLLER_EXTENSION)DeviceExtension;
    if (!Extension || !Extension->ExperimentalPathEnabled ||
        Extension->ControllerState != NvmeControllerStateAdminQueuePrepared)
    {
        return FALSE;
    }

#if NVME_ENABLE_EXPERIMENTAL
    /* This is the only path allowed to write AQA/ASQ/ACQ and CC.EN. */
    if (!NvmeEnableController(Extension) || !NvmeSubmitIdentify(Extension))
    {
        Extension->ControllerState = NvmeControllerStateFailed;
        return FALSE;
    }

    return TRUE;
#else
    return FALSE;
#endif
}

BOOLEAN
NTAPI
NvmeHwStartIo(
    _In_ PVOID DeviceExtension,
    _In_ PSCSI_REQUEST_BLOCK Srb)
{
    PNVME_CONTROLLER_EXTENSION Extension;

    Extension = (PNVME_CONTROLLER_EXTENSION)DeviceExtension;
    if (!Extension || !Srb)
        return FALSE;

    /* Admin-only mode must never claim a Read/Write SRB as successful. */
    Srb->SrbStatus = SRB_STATUS_INVALID_REQUEST;
    StorPortNotification(RequestComplete, Extension, Srb);
    return TRUE;
}

BOOLEAN
NTAPI
NvmeHwInterrupt(
    _In_ PVOID DeviceExtension)
{
    UNREFERENCED_PARAMETER(DeviceExtension);

    /* Admin Identify is polled until a tested interrupt backend exists. */
    return FALSE;
}

BOOLEAN
NTAPI
NvmeHwResetBus(
    _In_ PVOID DeviceExtension,
    _In_ ULONG PathId)
{
    UNREFERENCED_PARAMETER(DeviceExtension);
    UNREFERENCED_PARAMETER(PathId);

    /* Reset/recovery ownership is not safe to claim yet. */
    return FALSE;
}

ULONG
NTAPI
DriverEntry(
    _In_ PVOID DriverObject,
    _In_ PVOID RegistryPath)
{
    HW_INITIALIZATION_DATA HwInitializationData;

    RtlZeroMemory(&HwInitializationData, sizeof(HwInitializationData));

    HwInitializationData.HwInitializationDataSize = sizeof(HwInitializationData);
    HwInitializationData.AdapterInterfaceType = PCIBus;
    HwInitializationData.HwInitialize = NvmeHwInitialize;
    HwInitializationData.HwStartIo = NvmeHwStartIo;
    HwInitializationData.HwInterrupt = NvmeHwInterrupt;
    HwInitializationData.HwFindAdapter = NvmeHwFindAdapter;
    HwInitializationData.HwResetBus = NvmeHwResetBus;
    HwInitializationData.DeviceExtensionSize = sizeof(NVME_CONTROLLER_EXTENSION);
    HwInitializationData.NumberOfAccessRanges = 1;
    HwInitializationData.NeedPhysicalAddresses = TRUE;
    HwInitializationData.TaggedQueuing = TRUE;
    HwInitializationData.MultipleRequestPerLu = TRUE;
    HwInitializationData.MapBuffers = STOR_MAP_NON_READ_WRITE_BUFFERS;

    return StorPortInitialize(DriverObject,
                              RegistryPath,
                              &HwInitializationData,
                              NULL);
}
