/*
 * PROJECT:     ReactOS Kernel
 * FILE:        ntoskrnl/include/internal/perf.h
 * PURPOSE:     Kernel performance counter snapshot contract
 *
 * Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical upstream credits remain in the files that provide the source data.
 */

#ifndef _NTOSKRNL_INTERNAL_PERF_H_
#define _NTOSKRNL_INTERNAL_PERF_H_

#define EX_KERNEL_PERF_COUNTERS_VERSION 1

typedef struct _EX_KERNEL_PERF_PROCESSOR
{
    LARGE_INTEGER IdleTime;
    LARGE_INTEGER KernelTime;
    LARGE_INTEGER UserTime;
    LARGE_INTEGER DpcTime;
    LARGE_INTEGER InterruptTime;
    ULONG InterruptCount;
    ULONG Reserved;
} EX_KERNEL_PERF_PROCESSOR, *PEX_KERNEL_PERF_PROCESSOR;

typedef struct _EX_KERNEL_PERF_COUNTERS
{
    ULONG Size;
    ULONG Version;
    ULONG ProcessorCount;
    ULONG Reserved;
    LARGE_INTEGER IoReadTransferCount;
    LARGE_INTEGER IoWriteTransferCount;
    LARGE_INTEGER IoOtherTransferCount;
    ULONG IoReadOperationCount;
    ULONG IoWriteOperationCount;
    ULONG IoOtherOperationCount;
    ULONG AvailablePages;
    ULONG PagedPoolPages;
    ULONG NonPagedPoolPages;
    ULONG PagedPoolAllocs;
    ULONG PagedPoolFrees;
    ULONG NonPagedPoolAllocs;
    ULONG NonPagedPoolFrees;
    EX_KERNEL_PERF_PROCESSOR Processor[ANYSIZE_ARRAY];
} EX_KERNEL_PERF_COUNTERS, *PEX_KERNEL_PERF_COUNTERS;

NTSTATUS
NTAPI
ExQueryKernelPerformanceCounters(
    _Out_writes_bytes_to_(BufferSize, *ReturnLength) PVOID Buffer,
    _In_ ULONG BufferSize,
    _Out_ PULONG ReturnLength);

#endif /* _NTOSKRNL_INTERNAL_PERF_H_ */
