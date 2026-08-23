/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Vulkan loader compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */

#include "vulkan_private.h"
#include <string.h>

VK_RESULT WINAPI
vkCreateInstance(
    const void *CreateInfo,
    const void *Allocator,
    void **Instance)
{
    UNREFERENCED_PARAMETER(CreateInfo);
    UNREFERENCED_PARAMETER(Allocator);

    if (!Instance)
        return VK_ERROR_INCOMPATIBLE_DRIVER;

    *Instance = NULL;
    return VK_ERROR_INCOMPATIBLE_DRIVER;
}

static VK_PROC_ADDRESS
vulkan_proc_address(_In_opt_ const char *Name)
{
    if (!Name)
        return NULL;
    if (!strcmp(Name, "vkCreateInstance"))
        return (VK_PROC_ADDRESS)vkCreateInstance;
    if (!strcmp(Name, "vkGetInstanceProcAddr"))
        return (VK_PROC_ADDRESS)vkGetInstanceProcAddr;
    if (!strcmp(Name, "vkGetDeviceProcAddr"))
        return (VK_PROC_ADDRESS)vkGetDeviceProcAddr;
    return NULL;
}

VK_PROC_ADDRESS WINAPI
vkGetInstanceProcAddr(void *Instance, const char *Name)
{
    UNREFERENCED_PARAMETER(Instance);
    return vulkan_proc_address(Name);
}

VK_PROC_ADDRESS WINAPI
vkGetDeviceProcAddr(void *Device, const char *Name)
{
    UNREFERENCED_PARAMETER(Device);
    return vulkan_proc_address(Name);
}
