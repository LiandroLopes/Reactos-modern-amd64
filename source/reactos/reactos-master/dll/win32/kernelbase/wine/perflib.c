/*
 * PROJECT:     ReactOS KernelBase
 * FILE:        dll/win32/kernelbase/wine/perflib.c
 * PURPOSE:     Bounded live Perflib query/provider implementation
 *
 * Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>.
 * Historical upstream credits remain in the original Wine-derived code.
 */

#define COBJMACROS

#include "ntstatus.h"
#define WIN32_NO_STATUS
#include "windows.h"
#include "perflib.h"
#include "winternl.h"

#include "wine/debug.h"
#include "kernelbase.h"
#include "wine/heap.h"
#include "wine/list.h"

#ifndef NT_SUCCESS
#define NT_SUCCESS(status) ((NTSTATUS)(status) >= 0)
#endif

WINE_DEFAULT_DEBUG_CHANNEL(kernelbase);

struct counterset_template
{
    PERF_COUNTERSET_INFO counterset;
    PERF_COUNTER_INFO counter[1];
};

struct counterset_instance
{
    struct list entry;
    struct counterset_template *template;
    PERF_COUNTERSET_INSTANCE instance;
};

#define PERF_PROVIDER_MAGIC 0x50524650

struct perf_provider
{
    struct list entry;
    ULONG magic;
    GUID guid;
    PERFLIBREQUEST callback;
    struct counterset_template **countersets;
    unsigned int counterset_count;

    struct list instance_list;
};

static struct list perf_provider_list = LIST_INIT(perf_provider_list);

static struct perf_provider *perf_provider_from_handle(HANDLE handle)
{
    struct perf_provider *prov;

    LIST_FOR_EACH_ENTRY(prov, &perf_provider_list, struct perf_provider, entry)
        if ((HANDLE)prov == handle && prov->magic == PERF_PROVIDER_MAGIC)
            return prov;

    return NULL;
}

static struct counterset_instance *perf_instance_from_handle(struct perf_provider *prov,
                                                              PERF_COUNTERSET_INSTANCE *block)
{
    struct counterset_instance *inst;

    if (!prov || !block)
        return NULL;

    LIST_FOR_EACH_ENTRY(inst, &prov->instance_list, struct counterset_instance, entry)
        if (&inst->instance == block)
            return inst;

    return NULL;
}

struct perf_query
{
    struct list entry;
    ULONG magic;
    ULONG processor_count;
    ULONG *counter_ids;
    ULONG counter_count;
    ULONGLONG *last_idle;
    ULONGLONG *last_total;
    BOOL have_sample;
};

#define PERF_QUERY_MAGIC 0x51524650

static struct list perf_query_list = LIST_INIT(perf_query_list);

/***********************************************************************
 *           PerfCreateInstance   (KERNELBASE.@)
 */
#ifdef __REACTOS__
PERF_COUNTERSET_INSTANCE * WINAPI PerfCreateInstance( HANDLE handle, const GUID *guid,
                                                     const WCHAR *name, ULONG id )
#else
PERF_COUNTERSET_INSTANCE WINAPI *PerfCreateInstance( HANDLE handle, const GUID *guid,
                                                     const WCHAR *name, ULONG id )
