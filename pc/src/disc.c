/*
 *  PC port: the player's disc image.
 *
 *  Accepts a CUE sheet (track 1 is the first FILE ... BINARY entry, MODE2/2352) or the raw track 1
 *  BIN itself. host_ui.c uses pc_disc_identify to tell Leon's disc (SLUS-00748) from Claire's
 *  (SLUS-00756) by the BOOT line of SYSTEM.CNF in the ISO9660 file system; the game itself reads
 *  the image through PsyZ's CD drive. Nothing is ever written to the image.
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc_host.h"

#define RAW 2352

static int is_cue(const char *path)
{
    const char *ext = strrchr(path, '.');
    return ext && (!strcmp(ext, ".cue") || !strcmp(ext, ".CUE") || !strcmp(ext, ".Cue"));
}

/* track 1 BIN of a CUE sheet (relative paths are next to the sheet); 0 when not found */
static int track1_path(const char *path, char *out, size_t cap)
{
    if (!is_cue(path)) {
        snprintf(out, cap, "%s", path);
        return 1;
    }
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[4352];
    int found = 0;
    while (!found && fgets(line, sizeof line, f)) {
        char *p = line;
        while (isspace((unsigned char)*p)) p++;
        if (strncmp(p, "FILE", 4) != 0) continue;
        char *q = strchr(p, '"'), *e;
        if (q && (e = strchr(q + 1, '"'))) { *e = 0; q++; }
        else {
            q = p + 4;
            while (isspace((unsigned char)*q)) q++;
            e = q;
            while (*e && !isspace((unsigned char)*e)) e++;
            *e = 0;
        }
        if (q[0] == '/' || q[0] == '\\' || (q[0] && q[1] == ':'))
            snprintf(out, cap, "%s", q);
        else {
            const char *slash = strrchr(path, '/');
            const char *bslash = strrchr(path, '\\');
            if (bslash && (!slash || bslash > slash)) slash = bslash;
            int dir = slash ? (int)(slash - path + 1) : 0;
            snprintf(out, cap, "%.*s%s", dir, path, q);
        }
        found = 1;
    }
    fclose(f);
    return found;
}

static FILE *open_track1(const char *path, long *sectors)
{
    char bin[4096];
    if (!path || !*path || !track1_path(path, bin, sizeof bin)) return NULL;
    FILE *f = fopen(bin, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f) / RAW;
    fseek(f, 0, SEEK_SET);
    if (n <= 16) { fclose(f); return NULL; }
    if (sectors) *sectors = n;
    return f;
}

static int read_user(FILE *f, long lba, unsigned char *out)
{
    unsigned char raw[RAW];
    if (fseek(f, lba * RAW, SEEK_SET) || fread(raw, RAW, 1, f) != 1) return 0;
    memcpy(out, raw + 24, 2048);     /* Mode 2 Form 1: sync 12 + header 4 + subheader 8 */
    return 1;
}

static unsigned int le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

int pc_disc_identify(const char *path, char *serial, int cap)
{
    unsigned char s[2048];
    if (serial && cap) serial[0] = 0;
    FILE *f = open_track1(path, NULL);
    if (!f) return 0;
    int result = 0;
    if (read_user(f, 16, s) && s[0] == 1 && !memcmp(s + 1, "CD001", 5)) {
        unsigned int root = le32(s + 156 + 2), root_size = le32(s + 156 + 10);
        for (unsigned int off = 0; off < root_size && !result; off += 2048) {
            if (!read_user(f, root + off / 2048, s)) break;
            for (int i = 0; i < 2048 && s[i];) {
                int len = s[i], name_len = s[i + 32];
                if (name_len >= 10 && !memcmp(s + i + 33, "SYSTEM.CNF", 10)) {
                    unsigned char cnf[2048 + 1];
                    if (read_user(f, le32(s + i + 2), cnf)) {
                        cnf[2048] = 0;
                        char *boot = strstr((char *)cnf, "SLUS_");
                        if (boot) {
                            if (serial) snprintf(serial, cap, "%.11s", boot);
                            if (!strncmp(boot, "SLUS_007.48", 11)) result = 1;
                            else if (!strncmp(boot, "SLUS_007.56", 11)) result = 2;
                        }
                    }
                    break;
                }
                i += len;
            }
        }
    }
    fclose(f);
    return result;
}
