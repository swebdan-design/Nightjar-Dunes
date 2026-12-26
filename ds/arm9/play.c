// Play. One continuous flow: drive, get out, run, glide, board, and whistle a ride back. The parasail joins the same chain.
// Ported from the browser concept (game.js, sand.js, foot.js). The car and the pilot come from Nightjar, in metres.
#include "game.h"
#include <string.h>
#include <stdio.h>
Game g; Player p; Car car[3]; Grind grind; Tow tow; uint16_t lamps; const float *const berths = berth;
Thing thing[N_THING] = {
    {I_NUBIAN, "Nubian", "The buggy. R: crouch and leap"}, {I_NACUNDA, "Nacunda", "The truck. R in air: slam"}, {I_COURSER, "Courser", "The bike. R: wheelie. Flips"},
    {I_PALLID, "Pallid", "A sandboard. R on foot: ride"}, {I_SPHINX, "Sphinx", "Parasail. Drive up, press Y"}, {I_WHALE, "Whale", "Bones. Board the spine: grind"}, {I_TOWER, "Tower", "A lost crown. Glide onto it"}, {I_LUNA, "Luna", "Airship. Glide up to her"},
    {I_DEVIL, "Dust devil", "Walk in: it throws you up"}, {I_DEVIL, "Dust devil", "Walk in: it throws you up"}, {I_DEVIL, "Dust devil", "Glide in: ride it higher"},
    {I_JUMP, "The Gulch", "The longest gap. Come in fast"}, {I_JUMP, "Tabletop", "Safe to land short"}, {I_JUMP, "Double", "Up one ramp, down the next"}, {I_JUMP, "Washboard", "Seven rollers. Skim them"}, {I_JUMP, "Step-up", "Land higher than you left"},
    {I_DUNE, "Sendline", "Three huge dunes in a row"}};
static uint32_t K, D; static bool pressed_y;                       // keys held, and newly pressed
#define KEY(k) ((K & (k)) != 0)
#define HIT(k) ((D & (k)) != 0)
static const Kind *kind(void) { return &kinds[g.ride]; }
void tell(const char *s, float t) { snprintf(g.say, sizeof g.say, "%s", s); g.sayt = t; }
static void pts(int n, const char *s) { g.score += n; g.tricks++; tell(s, 2.4f); }
bool wing(void) { return p.mode == M_FOOT && p.state == F_GLIDE; }
static float ease(float v, float d) { return v > d ? v - d : v < -d ? v + d : 0; }
static float smooth(float t) { return t * t * (3 - 2 * t); }
static float near_(int i) { return hyp(wr(thing[i].x - p.x), wr(thing[i].z - p.z)); }
static void find(int i) { if (FOUND(i)) return; g.found |= 1 << (i - T_FIND); g.score += 500; char s[40]; snprintf(s, sizeof s, "Found  %s", thing[i].name); tell(s, 3.2f); save_now(); }
static float awayf(float a) { return absf(an(a)); }

// ---------------------------------------------------------------- leaving the ground and coming back
static void takeoff(void) { p.t = 0; p.fx = p.x; p.fz = p.z; p.flip0 = p.roll0 = 0; p.haveauto = false; p.held = K; p.grab = false; }
static const float FIRM[] = {0, .4f, 1, .55f};
static void sand_landing(float slam) {                               // sand swallows a flat landing; matching the slope keeps the speed
    const Kind *k = kind(); float soft = 1 - (on_ramp(p.x, p.z) > 0 ? 1 : FIRM[cell_at(p.x, p.z)] * .6f), lose = clampf((slam - 4) * .021f * soft * k->press, 0, .42f); p.vx *= 1 - lose; p.vz *= 1 - lose; p.sink = minf(.8f, slam * .035f * soft * k->press); p.sqv = -minf(5, slam * .3f);
    if (slam > 5 && soft > .3f) { for (int i = 0; i < minf(14, slam); i++) { float a = i * 2.4f; spray(p.x + cosx(a), p.y + .1f, p.z + sinx(a), cosx(a) * (2 + slam * .2f) + p.vx * .3f, 2 + slam * .22f, sinx(a) * (2 + slam * .2f) + p.vz * .3f); } for (int a = -1; a < 2; a++) for (int e = -1; e < 2; e++) track(p.x + a * .5f, p.z + e * .5f); }
}
static void landed(float vin) {
    float d = hyp(wr(p.x - p.fx), wr(p.z - p.fz)); if (p.t < .45f) return; float slam = maxf(0, -vin); if (p.mode == M_DRIVE) sand_landing(slam); else { p.sq = -minf(.32f, slam * .025f); for (int i = 0; i < minf(10, slam); i++) puff(p.x + (rndf() - .5f) * 3, p.y + .2f, p.z + (rndf() - .5f) * 3, 1.5f); }
    bool wreck = awayf(p.flip) > .95f || (p.mode == M_DRIVE && awayf(p.roll) > .95f);
    if (p.slam) { p.slam = false; mend(p.x, p.z, 7); for (int i = 0; i < 14; i++) puff(p.x + sinx(i) * 4, p.y + .3f, p.z + cosx(i) * 4, 2); pts(150, "Belly flop: track mended"); }
    else if (wreck) { p.vx *= .25f; p.vz *= .25f; tell("Buried it", 2.4f); }
    else { int f = (int)(absf(p.flip0) / TAU + .5f), r = (int)(absf(p.roll0) / TAU + .5f), n = p.mode == M_BOARD ? (int)(absf(p.roll0) / PI_F + .5f) * 180 : 0; char s[40]; int at = 0; s[0] = 0;
#define WORD(...) at += snprintf(s + at, sizeof s - at, __VA_ARGS__)
        if (f > 1) WORD("%dx ", f); if (f) WORD(p.flip0 > 0 ? "Backflip " : "Frontflip "); if (r && p.mode == M_DRIVE) WORD("Barrel roll "); if (n >= 180) WORD("%d ", n); if (p.grab) WORD("Grab "); if (!at && d > 45) WORD("Big send "); bool words = at > 0; if (at < 34) WORD("%dm", (int)d);
        g.lastair = d; if (d > g.bestair && !g.automatic) g.bestair = d; if (d > 12 || words) pts((int)(d * 4 + f * 300 + r * 250 + n + p.grab * 120), s); }
    p.flip = p.roll = 0;
}
static void normal_at(float h, float *n, float *A, float *B) { float s = sinx(h), c = cosx(h), y = ground(p.x, p.z), a = clampf((y - ground(p.x - s * 1.2f, p.z - c * 1.2f)) / 1.2f, -.9f, .9f), b = clampf((ground(p.x + c * .7f, p.z - s * .7f) - ground(p.x - c * .7f, p.z + s * .7f)) / 1.4f, -.7f, .7f); n[0] = -a * s - b * c; n[1] = 1; n[2] = -a * c + b * s; if (A) { *A = a; *B = b; } }
static void settle(float dt, float k) { float n[3]; normal_at(p.h, n, 0, 0); k = minf(1, dt * k); for (int i = 0; i < 3; i++) p.up[i] = mixf(p.up[i], n[i], k); }
static void gravity(float dt, float g0, float G) {
    float y = ground(p.x, p.z); p.vy -= G * dt; p.y += p.vy * dt; bool was = p.air;
    if (p.y <= y) { float vin = p.vy, n = clampf((y - g0) / dt, -12, 17); if (!was && y - g0 > .9f && flank()) { p.y = ground(p.x, p.z); p.vy = 0; return; } p.y = y; p.vy = n; p.air = false; if (was) landed(vin - n); }
    else { if (p.y > y + .3f) p.air = true; if (p.air && !was) takeoff(); } if (p.air) p.t += dt;
}
static int fresh(uint32_t k) { return (K & k & ~p.held) != 0; }
static void tumble(float dt, float rate, bool yaw) {
    p.held &= K; if (p.haveauto) { float d = p.autof * dt; p.flip += d; p.flip0 += d; if (absf(p.flip0) >= TAU - .02f) { p.flip = 0; p.haveauto = false; } return; }
    int a = fresh(KEY_DOWN) - fresh(KEY_UP), b = fresh(KEY_RIGHT) - fresh(KEY_LEFT); if (a) { p.flip += a * rate * dt; p.flip0 += a * rate * dt; } else p.flip -= clampf(an(p.flip) * 4, -rate * .6f, rate * .6f) * dt;
    if (b && (yaw || KEY(KEY_R))) { p.roll += b * rate * dt; p.roll0 += b * rate * dt; } else { if (b) p.h += b * .7f * dt; if (!yaw) p.roll -= clampf(an(p.roll) * 4, -rate * .6f, rate * .6f) * dt; }
}

