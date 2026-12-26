// 3D in greys -> captured to VRAM bank B -> turned to ink and paper by the CPU -> shown as an 8-bit bitmap in bank A. Nightjar's way of drawing.
// New here: the ground writes its distance into the green channel, so the ink pass can draw a line along every dune crest,
// and the tyre tracks are real textures: 25 cm a dot close up, 1 m a dot for the whole desert beyond.
#include "game.h"
#include <string.h>
#include <stdio.h>
#define FOCAL 205
#define VU(v) ((int)((v) * 128.0f))                               // vertex units: 1/128 m
#define FARZ 118
int st_polys; Dust dust[N_DUST]; Clod clod[N_CLOD]; int n_dust, n_clod;
static int ox, oz, limit = FARZ, easy_; static u16 *page; static int shown, bg; static uint32_t prevg[64] __attribute__((section(".dtcm")));
static uint8_t code_[130], fog_[130], tone_[33][32];
static uint16_t pair[4][2][1024] __attribute__((section(".itcm")));                        // two dots at a time: both greys in, both inks out
#define SPR 0x18000                                                // sprites sit after both track textures

static void haze(void) { static int was; if (was == limit) return; was = limit; for (int i = 0; i < 130; i++) { fog_[i] = (int)(clampf((i * (float)FARZ / limit - 40) / 70, 0, 1) * 32); code_[i] = i < 2 ? 0 : (int)minf(28, logf(i / 1.5f) * 6.4f); } }
void render_init(void) {
    videoSetMode(MODE_5_3D); vramSetBankA(VRAM_A_MAIN_BG_0x06000000); vramSetBankB(VRAM_B_LCD); vramSetBankC(VRAM_C_LCD); vramSetBankD(VRAM_D_LCD); vramSetBankE(VRAM_E_LCD);
    dmaCopyHalfWords(3, sprites, (uint8_t *)VRAM_C + SPR, SPRITE_BYTES); world_init();
    static const uint8_t near_[] = {31, 25, 17, 10, 3}, far_[] = {31, 17, 10, 3}; for (int i = 0; i < 16; i++) VRAM_E[i] = (i < 5 ? near_[i] : 31) | 31 << 5; for (int i = 0; i < 4; i++) VRAM_E[16 + i] = far_[i] | 31 << 5; VRAM_E[24] = 31 << 5; VRAM_E[25] = 31 << 5; VRAM_E[26] = 0x3FF;
    vramSetBankC(VRAM_C_TEXTURE_SLOT0); vramSetBankD(VRAM_D_TEXTURE_SLOT1); vramSetBankE(VRAM_E_TEX_PALETTE); glInit(); GFX_CONTROL = GL_TEXTURE_2D | GL_OUTLINE | GL_BLEND; glClearColor(28, 31, 0, 31); glClearPolyID(0); glClearDepth(0x7FFF); glViewport(0, 0, 255, 191);
    for (int i = 0; i < 8; i++) GFX_EDGE_TABLE[i] = i ? 0x3FF : 31 << 5;      // the ground is edged in ink, everything else in paper
    float n = .1f, f = 42.5f; int32_t m[16] = {(int)(FOCAL / 128.0f * 4096), 0, 0, 0, 0, (int)(FOCAL / 96.0f * 4096), 0, 0, 0, 0, (int)(-(f + n) / (f - n) * 4096), -4096, 0, 0, (int)(-2 * f * n / (f - n) * 4096), 0}; MATRIX_CONTROL = GL_PROJECTION; for (int i = 0; i < 16; i++) MATRIX_LOAD4x4 = m[i]; MATRIX_CONTROL = GL_MODELVIEW;
    static const uint8_t bayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5}, L[32] = {0, 0, 0, 0, 1, 2, 2, 2, 3, 4, 4, 4, 5, 6, 7, 8, 8, 8, 9, 10, 11, 12, 12, 12, 13, 14, 14, 14, 15, 16, 16, 16};
    for (int y = 0; y < 4; y++) for (int v = 0; v < 1024; v++) for (int k = 0; k < 2; k++) pair[y][k][v] = (bayer[y * 4 + k * 2] < L[v & 31] ? 2 : 1) | (bayer[y * 4 + k * 2 + 1] < L[v >> 5] ? 2 : 1) << 8;
    haze(); for (int f = 0; f <= 32; f++) for (int v = 0; v < 32; v++) tone_[f][v] = v + ((28 - v) * f >> 5);
    bg = bgInit(2, BgType_Bmp8, BgSize_B8_256x256, 0, 0); REG_DISPCNT &= ~DISPLAY_BG0_ACTIVE; dmaFillWords(0x01010101, BG_GFX, 0x20000); shown = 0; page = (u16 *)BG_GFX + 0x8000; set_tint(0);
}
static const uint16_t tints[][2] = {{RGB15(3, 3, 3), RGB15(28, 27, 25)}, {RGB15(4, 1, 1), RGB15(31, 19, 9)}, {RGB15(1, 2, 7), RGB15(22, 28, 31)}, {RGB15(1, 4, 3), RGB15(20, 30, 22)}, {RGB15(28, 27, 25), RGB15(3, 3, 3)}};
void set_tint(int i) { BG_PALETTE[0] = BG_PALETTE[1] = BG_PALETTE_SUB[0] = BG_PALETTE_SUB[1] = tints[i][0]; BG_PALETTE[2] = BG_PALETTE_SUB[2] = tints[i][1]; }
void capture_on(void) { REG_DISPCAPCNT = DCAP_BANK(DCAP_BANK_VRAM_B) | DCAP_SIZE(DCAP_SIZE_256x192) | DCAP_MODE(DCAP_MODE_A) | DCAP_SRC_A(DCAP_SRC_A_3DONLY) | DCAP_ENABLE; }
void top_flip(void) { bgSetMapBase(bg, shown ? 0 : 4); shown ^= 1; page = (u16 *)BG_GFX + (shown ? 0 : 0x8000); }

