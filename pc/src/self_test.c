/*
 *  PC port: --self-test, a check of the host layer that needs no disc and no window (CI runs it
 *  on every platform, see .github/workflows/pc.yml):
 *  - game addresses (adr32.c) round-trip for psx_ram, the scratchpad, a global, a function and a
 *    local on a task thread's stack (on Windows a fiber stack, registered by threads.c);
 *  - task threads (threads.c) switch to a thread, back to main and to the thread again.
 */
#include <stdint.h>
#include <stdio.h>
#include "psx_port.h"

unsigned long OpenTh(unsigned long (*func)(), unsigned long sp, unsigned long gp);
long ChangeTh(unsigned long thread);
long CloseTh(unsigned long thread);

static int failures;
static int steps;
static int self_test_global;

static void check_round_trip(const char *what, const void *p)
{
    uint32_t w = psx_ptr_adr32(p);
    void *back = psx_adr32_ptr(w);
    printf("  %-18s %p -> %#010x -> %p %s\n", what, p, (unsigned)w, back, back == p ? "ok" : "FAILED");
    if (back != p) failures++;
}

static unsigned long task(void)
{
    int local = 0;
    check_round_trip("task stack local", &local);
    steps++;
    ChangeTh(0xFF000000UL);
    steps++;
    for (;;)
        ChangeTh(0xFF000000UL);
    return 0;
}

int pc_self_test(void)
{
    printf("self-test\n");
    check_round_trip("psx_ram", &psx_ram[0x1234]);
    check_round_trip("scratchpad", &psx_scratchpad[0x10]);
    check_round_trip("global", &self_test_global);
    check_round_trip("function", (const void *)(uintptr_t)pc_self_test);

    unsigned long th = OpenTh((unsigned long (*)())task, 0, 0);
    if (th == (unsigned long)-1) {
        printf("  OpenTh FAILED\n");
        return 1;
    }
    ChangeTh(th);
    ChangeTh(th);
    CloseTh(th);
    printf("  thread switches     %s\n", steps == 2 ? "ok" : "FAILED");
    if (steps != 2) failures++;
    printf(failures ? "self-test FAILED\n" : "self-test ok\n");
    return failures ? 1 : 0;
}