// walls: he, his machine or his board is set back outside, and keeps the speed that runs along them
static void walls(float r) { float a, b; if (tower_hit(p.x, p.z, p.y + .5f, r, &a, &b)) { p.x += a; p.z += b; if (a) p.vx = 0; else p.vz = 0; } }
static bool out(int i);
static void bump(float r, bool shove) { for (int i = 0; i < 3; i++) { Car *q = &car[i]; if (!out(i) || absf(q->y - p.y) > 1.6f) continue; float dx = wr(p.x - q->x), dz = wr(p.z - q->z), R = r + (i == COURSER ? .7f : 1.5f), d = hyp(dx, dz); if (d >= R || d < .01f) continue; float k = (R - d) / d; p.x += dx * k; p.z += dz * k; if (shove) { float s = (p.vx * dx + p.vz * dz) / d; if (s < 0) { p.vx -= dx / d * s * 1.2f; p.vz -= dz / d * s * 1.2f; q->x = wrap(q->x + dx / d * s * .06f); q->z = wrap(q->z + dz / d * s * .06f); q->y = ground(q->x, q->z); } } } }

// ---------------------------------------------------------------- driving: Nightjar's car, with sand under it
static void drive(float dt, const Ctl *c) {
    const Kind *k = kind(); const float *wa = &wheel_at[g.ride * 8]; float w = wa[4], ix = c->steer, s = sinx(p.h), o = cosx(p.h), f = p.vx * s + p.vz * o, l = p.vx * o - p.vz * s, f0 = f, g0 = ground(p.x, p.z); bool built = on_ramp(p.x, p.z) > 0; int sides = w > 0 ? 2 : 1;
#define SIDE(i) (sides == 1 ? 0 : (i) ? w : -w)
    int pass = 0; for (int i = 0; i < sides; i++) for (int e = 0; e < 2; e++) { float q = SIDE(i) + e * .25f; int v = cell_at(p.x + o * q, p.z - s * q); if (v > pass) pass = v; }
    float firm = built ? 1 : FIRM[pass], loose = 1 - firm; if (pass != p.s && !p.air && !built) p.sqv += (pass > p.s ? -1 : 1) * minf(.7f, absf(f) * .025f); p.s = built ? 2 : pass;
    p.steer += (ix - p.steer) * minf(1, dt * (absf(ix) > .05f ? 6 : 9)); p.st = p.steer; float cat = 0;
    if (!p.air) {
        float n[3], a, b; normal_at(p.h, n, &a, &b); float top = k->top, steep = hyp(a, b), run = steep > .52f && !built ? loose : 0, heavy = g.ride == NUBIAN ? 1 : g.ride == NACUNDA ? 1.549f : .707f; bool slide = c->r && absf(ix) > .1f;
        // sinking. Slow and heavy goes in; past its planing speed a machine rides up on top. Spinning on the spot digs a hole
        float up = smooth(clampf(absf(f) / k->plane, 0, 1)); p.dig = clampf(p.dig + (c->gas && absf(f) < 5 ? .75f * loose * k->press : absf(f) > 8 ? -2.2f : -1) * dt, 0, 1);
        float want = built ? 0 : k->press * (loose * .62f + .05f) * (1 - .68f * up) + p.dig * .45f * loose + minf(.22f, absf(l) * .028f) * loose; p.sink += (want - p.sink) * minf(1, dt * (want > p.sink ? 3.5f : 5));
        float bite = mixf(.66f, 1, firm) * (1 - .3f * p.dig);          // the engine, through whatever the tyres can find
        if (c->gas && f < top) f += (f < 0 ? 40 : k->pull * bite * (1.12f - f / top)) * dt; else f = ease(f, (2 + absf(f) * .22f) * dt); f = ease(f, p.sink * (7 + absf(f) * .17f) / heavy * dt);
        if (c->brake) f = f > .4f ? maxf(0, f - (k->brake * mixf(.55f, 1, firm) + p.sink * 9) * dt) : maxf(-10, f - 13 * dt); if (slide && absf(f) > 1) f = ease(f, 7 * dt);
        f -= 16 * a / (1 + a * a) * dt; l -= (16 * b / (1 + b * b) + run * 5 * clampf(b, -1, 1)) * dt; if (!c->gas && !c->brake && absf(f) < .7f && absf(a) < .5f) f = 0;      // slopes pull both ways
        float turn = p.steer * clampf(f / 8.7f, -1, 1) * k->turn * (1 - .425f * clampf(absf(f) / 47, 0, 1)) * (slide ? 1.5f : 1) * (1 - .3f * minf(1, p.sink)) * (c->brake && f > 8 ? 1.22f : 1) * dt;
        if (absf(ix) < .05f && !slide && f > 8) { float d; int m = road_near(p.x, p.z, &d); float q = an(road_at(m + 4, 0).h - p.h); if (d < 9 && absf(q) < .34f) turn += q * minf(1, dt * 2.2f); }      // hands off, it runs along the road
        if (pass == 3 && !built) { float u = w + .6f; int e = cell_at(p.x + o * u + s, p.z - s * u + o), q = cell_at(p.x - o * u + s, p.z + s * u + o); l += clampf(e - q, -1, 1) * 2.2f * dt; turn *= 1 - .22f / heavy; }      // a worn rut holds the wheels
        p.h = an(p.h + turn); float vx = s * f + o * l, vz = o * f - s * l; s = sinx(p.h); o = cosx(p.h); f = vx * s + vz * o; l = vx * o - vz * s;
        float hold = (slide ? 1.5f : absf(l) > 6 ? mixf(2.3f, 3.6f, firm) : mixf(3.6f, 8, firm)) * k->grip * (1 - run * .4f), keep = expf(-hold * dt), lost = absf(l) * (1 - keep); l *= keep; if (c->gas) f += lost * .45f; f = ease(f, absf(l) * p.sink * .5f * dt);      // a slide pays part of itself back as speed
        if (g.ride == NUBIAN) { if (c->r && absf(ix) < .1f) { p.hop = minf(1, p.hop + dt * 1.6f); p.sq += (-p.hop * .22f - p.sq) * minf(1, dt * 12); } else if (p.hop > .15f && !c->r) { p.vy = maxf(p.vy, 0) + 4 + p.hop * 5; p.y += .32f; p.sqv = 1.5f; p.hop = p.dig = p.sink = 0; p.air = true; takeoff(); } else if (slide) p.hop = 0; }
        p.wheel = mixf(p.wheel, g.ride == COURSER && c->r && !slide && f > 4 ? .75f : 0, minf(1, dt * 6));
        float spin = c->gas ? (1 - up * .6f) * loose + .12f : 0, throwing = spin * 1.1f + minf(1, absf(l) / 7) * (.35f + loose);      // sand off the back
        if (!built && absf(f) + spin * 9 > 2 && rndf() < throwing * .7f) for (int i = 0; i < sides; i++) { float q = SIDE(i); spray(p.x - s * k->len * .6f + o * q, p.y + .12f, p.z - o * k->len * .6f - s * q, -s * (3 + spin * 7) + p.vx * .35f - o * l * .5f, 2.4f + throwing * 3.2f, -o * (3 + spin * 7) + p.vz * .35f + s * l * .5f); }
        if (!built && f > 9 && rndf() < .2f) for (int i = 0; i < sides; i++) { float q = SIDE(i); puff(p.x - s * (k->len + .2f) + o * q, p.y + .15f, p.z - o * (k->len + .2f) - s * q, 1); }
        if (run > .3f && rndf() < .4f) spray(p.x + (rndf() - .5f) * 5, p.y + .1f, p.z + (rndf() - .5f) * 5, 0, .8f, 0); p.vx = s * f + o * l; p.vz = o * f - s * l; cat = f - f0;
    } else {
        if (c->automatic && !p.haveauto && p.flip0 == 0 && p.t < .1f) { float T = (p.vy + hyp(sqrtf(maxf(0, p.vy * p.vy + 32 * maxf(0, p.y - terrain(p.x + p.vx, p.z + p.vz)))), 0)) / 16; static int seen; if (T > 1.45f && seen++ % 2 == 0) { p.autof = TAU / (T * .74f); p.haveauto = true; } }
        if (g.ride == NACUNDA && HIT(KEY_R)) { p.slam = true; p.vy = minf(p.vy, -16); } tumble(dt, k->flip, false); p.wheel = mixf(p.wheel, 0, dt * 4); p.sink = mixf(p.sink, 0, minf(1, dt * 6)); p.dig = 0;
    }
    float ox = p.x, oz = p.z; p.x += p.vx * dt; p.z += p.vz * dt; walls(k->half + .3f); bump(k->half, true);
    if (!p.air && !built) { float dx = p.x - ox, dz = p.z - oz; int m = (int)(hyp(dx, dz) * 4) + 1; bool wide = absf(l) > 3; for (int i = 1; i <= m; i++) for (int q = 0; q < sides; q++) { float t = i / (float)m, x = ox + dx * t - s * 1.2f, z = oz + dz * t - o * 1.2f, a = sides == 1 ? 0 : q ? w - .2f : -w; for (int e = wide ? -1 : 0; e < (wide ? 3 : sides); e++) track(x + o * (a + e * .25f), z - s * (a + e * .25f)); } }
    gravity(dt, g0, 16); settle(dt, p.air ? .7f : 11);
    p.sqv += (-p.sq * 130 - p.sqv * 11) * dt; p.sq = clampf(p.sq + p.sqv * dt, -.34f, .2f);          // sprung body
    float lean = clampf(p.steer * f * .0055f + l * .016f, -.24f, .24f), nose = clampf(cat / dt * .0042f, -.13f, .11f); p.rv += ((lean - p.lean) * 70 - p.rv * 8) * dt; p.lean += p.rv * dt; p.nose = mixf(p.nose, nose, minf(1, dt * 6));
    p.slip = l; p.spin = fmodf(p.spin + (f + (c->gas ? (1 - minf(1, absf(f) / k->plane)) * loose * 9 : 0)) * dt * 2.1f, TAU * 100); p.v = f;
}

