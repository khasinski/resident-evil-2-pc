/*
 *  PC port: the PSY-Q GTE inline macros (pc/include/psyq/INLINE_C.H) on PsyZ's GTE.
 *
 *  Loads and stores move words between memory and PsyZ's COP2 register file, commands go to
 *  Psyz_GteCommand with the instruction word DMPSX would have produced (psx-spx "GTE" opcode
 *  table). All memory access is through memcpy: the game hands these macros unaligned and
 *  differently-typed addresses, as the PS1 macros allowed.
 *
 *  Data registers:    0 VXY0  1 VZ0  2 VXY1  3 VZ1  4 VXY2  5 VZ2  6 RGBC  7 OTZ  8 IR0
 *                     9 IR1  10 IR2 11 IR3  12-14 SXY0-2  15 SXYP  16-19 SZ0-3  20-22 RGB0-2
 *                    24 MAC0 25-27 MAC1-3
 *  Control registers: 0-4 rotation  5-7 translation  8-12 light  13-15 back colour
 *                    16-20 colour  21-23 far colour  24 OFX 25 OFY 26 H 31 FLAG
 */
#include <string.h>
#include <psyz.h>
#include <INLINE_C.H>
#include <LIBGPU.H>

#define DR(n)     Psyz_GteDataRead(n)
#define DW(n, v)  Psyz_GteDataWrite((n), (unsigned int)(v))
#define CR(n)     Psyz_GteCtrlRead(n)
#define CW(n, v)  Psyz_GteCtrlWrite((n), (unsigned int)(v))

static unsigned int ld32(const void *p) { unsigned int v; memcpy(&v, p, 4); return v; }
static void st32(void *p, unsigned int v) { memcpy(p, &v, 4); }
static int lds16(const void *p) { short v; memcpy(&v, p, 2); return v; }
static void st16(void *p, unsigned int v) { unsigned short h = (unsigned short)v; memcpy(p, &h, 2); }
static const unsigned char *B(const void *p) { return (const unsigned char *)p; }
static unsigned char *W(void *p) { return (unsigned char *)p; }

/* --- loads --- */
void psxgte_ldv0(const void *v) { DW(0, ld32(v)); DW(1, ld32(B(v) + 4)); }
void psxgte_ldv1(const void *v) { DW(2, ld32(v)); DW(3, ld32(B(v) + 4)); }
void psxgte_ldv2(const void *v) { DW(4, ld32(v)); DW(5, ld32(B(v) + 4)); }
void psxgte_ldv3(const void *v0, const void *v1, const void *v2) { psxgte_ldv0(v0); psxgte_ldv1(v1); psxgte_ldv2(v2); }
void psxgte_ldv3c(const void *v) { psxgte_ldv0(v); psxgte_ldv1(B(v) + 8); psxgte_ldv2(B(v) + 16); }
void psxgte_ldlv0(const void *v)
{
    unsigned int x = ld32(v), y = ld32(B(v) + 4);
    DW(0, (x & 0xFFFF) | (y << 16));
    DW(1, ld32(B(v) + 8));
}
void psxgte_ldsv(const void *v) { DW(9, lds16(v)); DW(10, lds16(B(v) + 2)); DW(11, lds16(B(v) + 4)); }
void psxgte_ldclmv(const void *m) { DW(9, lds16(m)); DW(10, lds16(B(m) + 6)); DW(11, lds16(B(m) + 12)); }
void psxgte_ldrgb(const void *c) { DW(6, ld32(c)); }
void psxgte_ldrgb3(const void *c0, const void *c1, const void *c2)
{
    DW(20, ld32(c0)); DW(21, ld32(c1)); DW(22, ld32(c2)); DW(6, ld32(c2));
}
void psxgte_ldlvl(const void *v) { DW(9, ld32(v)); DW(10, ld32(B(v) + 4)); DW(11, ld32(B(v) + 8)); }
void psxgte_lddp(int p) { DW(8, p); }
void psxgte_ldIR0(int ir0) { DW(8, ir0); }
void psxgte_ldsxy3(int s0, int s1, int s2) { DW(12, s0); DW(13, s1); DW(14, s2); }
void psxgte_ldsz3(int z0, int z1, int z2) { DW(17, z0); DW(18, z1); DW(19, z2); }
void psxgte_ldsz4(int z0, int z1, int z2, int z3) { DW(16, z0); DW(17, z1); DW(18, z2); DW(19, z3); }
void psxgte_ldotz(int otz) { DW(7, otz); }
void psxgte_ldsxy3c(const void *p) { psxgte_ldsxy3(ld32(p), ld32(B(p) + 4), ld32(B(p) + 8)); }

/* --- stores --- */
/* screen XY stores go through PsyZ so geometry correction (PGXP) knows the precise vertex at each
 * address (Graphics -> Geometry correction) */