// each word is two dots. Where the dot above is a good deal further off, this one is a crest and goes to ink. Rows go through fast memory in bursts of eight
static uint32_t rowbuf[128] __attribute__((section(".dtcm"))), outbuf[64] __attribute__((section(".dtcm")));
ITCM_CODE __attribute__((target("arm"), noinline)) static void burst(const uint32_t *s, uint32_t *d, int n) { asm volatile("1: ldmia %0!, {r3-r10}\n stmia %1!, {r3-r10}\n subs %2, %2, #8\n bgt 1b" : "+r"(s), "+r"(d), "+r"(n) : : "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "cc", "memory"); }
ITCM_CODE __attribute__((target("arm"), noinline, optimize("O3"))) static void ink_rows(const uint32_t *s, uint32_t *d) {
    for (int x = 0; x < 64; x++) prevg[x] = 0; const uint32_t M = 0x001F001F, H = 0x1E1E1E1E, B = 0x20202020;
    for (int y = 0; y < 192; y++, s += 128, d += 64) { const uint16_t *t = pair[y & 3][0], *t2 = pair[y & 3][1]; const uint32_t *i = rowbuf, *end = rowbuf + 128; uint32_t *q = prevg, *o_ = outbuf; burst(y ? s : s + 128, rowbuf, 128); rowbuf[0] = (rowbuf[0] & 0xFFFF0000) | rowbuf[0] >> 16; rowbuf[127] = (rowbuf[127] & 0xFFFF) | rowbuf[127] << 16;      // the outermost dots are edge-marked by the hardware: take their neighbours
        do { uint32_t a = *i++, b = *i++, ga = (M & a >> 5) | (M & b >> 5) << 8, e = (*q + H - ga) & B, o = t[(a & 31) | (a >> 11 & 0x3E0)] | t2[(b & 31) | (b >> 11 & 0x3E0)] << 16; *q++ = ga;
            if (__builtin_expect(e, 0)) { uint32_t m = (e & 0x20 ? 0xFF : 0) | (e & 0x200000 ? 0xFF00 : 0) | (e & 0x2000 ? 0xFF0000 : 0) | (e & 0x20000000 ? 0xFF000000u : 0); o = (o & ~m) | (m & 0x01010101); } *o_++ = o; } while (i != end);
        burst(outbuf, d, 64); }
}
void slower(int by) { easy_ = 0; limit -= by; if (limit < 80) limit = 80; }
void ink_pass(void) { ink_rows((uint32_t *)VRAM_B, (uint32_t *)page); }

// ---------------------------------------------------------------- 2D over the finished picture
static inline void px(int x, int y, int c) { if ((unsigned)x > 255 || (unsigned)y > 191) return; u16 *q = page + y * 128 + (x >> 1); *q = x & 1 ? (*q & 0xFF) | c << 8 : (*q & 0xFF00) | c; }
static void rect(int x, int y, int w, int h, int c) { if (x >= 0 && y >= 0 && x + w <= 256 && y + h <= 192) { u16 v = c | c << 8; for (int j = y; j < y + h; j++) { int a = x, e = x + w; if (a & 1) px(a++, j, c); if (e & 1) px(--e, j, c); u16 *q = page + j * 128 + (a >> 1); for (; a < e; a += 2) *q++ = v; } return; } for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, c); }
static void words(const char *s, int x, int y, int c, int k) { for (; *s; s++, x += 6 * k) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 127) continue; for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (font[(ch - 32) * 5 + i] >> j & 1) { if (k == 1) px(x + i, y + j, c); else rect(x + i * k, y + j * k, k, k, c); } } }
static void plate(const char *s, int y, int k) { int w = strlen(s) * 6 * k + 9, x = 128 - (w >> 1); rect(x, y, w, 7 * k + 8, 1); rect(x + 1, y + 1, w - 2, 1, 2); rect(x + 1, y + 7 * k + 6, w - 2, 1, 2); words(s, x + 5, y + 4, 2, k); }
void hud(void) {
    if (!g.live) { plate("NIGHTJAR DUNES", 22, 2); if (fmodf(g.clock, 1) < .7f) plate("Press Start", 168, 1); return; } if (g.paused) { plate("Paused", 84, 2); return; }
    const char *h = hint(); if (*h) plate(h, 174, 1); char s[32]; if (g.sayt > 0 && *g.say) plate(g.say, 9, 1); else if (p.air && p.t > .5f && p.mode != M_FOOT) { snprintf(s, sizeof s, "%dm", (int)hyp(wr(p.x - p.fx), wr(p.z - p.fz))); plate(s, 9, 2); }
    if (g.mark >= 0 && !(g.sayt > 0)) { float dx = wr(g.mx - p.x), dz = wr(g.mz - p.z); float a = an(atanx(dx, dz) - g.cam.a); snprintf(s, sizeof s, "%s%dm%s", a < -.35f ? "< " : "", (int)hyp(dx, dz), a > .35f ? " >" : ""); if (!p.air) plate(s, 9, 1); }
}

