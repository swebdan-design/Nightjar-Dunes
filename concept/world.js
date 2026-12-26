// The desert: 512 m square and wrapping. Heights every 4 m, tyre tracks every 25 cm, and built ramps laid on top.
const { sin, cos, min, max, floor, abs, PI, hypot, atan2 } = Math
const clamp = (v, a, b) => v < a ? a : v > b ? b : v, mix = (a, b, t) => a + (b - a) * t, fr = v => v - floor(v), sm = t => t * t * (3 - 2 * t), step01 = (a, b, x) => sm(clamp((x - a) / (b - a), 0, 1))
const W = 512, N = 2048, wr = d => d - W * Math.round(d / W), an = a => atan2(sin(a), cos(a)), wrap = v => (v % W + W) % W
const H = new Float32Array(16384), V = new Float32Array(16384), id = (x, z) => (z & 127) * 128 + (x & 127)
const MOON = { x: 256, z: 256, r: 82, h: 44 }, SEND = { x: 36, lips: [[150, 8], [265, 11.5], [395, 16]] }

function terrain(x, z) { x /= 4; z /= 4; const i = floor(x), j = floor(z), a = x - i, b = z - j, p = H[id(i + 1, j)], q = H[id(i, j + 1)]
  if (a + b < 1) { const o = H[id(i, j)]; return o + a * (p - o) + b * (q - o) } const o = H[id(i + 1, j + 1)]; return o + (1 - a) * (q - o) + (1 - b) * (p - o) }

// ---- wild dunes
const ridge = p => { p = fr(p); return p < .7 ? sm(p / .7) : sm((1 - p) / .3) }
for (let z = 0; z < 128; z++) for (let x = 0; x < 128; x++) { const u = x / 128, v = z / 128, q = 2 * PI, X = x * 4, Z = z * 4
  let h = 13 * (.65 + .35 * sin(q * (v * 2 + u))) * ridge(3 * u + v + .13 * sin(q * 2 * v)) + 4 * ridge(5 * v - 2 * u + .1 * sin(q * 3 * u)) + .5 * sin(q * (7 * u + 4 * v))
  // the Sendline: three natural lips in a row, each bigger than the last
  const k = 1 - step01(15, 38, abs(wr(X - SEND.x))); if (k > 0) { let s = 2.5; for (const [l, t] of SEND.lips) { const d = Z - l; if (d <= 0 && d > -62) s = max(s, 2.5 + t * (1 + d / 62) ** 1.7); else if (d > 0 && d < 34) s = max(s, 2.5 + t * (1 - d / 34) ** 1.4) } h = mix(h, s, k) }
  // Old Moon: one enormous star dune in the middle
  const dx = X - MOON.x, dz = Z - MOON.z, r = hypot(dx, dz), a = atan2(dx, dz), arm = 1 + .16 * cos(3 * a + .4 + r * .02), t = clamp(1 - r / (MOON.r * arm), 0, 1); h = h * (1 - step01(0, .5, t)) + MOON.h * (t * .72 + .28 * sm(t))
  H[id(x, z)] = h }

// ---- the Roller: a graded circuit. P holds a point about every metre
const raw = a => { const r = 128 + 34 * sin(3 * a) + 15 * sin(2 * a + 1); return [256 + r * sin(a), 256 + r * cos(a)] }
const P = []; { let l = raw(0), d = 0; for (let i = 1; i <= 20000; i++) { const p = raw(i / 20000 * 2 * PI); d += hypot(p[0] - l[0], p[1] - l[1]); l = p; if (d >= P.length) P.push(p) } }
const M = P.length, idx = s => (floor(s) % M + M) % M
const at = (s, o = 0) => { const p = P[idx(s)], q = P[idx(s + 3)], b = P[idx(s - 3)], x = q[0] - b[0], z = q[1] - b[1], l = hypot(x, z) || 1; return { x: p[0] + z / l * o, z: p[1] - x / l * o, dx: x / l, dz: z / l, h: atan2(x, z) } }
const nearest = (x, z, from) => { let b = 1e9, k = 0; const n = from == null ? M : 24; for (let i = 0; i < n; i++) { const j = from == null ? i : idx(from - 8 + i), d = (P[j][0] - x) ** 2 + (P[j][1] - z) ** 2; if (d < b) { b = d; k = j } } return [k, Math.sqrt(b)] }
{ const y = P.map(p => terrain(...p)), g = y.map((_, i) => { let s = 0; for (let k = -26; k <= 26; k++) s += y[idx(i + k)]; return s / 53 }), C = H.slice()
  for (let z = 0; z < 128; z++) for (let x = 0; x < 128; x++) { const [k, d] = nearest(x * 4, z * 4); if (d < 26) C[id(x, z)] = mix(g[k], C[id(x, z)], step01(9, 26, d)) } H.set(C) }