// ---------------------------------------------------------------- the board
static void board(float dt, const Ctl *c) {
    if (grind.on) { grind.i += grind.d * p.v * dt / 2.6f; if (grind.i <= 0 || grind.i >= N_SPINE - 1 || HIT(KEY_A)) { int m = (int)grind.len; char s[40]; grind.on = false; p.cool = g.clock + 1.5f; p.air = true; p.vy = HIT(KEY_A) ? 7 : 2.5f; takeoff(); snprintf(s, sizeof s, "Spine grind  %dm", m); pts(m * 12, s); return; }
        const float *a = &spine[(int)grind.i * 3], *b = a + 3; float t = grind.i - (int)grind.i; p.x = mixf(a[0], b[0], t); p.y = mixf(a[1], b[1], t) + .16f; p.z = mixf(a[2], b[2], t); grind.len += p.v * dt; p.h = atanx((b[0] - a[0]) * grind.d, (b[2] - a[2]) * grind.d); p.up[0] = p.up[2] = 0; p.up[1] = 1; p.vx = sinx(p.h) * p.v; p.vz = cosx(p.h) * p.v; p.roll = mixf(p.roll, 1.1f, dt * 9); if (rndf() < .4f) puff(p.x, p.y, p.z, .5f); return; }
    float s = sinx(p.h), o = cosx(p.h), v = p.vx * s + p.vz * o, g0 = ground(p.x, p.z);
    if (!p.air) { p.st = mixf(p.st, c->steer, minf(1, dt * 6)); p.h = an(p.h + p.st * dt * 1.9f); float sx = (ground(p.x + 1, p.z) - ground(p.x - 1, p.z)) / 2, sz = (ground(p.x, p.z + 1) - ground(p.x, p.z - 1)) / 2, q = 13 / (1 + sx * sx + sz * sz); p.vx -= sx * q * dt; p.vz -= sz * q * dt;
        float lat = p.vx * o - p.vz * s, e = 1 - expf(-(5 - 2 * absf(p.st)) * dt); p.vx -= o * lat * e; p.vz += s * lat * e; bool up = KEY(KEY_UP) && !c->automatic; float push = c->push || (up && v < 5) ? 5 : 0, drag = (up ? .05f : .09f) * v + (c->brake ? 9 : 0) + .35f; p.vx += s * (push - drag) * dt; p.vz += o * (push - drag) * dt;
        if (c->a) p.hop = minf(1, p.hop + dt * 1.8f); else if (p.hop > .05f) { p.vy += 3.2f + p.hop * 5; p.y += .32f; p.air = true; p.hop = 0; takeoff(); p.sq = .12f; } if (absf(p.st) > .3f && v > 5 && rndf() < .6f) puff(p.x - s * .6f - o * p.st * .5f, p.y + .1f, p.z - o * .6f, .9f); }
    else { if (c->automatic) { if (p.vy > 2 || p.roll0 > 0) { p.roll += 6 * dt; p.roll0 += 6 * dt; if (p.y - ground(p.x, p.z) < 1.2f && p.vy < 0) p.roll = 0; } } else tumble(dt, 5.5f, true); if ((KEY(KEY_B) && !c->automatic) || (c->automatic && p.t > .3f)) p.grab = true; }
    float ox = p.x, oz = p.z; p.x += p.vx * dt; p.z += p.vz * dt; walls(.5f); if (!p.air && on_ramp(p.x, p.z) <= 0) { track((ox + p.x) / 2, (oz + p.z) / 2); track(p.x, p.z); }
    gravity(dt, g0, 14); if (!p.air) p.roll = 0; settle(dt, p.air ? .8f : 9); p.sq -= p.sq * minf(1, dt * 7); p.v = maxf(0, v);
    if (g.clock > p.cool && (c->r || c->automatic || p.air) && near_(T_WHALE) < 30) for (int i = 1; i < N_SPINE - 1; i++) { const float *q = &spine[i * 3]; if (p.v > 2 && p.y > q[1] - 2.4f && p.y < q[1] + 1.8f && hyp(wr(q[0] - p.x), wr(q[2] - p.z)) < (c->r || c->automatic ? 3 : 1)) { grind.on = true; grind.i = i + .01f; grind.len = 0; grind.d = (q[3] - q[0]) * s + (q[5] - q[2]) * o > 0 ? 1 : -1; p.v = maxf(p.v, 9); p.flip = 0; p.air = false; find(T_WHALE); break; } }
}

