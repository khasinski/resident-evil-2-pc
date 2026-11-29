/*
 *  Resident Evil 2 DS -> native PC port (64-bit, PsyZ)
 *
 *  psx_port.h - shared definitions for the PC port layer. Included by every PSY-Q wrapper header in
 *  pc/include/psyq, so game code sees it through its usual <LIBGPU.H> & co. includes.
 *
 *  The game is compiled natively for a 64-bit host and linked against PsyZ (third_party/psyz).
 *  PLATFORM_PC marks the game-code changes the port needs (no PS1 hardware at fixed addresses,
 *  64-bit pointers); the other branch is the original PS1 code.
 */
#ifndef PSX_PORT_H
#define PSX_PORT_H

#ifndef PLATFORM_PC
#define PLATFORM_PC 1
#endif
#ifndef __psyz
#define __psyz 1
#endif

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void psx_mock_hit(const char *func, const char *file, int line);

/* host C library calls the port's development code in game files makes (an implicit declaration
 * would return int and cut the pointer) */
char *getenv(const char *name);
int sscanf(const char *str, const char *format, ...);

/* enemy overlay dispatch: PS1 overlay-bank address -> function (pc/src/em_ovl.c) */
void *psx_em_resolve(void *p);

/* debug: reports a function pointer outside the executable before it is called */
void psx_check_fn(void *fn, const char *what, int index);

/* PS1 "break <code>" debugger trap (MAIN.H trap()) */
void psx_trap(int code);

/* call at the top of every function that is only a stand-in */
#define PSX_MOCK()                                              \
    do {                                                        \
        static int psx_mock_seen_;                              \
        if (!psx_mock_seen_) {                                  \
            psx_mock_seen_ = 1;                                 \
            psx_mock_hit(__func__, __FILE__, __LINE__);         \
        }                                                       \
    } while (0)

/*
 *  PS1 memory stand-ins. The game addresses fixed PS1 RAM locations (0x80000000-0x801FFFFF) and
 *  the 1 KB scratchpad (0x1F800000); psx_ram/psx_scratchpad replace them and PSX_ADDR() remaps a
 *  PS1 address into psx_ram. The result is a full 64-bit host address.
 */
#define PSX_RAM_SIZE        0x200000
#define PSX_SCRATCHPAD_SIZE 0x400
/* PC only: psx_ram continues past the PS1's 2 MB with an extension area (PS1 addresses
 * 0x80200000-0x803FFFFF) for buffers that outgrow their PS1 place on a 64-bit host, chiefly GPU
 * packet buffers: PsyZ primitives are 12 bytes larger than the PS1's (def/MEM_MAP.H PC_EXT_ADDR). */
#define PSX_RAM_EXT_SIZE    0x200000

extern unsigned char psx_ram[];
extern unsigned char psx_scratchpad[PSX_SCRATCHPAD_SIZE];

#define PSX_ADDR(a)     ((uintptr_t)&psx_ram[(uintptr_t)(a) & 0x1FFFFF])
#define PSX_SPAD_ADDR   ((uintptr_t)&psx_scratchpad[0])

/* 32-bit game addresses for host pointers and back (pc/src/adr32.c) */
uint32_t psx_ptr_adr32(const void *p);
void *psx_adr32_ptr(uint32_t w);
/* a task thread stack the host allocated (Windows fibers): gives it game addresses */
#define PSX_ADR32_STACKS 8
void psx_adr32_set_stack(int slot, const void *base, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* PSX_PORT_H */