// ---- built ramps, on the straightest parts of the circuit
const ramps = [], jumps = []
{ const bend = P.map((_, i) => { let s = 0; for (let k = -20; k <= 55; k += 5) s = max(s, abs(an(at(i + k + 5).h - at(i + k).h))); return s }), used = []
  const far = (a, b) => min(abs(a - b), M - abs(a - b)), pick = () => { let b = 9, k = 0; for (let i = 0; i < M; i += 3) if (bend[i] < b && used.every(u => far(u, i) > 105)) { b = bend[i]; k = i } used.push(k); return k }
  const add = (s, l, w, h0, h1, y = null) => { const c = at(s); ramps.push({ ...c, l: l / 2, w, h0, h1, s, base: y ?? terrain(c.x, c.z) }) }
  const plan = [['The Gulch', s => { add(s, 13, 5, 0, 3.4); add(s + 21, 5, 6, 0, 3.2); add(s + 32, 17, 6, 3.2, 0) }, 42], ['Tabletop', s => { add(s, 11, 5, 0, 2.6); add(s + 13, 15, 5, 2.6, 2.6); add(s + 28, 15, 5, 2.6, 0) }, 38], ['Double', s => { add(s, 9, 5, 0, 2.3); add(s + 13.7, 3.6, 5, 0, 2.2); add(s + 22, 13, 5, 2.2, 0) }, 30], ['The Washboard', s => { for (let i = 0; i < 7; i++) { add(s + i * 7, 3.4, 5, 0, .55); add(s + i * 7 + 3.4, 3.4, 5, .55, 0) } }, 50], ['Step-up', s => { add(s, 10, 5, 0, 2.9); add(s + 17.5, 5, 6, 0, 3.6); add(s + 23, 6, 6, 3.6, 3.6); add(s + 35, 18, 6, 3.6, 0) }, 46]]
  for (const [name, build, len] of plan) { const s = pick(); build(s); jumps.push({ name, s, len }) } }
function onRamp(x, z) { let b = null, h = 0; for (const r of ramps) { const dx = wr(x - r.x), dz = wr(z - r.z); if (dx * dx + dz * dz > 160) continue; const f = dx * r.dx + dz * r.dz, o = dx * r.dz - dz * r.dx; if (abs(f) <= r.l && abs(o) <= r.w) { const y = mix(r.h0, r.h1, (f + r.l) / (2 * r.l)); if (y >= h) { h = y; b = r } } } return b ? h : 0 }
const ground = (x, z) => terrain(x, z) + onRamp(x, z)

// ---- moonlight, with shadows cast by the dunes
const S = [-.74, .4, -.54]
for (let z = 0; z < 128; z++) for (let x = 0; x < 128; x++) { const nx = H[id(x - 1, z)] - H[id(x + 1, z)], nz = H[id(x, z - 1)] - H[id(x, z + 1)], l = hypot(nx, 8, nz), d = (nx * S[0] + 8 * S[1] + nz * S[2]) / l; let sh = 1
  for (let t = 3; t < 90; t += 2) if (terrain(x * 4 + S[0] * t, z * 4 + S[2] * t) > H[id(x, z)] + S[1] * t + .3) { sh = .38; break } V[id(x, z)] = clamp((d - .02) / .72, .05, 1) * sh }