#endif
{
    struct perf_provider *prov = perf_provider_from_handle( handle );
    struct counterset_template *template;
    struct counterset_instance *inst;
    unsigned int i;
    SIZE_T name_size, counter_bytes, allocation_size;
    ULONG size;

    FIXME( "handle %p, guid %s, name %s, id %lu semi-stub.\n", handle, debugstr_guid(guid), debugstr_w(name), id );

    if (!prov || !guid || !name)
    {
        SetLastError( ERROR_INVALID_PARAMETER );
        return NULL;
    }

    for (i = 0; i < prov->counterset_count; ++i)
        if (IsEqualGUID(guid, &prov->countersets[i]->counterset.CounterSetGuid)) break;

    if (i == prov->counterset_count)
    {
        SetLastError( ERROR_NOT_FOUND );
        return NULL;
    }

    template = prov->countersets[i];

    LIST_FOR_EACH_ENTRY(inst, &prov->instance_list, struct counterset_instance, entry)
    {
        if (inst->template == template && inst->instance.InstanceId == id)
        {
            SetLastError( ERROR_ALREADY_EXISTS );
            return NULL;
        }
    }

    name_size = ((SIZE_T)lstrlenW( name ) + 1) * sizeof(WCHAR);
    if (name_size > (SIZE_T)-1 - sizeof(PERF_COUNTERSET_INSTANCE) - 7)
    {
        SetLastError( ERROR_NOT_ENOUGH_MEMORY );
        return NULL;
    }

    counter_bytes = (SIZE_T)template->counterset.NumCounters * sizeof(UINT64);
    if (counter_bytes > (SIZE_T)-1 - sizeof(PERF_COUNTERSET_INSTANCE) - name_size - 7)
    {
        SetLastError( ERROR_NOT_ENOUGH_MEMORY );
        return NULL;
    }

    size = (ULONG)((sizeof(PERF_COUNTERSET_INSTANCE) + counter_bytes + name_size + 7) & ~(SIZE_T)7);
    allocation_size = offsetof(struct counterset_instance, instance) + size;
    if (size < sizeof(PERF_COUNTERSET_INSTANCE) || allocation_size < size)
    {
        SetLastError( ERROR_NOT_ENOUGH_MEMORY );
        return NULL;
    }

    inst = heap_alloc_zero( allocation_size );
    if (!inst)
    {
        SetLastError( ERROR_OUTOFMEMORY );
        return NULL;
    }

    inst->template = template;
    inst->instance.CounterSetGuid = *guid;
    inst->instance.dwSize = size;
    inst->instance.InstanceId = id;
    inst->instance.InstanceNameOffset = sizeof(PERF_COUNTERSET_INSTANCE)
                                        + template->counterset.NumCounters * sizeof(UINT64);
    inst->instance.InstanceNameSize = (lstrlenW( name ) + 1) * sizeof(WCHAR);
    memcpy( (BYTE *)&inst->instance + inst->instance.InstanceNameOffset, name, inst->instance.InstanceNameSize );
    list_add_tail( &prov->instance_list, &inst->entry );

    return &inst->instance;
}

/***********************************************************************
 *           PerfDeleteInstance   (KERNELBASE.@)
 */
ULONG WINAPI PerfDeleteInstance(HANDLE provider, PERF_COUNTERSET_INSTANCE *block)
{
    struct perf_provider *prov = perf_provider_from_handle( provider );
    struct counterset_instance *inst;

    TRACE( "provider %p, block %p.\n", provider, block );

    if (!prov || !block) return ERROR_INVALID_PARAMETER;

    inst = perf_instance_from_handle(prov, block);
    if (!inst) return ERROR_INVALID_HANDLE;

    list_remove( &inst->entry );
    heap_free( inst );

    return ERROR_SUCCESS;
}

/***********************************************************************
 *           PerfSetCounterSetInfo   (KERNELBASE.@)
 */
