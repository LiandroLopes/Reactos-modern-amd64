/*
 * PROJECT:     ReactOS NVMe StorPort miniport scaffold
 * LICENSE:     GPL-2.0+ (https://spdx.org/licenses/GPL-2.0+)
 * PURPOSE:     Safe PCI/NVMe discovery contract and controlled Admin path
 * UPDATE PROVENANCE: Liandro Lopes
 */

#ifndef _REACTOS_NVME_H_
#define _REACTOS_NVME_H_

#include <ntddk.h>

/* StorPort miniports import the port driver's WDK contract. */
#define _STORPORT_
#include <storport.h>
#include <ntddscsi.h>

#define NVME_PCI_BASE_CLASS_STORAGE       0x01
#define NVME_PCI_SUBCLASS_NVM              0x08
#define NVME_PCI_PROGIF_NVM_EXPRESS        0x02

#define NVME_REG_CAP                        0x0000
#define NVME_REG_VS                         0x0008
#define NVME_REG_INTMS                      0x000C
#define NVME_REG_INTMC                      0x0010
#define NVME_REG_CC                         0x0014
#define NVME_REG_CSTS                       0x001C
#define NVME_REG_NSSR                       0x0020
#define NVME_REG_AQA                        0x0024
#define NVME_REG_ASQ                        0x0028
#define NVME_REG_ACQ                        0x0030
#define NVME_REG_DOORBELL_BASE              0x1000
#define NVME_REG_ADMIN_SQ_DOORBELL          NVME_REG_DOORBELL_BASE
#define NVME_REG_ADMIN_CQ_DOORBELL          (NVME_REG_DOORBELL_BASE + 4)
#define NVME_MIN_REGISTER_WINDOW            (NVME_REG_DOORBELL_BASE + 8)

#define NVME_CSTS_RDY                       0x00000001UL
#define NVME_CSTS_CFS                       0x00000002UL
#define NVME_CC_ENABLE                      0x00000001UL
#define NVME_CC_SHN_MASK                    0x0000C000UL
#define NVME_CC_IOSQES                      (6UL << 16)
#define NVME_CC_IOCQES                      (4UL << 20)

#define NVME_ADMIN_OPCODE_DELETE_SQ         0x00
#define NVME_ADMIN_OPCODE_CREATE_SQ         0x01
#define NVME_ADMIN_OPCODE_GET_LOG_PAGE      0x02
#define NVME_ADMIN_OPCODE_DELETE_CQ         0x04
#define NVME_ADMIN_OPCODE_CREATE_CQ         0x05
#define NVME_ADMIN_OPCODE_IDENTIFY          0x06
#define NVME_ADMIN_OPCODE_ABORT             0x08
#define NVME_ADMIN_OPCODE_SET_FEATURES      0x09
#define NVME_ADMIN_OPCODE_GET_FEATURES      0x0A

#define NVME_IDENTIFY_CONTROLLER_CNS        0x01
#define NVME_ADMIN_SUBMISSION_ENTRY_SIZE    64UL
#define NVME_ADMIN_COMPLETION_ENTRY_SIZE    16UL
#define NVME_IDENTIFY_CONTROLLER_SIZE       PAGE_SIZE
#define NVME_DEFAULT_ADMIN_QUEUE_ENTRIES    32UL
#define NVME_MIN_QUEUE_ENTRIES              2UL
#define NVME_MAX_ADMIN_QUEUE_ENTRIES        0x1000UL
#define NVME_QUEUE_ALIGNMENT                PAGE_SIZE
#define NVME_ADMIN_TIMEOUT_US              5000000UL

/*
 * These states describe readiness.  State transitions that write controller
 * registers only occur in the explicit experimental build path.
 */
typedef enum _NVME_CONTROLLER_STATE
{
    NvmeControllerStateReset = 0,
    NvmeControllerStateDiscovered,
    NvmeControllerStateRegistersMapped,
    NvmeControllerStateAdminQueuePrepared,
    NvmeControllerStateControllerEnabled,
    NvmeControllerStateIoQueuesReady,
    NvmeControllerStateOperational,
    NvmeControllerStateFailed
} NVME_CONTROLLER_STATE;

