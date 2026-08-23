/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */
/* Release 3.1 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

#include "ci.h"

#define NDEBUG
#include <debug.h>

static NTSTATUS
CiValidatePe32PlusHeader(
    _In_reads_bytes_(ImageSize) PUCHAR ImageBase,
    _In_ ULONG ImageSize)
{
    PIMAGE_DOS_HEADER DosHeader;
    PIMAGE_NT_HEADERS64 NtHeaders;
    ULONG NtOffset;
    ULONG HeaderBytes;
    ULONG SectionBytes;

    if (ImageSize < sizeof(IMAGE_DOS_HEADER))
        return STATUS_INVALID_IMAGE_FORMAT;

    DosHeader = (PIMAGE_DOS_HEADER)ImageBase;
    if (DosHeader->e_magic != IMAGE_DOS_SIGNATURE)
        return STATUS_INVALID_IMAGE_FORMAT;

    NtOffset = (ULONG)DosHeader->e_lfanew;
    if (ImageSize < sizeof(IMAGE_NT_HEADERS64) ||
        NtOffset < sizeof(IMAGE_DOS_HEADER) ||
        NtOffset > ImageSize - sizeof(IMAGE_NT_HEADERS64))
    {
        return STATUS_INVALID_IMAGE_FORMAT;
    }

    NtHeaders = (PIMAGE_NT_HEADERS64)(ImageBase + NtOffset);
    if (NtHeaders->Signature != IMAGE_NT_SIGNATURE ||
        NtHeaders->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        NtHeaders->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
    {
        return STATUS_INVALID_IMAGE_FORMAT;
    }

    if (NtHeaders->FileHeader.NumberOfSections == 0 ||
        NtHeaders->FileHeader.NumberOfSections > 96 ||
        NtHeaders->FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER64))
    {
        return STATUS_INVALID_IMAGE_FORMAT;
    }

    HeaderBytes = FIELD_OFFSET(IMAGE_NT_HEADERS64, OptionalHeader) +
                  NtHeaders->FileHeader.SizeOfOptionalHeader;
    if (HeaderBytes > ImageSize - NtOffset)
        return STATUS_INVALID_IMAGE_FORMAT;

    SectionBytes = (ULONG)NtHeaders->FileHeader.NumberOfSections * sizeof(IMAGE_SECTION_HEADER);
    if (SectionBytes > ImageSize - NtOffset - HeaderBytes)
        return STATUS_INVALID_IMAGE_FORMAT;

    if (NtHeaders->OptionalHeader.SizeOfHeaders <
        NtOffset + HeaderBytes + SectionBytes ||
        NtHeaders->OptionalHeader.SizeOfHeaders > ImageSize ||
        NtHeaders->OptionalHeader.SizeOfImage == 0 ||
        NtHeaders->OptionalHeader.SizeOfImage < NtHeaders->OptionalHeader.SizeOfHeaders)
    {
        return STATUS_INVALID_IMAGE_FORMAT;
    }

    /* Validate every section's raw-file and virtual-image ranges. */
    {
        USHORT i;
        PIMAGE_SECTION_HEADER Section;

        Section = (PIMAGE_SECTION_HEADER)(ImageBase + NtOffset + HeaderBytes);
        for (i = 0; i < NtHeaders->FileHeader.NumberOfSections; ++i, ++Section)
        {
            ULONG VirtualSize = Section->Misc.VirtualSize;
            ULONG VirtualAddress = Section->VirtualAddress;
            ULONG RawOffset = Section->PointerToRawData;
            ULONG RawSize = Section->SizeOfRawData;

            if (RawOffset > ImageSize || RawSize > ImageSize - RawOffset)
                return STATUS_INVALID_IMAGE_FORMAT;

            if (VirtualAddress > NtHeaders->OptionalHeader.SizeOfImage ||
                VirtualSize > NtHeaders->OptionalHeader.SizeOfImage - VirtualAddress)
            {
                return STATUS_INVALID_IMAGE_FORMAT;
            }
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS
NTAPI
CiValidateImageHeader(
    _In_reads_bytes_(ImageSize) PVOID ImageBase,
    _In_ ULONG ImageSize)
{
    if (ImageBase == NULL || ImageSize == 0)
        return STATUS_INVALID_PARAMETER;

    return CiValidatePe32PlusHeader((PUCHAR)ImageBase, ImageSize);
}

NTSTATUS
NTAPI
DriverEntry(
    _In_ PDRIVER_OBJECT DriverObject,
    _In_ PUNICODE_STRING RegistryPath)
{
    UNREFERENCED_PARAMETER(DriverObject);
    UNREFERENCED_PARAMETER(RegistryPath);

    /* The image loader does not call this boundary yet. Do not claim trust. */
    return STATUS_NOT_SUPPORTED;
}
