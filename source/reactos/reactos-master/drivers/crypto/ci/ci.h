/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

#pragma once

#include <ntddk.h>
#include <ntimage.h>

/*
 * Structural image validation only.
 *
 * This boundary checks that a buffer contains a bounded PE32+ AMD64 image
 * header. It does not verify Authenticode, catalog signatures, or trust
 * policy; those require a certificate chain and a policy engine that are not
 * yet connected to the ReactOS image loader.
 */
NTSTATUS
NTAPI
CiValidateImageHeader(
    _In_reads_bytes_(ImageSize) PVOID ImageBase,
    _In_ ULONG ImageSize);
