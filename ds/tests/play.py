# Plays the ROM and checks it. python3 tests/play.py <part> [picture.png]   parts: laps0 laps1 laps2 drive foot fun map
import sys, math
from emu import *
part = sys.argv[1]; s = DS(); shots = []; bad = []
def ok(name, good, note=''): print(('ok    ' if good else 'FAIL  ') + part + ': ' + name + ('  ' + str(note) if note != '' else '')); good or bad.append(name)
def snap(): shots.append(s.shot())
def dist(a, b, x, z): w = lambda d: (d + 256) % 512 - 256; return math.hypot(w(a - x), w(b - z))
def tracks(when): s.poke(59, 1); s.run(.1); q = s.d(58); ok('track texture matches the tracks ' + when, q >> 16 == 0 and q & 65535 > 100, f'{q >> 16} wrong dots in {q & 65535} tiles')
if part.startswith('laps'):
    r = int(part[4]); s.go('jump', r, 1); slow = [0]; frames, late = s.d(6), s.d(8); lap = [0, 0, 999]
    def each(s):
        lap[1] += 1 / 30
        if s.d(18) != lap[0]:
            if lap[0] > 1: lap[2] = min(lap[2], lap[1])
            lap[0], lap[1] = s.d(18), 0
        if s.d(15) < 50 and s.d(6) > frames + 60: slow[0] += 1
    for i in range(4): s.run(20, each); snap(); tracks(f'after {i * 20 + 20} s')
    q = s.state(); ok('laps the circuit by itself', 25 < lap[2] < 45, f"best lap {lap[2]:.1f} s, on lap {q['lap']}"); ok('but sets no records', q['best'] == 0 and q['air'] == 0); ok('never stuck', slow[0] < 120, slow[0]); ok('no broken numbers', s.d(60) == 0); print(f'      late frames {s.d(8) - late} of {s.d(6) - frames}, most polygons {s.d(9)}')
elif part == 'drive':
    s.tap('start', .5); a = s.state(); ok('starts in the Nubian, standing still', a['mode'] == 'drive' and a['ride'] == 0 and abs(a['v']) < 1); s.hold('a', 3); b = s.state(); ok('A drives off', b['v'] > 12, b['v']); s.hold('a right', 1); snap(); s.hold('b', 2.5); ok('B brakes, then backs up', s.state()['v'] < 0, s.state()['v']); s.hold('', 1); s.tap('y', 2); c = s.state(); ok('Y gets out', c['mode'] == 'foot', c['mode']); snap(); s.tap('y', .6); ok('Y gets back in', s.state()['mode'] == 'drive')
    s.hold('r', 1); s.hold('', .25); h = s.state()['h']; ok('Nubian leaps', h > .6, h); s.hold('', 1.5); s.go('send'); top = [0]
    s.hold('a', 9, lambda s: top.__setitem__(0, max(top[0], s.d(16) / 10)) or (abs(s.d(16) - 60) < 8 and len(shots) < 3 and snap())); ok('the Sendline throws it high', top[0] > 6, f'{top[0]} m up, {s.state()["air"]} m long')
    s.go('courser'); ok('Courser is there to ride', s.state()['ride'] == 2 and s.state()['mode'] == 'drive'); s.hold('a', 2); s.hold('a r', 1); snap(); s.go('nacunda'); s.hold('a', 3); snap(); ok('Nacunda drives', s.state()['ride'] == 1 and s.state()['v'] > 8, s.state()['v']); ok('three machines, three places', len({s.d(30), s.d(32), s.d(34)}) == 3)
elif part == 'foot':
    s.go('tower'); s.hold('up', 1.5); v = s.state()['v']; ok('runs', 6 < v < 13, v); s.hold('up b', 1); w = s.state()['v']; ok('B runs faster', w > v + 2, w); snap(); s.hold('up a', .25); ok('A jumps', s.state()['state'] == 'air'); snap(); s.hold('up', .1); s.hold('up a', .1); ok('A again opens the coat', s.state()['state'] == 'glide'); snap(); s.hold('', 3); ok('comes down', s.state()['state'] == 'ground'); s.tap('y', 8); ok('the ride comes to a whistle', dist(s.d(30) / 10, s.d(31) / 10, s.d(12) / 10, s.d(14) / 10) < 9); snap(); s.tap('y', .4); ok('and he gets in', s.state()['mode'] == 'drive', s.state()['mode'])
    s.go('tower'); s.hold('up b', 3.5); x, z = s.state()['x'] - 462, s.state()['z'] - 322; ok('the Tower is solid', max(abs(x), abs(z)) > 7, (round(x, 1), round(z, 1)))
    s.go('luna'); s.hold('', 2); ok('glides', s.state()['state'] == 'glide', s.state()['h']); snap(); s.go('devil'); s.hold('up', 2.2); t = [0]; s.hold('', 3, lambda s: t.__setitem__(0, max(t[0], s.d(16) / 10))); ok('a dust devil throws him up', t[0] > 7, t[0]); snap()
elif part == 'fun':
    s.go('pallid', None, 0); ok('board found and saved', s.state()['found'] & 1 and s.state()['mode'] == 'board'); s.hold('', 2); snap(); s.hold('a', .5); s.hold('', .3); ok('ollies', s.state()['h'] > .4, s.state()['h']); s.hold('b', .4); snap(); s.hold('', 1)
    s.go('pallid', None, 1); g = [0]; s.run(9, lambda s: g.__setitem__(0, g[0] or s.d(24)) or (s.d(24) and len(shots) < 3 and snap())); ok('grinds the Whale', g[0] == 1 and s.state()['found'] & 4)
    s.go('sphinx', 1, 1); s.run(4); snap(); a = s.state()['score']; s.run(9); ok('parasail collects lamps', s.state()['mode'] == 'sail' and s.state()['score'] > a, s.state()['score'] - a); snap(); s.poke(28, 0); s.tap('left', .2); s.tap('a', .3); ok('A lets go into a glide', s.state()['state'] == 'glide' and s.state()['mode'] == 'foot', s.state()['mode']); snap()
    s.go('nubian'); s.hold('', .5); s.go('devil3'); s.run(1); ok('no broken numbers', s.d(60) == 0)
else:
    s.tap('start', 1); snap(); at = lambda x, z: (int(x * .375), 191 - int(z * .375)); clampi = lambda v: max(12, min(179, v))
    for n, (x, z) in dict(pallid=(256, 256), tower=(462, 322)).items(): u, v = at(x, z); s.touch(u, v); s.run(.3); ok(f'touching the {n} marks it', s.state()['mark'] == THINGS.index(n), s.state()['mark']); snap(); s.touch(u, v); ok('touching again clears it', s.state()['mark'] == -1)
    for i, n in ((1, 'Nacunda'), (2, 'Courser')): u, v = at(s.d(30 + i * 2) / 10, s.d(31 + i * 2) / 10); s.touch(clampi(u), clampi(v)); s.run(.3); ok(f'touching the {n} marks it', s.state()['mark'] == i, s.state()['mark']); snap()
    u, v = at(320, 260); s.touch(u, v); s.run(.2); m = s.state()['mark']; s.tap('select', .2); ok('Select sets off by itself', s.state()['auto'] == 1 and m >= 0, m); s.run(14); ok('and gets there', s.state()['mark'] == -1, s.state()); snap(); s.tap('left', .2); ok('any button takes over', s.state()['auto'] == 0); s.tap('start', .4); snap(); s.tap('start', .4); s.tap('x', .4); snap()
if len(sys.argv) > 2 and shots: sheet(shots, sys.argv[2], 4)
sys.exit(bool(bad))