// ---------------------------------------------------------------- on foot, and on the wing. Nightjar's movement; one of its units is two thirds of a metre
#define U .6667f
static float floor_at(float x, float z, float feet) { float y = ground(x, z), dx = absf(wr(x - thing[T_TOWER].x)), dz = absf(wr(z - thing[T_TOWER].z)); if (dx < 8 && dz < 8) for (int i = 0; i < 4; i++) { const float *b = &tower_at[i * 3]; if (b[2] > y && b[2] <= feet + .8f && dx < b[0] + .2f && dz < b[0] + .2f) y = b[2]; } return y; }
static void wings(void) { p.state = F_GLIDE; float v = hyp(p.vx, p.vz); p.gs = maxf(17 * U, v); p.drop = clampf(-p.vy * .6f, 2 * U, 22 * U); if (v > 4 * U) p.h = atanx(p.vx, p.vz); p.fx = p.x; p.fz = p.z; }
static void fold(void) { p.state = F_AIR; p.vx = sinx(p.h) * p.gs; p.vz = cosx(p.h) * p.gs; p.vy = -p.drop; }
void on_foot(int state) { p.mode = M_FOOT; p.state = state; p.cam = p.h; p.ph = p.bank = p.land = p.call = p.stride = p.foott = p.coy = 0; p.flip = p.roll = p.sink = p.hop = p.wheel = 0; p.quit = p.air = grind.on = false; p.fx = p.x; p.fz = p.z; }
bool devil_at(float x, float z, float *lift) { for (int i = 0; i < 3; i++) { float d = hyp(wr(thing[T_DEVIL + i].x - x), wr(thing[T_DEVIL + i].z - z)); if (d < 6.5f) { *lift = 1 - d / 13; return true; } } return false; }
static void start(int mode);
static void foot(float dt, const Ctl *c) {
    float was = p.y; p.foott += dt; p.call = maxf(0, p.call - dt); p.land = maxf(0, p.land - dt); p.ph += dt * (p.state == F_GROUND ? hyp(p.vx, p.vz) / (11 * U) : 1); if (p.ph > 64) p.ph -= 64; float ix = c->steer, iy = c->fwd, blow;
    bool devil = devil_at(p.x, p.z, &blow) && p.y - terrain(p.x, p.z) < 42;
    if (c->jump) { if (p.state == F_GROUND || p.coy > 0) { p.vy = 17 * U; p.y += .1f; p.state = F_AIR; p.coy = 0; } else if (p.state == F_AIR) { wings(); tell("Wings open", 1.4f); } else fold(); }
    if (devil && p.state != F_GLIDE) { p.state = F_AIR; p.y += .1f; p.vy = minf(p.vy + 60 * blow * dt, 17); if (p.y - terrain(p.x, p.z) > 9) { wings(); p.drop = -9; tell("Up on the devil", 2); } }
    float sx = (terrain(p.x + 1.2f, p.z) - terrain(p.x - 1.2f, p.z)) / 2.4f, sz = (terrain(p.x, p.z + 1.2f) - terrain(p.x, p.z - 1.2f)) / 2.4f, steep = hyp(sx, sz); p.lift = 0;
    if (p.state == F_GLIDE) {
        float want = iy > 0 ? 42 : iy < 0 ? 15 : 27, drop = iy > 0 ? 19 : iy < 0 ? 3.2f : 6; p.gs += (want * U - p.gs) * dt * (iy > 0 ? 1.4f : .9f); float lift = iy < 0 ? maxf(0, p.gs / U - 17) * .75f : 0;
        float hi = p.y - terrain(p.x, p.z); p.lift = maxf(0, (terrain(p.x + 4.44f, p.z + 3.24f) - terrain(p.x - 4.44f, p.z - 3.24f)) / 12) * 15 * clampf(1 - hi / 45, 0, 1); if (devil) p.lift += 16 * blow;      // wind climbs the pale side of a dune; a dust devil is stronger
        p.drop += ((drop - lift) * U - p.lift - p.drop) * dt * 2.6f; p.bank += (ix * .8f - p.bank) * minf(1, dt * 5); p.h = an(p.h + p.bank * 1.9f * dt); p.cam += an(p.h - p.cam) * minf(1, dt * 2.6f); p.vx = sinx(p.h) * p.gs; p.vz = cosx(p.h) * p.gs; p.vy = -p.drop;
    } else {
        bool moving = ix != 0 || iy != 0; float soft = p.state == F_GROUND && on_ramp(p.x, p.z) <= 0 ? 1 - FIRM[cell_at(p.x, p.z)] : 0, a = p.cam + (moving ? atanx(ix, iy) : 0), sa = sinx(a), ca = cosx(a), climb = moving ? sx * sa + sz * ca : 0, top = (p.land > 0 ? 7 : c->sprint ? 27 : 17) * U * (1 - .18f * soft) * (1 - clampf(climb, -.2f, .75f) * .7f), k = minf(1, dt * (p.state == F_GROUND ? 11 - 4 * soft : 3));
        if (moving || p.state == F_GROUND) { p.vx += ((moving ? sa * top : 0) - p.vx) * k; p.vz += ((moving ? ca * top : 0) - p.vz) * k; }
        p.slide = p.state == F_GROUND && steep > .5f && p.y < terrain(p.x, p.z) + .3f; if (p.slide) { p.vx -= sx * 34 * dt; p.vz -= sz * 34 * dt; if (rndf() < .3f) spray(p.x, p.y + .1f, p.z, -sx * 2, 1, -sz * 2); }
        if (moving) { p.h = an(p.h + an(a - p.h) * minf(1, dt * 12)); float d = an(p.h - p.cam); if (absf(d) < 2.4f) p.cam += d * minf(1, dt * 1.3f); } p.bank *= 1 - minf(1, dt * 8); if (p.state == F_AIR) { p.vy = maxf(-62 * U, p.vy - 32 * U * dt); p.coy = maxf(0, p.coy - dt); }
    }
    p.x += p.vx * dt; p.z += p.vz * dt; if (p.state != F_GROUND) p.y += p.vy * dt; if (p.state == F_GROUND) bump(.3f, false);
    if (near_(T_TOWER) < 14) for (int i = 0; i < 4; i++) { const float *b = &tower_at[i * 3]; if (b[2] <= was + .8f || b[1] >= p.y + 1.8f) continue; float dx = wr(p.x - thing[T_TOWER].x), dz = wr(p.z - thing[T_TOWER].z), a = b[0] + .45f - absf(dx), d = b[0] + .45f - absf(dz); if (a <= 0 || d <= 0) continue; if (a < d) { p.x += dx < 0 ? -a : a; p.vx = 0; } else { p.z += dz < 0 ? -d : d; p.vz = 0; } if (p.state == F_GLIDE) p.gs = maxf(8, p.gs - dt * 16); }
    float f = floor_at(p.x, p.z, maxf(was, p.y));
    if (p.state == F_GROUND) { if (p.y - f > .9f) { p.state = F_AIR; p.vy = 0; p.coy = .12f; } else p.y = f; }
    else if (p.y <= f) { bool gl = p.state == F_GLIDE; float d = hyp(wr(p.x - p.fx), wr(p.z - p.fz)); p.y = f; p.land = gl || p.vy < -20 * U ? .28f : 0; p.state = F_GROUND; p.vy = 0; if (gl && d > 20) { char s[40]; snprintf(s, sizeof s, "Glide  %dm", (int)d); pts((int)(d * 3), s); } if (p.land > 0) for (int i = 0; i < 6; i++) puff(p.x + cosx(i) * .4f, p.y + .1f, p.z + sinx(i) * .4f, .8f); if (gl && (c->r || c->automatic) && FOUND(T_PALLID)) { start(M_BOARD); return; } }
    else if (p.state == F_AIR && p.vy < -26 * U && p.y - f < 9 && p.y - f > 2) wings();      // the coat catches him if you forget
    float v = p.v = hyp(p.vx, p.vz); p.stride += v * dt; if (p.state == F_GROUND && p.stride > .75f && p.y < terrain(p.x, p.z) + .3f) { p.stride = 0; p.side = p.side == 1 ? -1 : 1; track(p.x + cosx(p.h) * .16f * p.side, p.z - sinx(p.h) * .16f * p.side); if (c->sprint) puff(p.x, p.y + .05f, p.z, .5f); }
    p.pose = p.state == F_GLIDE ? POSE_GLIDE : p.state == F_AIR ? p.vy > -4 * U ? POSE_JUMP : POSE_FALL : p.land > .05f || (p.slide && v > 2) ? POSE_LAND : p.call > 0 ? POSE_CALL : v > 2 * U ? POSE_RUN : POSE_IDLE;
    if (!c->automatic && p.state == F_GROUND && HIT(KEY_R)) { if (FOUND(T_PALLID)) start(M_BOARD); else tell("Find a board: see the map", 2.4f); }
}

