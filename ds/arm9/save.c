// Finds, records and ink colour, kept on the cartridge's card. Written to a second file first, so a power cut cannot lose the old one.
#include "game.h"
#include <stdio.h>
#include <fat.h>
typedef struct { uint32_t magic, sum; float best, bestair; int32_t tint; uint32_t found; } Save;
static bool card; static const char *const file_ = "/nightjar-dunes.sav", *const tmp_ = "/nightjar-dunes.tmp";
static uint32_t sum_of(const Save *s) { uint32_t h = 2166136261u; const uint8_t *q = (const uint8_t *)&s->best; for (unsigned i = 0; i < sizeof *s - 8; i++) h = (h ^ q[i]) * 16777619u; return h; }
void save_init(void) { card = fatInitDefault(); if (!card) return; for (int t = 0; t < 2; t++) { Save s; FILE *f = fopen(t ? tmp_ : file_, "rb"); if (!f) continue; bool ok = fread(&s, 1, sizeof s, f) == sizeof s && s.magic == 0x53444A4E && s.sum == sum_of(&s) && s.best >= 0 && s.best < 9999 && s.bestair >= 0 && s.bestair < 9999; fclose(f); if (ok) { g.best = s.best; g.bestair = s.bestair; g.tint = imod(s.tint, 5); g.found = s.found & 31; set_tint(g.tint); return; } } }
void save_now(void) { if (!card || !g.live) return; Save s = {0x53444A4E, 0, g.best, g.bestair, g.tint, g.found}; s.sum = sum_of(&s); FILE *f = fopen(tmp_, "wb"); if (!f) return; bool ok = fwrite(&s, 1, sizeof s, f) == sizeof s; ok = !fclose(f) && ok; if (ok) { remove(file_); rename(tmp_, file_); } }
