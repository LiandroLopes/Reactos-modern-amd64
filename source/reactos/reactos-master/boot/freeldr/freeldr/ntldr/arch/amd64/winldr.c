/* Release 2.2 contribution by Liandro Lopes <anjoleandrolopes@gmail.com>. */

/*
 * PROJECT:         EFI Windows Loader
 * LICENSE:         GPL - See COPYING in the top level directory
 * FILE:            boot/freeldr/freeldr/arch/amd64/winldr.c
 * PURPOSE:         Memory related routines
 * PROGRAMMERS:     Timo Kreuzer (timo.kreuzer@reactos.org)
 */

/* INCLUDES ***************************************************************/

#include <freeldr.h>
#include <ndk/asm.h>
#include <internal/amd64/intrin_i.h>
#include "../../winldr.h"

#include <debug.h>
DBG_DEFAULT_CHANNEL(WINDOWS);

//extern ULONG LoaderPagesSpanned;

/* GLOBALS ***************************************************************/

PHARDWARE_PTE PxeBase;
//PHARDWARE_PTE HalPageTable;

PVOID GdtIdt;
ULONG64 SharedUserDataPfn;
ULONG64 TssBasePage;

/* The current AMD64 PTE layout exposes 28 PFN bits. Keep this limit explicit
 * until the loader and the kernel PFN database are upgraded together. */
#define MEMP_MAX_PFN ((ULONG64)0x0FFFFFFF)
#define MEMP_PTE_COUNT 512
#define MEMP_VA_MASK ((ULONG64)0x0000FFFFFFFFFFFFULL)
#define MEMP_VA_SIGN_BIT ((ULONG64)0x0000800000000000ULL)

static
BOOLEAN
MempIsCanonicalAddress(ULONG64 Address)
{
    ULONG64 UpperBits;

    UpperBits = Address & ~MEMP_VA_MASK;
    if (Address & MEMP_VA_SIGN_BIT)
        return (UpperBits == ~MEMP_VA_MASK);

    return (UpperBits == 0);
}

static
BOOLEAN
MempPhysicalAddressToPfn(ULONG64 PhysicalAddress,
                         PULONG64 PageFrameNumber)
{
    ULONG64 Pfn;

    if (!PageFrameNumber ||
        (PhysicalAddress & (PAGE_SIZE - 1)) != 0)
    {
        return FALSE;
    }

    Pfn = PhysicalAddress >> PAGE_SHIFT;
    if (Pfn > MEMP_MAX_PFN)
        return FALSE;

    *PageFrameNumber = Pfn;
    return TRUE;
}

static
BOOLEAN
MempPointerToPfn(PVOID Address,
                 PULONG64 PageFrameNumber)
{
    return MempPhysicalAddressToPfn((ULONG64)(ULONG_PTR)Address,
                                     PageFrameNumber);
}

static
PVOID
MempPfnToPointer(ULONG64 PageFrameNumber)
{
    if (PageFrameNumber > MEMP_MAX_PFN)
        return NULL;

    return (PVOID)(ULONG_PTR)(PageFrameNumber << PAGE_SHIFT);
}

/* FUNCTIONS **************************************************************/

static
BOOLEAN
MempAllocatePageTables(VOID)
{
    ULONG64 PageFrameNumber;

    TRACE(">>> MempAllocatePageTables\n");

    /* Allocate a page for the PML4 */
    PxeBase = MmAllocateMemoryWithType(PAGE_SIZE, LoaderMemoryData);
    if (!PxeBase ||
        !MempPointerToPfn(PxeBase, &PageFrameNumber))
    {
        ERR("failed to allocate an aligned, representable PML4\n");
        PxeBase = NULL;
        return FALSE;
    }

    // FIXME: Physical PTEs = FirmwareTemporary ?

    /* Zero the PML4 */
    RtlZeroMemory(PxeBase, PAGE_SIZE);

    /* The page tables are located at 0xfffff68000000000
     * We create a recursive self mapping through all 4 levels at
     * virtual address 0xfffff6fb7dbedf68 */
    PxeBase[VAtoPXI(PXE_BASE)].Valid = 1;
    PxeBase[VAtoPXI(PXE_BASE)].Write = 1;
    PxeBase[VAtoPXI(PXE_BASE)].PageFrameNumber = PageFrameNumber;

    // FIXME: map PDE's for hals memory mapping

    TRACE(">>> leave MempAllocatePageTables\n");

    return TRUE;
}

