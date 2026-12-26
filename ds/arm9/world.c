// The desert. Heights every 4 m, tyre tracks every 25 cm for all 512 m of it, and built ramps laid on top.
#include "game.h"
#include <string.h>
static uint32_t seed = 0x9E3779B9; uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
float hyp(float a, float b) { float n = a * a + b * b; if (n < 1e-8f) return 0; if (n < 4000) return sqrt32((uint32_t)(n * 1048576.0f)) * (1 / 1024.0f); return sqrt32((uint32_t)(n * 256.0f)) * (1 / 16.0f); }
float atanx(float y, float x) { float a = absf(x), b = absf(y); if (a + b < 1e-9f) return 0; bool f = b > a; float t = f ? a / b : b / a, u = t * t, r = t * (.9998660f + u * (-.3302995f + u * (.1801410f + u * (-.0851330f + u * .0208351f)))); if (f) r = PI_F / 2 - r; if (x < 0) r = PI_F - r; return y < 0 ? -r : r; }

ITCM_CODE __attribute__((target("arm"), noinline)) float terrain(float x, float z) {
    int X = fl(x * 1024), Z = fl(z * 1024), i = X >> 12, j = Z >> 12, a = X & 4095, b = Z & 4095;
#define HT(i, j) ht[((j) & 127) << 7 | ((i) & 127)]
    int q1 = HT(i + 1, j), q2 = HT(i, j + 1), h;
    if (a + b < 4096) { int o = HT(i, j); h = (o << 12) + a * (q1 - o) + b * (q2 - o); } else { int o = HT(i + 1, j + 1); h = (o << 12) + (4096 - a) * (q2 - o) + (4096 - b) * (q1 - o); }
    return h * (1 / 1048576.0f);
}
static uint8_t rampy[4096];                                        // 8 m squares with a ramp near
static int16_t rampi[N_RAMP][2];                                  // where they stand, in 1/16 m, so far ones are thrown out quickly
ITCM_CODE __attribute__((noinline)) float on_ramp(float x, float z) {
    if (!rampy[(fl(z) >> 3 & 63) << 6 | (fl(x) >> 3 & 63)]) return 0; float h = 0; int X = (int)(x * 16), Z = (int)(z * 16);
    for (int i = 0; i < N_RAMP; i++) { if ((unsigned)(((X - rampi[i][0] + 208) & 8191)) > 416 || (unsigned)(((Z - rampi[i][1] + 208) & 8191)) > 416) continue; const float *r = &ramp[i * 8]; float dx = wr(x - r[0]), dz = wr(z - r[1]); float f = dx * r[2] + dz * r[3], o = dx * r[3] - dz * r[2]; if (absf(f) <= r[4] && absf(o) <= r[5]) { float y = mixf(r[6], r[7], (f + r[4]) / (2 * r[4])); if (y > h) h = y; } }
    return h;
}
// clipping the side of a ramp slides him along it, never stops him dead
bool flank(void) {
    for (int i = 0; i < N_RAMP; i++) { const float *r = &ramp[i * 8]; float dx = wr(p.x - r[0]), dz = wr(p.z - r[1]), f = dx * r[2] + dz * r[3], o = dx * r[3] - dz * r[2]; if (absf(f) > r[4] || absf(o) > r[5]) continue;
        if (absf(o) > r[5] - 1.6f) { float e = o < 0 ? -1 : 1, k = r[5] + .4f - absf(o), v = (p.vx * r[2] + p.vz * r[3]) * .92f; p.x = wrap(p.x + r[3] * e * k); p.z = wrap(p.z - r[2] * e * k); p.vx = r[2] * v + r[3] * e * 1.5f; p.vz = r[3] * v - r[2] * e * 1.5f; return true; }
        p.vx *= .3f; p.vz *= .3f; return false; }
    return false;
}
bool tower_hit(float x, float z, float y, float r, float *dx, float *dz) {
    float a = wr(x - thing[T_TOWER].x), b = wr(z - thing[T_TOWER].z); if (absf(a) > 9 || absf(b) > 9) return false; for (int i = 0; i < 4; i++) { const float *t = &tower_at[i * 3]; float A = t[0] + r - absf(a), B = t[0] + r - absf(b); if (y < t[1] - 1 || y > t[2] - .3f || A <= 0 || B <= 0) continue; if (dx) { *dx = A < B ? a < 0 ? -A : A : 0; *dz = A < B ? 0 : b < 0 ? -B : B; } return true; } return false;
}
Road road_at(int s, float o) { s = imod(s, N_ROAD); float dx = road_dx[s] * (1 / 16384.0f), dz = road_dz[s] * (1 / 16384.0f); return (Road){road_x[s] * (1 / 32.0f) + dz * o, road_z[s] * (1 / 32.0f) - dx * o, dx, dz, road_h[s] * (1 / 8192.0f)}; }
int road_near(float x, float z, float *d) {
    static int lx = -1, lz, lk; static float ld; int X = (int)(x * 32), Z = (int)(z * 32); if (X != lx || Z != lz) { lx = X; lz = Z; int b = 0x7FFFFFFF; for (int i = 0; i < N_ROAD; i += 8) { int dx = road_x[i] - X, dz = road_z[i] - Z, q = dx * dx + dz * dz; if (q < b) { b = q; lk = i; } } for (int k = lk - 8, e = lk + 8; k <= e; k++) { int i = k < 0 ? k + N_ROAD : k >= N_ROAD ? k - N_ROAD : k, dx = road_x[i] - X, dz = road_z[i] - Z, q = dx * dx + dz * dz; if (q < b) { b = q; lk = i; } } ld = sqrt32(b) * (1 / 32.0f); }
    if (d) *d = ld; return lk;
}

