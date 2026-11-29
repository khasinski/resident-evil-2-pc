/*
 *  PC port, development: BIO2_WAV_DUMP=<file.wav> records what PsyZ mixes (SPU voices and CD/XA
 *  audio, 44.1 kHz 16-bit stereo) to a WAV file, for checking sound without listening.
 */
#include <stdio.h>
#include <stdlib.h>
#include <psyz.h>
#include <psyz/audio.h>

static FILE *wav;
static unsigned long frames;

static void put32(FILE *f, unsigned v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); fputc(v >> 16 & 255, f); fputc(v >> 24, f); }
static void header(void)
{
    rewind(wav);
    fwrite("RIFF", 1, 4, wav); put32(wav, (unsigned)(36 + frames * 4));
    fwrite("WAVEfmt ", 1, 8, wav); put32(wav, 16); put32(wav, 1u | 2u << 16);
    put32(wav, 44100); put32(wav, 44100 * 4); put32(wav, 4u | 16u << 16);
    fwrite("data", 1, 4, wav); put32(wav, (unsigned)(frames * 4));
    fseek(wav, 0, SEEK_END);
}
static void capture(const short *samples, int n, void *user)
{
    (void)user;
    fwrite(samples, 4, (size_t)n, wav);
    frames += (unsigned long)n;
    if ((frames & 0x3FFF) < (unsigned long)n) { header(); fflush(wav); }
}
static void finish(void) { if (wav) { header(); fclose(wav); wav = NULL; } }

void pc_wavdump_start(void)
{
    const char *path = getenv("BIO2_WAV_DUMP");
    if (!path || !(wav = fopen(path, "wb"))) return;
    header();
    atexit(finish);
    Psyz_AudioSetCaptureCallback(capture, NULL);
    fprintf(stderr, "[audio] recording to %s\n", path);
}
