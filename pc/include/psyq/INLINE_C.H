/*
 *  PSY-Q <INLINE_C.H> / <GTEMAC.H> for the PC port.
 *
 *  On the PS1 these are inline-asm macros that move data in and out of the GTE registers and issue
 *  GTE commands. Here each macro calls a function in pc/src/gte_inline.c, which works on PsyZ's
 *  GTE register file (Psyz_GteDataRead/Write, Psyz_GteCommand), the same state PsyZ's libgte and
 *  renderer use. PsyZ's own host macros from <libgte.h> are replaced (#undef) by these, so every
 *  inline macro the game uses goes through one implementation.
 *
 *  Pointer arguments go through (void *) casts and value arguments through (int) casts, so every
 *  call site compiles the way it does with the PS1 macros, which do no type checking.
 */
#ifndef PSYQ_INLINE_C_H
#define PSYQ_INLINE_C_H

#include "psx_port.h"
#include <LIBGTE.H>

/* --- load data registers --- */
void psxgte_ldv0(const void *v);
void psxgte_ldv1(const void *v);
void psxgte_ldv2(const void *v);
void psxgte_ldv3(const void *v0, const void *v1, const void *v2);
void psxgte_ldv3c(const void *v);
void psxgte_ldlv0(const void *v);
void psxgte_ldsv(const void *v);
void psxgte_ldclmv(const void *m);
void psxgte_ldrgb(const void *c);
void psxgte_ldrgb3(const void *c0, const void *c1, const void *c2);
void psxgte_ldlvl(const void *v);
void psxgte_lddp(int p);
void psxgte_ldIR0(int ir0);
void psxgte_ldsxy3(int s0, int s1, int s2);
void psxgte_ldsz3(int z0, int z1, int z2);
void psxgte_ldsz4(int z0, int z1, int z2, int z3);
void psxgte_ldotz(int otz);
void psxgte_ldsxy3c(const void *p);

/* --- store data registers --- */
void psxgte_stsxy(void *p);
void psxgte_stsxy3(void *p0, void *p1, void *p2);
void psxgte_stsxy3_ft3(void *prim);
void psxgte_stsxy3_gt3(void *prim);
void psxgte_stsxy3_ft4(void *prim);
void psxgte_stsxy3_gt4(void *prim);
void psxgte_stsz(void *p);
void psxgte_stotz(void *p);
void psxgte_stopz(void *p);
void psxgte_stszotz(void *p);
void psxgte_stsv(void *p);
void psxgte_stlvl(void *p);
void psxgte_stlvnl(void *p);
void psxgte_stclmv(void *m);
void psxgte_strgb(void *p);
void psxgte_strgb3(void *p0, void *p1, void *p2);
void psxgte_strgb3_gt3(void *prim);
void psxgte_strgb3_gt4(void *prim);
void psxgte_stflg(void *p);

/* --- control registers (matrices, vectors) --- */
void psxgte_SetRotMatrix(const void *m);
void psxgte_SetTransMatrix(const void *m);
void psxgte_SetLightMatrix(const void *m);
void psxgte_SetColorMatrix(const void *m);
void psxgte_SetBackColor(int r, int g, int b);
void psxgte_SetFarColor(int r, int g, int b);
void psxgte_SetGeomOffset(int x, int y);
void psxgte_SetGeomScreen(int h);
void psxgte_ReadRotMatrix(void *m);
void psxgte_ApplyRotMatrix(const void *v, void *out);
void psxgte_MulMatrix0(const void *m0, const void *m1, void *out);
void psxgte_LoadAverageShort12(const void *v0, const void *v1, int p0, int p1, void *out);

