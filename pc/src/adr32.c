/*
 *  PC port: 32-bit addresses for the game's address words.
 *
 *  The PS1 code keeps addresses in 32-bit words all over: relocated pointer tables inside disc
 *  files, ULONG fields of work structures, the Free[] scratch areas of enemy works. On a 64-bit
 *  host those words cannot hold a host pointer, and changing them would change the layouts the
 *  disc data and the game's offsets depend on. Instead the port gives every memory region the game
 *  can address a 32-bit address range of its own, and converts at the places where a word becomes
 *  a pointer again (ADR32_PTR) or a pointer is stored in a word (PTR_ADR32), see def/TYPES.H:
 *
 *    0x1F800000  scratchpad (psx_scratchpad), as on the PS1
 *    0x40000000  the executable's data and bss (game globals, psx_ram itself, thread stacks)
 *    0x60000000  the executable's code (function pointers in tables)
 *    0x70000000  Windows: task thread stacks (fibers have system-allocated stacks, registered by
 *                threads.c; elsewhere the stacks are static and lie in the data region)
 *    0x80000000  PS1 main RAM (psx_ram), as on the PS1; 0x00 and 0xA0 mirrors map there too;
 *                0x80200000 on: the PC extension of psx_ram
 *
 *  Offsets keep working: a word plus a byte offset stays inside its region, so the game's in-place
 *  relocation (offset + base address) and pointer arithmetic on words behave as on the PS1.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#if defined(__APPLE__)
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#endif
#include "psx_port.h"

typedef struct { uintptr_t base; uintptr_t size; uint32_t adr; const char *name; } Region;

enum { R_SPAD, R_RAM, R_DATA, R_CODE, R_STACK, R_COUNT = R_STACK + PSX_ADR32_STACKS };
#define STACK_ADR  0x70000000u
#define STACK_SPAN 0x00100000u          /* address range per thread stack */
static Region regions[R_COUNT];
static int ready;

#if defined(__linux__)
extern char __executable_start[], etext[], __data_start[], _end[];
#elif defined(_WIN32)
#include <windows.h>
#endif

static void segment(int i, const char *seg, uint32_t adr, const char *name)
{
#if defined(__APPLE__)
    unsigned long size = 0;
    uint8_t *p = getsegmentdata(&_mh_execute_header, seg, &size);
    regions[i] = (Region){ (uintptr_t)p, size, adr, name };
#else
    (void)seg; (void)adr; (void)name; (void)i;
#endif
}

static void init(void)
{
    ready = 1;
    regions[R_SPAD] = (Region){ (uintptr_t)psx_scratchpad, PSX_SCRATCHPAD_SIZE, 0x1F800000u, "scratchpad" };
    regions[R_RAM] = (Region){ (uintptr_t)psx_ram, PSX_RAM_SIZE + PSX_RAM_EXT_SIZE, 0x80000000u, "ram" };
#if defined(__APPLE__)
    segment(R_DATA, "__DATA", 0x40000000u, "data");
    segment(R_CODE, "__TEXT", 0x60000000u, "code");
#elif defined(__linux__)
    regions[R_DATA] = (Region){ (uintptr_t)__data_start, (uintptr_t)(_end - __data_start), 0x40000000u, "data" };
    regions[R_CODE] = (Region){ (uintptr_t)__executable_start, (uintptr_t)(etext - __executable_start), 0x60000000u, "code" };
#elif defined(_WIN32)
    {
        uint8_t *image = (uint8_t *)GetModuleHandleA(NULL);
        IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
        IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
        uintptr_t lo = UINTPTR_MAX, hi = 0, clo = UINTPTR_MAX, chi = 0;
        for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, s++) {
            uintptr_t a = (uintptr_t)image + s->VirtualAddress, e = a + s->Misc.VirtualSize;
            if (s->Characteristics & IMAGE_SCN_MEM_EXECUTE) { if (a < clo) clo = a; if (e > chi) chi = e; }
            else if (s->Characteristics & IMAGE_SCN_MEM_WRITE) { if (a < lo) lo = a; if (e > hi) hi = e; }
        }
        regions[R_DATA] = (Region){ lo, hi - lo, 0x40000000u, "data" };
        regions[R_CODE] = (Region){ clo, chi - clo, 0x60000000u, "code" };
    }
#endif
    for (int i = 0; i < R_STACK; i++)
        if (regions[i].size > 0x20000000u) {
            fprintf(stderr, "[adr32] region %s too large (%#lx bytes)\n", regions[i].name, (unsigned long)regions[i].size);
            regions[i].size = 0x20000000u;
        }
}

void psx_adr32_set_stack(int slot, const void *base, size_t size)
{
    if (slot < 0 || slot >= PSX_ADR32_STACKS)
        return;
    if (!ready) init();
    if (size > STACK_SPAN) {
        fprintf(stderr, "[adr32] thread stack %d too large (%#zx bytes)\n", slot, size);
        size = STACK_SPAN;
    }
    regions[R_STACK + slot] = (Region){ (uintptr_t)base, size, STACK_ADR + (uint32_t)slot * STACK_SPAN, "stack" };
}

uint32_t psx_ptr_adr32(const void *p)
{
    uintptr_t a = (uintptr_t)p;
    if (!a) return 0;
    if (!ready) init();
    /* psx_ram and the scratchpad first: they lie inside the data segment too */
    for (int i = 0; i < R_COUNT; i++)
        if (a - regions[i].base < regions[i].size)
            return regions[i].adr + (uint32_t)(a - regions[i].base);
    if (a <= 0xFFFFFFFFu)
        return (uint32_t)a;     /* already a 32-bit value (a small integer cast to a pointer) */
    static int warned;
    if (warned++ < 16)
        fprintf(stderr, "[adr32] %p is outside every game region (called from %p)\n", p, __builtin_return_address(0));
    return 0xDEAD0000u;
}

void *psx_adr32_ptr(uint32_t w)
{
    if (!w) return NULL;
    if (!ready) init();
    switch (w >> 29) {
    case 0: case 4: case 5:     /* 0x00000000 / 0x80000000 / 0xA0000000: PS1 RAM and its mirrors */
        if ((w & 0x1FFFFFFFu) < PSX_RAM_SIZE + PSX_RAM_EXT_SIZE + 0x10000)
            return &psx_ram[w & 0x1FFFFFFFu];
        if ((w & 0x1FFFFC00u) == 0x1F800000u)
            return &psx_scratchpad[w & 0x3FF];
        break;
    case 2:                     /* 0x40000000: data */
        if (w - regions[R_DATA].adr < regions[R_DATA].size)
            return (void *)(regions[R_DATA].base + (w - regions[R_DATA].adr));
        break;
    case 3:                     /* 0x60000000: code; 0x70000000: thread stacks */
        if (w >= STACK_ADR) {
            uint32_t k = (w - STACK_ADR) / STACK_SPAN;
            if (k < PSX_ADR32_STACKS && w - regions[R_STACK + k].adr < regions[R_STACK + k].size)
                return (void *)(regions[R_STACK + k].base + (w - regions[R_STACK + k].adr));
            break;
        }
        if (w - regions[R_CODE].adr < regions[R_CODE].size)
            return (void *)(regions[R_CODE].base + (w - regions[R_CODE].adr));
        break;
    }
    static int warned;
    if (warned++ < 16)
        fprintf(stderr, "[adr32] word %#x is not a game address (called from %p)\n", w, __builtin_return_address(0));
    return (void *)(uintptr_t)w;
}
