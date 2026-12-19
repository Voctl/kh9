/* syscall entry, called from isr_handler on int 0x80.
 * numbers: 1 = write(fd, buf, len), 2 = exit(code).
 * buf pointers are trusted for now; real copyin comes
 * with the first ring3 program. */

#include "../arch/x86_64/cpu/isr.h"
#include "../proc/process.h"
#include "../fs/vfs.h"
#include "types.h"

void syscall_handler(registers_t *regs)
{
    switch (regs->rax) {
    case 1:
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

    default:
        regs->rax = -1;
        break;
    }
}
