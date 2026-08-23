/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS MSInfo32 compatibility utility
 * LICENSE:     LGPL-2.1-or-later
 * PURPOSE:     Report stable NT10/AMD64 system facts without inventing hardware state.
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <intrin.h>
#include <reactos/nt10compat.h>

typedef DEP_SYSTEM_POLICY_TYPE (WINAPI *GETSYSTEMDEPPOLICYPROC)(VOID);

static BOOL
ReadProductName(LPWSTR Buffer, DWORD cchBuffer)
{
    HKEY Key;
    DWORD Type;
    DWORD Size;
    LONG Error;

    if (cchBuffer == 0)
        return FALSE;

    Error = RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                          L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                          0,
                          KEY_QUERY_VALUE,
                          &Key);
    if (Error != ERROR_SUCCESS)
        return FALSE;

    Size = cchBuffer * sizeof(WCHAR);
    Error = RegQueryValueExW(Key, L"ProductName", NULL, &Type,
                             (LPBYTE)Buffer, &Size);
    RegCloseKey(Key);

    if (Error != ERROR_SUCCESS || (Type != REG_SZ && Type != REG_EXPAND_SZ))
        return FALSE;

    Buffer[cchBuffer - 1] = UNICODE_NULL;
    return TRUE;
}

static BOOL
IsSmepSupported(VOID)
{
    int Registers[4];

    __cpuid(Registers, 0);
    if ((unsigned int)Registers[0] < 7)
        return FALSE;

    __cpuidex(Registers, 7, 0);
    return ((unsigned int)Registers[1] & (1u << 7)) != 0;
}

static LPCWSTR
GetArchitectureName(VOID)
{
    SYSTEM_INFO SystemInfo;

    GetNativeSystemInfo(&SystemInfo);
    switch (SystemInfo.wProcessorArchitecture)
    {
        case PROCESSOR_ARCHITECTURE_AMD64:
            return L"AMD64";
        case PROCESSOR_ARCHITECTURE_INTEL:
            return L"x86";
        case PROCESSOR_ARCHITECTURE_ARM64:
            return L"ARM64";
        default:
            return L"Unknown";
    }
}

static LPCWSTR
GetDepSummary(VOID)
{
    GETSYSTEMDEPPOLICYPROC GetDepPolicy;
    DEP_SYSTEM_POLICY_TYPE Policy;

    if (!IsProcessorFeaturePresent(PF_NX_ENABLED))
        return L"NX hardware unavailable";

    GetDepPolicy = (GETSYSTEMDEPPOLICYPROC)GetProcAddress(
        GetModuleHandleW(L"kernel32.dll"), "GetSystemDEPPolicy");
    if (GetDepPolicy == NULL)
        return L"NX hardware enabled; policy unavailable";

    Policy = GetDepPolicy();
    switch (Policy)
    {
        case DEPPolicyAlwaysOn:
            return L"Enabled (AlwaysOn)";
        case DEPPolicyOptIn:
            return L"Enabled (OptIn)";
        case DEPPolicyOptOut:
            return L"Enabled (OptOut)";
        case DEPPolicyAlwaysOff:
            return L"Disabled (AlwaysOff)";
        default:
            return L"NX hardware enabled; policy unknown";
    }
}

int __cdecl
wmain(void)
{
    WCHAR ProductName[128];
    MEMORYSTATUSEX Memory;

    ZeroMemory(ProductName, sizeof(ProductName));
    if (!ReadProductName(ProductName, sizeof(ProductName) / sizeof(ProductName[0])))
        wcscpy(ProductName, L"ReactOS");

    ZeroMemory(&Memory, sizeof(Memory));
    Memory.dwLength = sizeof(Memory);

    wprintf(L"System Information\n");
    wprintf(L"==================\n");
    wprintf(L"OS Name: %ls\n", ProductName);
    wprintf(L"NT Version: %lu.%lu\n",
            ROS_NT10_COMPAT_MAJOR_VERSION,
            ROS_NT10_COMPAT_MINOR_VERSION);
    wprintf(L"Build: %lu\n", REACTOS_NT_COMPAT_BUILD);
    wprintf(L"System Type: %ls\n", GetArchitectureName());
    wprintf(L"DEP/NX: %ls\n", GetDepSummary());
    wprintf(L"SMEP CPU support: %ls\n",
            IsSmepSupported() ? L"Supported (kernel enablement is not asserted)" :
                                L"Not reported/supported");

    if (GlobalMemoryStatusEx(&Memory))
    {
        wprintf(L"Physical Memory: %I64u MB total, %I64u MB available\n",
                Memory.ullTotalPhys / (1024ULL * 1024ULL),
                Memory.ullAvailPhys / (1024ULL * 1024ULL));
    }
    else
    {
        wprintf(L"Physical Memory: unavailable\n");
    }

    return 0;
}