// ---------------------------------------------------------------- the machines wait where he left them, and the last one comes when he whistles
static bool out(int i) { return !((p.mode == M_DRIVE || p.mode == M_SAIL) && i == g.ride); }
static void park(void) { Car *q = &car[g.ride]; q->x = p.x; q->z = p.z; q->y = ground(p.x, p.z); q->h = p.h; for (int i = 0; i < 3; i++) q->up[i] = p.up[i]; q->v = 0; q->spin = p.spin; q->come = false; }
static int ride_near(void) { int b = -1; float d = 5.2f; for (int i = 0; i < 3; i++) if (out(i) && absf(car[i].y - p.y) < 3) { float e = hyp(wr(car[i].x - p.x), wr(car[i].z - p.z)); if (e < d) { d = e; b = i; } } return b; }
static void clear(void) { p.vx = p.vy = p.vz = p.v = p.st = p.steer = p.sink = p.dig = p.sq = p.sqv = p.slip = p.lean = p.rv = p.nose = p.hop = p.wheel = p.flip = p.roll = p.flip0 = p.roll0 = 0; p.air = p.quit = p.slam = p.haveauto = false; }
static void get_in(int i) { Car *q = &car[i]; g.ride = i; clear(); p.mode = M_DRIVE; p.x = q->x; p.y = q->y; p.z = q->z; p.h = q->h; for (int k = 0; k < 3; k++) p.up[k] = q->up[k]; p.spin = q->spin; q->come = false; tell(kinds[i].name, 1.4f); }
static void get_out(void) { park(); float w = kind()->half + .9f, s = sinx(p.h), o = cosx(p.h); p.x = wrap(p.x - o * w); p.z = wrap(p.z + s * w); p.y = ground(p.x, p.z); clear(); on_foot(F_GROUND); }
static void whistle(void) { p.call = .9f; car[g.ride].come = true; tell("Whistle", 1); }
static void cars_step(float dt) {
    for (int i = 0; i < 3; i++) { if (!out(i)) continue; Car *q = &car[i]; if (!q->come && q->v < .05f) continue; static const float SPOT[4][2] = {{3, 2.2f}, {-3, 2.2f}, {3.4f, -1}, {-3.4f, -1}}; float tx = p.x, tz = p.z, qx, qz; bool via = false; for (int n = 0; n < 4; n++) { tx = p.x + cosx(p.cam) * SPOT[n][0] + sinx(p.cam) * SPOT[n][1]; tz = p.z - sinx(p.cam) * SPOT[n][0] + cosx(p.cam) * SPOT[n][1]; if (!tower_hit(tx, tz, p.y + .5f, 2, 0, 0)) { if (wr(q->x - p.x) * sinx(p.cam) + wr(q->z - p.z) * cosx(p.cam) < -2.5f && q->wait < 6) { via = true; tx += cosx(p.cam) * SPOT[n][0] * .6f - sinx(p.cam) * 3; tz -= sinx(p.cam) * SPOT[n][0] * .6f + cosx(p.cam) * 3; } break; } }      // the first free place beside him
        float dx = wr(tx - q->x), dz = wr(tz - q->z), d = hyp(dx, dz);
        if (q->come && p.mode == M_FOOT) { if (d > 150) { float a = p.cam + PI_F + .4f; q->x = wrap(p.x + sinx(a) * 90); q->z = wrap(p.z + cosx(a) * 90); } q->h = an(q->h + an(atanx(dx, dz) - q->h) * minf(1, dt * 4)); q->v = mixf(q->v, d > 16 ? 26 : d > 6 ? 9 : 4, minf(1, dt * 3)); q->wait += dt; if (q->wait > 6) { q->x = wrap(tx); q->z = wrap(tz); d = 0; }      // stuck behind something: it turns up all the same
        if (d < 1.2f && !via) { q->wait = 0; q->come = false; q->v = 0; } } else q->v = mixf(q->v, 0, minf(1, dt * 4));
        float s = sinx(q->h), o = cosx(q->h); q->x = wrap(q->x + s * q->v * dt); q->z = wrap(q->z + o * q->v * dt); if (tower_hit(q->x, q->z, q->y + .5f, 1.6f, &qx, &qz)) { q->x = wrap(q->x + qx); q->z = wrap(q->z + qz); if (!q->come) q->v = 0; } q->y = ground(q->x, q->z); q->spin = fmodf(q->spin + q->v * dt * 2, TAU * 100); float a = (ground(q->x + s, q->z + o) - ground(q->x - s, q->z - o)) / 2, b = (ground(q->x + o, q->z - s) - ground(q->x - o, q->z + s)) / 2, n[3] = {-a * s - b * o, 1, -a * o + b * s}; for (int k = 0; k < 3; k++) q->up[k] = mixf(q->up[k], n[k], minf(1, dt * 9));
        if (q->v > 3) { track(q->x - s - o * .9f, q->z - o + s * .9f); track(q->x - s + o * .8f, q->z - o - s * .8f); if (rndf() < .4f) puff(q->x - s * 2.4f, q->y + .2f, q->z - o * 2.4f, 1); } }
}

