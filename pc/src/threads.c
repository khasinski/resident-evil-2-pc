/*
 *  PC port: LIBAPI threads for the game's task monitor (MONITOR.C).
 *
 *  Cooperative coroutines with the PS1 ChangeTh semantics: ChangeTh(th) saves
 *  the running context and resumes th; the main thread is 0xFF000000. Each OpenTh'd thread gets its
 *  own host stack; the PS1 stack pointer the game passes (TASKn_STACK_TOP, 1.8 KB apart inside
 *  psx_ram) is ignored, host frames are far larger than CCPSX's. The game keeps addresses of the
 *  tasks' locals in 32-bit words, so the stacks need 32-bit game addresses (adr32.c): on POSIX
 *  they are static (in the data region), on Windows each fiber registers its stack when it starts.
 *
 *  POSIX: ucontext (deprecated on macOS but still provided). Windows: fibers.
 */
#if !defined(_WIN32)
#define _XOPEN_SOURCE 700
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE 1
#endif
#include <ucontext.h>
#else
#include <windows.h>
#include "psx_port.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

#define TH_MAX   8                      /* slot 0 = main thread */
#define TH_STACK (512 * 1024)
#define TH_MAIN  0xFF000000UL

typedef struct {
    int used;
    unsigned long (*func)(void);
#if defined(_WIN32)
    void *fiber;
#else
    ucontext_t ctx;
#endif
} HostThread;

static HostThread threads[TH_MAX];
#if !defined(_WIN32)
static unsigned char stacks[TH_MAX][TH_STACK] __attribute__((aligned(16)));
#endif
static int current;                     /* index into threads, 0 = main */

long ChangeTh(unsigned long thread);

static void thread_body(void)
{
    HostThread *t = &threads[current];
    t->func();
    /* a PS1 thread that returns has nowhere to go: park it and go back to main for good */
    t->used = 0;
    for (;;)
        ChangeTh(TH_MAIN);
}

#if defined(_WIN32)
static void CALLBACK fiber_entry(void *arg)
{
    /* the system allocated this stack: give it game addresses, the game keeps the addresses of
       task locals in 32-bit words (adr32.c) */
    MEMORY_BASIC_INFORMATION mbi;
    NT_TIB *tib = (NT_TIB *)NtCurrentTeb();
    VirtualQuery(&mbi, &mbi, sizeof mbi);
    psx_adr32_set_stack(current, mbi.AllocationBase,
                        (size_t)((char *)tib->StackBase - (char *)mbi.AllocationBase));
    (void)arg;
    thread_body();
}
#else
static void context_entry(void) { thread_body(); }
#endif

static int th_index(unsigned long th)
{
    if ((th & 0xFF000000UL) != TH_MAIN || (th & 0xFFFF) >= TH_MAX)
        return -1;
    return (int)(th & 0xFFFF);
}

unsigned long OpenTh(unsigned long (*func)(), unsigned long sp, unsigned long gp)
{
    int i;
    (void)sp; (void)gp;
    for (i = 1; i < TH_MAX; i++)
        if (!threads[i].used && i != current)
            break;
    if (i == TH_MAX)
        return (unsigned long)-1;
    HostThread *t = &threads[i];
    t->func = (unsigned long (*)(void))func;
#if defined(_WIN32)
    if (!threads[0].fiber)
        threads[0].fiber = ConvertThreadToFiber(NULL);
    if (t->fiber)
        DeleteFiber(t->fiber);
    t->fiber = CreateFiberEx(64 * 1024, TH_STACK, FIBER_FLAG_FLOAT_SWITCH, fiber_entry, NULL);
    if (!t->fiber)
        return (unsigned long)-1;
#else
    getcontext(&t->ctx);
    t->ctx.uc_stack.ss_sp = stacks[i];
    t->ctx.uc_stack.ss_size = TH_STACK;
    t->ctx.uc_link = NULL;
    makecontext(&t->ctx, context_entry, 0);
#endif
    t->used = 1;
    return TH_MAIN | (unsigned long)i;
}

long CloseTh(unsigned long thread)
{
    int i = th_index(thread);
    if (i <= 0)
        return 0;
    /* the stack stays allocated: a thread may close itself and still run until it switches away */
    threads[i].used = 0;
    return 1;
}

long ChangeTh(unsigned long thread)
{
    int to = th_index(thread);
    int from = current;
    if (to < 0 || to == from)
        return 0;
    if (to != 0 && !threads[to].used)
        return 0;
    current = to;
#if defined(_WIN32)
    if (!threads[0].fiber)
        threads[0].fiber = ConvertThreadToFiber(NULL);
    SwitchToFiber(threads[to].fiber);
#else
    swapcontext(&threads[from].ctx, &threads[to].ctx);
#endif
    return 1;
}

/* the game stores it in each TCB and hands it back to OpenTh, which ignores it */
unsigned long GetGp(void) { return 0; }
