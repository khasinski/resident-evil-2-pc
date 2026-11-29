/*
 *  PC port: the voice interface the LIBSND sequencer (libsnd.c) drives,
 *  on PsyZ's emulated SPU. Writes go to the PS1 SPU registers (Psyz_SpuWrite, offsets from
 *  0x1F801C00), so voices, envelopes and reverb behave as the PS1 hardware does; PsyZ mixes them
 *  into its SDL audio stream together with CD/XA audio.
 */
#include <psyz.h>
#include <psyz/spu.h>

#define NVOICE 24
static unsigned char released[NVOICE];

static void voice_reg(int n, int r, unsigned short v) { Psyz_SpuWrite((unsigned)(n * 0x10 + r), v); }
static void key_bits(int base, int n)
{
    if (n < 16) Psyz_SpuWrite(base, (unsigned short)(1u << n));
    else Psyz_SpuWrite(base + 2, (unsigned short)(1u << (n - 16)));
}

void psx_spu_key_on(int n)  { if (n >= 0 && n < NVOICE) { released[n] = 0; key_bits(0x188, n); } }
void psx_spu_key_off(int n) { if (n >= 0 && n < NVOICE) { released[n] = 1; key_bits(0x18C, n); } }

void psx_spu_set_voice(int n, unsigned int addr, unsigned short pitch, short voll, short volr,
                       unsigned short adsr1, unsigned short adsr2)
{
    if (n < 0 || n >= NVOICE) return;
    voice_reg(n, 0x0, (unsigned short)voll);
    voice_reg(n, 0x2, (unsigned short)volr);
    voice_reg(n, 0x4, pitch);
    voice_reg(n, 0x6, (unsigned short)(addr >> 3));
    voice_reg(n, 0x8, adsr1);
    voice_reg(n, 0xA, adsr2);
}

void psx_spu_set_pitch(int n, unsigned short pitch) { if (n >= 0 && n < NVOICE) voice_reg(n, 0x4, pitch); }
void psx_spu_set_volume(int n, short l, short r)
{
    if (n < 0 || n >= NVOICE) return;
    voice_reg(n, 0x0, (unsigned short)l);
    voice_reg(n, 0x2, (unsigned short)r);
}
void psx_spu_get_volume(int n, short *l, short *r)
{
    *l = (short)Psyz_SpuRead((unsigned)(n * 0x10 + 0x0));
    *r = (short)Psyz_SpuRead((unsigned)(n * 0x10 + 0x2));
}
/* a voice sounds while its envelope (ENVX) is above zero */
int psx_spu_voice_active(int n) { return n >= 0 && n < NVOICE && Psyz_SpuRead((unsigned)(n * 0x10 + 0xC)) != 0; }
int psx_spu_voice_released(int n) { return n < 0 || n >= NVOICE || released[n]; }

void psx_spu_set_main(short l, short r)
{
    Psyz_SpuWrite(0x180, (unsigned short)l);
    Psyz_SpuWrite(0x182, (unsigned short)r);
}

/* reverb: per-voice enable is done by the caller through SpuSetReverbVoice; here the depth
 * (0..0x7FFF) and the work area preset (SpuSetReverbModeType) */
void psx_spu_set_reverb(int on, int depth_l, int depth_r, int type)
{
    extern int SpuSetReverbModeType(unsigned int mode);
    extern void SpuSetReverbModeDepth(short depthL, short depthR);
    extern int SpuSetReverb(int on_off);
    if (on) SpuSetReverbModeType((unsigned)type);
    SpuSetReverbModeDepth((short)depth_l, (short)depth_r);   /* already 0..0x7FFF */
    SpuSetReverb(on);
}

/* uploads into SPU RAM (VAB bodies) */
int pc_spu_upload(unsigned int addr, const void *src, unsigned int size)
{
    Psyz_SpuMemWrite(addr, src, size);
    return 0;
}

/* CD/XA input volume (SsSetSerialVol / SsSetSerialAttr) */
void pc_spu_cd_volume(int left, int right)
{
    Psyz_SpuWrite(0x1B0, (unsigned short)left);
    Psyz_SpuWrite(0x1B2, (unsigned short)right);
}
