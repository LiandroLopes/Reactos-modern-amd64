# Consolidated Changelog — ReactOS NT 10.0 / AMD64 (Release 1.0 to Release 3.1)

**Lead Contributor & Maintainer:** Liandro Lopes
([<u>anjoleandrolopes@gmail.com</u>](mailto:anjoleandrolopes@gmail.com))\
**Architecture:** AMD64 (x86_64)\
**Target Identity:** Windows 10 Version 22H2 (Build 19045)\
**Status:** STATIC BUILD PASS \| HARDENING PASS \| RUNTIME NOT_RUN

## Release 3.1 (2026-08-21) — Security Hardening & Trap Consolidation

- **Syscall Trap Dispatcher (traphandler.c):** Enforced canonical
  user-mode stack checking (UserRsp \<= 0x00007FFFFFFFFFFFULL), service
  table index boundary enforcement, and overflow-proof 64-bit argument
  range validation.

- **SMAP Exception-Safe Window (virtual.c):** Implemented
  MiSmapCopyMemory with STAC before access and guaranteed CLAC inside
  \_SEH2_FINALLY handlers.

- **NXE/DEP Hardware Enforcement (kiinit.c):** Truthful synchronization
  of SharedUserData-\>NXSupportPolicy with effective CPU EFER.NXE and
  KF_NX_BIT.

- **Executive Pool Sanitation (expool.c):** Deterministic 0xDD memory
  poisoning in checked (#if DBG) builds with underflow-safe payload
  bounds.

- **PE32+ Header Validation (ci.c):** Bounded DOS/NT signature
  verification, machine type checks, and exhaustive section file/virtual
  range boundary validation.

## Release 3.0 (2026-08-21) — Filesystems, Power Management & HID-I2C

- **NTFS:** Hardened experimental write gate (EnableWriteSupport) with
  registry bounds validation; read-only default mounting preserved.

- **exFAT (exfat.sys):** Isolated driver scaffold with bounded boot
  sector parsing.

- **ACPI Power:** Formal translation of S1–S5 sleep states with proper
  error propagation; S0ix returns STATUS_NOT_SUPPORTED.

- **HID-I2C (hidi2c.sys):** Structural descriptor and report validator
  boundary without active I2C transactions.

## Release 2.2 (2026-08-21) — Diagnostics, Perflib & SEH Unwind

- **DbgHelp / PDB (msc.c):** Hardened CodeView / PDB 7.0 (RSDS) header
  parser with strict SizeOfData validation.

- **Perflib Telemetry (perflib.c):** Live kernel performance adapter
  querying actual CPU deltas and serializing memory/pool/IO metrics.

- **AMD64 SEH / Unwind (except.c, unwind.c):** Hardened user-mode
  exception frame dispatching and validated UNWIND_INFO structures.

## Release 2.0 & 2.1 (2026-08-20) — Hardware Scaffolds & Diagnostic Utilities

- Upgraded taskmgr.exe, msinfo32.exe, and dxdiag.exe with 64-bit
  performance counters and DEP/SMEP reporting.

- Established structural scaffolds for NVMe 1.4 Admin queues, xHCI USB
  3.x capability parsing, and UEFI GOP 64-bit framebuffer math.

## Release 1.0 (2026-08-19) — AMD64 Compilation Baseline & NT 10.0 Identity

- Resolved 64-bit pointer truncations in FreeLoader and ARM3 memory
  manager.

- Introduced sdk/include/reactos/nt10compat.h establishing Build 19045
  compatibility.
