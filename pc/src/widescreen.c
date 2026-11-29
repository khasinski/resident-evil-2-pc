/*
 *  PC port: Graphics -> Aspect ratio -> Widescreen (16:9).
 *
 *  RE2's rooms are pre-rendered 4:3 pictures with nothing beyond their edges, so the wide view
 *  shows the original picture centred with black side regions (as the Parasite Eve II port does
 *  for rooms without extended artwork). PsyZ squeezes what the game draws into the 4:3 buffer and
 *  presents it 4/3 wider; only the SDL GPU renderer supports it, elsewhere the picture stays 4:3.
 */
#include <psyz.h>
#include <psyz/video.h>
#include "port/host_ui.h"

static int wide;

void pcWidescreenSet(int enabled)
{
    wide = enabled && Psyz_VideoSetWidescreen(1) == 0;
    if (!wide)
        Psyz_VideoSetWidescreen(0);
}

int pcWidescreenGet(void) { return wide; }
