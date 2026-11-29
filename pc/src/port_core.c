/*
 *  PC port: PS1 memory stand-ins and diagnostics shared by the port layer (psx_port.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include "psx_port.h"

/* PS1 main RAM stand-in, the PC extension area after it, and a guard area for reads just past the end */
unsigned char psx_ram[PSX_RAM_SIZE + PSX_RAM_EXT_SIZE + 0x10000] __attribute__((aligned(64)));
unsigned char psx_scratchpad[PSX_SCRATCHPAD_SIZE] __attribute__((aligned(64)));

void psx_mock_hit(const char *func, const char *file, int line)
{
    fprintf(stderr, "[mock] %s (%s:%d)\n", func, file, line);
}

void psx_trap(int code)
{
    fprintf(stderr, "[trap] break 0x%x\n", code);
}

void psx_check_fn(void *fn, const char *what, int index)
{
    if (!fn) fprintf(stderr, "[check] NULL function: %s %d\n", what, index);
}