static
PHARDWARE_PTE
MempGetOrCreatePageDir(PHARDWARE_PTE PdeBase, ULONG Index)
{
    PHARDWARE_PTE SubDir;
    ULONG64 PageFrameNumber;

    if (!PdeBase || Index >= MEMP_PTE_COUNT)
        return NULL;

    if (!PdeBase[Index].Valid)
    {
        SubDir = MmAllocateMemoryWithType(PAGE_SIZE, LoaderMemoryData);
        if (!SubDir ||
            !MempPointerToPfn(SubDir, &PageFrameNumber))
        {
            ERR("failed to allocate page directory %lu\n", Index);
            return NULL;
        }

        RtlZeroMemory(SubDir, PAGE_SIZE);
        PdeBase[Index].PageFrameNumber = PageFrameNumber;
        PdeBase[Index].Valid = 1;
        PdeBase[Index].Write = 1;
    }
    else
    {
        SubDir = MempPfnToPointer(PdeBase[Index].PageFrameNumber);
    }

    return SubDir;
}

static
BOOLEAN
MempMapSinglePage(ULONG64 VirtualAddress, ULONG64 PhysicalAddress)
{
    PHARDWARE_PTE PpeBase, PdeBase, PteBase;
    ULONG64 PageFrameNumber;
    ULONG Index;

    if (!PxeBase ||
        !MempIsCanonicalAddress(VirtualAddress) ||
        (VirtualAddress & (PAGE_SIZE - 1)) != 0 ||
        !MempPhysicalAddressToPfn(PhysicalAddress, &PageFrameNumber))
    {
        ERR("invalid page mapping VA=0x%I64x PA=0x%I64x\n",
            VirtualAddress, PhysicalAddress);
        return FALSE;
    }

    PpeBase = MempGetOrCreatePageDir(PxeBase, VAtoPXI(VirtualAddress));
    PdeBase = MempGetOrCreatePageDir(PpeBase, VAtoPPI(VirtualAddress));
    PteBase = MempGetOrCreatePageDir(PdeBase, VAtoPDI(VirtualAddress));

    if (!PteBase)
    {
        ERR("!!!No Dir %p, %p, %p, %p\n", PxeBase, PpeBase, PdeBase, PteBase);
        return FALSE;
    }

    Index = VAtoPTI(VirtualAddress);
    if (Index >= MEMP_PTE_COUNT)
        return FALSE;

    if (PteBase[Index].Valid)
    {
        ERR("!!!Already mapped %lu\n", Index);
        return FALSE;
    }

    PteBase[Index].Valid = 1;
    PteBase[Index].Write = 1;
    PteBase[Index].PageFrameNumber = PageFrameNumber;

    return TRUE;
}

BOOLEAN
MempIsPageMapped(PVOID VirtualAddress)
{
    PHARDWARE_PTE PpeBase, PdeBase, PteBase;
    ULONG64 Address;
    ULONG Index;

    Address = (ULONG64)(ULONG_PTR)VirtualAddress;
    if (!PxeBase ||
        !MempIsCanonicalAddress(Address) ||
        (Address & (PAGE_SIZE - 1)) != 0)
    {
        return FALSE;
    }

    Index = VAtoPXI(Address);
    if (Index >= MEMP_PTE_COUNT || !PxeBase[Index].Valid)
        return FALSE;

    PpeBase = MempPfnToPointer(PxeBase[Index].PageFrameNumber);
    if (!PpeBase)
        return FALSE;

    Index = VAtoPPI(Address);
    if (Index >= MEMP_PTE_COUNT || !PpeBase[Index].Valid)
        return FALSE;

    PdeBase = MempPfnToPointer(PpeBase[Index].PageFrameNumber);
    if (!PdeBase)
        return FALSE;

    Index = VAtoPDI(Address);
    if (Index >= MEMP_PTE_COUNT || !PdeBase[Index].Valid)
        return FALSE;

    PteBase = MempPfnToPointer(PdeBase[Index].PageFrameNumber);
    if (!PteBase)
        return FALSE;

    Index = VAtoPTI(Address);
    return (Index < MEMP_PTE_COUNT && PteBase[Index].Valid);
}

