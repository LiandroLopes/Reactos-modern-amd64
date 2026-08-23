/*
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical ReactOS HID parser and class-driver credits are preserved.
 */

#ifndef REACTOS_RELEASE30_HIDI2C_CONTRACT_H
#define REACTOS_RELEASE30_HIDI2C_CONTRACT_H

#include <ntddk.h>
#include <hidport.h>

#define HIDI2C_RELEASE30_MAX_DESCRIPTOR_LENGTH 4096U
#define HIDI2C_RELEASE30_MAX_REPORT_LENGTH 4096U
#define HIDI2C_RELEASE30_MIN_REGISTER_LENGTH 2U

#include <pshpack1.h>
typedef struct _HIDI2C_DESCRIPTOR
{
    USHORT Length;
    USHORT BcdVersion;
    USHORT ReportDescriptorLength;
    USHORT ReportDescriptorRegister;
    USHORT InputRegister;
    USHORT MaxInputLength;
    USHORT OutputRegister;
    USHORT MaxOutputLength;
    USHORT CommandRegister;
    USHORT DataRegister;
    USHORT VendorId;
    USHORT ProductId;
    USHORT VersionId;
} HIDI2C_DESCRIPTOR, *PHIDI2C_DESCRIPTOR;
#include <poppack.h>

typedef struct _HIDI2C_REPORT_BUFFER
{
    ULONG Capacity;
    ULONG Length;
    UCHAR Data[1];
} HIDI2C_REPORT_BUFFER, *PHIDI2C_REPORT_BUFFER;

typedef enum _HIDI2C_TRANSPORT_STATE
{
    Hidi2cTransportUninitialized = 0,
    Hidi2cTransportProbing,
    Hidi2cTransportReady,
    Hidi2cTransportFailed,
    Hidi2cTransportStopped
} HIDI2C_TRANSPORT_STATE;

static __inline BOOLEAN
Hidi2cRelease30DescriptorIsValid(const HIDI2C_DESCRIPTOR *Descriptor,
                                 ULONG BufferLength)
{
    if (!Descriptor || BufferLength < HIDI2C_RELEASE30_MIN_REGISTER_LENGTH)
        return FALSE;

    if (Descriptor->Length < sizeof(HIDI2C_DESCRIPTOR) ||
        Descriptor->Length > BufferLength ||
        Descriptor->Length > HIDI2C_RELEASE30_MAX_DESCRIPTOR_LENGTH)
        return FALSE;

    if (Descriptor->ReportDescriptorLength == 0 ||
        Descriptor->ReportDescriptorLength > HIDI2C_RELEASE30_MAX_DESCRIPTOR_LENGTH ||
        Descriptor->MaxInputLength > HIDI2C_RELEASE30_MAX_REPORT_LENGTH ||
        Descriptor->MaxOutputLength > HIDI2C_RELEASE30_MAX_REPORT_LENGTH)
        return FALSE;

    if (Descriptor->InputRegister == 0 || Descriptor->CommandRegister == 0)
        return FALSE;

    return TRUE;
}

static __inline BOOLEAN
Hidi2cRelease30ReportFits(const HIDI2C_REPORT_BUFFER *Buffer,
                          ULONG BufferLength)
{
    if (!Buffer || BufferLength < FIELD_OFFSET(HIDI2C_REPORT_BUFFER, Data))
        return FALSE;

    if (Buffer->Capacity > HIDI2C_RELEASE30_MAX_REPORT_LENGTH ||
        Buffer->Length > Buffer->Capacity ||
        Buffer->Length > BufferLength - FIELD_OFFSET(HIDI2C_REPORT_BUFFER, Data))
        return FALSE;

    return TRUE;
}

#endif /* REACTOS_RELEASE30_HIDI2C_CONTRACT_H */