typedef struct _NVME_QUEUE_LAYOUT
{
    PVOID VirtualAddress;
    PHYSICAL_ADDRESS PhysicalAddress;
    ULONG Length;
    ULONG EntryCount;
    ULONG EntrySize;
    ULONG Head;
    ULONG Tail;
    UCHAR Phase;
    BOOLEAN DmaReady;
} NVME_QUEUE_LAYOUT, *PNVME_QUEUE_LAYOUT;

typedef struct _NVME_REGISTER_SNAPSHOT
{
    ULONGLONG Capabilities;
    ULONG Version;
    ULONG Control;
    ULONG Status;
    ULONG AdminQueueAttributes;
    PHYSICAL_ADDRESS AdminSubmissionQueue;
    PHYSICAL_ADDRESS AdminCompletionQueue;
} NVME_REGISTER_SNAPSHOT, *PNVME_REGISTER_SNAPSHOT;

/* NVMe command and completion entries are exactly 64 and 16 bytes. */
typedef struct _NVME_COMMAND
{
    ULONG Dword0;
    ULONG Dword1;
    ULONG Dword2;
    ULONG Dword3;
    ULONGLONG Metadata;
    ULONGLONG Prp1;
    ULONGLONG Prp2;
    ULONG Cdw10;
    ULONG Cdw11;
    ULONG Cdw12;
    ULONG Cdw13;
    ULONG Cdw14;
    ULONG Cdw15;
} NVME_COMMAND, *PNVME_COMMAND;

typedef struct _NVME_COMPLETION
{
    ULONG Dword0;
    ULONG Dword1;
    ULONG Dword2;
    ULONG Dword3;
} NVME_COMPLETION, *PNVME_COMPLETION;

/*
 * NVMe CAP is kept as a scalar deliberately.  It avoids compiler-dependent
 * bitfield packing in the discovery and Admin paths and preserves all 64 bits.
 */
typedef struct _NVME_CONTROLLER_EXTENSION
{
    ULONG SystemIoBusNumber;
    ULONG SlotNumber;
    USHORT VendorId;
    USHORT DeviceId;
    UCHAR RevisionId;
    UCHAR DoorbellStride;
    USHORT MaximumQueueEntries;
    ULONG RegistersLength;
    PHYSICAL_ADDRESS RegistersPhysicalAddress;
    ULONGLONG Capabilities;
    ULONG Version;
    ULONG DoorbellStrideBytes;
    NVME_CONTROLLER_STATE ControllerState;
    NVME_REGISTER_SNAPSHOT RegisterSnapshot;
    NVME_QUEUE_LAYOUT AdminSubmissionQueue;
    NVME_QUEUE_LAYOUT AdminCompletionQueue;
    PVOID Registers;
    PVOID UncachedExtension;
    ULONG UncachedExtensionLength;
    PVOID IdentifyBuffer;
    PHYSICAL_ADDRESS IdentifyPhysicalAddress;
    BOOLEAN IdentifySubmitted;
    BOOLEAN IdentifyCompleted;
    USHORT LastAdminCommandId;
    USHORT LastCompletionStatus;
    BOOLEAN RegistersMapped;
    BOOLEAN AdminQueueReady;
    BOOLEAN IoQueuesReady;
    BOOLEAN ExperimentalPathEnabled;
} NVME_CONTROLLER_EXTENSION, *PNVME_CONTROLLER_EXTENSION;

ULONG
NTAPI
NvmeHwFindAdapter(
    _In_ PVOID DeviceExtension,
    _In_ PVOID HwContext,
    _In_ PVOID BusInformation,
    _In_ PCHAR ArgumentString,
    _Inout_ PPORT_CONFIGURATION_INFORMATION ConfigInfo,
    _Out_ PBOOLEAN Again);

BOOLEAN
NTAPI
NvmeHwInitialize(
    _In_ PVOID DeviceExtension);

BOOLEAN
NTAPI
NvmeHwStartIo(
    _In_ PVOID DeviceExtension,
    _In_ PSCSI_REQUEST_BLOCK Srb);

BOOLEAN
NTAPI
NvmeHwInterrupt(
    _In_ PVOID DeviceExtension);

BOOLEAN
NTAPI
NvmeHwResetBus(
    _In_ PVOID DeviceExtension,
    _In_ ULONG PathId);

#endif /* _REACTOS_NVME_H_ */
