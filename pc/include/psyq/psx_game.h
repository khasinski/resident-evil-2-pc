/*
 *  PC port: forced into every game unit (CMakeLists.txt, -include). The PS1 sources call several
 *  library functions without a prototype in scope; on a 64-bit host an implicit declaration
 *  returns int, which cuts returned pointers (firstfile/nextfile, ApplyMatrixSV...), and the
 *  PSY-Q file calls (open/read/write/close/lseek on "bu00:" memory card paths) would reach the
 *  host C library instead of PsyZ's psyz_open & co. The PsyZ headers declare and rename them.
 */
#ifndef PSX_GAME_H
#define PSX_GAME_H
#include "psx_port.h"
#include <psyz.h>
#include <libapi.h>
#include <libetc.h>
#include <libgte.h>
#include <libgpu.h>

/* LIBGTE functions PsyZ does not declare (pc/src/libgte_extra.c, PsyZ's decompiled libgte) */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
MATRIX *MatrixNormal(MATRIX *m, MATRIX *n);
void MatrixNormal_0(MATRIX *m, MATRIX *n);
void MatrixNormal_2(MATRIX *m, MATRIX *n);

/* the game's printf-style text functions (MOJIDISP.H) are variadic on the PC: a call without a
 * prototype would pass the extra arguments where a variadic callee does not look for them */
int Print8(unsigned x, unsigned y, unsigned c, unsigned p, unsigned char *pPtr, ...);
int Print14(unsigned x, unsigned y, unsigned c, unsigned p, unsigned char *pPtr, ...);
#endif
