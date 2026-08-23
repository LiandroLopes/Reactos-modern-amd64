/*
 * PROJECT:     ReactOS Kernel
 * FILE:        ntoskrnl/ex/perf.c
 * PURPOSE:     Bounded kernel performance counter snapshot provider
 *
 * Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical upstream credits remain in the existing system information code.
 */

#include <ntoskrnl.h>
#define NDEBUG
#include <debug.h>

NTSTATUS
NTAPI
ExQueryKernelPerformanceCounters(
    _Out_writes_bytes_to_(BufferSize, *ReturnLength) PVOID Buffer,
    _In_ ULONG BufferSize,
    _Out_ PULONG ReturnLength)
{
    PEX_KERNEL_PERF_COUNTERS Counters;
    ULONG ProcessorCount;
    ULONG RequiredLength;
    ULONG PagedPoolPages;
    ULONG NonPagedPoolPages;
    ULONG PagedPoolAllocs;
    ULONG PagedPoolFrees;
    ULONG PagedPoolLookasideHits;
    ULONG NonPagedPoolAllocs;
    ULONG NonPagedPoolFrees;
    ULONG NonPagedPoolLookasideHits;
    ULONG Index;
    PKPRCB Prcb;
    KIRQL OldIrql;

    if (!Buffer || !ReturnLength)
        return STATUS_INVALID_PARAMETER;

    ProcessorCount = KeNumberProcessors;
    if (ProcessorCount >
        (MAXULONG - FIELD_OFFSET(EX_KERNEL_PERF_COUNTERS, Processor)) /
        sizeof(EX_KERNEL_PERF_PROCESSOR))
    {
        *ReturnLength = 0;
        return STATUS_INTEGER_OVERFLOW;
    }

    RequiredLength = FIELD_OFFSET(EX_KERNEL_PERF_COUNTERS, Processor) +
                     ProcessorCount * sizeof(EX_KERNEL_PERF_PROCESSOR);
    *ReturnLength = RequiredLength;

    if (BufferSize < RequiredLength)
        return STATUS_INFO_LENGTH_MISMATCH;

    Counters = (PEX_KERNEL_PERF_COUNTERS)Buffer;
    RtlZeroMemory(Counters, RequiredLength);
    Counters->Size = RequiredLength;
    Counters->Version = EX_KERNEL_PERF_COUNTERS_VERSION;
    Counters->ProcessorCount = ProcessorCount;

    /* Snapshot the I/O manager counters under their existing lock. */
    KeAcquireSpinLock(&IoStatisticsLock, &OldIrql);
    Counters->IoReadTransferCount = IoReadTransferCount;
    Counters->IoWriteTransferCount = IoWriteTransferCount;
    Counters->IoOtherTransferCount = IoOtherTransferCount;
    Counters->IoReadOperationCount = IoReadOperationCount;
    Counters->IoWriteOperationCount = IoWriteOperationCount;
    Counters->IoOtherOperationCount = IoOtherOperationCount;
    KeReleaseSpinLock(&IoStatisticsLock, OldIrql);

    /* ExQueryPoolUsage is the allocator-owned source of pool counters. */
    ExQueryPoolUsage(&PagedPoolPages,
                     &NonPagedPoolPages,
                     &PagedPoolAllocs,
                     &PagedPoolFrees,
                     &PagedPoolLookasideHits,
                     &NonPagedPoolAllocs,
                     &NonPagedPoolFrees,
                     &NonPagedPoolLookasideHits);
    Counters->PagedPoolPages = PagedPoolPages;
    Counters->NonPagedPoolPages = NonPagedPoolPages;
    Counters->PagedPoolAllocs = PagedPoolAllocs;
    Counters->PagedPoolFrees = PagedPoolFrees;
    Counters->NonPagedPoolAllocs = NonPagedPoolAllocs;
    Counters->NonPagedPoolFrees = NonPagedPoolFrees;

    /* PRCB values are the authoritative per-processor CPU time source. */
    for (Index = 0; Index < ProcessorCount; ++Index)
    {
        Prcb = KiProcessorBlock[Index];
        if (!Prcb)
            continue;

        Counters->Processor[Index].KernelTime.QuadPart =
            (ULONGLONG)Prcb->KernelTime * KeMaximumIncrement;
        Counters->Processor[Index].UserTime.QuadPart =
            (ULONGLONG)Prcb->UserTime * KeMaximumIncrement;
        Counters->Processor[Index].DpcTime.QuadPart =
            (ULONGLONG)Prcb->DpcTime * KeMaximumIncrement;
        Counters->Processor[Index].InterruptTime.QuadPart =
            (ULONGLONG)Prcb->InterruptTime * KeMaximumIncrement;
        Counters->Processor[Index].IdleTime.QuadPart =
            ((ULONGLONG)Prcb->IdleThread->KernelTime +
             (ULONGLONG)Prcb->IdleThread->UserTime) * KeMaximumIncrement;
        Counters->Processor[Index].InterruptCount = Prcb->InterruptCount;
    }

    return STATUS_SUCCESS;
}
