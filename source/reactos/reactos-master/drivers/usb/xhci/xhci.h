/*
 * PROJECT:     ReactOS USB xHCI scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Validated xHCI capability and ring contracts
 * UPDATE PROVENANCE: Liandro Lopes
 *
 * This module is deliberately not a functional host controller driver yet.
 * USB 2.0 remains the production fallback until endpoint rings, event rings,
 * DMA isolation, and the USBPORT contract are implemented and tested.
 */
#pragma once

#include <ntddk.h>

#define XHCI_PCI_BASE_CLASS             0x0C
#define XHCI_PCI_SUBCLASS_USB           0x03
#define XHCI_PCI_PROGIF                 0x30

#define XHCI_CAPLENGTH_MASK             0xFF
#define XHCI_HCSPARAMS1_MAXSLOTS_MASK  0x000000FF
#define XHCI_HCSPARAMS1_MAXINTR_MASK   0x0007FF00
#define XHCI_HCSPARAMS1_MAXPORTS_MASK  0xFF000000
#define XHCI_HCCPARAMS1_AC64            0x00000001
#define XHCI_HCCPARAMS1_CSZ             0x00000002
#define XHCI_HCCPARAMS1_XECP_MASK       0xFFFF0000
#define XHCI_HCSPARAMS2_MAXSCRATCH_MASK 0x03E00000
#define XHCI_HCSPARAMS2_MAXSCRATCH_SHIFT 21

#define XHCI_CAPABILITY_MIN_LENGTH      0x20
#define XHCI_DOORBELL_ALIGNMENT         4
#define XHCI_RUNTIME_ALIGNMENT          0x20
#define XHCI_TRB_SIZE                   16
#define XHCI_TRB_ALIGNMENT              16
#define XHCI_MAX_RING_TRBS              4096
#define XHCI_PAGE_SIZE                  4096

/* Operational register offsets relative to CAPLENGTH. */
#define XHCI_OP_USBCMD                  0x00
#define XHCI_OP_USBSTS                  0x04
#define XHCI_OP_PAGESIZE                0x08
#define XHCI_OP_DNCTRL                  0x14
#define XHCI_OP_CRCR                    0x18
#define XHCI_OP_DCBAAP                  0x30
#define XHCI_OP_CONFIG                  0x38

/* USB Attached SCSI Protocol (UASP) stream/command identifiers. */
#define XHCI_UASP_COMMAND_PIPE          0x01
#define XHCI_UASP_STATUS_PIPE           0x02
#define XHCI_UASP_DATA_IN_PIPE          0x03
#define XHCI_UASP_DATA_OUT_PIPE         0x04

typedef struct _XHCI_CAPABILITY_REGISTERS
{
    UCHAR CapabilityLength;
    UCHAR Reserved;
    USHORT InterfaceVersion;
    ULONG HcStructuralParameters1;
    ULONG HcStructuralParameters2;
    ULONG HcStructuralParameters3;
    ULONG HcCapabilityParameters1;
    ULONG DoorbellOffset;
    ULONG RuntimeRegisterSpaceOffset;
    ULONG HcCapabilityParameters2;
} XHCI_CAPABILITY_REGISTERS, *PXHCI_CAPABILITY_REGISTERS;

typedef struct _XHCI_TRB
{
    ULONG ParameterLow;
    ULONG ParameterHigh;
    ULONG Status;
    ULONG Control;
} XHCI_TRB, *PXHCI_TRB;

typedef struct _XHCI_RING_CONTRACT
{
    PHYSICAL_ADDRESS PhysicalAddress;
    ULONG Length;
    ULONG EntryCount;
    UCHAR CycleState;
    BOOLEAN DmaReady;
} XHCI_RING_CONTRACT, *PXHCI_RING_CONTRACT;

typedef struct _XHCI_SCAFFOLD_STATE
{
    PHYSICAL_ADDRESS RegisterBase;
    ULONG RegisterLength;
    ULONG CapabilityLength;
    USHORT InterfaceVersion;
    ULONG HcStructuralParameters1;
    ULONG HcStructuralParameters2;
    ULONG HcStructuralParameters3;
    ULONG HcCapabilityParameters1;
    ULONG DoorbellOffset;
    ULONG RuntimeRegisterSpaceOffset;
    UCHAR MaxSlots;
    USHORT MaxInterrupters;
    UCHAR MaxPorts;
    UCHAR MaxScratchpadBuffers;
    BOOLEAN Controller64Bit;
    BOOLEAN ContextSize64;
    BOOLEAN UaspAdvertised;
    BOOLEAN Functional;
    BOOLEAN RingsPrepared;
    XHCI_RING_CONTRACT CommandRing;
    XHCI_RING_CONTRACT EventRing;
} XHCI_SCAFFOLD_STATE, *PXHCI_SCAFFOLD_STATE;

NTSTATUS
NTAPI
XhciParseCapabilityRegisters(
    _In_reads_bytes_(RegisterLength) PVOID Registers,
    _In_ ULONG RegisterLength,
    _Out_ PXHCI_SCAFFOLD_STATE State);

BOOLEAN
NTAPI
XhciValidateRingContract(
    _In_ PHYSICAL_ADDRESS PhysicalAddress,
    _In_ ULONG EntryCount,
    _Out_ PXHCI_RING_CONTRACT Ring);

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD XhciUnload;
