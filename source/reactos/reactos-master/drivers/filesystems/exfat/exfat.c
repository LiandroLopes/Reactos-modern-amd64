/*
 * ReactOS exFAT filesystem boundary.
 *
 * This file intentionally implements recognition and contract validation only.
 * It does not mount, write, journal, or expose fabricated filesystem data.
 *
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 */

#include "exfat.h"

#define NDEBUG
#include <debug.h>

static
NTSTATUS
ExfatCompleteIrp(
    _In_ PIRP Irp,
    _In_ NTSTATUS Status)
{
    if (!Irp)
        return STATUS_INVALID_PARAMETER;

    Irp->IoStatus.Status = Status;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return Status;
}

BOOLEAN
ExfatRelease30ValidateBootSector(
    _In_reads_bytes_(BufferLength) const UCHAR *Buffer,
    _In_ ULONG BufferLength)
{
    EXFAT_BOOT_SECTOR BootSector;
    ULONG BytesPerSector;
    ULONG SectorsPerCluster;
    ULONGLONG ClusterHeapEnd;
    ULONGLONG FatEnd;

    if (!Buffer || BufferLength < sizeof(BootSector))
        return FALSE;

    RtlCopyMemory(&BootSector, Buffer, sizeof(BootSector));

    if (RtlCompareMemory(BootSector.FileSystemName, "EXFAT   ", 8) != 8 ||
        BootSector.BootSignature != EXFAT_RELEASE30_BOOT_SIGNATURE ||
        BootSector.NumberOfFats < 1 || BootSector.NumberOfFats > 2 ||
        BootSector.VolumeLength == 0 || BootSector.ClusterCount == 0 ||
        BootSector.FirstClusterOfRootDirectory < 2)
    {
        return FALSE;
    }

    if (BootSector.BytesPerSectorShift < 9 ||
        BootSector.BytesPerSectorShift > 12 ||
        BootSector.SectorsPerClusterShift > 25)
    {
        return FALSE;
    }

    BytesPerSector = 1UL << BootSector.BytesPerSectorShift;
    SectorsPerCluster = 1UL << BootSector.SectorsPerClusterShift;

    if (!ExfatRelease30IsPowerOfTwo(BytesPerSector) ||
        BootSector.FirstClusterOfRootDirectory > BootSector.ClusterCount + 1)
    {
        return FALSE;
    }

    FatEnd = (ULONGLONG)BootSector.FatOffset + BootSector.FatLength;
    ClusterHeapEnd = (ULONGLONG)BootSector.ClusterHeapOffset +
                     ((ULONGLONG)BootSector.ClusterCount * SectorsPerCluster);

    if (BootSector.FatLength == 0 ||
        FatEnd > BootSector.ClusterHeapOffset ||
        BootSector.ClusterHeapOffset >= BootSector.VolumeLength ||
        ClusterHeapEnd > BootSector.VolumeLength ||
        BootSector.PercentInUse > 100)
    {
        return FALSE;
    }

    return TRUE;
}