// ---------------------------------------------------------------- the parasail
static void bail(void) { float h = p.mode == M_DRIVE ? atanx(p.vx, p.vz) : p.h; if (p.mode == M_SAIL) { float x = p.x, z = p.z; Road r = road_at((int)tow.s, 0); p.x = wrap(r.x); p.z = wrap(r.z); p.h = r.h; park(); car[g.ride].v = tow.v; p.x = x; p.z = z; } else { park(); car[g.ride].v = p.v; } p.h = h; p.y += 1; p.vy = maxf(p.vy, 3); on_foot(F_AIR); wings(); tell("Wings open", 2.4f); }
static void start(int mode) {
    p.flip = p.roll = p.hop = p.wheel = 0; grind.on = p.air = false; p.up[0] = p.up[2] = 0; p.up[1] = 1; if (mode == M_BOARD) { p.y = maxf(p.y, ground(p.x, p.z)); p.vy = 0; p.st = 0; p.cool = 0; }
    if (mode == M_SAIL) { int s = road_near(p.x, p.z, 0); tow.s = s + 24; tow.v = 9; tow.o = 0; tow.up = 9; p.y = maxf(p.y, ground(p.x, p.z) + 3); lamps = 0; } p.mode = mode;
}
static int lit(void) { int n = 0; for (int i = 0; i < 12; i++) n += lamps >> i & 1; return n; }
static void sail(float dt, const Ctl *c) {
    tow.s += tow.v * dt; if (tow.s >= N_ROAD) tow.s -= N_ROAD; tow.v = mixf(tow.v, 15, dt); p.st = mixf(p.st, c->steer, minf(1, dt * 3)); tow.o = clampf(tow.o + p.st * dt * 9, -13, 13); tow.o -= tow.o * dt * .25f; tow.up = clampf(tow.up + (c->pitch * 5 - .4f * (tow.up - 13)) * dt, 4, 25);
    Road b = road_at((int)tow.s - 24, tow.o), a = road_at((int)tow.s, 0); float n = minf(1, dt * 3), y = terrain(b.x, b.z); p.x = wrap(p.x + wr(b.x - p.x) * n * 1.4f); p.z = wrap(p.z + wr(b.z - p.z) * n * 1.4f); p.y = mixf(p.y, maxf(y, terrain(a.x, a.z)) + tow.up, n); p.h = an(p.h + an(b.h - p.h) * n); p.v = tow.v; p.vx = sinx(p.h) * p.v; p.vz = cosx(p.h) * p.v; p.vy = 0;
    for (int i = 0; i < 4; i++) { Road q = road_at((int)tow.s - 1, (i & 1 ? .7f : -.9f) + (i >> 1) * .25f); if (on_ramp(q.x, q.z) <= 0) track(q.x, q.z); } if (rndf() < .4f) { Road q = road_at((int)tow.s - 2, 0); puff(q.x, ground(q.x, q.z) + .2f, q.z, 1); }
    for (int i = 0; i < 12; i++) if (!(lamps >> i & 1)) { const float *l = &lamp_at[i * 3]; if (absf(l[1] - p.y) < 3.2f && hyp(wr(l[0] - p.x), wr(l[2] - p.z)) < 3.2f) { lamps |= 1 << i; g.score += 100; char s[20]; snprintf(s, sizeof s, "Lamp %d/12", lit()); tell(s, 2.4f); } } if (HIT(KEY_A)) bail();
}

