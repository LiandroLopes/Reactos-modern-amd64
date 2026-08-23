/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Bluetooth port scaffold
 * LICENSE:     GPL-2.0-or-later
 * PURPOSE:     Versioned contracts for HCI/L2CAP/SDP layering.
 *
 * The scaffold is intentionally inert until the fbtusb transport contract,
 * asynchronous queues, cancellation, and PnP lifetime rules are complete.
 */
#pragma once

#include <ntddk.h>

#define BTHPORT_HCI_COMMAND 0x01
#define BTHPORT_HCI_ACL     0x02
#define BTHPORT_HCI_SCO     0x03
#define BTHPORT_HCI_EVENT   0x04

#define BTHPORT_L2CAP_CID_SIGNALING 0x0001
#define BTHPORT_L2CAP_CID_CONNECTIONLESS 0x0002
#define BTHPORT_L2CAP_CID_ATTRIBUTE 0x0004

#define BTHPORT_L2CAP_CODE_COMMAND_REJECT 0x01
#define BTHPORT_L2CAP_CODE_CONNECTION_REQUEST 0x02
#define BTHPORT_L2CAP_CODE_CONNECTION_RESPONSE 0x03
#define BTHPORT_L2CAP_CODE_CONFIG_REQUEST 0x04
#define BTHPORT_L2CAP_CODE_CONFIG_RESPONSE 0x05
#define BTHPORT_L2CAP_CODE_DISCONNECTION_REQUEST 0x06
#define BTHPORT_L2CAP_CODE_DISCONNECTION_RESPONSE 0x07
#define BTHPORT_L2CAP_CODE_INFORMATION_REQUEST 0x0A
#define BTHPORT_L2CAP_CODE_INFORMATION_RESPONSE 0x0B

typedef struct _BTHPORT_HCI_PACKET
{
    UCHAR Type;
    USHORT Length;
    PUCHAR Payload;
} BTHPORT_HCI_PACKET, *PBTHPORT_HCI_PACKET;

typedef struct _BTHPORT_L2CAP_HEADER
{
    USHORT PayloadLength;
    USHORT ChannelId;
} BTHPORT_L2CAP_HEADER, *PBTHPORT_L2CAP_HEADER;

typedef struct _BTHPORT_L2CAP_SIGNALING_HEADER
{
    UCHAR Code;
    UCHAR Identifier;
    USHORT DataLength;
} BTHPORT_L2CAP_SIGNALING_HEADER, *PBTHPORT_L2CAP_SIGNALING_HEADER;

typedef struct _BTHPORT_SDP_PDU_HEADER
{
    UCHAR PduId;
    ULONG TransactionId;
    USHORT ParameterLength;
} BTHPORT_SDP_PDU_HEADER, *PBTHPORT_SDP_PDU_HEADER;

typedef struct _BTHPORT_ADAPTER_STATE
{
    PDEVICE_OBJECT LowerDeviceObject;
    BOOLEAN Started;
    BOOLEAN TransportReady;
    BOOLEAN L2capReady;
    BOOLEAN SdpReady;
} BTHPORT_ADAPTER_STATE, *PBTHPORT_ADAPTER_STATE;

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD BthPortUnload;