NTSTATUS
ExfatRelease30BuildVolumeContract(
    _In_reads_bytes_(BufferLength) const UCHAR *Buffer,
    _In_ ULONG BufferLength,
    _Out_ PEXFAT_VOLUME_CONTRACT Contract)
{
    EXFAT_BOOT_SECTOR BootSector;
    ULONG BytesPerSector;
    ULONG SectorsPerCluster;
    ULONGLONG ClusterHeapEnd;
    ULONGLONG FatEnd;

    if (!Contract)
        return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Contract, sizeof(*Contract));

    if (!Buffer || BufferLength < sizeof(BootSector) ||
        !ExfatRelease30ValidateBootSector(Buffer, BufferLength))
    {
        return STATUS_UNRECOGNIZED_VOLUME;
    }

    RtlCopyMemory(&BootSector, Buffer, sizeof(BootSector));
    BytesPerSector = 1UL << BootSector.BytesPerSectorShift;
    SectorsPerCluster = 1UL << BootSector.SectorsPerClusterShift;
    FatEnd = (ULONGLONG)BootSector.FatOffset + BootSector.FatLength;
    ClusterHeapEnd = (ULONGLONG)BootSector.ClusterHeapOffset +
                     ((ULONGLONG)BootSector.ClusterCount * SectorsPerCluster);

    if (FatEnd > BootSector.ClusterHeapOffset ||
        ClusterHeapEnd > BootSector.VolumeLength)
    {
        return STATUS_FILE_CORRUPT_ERROR;
    }

    Contract->BytesPerSector = BytesPerSector;
    Contract->SectorsPerCluster = SectorsPerCluster;
    Contract->PartitionOffset = BootSector.PartitionOffset;
    Contract->VolumeLength = BootSector.VolumeLength;
    Contract->FatOffset = BootSector.FatOffset;
    Contract->FatLength = BootSector.FatLength;
    Contract->ClusterHeapOffset = BootSector.ClusterHeapOffset;
    Contract->ClusterCount = BootSector.ClusterCount;
    Contract->RootDirectoryCluster = BootSector.FirstClusterOfRootDirectory;
    Contract->ReadOnly = TRUE;
    Contract->Mounted = FALSE;

    return STATUS_SUCCESS;
}

static
NTSTATUS
NTAPI
ExfatDispatch(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp)
{
    UNREFERENCED_PARAMETER(DeviceObject);

    return ExfatCompleteIrp(Irp, STATUS_NOT_SUPPORTED);
}

static
NTSTATUS
NTAPI
ExfatFileSystemControl(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PIRP Irp)
{
    PIO_STACK_LOCATION Stack;

    UNREFERENCED_PARAMETER(DeviceObject);

    if (!Irp)
        return STATUS_INVALID_PARAMETER;

    Stack = IoGetCurrentIrpStackLocation(Irp);
    if (Stack && Stack->MinorFunction == IRP_MN_MOUNT_VOLUME)
    {
        /* Recognition is available to offline callers; mounting is not. */
        return ExfatCompleteIrp(Irp, STATUS_UNRECOGNIZED_VOLUME);
    }

    return ExfatCompleteIrp(Irp, STATUS_INVALID_DEVICE_REQUEST);
}

static
VOID
NTAPI
ExfatUnload(
    _In_ PDRIVER_OBJECT DriverObject)
{
    UNREFERENCED_PARAMETER(DriverObject);
    /* The boundary is not registered in the default boot path. */
}

CODE_SEG("INIT")
NTSTATUS
NTAPI
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath)
{
    UNICODE_STRING DeviceName = RTL_CONSTANT_STRING(L"\\ExFat");
    PDEVICE_OBJECT DeviceObject;
    NTSTATUS Status;
    ULONG Index;

    UNREFERENCED_PARAMETER(RegistryPath);

    if (!DriverObject)
        return STATUS_INVALID_PARAMETER;

    Status = IoCreateDevice(DriverObject,
                            0,
                            &DeviceName,
                            FILE_DEVICE_DISK_FILE_SYSTEM,
                            0,
                            FALSE,
                            &DeviceObject);
    if (!NT_SUCCESS(Status))
        return Status;

    for (Index = 0; Index <= IRP_MJ_MAXIMUM_FUNCTION; ++Index)
        DriverObject->MajorFunction[Index] = ExfatDispatch;

    DriverObject->MajorFunction[IRP_MJ_FILE_SYSTEM_CONTROL] = ExfatFileSystemControl;
    DriverObject->DriverUnload = ExfatUnload;
    DeviceObject->Flags |= DO_DIRECT_IO;
    IoRegisterFileSystem(DeviceObject);
    DeviceObject->Flags &= ~DO_DEVICE_INITIALIZING;

    DPRINT1("exfat.sys Release 3.0 boundary loaded; mount/write support remains disabled\n");
    return STATUS_SUCCESS;
}
