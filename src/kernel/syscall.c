/* syscall entry, called from isr_handler on int 0x80.
 * numbers: 1 = write, 2 = exit, 3 = read, 4 = open, 5 = close.
 * user pointers are checked against the USER bits in the
 * boot page tables (2MiB granularity for now). */

#include "../arch/x86_64/cpu/isr.h"
#include "../proc/process.h"
#include "../fs/vfs.h"
#include "types.h"

extern U64 p2_table[]; /* loader.s, shared with kernel.c */

static int user_range_ok(U64 ptr, U64 len)
{
    if (len == 0) return 1;
    if (ptr + len < ptr) return 0; /* wrapped around */
    return (p2_table[ptr >> 21] & 4) &&
           (p2_table[(ptr + len - 1) >> 21] & 4);
}

void syscall_handler(registers_t *regs)
{
    switch (regs->rax) {
    case 1:
        if (!user_range_ok(regs->rsi, regs->rdx)) { regs->rax = -1; break; }
        regs->rax = vfs_write((I64)regs->rdi, (U8 *)regs->rsi,
                              (U32)regs->rdx);
        break;

    case 2:
        if (currentp) {
            currentp->state = PROC_EXITED;
            currentp->exit_code = (I64)regs->rdi;
        }
        yield();
        regs->rax = -1; /* never reached: exited procs are not rescheduled */
        break;

    case 3:
        if (!user_range_ok(regs->rsi, regs->rdx)) { regs->rax = -1; break; }
        regs->rax = vfs_read((I64)regs->rdi, (U8 *)regs->rsi,
                             (U32)regs->rdx);
        break;

    case 4: { /* open(path): copy the name in first, it is not ours */
        char path[13];
        U32 i = 0;
        regs->rax = -1;
        while (i < sizeof(path) - 1 && user_range_ok(regs->rdi + i, 1)) {
            path[i] = ((char *)regs->rdi)[i];
            if (path[i] == '\0') {
                regs->rax = vfs_open(path);
                break;
            }
            i++;
        }
        break;
    }

    case 5:
        regs->rax = vfs_close((I64)regs->rdi);
        break;

    default:
        regs->rax = -1;
        break;
    }
}