// ---- tracks. G: two bits a cell, a megabyte. far: one cell a metre, for the distance. map_px: the touch screen's picture
static uint8_t G[2048 * 512] __attribute__((aligned(4))), far_[512 * 128] __attribute__((aligned(4))); uint8_t map_px[192 * 192];
static uint8_t map_lv[192 * 192 / 4]; static struct { uint32_t cell; uint32_t t; } recent[4096];
#define GET(B, w, x, z) (B[(z) * (w) + ((x) >> 2)] >> (((x) & 3) * 2) & 3)
#define SET(B, w, x, z, v) do { uint8_t *q_ = &B[(z) * (w) + ((x) >> 2)]; int s_ = ((x) & 3) * 2; *q_ = (*q_ & ~(3 << s_)) | (v) << s_; } while (0)
int cell_at(float x, float z) { int X = fl(x * 4) & 2047, Z = fl(z * 4) & 2047; return GET(G, 512, X, Z); }
// a 64 m window of close-up track texture, held as 4 m tiles, each the size of one patch of ground
#define TILES 16
#define NEAR_TEX ((volatile uint16_t *)VRAM_C)                             // 256 x 256, 16 colours
#define FAR_TEX ((uint16_t *)VRAM_C + 0x4000)                     // 512 x 512, 4 colours
typedef uint32_t __attribute__((may_alias)) word;
static struct { int key; bool dirty; uint16_t px[64] __attribute__((aligned(4))); } tile[TILES * TILES]; static uint16_t farq[256]; static int n_farq; static uint8_t sendq[TILES * TILES]; static int n_send;
static inline int key_of(int cx, int cz) { return (cz & 127) << 7 | (cx & 127); }
bool tile_ready(int cx, int cz) { return tile[(cz & 15) << 4 | (cx & 15)].key == key_of(cx, cz); }
static inline int ripple(int x, int z) { static const uint8_t R[16] = {0, 1, 2, 2, 1, 0, 0, 1, 1, 0, 1, 2, 2, 1, 0, 0}; return ((x * 5 + R[z & 15] * 6 + R[x & 15] * 2 + (z >> 2)) & 31) < 7; }
static void tile_make(int i, int cx, int cz) {
    uint16_t *o = tile[i].px; int X = (cx & 127) << 4, Z = (cz & 127) << 4; for (int z = 0; z < 16; z++) { const uint8_t *r = &G[(Z + z) * 512 + (X >> 2)]; for (int b = 0; b < 4; b++) { int v = *r++, w = 0; for (int x = 0; x < 4; x++, v >>= 2) { int k = v & 3 ? (v & 3) + 1 : ripple(b * 4 + x + (X & 16), z + (Z & 16)); w |= k << (x * 4); } *o++ = w; } }
    tile[i].key = key_of(cx, cz); if (!tile[i].dirty) { tile[i].dirty = true; sendq[n_send++] = i; }
}
void tiles_plan(float x, float z) { int cx = fl(x) >> 2, cz = fl(z) >> 2, left = 14; for (int r = 0; r < 8 && left > 0; r++) for (int j = -r; j <= r && left > 0; j++) for (int i = -r; i <= r; i += (j == -r || j == r) ? 1 : r ? 2 * r : 1) { int a = cx + i, b = cz + j, t = (b & 15) << 4 | (a & 15); if (tile[t].key != key_of(a, b)) { tile_make(t, a, b); if (!--left) break; } } }
void tiles_send(void) {
#ifdef PROBE                                                       // tests only: is the texture what the tracks say it is?
    if (dbg[59] == 1) { dbg[59] = 2; vramSetBankC(VRAM_C_LCD); int bad = 0, seen = 0; for (int i = 0; i < TILES * TILES; i++) if (tile[i].key >= 0 && !tile[i].dirty) { seen++; int X = (tile[i].key & 127) << 4, Z = (tile[i].key >> 7) << 4; for (int z = 0; z < 16; z++) for (int x = 0; x < 16; x++) { int v = GET(G, 512, X + x, Z + z), k = NEAR_TEX[(i >> 4) * 1024 + (i & 15) * 4 + z * 64 + (x >> 2)] >> ((x & 3) * 4) & 15; bad += v ? k != v + 1 : k > 1; } } dbg[58] = bad << 16 | seen; vramSetBankC(VRAM_C_TEXTURE_SLOT0); }
#endif
    if (!n_send && !n_farq) return; vramSetBankC(VRAM_C_LCD); int n = n_send > 40 ? 40 : n_send;
    for (int k = 0; k < n; k++) { int i = sendq[--n_send]; tile[i].dirty = false; volatile uint32_t *d = (volatile uint32_t *)(NEAR_TEX + (i >> 4) * 16 * 64 + (i & 15) * 4); const word *s = (const word *)tile[i].px; for (int y = 0; y < 16; y++, d += 32) { d[0] = *s++; d[1] = *s++; } }
    const uint16_t *f = (const uint16_t *)far_; for (int k = 0; k < n_farq; k++) ((volatile uint16_t *)FAR_TEX)[farq[k]] = f[farq[k]]; n_farq = 0; vramSetBankC(VRAM_C_TEXTURE_SLOT0);
}
static void map_cell(int X, int Z, int v) {
    int mx = X * 192 >> 11, my = 191 - (Z * 192 >> 11), i = my * 192 + mx, s = (i & 3) * 2; if ((map_lv[i >> 2] >> s & 3) >= v) return; map_lv[i >> 2] = (map_lv[i >> 2] & ~(3 << s)) | v << s;
    if (v == 1) { map_px[i] = (mx + my) & 1 ? 2 : 1; return; } map_px[i] = 2; if (v == 3) { if (mx < 191) map_px[i + 1] = 2; if (my < 191) { map_px[i + 192] = 2; if (mx < 191) map_px[i + 193] = 2; } }
}
static void retile(int X, int Z) { int cx = X >> 4, cz = Z >> 4, t = (cz & 15) << 4 | (cx & 15); if (tile[t].key == key_of(cx, cz)) { int k = GET(G, 512, X, Z); uint16_t *q = &tile[t].px[(Z & 15) * 4 + ((X & 15) >> 2)]; int s = (X & 3) * 4; *q = (*q & ~(15 << s)) | (k + 1) << s; if (!tile[t].dirty) { tile[t].dirty = true; sendq[n_send++] = t; } } }
static void refar(int X, int Z, int v) { X >>= 2; Z >>= 2; SET(far_, 128, X, Z, v); int w = Z * 64 + (X >> 3); if (n_farq && farq[n_farq - 1] == w) return; if (n_farq < 256) farq[n_farq++] = w; }
void track(float x, float z) {                                       // one pass of a wheel. The same pass never counts twice
    int X = fl(x * 4) & 2047, Z = fl(z * 4) & 2047; uint32_t c = Z << 11 | X, now = (uint32_t)(g.clock * 4) + 10, h = (Z & 63) << 6 | (X & 63); if (recent[h].cell == c && recent[h].t && now - recent[h].t < 4) { recent[h].t = now; return; } recent[h].cell = c; recent[h].t = now;
    int v = GET(G, 512, X, Z); if (v < 3) { v++; SET(G, 512, X, Z, v); retile(X, Z); } if (GET(far_, 128, X >> 2, Z >> 2) < v) refar(X, Z, v); map_cell(X, Z, v);
}
void mend(float x, float z, float r) { int R = (int)(r * 4), cx = fl(x * 4), cz = fl(z * 4); for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) if (i * i + j * j < R * R) { int X = (cx + i) & 2047, Z = (cz + j) & 2047; if (GET(G, 512, X, Z) == 3) { SET(G, 512, X, Z, 2); retile(X, Z); if (GET(far_, 128, X >> 2, Z >> 2) == 3) refar(X, Z, 2); } } }
void world_init(void) {
    for (int i = 0; i < TILES * TILES; i++) tile[i].key = -1; memset((void *)far_, 0, sizeof far_); dmaFillWords(0, FAR_TEX, 0x10000); dmaFillWords(0, (void *)NEAR_TEX, 0x8000);
    for (int i = 0; i < N_RAMP; i++) { rampi[i][0] = (int)(ramp[i * 8] * 16); rampi[i][1] = (int)(ramp[i * 8 + 1] * 16); int x = (int)ramp[i * 8] >> 3, z = (int)ramp[i * 8 + 1] >> 3; for (int a = -2; a <= 2; a++) for (int b = -2; b <= 2; b++) rampy[((z + b) & 63) << 6 | ((x + a) & 63)] = 1; }
    for (int i = 0; i < 192 * 192; i++) map_px[i] = map_bits[i >> 3] >> (i & 7) & 1 ? 2 : 1;
}
