/*
 *  PC port: the LIBGTE functions the game calls that PsyZ's libgte does not implement. They run
 *  on PsyZ's GTE through the inline macros (INLINE_C.H), as the PS1 library code did.
 */
#include <psyz.h>
#include <LIBGTE.H>
#include <LIBGPU.H>
#include <INLINE_C.H>

static void apply_rt_long(const VECTOR *v0, VECTOR *v1)
{
    /* RT * long vector: split into 15-bit halves, as libgte's ApplyMatrixLV does */
    VECTOR hi, lo, rh, rl;
    hi.vx = v0->vx >> 15; hi.vy = v0->vy >> 15; hi.vz = v0->vz >> 15;
    lo.vx = v0->vx & 0x7FFF; lo.vy = v0->vy & 0x7FFF; lo.vz = v0->vz & 0x7FFF;
    gte_ldlvl(&hi); gte_rtir_sf0(); gte_stlvnl(&rh);
    gte_ldlvl(&lo); gte_rtir(); gte_stlvnl(&rl);
    v1->vx = (rh.vx << 3) + rl.vx;
    v1->vy = (rh.vy << 3) + rl.vy;
    v1->vz = (rh.vz << 3) + rl.vz;
}

VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1)
{
    VECTOR in = *v0;
    gte_SetRotMatrix(m);
    apply_rt_long(&in, v1);
    return v1;
}

SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1)
{
    gte_SetRotMatrix(m);
    gte_ldv0(v0);
    gte_rtv0();
    gte_stsv(v1);
    return v1;
}

MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2) { gte_MulMatrix0(m0, m1, m2); return m2; }
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1) { gte_MulMatrix0(m0, m1, m1); return m1; }

static unsigned long long isqrt64(unsigned long long v)
{
    unsigned long long r = 0, bit = 1ULL << 62;
    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}
static void normalize3(long long x, long long y, long long z, int out[3])
{
    unsigned long long len = isqrt64((unsigned long long)(x * x + y * y + z * z));
    if (len == 0) { out[0] = out[1] = out[2] = 0; return; }
    out[0] = (int)((x * 4096) / (long long)len);
    out[1] = (int)((y * 4096) / (long long)len);
    out[2] = (int)((z * 4096) / (long long)len);
}
static void cross12(const int a[3], const int b[3], int o[3])
{
    long long x = (long long)a[1] * b[2] - (long long)a[2] * b[1];
    long long y = (long long)a[2] * b[0] - (long long)a[0] * b[2];
    long long z = (long long)a[0] * b[1] - (long long)a[1] * b[0];
    o[0] = (int)(x >> 12); o[1] = (int)(y >> 12); o[2] = (int)(z >> 12);
}

/* orthonormalise: row 0 normalised, row 2 = r0 x r1 normalised, row 1 = r2 x r0 */
MATRIX *MatrixNormal(MATRIX *m, MATRIX *n)
{
    int r0[3], r1[3], r2[3], t[3];
    normalize3(m->m[0][0], m->m[0][1], m->m[0][2], r0);
    r1[0] = m->m[1][0]; r1[1] = m->m[1][1]; r1[2] = m->m[1][2];
    cross12(r0, r1, t); normalize3(t[0], t[1], t[2], r2);
    cross12(r2, r0, r1);
    for (int i = 0; i < 3; i++) {
        n->m[0][i] = (short)r0[i]; n->m[1][i] = (short)r1[i]; n->m[2][i] = (short)r2[i];
    }
    return n;
}

/* One undivided textured gouraud triangle (the game never sets a division depth). uv0/uv1 point
 * at whole packet words: u0 v0 clut and u1 v1 tpage, so CLUT and texture page are their high
 * halves. */
u_long *DivideGT3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, u_long *uv0, u_long *uv1, u_long *uv2,
                  CVECTOR *rgb0, CVECTOR *rgb1, CVECTOR *rgb2, POLY_GT3 *s, u_long *ot,
                  DIVPOLYGON3 *divp)
{
    int opz;
    unsigned int w0 = *(unsigned int *)uv0, w1 = *(unsigned int *)uv1, w2 = *(unsigned int *)uv2;
    (void)divp;
    gte_ldv3(v0, v1, v2);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&opz);
    if (opz <= 0)
        return (u_long *)s;
    setPolyGT3(s);
    gte_stsxy3_gt3(s);
    s->r0 = rgb0->r; s->g0 = rgb0->g; s->b0 = rgb0->b;
    s->r1 = rgb1->r; s->g1 = rgb1->g; s->b1 = rgb1->b;
    s->r2 = rgb2->r; s->g2 = rgb2->g; s->b2 = rgb2->b;
    s->u0 = (u_char)w0; s->v0 = (u_char)(w0 >> 8);
    s->u1 = (u_char)w1; s->v1 = (u_char)(w1 >> 8);
    s->u2 = (u_char)w2; s->v2 = (u_char)(w2 >> 8);
    s->clut = (u_short)(w0 >> 16);
    s->tpage = (u_short)(w1 >> 16);
    addPrim(ot, s);
    return (u_long *)(s + 1);
}