static
PFN_NUMBER
MempMapRangeOfPages(ULONG64 VirtualAddress, ULONG64 PhysicalAddress, PFN_NUMBER cPages)
{
    PFN_NUMBER i;

    if ((VirtualAddress & (PAGE_SIZE - 1)) != 0 ||
        (PhysicalAddress & (PAGE_SIZE - 1)) != 0 ||
        !MempIsCanonicalAddress(VirtualAddress) ||
        (PhysicalAddress >> PAGE_SHIFT) > MEMP_MAX_PFN)
    {
        ERR("invalid page range VA=0x%I64x PA=0x%I64x\n",
            VirtualAddress, PhysicalAddress);
        return 0;
    }

    for (i = 0; i < cPages; i++)
    {
        if (!MempMapSinglePage(VirtualAddress, PhysicalAddress))
        {
            ERR("Failed to map page %I64u from 0x%I64x to 0x%I64x\n",
                (ULONG64)i, VirtualAddress, PhysicalAddress);
            return i;
        }

        if (i + 1 < cPages)
        {
            if (VirtualAddress > ~(ULONG64)0 - PAGE_SIZE ||
                (PhysicalAddress >> PAGE_SHIFT) >= MEMP_MAX_PFN)
            {
                ERR("page range overflow after %I64u pages\n",
                    (ULONG64)i + 1);
                return i + 1;
            }

            VirtualAddress += PAGE_SIZE;
            PhysicalAddress += PAGE_SIZE;
        }
    }

    return i;
}

BOOLEAN
MempSetupPaging(IN PFN_NUMBER StartPage,
                IN PFN_NUMBER NumberOfPages,
                IN BOOLEAN KernelMapping)
{
    ULONG64 PhysicalAddress;
    ULONG64 KernelAddress;

    if (!NumberOfPages ||
        StartPage > MEMP_MAX_PFN ||
        NumberOfPages > (MEMP_MAX_PFN - StartPage + 1))
    {
        ERR("invalid paging range PFN=0x%I64x count=%I64u\n",
            (ULONG64)StartPage, (ULONG64)NumberOfPages);
        return FALSE;
    }

    PhysicalAddress = (ULONG64)StartPage << PAGE_SHIFT;
    if (PhysicalAddress > ~(ULONG64)0 - (ULONG64)KSEG0_BASE)
    {
        ERR("kernel mapping address overflow for PFN=0x%I64x\n",
            (ULONG64)StartPage);
        return FALSE;
    }
    KernelAddress = PhysicalAddress + (ULONG64)KSEG0_BASE;

    TRACE(">>> MempSetupPaging(0x%I64x, %I64u, 0x%I64x)\n",
          PhysicalAddress, (ULONG64)NumberOfPages, KernelAddress);

    /* Identity mapping */
    if (MempMapRangeOfPages(PhysicalAddress,
                            PhysicalAddress,
                            NumberOfPages) != NumberOfPages)
    {
        ERR("Failed to map pages %I64u, %I64u\n",
            (ULONG64)StartPage, (ULONG64)NumberOfPages);
        return FALSE;
    }

    /* Kernel mapping */
    if (KernelMapping)
    {
        if (!MempIsCanonicalAddress(KernelAddress) ||
            MempMapRangeOfPages(KernelAddress,
                                PhysicalAddress,
                                NumberOfPages) != NumberOfPages)
        {
            ERR("Failed to map kernel pages %I64u, %I64u\n",
                (ULONG64)StartPage, (ULONG64)NumberOfPages);
            return FALSE;
        }
    }

    return TRUE;
}

VOID
MempUnmapPage(PFN_NUMBER Page)
{
   // TRACE(">>> MempUnmapPage\n");
}

static
BOOLEAN
WinLdrpMapApic(VOID)
{
    BOOLEAN LocalAPIC;
    LARGE_INTEGER MsrValue;
    ULONG CpuInfo[4];
    ULONG64 APICAddress;

    TRACE(">>> WinLdrpMapApic\n");

    /* Check if we have a local APIC */
    __cpuid((int*)CpuInfo, 1);
    LocalAPIC = (((CpuInfo[3] >> 9) & 1) != 0);

    /* If there is no APIC, just return */
    if (!LocalAPIC)
    {
        WARN("No APIC found.\n");
        return TRUE;
    }

    /* Read the complete APIC physical address; do not truncate LowPart. */
    MsrValue.QuadPart = __readmsr(0x1B);
    APICAddress = (ULONG64)MsrValue.QuadPart & ~((ULONG64)PAGE_SIZE - 1);

    TRACE("Local APIC detected at address 0x%I64x\n", APICAddress);

    /* Map it */
    return MempMapSinglePage(APIC_BASE, APICAddress);
}

