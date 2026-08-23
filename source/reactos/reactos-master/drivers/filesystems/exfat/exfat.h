/*
 * Release 3.0 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical ReactOS credits are preserved in surrounding filesystem code.
 */

#ifndef REACTOS_EXFAT_RELEASE30_H
#define REACTOS_EXFAT_RELEASE30_H

#include <ntifs.h>

#define EXFAT_RELEASE30_SIGNATURE 0x54414658U /* 'XFAT' */
#define EXFAT_RELEASE30_BOOT_SIGNATURE 0xAA55U
#define EXFAT_RELEASE30_MAX_SECTOR_SIZE 4096U
#define EXFAT_RELEASE30_MIN_SECTOR_SIZE 512U
#define EXFAT_RELEASE30_MAX_NAME_LENGTH 255U

#define EXFAT_ENTRY_UNUSED 0x00U
#define EXFAT_ENTRY_END 0x00U
#define EXFAT_ENTRY_BITMAP 0x81U
#define EXFAT_ENTRY_UPCASE 0x82U
#define EXFAT_ENTRY_VOLUME_LABEL 0x83U
#define EXFAT_ENTRY_FILE 0x85U
#define EXFAT_ENTRY_STREAM 0xC0U
#define EXFAT_ENTRY_NAME 0xC1U

#include <pshpack1.h>
typedef struct _EXFAT_BOOT_SECTOR
{
    UCHAR JumpBoot[3];
    UCHAR FileSystemName[8];
    UCHAR MustBeZero[53];
    ULONGLONG PartitionOffset;
    ULONGLONG VolumeLength;
    ULONG FatOffset;
    ULONG FatLength;
    ULONG ClusterHeapOffset;
    ULONG ClusterCount;
    ULONG FirstClusterOfRootDirectory;
    ULONG VolumeSerialNumber;
    USHORT FileSystemRevision;
    USHORT VolumeFlags;
    UCHAR BytesPerSectorShift;
    UCHAR SectorsPerClusterShift;
    UCHAR NumberOfFats;
    UCHAR DriveSelect;
    UCHAR PercentInUse;
    UCHAR Reserved[7];
    UCHAR BootCode[390];
    USHORT BootSignature;
} EXFAT_BOOT_SECTOR, *PEXFAT_BOOT_SECTOR;
#include <poppack.h>

/* The implementation must validate every byte range before using these fields. */
typedef struct _EXFAT_VOLUME_CONTRACT
{
    ULONG BytesPerSector;
    ULONG SectorsPerCluster;
    ULONGLONG PartitionOffset;
    ULONGLONG VolumeLength;
    ULONG FatOffset;
    ULONG FatLength;
    ULONG ClusterHeapOffset;
    ULONG ClusterCount;
    ULONG RootDirectoryCluster;
    BOOLEAN ReadOnly;
    BOOLEAN Mounted;
} EXFAT_VOLUME_CONTRACT, *PEXFAT_VOLUME_CONTRACT;

typedef enum _EXFAT_MOUNT_STATE
{
    ExfatMountUninitialized = 0,
    ExfatMountValidated,
    ExfatMountReadOnly,
    ExfatMountRejected
} EXFAT_MOUNT_STATE;

static __inline BOOLEAN
ExfatRelease30IsPowerOfTwo(ULONG Value)
{
    return Value >= EXFAT_RELEASE30_MIN_SECTOR_SIZE &&
           Value <= EXFAT_RELEASE30_MAX_SECTOR_SIZE &&
           (Value & (Value - 1U)) == 0;
}

#endif /* REACTOS_EXFAT_RELEASE30_H */