// ---------------------------------------------------------------- autopilot, for every way of getting about. It makes for the mark on the map, or laps the circuit
static Ctl brain(void) {
    Ctl c = {.automatic = true};
    if (p.mode == M_DRIVE) { float d; int n = road_near(p.x, p.z, &d); Road t; bool there = g.mark >= 0; if (there) { t.x = g.mx; t.z = g.mz; if (hyp(wr(t.x - p.x), wr(t.z - p.z)) < (g.mark == T_TOWER ? 15 : 9)) { if (g.mark < N_THING && g.mark != T_DEVIL) tell(thing[g.mark].name, 2.4f); g.mark = -1; g.automatic = !g.live; there = false; } }
        bool soon = false, close = false; for (int j = 0; j < N_JUMP; j++) { int e = imod(jump_s[j] - n, N_ROAD); if (e < 45 || e > N_ROAD - jump_len[j] + 6) soon = true; if (e < 50 || e > N_ROAD - jump_len[j]) close = true; } if (!there) t = road_at(n + (close ? 9 : 13) + (int)minf(20, d * .5f), 0);
        float e = an(atanx(wr(t.x - p.x), wr(t.z - p.z)) - p.h), bend = there ? absf(e) : maxf(absf(an(road_at(n + 34, 0).h - road_at(n + 8, 0).h)), absf(an(road_at(n + 52, 0).h - road_at(n + 26, 0).h))), want = minf(soon && !there ? 27 : there ? 30 : 60, 44 - 24 * minf(1, bend * 1.1f)); c.steer = clampf(e * 2.6f, -1, 1); c.gas = p.v < want; c.brake = p.v > want + 5; return c; }
    if (p.mode == M_BOARD) { float want = atanx(terrain(p.x - 4, p.z) - terrain(p.x + 4, p.z), terrain(p.x, p.z - 4) - terrain(p.x, p.z + 4)) + sinx(g.clock * 1.5f) * .75f, dx = wr(spine[3] - p.x), dz = wr(spine[5] - p.z); if (near_(T_PALLID) < 32 && hyp(dx, dz) > 2) want = atanx(dx, dz); c.steer = clampf(an(want - p.h) * 2.2f, -1, 1); c.a = p.v > 9 && fmodf(g.clock, 4) < .6f; c.push = p.v < 4; return c; }
    if (p.mode == M_FOOT) { if (p.state == F_GLIDE) { c.steer = clampf(an(atanx(wr(thing[T_PALLID].x - p.x), wr(thing[T_PALLID].z - p.z)) - p.h) * 1.5f, -1, 1); return c; }
        float t = p.foott; bool go = t < 5; int r = ride_near(); if (!go && r < 0 && !car[g.ride].come) whistle(); if (!go && r >= 0 && p.state == F_GROUND) { get_in(r); return c; } c.steer = go ? sinx(t * 1.1f) * .5f : 0; c.fwd = go; c.sprint = t > 3.4f && go; c.jump = go && p.state == F_GROUND && fmodf(t, 2.6f) < .02f; return c; }
    float bd = 60; int k = -1; for (int i = 0; i < 12; i++) if (!(lamps >> i & 1)) { float dx = wr(lamp_at[i * 3] - p.x), dz = wr(lamp_at[i * 3 + 2] - p.z), d = hyp(dx, dz); if (d < bd && dx * sinx(p.h) + dz * cosx(p.h) > 0) { bd = d; k = i; } }
    if (k < 0) { c.steer = sinx(g.clock * .9f) * .8f; c.pitch = sinx(g.clock * .5f) * .4f; return c; } float dx = wr(lamp_at[k * 3] - p.x), dz = wr(lamp_at[k * 3 + 2] - p.z); c.steer = clampf((dx * cosx(p.h) - dz * sinx(p.h)) * .35f, -1, 1); c.pitch = clampf((lamp_at[k * 3 + 1] - p.y) * .4f, -1, 1); return c;
}
static Ctl hands(void) { Ctl c = {.steer = KEY(KEY_RIGHT) - KEY(KEY_LEFT), .pitch = KEY(KEY_DOWN) - KEY(KEY_UP), .fwd = KEY(KEY_UP) - KEY(KEY_DOWN), .gas = KEY(KEY_A) || KEY(KEY_UP), .brake = KEY(KEY_B) || (KEY(KEY_DOWN) && !p.air), .r = KEY(KEY_R), .a = KEY(KEY_A), .jump = HIT(KEY_A), .sprint = KEY(KEY_B)}; return c; }