static
BOOLEAN
WinLdrMapSpecialPages(VOID)
{
    PHARDWARE_PTE PpeBase, PdeBase;

    /* Map KI_USER_SHARED_DATA */
    if (!MempMapSinglePage(KI_USER_SHARED_DATA,
                           SharedUserDataPfn << PAGE_SHIFT))
    {
        ERR("Could not map KI_USER_SHARED_DATA\n");
        return FALSE;
    }

    /* Map the APIC page */
    if (!WinLdrpMapApic())
    {
        ERR("Could not map the local APIC page\n");
        return FALSE;
    }

    /* Map the page tables for 4 MB HAL address space. */
    PpeBase = MempGetOrCreatePageDir(PxeBase, VAtoPXI(MM_HAL_VA_START));
    PdeBase = MempGetOrCreatePageDir(PpeBase, VAtoPPI(MM_HAL_VA_START));
    if (!PdeBase ||
        !MempGetOrCreatePageDir(PdeBase, VAtoPDI(MM_HAL_VA_START)) ||
        !MempGetOrCreatePageDir(PdeBase,
                                VAtoPDI(MM_HAL_VA_START + 2 * 1024 * 1024)))
    {
        ERR("Could not create HAL page tables\n");
        return FALSE;
    }

    return TRUE;
}

static
VOID
Amd64SetupGdt(PVOID GdtBase, ULONG64 TssBase)
{
    PKGDTENTRY64 Entry;
    KDESCRIPTOR GdtDesc;
    TRACE("Amd64SetupGdt(GdtBase = %p, TssBase = %p)\n", GdtBase, TssBase);

    /* Setup KGDT64_NULL */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_NULL);
    *(PULONG64)Entry = 0x0000000000000000ULL;

    /* Setup KGDT64_R0_CODE */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R0_CODE);
    *(PULONG64)Entry = 0x00209b0000000000ULL;

    /* Setup KGDT64_R0_DATA */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R0_DATA);
    *(PULONG64)Entry = 0x00cf93000000ffffULL;

    /* Setup KGDT64_R3_CMCODE */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R3_CMCODE);
    *(PULONG64)Entry = 0x00cffb000000ffffULL;

    /* Setup KGDT64_R3_DATA */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R3_DATA);
    *(PULONG64)Entry = 0x00cff3000000ffffULL;

    /* Setup KGDT64_R3_CODE */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R3_CODE);
    *(PULONG64)Entry = 0x0020fb0000000000ULL;

    /* Setup KGDT64_R3_CMTEB */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_R3_CMTEB);
    *(PULONG64)Entry = 0xff40f3fd50003c00ULL;

    /* Setup TSS entry */
    Entry = KiGetGdtEntry(GdtBase, KGDT64_SYS_TSS);
    KiInitGdtEntry(Entry, TssBase, sizeof(KTSS), I386_TSS, 0);

    /* Setup GDT descriptor */
    GdtDesc.Base  = GdtBase;
    GdtDesc.Limit = NUM_GDT * sizeof(KGDTENTRY) - 1;

    /* Set the new Gdt */
    __lgdt(&GdtDesc.Limit);
    TRACE("Leave Amd64SetupGdt()\n");
}

static
VOID
Amd64SetupIdt(PVOID IdtBase)
{
    KDESCRIPTOR IdtDesc, OldIdt;
    //ULONG Size;
    TRACE("Amd64SetupIdt(IdtBase = %p)\n", IdtBase);

    /* Get old IDT */
    __sidt(&OldIdt.Limit);

    /* Copy the old IDT */
    //Size =  min(OldIdt.Limit + 1, NUM_IDT * sizeof(KIDTENTRY));
    //RtlCopyMemory(IdtBase, (PVOID)OldIdt.Base, Size);

    /* Setup the new IDT descriptor */
    IdtDesc.Base = IdtBase;
    IdtDesc.Limit = NUM_IDT * sizeof(KIDTENTRY) - 1;

    /* Set the new IDT */
    __lidt(&IdtDesc.Limit);
    TRACE("Leave Amd64SetupIdt()\n");
}

