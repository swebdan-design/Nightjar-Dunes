// The touch screen: every track ever made, and a picture for every machine, find and jump. Touch one to read about it and mark the way.
#include "game.h"
#include <string.h>
#include <stdio.h>
static uint8_t pic[192][256] __attribute__((aligned(32))); static uint16_t *const sub = (uint16_t *)0x06200000;
static inline void dot(int x, int y, int c) { if ((unsigned)x < 256 && (unsigned)y < 192) pic[y][x] = c; }
static void rect(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, c); }
static void words(const char *s, int x, int y, int c, int k) { for (; *s; s++, x += 6 * k) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch < 32 || ch > 127) continue; for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (font[(ch - 32) * 5 + i] >> j & 1) rect(x + i * k, y + j * k, k, k, c); } }
static void panel(int x, int y, int w, int h) { rect(x + 3, y, w - 6, 1, 2); rect(x + 3, y + h - 1, w - 6, 1, 2); rect(x, y + 3, 1, h - 6, 2); rect(x + w - 1, y + 3, 1, h - 6, 2); rect(x + 1, y + 1, 2, 2, 2); rect(x + w - 3, y + 1, 2, 2, 2); rect(x + 1, y + h - 3, 2, 2, 2); rect(x + w - 3, y + h - 3, 2, 2, 2); for (int i = 5; i < w - 4; i += 2) { dot(x + i, y + 3, 2); dot(x + i, y + h - 4, 2); } for (int j = 5; j < h - 4; j += 2) { dot(x + 3, y + j, 2); dot(x + w - 4, y + j, 2); } }
static int mx(float x) { int v = (int)(x * .375f); return v < 0 ? 0 : v > 191 ? 191 : v; }
static int my(float z) { int v = 191 - (int)(z * .375f); return v < 0 ? 0 : v > 191 ? 191 : v; }
static int inside(int v) { return v < 12 ? 12 : v > 179 ? 179 : v; }
static void glyph(int k, int x, int y, int ink, int paper, bool chosen) {      // a small plate with a picture on it
    x = inside(x); y = inside(y); if (chosen) rect(x - 9, y - 8, 19, 17, 2), rect(x - 8, y - 7, 17, 15, 1); if (paper == 1) { rect(x - 8, y - 6, 17, 13, 1); rect(x - 7, y - 7, 15, 15, 1); rect(x - 6, y - 6, 13, 1, 2); rect(x - 6, y + 6, 13, 1, 2); rect(x - 7, y - 5, 1, 11, 2); rect(x + 7, y - 5, 1, 11, 2); } else { rect(x - 7, y - 5, 15, 11, 2); rect(x - 6, y - 6, 13, 13, 2); } const uint16_t *b = &icon[k * 9]; for (int j = 0; j < 9; j++) for (int i = 0; i < 11; i++) if (b[j] >> i & 1) dot(x - 5 + i, y - 4 + j, ink);
}
static void mid(const char *s, int y, int k, int c) { words(s, 225 - (int)strlen(s) * 3 * k, y, c, k); }
static void clock_(char *o, float t) { int a = (int)(t * 10); sprintf(o, "%d:%02d.%d", a / 600, a / 10 % 60, a % 10); }
static void help(void) {
    memset(pic, 1, sizeof pic); panel(0, 0, 256, 192); static const char *const L[] = {"Driving", "A go  B brake  Y get out", "R + left or right: slide", "R alone: its special move", "In the air: D-pad flips", "", "On foot", "A jump, again for wings", "B run  R board  Y whistle", "", "Select: autopilot", "X: ink colours", "Touch the map to mark a spot"}; int y = 14; for (unsigned i = 0; i < sizeof L / sizeof *L; i++) { bool t = i == 0 || i == 6; if (t) rect(10, y - 2, strlen(L[i]) * 6 + 5, 11, 2); words(L[i], 12, y, t ? 1 : 2, 1); y += *L[i] ? 13 : 6; } words("Start: back to the desert", 12, 176, 2, 1);
}
static void draw_map(void) {
    for (int y = 0; y < 192; y++) memcpy(pic[y], &map_px[y * 192], 192); rect(0, 0, 192, 4, 1); rect(0, 188, 192, 4, 1); rect(0, 0, 4, 192, 1); rect(188, 0, 4, 192, 1); panel(0, 0, 192, 192);
    int blink = fmodf(g.clock, 1) < .5f; if (p.mode == M_DRIVE && g.lap > 0) { Road q = road_at(gate_s[g.next], 0); int x = mx(q.x), y = my(q.z); rect(x - 4, y - 4, 9, 9, 1); rect(x - 3, y - 3, 7, 7, 2); if (blink) rect(x - 1, y - 1, 3, 3, 1); }
    for (int i = N_THING; i--;) { if (i < 3 && (p.mode == M_DRIVE || p.mode == M_SAIL) && i == g.ride) continue; const Thing *t = &thing[i]; bool f = i >= T_FIND && i < T_DEVIL && FOUND(i), inkp = i < 3 || (i < T_DEVIL && !f); glyph(t->icon, mx(t->x), my(t->z), inkp ? 1 : 2, inkp ? 2 : 1, g.mark == i); }
    if (g.mark >= N_THING) { int x = mx(g.mx), y = my(g.mz); rect(x - 5, y - 5, 11, 11, 1); for (int k = -4; k <= 4; k++) { rect(x + k, y + k, 2, 1, 2); rect(x + k, y - k, 2, 1, 2); } }
    int x = mx(p.x), y = my(p.z), s = (int)(sinx(p.h) * 256), c = (int)(cosx(p.h) * 256); for (int e = 0; e < 2; e++) for (int b = -9; b < 10; b++) for (int a = -9; a < 10; a++) { int f = a * s - b * c, l = abs(a * c + b * s), k = e ? 0 : 512; if (f < 1792 + k && f > -1280 - k && l < (1792 - f) * 107 / 256 + k * 7 / 10 && !(e && f < -512 && l < (-512 - f) * 11 / 10)) dot(x + a, y + b, e ? 2 : 1); }
    if (g.cardt > 0) { char q[32]; const Thing *t = g.mark >= 0 && g.mark < N_THING ? &thing[g.mark] : 0; int top = my(g.mz) > 110 ? 6 : 156; rect(6, top, 180, 30, 1); rect(7, top + 1, 178, 1, 2); rect(7, top + 28, 178, 1, 2); snprintf(q, sizeof q, "%s  %dm", t ? t->name : "Marked", (int)hyp(wr(g.mx - p.x), wr(g.mz - p.z))); words(q, 11, top + 6, 2, 1); words(t ? t->what : "Select: drive there", 11, top + 17, 2, 1); }
}
static void draw_side(void) {
    char s[24]; rect(192, 0, 64, 192, 1); panel(194, 0, 62, 48); sprintf(s, "%d", (int)(absf(p.v) * 3.6f)); mid(s, 9, 3, 2); mid("km/h", 34, 1, 2); rect(196, 51, 58, 15, 2); mid(p.mode == M_DRIVE ? kinds[g.ride].name : p.mode == M_BOARD ? "Pallid" : p.mode == M_SAIL ? "Sphinx" : wing() ? "Wings" : "On foot", 55, 1, 1);
    static const char *const ST[] = {"Fresh", "Loose", "Packed", "Rutted"}; int bar; if (p.mode == M_DRIVE) { mid("Sink", 72, 1, 2); mid(p.air ? "None" : ST[p.s], 82, 1, 2); bar = (int)(p.sink * 62); if (g.lap > 0) { sprintf(s, "Lap %d", g.lap); mid(s, 107, 1, 2); clock_(s, g.lt); mid(s, 117, 1, 2); } else { mid("Best lap", 107, 1, 2); if (g.best > 0) clock_(s, g.best); else strcpy(s, "-"); mid(s, 117, 1, 2); } }
    else { float h = maxf(0, p.y - terrain(p.x, p.z)); mid("Height", 72, 1, 2); sprintf(s, "%dm", (int)h); mid(s, 82, 1, 2); bar = (int)(h * 1.4f); mid(wing() ? "Lift" : p.mode == M_SAIL ? "Lamps" : "Tricks", 107, 1, 2); if (wing()) sprintf(s, "+%d", (int)(p.lift + .5f)); else if (p.mode == M_SAIL) { int n = 0; for (int i = 0; i < 12; i++) n += lamps >> i & 1; sprintf(s, "%d/12", n); } else sprintf(s, "%d", g.tricks); mid(s, 117, 1, 2); }
    rect(199, 93, 52, 7, 2); rect(200, 94, 50, 5, 1); rect(200, 94, bar > 50 ? 50 : bar < 0 ? 0 : bar, 5, 2); panel(194, 129, 62, 63); mid("Best air", 136, 1, 2); sprintf(s, "%dm", (int)g.bestair); mid(s, 146, 1, 2); mid("Points", 161, 1, 2); sprintf(s, "%d", g.score); mid(s, 171, 1, 2); for (int i = 0; i < 5; i++) { rect(205 + i * 9, 181, 5, 5, 2); if (!(g.found >> i & 1)) rect(206 + i * 9, 182, 3, 3, 1); }
}
void map_draw(void) { static int n; if (g.paused) { if (!g.shown) { help(); g.shown = true; } else return; } else { g.shown = false; switch (n++ & 3) { case 0: draw_map(); return; case 2: draw_side(); return; } } DC_FlushRange(pic, sizeof pic); dmaCopyWords(3, pic, sub, sizeof pic); }      // draw, send, draw, send: a quarter of the work each frame
void map_touch(int x, int y, bool first) {
    if (!first || g.paused || !g.live || x > 191) return; int best = -1, bd = 145; for (int i = 0; i < N_THING; i++) { if (i < 3 && (p.mode == M_DRIVE || p.mode == M_SAIL) && i == g.ride) continue; int dx = inside(mx(thing[i].x)) - x, dy = inside(my(thing[i].z)) - y, d = dx * dx + dy * dy; if (d < bd) { bd = d; best = i; } }
    if (best >= 0 && best == g.mark) { g.mark = -1; g.cardt = 0; return; } g.cardt = 7; if (best >= 0) { g.mark = best; g.mx = thing[best].x; g.mz = thing[best].z; } else { g.mark = N_THING; g.mx = x / .375f; g.mz = (191 - y) / .375f; }
}
void map_init(void) { videoSetModeSub(MODE_5_2D | DISPLAY_BG2_ACTIVE); vramSetBankH(VRAM_H_SUB_BG); vramSetBankI(VRAM_I_SUB_BG_0x06208000); REG_BG2CNT_SUB = BG_BMP8_256x256; REG_BG2PA_SUB = 256; REG_BG2PB_SUB = 0; REG_BG2PC_SUB = 0; REG_BG2PD_SUB = 256; REG_BG2X_SUB = 0; REG_BG2Y_SUB = 0; memset(pic, 1, sizeof pic); }