// ---------------------------------------------------------------- polygons
static inline void V(int x, int y, int z) { GFX_VERTEX16 = (uint32_t)y << 16 | (x & 0xFFFF); GFX_VERTEX16 = z & 0xFFFF; }
static inline void tc(int u, int v) { GFX_TEX_COORD = (uint32_t)v << 16 | (u & 0xFFFF); }
static inline void poly(int id, int alpha, int type) { GFX_POLY_FORMAT = POLY_ALPHA(alpha) | POLY_CULL_NONE | POLY_ID(id) | BIT(12) | BIT(13); GFX_BEGIN = type; }
static inline void grey(int v) { GFX_COLOR = v | 31 << 5; }
static inline void plain(int v) { GFX_TEX_FORMAT = 0; grey(v); }
static inline int X(float x) { return VU(wr(x - ox)); }
static inline int Z(float z) { return VU(wr(z - oz)); }
static float fwd(float x, float z) { return wr(x - g.cam.x) * g.cam.s + wr(z - g.cam.z) * g.cam.c; }
static int csi, cci, cxi, czi;                                     // the camera again, in whole numbers: 1/16 m and 1/4096
static inline int wri(int d) { return ((d + 4096) & 8191) - 4096; }
// distance ahead in 1/16 m, or -1 when it is out of the picture. x, z and r in 1/16 m
static inline int seei(int x, int z, int r) { int dx = wri(x - cxi), dz = wri(z - czi), f = (dx * csi + dz * cci) >> 12; if (f <= -r) return -1; int l = (dx * cci - dz * csi) >> 12; if (l < 0) l = -l; if (f < 0) f = 0; return l < (f * 169 >> 8) + r + 32 ? f : -1; }
static bool see(float x, float z, float r, float *f) { float dx = wr(x - g.cam.x), dz = wr(z - g.cam.z); *f = dx * g.cam.s + dz * g.cam.c; return *f > -r && absf(dx * g.cam.c - dz * g.cam.s) < maxf(*f, 0) * .66f + r + 2; }
static int fogof(float f) { int i = (int)f; return fog_[i < 0 ? 0 : i > 129 ? 129 : i]; }

typedef struct { float p[3], r[3], u[3], f[3]; } Axes;
static void turn(float *a, float *b, float t) { float s = sinx(t), c = cosx(t); for (int i = 0; i < 3; i++) { float q = a[i] * c + b[i] * s; b[i] = b[i] * c - a[i] * s; a[i] = q; } }
static Axes axes(float x, float y, float z, const float *up, float h, float flip, float roll) {
    Axes A = {{x, y, z}}; float l = 1 / sqrtf(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]), *u = A.u, *f = A.f, *r = A.r; for (int i = 0; i < 3; i++) u[i] = up[i] * l; f[0] = sinx(h); f[2] = cosx(h); float d = f[0] * u[0] + f[2] * u[2]; for (int i = 0; i < 3; i++) f[i] -= u[i] * d; l = 1 / sqrtf(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]); for (int i = 0; i < 3; i++) f[i] *= l;
    r[0] = u[1] * f[2] - u[2] * f[1]; r[1] = u[2] * f[0] - u[0] * f[2]; r[2] = u[0] * f[1] - u[1] * f[0]; if (flip) turn(f, u, flip); if (roll) turn(r, u, roll); return A;
}
static const float UPV[3] = {0, 1, 0};
static void into(const Axes *A) { MATRIX_PUSH = 0; const float *q[3] = {A->r, A->u, A->f}; for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) MATRIX_MULT4x3 = (int)(q[k][i] * 2048); MATRIX_MULT4x3 = X(A->p[0]); MATRIX_MULT4x3 = VU(A->p[1]); MATRIX_MULT4x3 = Z(A->p[2]); }
static void away(void) { MATRIX_POP = 1; }
ITCM_CODE __attribute__((noinline)) static void model(const Model *m, int add, int fog) {
    const uint32_t *v = (const uint32_t *)m->v; const int16_t *q = m->v; (void)v; const uint8_t *t = tone_[fog]; int id = -1; GFX_TEX_FORMAT = 0;
    for (int i = 0; i < m->n; i++) { if (m->id[i] != id) { id = m->id[i]; poly(id + add, 31, GL_QUADS); } grey(t[m->tone[i]]); for (int k = 0; k < 4; k++, q += 3) { GFX_VERTEX16 = (uint32_t)(uint16_t)q[1] << 16 | (uint16_t)q[0]; GFX_VERTEX16 = (uint16_t)q[2]; } } st_polys += m->n;
}
static void place(const Model *m, float x, float y, float z, float h, int add, int fog) { Axes A = axes(x, y, z, UPV, h, 0, 0); into(&A); model(m, add, fog); away(); }