/* GTE commands on PsyZ's GTE (pc/src/gte_inline.c). */
void pc_gte_rtps(void);
void pc_gte_rtpt(void);
void pc_gte_nclip(void);
void pc_gte_avsz3(void);
void pc_gte_avsz4(void);
void pc_gte_op0(void);
void pc_gte_op12(void);
void pc_gte_sqr0(void);
void pc_gte_sqr12(void);
void pc_gte_dpcs(void);
void pc_gte_dpct(void);
void pc_gte_intpl(void);
void pc_gte_dcpl(void);
void pc_gte_ncs(void);
void pc_gte_nct(void);
void pc_gte_ncds(void);
void pc_gte_ncdt(void);
void pc_gte_nccs(void);
void pc_gte_ncct(void);
void pc_gte_cc(void);
void pc_gte_cdp(void);
void pc_gte_gpf0(void);
void pc_gte_gpf12(void);
void pc_gte_gpl0(void);
void pc_gte_gpl12(void);
void pc_gte_rt(void);
void pc_gte_rtv0tr(void);
void pc_gte_rtv0(void);
void pc_gte_rtv1(void);
void pc_gte_rtv2(void);
void pc_gte_rtir(void);
void pc_gte_rtir0(void);
void pc_gte_llv0(void);
void pc_gte_llir(void);
void pc_gte_lcv0(void);
void pc_gte_lcir(void);
void pc_gte_lcv0bk(void);


#undef gte_ldv0
#define gte_ldv0(r0)            psxgte_ldv0((const void *)(r0))
#undef gte_ldv1
#define gte_ldv1(r0)            psxgte_ldv1((const void *)(r0))
#undef gte_ldv2
#define gte_ldv2(r0)            psxgte_ldv2((const void *)(r0))
#undef gte_ldv3
#define gte_ldv3(r0, r1, r2)    psxgte_ldv3((const void *)(r0), (const void *)(r1), (const void *)(r2))
#undef gte_ldv3c
#define gte_ldv3c(r0)           psxgte_ldv3c((const void *)(r0))
#undef gte_ldlv0
#define gte_ldlv0(r0)           psxgte_ldlv0((const void *)(r0))
#undef gte_ldsv
#define gte_ldsv(r0)            psxgte_ldsv((const void *)(r0))
#undef gte_ldclmv
#define gte_ldclmv(r0)          psxgte_ldclmv((const void *)(r0))
#undef gte_ldrgb
#define gte_ldrgb(r0)           psxgte_ldrgb((const void *)(r0))
#undef gte_ldrgb3
#define gte_ldrgb3(r0, r1, r2)  psxgte_ldrgb3((const void *)(r0), (const void *)(r1), (const void *)(r2))
#undef gte_ldlvl
#define gte_ldlvl(r0)           psxgte_ldlvl((const void *)(r0))
#undef gte_lddp
#define gte_lddp(r0)            psxgte_lddp((int)(r0))
#undef gte_ldsxy3
#define gte_ldsxy3(r0, r1, r2)  psxgte_ldsxy3((int)(r0), (int)(r1), (int)(r2))
#undef gte_ldsz3
#define gte_ldsz3(r0, r1, r2)   psxgte_ldsz3((int)(r0), (int)(r1), (int)(r2))
#undef gte_ldsz4
#define gte_ldsz4(r0, r1, r2, r3) psxgte_ldsz4((int)(r0), (int)(r1), (int)(r2), (int)(r3))
#undef gte_ldotz
#define gte_ldotz(r0)           psxgte_ldotz((int)(r0))

