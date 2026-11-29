/* PSY-Q <LIBGS.H> for the PC port: PsyZ's <libgs.h> (case-sensitive hosts need the upper-case name). */
#include "psx_port.h"
#include_next <libgs.h>
/* LIBGS matrix globals the game reads and PsyZ's libgs.h does not declare (pc/src/libgs.c) */
#ifndef BIO2_PC_LIBGS_GLOBALS
#define BIO2_PC_LIBGS_GLOBALS
extern MATRIX GsIDMATRIX;
extern MATRIX GsIDMATRIX2;
extern MATRIX GsWSMATRIX;
extern MATRIX GsLIGHTWSMATRIX;
extern MATRIX GsMWSMATRIX;
#endif