// ---------------------------------------------------------------- the sky: bands of dusk, stars, a moon and two far lines of dunes, all fixed to the horizon
static void sky(void) {
    MATRIX_PUSH = 0; for (int i = 0; i < 12; i++) MATRIX_LOAD4x3 = i % 4 == 0 && i < 12 ? 4096 * 8 : 0; int hy = (int)(96 - FOCAL * g.cam.sp / g.cam.cp);
    // a screen dot at 150 m is .73 m across. Everything sits at that depth, each layer a little nearer
#define DEEP(d) (-(150 - (d)) * 128)
#define SV(x, y) V(((x) - 128) * 150 * 128 / FOCAL, (96 - (y)) * 150 * 128 / FOCAL, zz)
    int zz = DEEP(0); poly(63, 31, GL_QUADS); GFX_TEX_FORMAT = 0; static const uint8_t band[] = {1, 1, 3, 5, 8, 12, 18, 24, 28}; int y = hy - 112;
    grey(0); SV(-9, -9); SV(265, -9); SV(265, y); SV(-9, y); for (int i = 0; i < 8; i++, y += 14) { grey(band[i]); SV(-9, y); SV(265, y); SV(265, y + 14); SV(-9, y + 14); } grey(28); SV(-9, y); SV(265, y); SV(265, 260); SV(-9, 260); st_polys += 10;
    zz = DEEP(1); grey(31); int ang = (int)(g.cam.a * (65536 / TAU)); for (int i = 0; i < 70; i++) { int x = 128 + ((int16_t)(i * 25023 - ang) * 1288 >> 16), q = hy - 44 - i * 37 % 80; if (x >= 0 && x < 256 && q >= 0) { SV(x, q); SV(x + 1, q); SV(x + 1, q + 1); SV(x, q + 1); st_polys++; } }
    float ma = an(atanx(-.74f, -.54f) - g.cam.a); if (absf(ma) < .75f) { int mx = 128 + (int)(FOCAL * ma), my = hy - 38; static const int8_t co[17] = {18, 17, 13, 7, 0, -7, -13, -17, -18, -17, -13, -7, 0, 7, 13, 17, 18}; for (int i = 0; i < 16; i += 2) { SV(mx, my); for (int k = 0; k < 3; k++) SV(mx + co[i + k], my + co[(i + k + 12) & 15]); st_polys++; } }
    for (int k = 0; k < 2; k++) { zz = DEEP(2 + k * 2); grey(k ? 20 : 15); int px_ = 0, ph = 0; for (int x = -8; x <= 264; x += 16) { float t = g.cam.a + (x - 128) / (float)FOCAL; int h = (int)(k ? 4 + 5 * absf(sinx(t * 4 + 1)) : 9 + 6 * absf(sinx(t * 3)) + 3 * sinx(t * 7 + 1)); if (x > -8) { SV(px_, hy - ph); SV(x, hy - h); SV(x, hy + 12); SV(px_, hy + 12); st_polys++; } px_ = x; ph = h; } }
    MATRIX_POP = 1;
}

// ---------------------------------------------------------------- the ground: strips of 4 m squares, each row cut to what the camera can see
ITCM_CODE __attribute__((target("arm"), noinline)) static void land(void) {
    int cx = ox >> 2, cz = oz >> 2, s = (int)(g.cam.s * 4096), c = (int)(g.cam.c * 4096), camx = (int)(wr(g.cam.x - ox) * 256), camz = (int)(wr(g.cam.z - oz) * 256), nu = (ox & 60) * 64, nv = (oz & 60) * 64, wide = 1536 + (int)(maxf(0, (g.cam.y - terrain(g.cam.x, g.cam.z)) * g.cam.sp) * 200); GFX_POLY_FORMAT = POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(0) | BIT(12) | BIT(13);
    const int far = limit * 256; for (int j = -31; j <= 31; j++) { int state = 0, x0 = -122 * 256 - camx, z0 = (j * 4 + 2) * 256 - camz, F = x0 * s + z0 * c, L = x0 * c - z0 * s;                    // 0 no strip open, 1 close-up texture, 2 far texture
        for (int i = -31; i <= 31; i++) {
            int f = F >> 12, l = L >> 12; F += 1024 * s; L += 1024 * c; if (f < -768 || f > far + 640) { state = 0; continue; } if (l < 0) l = -l; if (l > (f * 166 >> 8) + wide) { if (state) break; continue; }
            int want = f < 30 * 256 && tile_ready(cx + i, cz + j) ? 1 : 2; bool open = state == want; if (!open) { state = want; if (want == 1) { GFX_TEX_FORMAT = 0 | 5 << 20 | 5 << 23 | GL_RGB16 << 26 | BIT(16) | BIT(17); GFX_PAL_FORMAT = 0; } else { GFX_TEX_FORMAT = (0x8000 >> 3) | 6 << 20 | 6 << 23 | GL_RGB4 << 26 | BIT(16) | BIT(17); GFX_PAL_FORMAT = 32 >> 3; } GFX_BEGIN = GL_TRIANGLE_STRIP; }
            for (int a = open; a < 2; a++) for (int b = 0; b < 2; b++) { int wx = (i + a) * 4, wz = (j + b) * 4, k = ((cz + j + b) & 127) << 7 | ((cx + i + a) & 127), e = ((wx * 256 - camx) * s + (wz * 256 - camz) * c) >> 12, d = e >> 8, vx = wx * 128, vz = wz * 128; if (e > far) { vx -= (e - far) * s >> 13; vz -= (e - far) * c >> 13; d = limit; } if (d < 0) d = 0; if (d > 129) d = 129;
                GFX_COLOR = tone_[fog_[d]][light[k]] | code_[d] << 5; if (want == 1) tc(nu + wx * 64, nv + wz * 64); else tc((ox + wx) * 16, (oz + wz) * 16); V(vx, ht[k] >> 1, vz); } st_polys += 2;
        } }
}