// ---- tyre tracks: 2 bits a cell, plus a coarse copy for distance and one for the map
const G = new Uint8Array(N * N), T = new Uint16Array(N * N), F = new Uint8Array(W * W), MAP = 192, MB = new Uint8Array(MAP * MAP), ML = new Uint8Array(MAP * MAP); let tick = 10
for (let y = 0; y < MAP; y++) for (let x = 0; x < MAP; x++) { const wx = x / MAP * W, wz = (1 - y / MAP) * W; MB[y * MAP + x] = [0, 0, 1, 2, 4][min(4, floor((V[id(Math.round(wx / 4), Math.round(wz / 4))] * .8 + min(1, terrain(wx, wz) / 18) * .2) * 5.2))] }
const mcell = (x, z) => clamp(floor((1 - z / N) * MAP), 0, 191) * MAP + floor(x / N * MAP)
function mark(wx, wz) { const x = floor(wx * 4) & 2047, z = floor(wz * 4) & 2047, i = z * N + x; if (tick - T[i] < 4 && T[i]) { T[i] = tick; return } T[i] = tick; const g = G[i] = min(3, G[i] + 1), c = (z >> 2) * W + (x >> 2); if (g > F[c]) F[c] = g; const m = mcell(x, z); if (g > ML[m]) ML[m] = g }
function smooth(wx, wz, r) { for (let z = floor((wz - r) * 4); z <= (wz + r) * 4; z++) for (let x = floor((wx - r) * 4); x <= (wx + r) * 4; x++) if (hypot(x / 4 - wx, z / 4 - wz) < r) { const a = x & 2047, b = z & 2047; if (G[b * N + a] == 3) G[b * N + a] = 2; const c = (b >> 2) * W + (a >> 2); if (F[c] == 3) F[c] = 2; const m = mcell(a, b); if (ML[m] == 3) ML[m] = 2 } }

// ---- hidden places. Models are faces in world metres, relative to the place
const spine = [], WHALE = { a: PI + .25 }; { const s = sin(WHALE.a), c = cos(WHALE.a); for (let i = 0; i <= 16; i++) { const r = 30 + i * 2.6, x = MOON.x + s * r, z = MOON.z + c * r; spine.push([x, terrain(x, z) + 1.15 + .5 * sin(i / 16 * PI), z]) } }
const mid = spine[8], TOWER = { x: 462, z: 322 }, post = at(M * .12, 13)
const places = [
  { name: 'Pallid', what: 'A sandboard, stuck in the crest of Old Moon', x: MOON.x, z: MOON.z },
  { name: 'Sphinx', what: 'A moth-winged parasail, folded on a winch post', x: wrap(post.x), z: wrap(post.z) },
  { name: 'The Whale', what: 'Bones on the dune. The spine is one long rail', x: mid[0], z: mid[2] },
  { name: 'The Drowned Tower', what: 'A crown from Nightjar’s city, up to its neck in sand', ...TOWER },
  { name: 'Luna', what: 'The airship, a long way from home', x: 0, z: 0, fly: 1 }].map(p => ({ ...p, found: false }))