#define SXY(slot, dst) Psyz_GteStsxyPgxp((slot), (dst))
void psxgte_stsxy(void *p) { SXY(2, p); }
void psxgte_stsxy3(void *p0, void *p1, void *p2) { SXY(0, p0); SXY(1, p1); SXY(2, p2); }
void psxgte_stsxy3_ft3(void *prim) { POLY_FT3 *p = prim; SXY(0, &p->x0); SXY(1, &p->x1); SXY(2, &p->x2); }
void psxgte_stsxy3_gt3(void *prim) { POLY_GT3 *p = prim; SXY(0, &p->x0); SXY(1, &p->x1); SXY(2, &p->x2); }
void psxgte_stsxy3_ft4(void *prim) { POLY_FT4 *p = prim; SXY(0, &p->x0); SXY(1, &p->x1); SXY(2, &p->x2); }
void psxgte_stsxy3_gt4(void *prim) { POLY_GT4 *p = prim; SXY(0, &p->x0); SXY(1, &p->x1); SXY(2, &p->x2); }
void psxgte_stsz(void *p) { st32(p, DR(19) & 0xFFFF); }
void psxgte_stotz(void *p) { st32(p, DR(7) & 0xFFFF); }
void psxgte_stopz(void *p) { st32(p, DR(24)); }
void psxgte_stszotz(void *p) { st32(p, (DR(19) & 0xFFFF) >> 2); }
void psxgte_stsv(void *p) { st16(p, DR(9)); st16(W(p) + 2, DR(10)); st16(W(p) + 4, DR(11)); }
void psxgte_stlvl(void *p) { st32(p, DR(9)); st32(W(p) + 4, DR(10)); st32(W(p) + 8, DR(11)); }
void psxgte_stlvnl(void *p) { st32(p, DR(25)); st32(W(p) + 4, DR(26)); st32(W(p) + 8, DR(27)); }
void psxgte_stclmv(void *m) { st16(m, DR(9)); st16(W(m) + 6, DR(10)); st16(W(m) + 12, DR(11)); }
void psxgte_strgb(void *p) { st32(p, DR(22)); }
void psxgte_strgb3(void *p0, void *p1, void *p2) { st32(p0, DR(20)); st32(p1, DR(21)); st32(p2, DR(22)); }
void psxgte_strgb3_gt3(void *prim) { POLY_GT3 *p = prim; st32(&p->r0, DR(20)); st32(&p->r1, DR(21)); st32(&p->r2, DR(22)); }
void psxgte_strgb3_gt4(void *prim) { POLY_GT4 *p = prim; st32(&p->r0, DR(20)); st32(&p->r1, DR(21)); st32(&p->r2, DR(22)); }
void psxgte_stflg(void *p) { st32(p, CR(31)); }

/* --- control registers --- */
static void set_matrix(int base, const void *m)
{
    const unsigned char *p = m;   /* MATRIX: short m[3][3] packed in pairs, then int t[3] */
    CW(base + 0, ld32(p + 0));
    CW(base + 1, ld32(p + 4));
    CW(base + 2, ld32(p + 8));
    CW(base + 3, ld32(p + 12));
    CW(base + 4, (unsigned short)lds16(p + 16));
}
void psxgte_SetRotMatrix(const void *m) { set_matrix(0, m); }
void psxgte_SetLightMatrix(const void *m) { set_matrix(8, m); }
void psxgte_SetColorMatrix(const void *m) { set_matrix(16, m); }
void psxgte_SetTransMatrix(const void *m)
{
    const MATRIX *mm = m;
    CW(5, mm->t[0]); CW(6, mm->t[1]); CW(7, mm->t[2]);
}
void psxgte_SetBackColor(int r, int g, int b) { CW(13, r << 4); CW(14, g << 4); CW(15, b << 4); }
void psxgte_SetFarColor(int r, int g, int b) { CW(21, r << 4); CW(22, g << 4); CW(23, b << 4); }
void psxgte_SetGeomOffset(int x, int y) { CW(24, x << 16); CW(25, y << 16); }
void psxgte_SetGeomScreen(int h) { CW(26, h); }
void psxgte_ReadRotMatrix(void *m)
{
    unsigned char *p = m;
    for (int i = 0; i < 4; i++) st32(p + i * 4, CR(i));
    st16(p + 16, CR(4));
    MATRIX *mm = m;
    mm->t[0] = CR(5); mm->t[1] = CR(6); mm->t[2] = CR(7);
}

