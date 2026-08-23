/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * COPYRIGHT:   See COPYING in the top level directory
 * PROJECT:     ReactOS System Libraries
 * FILE:        dll/ntdll/etw/trace.c
 * PURPOSE:     Event Tracing for Windows stubs
 */

#include <ntdll.h>

#include <wmistr.h>
#include <evntrace.h>

#define NDEBUG
#include <debug.h>

#define FIXME DPRINT1

/*
 * These entry points are exported for ABI compatibility, but there is no
 * ETW session backend in this snapshot.  Never report a live session or a
 * successful write when no event has been recorded.
 */
ULONG CDECL
EtwTraceMessage(
    TRACEHANDLE  SessionHandle,
    ULONG        MessageFlags,
    LPCGUID      MessageGuid,
    USHORT       MessageNumber,
    ...)
{
    FIXME("TraceMessage() is not implemented\n");
    UNREFERENCED_PARAMETER(MessageFlags);
    UNREFERENCED_PARAMETER(MessageNumber);

    if (!SessionHandle || !MessageGuid)
    {
        return ERROR_INVALID_PARAMETER;
    }

    return ERROR_CALL_NOT_IMPLEMENTED;
}

TRACEHANDLE
NTAPI
EtwGetTraceLoggerHandle(
    PVOID Buffer
)
{
    FIXME("EtwGetTraceLoggerHandle is not implemented\n");
    UNREFERENCED_PARAMETER(Buffer);
    return 0;
}