ULONG WINAPI PerfSetCounterSetInfo( HANDLE handle, PERF_COUNTERSET_INFO *template, ULONG size )
{
    struct perf_provider *prov = perf_provider_from_handle( handle );
    struct counterset_template **new_array;
    struct counterset_template *new;
    unsigned int i;

    FIXME( "handle %p, template %p, size %lu semi-stub.\n", handle, template, size );

    if (!prov || !template) return ERROR_INVALID_PARAMETER;
    if (!template->NumCounters) return ERROR_INVALID_PARAMETER;
    if (size < sizeof(*template) ||
        (size - sizeof(*template)) / sizeof(PERF_COUNTER_INFO) < template->NumCounters)
        return ERROR_INVALID_PARAMETER;
    if (template->NumCounters >
        ((ULONG)-1 - offsetof(struct counterset_template, counter)) / sizeof(PERF_COUNTER_INFO))
        return ERROR_INVALID_PARAMETER;
    if (prov->counterset_count == ~0u) return ERROR_NOT_ENOUGH_MEMORY;

    for (i = 0; i < prov->counterset_count; ++i)
    {
        if (IsEqualGUID( &template->CounterSetGuid, &prov->countersets[i]->counterset.CounterSetGuid ))
            return ERROR_ALREADY_EXISTS;
    }

    size = offsetof( struct counterset_template, counter[template->NumCounters] );
    if (!(new = heap_alloc( size ))) return ERROR_OUTOFMEMORY;

    if (prov->counterset_count)
    {
        if (prov->counterset_count > ((SIZE_T)-1 / sizeof(*prov->countersets)) - 1)
        {
            heap_free( new );
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        new_array = heap_realloc( prov->countersets,
                                  sizeof(*prov->countersets) * (prov->counterset_count + 1) );
    }
    else
        new_array = heap_alloc( sizeof(*prov->countersets) );

    if (!new_array)
    {
        heap_free( new );
        return ERROR_OUTOFMEMORY;
    }
    memcpy( new, template, size );
    for (i = 0; i < template->NumCounters; ++i)
        new->counter[i].Offset = i * sizeof(UINT64);
    new_array[prov->counterset_count++] = new;
    prov->countersets = new_array;

    return STATUS_SUCCESS;
}

/***********************************************************************
 *           PerfSetCounterRefValue   (KERNELBASE.@)
 */
ULONG WINAPI PerfSetCounterRefValue(HANDLE provider, PERF_COUNTERSET_INSTANCE *instance,
                                    ULONG counterid, void *address)
{
    struct perf_provider *prov = perf_provider_from_handle( provider );
    struct counterset_template *template;
    struct counterset_instance *inst;
    unsigned int i;

    FIXME( "provider %p, instance %p, counterid %lu, address %p semi-stub.\n",
           provider, instance, counterid, address );

    if (!prov || !instance || !address) return ERROR_INVALID_PARAMETER;

    inst = perf_instance_from_handle(prov, instance);
    if (!inst) return ERROR_INVALID_HANDLE;

    template = inst->template;

    for (i = 0; i < template->counterset.NumCounters; ++i)
        if (template->counter[i].CounterId == counterid) break;

    if (i == template->counterset.NumCounters) return ERROR_NOT_FOUND;
    *(void **)((BYTE *)&inst->instance + sizeof(PERF_COUNTERSET_INSTANCE) + template->counter[i].Offset) = address;

    return STATUS_SUCCESS;
}

/***********************************************************************
 *           PerfStartProvider   (KERNELBASE.@)
 */
ULONG WINAPI PerfStartProvider( GUID *guid, PERFLIBREQUEST callback, HANDLE *provider )
{
    PERF_PROVIDER_CONTEXT ctx;

    FIXME( "guid %s, callback %p, provider %p semi-stub.\n", debugstr_guid(guid), callback, provider );

    memset( &ctx, 0, sizeof(ctx) );
    ctx.ContextSize = sizeof(ctx);
    ctx.ControlCallback = callback;

    return PerfStartProviderEx( guid, &ctx, provider );
}

/***********************************************************************
 *           PerfStartProviderEx   (KERNELBASE.@)
 */
ULONG WINAPI PerfStartProviderEx( GUID *guid, PERF_PROVIDER_CONTEXT *context, HANDLE *provider )
{
    struct perf_provider *prov;

    FIXME( "guid %s, context %p, provider %p semi-stub.\n", debugstr_guid(guid), context, provider );

    if (!guid || !context || !provider) return ERROR_INVALID_PARAMETER;
    if (context->ContextSize < sizeof(*context)) return ERROR_INVALID_PARAMETER;

    if (context->MemAllocRoutine || context->MemFreeRoutine)
        FIXME("Memory allocation routine is not supported.\n");

    if (!(prov = heap_alloc_zero( sizeof(*prov) ))) return ERROR_OUTOFMEMORY;
    list_init( &prov->instance_list );
    prov->magic = PERF_PROVIDER_MAGIC;
    memcpy( &prov->guid, guid, sizeof(prov->guid) );
    prov->callback = context->ControlCallback;
    list_add_tail( &perf_provider_list, &prov->entry );
    *provider = prov;

    return STATUS_SUCCESS;
}

/***********************************************************************
 *           PerfStopProvider   (KERNELBASE.@)
 */
ULONG WINAPI PerfStopProvider(HANDLE handle)
{
    struct perf_provider *prov = perf_provider_from_handle( handle );
    struct counterset_instance *inst, *next;
    unsigned int i;

    TRACE( "handle %p.\n", handle );

    if (!prov) return ERROR_INVALID_HANDLE;

    if (!list_empty( &prov->instance_list ))
        WARN( "Stopping provider with active counter instances.\n" );

    LIST_FOR_EACH_ENTRY_SAFE(inst, next, &prov->instance_list, struct counterset_instance, entry)
    {
        list_remove( &inst->entry );
        heap_free( inst );
    }

    for (i = 0; i < prov->counterset_count; ++i)
        heap_free( prov->countersets[i] );
    heap_free( prov->countersets );
    list_remove( &prov->entry );
    prov->magic = 0;
    heap_free( prov );
    return STATUS_SUCCESS;
}

typedef struct _PERF_SYSTEM_PERFORMANCE_PREFIX
{
    LARGE_INTEGER IdleTime;
    LARGE_INTEGER ReadTransferCount;
    LARGE_INTEGER WriteTransferCount;
    LARGE_INTEGER OtherTransferCount;
    ULONG ReadOperationCount;
    ULONG WriteOperationCount;
    ULONG OtherOperationCount;
    ULONG AvailablePages;
    ULONG TotalCommittedPages;
    ULONG TotalCommitLimit;
    ULONG PeakCommitment;
    ULONG PageFaults;
    ULONG WriteCopyFaults;
    ULONG TransitionFaults;
    ULONG Reserved1;
    ULONG DemandZeroFaults;
    ULONG PagesRead;
    ULONG PageReadIos;
    ULONG Reserved2[2];
    ULONG PagefilePagesWritten;
    ULONG PagefilePageWriteIos;
    ULONG MappedFilePagesWritten;
    ULONG MappedFilePageWriteIos;
    ULONG PagedPoolUsage;
    ULONG NonPagedPoolUsage;
    ULONG PagedPoolAllocs;
    ULONG PagedPoolFrees;
    ULONG NonPagedPoolAllocs;
    ULONG NonPagedPoolFrees;
} PERF_SYSTEM_PERFORMANCE_PREFIX;

#define PERF_QUERY_SYSTEM_HANDLE_INFORMATION ((SYSTEM_INFORMATION_CLASS)16)

static struct perf_query *perf_query_from_handle(HANDLE handle)
{
    struct perf_query *query;

    LIST_FOR_EACH_ENTRY(query, &perf_query_list, struct perf_query, entry)
        if ((HANDLE)query == handle && query->magic == PERF_QUERY_MAGIC)
            return query;

    return NULL;
}

static BOOL perf_counter_is_supported(ULONG counter_id, ULONG processor_count)
{
    if (counter_id == PERF_WILDCARD_COUNTER ||
        (counter_id >= PERF_REACTOS_COUNTER_PROCESSOR_COUNT &&
         counter_id <= PERF_REACTOS_COUNTER_AVAILABLE_PAGES))
        return TRUE;

    if (counter_id < PERF_REACTOS_COUNTER_PROCESSOR_CPU_BASE)
        return FALSE;
    if (!processor_count)
        return counter_id < PERF_REACTOS_COUNTER_PROCESSOR_CPU_BASE + 4096;
    return counter_id < PERF_REACTOS_COUNTER_PROCESSOR_CPU_BASE + processor_count;
}

static ULONG perf_cpu_percent(ULONGLONG idle_delta, ULONGLONG total_delta)
{
    if (!total_delta || idle_delta >= total_delta)
        return 0;

    return (ULONG)(((total_delta - idle_delta) * 100) / total_delta);
}

static ULONG perf_query_live_data(struct perf_query *query,
                                  ULONG *processor_count,
                                  PERF_SYSTEM_PERFORMANCE_PREFIX *performance,
                                  SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION **processors,
                                  ULONG *handle_count)
{
    SYSTEM_BASIC_INFORMATION basic;
    SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION *processor_data;
    BYTE performance_data[sizeof(SYSTEM_PERFORMANCE_INFORMATION)];
    ULONG return_length;
    ULONG count;
    NTSTATUS status;
    ULONG i;

    if (!query || !processor_count || !performance || !processors || !handle_count)
        return ERROR_INVALID_PARAMETER;

    status = NtQuerySystemInformation(SystemBasicInformation, &basic, sizeof(basic), &return_length);
    if (!NT_SUCCESS(status))
        return RtlNtStatusToDosError(status);

    count = (ULONG)(UCHAR)basic.NumberOfProcessors;
    if (!count)
        return ERROR_INVALID_DATA;

    if (count != query->processor_count)
    {
        ULONGLONG *last_idle;
        ULONGLONG *last_total;

        last_idle = heap_realloc(query->last_idle, count * sizeof(*last_idle));
        last_total = heap_realloc(query->last_total, count * sizeof(*last_total));
        if (!last_idle || !last_total)
        {
            if (last_idle) query->last_idle = last_idle;
            if (last_total) query->last_total = last_total;
            return ERROR_OUTOFMEMORY;
        }

        query->last_idle = last_idle;
        query->last_total = last_total;
        memset(query->last_idle, 0, count * sizeof(*query->last_idle));
        memset(query->last_total, 0, count * sizeof(*query->last_total));
        query->processor_count = count;
        query->have_sample = FALSE;
    }

    memset(performance_data, 0, sizeof(performance_data));
    status = NtQuerySystemInformation(SystemPerformanceInformation,
                                       performance_data,
                                       sizeof(performance_data),
                                       &return_length);
    if (!NT_SUCCESS(status))
        return RtlNtStatusToDosError(status);
    memcpy(performance, performance_data, sizeof(*performance));

    processor_data = heap_alloc(count * sizeof(*processor_data));
    if (!processor_data)
        return ERROR_OUTOFMEMORY;

    status = NtQuerySystemInformation(SystemProcessorPerformanceInformation,
                                       processor_data,
                                       count * sizeof(*processor_data),
                                       &return_length);
    if (!NT_SUCCESS(status))
    {
        heap_free(processor_data);
        return RtlNtStatusToDosError(status);
    }

    *handle_count = 0;
    status = NtQuerySystemInformation(PERF_QUERY_SYSTEM_HANDLE_INFORMATION,
                                       handle_count,
                                       sizeof(*handle_count),
                                       &return_length);
    if (status != STATUS_SUCCESS && status != STATUS_INFO_LENGTH_MISMATCH)
    {
        heap_free(processor_data);
        return RtlNtStatusToDosError(status);
    }

    *processor_count = count;
    *processors = processor_data;
    return ERROR_SUCCESS;
}

static BOOL perf_query_counter_value(struct perf_query *query,
                                     ULONG counter_id,
                                     ULONG processor_count,
                                     const PERF_SYSTEM_PERFORMANCE_PREFIX *performance,
                                     const SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION *processors,
                                     ULONG handle_count,
                                     const ULONG *cpu_values,
                                     ULONGLONG *value)
{
    ULONG index;

    if (counter_id == PERF_REACTOS_COUNTER_PROCESSOR_COUNT)
    {
        *value = processor_count;
        return TRUE;
    }
    if (counter_id == PERF_REACTOS_COUNTER_CPU_PERCENT)
    {
        *value = 0;
        for (index = 0; index < processor_count; ++index)
            *value += cpu_values[index];
        if (processor_count)
            *value /= processor_count;
        return TRUE;
    }

    switch (counter_id)
    {
        case PERF_REACTOS_COUNTER_PAGED_POOL_PAGES: *value = performance->PagedPoolUsage; return TRUE;
        case PERF_REACTOS_COUNTER_NONPAGED_POOL_PAGES: *value = performance->NonPagedPoolUsage; return TRUE;
        case PERF_REACTOS_COUNTER_HANDLE_COUNT: *value = handle_count; return TRUE;
        case PERF_REACTOS_COUNTER_IO_READ_BYTES: *value = (ULONGLONG)performance->ReadTransferCount.QuadPart; return TRUE;
        case PERF_REACTOS_COUNTER_IO_WRITE_BYTES: *value = (ULONGLONG)performance->WriteTransferCount.QuadPart; return TRUE;
        case PERF_REACTOS_COUNTER_IO_OTHER_BYTES: *value = (ULONGLONG)performance->OtherTransferCount.QuadPart; return TRUE;
        case PERF_REACTOS_COUNTER_IO_READ_OPERATIONS: *value = performance->ReadOperationCount; return TRUE;
        case PERF_REACTOS_COUNTER_IO_WRITE_OPERATIONS: *value = performance->WriteOperationCount; return TRUE;
        case PERF_REACTOS_COUNTER_IO_OTHER_OPERATIONS: *value = performance->OtherOperationCount; return TRUE;
        case PERF_REACTOS_COUNTER_AVAILABLE_PAGES: *value = performance->AvailablePages; return TRUE;
        default: break;
    }

    if (counter_id >= PERF_REACTOS_COUNTER_PROCESSOR_CPU_BASE)
    {
        index = counter_id - PERF_REACTOS_COUNTER_PROCESSOR_CPU_BASE;
        if (index < processor_count)
        {
            *value = cpu_values[index];
            return TRUE;
        }
    }

    return FALSE;
}

ULONG WINAPI PerfOpenQueryHandle(const WCHAR *name, HANDLE *handle)
{
    struct perf_query *query;

    if (!handle)
        return ERROR_INVALID_PARAMETER;
    *handle = NULL;

    if (name && lstrcmpiW(name, PERF_REACTOS_KERNEL_QUERY_NAME))
        return ERROR_NOT_FOUND;

    query = heap_alloc_zero(sizeof(*query));
    if (!query)
        return ERROR_OUTOFMEMORY;

    query->magic = PERF_QUERY_MAGIC;
    list_add_tail(&perf_query_list, &query->entry);
    *handle = query;
    return ERROR_SUCCESS;
}

ULONG WINAPI PerfAddCounters(HANDLE handle, PERF_COUNTER_IDENTIFIER *identifiers, DWORD count)
{
    struct perf_query *query = perf_query_from_handle(handle);
    ULONG i;
    ULONG *new_ids;

    if (!query || !identifiers || !count)
        return ERROR_INVALID_PARAMETER;
    if (count > ((SIZE_T)-1 / sizeof(*query->counter_ids)) - query->counter_count)
        return ERROR_NOT_ENOUGH_MEMORY;

    for (i = 0; i < count; ++i)
    {
        if (identifiers[i].Size && identifiers[i].Size < sizeof(identifiers[i]))
            return ERROR_INVALID_PARAMETER;
        if (!perf_counter_is_supported(identifiers[i].CounterId, query->processor_count ? query->processor_count : 1))
            return ERROR_NOT_FOUND;
    }

    new_ids = heap_realloc(query->counter_ids,
                           (query->counter_count + count) * sizeof(*query->counter_ids));
    if (!new_ids)
        return ERROR_OUTOFMEMORY;

    for (i = 0; i < count; ++i)
        new_ids[query->counter_count + i] = identifiers[i].CounterId;
    query->counter_ids = new_ids;
    query->counter_count += count;
    return ERROR_SUCCESS;
}

ULONG WINAPI PerfCloseQueryHandle(HANDLE handle)
{
    struct perf_query *query = perf_query_from_handle(handle);

    if (!query)
        return ERROR_INVALID_HANDLE;

    list_remove(&query->entry);
    query->magic = 0;
    heap_free(query->counter_ids);
    heap_free(query->last_idle);
    heap_free(query->last_total);
    heap_free(query);
    return ERROR_SUCCESS;
}

ULONG WINAPI PerfQueryCounterData(HANDLE handle, PERF_DATA_HEADER *data,
                                  DWORD size, DWORD *returned)
{
    struct perf_query *query = perf_query_from_handle(handle);
    PERF_SYSTEM_PERFORMANCE_PREFIX performance;
    SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION *processors = NULL;
    ULONG processor_count, handle_count, i, counter_count, output_count;
    ULONG *cpu_values = NULL;
    BOOL wildcard = FALSE;
    ULONG data_size;
    ULONG return_length;
    BYTE *cursor;
    ULONGLONG value;
    BOOL first_sample;
    NTSTATUS status;

    if (!query || !data || !returned)
        return ERROR_INVALID_PARAMETER;
    *returned = 0;

    processor_count = query->processor_count;
    status = perf_query_live_data(query, &processor_count, &performance,
                                  &processors, &handle_count);
    if (status != ERROR_SUCCESS)
        return status;

    cpu_values = heap_alloc_zero(processor_count * sizeof(*cpu_values));
    if (!cpu_values)
    {
        heap_free(processors);
        return ERROR_OUTOFMEMORY;
    }

    first_sample = !query->have_sample;
    for (i = 0; i < processor_count; ++i)
    {
        ULONGLONG idle = (ULONGLONG)processors[i].IdleTime.QuadPart;
        ULONGLONG total = idle + (ULONGLONG)processors[i].KernelTime.QuadPart +
                          (ULONGLONG)processors[i].UserTime.QuadPart;
        ULONGLONG idle_delta = idle - query->last_idle[i];
        ULONGLONG total_delta = total - query->last_total[i];

        cpu_values[i] = first_sample ? 0 : perf_cpu_percent(idle_delta, total_delta);
        query->last_idle[i] = idle;
        query->last_total[i] = total;
    }
    query->have_sample = TRUE;

    counter_count = query->counter_count;
    for (i = 0; i < counter_count; ++i)
        if (query->counter_ids[i] == PERF_WILDCARD_COUNTER)
            wildcard = TRUE;

    output_count = (!counter_count || wildcard) ?
                   PERF_REACTOS_COUNTER_AVAILABLE_PAGES + processor_count : counter_count;
    if (output_count > ((ULONG)-1 - sizeof(*data)) / sizeof(PERF_REACTOS_COUNTER_DATA))
    {
        heap_free(cpu_values);
        heap_free(processors);
        return ERROR_NOT_ENOUGH_MEMORY;
    }

    data_size = sizeof(*data) + output_count * sizeof(PERF_REACTOS_COUNTER_DATA);
    if (size < data_size)
    {
        *returned = data_size;
        heap_free(cpu_values);
        heap_free(processors);
        return ERROR_INSUFFICIENT_BUFFER;
    }

    memset(data, 0, data_size);
    data->dwTotalSize = data_size;
    data->dwNumCounters = output_count;
    status = NtQueryPerformanceCounter((PLARGE_INTEGER)&data->PerfTimeStamp,
                                       (PLARGE_INTEGER)&data->PerfFreq);
    if (!NT_SUCCESS(status))
    {
        heap_free(cpu_values);
        heap_free(processors);
        return RtlNtStatusToDosError(status);
    }
    GetSystemTimeAsFileTime((LPFILETIME)&data->PerfTime100NSec);
    GetSystemTime(&data->SystemTime);

    cursor = (BYTE *)(data + 1);
    for (i = 0; i < output_count; ++i)
    {
        ULONG counter_id;

        if (counter_count && !wildcard)
            counter_id = query->counter_ids[i];
        else if (i < PERF_REACTOS_COUNTER_AVAILABLE_PAGES)
            counter_id = i + 1;
        else
            counter_id = PERF_REACTOS_COUNTER_ID_PROCESSOR_CPU(i - PERF_REACTOS_COUNTER_AVAILABLE_PAGES);

        if (!perf_query_counter_value(query, counter_id, processor_count,
                                      &performance, processors, handle_count,
                                      cpu_values, &value))
        {
            heap_free(cpu_values);
            heap_free(processors);
            return ERROR_NOT_FOUND;
        }

        ((PPERF_REACTOS_COUNTER_DATA)cursor)->CounterId = counter_id;
        ((PPERF_REACTOS_COUNTER_DATA)cursor)->Size = sizeof(PERF_REACTOS_COUNTER_DATA);
        ((PPERF_REACTOS_COUNTER_DATA)cursor)->Value = value;
        cursor += sizeof(PERF_REACTOS_COUNTER_DATA);
    }

    return_length = data_size;
    *returned = return_length;
    heap_free(cpu_values);
    heap_free(processors);
    return ERROR_SUCCESS;
}