VOID
WinLdrSetProcessorContext(
    _In_ USHORT OperatingSystemVersion)
{
    TRACE("WinLdrSetProcessorContext\n");

    /* Disable Interrupts */
    _disable();

    /* Re-initialize EFLAGS */
    __writeeflags(0);

    /* Set the new PML4 */
    __writecr3((ULONG64)PxeBase);

    /* Get kernel mode address of gdt / idt */
    GdtIdt = (PVOID)((ULONG64)GdtIdt + KSEG0_BASE);

    /* Create gdt entries and load gdtr */
    Amd64SetupGdt(GdtIdt, KSEG0_BASE | (TssBasePage << MM_PAGE_SHIFT));

    /* Copy old Idt and set idtr */
    Amd64SetupIdt((PVOID)((ULONG64)GdtIdt + NUM_GDT * sizeof(KGDTENTRY)));

    /* LDT is unused */
//    __lldt(0);

    /* Load TSR */
    __ltr(KGDT64_SYS_TSS);

    TRACE("leave WinLdrSetProcessorContext\n");
}

BOOLEAN
WinLdrSetupMachineDependent(PLOADER_PARAMETER_BLOCK LoaderBlock)
{
    PVOID SharedUserDataAddress;
    PVOID TssAddress;
    ULONG64 PageFrameNumber;
    ULONG BlockSize, NumPages;

    if (!LoaderBlock)
        return FALSE;

    LoaderBlock->u.I386.CommonDataArea = (PVOID)DbgPrint; // HACK
    LoaderBlock->u.I386.MachineType = MACHINE_TYPE_ISA;

    /* Allocate 1 page for SharedUserData */
    SharedUserDataAddress = MmAllocateMemoryWithType(MM_PAGE_SIZE,
                                                     LoaderStartupPcrPage);
    if (!SharedUserDataAddress ||
        !MempPointerToPfn(SharedUserDataAddress, &PageFrameNumber))
    {
        UiMessageBox("Can't allocate an aligned SharedUserData page.");
        return FALSE;
    }
    SharedUserDataPfn = PageFrameNumber;
    RtlZeroMemory(SharedUserDataAddress, MM_PAGE_SIZE);

    /* Allocate TSS */
    BlockSize = (sizeof(KTSS) + MM_PAGE_SIZE) & ~(MM_PAGE_SIZE - 1);
    TssAddress = MmAllocateMemoryWithType(BlockSize, LoaderMemoryData);
    if (!TssAddress ||
        !MempPointerToPfn(TssAddress, &TssBasePage))
    {
        UiMessageBox("Can't allocate an aligned TSS.");
        return FALSE;
    }

    /* Allocate space for new GDT + IDT */
    BlockSize = NUM_GDT * sizeof(KGDTENTRY) + NUM_IDT * sizeof(KIDTENTRY);
    NumPages = (BlockSize + MM_PAGE_SIZE - 1) >> MM_PAGE_SHIFT;
    GdtIdt = MmAllocateMemoryWithType((SIZE_T)NumPages * MM_PAGE_SIZE,
                                      LoaderMemoryData);
    if (!GdtIdt ||
        !MempPointerToPfn(GdtIdt, &PageFrameNumber))
    {
        UiMessageBox("Can't allocate aligned pages for GDT+IDT!");
        GdtIdt = NULL;
        return FALSE;
    }

    /* Zero newly prepared GDT+IDT */
    RtlZeroMemory(GdtIdt, (SIZE_T)NumPages * MM_PAGE_SIZE);

    /* Before mapping pages, create the physical page-table hierarchy. */
    if (!MempAllocatePageTables())
    {
        UiMessageBox("Can't allocate AMD64 page tables.");
        return FALSE;
    }

    /* Map KI_USER_SHARED_DATA, APIC and HAL space. */
    if (!WinLdrMapSpecialPages())
    {
        UiMessageBox("Can't map AMD64 special pages.");
        return FALSE;
    }

    return TRUE;
}


VOID
MempDump(VOID)
{
}
