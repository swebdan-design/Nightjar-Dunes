// The pilot on foot and on the wing: Nightjar's movement (concept/pilot.js), its units turned to metres (2.7 units is 1.8 m), on sand.
// Added for the desert: soft sand slows him, steep faces carry him down, he leaves footprints, and wind up the dune faces lifts the coat.
const U = .6667
let parked = null, whistle = 0
const tower = models[1].solid || []
const floorAt = (x, z, feet) => { let g = ground(x, z); for (const b of tower) if (b[4] > g && b[4] <= feet + .8 && abs(wr(x - b[0])) < b[2] + .2 && abs(wr(z - b[1])) < b[2] + .2) g = b[4]; return g }
const openWings = () => { p.state = 'glide'; p.gs = max(17 * U, hypot(p.vx, p.vz)); p.drop = clamp(-p.vy * .6, 2 * U, 22 * U); if (hypot(p.vx, p.vz) > 4 * U) p.h = atan2(p.vx, p.vz); p.from = [p.x, p.z] }
const foldWings = () => { p.state = 'air'; p.vx = sin(p.h) * p.gs; p.vz = cos(p.h) * p.gs; p.vy = -p.drop }
function onFoot(state) { p.mode = 'foot'; p.state = state; p.cam = p.h; p.ph = p.bank = p.land = p.call = p.stride = p.footT = 0; p.coy = 0; p.flip = p.roll = p.sink = p.hop = p.wheel = 0; p.quit = 0; p.air = 0; grind = null }

function foot(dt, c) { const was = p.y; p.footT += dt; p.call = max(0, p.call - dt); p.land = max(0, p.land - dt); p.ph += dt * (p.state == 'ground' ? hypot(p.vx, p.vz) / (11 * U) : 1); const ix = c.steer, iy = c.fwd, k_ = min(1, dt * 12)
  if (c.jump) { if (p.state == 'ground' || p.coy > 0) { p.vy = 17 * U; p.y += .1; p.state = 'air'; p.coy = 0 } else if (p.state == 'air') { openWings(); tell('WINGS OPEN', 1.4) } else foldWings() }
  const e = 1.2, sx = (terrain(p.x + e, p.z) - terrain(p.x - e, p.z)) / (2 * e), sz = (terrain(p.x, p.z + e) - terrain(p.x, p.z - e)) / (2 * e), steep = hypot(sx, sz); p.lift = 0
  if (p.state == 'glide') { const want = iy > 0 ? 42 : iy < 0 ? 15 : 27, drop = iy > 0 ? 19 : iy < 0 ? 3.2 : 6; p.gs += (want * U - p.gs) * dt * (iy > 0 ? 1.4 : .9); const lift = iy < 0 ? max(0, p.gs / U - 17) * .75 : 0
    // the night wind climbs the moonlit side of a dune and falls away behind it
    const hi = p.y - terrain(p.x, p.z); p.lift = max(0, (terrain(p.x - S[0] * 6, p.z - S[2] * 6) - terrain(p.x + S[0] * 6, p.z + S[2] * 6)) / 12) * 15 * clamp(1 - hi / 45, 0, 1)
    p.drop += ((drop - lift) * U - p.lift - p.drop) * dt * 2.6; p.bank += (ix * .8 - p.bank) * min(1, dt * 5); p.h += p.bank * 1.9 * dt; p.cam += an(p.h - p.cam) * min(1, dt * 2.6); p.vx = sin(p.h) * p.gs; p.vz = cos(p.h) * p.gs; p.vy = -p.drop }
  else { const moving = ix || iy, soft = p.state == 'ground' && !onRamp(p.x, p.z) ? 1 - FIRM[cellAt(p.x, p.z)] : 0, a = p.cam + atan2(ix, iy), climb = moving ? sx * sin(a) + sz * cos(a) : 0, top = (p.land > 0 ? 7 : c.sprint ? 27 : 17) * U * (1 - .18 * soft) * (1 - clamp(climb, -.2, .75) * .7), k = min(1, dt * (p.state == 'ground' ? 11 - 4 * soft : 3))
    if (moving || p.state == 'ground') { p.vx += ((moving ? sin(a) * top : 0) - p.vx) * k; p.vz += ((moving ? cos(a) * top : 0) - p.vz) * k }
    p.slide = p.state == 'ground' && steep > .5 && p.y < terrain(p.x, p.z) + .3; if (p.slide) { p.vx -= sx * 34 * dt; p.vz -= sz * 34 * dt; if (Math.random() < .4) spray(p.x, p.y + .1, p.z, -sx * 2, 1, -sz * 2) }
    if (moving) { p.h += an(a - p.h) * k_; const d = an(p.h - p.cam); if (abs(d) < 2.4) p.cam += d * min(1, dt * 1.3) } p.bank *= 1 - min(1, dt * 8); if (p.state == 'air') { p.vy = max(-62 * U, p.vy - 32 * U * dt); p.coy = max(0, p.coy - dt) } }
  p.x += p.vx * dt; p.z += p.vz * dt; if (p.state != 'ground') p.y += p.vy * dt
  for (const b of tower) { if (b[4] <= was + .8 || b[3] >= p.y + 1.8) continue; const dx = wr(p.x - b[0]), dz = wr(p.z - b[1]), a = b[2] + .45 - abs(dx), d = b[2] + .45 - abs(dz); if (a <= 0 || d <= 0) continue; if (a < d) { p.x += Math.sign(dx || 1) * a; p.vx = 0 } else { p.z += Math.sign(dz || 1) * d; p.vz = 0 } if (p.state == 'glide') p.gs = max(8, p.gs - dt * 16) }
  const f = floorAt(p.x, p.z, max(was, p.y))
  if (p.state == 'ground') { if (p.y - f > .9) { p.state = 'air'; p.vy = 0; p.coy = .12 } else p.y = f } else if (p.y <= f) { const gl = p.state == 'glide', d = p.from ? hypot(wr(p.x - p.from[0]), wr(p.z - p.from[1])) : 0; p.y = f; p.land = gl || p.vy < -20 * U ? .28 : 0; p.state = 'ground'; p.vy = 0; if (gl && d > 20) pts(floor(d * 3), 'GLIDE ' + floor(d) + 'M'); if (p.land) for (let i = 0; i < 8; i++) puff(p.x + cos(i) * .4, p.y + .1, p.z + sin(i) * .4, .8); if (gl && (c.r || c.auto) && places[0].found) { start('board'); return } }
  else if (p.state == 'air' && p.vy < -26 * U && p.y - f < 9 && p.y - f > 2) openWings()                                   // the coat catches him if you forget
  const v = p.v = hypot(p.vx, p.vz); p.stride += v * dt; if (p.state == 'ground' && p.stride > .75 && p.y < terrain(p.x, p.z) + .3) { p.stride = 0; p.side = -(p.side || 1); mark(p.x + cos(p.h) * .16 * p.side, p.z - sin(p.h) * .16 * p.side); if (c.sprint) puff(p.x, p.y + .05, p.z, .5) }
  p.pose = p.state == 'glide' ? 'glide' : p.state == 'air' ? p.vy > -4 * U ? 'jump' : 'fall' : p.land > .05 || p.slide && v > 2 ? 'land' : p.call > 0 ? 'call' : v > 2 * U ? 'run' : 'idle'
  if (c.r && !c.auto && p.state == 'ground' && hit.r) { if (places[0].found) start('board'); else tell('A BOARD IS STUCK UP OLD MOON') } }

