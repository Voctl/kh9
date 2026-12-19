#include "process.h"
#include "../arch/x86_64/cpu/gdt.h"
#include "types.h"

/* Global process table */
struct proc procs[PROCS_MAX];
struct proc *currentp = 0;

/* Next process ID */
I64 next_pid = 1;

/* Ready queues per priority level */
#define PRIO_QUEUES PRIO_MAX
struct proc *run_queues[PRIO_QUEUES];

/* Initialize process table */
U0 proc_init(U0)
{
    int i;

    /* Set process IDs and mark as unused */
    for (i = 0; i < PROCS_MAX; i++) {
        procs[i].pid = i + 1;
        procs[i].state = PROC_UNUSED;
        procs[i].priority = 0;          /* Default: medium priority */
        procs[i].sleep_ticks = 0;
        procs[i].exit_code = 0;
        procs[i].name[0] = '\0';
        procs[i].next = 0;
    }

    /* Clear ready queues */
    int j;
    for (j = 0; j < PRIO_QUEUES; j++) {
        run_queues[j] = 0;
    }

    next_pid = 1;
}

/* Exit current process and switch to another */
U0 proc_exit(U0)
{
    if (currentp) {
        currentp->state = PROC_EXITED;
        currentp->exit_code = 0;
    }
    yield();
    /* Should never reach here */
    while (1)
        ;
}

/* Create a new process */
struct proc *createp(U64 entryp)
{
    int i;
    struct proc *proc = 0;

    /* Find an unused process slot */
    for (i = 0; i < PROCS_MAX; i++) {
        if (procs[i].state == PROC_UNUSED) {
            proc = &procs[i];
            break;
        }
    }

    if (!proc)
        return 0; /* No process slots available */

    /* Set up process */
    proc->pid = next_pid++;
    proc->priority = 4;            /* Default medium priority */
    proc->sleep_ticks = 0;
    proc->exit_code = 0;
    proc->name[0] = '\0';
    proc->next = 0;

    /* Set up kernel stack */
    U64 *sp = (U64 *)&proc->stack[STACK_SIZE];
    /* Push context registers for context switch */
    *(--sp) = (U64)proc_exit;     /* Return address - return to proc_exit */
    *(--sp) = entryp;             /* Entry point: start address */
    *(--sp) = 0x202;              /* rflags: interrupts enabled, IOPL */
    /* 15 general registers - zeroed for now */
    for (i = 0; i < 15; i++) {
        *(--sp) = 0;
    }

    proc->sp = (U64)sp;
    proc->state = PROC_RUNNABLE;

    /* Add to run queue at current priority */
    proc->next = run_queues[proc->priority];
    run_queues[proc->priority] = proc;

    return proc;
}

/* yield: switch to another process */
U0 yield(U0)
{
    struct proc *next = 0;
    int i;
    int cur = currentp ? (int)(currentp - procs) : -1;

    /* plain round-robin over the proc slots for now.
     * priorities are recorded but not enforced yet. */
    for (i = 1; i <= PROCS_MAX; i++) {
        int idx = (cur + i + PROCS_MAX) % PROCS_MAX;
        if (procs[idx].state == PROC_RUNNABLE && &procs[idx] != currentp) {
            next = &procs[idx];
            break;
        }
    }

    if (!next || next == currentp)
        return;

    struct proc *prev = currentp;
    currentp = next;
    currentp->state = PROC_RUNNING;

    /* Reset time quantum for the new process */
    currentp->sleep_ticks = 0;

    /* ring3 -> ring0 goes through tss.rsp0, keep it on the
     * incoming proc's kernel stack */
    tss.rsp0 = (U64)&next->stack[STACK_SIZE];

    if (prev) {
        if (prev->state == PROC_RUNNING)
            prev->state = PROC_RUNNABLE;
        switch_context(&prev->sp, &next->sp);
    } else {
        U64 dummy_sp;
        switch_context(&dummy_sp, &next->sp);
    }
}