const models = []; {
  const k = Fleet.kit(), o = [mid[0], 0, mid[2]], q = p => [p[0] - o[0], p[1], p[2] - o[2]], s = sin(WHALE.a), c = cos(WHALE.a), R = [c, -s]
  for (let i = 0; i < 16; i++) k.bar(255, 1, q(spine[i]), q(spine[i + 1]), .2)
  for (let i = 2; i < 15; i += 2) for (const e of [-1, 1]) { const p = q(spine[i]), w = 3.4 * sin((i + 1) / 17 * PI) + .8, g = p[1], J = (a, h) => [p[0] + R[0] * a * e, g + h, p[2] + R[1] * a * e]; k.bar(0, 2 + (i >> 1) % 2, J(.1, 0), J(w * .8, .5), .16); k.bar(0, 2 + (i >> 1) % 2, J(w * .8, .5), J(w, -.9), .15, .1); k.bar(0, 2 + (i >> 1) % 2, J(w, -.9), J(w * .82, -2.6), .1, .05) }
  const e = q(spine[16]), n = q(spine[15]), dx = e[0] - n[0], dz = e[2] - n[2], J = (f, a, y) => [e[0] + dx * f + R[0] * a, e[1] + y, e[2] + dz * f + R[1] * a]; for (const a of [-1, 1]) { k.face(0, 5, J(0, 0, .5), J(.6, a * 1.5, .3), J(1.5, a * 1.2, -.1), J(2.8, 0, -.7)); k.face(0, 6, J(.6, a * 1.5, .3), J(1.5, a * 1.2, -.1), J(1.4, a * 1.1, -1.4), J(.5, a * 1.4, -1.2)); k.face(255, 7, J(.75, a * .7, .42), J(1.15, a * .9, .24), J(1.25, a * .5, .24), J(.95, a * .35, .4)) }
  models.push({ x: o[0], z: o[2], F: k.F, r: 100 }) }
{ const k = Parks.kit(), y = terrain(TOWER.x, TOWER.z) - 2; const solid = []; let w = 7, h = y; for (const [i, t] of [9, 6, 4.5, 3.2].entries()) { k.box(0, 138, 1 + i, -w, w, h, h + t, -w, w); for (let a = -2; a <= 2; a++) for (const e of [-1, 1]) { const u = a * w * .34, m = w * .07; k.face(255, 6, [u - m, h + t * .3, e * (w + .04)], [u + m, h + t * .3, e * (w + .04)], [u + m, h + t * .85, e * (w + .04)], [u - m, h + t * .85, e * (w + .04)]); k.face(255, 6, [e * (w + .04), h + t * .3, u - m], [e * (w + .04), h + t * .3, u + m], [e * (w + .04), h + t * .85, u + m], [e * (w + .04), h + t * .85, u - m]) } solid.push([TOWER.x, TOWER.z, w, h, h + t]); h += t; w *= .68 }
  k.bar(0, 8, [0, h, 0], [0, h + 11, 0], .7, .12); for (let i = 0; i < 6; i++) { const a = i / 6 * 2 * PI; k.face(255, 9, [cos(a) * 1.6, h, sin(a) * 1.6], [cos(a + .5) * 1.6, h, sin(a + .5) * 1.6], [cos(a + .25) * .5, h + 4, sin(a + .25) * .5]) } models.push({ ...TOWER, F: k.F, r: 118, solid }) }
{ const k = Parks.kit(), y = terrain(post.x, post.z); k.bar(0, 1, [0, y, 0], [0, y + 4, 0], .16); k.bar(0, 2, [-.8, y + .6, 0], [.8, y + .6, 0], .5); for (const e of [-1, 1]) { k.face(0, 3, [0, y + 4.2, 0], [e * 2, y + 4.7, 0], [e * 1.5, y + 3.4, 0], [e * .8, y + 3.5, 0], [e * .9, y + 2.8, 0], [0, y + 3, 0]); k.face(255, 4, [e * .9, y + 4.2, -.05], [e * 1.3, y + 4.25, -.05], [e * 1.2, y + 3.8, -.05], [e * .85, y + 3.8, -.05]) } models.push({ x: post.x, z: post.z, F: k.F, r: 100 }) }
// ramps: black sides, a deck striped with pale chevrons, a white lip
for (const r of ramps) { const k = Fleet.kit(), pt = (f, o, y) => { const x = r.x + r.dx * f * r.l + r.dz * o * r.w, z = r.z + r.dz * f * r.l - r.dx * o * r.w; return [x - r.x, y == null ? terrain(x, z) - .4 : terrain(x, z) + y, z - r.z] }, hy = f => mix(r.h0, r.h1, (f + 1) / 2)
  const small = r.l < 2, id = 1 + ramps.indexOf(r) % 7; for (const o of [-1, 1]) k.face(0, id, pt(-1, o), pt(1, o), pt(1, o, r.h1), pt(-1, o, r.h0)); for (const f of [-1, 1]) if (hy(f) > .3) k.face(0, id, pt(f, -1), pt(f, 1), pt(f, 1, hy(f)), pt(f, -1, hy(f)))
  k.face(small ? r.h1 > r.h0 ? 255 : 0 : 0, id, pt(-1, -1, r.h0), pt(-1, 1, r.h0), pt(1, 1, r.h1), pt(1, -1, r.h1))
  if (!small) { const n = Math.round(r.l / 1.6); for (let i = 0; i < n; i++) for (const o of [-1, 1]) { const a = -1 + (i + .1) / n * 2, b = a + .7 / n, p = min(1, a + .9 / n), c = min(1, b + .9 / n); k.face(255, 9, pt(a, o * .92, hy(a) + .03), pt(b, o * .92, hy(b) + .03), pt(c, 0, hy(c) + .03), pt(p, 0, hy(p) + .03)) } }
  models.push({ x: r.x, z: r.z, F: k.F, r: 105 }) }
// pale-topped posts along both edges of the circuit, and the eight gates
const posts = []; for (let s = 0; s < M; s += 15) for (const o of [-8, 8]) { const p = at(s, o); posts.push([p.x, terrain(p.x, p.z), p.z]) }
const gates = [...Array(8)].map((_, i) => { let s = M * i / 8 + 10; for (const j of jumps) { const d = (s - j.s + M) % M; if (d < j.len + 10 || d > M - 26) s = j.s + j.len + 18 } const p = at(s); return { ...p, s: idx(s) } })
