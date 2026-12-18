#include "process.h"
#include "types.h"

/* Global process table */
struct proc procs[PROCS_MAX];
struct proc *currentp = 0;

/* Next process ID */
I64 next_pid = 1;

/* Ready queues per priority level */
#define PRIO_QUEUES PRIO_MAX
struct proc *run_queues[PRIO_QUEUES];

/* Current scheduling priority */
I64 current_priority = 0;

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
    int idx;
    I64 startpid;

    /* If no current process, pick any runnable process */
    if (!currentp) {
        for (i = 0; i < PRIO_QUEUES; i++) {
            if (run_queues[i]) {
                next = run_queues[i];
                break;
            }
        }
    } else {
        /* Multi-level round-robin scheduling */
        startpid = currentp ? currentp->pid : 0;

        /* First, try to find another process at the same priority */
        if (currentp) {
            /* Look for next runnable process at same priority */
            i = 0;
            while (i < PROCS_MAX) {
                idx = (startpid - 1 + i) % PROCS_MAX;
                if (idx < 0)
                    idx += PROCS_MAX;
                if (procs[idx].state == PROC_RUNNABLE &&
                    procs[idx].priority == current_priority &&
                    &procs[idx] != currentp) {
                    next = &procs[idx];
                    break;
                }
                i++;
            }
        }

        /* If nothing at same priority, try lower priorities (aging) */
        if (!next) {
            int p;
            for (p = current_priority - 1; p >= 0; p--) {
                for (i = 0; i < PROCS_MAX; i++) {
                    if (procs[i].state == PROC_RUNNABLE &&
                        procs[i].priority == p) {
                        /* Age: promote to current priority */
                        procs[i].priority = current_priority;
                        next = &procs[i];
                        break;
                    }
                }
                if (next)
                    break;
            }
        }

        /* Last resort: any runnable process */
        if (!next) {
            for (i = 0; i < PROCS_MAX; i++) {
                if (procs[i].state == PROC_RUNNABLE) {
                    next = &procs[i];
                    break;
                }
            }
        }
    }

    if (!next || next == currentp)
        return;

    struct proc *prev = currentp;
    currentp = next;
    currentp->state = PROC_RUNNING;

    /* Reset time quantum for the new process */
    currentp->sleep_ticks = 0;

    if (prev) {
        if (prev->state == PROC_RUNNING) {
            prev->state = PROC_RUNNABLE;
            /* Put back at appropriate priority queue */
            if (prev->next)
                prev->next = run_queues[prev->priority];
            else
                run_queues[prev->priority] = prev;
        }
        switch_context(&prev->sp, &next->sp);
    } else {
        U64 dummy_sp;
        switch_context(&dummy_sp, &next->sp);
    }
}