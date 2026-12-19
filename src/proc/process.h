#ifndef PROCESS_H_
#define PROCESS_H_

#include "types.h"

#define PROCS_MAX 16
#define STACK_SIZE 8192 // 8KB Kernel Stack

/* Process states */
typedef enum {
    PROC_UNUSED = 0,
    PROC_EMBRYO,
    PROC_READY,
    PROC_RUNNABLE = 2,
    PROC_RUNNING,
    PROC_SLEEPING,
    PROC_ZOMBIE,
    PROC_EXITED = 5
} proc_state_t;

/* Priority: 0 = highest, 9 = lowest */
#define PRIO_MAX 10

/* Process context for switch.s */
struct context {
    U64 r15;
    U64 r14;
    U64 r13;
    U64 r12;
    U64 r11;
    U64 r10;
    U64 r9;
    U64 r8;
    U64 rbp;
    U64 rdi;
    U64 rsi;
    U64 rdx;
    U64 rcx;
    U64 rbx;
    U64 rax;
    U64 rflags;
};

/* Process state */
struct proc {
    I64 pid;                     // Process ID
    proc_state_t state;          // Process state
    I64 priority;                // Priority (0=highest, 9=lowest)
    U64 sp;                      // Stack Pointer (RSP)
    U8 stack[STACK_SIZE];        // Kernel Stack (8KB)

    U64 sleep_ticks;             // Sleep timer ticks
    I64 exit_code;               // Exit code
    char name[16];               // Process name for debugging

    struct proc *next;           // Next in ready queue
};

// Switch context between processes
extern void switch_context(U64 *prev_sp, U64 *next_sp);
extern void enter_ring3(U64 entry, U64 user_rsp);

extern struct proc procs[PROCS_MAX];
extern struct proc *currentp;
extern I64 next_pid;

/* Process functions */
U0 proc_init(U0);
struct proc *createp(U64 entryp);
U0 yield(U0);

#endif // PROCESS_H_