// ---------------------------------------------------------------- one tick
static void drift(void) {                                            // Luna and the three dust devils are always on the move
    float a = g.clock * .03f + 1; Thing *L = &thing[T_LUNA]; L->x = wrap(256 + 150 * sinx(a)); L->z = wrap(256 + 150 * cosx(a)); static const float D[3][4] = {{118, 150, .021f, 0}, {392, 180, -.017f, 2}, {330, 418, .019f, 4}};
    for (int i = 0; i < 3; i++) { float t = fmodf(g.clock * D[i][2], TAU) + D[i][3]; thing[T_DEVIL + i].x = wrap(D[i][0] + 34 * sinx(t)); thing[T_DEVIL + i].z = wrap(D[i][1] + 26 * sinx(t * 2)); }
}
static void tick(float dt) {
    g.clock += dt; g.sayt = maxf(0, g.sayt - dt); drift();
    if (pressed_y) { if (p.mode == M_DRIVE) { if (p.air && p.y > ground(p.x, p.z) + 1.5f) bail(); else if (near_(T_SPHINX) < 14) { find(T_SPHINX); start(M_SAIL); } else p.quit = true; } else if (p.mode == M_BOARD) on_foot(p.air || grind.on ? F_AIR : F_GROUND); else if (p.mode == M_SAIL) bail(); else { int r = ride_near(); if (r >= 0 && p.state != F_GLIDE) get_in(r); else whistle(); } }
    Ctl c = g.automatic ? brain() : hands(); if (p.quit && p.mode == M_DRIVE) { c.gas = c.r = false; c.brake = p.v > .4f; if (absf(p.v) < 1.2f && !p.air) { get_out(); c.jump = false; } }
    if (g.automatic && p.mode == M_BOARD && p.v < 3 && !p.air && !grind.on && (p.idle += dt) > 2.5f) { p.idle = 0; on_foot(F_GROUND); }
    cars_step(dt); float ox = p.x, oz = p.z; if (p.mode == M_DRIVE) drive(dt, &c); else if (p.mode == M_BOARD) board(dt, &c); else if (p.mode == M_FOOT) foot(dt, &c); else sail(dt, &c); (void)ox; (void)oz;
    if (!(absf(p.x) < 9999) || !(absf(p.z) < 9999) || !(absf(p.y) < 999)) { dbg[60]++; Road r = road_at(0, 0); clear(); p.mode = M_DRIVE; put(r.x, r.z, r.h, 0); }
    p.x = wrap(p.x); p.z = wrap(p.z); float blow; if (p.mode == M_DRIVE && !p.air && devil_at(p.x, p.z, &blow) && p.v > 6) { p.vy = 9; p.y += .4f; p.air = true; takeoff(); tell("Thrown by the devil", 1.6f); }
    if (p.y > 40 + terrain(thing[T_LUNA].x, thing[T_LUNA].z) - 14 && near_(T_LUNA) < 16) find(T_LUNA); if (near_(T_PALLID) < 9 && p.y < ground(p.x, p.z) + 4) find(T_PALLID); if (near_(T_TOWER) < 17) find(T_TOWER); if (near_(T_WHALE) < 6) find(T_WHALE);
    if (p.mode == M_DRIVE) { g.lt += dt; float d; int s = road_near(p.x, p.z, &d); if (d < 40 && imod(s - gate_s[g.next], N_ROAD) < imod(gate_s[(g.next + 1) % 8] - gate_s[g.next], N_ROAD) - 4) { g.next = (g.next + 1) % 8; if (g.next == 1) { if (g.lap > 0 && !g.helped && g.lt > 12 && (g.best <= 0 || g.lt < g.best)) { g.best = g.lt; if (g.live) save_now(); } g.lap++; g.lt = 0; g.helped = false; } } g.helped |= g.automatic; }
    for (int i = 0; i < 3; i++) { thing[i].x = out(i) ? car[i].x : p.x; thing[i].z = out(i) ? car[i].z : p.z; } if (g.mark >= 0 && g.mark < N_THING) { g.mx = thing[g.mark].x; g.mz = thing[g.mark].z; if (g.mark < 3 && !out(g.mark)) g.mark = -1; }
}
const char *hint(void) {
    if (g.automatic) return g.live && g.clock - g.autot < 4 ? "Autopilot. Select: take over" : ""; if (p.mode == M_FOOT) { int r = ride_near(); return p.state == F_GLIDE ? FOUND(T_PALLID) ? "A: fold  Up: dive  R: board" : "A: fold  Up: dive" : p.state == F_AIR ? "A: open wings" : r >= 0 ? "Y: get in" : FOUND(T_PALLID) ? "A: jump  R: board  Y: whistle" : "A: jump  B: run  Y: whistle"; }
    if (p.mode == M_DRIVE) return !p.air && near_(T_SPHINX) < 14 ? "Y: hitch the parasail" : p.dig > .5f ? "Digging in: ease off or back up" : p.air && p.t > .5f && p.y > ground(p.x, p.z) + 3 ? "Y: wings" : ""; if (p.mode == M_SAIL) return "A: let go"; return near_(T_WHALE) < 24 && !grind.on ? "Hold R: grind the spine" : "";
}
void put(float x, float z, float h, float v) { clear(); p.x = wrap(x); p.z = wrap(z); p.h = an(h); p.y = ground(p.x, p.z); p.vx = sinx(h) * v; p.vz = cosx(h) * v; p.v = v; p.up[0] = p.up[2] = 0; p.up[1] = 1; n_dust = n_clod = 0; view_snap(p.h); }
void go_to(int k) {
    grind.on = false; if (k < 3) { get_in(k); view_snap(p.h); return; } p.mode = M_DRIVE;
    if (k == T_JUMP) { Road r = road_at(jump_s[0] - 52, 0); put(r.x, r.z, r.h, 25); int n = road_near(r.x, r.z, 0), b = N_ROAD; for (int i = 0; i < 8; i++) { int e = imod(gate_s[i] - n, N_ROAD); if (e < b) { b = e; g.next = i; } } g.lap = 1; g.lt = 0; tell("The Roller", 2.4f); }
    else if (k == T_SEND) { put(SEND_X, 40, 0, 24); tell("The Sendline", 2.4f); }
    else if (k == T_PALLID) { park(); put(thing[k].x - 2, thing[k].z - 4, WHALE_H, 4); start(M_BOARD); find(T_PALLID); }
    else if (k == T_SPHINX) { Road r = road_at((int)(N_ROAD * .12f) - 5, 0); put(r.x, r.z, r.h, 9); start(M_SAIL); p.y += 7; find(T_SPHINX); }
    else if (k == T_LUNA) { Road r = road_at((int)(N_ROAD * .62f), 0); float h = atanx(256 - r.x, 256 - r.z); put(r.x, r.z, h, 16); park(); p.y += 58; on_foot(F_AIR); wings(); view_snap(p.h); }
    else if (k == T_DEVIL) { park(); put(thing[k].x - 11, thing[k].z, PI_F / 2, 0); on_foot(F_GROUND); }
    else { park(); put(thing[T_TOWER].x - 34, thing[T_TOWER].z - 16, 1.1f, 0); on_foot(F_GROUND); }
}
void play_init(void) {
    for (int i = 0; i < 4; i++) { thing[T_FIND + i].x = place_at[i * 2]; thing[T_FIND + i].z = place_at[i * 2 + 1]; } for (int i = 0; i < N_JUMP; i++) { Road r = road_at(jump_s[i] + jump_len[i] / 4, 0); thing[T_JUMP + i].x = r.x; thing[T_JUMP + i].z = r.z; } thing[T_SEND].x = SEND_X; thing[T_SEND].z = 265;
    for (int i = 0; i < 3; i++) { Car *c = &car[i]; c->x = berth[i * 3]; c->z = berth[i * 3 + 1]; c->h = berth[i * 3 + 2]; c->y = ground(c->x, c->z); c->up[1] = 1; c->v = .06f; } g.mark = -1; g.ride = NUBIAN; g.automatic = true; g.clock = 1; drift(); go_to(T_JUMP);
}
void begin(void) { g.live = true; g.automatic = false; g.mark = -1; g.score = g.tricks = 0; n_dust = n_clod = 0; car[NUBIAN].x = berth[0]; car[NUBIAN].z = berth[1]; car[NUBIAN].h = berth[2]; car[NUBIAN].y = ground(berth[0], berth[1]); g.next = 0; g.lap = 0; g.lt = 0; get_in(NUBIAN); view_snap(p.h); tell("Touch the map for places", 5); }
void step(float dt, uint32_t held, uint32_t down) {
    K = held; D = down; if (!g.live) { K = D = 0; } else if (g.automatic && (down & (KEY_A | KEY_B | KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN | KEY_Y | KEY_SELECT))) { g.automatic = false; D = 0; } else if (down & KEY_SELECT) { g.automatic = true; g.autot = g.clock; }
    if (down & KEY_X) { g.tint = (g.tint + 1) % 5; set_tint(g.tint); } pressed_y = HIT(KEY_Y); int n = (int)(dt * 60 + .5f); if (n < 1) n = 1; if (n > 4) n = 4; for (int i = 0; i < n; i++) { tick(1 / 60.0f); D = 0; pressed_y = false; } tow.s = tow.s < 0 ? tow.s + N_ROAD : tow.s;
}