// ---------------------------------------------------------------- small things
static void bill(float x, float y, float z, float w, float h, int off, int sx, int sy, int id, int alpha, int col) {      // a picture that faces the camera
    int dx = (int)(g.cam.c * w * 64), dz = (int)(-g.cam.s * w * 64), a = X(x), b = VU(y), c = Z(z), H = VU(h), u = 128 << sx, v = 128 << sy; GFX_TEX_FORMAT = ((SPR + off) >> 3) | sx << 20 | sy << 23 | GL_RGB4 << 26 | BIT(29); GFX_PAL_FORMAT = 48 >> 3; poly(id, alpha, GL_QUADS); GFX_COLOR = col; tc(0, v); V(a - dx, b, c - dz); tc(0, 0); V(a - dx, b + H, c - dz); tc(u, 0); V(a + dx, b + H, c + dz); tc(u, v); V(a + dx, b, c + dz); st_polys++;
}
static void him(void) { int d = (int)((p.h - g.cam.a) / TAU * 8 + 800.5f) & 7; const float S = 2.667f; if (p.pose == POSE_GLIDE) { int b = (int)(p.bank * 3 + 10.5f) - 10; b = b < -2 ? -2 : b > 2 ? 2 : b; int side = d >= 5 ? 0 : d == 0 ? 1 : 2; bill(p.x, p.y - S / 2 + .5f, p.z, S * 2, S, S_GLIDE + ((b + 2) * 3 + side) * 2048, 4, 3, 57, 31, 0x3FF); } else { int fr = p.pose == POSE_RUN ? 1 + ((int)(p.ph * 8) & 7) : p.pose; bill(p.x, p.y - .125f, p.z, S, S, (fr * 8 + d) * 1024, 3, 3, 57, 31, 0x3FF); } }
static void shadow(float x, float y, float z, float w, float l, float h) {
    float hi = maxf(0, y - ground(x, z)), e = minf(1, 3 / (1 + hi * .25f)), c = cosx(h), s = sinx(h), k = minf(hi, 14) * .7f; static const int8_t q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; float f = fwd(x, z); int d = f < 0 ? 0 : f > 129 ? 129 : (int)f; poly(1, 22, GL_QUADS); GFX_TEX_FORMAT = 0; GFX_COLOR = code_[d] << 5;
    for (int i = 0; i < 4; i++) { float a = q[i][0] * w, b = q[i][1] * l, X_ = x + (a * c + b * s) * e + .74f * k, Z_ = z + (b * c - a * s) * e + .54f * k; V(X(X_), VU(ground(X_, Z_) + .09f), Z(Z_)); } st_polys++;
}
void puff(float x, float y, float z, float k) { if (n_dust < N_DUST) dust[n_dust++] = (Dust){x, y, z, k, 0, rndf()}; }
void spray(float x, float y, float z, float vx, float vy, float vz) { if (n_clod < N_CLOD) clod[n_clod++] = (Clod){x, y, z, vx + (rndf() - .5f) * 2.4f, vy * (.55f + rndf() * .7f), vz + (rndf() - .5f) * 2.4f, 0, rndf()}; }
static void specks(float dt) {
    for (int i = n_clod; i--;) { Clod *q = &clod[i]; q->t += dt; q->vy -= 13 * dt; q->x += q->vx * dt; q->y += q->vy * dt; q->z += q->vz * dt; if (q->t > 1.3f || (q->vy < 0 && q->y < terrain(q->x, q->z))) { *q = clod[--n_clod]; continue; } float f; if (!see(q->x, q->z, 0, &f) || f < 1.5f) continue; float r = (f < 9 ? q->k < .5f ? 1.5f : 1 : f < 22 ? 1 : .5f) * f / FOCAL; int dx = (int)(g.cam.c * r * 128), dz = (int)(-g.cam.s * r * 128), x = X(q->x), y = VU(q->y), z = Z(q->z), h = (int)(r * 256); poly(0, 31, GL_QUADS); plain(q->k < .55f ? 31 : 0); V(x - dx, y, z - dz); V(x - dx, y + h, z - dz); V(x + dx, y + h, z + dz); V(x + dx, y, z + dz); st_polys++; }
    for (int i = n_dust; i--;) { Dust *q = &dust[i]; q->t += dt * 1.3f; q->y += dt * 1.1f * q->k; q->x += dt * (q->q - .5f) * 3 * q->k; q->z += dt * (fmodf(q->q * 7, 1) - .5f) * 3 * q->k; if (q->t > 1) { *q = dust[--n_dust]; continue; } float f; if (!see(q->x, q->z, 1, &f) || f < 1.5f) continue; float r = (.12f + q->t * .6f) * q->k; int d = f > 129 ? 129 : (int)f; bill(q->x, q->y - r, q->z, r * 2, r * 2, S_DOT, 1, 1, 2 + (i & 3), 1 + (int)(23 * (1 - q->t)), 31 | code_[d] << 5); }
}