/* --- commands: COP2 instruction words (bits 0-24) --- */
#define GTE_MVMVA(sf, mx, v, cv, lm) (0x0400012 | (sf) << 19 | (mx) << 17 | (v) << 15 | (cv) << 13 | (lm) << 10)
void pc_gte_rtps(void)   { Psyz_GteCommand(0x0180001); }
void pc_gte_rtpt(void)   { Psyz_GteCommand(0x0280030); }
void pc_gte_nclip(void)  { Psyz_GteCommand(0x1400006); }
void pc_gte_avsz3(void)  { Psyz_GteCommand(0x158002D); }
void pc_gte_avsz4(void)  { Psyz_GteCommand(0x168002E); }
void pc_gte_op0(void)    { Psyz_GteCommand(0x170000C); }
void pc_gte_op12(void)   { Psyz_GteCommand(0x178000C); }
void pc_gte_sqr0(void)   { Psyz_GteCommand(0x0A00428); }
void pc_gte_sqr12(void)  { Psyz_GteCommand(0x0A80428); }
void pc_gte_dpcs(void)   { Psyz_GteCommand(0x0780010); }
void pc_gte_dpct(void)   { Psyz_GteCommand(0x0F8002A); }
void pc_gte_intpl(void)  { Psyz_GteCommand(0x0980011); }
void pc_gte_dcpl(void)   { Psyz_GteCommand(0x0680029); }
void pc_gte_ncs(void)    { Psyz_GteCommand(0x0C8041E); }
void pc_gte_nct(void)    { Psyz_GteCommand(0x0D80420); }
void pc_gte_ncds(void)   { Psyz_GteCommand(0x0E80413); }
void pc_gte_ncdt(void)   { Psyz_GteCommand(0x0F80416); }
void pc_gte_nccs(void)   { Psyz_GteCommand(0x108041B); }
void pc_gte_ncct(void)   { Psyz_GteCommand(0x118043F); }
void pc_gte_cc(void)     { Psyz_GteCommand(0x138041C); }
void pc_gte_cdp(void)    { Psyz_GteCommand(0x1280414); }
void pc_gte_gpf0(void)   { Psyz_GteCommand(0x190003D); }
void pc_gte_gpf12(void)  { Psyz_GteCommand(0x198003D); }
void pc_gte_gpl0(void)   { Psyz_GteCommand(0x1A0003E); }
void pc_gte_gpl12(void)  { Psyz_GteCommand(0x1A8003E); }
void pc_gte_rt(void)     { Psyz_GteCommand(GTE_MVMVA(1, 0, 0, 0, 0)); }
void pc_gte_rtv0tr(void) { Psyz_GteCommand(GTE_MVMVA(1, 0, 0, 0, 0)); }
void pc_gte_rtv0(void)   { Psyz_GteCommand(GTE_MVMVA(1, 0, 0, 3, 0)); }
void pc_gte_rtv1(void)   { Psyz_GteCommand(GTE_MVMVA(1, 0, 1, 3, 0)); }
void pc_gte_rtv2(void)   { Psyz_GteCommand(GTE_MVMVA(1, 0, 2, 3, 0)); }
void pc_gte_rtir(void)   { Psyz_GteCommand(GTE_MVMVA(1, 0, 3, 3, 0)); }
void pc_gte_rtir0(void)  { Psyz_GteCommand(GTE_MVMVA(0, 0, 3, 3, 0)); }
void pc_gte_llv0(void)   { Psyz_GteCommand(GTE_MVMVA(1, 1, 0, 3, 0)); }
void pc_gte_llir(void)   { Psyz_GteCommand(GTE_MVMVA(1, 1, 3, 3, 0)); }
void pc_gte_lcv0(void)   { Psyz_GteCommand(GTE_MVMVA(1, 2, 0, 3, 0)); }
void pc_gte_lcir(void)   { Psyz_GteCommand(GTE_MVMVA(1, 2, 3, 3, 0)); }
void pc_gte_lcv0bk(void) { Psyz_GteCommand(GTE_MVMVA(1, 2, 0, 1, 0)); }

/* --- GTEMAC sequences --- */
void psxgte_ApplyRotMatrix(const void *v, void *out) { psxgte_ldv0(v); pc_gte_rtv0(); psxgte_stlvnl(out); }
void psxgte_MulMatrix0(const void *m0, const void *m1, void *out)
{
    psxgte_SetRotMatrix(m0);
    for (int i = 0; i < 3; i++) {
        psxgte_ldclmv(B(m1) + i * 2);
        pc_gte_rtir();
        psxgte_stclmv(W(out) + i * 2);
    }
}
void psxgte_LoadAverageShort12(const void *v0, const void *v1, int p0, int p1, void *out)
{
    psxgte_ldsv(v0); psxgte_lddp(p0); pc_gte_gpf12();
    psxgte_ldsv(v1); psxgte_lddp(p1); pc_gte_gpl12();
    psxgte_stsv(out);
}