#undef gte_stsxy
#define gte_stsxy(r0)           psxgte_stsxy((void *)(r0))
#undef gte_stsxy3
#define gte_stsxy3(r0, r1, r2)  psxgte_stsxy3((void *)(r0), (void *)(r1), (void *)(r2))
#undef gte_stsxy3_ft3
#define gte_stsxy3_ft3(r0)      psxgte_stsxy3_ft3((void *)(r0))
#undef gte_stsxy3_gt3
#define gte_stsxy3_gt3(r0)      psxgte_stsxy3_gt3((void *)(r0))
#undef gte_stsxy3_ft4
#define gte_stsxy3_ft4(r0)      psxgte_stsxy3_ft4((void *)(r0))
#undef gte_stsxy3_gt4
#define gte_stsxy3_gt4(r0)      psxgte_stsxy3_gt4((void *)(r0))
#undef gte_stsz
#define gte_stsz(r0)            psxgte_stsz((void *)(r0))
#undef gte_stotz
#define gte_stotz(r0)           psxgte_stotz((void *)(r0))
#undef gte_stopz
#define gte_stopz(r0)           psxgte_stopz((void *)(r0))
#undef gte_stszotz
#define gte_stszotz(r0)         psxgte_stszotz((void *)(r0))
#undef gte_stsv
#define gte_stsv(r0)            psxgte_stsv((void *)(r0))
#undef gte_stlvl
#define gte_stlvl(r0)           psxgte_stlvl((void *)(r0))
#undef gte_stlvnl
#define gte_stlvnl(r0)          psxgte_stlvnl((void *)(r0))
#undef gte_stclmv
#define gte_stclmv(r0)          psxgte_stclmv((void *)(r0))
#undef gte_strgb
#define gte_strgb(r0)           psxgte_strgb((void *)(r0))
#undef gte_strgb3
#define gte_strgb3(r0, r1, r2)  psxgte_strgb3((void *)(r0), (void *)(r1), (void *)(r2))
#undef gte_strgb3_gt3
#define gte_strgb3_gt3(r0)      psxgte_strgb3_gt3((void *)(r0))
#undef gte_strgb3_gt4
#define gte_strgb3_gt4(r0)      psxgte_strgb3_gt4((void *)(r0))
#undef gte_stflg
#define gte_stflg(r0)           psxgte_stflg((void *)(r0))

#undef gte_SetRotMatrix
#define gte_SetRotMatrix(r0)    psxgte_SetRotMatrix((const void *)(r0))
#undef gte_SetTransMatrix
#define gte_SetTransMatrix(r0)  psxgte_SetTransMatrix((const void *)(r0))
#undef gte_SetLightMatrix
#define gte_SetLightMatrix(r0)  psxgte_SetLightMatrix((const void *)(r0))
#undef gte_SetColorMatrix
#define gte_SetColorMatrix(r0)  psxgte_SetColorMatrix((const void *)(r0))
#undef gte_SetBackColor
#define gte_SetBackColor(r0, r1, r2) psxgte_SetBackColor((int)(r0), (int)(r1), (int)(r2))
#undef gte_SetFarColor
#define gte_SetFarColor(r0, r1, r2)  psxgte_SetFarColor((int)(r0), (int)(r1), (int)(r2))
#undef gte_SetGeomOffset
#define gte_SetGeomOffset(r0, r1)    psxgte_SetGeomOffset((int)(r0), (int)(r1))
#undef gte_SetGeomScreen
#define gte_SetGeomScreen(r0)        psxgte_SetGeomScreen((int)(r0))
#undef gte_ReadRotMatrix
#define gte_ReadRotMatrix(r0)   psxgte_ReadRotMatrix((void *)(r0))
#undef gte_ApplyRotMatrix
#define gte_ApplyRotMatrix(r0, r1) psxgte_ApplyRotMatrix((const void *)(r0), (void *)(r1))
#undef gte_MulMatrix0
#define gte_MulMatrix0(r0, r1, r2) psxgte_MulMatrix0((const void *)(r0), (const void *)(r1), (void *)(r2))
#undef gte_LoadAverageShort12
#define gte_LoadAverageShort12(r0, r1, r2, r3, r4) \
    psxgte_LoadAverageShort12((const void *)(r0), (const void *)(r1), (int)(r2), (int)(r3), (void *)(r4))