ULONG
NTAPI
EtwTraceEvent(
    TRACEHANDLE SessionHandle,
    PEVENT_TRACE_HEADER EventTrace
)
{
    FIXME("EtwTraceEvent is not implemented\n");

    if (!SessionHandle || !EventTrace)
    {
        return ERROR_INVALID_PARAMETER;
    }

    if (EventTrace->Size != sizeof(EVENT_TRACE_HEADER))
    {
        return ERROR_INVALID_PARAMETER;
    }

    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG
NTAPI
EtwGetTraceEnableFlags(
    TRACEHANDLE TraceHandle
)
{
    FIXME("EtwGetTraceEnableFlags is not implemented\n");
    UNREFERENCED_PARAMETER(TraceHandle);
    return 0;
}

UCHAR
NTAPI
EtwGetTraceEnableLevel(
    TRACEHANDLE TraceHandle
)
{
    FIXME("EtwGetTraceEnableLevel is not implemented\n");
    UNREFERENCED_PARAMETER(TraceHandle);
    return 0;
}

ULONG
NTAPI
EtwUnregisterTraceGuids(
    TRACEHANDLE RegistrationHandle
)
{
    FIXME("EtwUnregisterTraceGuids is not implemented\n");
    if (!RegistrationHandle)
    {
        return ERROR_INVALID_PARAMETER;
    }
    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG
NTAPI
EtwRegisterTraceGuidsA(
    WMIDPREQUEST RequestAddress,
    PVOID RequestContext,
    LPCGUID ControlGuid,
    ULONG GuidCount,
    PTRACE_GUID_REGISTRATION TraceGuidReg,
    LPCSTR MofImagePath,
    LPCSTR MofResourceName,
    PTRACEHANDLE RegistrationHandle
)
{
    FIXME("EtwRegisterTraceGuidsA is not implemented\n");
    UNREFERENCED_PARAMETER(RequestAddress);
    UNREFERENCED_PARAMETER(RequestContext);
    UNREFERENCED_PARAMETER(ControlGuid);
    UNREFERENCED_PARAMETER(GuidCount);
    UNREFERENCED_PARAMETER(TraceGuidReg);
    UNREFERENCED_PARAMETER(MofImagePath);
    UNREFERENCED_PARAMETER(MofResourceName);

    if (!RegistrationHandle)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *RegistrationHandle = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG
NTAPI
EtwRegisterTraceGuidsW(
    WMIDPREQUEST RequestAddress,
    PVOID RequestContext,
    LPCGUID ControlGuid,
    ULONG GuidCount,
    PTRACE_GUID_REGISTRATION TraceGuidReg,
    LPCWSTR MofImagePath,
    LPCWSTR MofResourceName,
    PTRACEHANDLE RegistrationHandle
)
{
    FIXME("EtwRegisterTraceGuidsW is not implemented\n");
    UNREFERENCED_PARAMETER(RequestAddress);
    UNREFERENCED_PARAMETER(RequestContext);
    UNREFERENCED_PARAMETER(ControlGuid);
    UNREFERENCED_PARAMETER(GuidCount);
    UNREFERENCED_PARAMETER(TraceGuidReg);
    UNREFERENCED_PARAMETER(MofImagePath);
    UNREFERENCED_PARAMETER(MofResourceName);

    if (!RegistrationHandle)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *RegistrationHandle = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG WINAPI
EtwStartTraceW(
    PTRACEHANDLE pSessionHandle,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    FIXME("EtwStartTraceW is not implemented\n");
    UNREFERENCED_PARAMETER(SessionName);
    UNREFERENCED_PARAMETER(Properties);

    if (!pSessionHandle)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *pSessionHandle = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG WINAPI
EtwStartTraceA(
    PTRACEHANDLE pSessionHandle,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    FIXME("EtwStartTraceA is not implemented\n");
    UNREFERENCED_PARAMETER(SessionName);
    UNREFERENCED_PARAMETER(Properties);

    if (!pSessionHandle)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *pSessionHandle = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

/****************************************************************************
 * EtwControlTraceW [NTDLL.@]
 */
ULONG WINAPI
EtwControlTraceW(
    TRACEHANDLE hSession,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties,
    ULONG control)
{
    FIXME("EtwControlTraceW is not implemented\n");
    UNREFERENCED_PARAMETER(hSession);
    UNREFERENCED_PARAMETER(SessionName);
    UNREFERENCED_PARAMETER(Properties);
    UNREFERENCED_PARAMETER(control);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

/****************************************************************************
 * EtwControlTraceA [NTDLL.@]
 */
ULONG WINAPI
EtwControlTraceA(
    TRACEHANDLE hSession,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties,
    ULONG control)
{
    FIXME("EtwControlTraceA is not implemented\n");
    UNREFERENCED_PARAMETER(hSession);
    UNREFERENCED_PARAMETER(SessionName);
    UNREFERENCED_PARAMETER(Properties);
    UNREFERENCED_PARAMETER(control);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

/****************************************************************************
 * EtwEnableTrace [NTDLL.@]
 */
ULONG WINAPI
EtwEnableTrace(
    ULONG enable,
    ULONG flag,
    ULONG level,
    LPCGUID guid,
    TRACEHANDLE hSession)
{
    FIXME("EtwEnableTrace is not implemented\n");
    UNREFERENCED_PARAMETER(enable);
    UNREFERENCED_PARAMETER(flag);
    UNREFERENCED_PARAMETER(level);
    UNREFERENCED_PARAMETER(guid);
    UNREFERENCED_PARAMETER(hSession);
    return ERROR_CALL_NOT_IMPLEMENTED;
}

/****************************************************************************
 * EtwQueryAllTracesW [NTDLL.@]
 */
ULONG WINAPI
EtwQueryAllTracesW(
    PEVENT_TRACE_PROPERTIES *parray,
    ULONG arraycount,
    PULONG psessioncount)
{
    FIXME("EtwQueryAllTracesW is not implemented\n");
    UNREFERENCED_PARAMETER(parray);
    UNREFERENCED_PARAMETER(arraycount);

    if (!psessioncount)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *psessioncount = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

/****************************************************************************
 * EtwQueryAllTracesA [NTDLL.@]
 */
ULONG WINAPI
EtwQueryAllTracesA(
    PEVENT_TRACE_PROPERTIES *parray,
    ULONG arraycount,
    PULONG psessioncount)
{
    FIXME("EtwQueryAllTracesA is not implemented\n");
    UNREFERENCED_PARAMETER(parray);
    UNREFERENCED_PARAMETER(arraycount);

    if (!psessioncount)
    {
        return ERROR_INVALID_PARAMETER;
    }

    *psessioncount = 0;
    return ERROR_CALL_NOT_IMPLEMENTED;
}

ULONG WINAPI
EtwFlushTraceA(
    TRACEHANDLE hSession,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceA(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_FLUSH);
}

ULONG WINAPI
EtwFlushTraceW(
    TRACEHANDLE hSession,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceW(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_FLUSH);
}

ULONG WINAPI
EtwQueryTraceA(
    TRACEHANDLE hSession,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceA(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_QUERY);
}

ULONG WINAPI
EtwQueryTraceW(
    TRACEHANDLE hSession,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceW(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_QUERY);
}

ULONG WINAPI
EtwStopTraceA(
    TRACEHANDLE hSession,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceA(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_STOP);
}

ULONG WINAPI
EtwStopTraceW(
    TRACEHANDLE hSession,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceW(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_STOP);
}

ULONG WINAPI
EtwUpdateTraceA(
    TRACEHANDLE hSession,
    LPCSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceA(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_UPDATE);
}

ULONG WINAPI
EtwUpdateTraceW(
    TRACEHANDLE hSession,
    LPCWSTR SessionName,
    PEVENT_TRACE_PROPERTIES Properties)
{
    return EtwControlTraceW(hSession, SessionName, Properties, EVENT_TRACE_CONTROL_UPDATE);
}

/* EOF */
