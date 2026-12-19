#include "gdt.h"
#include "idt.h"
#include "types.h"

extern void gdt_flush(U64); // this will define ins assm **
extern U8 kernel_stack;     // boot stack in loader.s, 4096 bytes

static void gdt_set_gate(U32 num, U32 base, U32 limit,
                         U8 access, U8 gran);

gdtent_t gdt_entries[7];
gdtptr_t gdt_ptr;
struct tss tss;

static void tss_set_gate(U32 num, U64 base, U32 limit)
{
  /* a 64-bit tss descriptor takes two slots: the usual set_gate
   * fields in the first, then the top half of the base address
   * in the low dword of the second. */
  gdt_set_gate(num, (U32)base, limit, 0x89, 0x00);
  *(U64 *)&gdt_entries[num + 1] = base >> 32;
}

void init_gdt() {
  gdt_ptr.limit = sizeof(gdt_entries) - 1;
  gdt_ptr.base = (U64)&gdt_entries;

  gdt_set_gate(0, 0, 0, 0, 0);                  // Null segment
  gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xAF);   // Kernel Code (ring0, 64-bit)
  gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);   // Kernel Data (ring0)
  gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xAF);   // User Code (ring3, 64-bit)
  gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);   // User Data (ring3)

  tss.rsp0 = (U64)&kernel_stack + 4096; /* boot stack for now,
                                           updated per-process later */
  tss.iopb_offset = sizeof(struct tss); /* no io bitmap */
  tss_set_gate(5, (U64)&tss, sizeof(struct tss) - 1);

  gdt_flush((U64)&gdt_ptr);
  asm volatile("ltr %0" :: "r"((U16)TSS_SEL));
}

// a function to set a gate in the GDT
static void gdt_set_gate(U32 num, U32 base, U32 limit,
                         U8 access, U8 gran) {
  gdt_entries[num].base_low = (base & 0xFFFF);
  gdt_entries[num].base_middle = (base >> 16) & 0xFF;
  gdt_entries[num].base_high = (base >> 24) & 0xFF;
  gdt_entries[num].limit_low = limit & 0xFFFF;
  gdt_entries[num].granularity = (limit >> 16) & 0xF;
  gdt_entries[num].granularity |= gran & 0xF0;
  gdt_entries[num].access = access;
}
