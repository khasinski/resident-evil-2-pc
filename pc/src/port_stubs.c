/*
 *  PC port: library calls the game makes that PsyZ declares but does not implement. Each is
 *  either harmless here or waits for the part of the port that will implement it (marked).
 */
#include <psyz.h>
#include <libetc.h>
#include <psyz/input.h>
#include "psx_port.h"

/* --- libpad (DualShock): the controller id and mode PsyZ's pad reports in its frame (byte 1:
 * 0x41 digital, 0x73 analog DualShock); the game reads the sticks only in analog mode (7) --- */
int PadInfoMode(int port, int term, int offs)
{
    char frame[PSYZ_PAD_BUF_LEN] = {0};
    (void)offs;
    Psyz_PadsGet(port >> 4, frame, sizeof frame);
    int id = ((unsigned char)frame[1] >> 4) == 7 ? 7 : 4;
    switch (term) {
    case 1: return id;  /* InfoModeCurID */
    case 2: return id;  /* InfoModeCurExID */
    case 3: return 0;   /* InfoModeCurExOffs */
    case 4: return 2;   /* InfoModeIdTable: number of modes */
    default: return 0;
    }
}
int PadSetMainMode(int port, int offs, int lock) { (void)port; (void)offs; (void)lock; return 1; }


