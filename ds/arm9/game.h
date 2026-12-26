#pragma once
#include <nds.h>
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include "art.h"
#define PI_F 3.14159265f
#define TAU 6.2831853f
#define WORLD 512                                                 // metres, and it wraps
enum { M_DRIVE, M_FOOT, M_BOARD, M_SAIL };
enum { F_GROUND, F_AIR, F_GLIDE };
enum { NUBIAN, NACUNDA, COURSER };
enum { POSE_IDLE, POSE_RUN, POSE_JUMP = 9, POSE_FALL, POSE_LAND, POSE_CALL, POSE_GLIDE };
// everything the map shows. The first three are the machines, then five finds, three dust devils, five jumps, the Sendline
enum { T_CARS = 0, T_FIND = 3, T_PALLID = 3, T_SPHINX, T_WHALE, T_TOWER, T_LUNA, T_DEVIL, T_JUMP = 11, T_SEND = 16, N_THING };
typedef struct { uint8_t icon; const char *name, *what; float x, z; } Thing;
typedef struct { float x, y, z, h, up[3], v, spin; bool come; float wait; } Car;                                                     // the three machines, wherever they were left
typedef struct {
    int mode, state, pose; float x, y, z, vx, vy, vz, h, v, st, steer, up[3]; bool air;
    float flip, roll, flip0, roll0, autof, spin, sq, sqv, sink, dig, hop, wheel, slip, lean, rv, nose, t, fx, fz, cool, idle; int s; bool grab, slam, quit, haveauto; uint32_t held;
    float cam, ph, bank, coy, land, call, stride, foott, gs, drop, lift; int side; bool slide;
} Player;
typedef struct { bool on; float i, len; int d; } Grind;
typedef struct { float s, v, o, up; } Tow;
typedef struct { float x, y, z, a, s, c, sp, cp; } Cam;
typedef struct { float steer, pitch, fwd; bool automatic, gas, brake, r, a, jump, sprint, push; } Ctl;
typedef struct { bool helped, live, automatic, paused, shown; int ride, tint, score, tricks, next, lap, mark; uint8_t found; float autot, clock, lt, best, bestair, lastair, sayt, mx, mz, cardt; char say[40]; Cam cam; } Game;
extern Game g; extern Player p; extern Car car[3]; extern Grind grind; extern Tow tow; extern Thing thing[N_THING]; extern uint16_t lamps;
extern volatile int32_t dbg[64];
#define FOUND(i) (g.found >> ((i) - T_FIND) & 1)

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float absf(float v) { return v < 0 ? -v : v; }
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline int fl(float v) { int i = (int)v; return v < i ? i - 1 : i; }
static inline float an(float a) { while (a > PI_F) a -= TAU; while (a < -PI_F) a += TAU; return a; }
static inline float wr(float d) { while (d > WORLD / 2) d -= WORLD; while (d < -WORLD / 2) d += WORLD; return d; }
static inline float wrap(float v) { while (v >= WORLD) v -= WORLD; while (v < 0) v += WORLD; return v; }
static inline int imod(int a, int n) { a %= n; return a < 0 ? a + n : a; }
static inline float sinx(float a) { return sinLerp((int)(a * (32768 / TAU))) * (1 / 4096.0f); }
static inline float cosx(float a) { return cosLerp((int)(a * (32768 / TAU))) * (1 / 4096.0f); }
float hyp(float a, float b);                                       // with the hardware square root
float atanx(float y, float x);
uint32_t rnd(void);
static inline float rndf(void) { return (rnd() & 0xFFFF) * (1 / 65536.0f); }

// world.c: the ground, the circuit and the tracks
float terrain(float x, float z);
float on_ramp(float x, float z);
static inline float ground(float x, float z) { return terrain(x, z) + on_ramp(x, z); }
typedef struct { float x, z, dx, dz, h; } Road;
Road road_at(int s, float o);
int road_near(float x, float z, float *d);
bool flank(void);
bool tower_hit(float x, float z, float y, float r, float *dx, float *dz);      // inside the Tower's walls? and the shortest way out
int cell_at(float x, float z);
void track(float x, float z);
void mend(float x, float z, float r);
void world_init(void);
void tiles_plan(float x, float z);                                 // during the frame: work out what the track textures need
void tiles_send(void);                                             // at the start of a refresh: copy it over
bool tile_ready(int cx, int cz);
extern uint8_t map_px[192 * 192];
// play.c
void play_init(void);
void begin(void);
void step(float dt, uint32_t held, uint32_t down);
void tell(const char *s, float t);
void go_to(int k);                                                 // tests and the title: straight to a thing
void put(float x, float z, float h, float v);
void on_foot(int state);
bool wing(void);
const char *hint(void);
bool devil_at(float x, float z, float *lift);
extern const float *const berths;
// render.c
#define N_DUST 40
#define N_CLOD 48
typedef struct { float x, y, z, k, t, q; } Dust;
typedef struct { float x, y, z, vx, vy, vz, t, k; } Clod;
extern Dust dust[N_DUST]; extern Clod clod[N_CLOD]; extern int n_dust, n_clod;
void puff(float x, float y, float z, float k);
void spray(float x, float y, float z, float vx, float vy, float vz);
void render_init(void);
void view(float dt);
void view_snap(float h);
void scene(float dt);
void capture_on(void);
void ink_pass(void);
void top_flip(void);
void set_tint(int i);
void hud(void);
void slower(int by);                                              // the last frame ran long, or nearly: see less far for a while
extern int st_polys;
// map.c
void map_init(void);
void map_draw(void);
void map_touch(int x, int y, bool first);
// save.c
void save_init(void);
void save_now(void);
