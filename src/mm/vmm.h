#pragma once

#include <stdint.h>
#include "types.h"

/* Page size: 4KB */
#define PG_SIZE 0x1000UL
#define PG_SHIFT 12
#define PG_MASK (~(PG_SIZE - 1))

/* 4-Level Page Table Offsets (x86_64) */
#define PML4_OFFSET(vaddr) (((vaddr) >> 39) & 0x1FF)
#define PDPT_OFFSET(vaddr) (((vaddr) >> 30) & 0x1FF)
#define PD_OFFSET(vaddr) (((vaddr) >> 21) & 0x1FF)
#define PT_OFFSET(vaddr) (((vaddr) >> 12) & 0x1FF)

/* Page Table Entry (PTE) Flags */
#define PTE_PRESENT  (1ULL << 0)
#define PTE_WRITABLE (1ULL << 1)
#define PTE_USER     (1ULL << 2)
#define PTE_PS       (1ULL << 7)  /* Page Size (1GB huge page) */
#define PTE_GLOBAL   (1ULL << 8)

/* Page Directory Entry (PDE) Flags - same as PTE for 4KB pages */
#define PDE_PRESENT  (1ULL << 0)
#define PDE_WRITABLE (1ULL << 1)
#define PDE_USER     (1ULL << 2)

/* Page Map Level 4 Entry (PML4E) Flags */
#define PML4E_PRESENT (1ULL << 0)
#define PML4E_WRITABLE (1ULL << 1)
#define PML4E_USER     (1ULL << 2)

/* 
 * Kernel PML4 page directory base.
 * Defined in vmm.c - 4-level page table for the kernel.
 * Used by vmm_map(), vmm_get_phys(), and vmm_enable_paging().
 */
/* 
 * Kernel PML4 page directory base.
 * Defined in vmm.c - 4-level page table for the kernel.
 * Used by vmm_map(), vmm_get_phys(), and vmm_enable_paging().
 * Read with read_cr3(), written with write_cr3().
 */
extern uint64_t kernel_pml4[512];

/* Initialize virtual memory mapping */
void vmm_init(uint64_t mem_end);

/* Map a virtual address to a physical address */
void vmm_map(uint64_t vaddr, uint64_t paddr, int flags);

/* Get physical address from virtual */
uint64_t vmm_get_phys(uint64_t vaddr);

/* Unmap a virtual address */
void vmm_unmap(uint64_t vaddr);

/* Enable paging (switch to new page tables) */
void vmm_enable_paging(void);