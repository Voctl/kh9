#include "vmm.h"
#include "pmm.h"
#include "pml.h"
#include "../kernel/panic.h"
#include "string.h"

/* 
 * 4-Level Page Tables (x86_64)
 * PML4 -> PDPT -> PD -> PT -> Page
 * Each level has 512 entries
 * PML4 at physical address in kernel_pml4
 */

static uint64_t kernel_pml4[512]
    __attribute__((aligned(PG_SIZE)));

/* 
 * Identity mapping: the first 2MB (0x0 - 0x200000)
 * Uses 1GB huge pages for simplicity in early init
 * Virtual = Physical for this range
 */

static uint64_t kernel_pdpt[512]
    __attribute__((aligned(PG_SIZE)));

/* 
 * Kernel space mapping: 0xFFFF_8000_0000_0000 and up
 * Maps physical memory to high virtual addresses
 * Allows mapping more than 4GB of physical memory
 */

static uint64_t kernel_pd[512]
    __attribute__((aligned(PG_SIZE)));

/* 
 * Page tables for kernel mappings
 * Each PT maps 4KB * 512 = 2MB of virtual space
 * Using 4KB pages for fine-grained control
 */

static uint64_t kernel_pt[512]
    __attribute__((aligned(PG_SIZE)));

/* 
 * Map physical [0, 2MB) to virtual [0, 2MB)
 * Uses 1GB huge page in PDPT entry
 */
static void identity_map_init(void) {
    /* Clear PDPT entries */
    memset(kernel_pdpt, 0, sizeof(kernel_pdpt));

    /* Set PDPT entry 0: 1GB page, physical 0x0, writable, user */
    kernel_pdpt[0] = PML4E_PRESENT | PML4E_WRITABLE | PTE_PS | PTE_GLOBAL;

    /* Now set PDE entries for the first 2MB using 2MB pages? */
    /* Actually with 1GB page, PDPT[0] covers 0x0 - 0x1000000 (1GB) */
    /* But we only need first 2MB, so this is fine */
}

/* 
 * Map physical memory starting at 1MB boundary
 * Uses 4KB pages via PD -> PT hierarchy
 * Maps 0x100000 (1MB) to virtual 0x100000
 */

static void kernel_map_init(void) {
    /* Clear PD entries */
    memset(kernel_pd, 0, sizeof(kernel_pd));

    /* Set up PT entries for kernel memory */
    /* We'll map kernel starting at HIGHER_KERNEL_OFFSET */
}

/* 
 * Map virtual address vaddr to physical paddr
 * Allocates page tables if needed using PMM
 */
void vmm_map(uint64_t vaddr, uint64_t paddr, int flags) {
    int i;
    uint64_t *pml4 = kernel_pml4;
    uint64_t *pdpt;
    uint64_t *pd;
    uint64_t *pt;

    /* Ensure page-aligned */
    vaddr &= ~(PG_SIZE - 1);
    paddr &= ~(PG_SIZE - 1);

    /* 1. Ensure PML4 entry exists */
    if (!(pml4[PML4_OFFSET(vaddr)] & PML4E_PRESENT)) {
        /* Allocate a physical page for PDPT */
        uint64_t pdpt_phys = pmm_alloc();
        if (!pdpt_phys)
            kernel_panic("Out of memory allocating PDPT");

        /* Clear the PDPT page */
        pdpt = (uint64_t *)pmm_phys_to_virt(pdpt_phys);
        memset(pdpt, 0, PG_SIZE);

        /* Set PML4 entry */
        pml4[PML4_OFFSET(vaddr)] = pdpt_phys | PML4E_PRESENT | PML4E_WRITABLE
                                     | (flags & (PTE_USER | PTE_WRITABLE));
    }

    /* 2. Ensure PDPT entry exists */
    pdpt = (uint64_t *)pmm_phys_to_virt(
        pml4[PML4_OFFSET(vaddr)] & ~0xFFF);

    if (!(pdpt[PDPT_OFFSET(vaddr)] & PDE_PRESENT)) {
        /* Allocate a physical page for PD */
        uint64_t pd_phys = pmm_alloc();
        if (!pd_phys)
            kernel_panic("Out of memory allocating PD");

        /* Clear the PD page */
        pd = (uint64_t *)pmm_phys_to_virt(pd_phys);
        memset(pd, 0, PG_SIZE);

        /* Set PDPT entry */
        pdpt[PDPT_OFFSET(vaddr)] = pd_phys | PDE_PRESENT | PDE_WRITABLE
                                   | (flags & (PTE_USER | PTE_WRITABLE));
    }

    /* 3. Ensure PD entry exists */
    pd = (uint64_t *)pmm_phys_to_virt(
        pdpt[PDPT_OFFSET(vaddr)] & ~0xFFF);

    if (!(pd[PD_OFFSET(vaddr)] & PDE_PRESENT)) {
        /* Allocate a physical page for PT */
        uint64_t pt_phys = pmm_alloc();
        if (!pt_phys)
            kernel_panic("Out of memory allocating PT");

        /* Clear the PT page */
        pt = (uint64_t *)pmm_phys_to_virt(pt_phys);
        memset(pt, 0, PG_SIZE);

        /* Set PD entry */
        pd[PD_OFFSET(vaddr)] = pt_phys | PDE_PRESENT | PDE_WRITABLE
                               | (flags & (PTE_USER | PTE_WRITABLE));
    }

    /* 4. Set PT entry to map to physical page */
    pt = (uint64_t *)pmm_phys_to_virt(
        pd[PD_OFFSET(vaddr)] & ~0xFFF);

    /* Clear any existing entry */
    memset(pt, 0, PG_SIZE);

    /* Set PT entry */
    pt[PT_OFFSET(vaddr)] = paddr | PDE_PRESENT | PDE_WRITABLE
                           | (flags & (PTE_USER | PTE_WRITABLE));
}