// his ride waits where he left it, and comes when he whistles
function rideHome(dt) { if (!parked) return; const q = parked, dx = wr(p.x - q.x), dz = wr(p.z - q.z), d = hypot(dx, dz)
  if (q.come && p.mode == 'foot') { if (d > 150) { const a = p.cam + PI + .4; q.x = wrap(p.x + sin(a) * 90); q.z = wrap(p.z + cos(a) * 90) } q.h += an(atan2(dx, dz) - q.h) * min(1, dt * 4); q.v = mix(q.v, d > 14 ? 26 : d > 5 ? 8 : 0, min(1, dt * 3)); if (d < 5) { q.come = 0; tell(ride.name + '  Y: GET IN') } } else q.v = mix(q.v, 0, min(1, dt * 4))
  const s = sin(q.h), o = cos(q.h); q.x = wrap(q.x + s * q.v * dt); q.z = wrap(q.z + o * q.v * dt); q.y = ground(q.x, q.z); q.spin += q.v * dt * 2; const a = (ground(q.x + s, q.z + o) - ground(q.x - s, q.z - o)) / 2, b = (ground(q.x + o, q.z - s) - ground(q.x - o, q.z + s)) / 2, n = [-a * s - b * o, 1, -a * o + b * s]; for (let i = 0; i < 3; i++) q.up[i] = mix(q.up[i], n[i], min(1, dt * 9))
  if (q.v > 3) { for (const w of [-.9, .8]) mark(q.x - s + o * w, q.z - o - s * w); if (Math.random() < .5) puff(q.x - s * 2.4, q.y + .2, q.z - o * 2.4) } }
const park = () => parked = { x: p.x, y: ground(p.x, p.z), z: p.z, h: p.h, up: [...p.up], v: 0, spin: p.spin, come: 0 }
const rideNear = () => parked && hypot(wr(parked.x - p.x), wr(parked.z - p.z)) < 4.6 && abs(parked.y - p.y) < 3
function getIn() { Object.assign(p, { mode: 'drive', x: parked.x, z: parked.z, y: parked.y, h: parked.h, up: [...parked.up], vx: 0, vy: 0, vz: 0, v: 0, air: 0, sink: 0, dig: 0, steer: 0, slip: 0, spin: parked.spin, quit: 0 }); parked = null; tell(ride.name, 1.4) }
function getOut() { park(); const s = sin(p.h), o = cos(p.h); p.x = wrap(p.x - o * (ride.half + .9)); p.z = wrap(p.z + s * (ride.half + .9)); p.y = ground(p.x, p.z); p.vx = p.vz = p.vy = 0; onFoot('ground') }

// put him in the picture, with depth
function drawHim(x, y, z, yaw, pose, ph, bank, camYaw) { const c = tocam(x, y, z); if (c[2] < 1 || c[2] > 107) return; const g = pose == 'glide', k = max(2, Math.round(FL * U / c[2])), s = Pilot.sprite(k, yaw - camYaw, pose, ph, bank || 0, g ? .55 : .2), iz = 1 / (c[2] - .4), ox = Math.round(128 + FL * c[0] / c[2]) - s.R, oy = Math.round(96 - FL * c[1] / c[2] - s.foot + (g ? -k * .5 : 0)); tris += 2
  for (let b = 0; b < s.W; b++) for (let a = 0; a < s.W; a++) { const v = s.px[b * s.W + a], X_ = ox + a, Y_ = oy + b; if (!v || v == 4 || X_ < 0 || Y_ < 0 || X_ >= X || Y_ >= Y) continue; const i = Y_ * X + X_; if (zb[i] > iz) continue; buf[i] = v == 3 ? 0xffffffff : rgb(0, 0, 0); zb[i] = iz; ib[i] = 120 } }
