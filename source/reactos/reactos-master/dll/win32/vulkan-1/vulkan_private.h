/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:     ReactOS Vulkan loader compatibility scaffold
 * LICENSE:     GPL-2.0-or-later
 */
#pragma once

#include <windows.h>

typedef INT32 VK_RESULT;
#define VK_SUCCESS 0
#define VK_ERROR_INCOMPATIBLE_DRIVER (-9)

typedef void *(WINAPI *VK_PROC_ADDRESS)(void);

VK_RESULT WINAPI
vkCreateInstance(
    _In_opt_ const void *CreateInfo,
    _In_opt_ const void *Allocator,
    _Out_ void **Instance);

VK_PROC_ADDRESS WINAPI vkGetInstanceProcAddr(_In_opt_ void *Instance, _In_opt_ const char *Name);
VK_PROC_ADDRESS WINAPI vkGetDeviceProcAddr(_In_opt_ void *Device, _In_opt_ const char *Name);
