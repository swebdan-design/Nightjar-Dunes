// Driving. Nightjar's car (ds/arm9/drive.c), carried over in metres, with sand under it in place of a street.
// From Nightjar: eased steering, the steering curve, sideways speed the tyres eat, a share of it given back on the gas, sprung body roll, a camera that looks into the slide.
// From the sand: tyres sink, float up with speed, dig in when they spin, throw roost, follow ruts, and slide down steep faces.
const TUNE = { soft: 1, slide: 1, power: 1, air: 1 }
// firmness by passes: fresh, loose, packed, rutted. Packed is best; a worn rut goes soft again
const FIRM = [0, .4, 1, .55]
const cellAt = (x, z) => G[(floor(z * 4) & 2047) * N + (floor(x * 4) & 2047)]
const ease = (v, d) => v - clamp(v, -1, 1) * min(abs(v), d)

function drive(dt, c) { const k = ride, w = k.wheels[1][0], ix = c.steer; let s = sin(p.h), o = cos(p.h), f = p.vx * s + p.vz * o, l = p.vx * o - p.vz * s; const f0 = f, g0 = ground(p.x, p.z), built = onRamp(p.x, p.z) > 0
  let pass = 0; for (const a of w ? [-w, w] : [0]) for (const e of [0, .25]) pass = max(pass, cellAt(p.x + o * (a + e), p.z - s * (a + e)))
  const firm = built ? 1 : FIRM[pass], loose = 1 - firm; if (pass != p.s && !p.air && !built) p.sqv += (pass > p.s ? -1 : 1) * min(.7, abs(f) * .025); p.s = built ? 2 : pass
  p.steer = (p.steer || 0) + (ix - (p.steer || 0)) * min(1, dt * (abs(ix) > .05 ? 6 : 9)); p.st = p.steer
  if (!p.air) { const [, a, b] = normalAt(p.h), top = k.top * TUNE.power, pull = k.pull * TUNE.power, slide = c.r && abs(ix) > .1, steep = hypot(a, b), run = steep > .52 && !built ? loose : 0
    // sinking. Slow and heavy goes in; past its planing speed a machine rides up on top. Spinning on the spot digs a hole
    const up = sm(clamp(abs(f) / k.plane, 0, 1)); p.dig = clamp(p.dig + (c.gas && abs(f) < 5 ? .75 * loose * k.press : abs(f) > 8 ? -2.2 : -1) * dt, 0, 1)
    const want = built ? 0 : TUNE.soft * (k.press * (loose * .62 + .05) * (1 - .68 * up) + p.dig * .45 * loose + min(.22, abs(l) * .028) * loose); p.sink += (want - p.sink) * min(1, dt * (want > p.sink ? 3.5 : 5)); const heavy = Math.sqrt(k.mass)
    // the engine, through whatever the tyres can find
    const bite = mix(.66, 1, firm) * (1 - .3 * p.dig)
    if (c.gas && f < top) f += (f < 0 ? 40 : pull * bite * (1.12 - f / top)) * dt; else f = ease(f, (2 + abs(f) * .22) * dt)
    f = ease(f, p.sink * (7 + abs(f) * .17) / heavy * dt)
    if (c.brake) f = f > .4 ? max(0, f - (k.brake * mix(.55, 1, firm) + p.sink * 9) * dt) : max(-10, f - 13 * dt); if (slide && abs(f) > 1) f = ease(f, 7 * dt)
    // slopes pull both ways; a steep loose face flows downhill and takes you with it
    f -= 16 * a / (1 + a * a) * dt; l -= (16 * b / (1 + b * b) + run * 5 * clamp(b, -1, 1)) * dt; if (!c.gas && !c.brake && abs(f) < .7 && abs(a) < .5) f = 0
    // steering. Soft sand answers late; braking plants the nose and turns it in
    const lock = clamp(f / 8.7, -1, 1) * k.turn * (1 - .425 * clamp(abs(f) / 47, 0, 1)) * (slide ? 1.5 : 1) * (1 - .3 * min(1, p.sink)) * (c.brake && f > 8 ? 1.22 : 1)
    let turn = p.steer * lock * dt
    // hands off, it runs along the road; and a worn rut holds the wheels until you mean it
    if (abs(ix) < .05 && !slide && f > 8) { const [n_, d] = nearest(p.x, p.z), q = an(at(n_ + 4).h - p.h); if (d < 9 && abs(q) < .34) turn += q * min(1, dt * 2.2) }
    if (pass == 3 && !built) { const e = cellAt(p.x + o * (w + .6) + s, p.z - s * (w + .6) + o), q = cellAt(p.x - o * (w + .6) + s, p.z + s * (w + .6) + o); l += clamp(e - q, -1, 1) * 2.2 * dt; turn *= 1 - .22 / heavy }
    p.h += turn; const vx = s * f + o * l, vz = o * f - s * l; s = sin(p.h); o = cos(p.h); f = vx * s + vz * o; l = vx * o - vz * s
    // tyres eat the sideways speed, slower in loose sand, and on the gas part of it comes back as drive
    const hold = (slide ? 1.5 : abs(l) > 6 ? mix(2.3, 3.6, firm) : mix(3.6, 8, firm)) * k.grip * (1 - run * .4) / TUNE.slide, keep = Math.exp(-hold * dt), lost = abs(l) * (1 - keep); l *= keep; if (c.gas) f += lost * .45; f = ease(f, abs(l) * p.sink * .5 * dt)
    // the jump button's cousins
    if (k == Fleet.nubian) { if (c.r && abs(ix) < .1) { p.hop = min(1, p.hop + dt * 1.6); p.sq += (-p.hop * .22 - p.sq) * min(1, dt * 12) } else if (p.hop > .15 && !c.r) { p.vy = max(p.vy, 0) + 4 + p.hop * 5; p.y += .32; p.sqv = 1.5; p.hop = p.dig = p.sink = 0; p.air = 1; takeoff() } else if (slide) p.hop = 0 }
    p.wheel = mix(p.wheel, k == Fleet.courser && c.r && !slide && f > 4 ? .75 : 0, min(1, dt * 6))
    // roost: spin and slide throw sand off the back
    const spin = c.gas ? (1 - up * .6) * loose + .12 : 0, throwing = spin * 1.1 + min(1, abs(l) / 7) * (.35 + loose); if (!built && abs(f) + spin * 9 > 2 && Math.random() < throwing) for (const a of w ? [-w, w] : [0]) spray(p.x - s * k.len * .6 + o * a, p.y + .12, p.z - o * k.len * .6 - s * a, -s * (3 + spin * 7) + p.vx * .35 - o * l * .5, 2.4 + throwing * 3.2, -o * (3 + spin * 7) + p.vz * .35 + s * l * .5)
    if (!built && f > 9 && Math.random() < .3) for (const a of w ? [-w, w] : [0]) puff(p.x - s * (k.len + .2) + o * a, p.y + .15, p.z - o * (k.len + .2) - s * a); if (run > .3 && Math.random() < .5) spray(p.x + (Math.random() - .5) * 5, p.y + .1, p.z + (Math.random() - .5) * 5, 0, .8, 0)
    p.vx = s * f + o * l; p.vz = o * f - s * l }
  else { if (c.auto && !p.auto && !p.flip0) { const T_ = (p.vy + Math.sqrt(max(0, p.vy * p.vy + 32 * max(0, p.y - terrain(wrap(p.x + p.vx), wrap(p.z + p.vz)))))) / 16; if (p.t < .1 && T_ > 1.45 && seen++ % 2 == 0) p.auto = TAU / (T_ * .74) }
    if (k == Fleet.nacunda && hit.r) { p.slam = 1; p.vy = min(p.vy, -16) } tumble(dt, k.flip, false); p.wheel = mix(p.wheel, 0, dt * 4); p.sink = mix(p.sink, 0, min(1, dt * 6)); p.dig = 0 }
  const ox = p.x, oz = p.z; p.x += p.vx * dt; p.z += p.vz * dt
  if (!p.air && !built) { const d = hypot(p.x - ox, p.z - oz), m = max(1, Math.ceil(d / .2)), wide = abs(l) > 3 ? [-.25, 0, .25, .5] : w ? [0, .25] : [0]; for (let i = 1; i <= m; i++) for (const a of w ? [-w, w - .2] : [0]) for (const e of wide) mark(mix(ox, p.x, i / m) - s * 1.2 + o * (a + e), mix(oz, p.z, i / m) - o * 1.2 - s * (a + e)) }
  gravity(dt, g0, 16 * TUNE.air); settle(dt, p.air ? .7 : 11)
  // sprung body: Nightjar's roll, looser and longer in the leg
  p.sqv += (-p.sq * 130 - p.sqv * 11) * dt; p.sq = clamp(p.sq + p.sqv * dt, -.34, .2)
  const lean = clamp(p.steer * f * .0055 + l * .016, -.24, .24), nose = clamp((f - f0) / dt * .0042, -.13, .11); p.rv = (p.rv || 0) + ((lean - (p.lean || 0)) * 70 - (p.rv || 0) * 8) * dt; p.lean = (p.lean || 0) + p.rv * dt; p.nose = mix(p.nose || 0, nose, min(1, dt * 6))
  p.slip = l; p.spin += (f + (c.gas ? (1 - min(1, abs(f) / k.plane)) * loose * 9 : 0)) * dt * 2.1; p.v = f }

// coming down. Sand swallows a flat landing; matching the slope keeps the speed
function sandLanding(slam) { const k = ride, soft = 1 - (onRamp(p.x, p.z) > 0 ? 1 : FIRM[cellAt(p.x, p.z)] * .6), lose = clamp((slam - 4) * .021 * soft * k.press * TUNE.soft, 0, .42); p.vx *= 1 - lose; p.vz *= 1 - lose; p.sink = min(.8, slam * .035 * soft * k.press); p.sqv = -min(5, slam * .3)
  if (slam > 5 && soft > .3) { for (let i = 0; i < min(22, slam * 1.5); i++) { const a = i * 2.4; spray(p.x + cos(a), p.y + .1, p.z + sin(a), cos(a) * (2 + slam * .2) + p.vx * .3, 2 + slam * .22, sin(a) * (2 + slam * .2) + p.vz * .3) } for (const a of [-.5, 0, .5]) for (const e of [-.5, 0, .5]) mark(p.x + a, p.z + e) } }