// ---------------------------------------------------------------- the machines
static void vehicle(int k, const Axes *b, float st, float spin, float droop, float sq, bool rider, float lean, float nose, int fog) {
    const float *w = &wheel_at[k * 8]; for (int i = 0; i < 2; i++, w += 4) for (int s = k == COURSER ? 1 : -1; s < 2; s += 2) { Axes q = *b; float x = w[0] * s, y = w[2] - droop * .16f, z = w[1]; for (int a = 0; a < 3; a++) q.p[a] += b->r[a] * x + b->u[a] * y + b->f[a] * z; if (w[3] > 0 && st) turn(q.f, q.r, st * .45f); turn(q.f, q.u, -spin * .5f / w[2]); into(&q); model(&wheel[k * 2 + i], 48 + i * 4 + (s > 0 ? 2 : 0), fog); away(); }
    Axes B = *b; float up = sq + droop * .06f; for (int a = 0; a < 3; a++) B.p[a] += b->u[a] * up; if (lean) turn(B.r, B.u, -lean); if (nose) turn(B.f, B.u, nose); into(&B); model(&hull[k], 0, fog); if (k == COURSER && rider) model(&him_bike[p.air && p.mode == M_DRIVE], 0, fog); away();
}
static void upright(float x, float y, float z, float w, float y0, float y1, int col, int id) { int dx = (int)(g.cam.c * w * 128), dz = (int)(-g.cam.s * w * 128), a = X(x), b = Z(z), h0 = VU(y + y0), h1 = VU(y + y1); poly(id, 31, GL_QUADS); grey(col); V(a - dx, h0, b - dz); V(a - dx, h1, b - dz); V(a + dx, h1, b + dz); V(a + dx, h0, b + dz); st_polys++; }
static void flag(float x, float z, float n, float t, int fog) { float y = terrain(x, z), w = .2f * sinx(t); GFX_TEX_FORMAT = 0; int c = tone_[fog][0]; upright(x, y, z, .12f, 0, 5, c, 9); int a = X(x), b = Z(z), dx = (int)(g.cam.c * (2 * n + w) * 128), dz = (int)(-g.cam.s * (2 * n + w) * 128); poly(10, 31, GL_TRIANGLES); grey(c); V(a, VU(y + 5), b); V(a + dx, VU(y + 5 - .6f * n), b + dz); V(a, VU(y + 5 - 1.6f * n), b); st_polys++; }
static void devil(float x, float z, float f) {                       // a leaning funnel, wound with dark and pale bands that climb as it turns
    float y = terrain(x, z) - .4f, t = g.clock * 1.6f, px_ = 0, pz_ = 0, pw = .35f; int fg = fogof(f) / 3, n = 11; t -= (int)t; for (int i = 0; i <= n; i++) { float h = i ? (i - 1 + t) : 0; if (h > n - 1) h = n - 1; float w = .35f + h * h * .034f + h * .06f, sway = h * .13f, cx = x + sinx(g.clock * 1.3f + h * .5f) * sway, cz = z + cosx(g.clock * 1.1f + h * .5f) * sway;
        if (i) { float y0 = y + maxf(0, i - 2 + t) * 2.5f, y1 = y + h * 2.5f, k = .5f + h * .07f; if (i == 1) y0 = y; int a = (int)(g.cam.c * pw * 128), b = (int)(-g.cam.s * pw * 128), c = (int)(g.cam.c * w * 128), e = (int)(-g.cam.s * w * 128); int band = (i + (int)(g.clock * 1.6f)) & 1; poly(16 + (band ? 0 : 8), 31, GL_QUADS); plain(tone_[fg][band ? 3 : 27]); V(X(px_) - a, VU(y0 - (i > 1 ? k : 0)), Z(pz_) - b); V(X(cx) - c, VU(y1 - k), Z(cz) - e); V(X(cx) + c, VU(y1 + k), Z(cz) + e); V(X(px_) + a, VU(y0 + (i > 1 ? k : 0)), Z(pz_) + b); st_polys++; }
        px_ = cx; pz_ = cz; pw = w; }
    int d = (int)f; d = d < 0 ? 0 : d > 129 ? 129 : d; for (int i = 0; i < 5; i++) { float a = g.clock * 5 + i * 1.256f; bill(x + sinx(a) * 1.8f, y, z + cosx(a) * 1.8f, 1.5f, 1.2f, S_DOT, 1, 1, 2 + i, 20, 31 | code_[d] << 5); }
}
static void world(void) {
    float f; static int16_t si[N_STILL][2], pi[N_POST][2]; if (!si[0][0]) { for (int i = 0; i < N_STILL; i++) { si[i][0] = still_at[i * 3] * 16; si[i][1] = still_at[i * 3 + 1] * 16; } for (int i = 0; i < N_POST; i++) { pi[i][0] = post_at[i * 3] * 16; pi[i][1] = post_at[i * 3 + 2] * 16; } }
    for (int i = 0; i < N_STILL; i++) { const float *q = &still_at[i * 3]; int d = seei(si[i][0], si[i][1], 192) >> 4; if (d >= 0 && d < q[2]) place(&still[i], q[0], 0, q[1], 0, 0, fog_[d]); } GFX_TEX_FORMAT = 0;
    for (int i = 0; i < N_POST; i++) { const float *q = &post_at[i * 3]; int d = seei(pi[i][0], pi[i][1], 0); if (d < 16 || d > 85 * 16) continue; int c = tone_[fog_[d >> 4]][0]; upright(q[0], q[1], q[2], .09f, 0, .95f, c, 11); upright(q[0], q[1], q[2], .13f, .95f, 1.25f, 31, 12); }
    for (int i = 0; i < 8; i++) { Road r = road_at(gate_s[i], 0); if (see(r.x, r.z, 9, &f) && f < 110) for (int s = -8; s < 9; s += 16) flag(r.x + r.dz * s, r.z - r.dx * s, i == g.next && p.mode == M_DRIVE ? 1.6f : 1, g.clock * 6 + s, fogof(f)); }
    if (p.mode == M_SAIL) for (int i = 0; i < 12; i++) if (!(lamps >> i & 1)) { const float *l = &lamp_at[i * 3]; if (!see(l[0], l[2], 2, &f) || f > 100 || f < 1) continue; bill(l[0], l[1] - 1.15f, l[2], 2.3f, 2.3f, S_DOT, 1, 1, 13, 31, 31 << 5); bill(l[0] - g.cam.s * .1f, l[1] - .8f, l[2] - g.cam.c * .1f, 1.6f, 1.6f, S_DOT, 1, 1, 14, 31, 0x3FF); }
    if (see(thing[T_LUNA].x, thing[T_LUNA].z, 30, &f) && f < 138) place(luna, thing[T_LUNA].x, 40 + terrain(thing[T_LUNA].x, thing[T_LUNA].z), thing[T_LUNA].z, g.clock * .03f + 1 + PI_F / 2, 0, fogof(f) / 2);
    if (!FOUND(T_PALLID) && see(thing[T_PALLID].x, thing[T_PALLID].z, 3, &f) && f < 100) { Axes A = axes(thing[T_PALLID].x, terrain(thing[T_PALLID].x, thing[T_PALLID].z) + .8f, thing[T_PALLID].z, UPV, .4f, 1.35f, 0); into(&A); model(pallid, 0, fogof(f)); away(); }      // stood in the crest
    for (int i = 0; i < 3; i++) { float x = thing[T_DEVIL + i].x, z = thing[T_DEVIL + i].z; if (see(x, z, 5, &f) && f > 0 && f < 112) devil(x, z, f); }
    if (g.mark >= 0 && see(g.mx, g.mz, 1, &f) && f > 2 && f < 116) { GFX_TEX_FORMAT = 0; float w = maxf(.12f, f * .006f); upright(g.mx, terrain(g.mx, g.mz), g.mz, w, 0, 30, fmodf(g.clock, .8f) < .4f ? 0 : 31, 15); }      // the marked spot: a tall blinking line
    for (int i = 0; i < 3; i++) { Car *q = &car[i]; if (((p.mode == M_DRIVE || p.mode == M_SAIL) && i == g.ride) || !see(q->x, q->z, 3, &f) || f > 95) continue; int fg = fogof(f); if (f < 40) shadow(q->x, q->y, q->z, kinds[i].half, kinds[i].len, q->h); Axes A = axes(q->x, q->y + .03f, q->z, q->up, q->h, 0, 0); vehicle(i, &A, 0, q->spin, 0, 0, false, 0, 0, fg); }
}

