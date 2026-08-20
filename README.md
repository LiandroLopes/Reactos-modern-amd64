Here is the translation of the text into English:

ReactOS NT 10.0 / AMD64 - Modernized Release

Official repository of the technical release for the modernization of the ReactOS kernel and Win32 subsystem for the AMD64 (x86_64) architecture, elevating compatibility to Windows 10 / NT 10.0 standards (Build 19045).

📌 About the Project
This repository consolidates deep refactoring in ReactOS's 64-bit architecture, resolving historical limitations of pointer truncation and physical memory above 4 GiB, adding hardware CPU security mitigations (DEP/NX, SMEP, SMAP), modernized bus support via PCIe ECAM (ACPI MCFG), and compatibility stubs for modern web browsers, antivirus software, and applications.

📊 Release Artifacts Inventory
Bootable ISO Image (bootcd.iso): 312,475,648 bytes (312 MB) | SHA-256: cc099357d50ba0be455e6558c983a9f9985a94a839bd7d4ebbc2851ab2c5a93a

Consolidated Unified Patch (reactos-nt10-amd64-release.patch): 228,947 bytes (6,356 lines) | SHA-256: cb8fb1eabef77fbd98ddc5ac9dcf96e9340ef580e6e3f7418b74866f959fb1fe

Architecture Documentation (ARCHITECTURE_NT10_X64.md): Complete technical engineering and compilation guide.

🛠️ Main Architectural Improvements
64-Bit Loader and Memory:

Correction of 64-bit PFN truncations in FreeLdr (winldr.c).

Defensive adjustments in the PFN database and NonPagedPool sizing.

Sanitization of freed memory blocks with the 0xDD pattern in debug builds.

Unified NT 10.0 Identity:

Synchronization of the version exposed in the PEB, SharedUserData, registry (CurrentBuildNumber = 19045), and RtlGetVersion.

Implementation of process mitigation policy APIs in kernel32.dll (GetProcessMitigationPolicy / SetProcessMitigationPolicy).

Security Hardening (CPU & Kernel):

Real activation of the EFER.NXE bit (hardware DEP) and CR4.SMEP.

Exception-safe bracketing with STAC/CLAC window pairs for safe memory copies (SMAP preparation).

Strict validations of user stacks and pointer limits in the syscall dispatcher (KiSystemCallHandler).

Modern Busses and Storage:

Support for 4 GiB extended configuration space via PCIe ECAM (ACPI MCFG table).

Proper probing of 64-bit BARs and 64-bit DMA allocation in the StorPort driver.

Inclusion of discovery-only driver scaffolds for NVMe M.2 and USB 3.x (xHCI/UASP).

Subsystems and Runtimes:

Dual-stack IPv4/IPv6 network stack with integrated LwIP and TLS 1.2/1.3 support in schannel.dll.

Antivirus minifilters (fltmgr.sys), extended process notifications (PsSetCreateProcessNotifyRoutineEx), and PE32+ validators (ci.sys).

Updated I/O and memory tabs in Task Manager (taskmgr.exe) and inclusion of diagnostic tools msinfo32.exe and dxdiag.exe.

Structural scaffolds for Direct2D, DirectWrite, Direct3D 11/12, Vulkan, and WDDM (dxgkrnl.sys).

⚙️ Quick Compilation Guide
To recompile the ISO image from the provided tree and patch:

Bash
# Apply the consolidated patch to a clean tree
patch -p1 < reactos-nt10-amd64-release.patch

# Configure with CMake and Ninja
mkdir -p build-reactos-nt10-amd64
cd build-reactos-nt10-amd64
cmake -G Ninja \
  -DARCH=amd64 \
  -DREACTOS_NT_COMPAT_BUILD=19045 \
  -DDLL_EXPORT_VERSION=0xA00 \
  -DSTACK_PROTECTOR=OFF \
  -DSYSCALL_STACK_PROTECTOR=ON \
  ../reactos-master

# Compile the boot ISO
ninja bootcd
