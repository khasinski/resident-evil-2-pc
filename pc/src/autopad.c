/*
 *  PC port, development: scripted pad input for automated runs.
 *
 *  BIO2_AUTOPAD="<vblank>:<buttons>:<frames>;..." holds buttons on port 0 for <frames> vertical
 *  blanks starting at <vblank> (counted from start-up). Buttons are comma-separated names: select,
 *  l3, r3, start, up, right, down, left, l2, r2, l1, r1, triangle, circle, cross, square.
 *  Example: BIO2_AUTOPAD="1500:start:6;1700:down:6;1800:cross:6"
 *  BIO2_PAD_CMD=<file>: interactive control for tools (pc/tools/drive.py). Every few frames the
 *  file is read and removed; its "<buttons> <frames>" line is held from that vertical blank on.
 *  BIO2_DUMP_FRAME=<vblank>:<file.ppm>: see dump_frame.
 *  PsyZ calls Psyz_PadsOverride after it read a pad frame (libapi.c); the script rewrites the
 *  button bytes there, so it wins over the keyboard and controllers.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <psyz.h>
#include <psyz/video.h>

typedef struct { unsigned at, frames; unsigned short mask; } Step;
static Step steps[256];
static int nsteps = -1;

static const struct { const char *name; unsigned short bit; } names[] = {
    {"select", 0x0100}, {"l3", 0x0200}, {"r3", 0x0400}, {"start", 0x0800},
    {"up", 0x1000}, {"right", 0x2000}, {"down", 0x4000}, {"left", 0x8000},
    {"l2", 0x0001}, {"r2", 0x0002}, {"l1", 0x0004}, {"r1", 0x0008},
    {"triangle", 0x0010}, {"circle", 0x0020}, {"cross", 0x0040}, {"square", 0x0080},
};

static void parse(void)
{
    const char *env = getenv("BIO2_AUTOPAD");
    nsteps = 0;
    if (!env) return;
    char buf[4096];
    snprintf(buf, sizeof buf, "%s", env);
    for (char *save = NULL, *tok = strtok_r(buf, ";", &save); tok && nsteps < 256; tok = strtok_r(NULL, ";", &save)) {
        char *b = strchr(tok, ':'), *f;
        if (!b) continue;
        *b++ = 0;
        f = strchr(b, ':');
        if (f) *f++ = 0;
        Step s = { (unsigned)atoi(tok), f ? (unsigned)atoi(f) : 4, 0 };
        for (char *save2 = NULL, *n = strtok_r(b, ",", &save2); n; n = strtok_r(NULL, ",", &save2))
            for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
                if (!strcmp(n, names[i].name)) s.mask |= names[i].bit;
        steps[nsteps++] = s;
    }
    fprintf(stderr, "[pad] %d scripted input steps\n", nsteps);
}

static void poll_command(unsigned now)
{
    static const char *path;
    static unsigned last;
    if (!path && !(path = getenv("BIO2_PAD_CMD"))) path = "";
    if (!*path || now - last < 4 || nsteps >= 256) return;
    last = now;
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[512] = "";
    if (!fgets(line, sizeof line, f)) line[0] = 0;
    fclose(f);
    remove(path);
    char *sp = strchr(line, ' ');
    Step st = { now, sp ? (unsigned)atoi(sp + 1) : 4, 0 };
    if (sp) *sp = 0;
    line[strcspn(line, "\r\n")] = 0;
    for (char *save = NULL, *n = strtok_r(line, ",", &save); n; n = strtok_r(NULL, ",", &save))
        for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++)
            if (!strcmp(n, names[i].name)) st.mask |= names[i].bit;
    steps[nsteps++] = st;
}

/* BIO2_DUMP_FRAME=<vblank>:<file.ppm>: the rendered frame (internal resolution, widescreen
 * framing) once, at that vertical blank. Runs here because this hook runs on the game thread
 * once per vblank. */
static void dump_frame(unsigned now)
{
    static int done;
    const char *spec = getenv("BIO2_DUMP_FRAME"), *colon;
    if (done || !spec || !(colon = strchr(spec, ':')) || now < (unsigned)atoi(spec)) return;
    done = 1;
    int w = 0, h = 0;
    unsigned char *rgb = Psyz_VideoAllocRenderedFrame(&w, &h);
    FILE *f = rgb ? fopen(colon + 1, "wb") : NULL;
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        fwrite(rgb, 3, (size_t)w * h, f);
        fclose(f);
        fprintf(stderr, "[frame] %dx%d frame written to %s\n", w, h, colon + 1);
    }
    free(rgb);
}

void Psyz_PadsOverride(int port, char *frame, int len)
{
    if (nsteps < 0) parse();
    if (len < 4) return;
    if (port != 0) {
        if (getenv("BIO2_PAD_TRACE") && (unsigned)Psyz_VideoVSync(-1) % 120 == 0)
            fprintf(stderr, "[pad] port %d: %02X %02X\n", port, (unsigned char)frame[0], (unsigned char)frame[1]);
        return;
    }
    unsigned now = (unsigned)Psyz_VideoVSync(-1);
    poll_command(now);
    dump_frame(now);
    if (getenv("BIO2_PAD_TRACE") && now % 120 == 0)
        fprintf(stderr, "[pad] vbl %u port %d: %02X %02X %02X %02X\n", now, port,
                (unsigned char)frame[0], (unsigned char)frame[1], (unsigned char)frame[2], (unsigned char)frame[3]);
    if (!nsteps) return;
    unsigned short mask = 0;
    for (int i = 0; i < nsteps; i++)
        if (now >= steps[i].at && now < steps[i].at + steps[i].frames) mask |= steps[i].mask;
    if (!mask) return;
    frame[0] = 0;                                  /* status: ok */
    if ((unsigned char)frame[1] == 0xFF) frame[1] = 0x41;   /* no pad: digital controller */
    frame[2] &= (char)~(mask >> 8);                /* active low */
    frame[3] &= (char)~(mask & 0xFF);
}