// ---------------------------------------------------------------- the camera
static float ca, cy, cd = 8, cp = .16f; static bool snap;
void view_snap(float h) { ca = h; cd = 7; cp = .16f; snap = true; }
void view(float dt) {
    const int m = p.mode; float k = minf(1, dt * 3.6f), y = ground(p.x, p.z); bool ft = m == M_FOOT, gl = ft && (p.state == F_GLIDE || (p.state == F_AIR && p.vy < -9)); float look = ft ? p.cam : p.h + (m == M_DRIVE && !p.air ? clampf(atanx(p.slip, maxf(p.v, 5)) * .55f, -.5f, .5f) + p.steer * .1f : 0); ca = an(ca + an(look - ca) * minf(1, dt * (ft ? 14 : 4.2f)));
    float D = m == M_DRIVE ? g.ride == COURSER ? 5.6f : g.ride == NACUNDA ? 8 : 6.6f : m == M_BOARD ? 5.2f : ft ? gl ? 9.3f : 6.4f : 11, U = m == M_DRIVE ? g.ride == COURSER ? 2.3f : 2.9f : m == M_BOARD ? 2.5f : ft ? gl ? 4.4f : 2.7f : 5.4f, h = p.y - y; cd = mixf(cd, D + minf(4, p.air * h * .5f), k);
    for (int i = 0; i < 12 && cd > 2.5f && tower_hit(p.x - sinx(ca) * cd, p.z - cosx(ca) * cd, p.y + 1.5f, .8f, 0, 0); i++) cd -= .6f; float x = p.x - sinx(ca) * cd, z = p.z - cosx(ca) * cd, gy = ground(x, z), ty = maxf(p.y + U, gy + 1.5f); cy = snap || absf(ty - cy) > 25 ? ty : mixf(cy, ty, minf(1, dt * 8)); cy = maxf(cy, gy + .9f); snap = false;
    float want = (m == M_DRIVE ? .17f : m == M_BOARD ? .24f : ft ? gl ? .3f : .2f : .12f) + clampf((cy - p.y - U) * .09f, -.12f, .3f) + (wing() || m == M_SAIL ? 0 : -clampf((p.y - gy) * .03f, -.1f, .1f)); cp = mixf(cp, want, k); g.cam = (Cam){x, cy, z, ca, sinx(ca), cosx(ca), sinx(cp), cosx(cp)}; tiles_plan(x + g.cam.s * 14, z + g.cam.c * 14);
}

