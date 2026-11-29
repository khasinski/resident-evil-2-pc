/*
 *  PSY-Q <LIBPAD.H> compatibility for the PC port (DualShock controller library).
 *
 *  PsyZ implements the library (libetc.c); this header only adds the constants.
 */
#ifndef PSYQ_LIBPAD_H
#define PSYQ_LIBPAD_H

#include "psx_port.h"

#define PadStateDiscon   0
#define PadStateFindPad  1
#define PadStateFindCTP1 2
#define PadStateFindCTP2 3
#define PadStateReqInfo  4
#define PadStateExecCmd  5
#define PadStateStable   6

#define InfoModeCurID     1
#define InfoModeCurExID   2
#define InfoModeCurExOffs 3
#define InfoModeIdTable   4

#define InfoActFunc 1
#define InfoActSub  2
#define InfoActSize 3
#define InfoActCurr 4
#define InfoActSign 5

#define PadMaxCurr 60
#define PadCurrCTP1 10

/* the functions are declared (and implemented) by PsyZ's libetc */
#include <LIBETC.H>

#endif /* PSYQ_LIBPAD_H */
