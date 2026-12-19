#ifndef GDT_H
#define GDT_H

#include "types.h"

#define USER_CODE_SEL 0x1B /* index 3, rpl 3 */
#define USER_DATA_SEL 0x23 /* index 4, rpl 3 */
#define TSS_SEL       0x28 /* index 5 */

struct gdt_entries {
  U16 limit_low;
  U16 base_low;
  U8 base_middle;
  U8 access;
  U8 granularity;
  U8 base_high;
} __attribute__((packed));
typedef struct gdt_entries gdtent_t;

struct gdt_ptr {
  U16 limit;
  U64 base;
} __attribute__((packed));
typedef struct gdt_ptr gdtptr_t;

/* long-mode tss. only rsp0 matters for us: it's the kernel
 * stack the cpu switches to when coming from ring3. */
struct tss {
  U32 reserved0;
  U64 rsp0, rsp1, rsp2;
  U64 reserved1;
  U64 ist[7];
  U64 reserved2;
  U16 reserved3;
  U16 iopb_offset;
} __attribute__((packed));

extern gdtent_t gdt_entries[7];
extern struct tss tss;

void init_gdt();

#endif