void scene(float dt) {
    st_polys = 0; const Cam *c = &g.cam; csi = (int)(c->s * 4096); cci = (int)(c->c * 4096); cxi = (int)(c->x * 16); czi = (int)(c->z * 16); uint32_t T0 = cpuGetTiming(); haze(); ox = fl(c->x) & ~3; oz = fl(c->z) & ~3; sky();
    int32_t R[9] = {(int)(c->c * 32768), (int)(c->sp * c->s * 32768), (int)(-c->cp * c->s * 32768), 0, (int)(c->cp * 32768), (int)(c->sp * 32768), (int)(-c->s * 32768), (int)(c->sp * c->c * 32768), (int)(-c->cp * c->c * 32768)};
    for (int i = 0; i < 9; i++) MATRIX_LOAD4x3 = R[i]; float dx = -(c->x - ox) * 1024, dy = -c->y * 1024, dz = -(c->z - oz) * 1024; for (int i = 0; i < 3; i++) MATRIX_LOAD4x3 = (int)(dx * (R[i] * (1 / 32768.0f)) + dy * (R[3 + i] * (1 / 32768.0f)) + dz * (R[6 + i] * (1 / 32768.0f)));
    uint32_t T1 = cpuGetTiming(); land(); uint32_t T2 = cpuGetTiming(); world(); uint32_t T3 = cpuGetTiming(); int m = p.mode;
    if (m == M_DRIVE) { const Kind *k = &kinds[g.ride]; shadow(p.x, p.y, p.z, k->half, k->len, p.h); Axes A = axes(p.x, p.y + .03f - minf(.36f, p.sink * .4f), p.z, p.up, p.h, p.flip + p.wheel, -p.roll); vehicle(g.ride, &A, p.st, p.spin, p.air ? minf(1, p.t * 5) : 0, p.sq, true, g.ride == COURSER ? p.lean * -2.2f : p.lean, p.nose, 0); }
    else if (m == M_BOARD) { shadow(p.x, p.y, p.z, .35f, .9f, p.h + p.roll); Axes A = axes(p.x, p.y + .04f, p.z, p.up, p.h + p.roll, p.flip, -p.st * .32f); into(&A); model(pallid, 0, 0); away(); for (int i = 0; i < 3; i++) A.p[i] += A.u[i] * .07f; into(&A); model(&him_board[grind.on ? 4 : p.air ? p.grab ? 3 : 2 : p.hop > .1f ? 1 : 0], 0, 0); away(); }
    else if (m == M_FOOT) { shadow(p.x, p.y, p.z, p.state == F_GLIDE ? 1.3f : .3f, .35f, p.h); him(); }
    else { Road a = road_at((int)tow.s, 0), e = road_at((int)tow.s + 1, 0), b = road_at((int)tow.s - 2, 0); float fr = tow.s - (int)tow.s; a.x += a.dx * fr; a.z += a.dz * fr; float y = ground(a.x, a.z), sl = (ground(e.x, e.z) - ground(b.x, b.z)) / 3, up[3] = {-sl * a.dx, 1, -sl * a.dz}; const Kind *k = &kinds[g.ride]; shadow(a.x, y, a.z, k->half, k->len, a.h); Axes A = axes(a.x, y + .03f, a.z, up, a.h, 0, 0); vehicle(g.ride, &A, 0, g.clock * 30, 0, 0, true, 0, 0, 0);
        shadow(p.x, p.y, p.z, 3, .7f, p.h); A = axes(p.x, p.y, p.z, UPV, p.h, -.06f, -p.st * .35f); into(&A); model(sphinx, 0, 0); away(); Axes H = A; for (int i = 0; i < 3; i++) { H.r[i] = A.f[i]; H.f[i] = A.r[i]; } into(&H); model(him_sail, 0, 0); away();
        poly(16, 31, GL_QUADS); plain(0); float hx = p.x + A.u[0] * 1.6f, hy = p.y + 1.6f, hz = p.z + A.u[2] * 1.6f, tx = a.x - a.dx * 2, tz = a.z - a.dz * 2; int w = (int)(g.cam.c * 5), v = (int)(-g.cam.s * 5); V(X(hx) - w, VU(hy), Z(hz) - v); V(X(hx) + w, VU(hy), Z(hz) + v); V(X(tx) + w, VU(y + 1.1f), Z(tz) + v); V(X(tx) - w, VU(y + 1.1f), Z(tz) - v); st_polys++; }
    uint32_t T4 = cpuGetTiming(); specks(dt); dbg[50] = T1 - T0; dbg[51] = T2 - T1; dbg[52] = T3 - T2; dbg[53] = T4 - T3; dbg[54] = cpuGetTiming() - T4; GFX_FLUSH = GL_WBUFFERING; if (st_polys > 1990) limit = limit > 70 ? limit - 6 : limit; else if (st_polys < 1840 && limit < FARZ && ++easy_ > 12) { limit++; easy_ = 9; }
}
