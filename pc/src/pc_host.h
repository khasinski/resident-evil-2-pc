/*
 *  PC port: host-side helpers shared by the port's own files (disc image, ...). No PsyZ or SDL
 *  types, so game-side files can include it.
 */
#ifndef PC_HOST_H
#define PC_HOST_H

#include <stdio.h>

/* disc.c: tells Leon's disc (1) from Claire's (2) in a CUE sheet or raw track 1 BIN; 0 when the
 * image is not the USA Dual Shock release. serial receives the boot file name (SLUS_007.48). */
int pc_disc_identify(const char *path, char *serial, int cap);

#endif