/* commands; the _b variants are the PS1 "no wait" forms, identical here */
#undef gte_rtps
#define gte_rtps()      pc_gte_rtps()
#undef gte_rtps_b
#define gte_rtps_b()    pc_gte_rtps()
#undef gte_rtpt
#define gte_rtpt()      pc_gte_rtpt()
#undef gte_rtpt_b
#define gte_rtpt_b()    pc_gte_rtpt()
#undef gte_nclip
#define gte_nclip()     pc_gte_nclip()
#undef gte_nclip_b
#define gte_nclip_b()   pc_gte_nclip()
#undef gte_avsz3
#define gte_avsz3()     pc_gte_avsz3()
#undef gte_avsz3_b
#define gte_avsz3_b()   pc_gte_avsz3()
#undef gte_avsz4
#define gte_avsz4()     pc_gte_avsz4()
#undef gte_avsz4_b
#define gte_avsz4_b()   pc_gte_avsz4()
#undef gte_nccs
#define gte_nccs()      pc_gte_nccs()
#undef gte_nccs_b
#define gte_nccs_b()    pc_gte_nccs()
#undef gte_ncct
#define gte_ncct()      pc_gte_ncct()
#undef gte_ncct_b
#define gte_ncct_b()    pc_gte_ncct()
#undef gte_ncs
#define gte_ncs()       pc_gte_ncs()
#undef gte_ncs_b
#define gte_ncs_b()     pc_gte_ncs()
#undef gte_nct
#define gte_nct()       pc_gte_nct()
#undef gte_nct_b
#define gte_nct_b()     pc_gte_nct()
#undef gte_ncds
#define gte_ncds()      pc_gte_ncds()
#undef gte_ncdt
#define gte_ncdt()      pc_gte_ncdt()
#undef gte_cc
#define gte_cc()        pc_gte_cc()
#undef gte_cdp
#define gte_cdp()       pc_gte_cdp()
#undef gte_op0
#define gte_op0()       pc_gte_op0()
#undef gte_op0_b
#define gte_op0_b()     pc_gte_op0()
#undef gte_op12
#define gte_op12()      pc_gte_op12()
#undef gte_op12_b
#define gte_op12_b()    pc_gte_op12()
#undef gte_sqr0
#define gte_sqr0()      pc_gte_sqr0()
#undef gte_sqr12
#define gte_sqr12()     pc_gte_sqr12()
#undef gte_dpcs
#define gte_dpcs()      pc_gte_dpcs()
#undef gte_dpct
#define gte_dpct()      pc_gte_dpct()
#undef gte_dcpl
#define gte_dcpl()      pc_gte_dcpl()
#undef gte_intpl
#define gte_intpl()     pc_gte_intpl()
#undef gte_gpf0
#define gte_gpf0()      pc_gte_gpf0()
#undef gte_gpf0_b
#define gte_gpf0_b()    pc_gte_gpf0()
#undef gte_gpf12
#define gte_gpf12()     pc_gte_gpf12()
#undef gte_gpf12_b
#define gte_gpf12_b()   pc_gte_gpf12()
#undef gte_gpl0
#define gte_gpl0()      pc_gte_gpl0()
#undef gte_gpl0_b
#define gte_gpl0_b()    pc_gte_gpl0()
#undef gte_gpl12
#define gte_gpl12()     pc_gte_gpl12()
#undef gte_gpl12_b
#define gte_gpl12_b()   pc_gte_gpl12()
#undef gte_rt
#define gte_rt()        pc_gte_rt()
#undef gte_rt_b
#define gte_rt_b()      pc_gte_rt()
#undef gte_rtv0
#define gte_rtv0()      pc_gte_rtv0()
#undef gte_rtv0_b
#define gte_rtv0_b()    pc_gte_rtv0()
#undef gte_rtv1
#define gte_rtv1()      pc_gte_rtv1()
#undef gte_rtv2
#define gte_rtv2()      pc_gte_rtv2()
#undef gte_rtv0tr
#define gte_rtv0tr()    pc_gte_rtv0tr()
#undef gte_rtv0tr_b
#define gte_rtv0tr_b()  pc_gte_rtv0tr()
#undef gte_rtir
#define gte_rtir()      pc_gte_rtir()
#undef gte_rtir_b
#define gte_rtir_b()    pc_gte_rtir()
#undef gte_rtir_sf0
#define gte_rtir_sf0()  pc_gte_rtir0()
#undef gte_llv0
#define gte_llv0()      pc_gte_llv0()
#undef gte_llir
#define gte_llir()      pc_gte_llir()
#undef gte_lcv0
#define gte_lcv0()      pc_gte_lcv0()
#undef gte_lcir
#define gte_lcir()      pc_gte_lcir()
#undef gte_lcv0tr
#define gte_lcv0tr()    pc_gte_lcv0bk()

#endif /* PSYQ_INLINE_C_H */