/* 
 * Get physical address from virtual address
 * Returns 0 if not mapped
 */
uint64_t vmm_get_phys(uint64_t vaddr) {
    uint64_t *pml4 = kernel_pml4;
    uint64_t *pdpt;
    uint64_t *pd;
    uint64_t *pt;

    vaddr &= ~(PG_SIZE - 1);

    /* Check PML4 */
    if (!(pml4[PML4_OFFSET(vaddr)] & PML4E_PRESENT))
        return 0;

    /* Check PDPT */
    pdpt = (uint64_t *)pmm_phys_to_virt(
        pml4[PML4_OFFSET(vaddr)] & ~0xFFF);

    if (!(pdpt[PDPT_OFFSET(vaddr)] & PDE_PRESENT))
        return 0;

    /* Check PD */
    pd = (uint64_t *)pmm_phys_to_virt(
        pdpt[PDPT_OFFSET(vaddr)] & ~0xFFF);

    if (!(pd[PD_OFFSET(vaddr)] & PDE_PRESENT))
        return 0;

    /* Check PT */
    pt = (uint64_t *)pmm_phys_to_virt(
        pd[PD_OFFSET(vaddr)] & ~0xFFF);

    if (!(pt[PT_OFFSET(vaddr)] & PDE_PRESENT))
        return 0;

    /* Return physical page frame number * page size */
    return (pt[PT_OFFSET(vaddr)] & ~PG_MASK);
}

/* 
 * Initialize virtual memory system
 * Called after PMM is initialized and identity mapping is set up
 */
void vmm_init(uint64_t mem_end) {
    /* 1. Set up PML4 kernel table */
    memset(kernel_pml4, 0, sizeof(kernel_pml4));

    /* 2. Set up identity mapping for first 1GB */
    /* PDPT entry 0 covers 0x0 - 0x1000000 (1GB) */
    /* We'll use 4KB pages via PD->PT for now */

    /* 3. Map kernel space: 0xFFFF_8000_0000_0000 */
    /* This maps physical memory at high virtual addresses */

    /* For now, set up a basic identity mapping using 1GB pages */
    /* Actually, let's use the existing PMM-mapped memory */

    /* Map physical memory in chunks using 4KB pages */
    uint64_t paddr = 0;
    while (paddr < mem_end) {
        /* Map 2MB chunks using PDPT 1GB pages initially,
         * then fall back to 4KB pages */
        vmm_map(paddr, paddr,
                PTE_PRESENT | PTE_WRITABLE); /* Kernel-only, no user */

        paddr += 2 * 1024 * 1024; /* 2MB step */
        if (paddr > mem_end)
            paddr = mem_end;
    }

    /* 4. Store kernel PML4 pointer for later use */
    ::kernel_pml4 = kernel_pml4;
}

/* 
 * Enable paging by writing CR0.PG, CR4.PAE, and IA32_EFER.LME
 * Must be called after page tables are set up
 */
void vmm_enable_paging(void) {
    uint64_t cr0, cr4;
    uint64_t msr;

    /* 1. Write CR3 with physical address of PML4 */
    /* Page-aligned, so lower 12 bits are 0 */
    asm volatile("mov %0, %%cr3" :: "a"(kernel_pml4));

    /* 2. Set PAE flag in CR4 (Physical Address Extension) */
    /* Required for long mode and 4-level paging */
    asm volatile("mov %%cr4, %0" : "=a"(cr4));
    cr4 |= (1ULL << 5); /* PAE bit */
    asm volatile("mov %0, %%cr4" :: "a"(cr4));

    /* 2. Set LME (Long Mode Enable) in IA32_EFER MSR */
    asm volatile("mov $0xC0000080, %%ecx\n"
                 "rdmsr\n"
                 "or $0x100, %%eax\n" /* Set LME bit */
                 "wrmsr");

    /* 3. Enable paging in CR0 */
    asm volatile("mov %%cr0, %0" : "=a"(cr0));
    cr0 |= (1ULL << 31); /* PG bit */
    asm volatile("mov %0, %%cr0" :: "a"(cr0));
}

/* 
 * Convert a physical address to a virtual address
 * Only works for addresses already mapped by VMM
 */
void *pmm_phys_to_virt(uint64_t paddr) {
    /* Simple: return the address if it's in kernel space */
    /* In a real OS, would need to find the PML4 entry */
    return (void *)paddr;
}