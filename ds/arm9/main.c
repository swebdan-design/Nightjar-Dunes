#include "game.h"
volatile int32_t dbg[64] __attribute__((aligned(32)));             // read by the emulator tests
static volatile uint32_t frames; static void vbl(void) { frames++; }
static inline uint32_t ticks(void) { return cpuGetTiming(); }
int main(void) {
    irqSet(IRQ_VBLANK, vbl); irqEnable(IRQ_VBLANK); DC_FlushAll(); render_init(); map_init(); play_init(); g.found = 0; save_init(); cpuStartTiming(0); uint32_t last = frames;
    while (1) {
        while (frames - last < 2) swiWaitForVBlank(); uint32_t d = frames - last; last = frames; tiles_send(); top_flip(); capture_on(); uint32_t a = ticks();
        scanKeys(); uint32_t held = keysHeld(), dn = keysDown(); if (held & KEY_TOUCH) { touchPosition t; touchRead(&t); if (t.px || t.py) map_touch(t.px, t.py, dn & KEY_TOUCH); }
#ifdef PROBE                                                       // emulator tests only: jump to a thing, or press things
        if (dbg[40]) { if (!g.live) begin(); if (dbg[40] > 99) { g.ride = dbg[40] / 100 - 1; dbg[40] %= 100; } go_to(dbg[40] - 1); g.automatic = dbg[41]; dbg[40] = 0; }
#endif
        float dt = (d > 4 ? 4 : d) / 60.0f; if (dn & KEY_START) { if (!g.live) { begin(); dn = 0; } else { g.paused = !g.paused; save_now(); } } if (!g.paused) { step(dt, held & ~KEY_TOUCH, dn); g.cardt = maxf(0, g.cardt - dt); if (!g.live && g.clock > 75) { g.clock = 1; go_to(T_JUMP); } view(dt); }
        uint32_t b = ticks(); scene(g.paused ? 0 : dt); uint32_t e = ticks(); map_draw(); uint32_t i = ticks(); while (frames == last) swiWaitForVBlank();      // the capture needs one full refresh
        uint32_t f = ticks(); ink_pass(); uint32_t j = ticks(); hud(); uint32_t k = ticks();
        dbg[0] = d; dbg[1] = b - a; dbg[2] = e - b; dbg[3] = j - f; dbg[4] = i - e; dbg[5] = st_polys; dbg[6]++; dbg[7] = k - j; if (d > 2) dbg[8]++; if (d > 2) slower(4); else if (e - a > 490000) slower(1); if (st_polys > dbg[9]) dbg[9] = st_polys;
#ifdef PROBE
        dbg[10] = p.mode; dbg[11] = p.state; dbg[12] = (int)(p.x * 10); dbg[13] = (int)(p.y * 10); dbg[14] = (int)(p.z * 10); dbg[15] = (int)(p.v * 10); dbg[16] = (int)((p.y - ground(p.x, p.z)) * 10); dbg[17] = g.found; dbg[18] = g.lap; dbg[19] = (int)(g.best * 10); dbg[20] = (int)(g.bestair * 10); dbg[21] = g.ride; dbg[22] = g.mark; dbg[23] = g.score; dbg[24] = grind.on; dbg[25] = GFX_POLYGON_RAM_USAGE; dbg[26] = GFX_VERTEX_RAM_USAGE; dbg[27] = (int)(p.sink * 100); dbg[28] = g.automatic; dbg[29] = p.pose; for (int q = 0; q < 3; q++) { dbg[30 + q * 2] = (int)(car[q].x * 10); dbg[31 + q * 2] = (int)(car[q].z * 10); } dbg[42] = (int)(p.dig * 100);
#endif
        DC_FlushRange((void *)dbg, sizeof dbg);
    }
}
