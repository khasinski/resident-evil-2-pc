/*
 *  PC port entry point: crash reporter, host start-up (preferences, log, settings menu, disc
 *  choice: host_ui.c), the disc image, then the game's own main() from MAIN.C (renamed bio2_main
 *  for the game units), which never returns.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <direct.h>
#define chdir _chdir
#else
#include <unistd.h>
#endif
#include <psyz.h>
#include <psyz/video.h>
#include <psyz/cd.h>
#include <libgpu.h>
#include "pc_host.h"
#include "port/host_ui.h"
#include "port/crash_report.h"

#ifndef BIO2_VERSION
#define BIO2_VERSION "unknown"
#endif

void bio2_main(void);
void pc_wavdump_start(void);
int pc_self_test(void);

int main(int argc, char **argv)
{
    pcCrashInstall(BIO2_VERSION);
    if (argc == 2 && !strcmp(argv[1], "--self-test"))
        return pc_self_test();
    const char *disc = NULL;
    int startup = pcHostStartup(argc, argv, &disc);
    if (startup <= 0) return startup < 0 ? 2 : 0;
    if (Psyz_CdSetDiskPath(disc) != 0) {
        pcHostReportError("Cannot mount the disc image \"%s\". Check that the file exists and that it is a CUE "
                          "sheet or BIN image of Resident Evil 2 Dual Shock (USA). Choose another image with --host-menu.", disc);
        return 2;
    }
    Psyz_SetTitle("Resident Evil 2");
    /* PsyZ keeps the memory cards in bu00/ and bu10/ under the current directory: use the
     * preferences folder, next to settings.ini (the disc path is absolute by now) */
    if (pcHostConfigDir() && chdir(pcHostConfigDir()) != 0)
        fprintf(stderr, "[card] cannot use %s for the memory cards\n", pcHostConfigDir());
    if (getenv("BIO2_DEBUG_PORT")) { /* development: PsyZ HTTP debug server on 127.0.0.1 (/screenshot, /vram, /input) */
        extern int Psyz_DebugServer(int);
        int port = atoi(getenv("BIO2_DEBUG_PORT"));
        if (port > 0 && port <= 65535) fprintf(stderr, "[debug] server on port %d\n", Psyz_DebugServer(port));
    }
    pc_wavdump_start();
    bio2_main();
    return 0;
}
