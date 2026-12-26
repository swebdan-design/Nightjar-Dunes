// The desert fleet. New machines in Nightjar's language: black hulls, white wing spots, hooded eyes, fins that step down like towers.
// Names keep its rule too: vehicles are birds, boards are bats, flying oddities are moths.
// Metres. +z is the nose, y 0 the sand. A face is [tone 0-255, part id, ...corners]. 255 is paper, 138 is dotted, 0 is ink.
const Fleet = (() => {
  const LIT = 255, DOT = 138, INK = 0, TAU = Math.PI * 2
  const kit = () => {
    const F = [], face = (t, id, ...p) => F.push([t, id, ...p])
    const both = f => { f(1); f(-1) }
    const bar = (t, id, a, b, r, r2 = r) => { const k = Parks.kit(); k.bar(t, id, a, b, r, r2); F.push(...k.F) }
    const skin = (id, rings, tones) => { for (let k = 0; k < rings.length - 1; k++) for (let i = 0; i < rings[k].length - 1; i++) if (tones[i] != null) face(tones[i], id, rings[k][i], rings[k][i + 1], rings[k + 1][i + 1], rings[k + 1][i]) }
    // z, half width at sill, shoulder, top; then their heights
    const hull = (id, rows, tones) => { const R = rows.map(([z, a, b, c, p, q, r]) => [[a, p, z], [b, q, z], [c, r, z], [-c, r, z], [-b, q, z], [-a, p, z]]); skin(id, R, tones); face(INK, id, ...R[0]); face(INK, id, ...R[R.length - 1]) }
    const disc = (t, id, x, y, z, r, axis = 'x', n = 8) => face(t, id, ...Array.from({ length: n }, (_, i) => { const a = (i + .5) / n * TAU, u = Math.cos(a) * r, v = Math.sin(a) * r; return axis === 'x' ? [x, y + v, z + u] : [x + u, y + v, z] }))
    return { F, face, both, bar, skin, hull, disc }
  }

  // ---- NUBIAN: the all-rounder, after the desert nightjar. A narrow bird on long outboard legs, wings held over the back wheels
  const nubian = (() => { const { F, face, both, bar, hull, disc } = kit()
    hull(1, [[2.05, .1, .14, .05, .66, .76, .84], [1.4, .3, .36, .13, .5, .84, 1], [.5, .5, .55, .2, .44, .96, 1.12], [-.6, .55, .57, .26, .44, 1, 1.14], [-1.5, .4, .42, .2, .56, 1, 1.12], [-1.95, .22, .24, .1, .72, .94, 1.02]], [INK, INK, DOT, INK, INK])
    both(s => {
      face(LIT, 2, [s * .04, 1.14, .5], [s * .46, 1.02, .28], [s * .34, 1.55, -.14], [s * .04, 1.6, -.1])                    // split screen
      face(INK, 3, [s * .5, 1, .28], [s * .52, 1, -.95], [s * .36, 1.58, -.45], [s * .35, 1.56, -.14])
      disc(LIT, 4, s * .3, .87, 1.55, .15, 'z'); face(INK, 5, [s * .08, 1.05, 1.62], [s * .5, .92, 1.6], [s * .5, 1.06, 1.1], [s * .1, 1.12, 1.1])   // hooded eyes
      // wings: three feathers a side, a white spot on each wing
      face(INK, s > 0 ? 6 : 7, [s * .5, 1.16, -.45], [s * 1.12, 1.3, -.75], [s * 1.36, 1.22, -1.25], [s * 1.02, 1.2, -1.7], [s * .46, 1.12, -1.55])
      face(INK, s > 0 ? 6 : 7, [s * 1.36, 1.22, -1.25], [s * 1.46, 1.02, -2.05], [s * 1.14, 1.18, -1.6]); face(INK, s > 0 ? 6 : 7, [s * 1.16, 1.2, -1.55], [s * 1.12, 1, -2.25], [s * .82, 1.16, -1.62]); face(INK, s > 0 ? 6 : 7, [s * .84, 1.16, -1.6], [s * .76, .98, -2.3], [s * .48, 1.12, -1.55])
      face(LIT, 8, [s * .78, 1.25, -1.0], [s * 1.14, 1.29, -1.02], [s * 1.1, 1.24, -1.34], [s * .8, 1.2, -1.34])
      face(INK, s > 0 ? 9 : 10, [s * .7, 1.0, 1.75], [s * 1.12, .96, 1.62], [s * 1.16, 1.02, 1.1], [s * .74, 1.1, .85]); face(LIT, 11, [s * .84, 1.05, 1.42], [s * 1.04, 1.03, 1.4], [s * 1.04, 1.06, 1.2], [s * .84, 1.09, 1.18])
      bar(LIT, 12, [s * .3, .62, 1.3], [s * .8, .46, 1.35], .05); bar(LIT, 12, [s * .42, .66, -.4], [s * .8, .55, -1.2], .06); bar(LIT, 12, [s * .4, 1, -1.2], [s * .8, .6, -1.25], .045)   // long legs
      for (let i = 0; i < 3; i++) face(LIT, 13, [s * (.3 - .02 * i), .74 + i * .1, -1.98], [s * (.62 - i * .1), .74 + i * .1, -1.98], [s * (.62 - i * .1), .8 + i * .1, -1.98], [s * (.3 - .02 * i), .8 + i * .1, -1.98])
      // fin, stepped like a tower lying down
      for (const [a, b, h] of [[-.35, -.95, 1.95], [-.95, -1.5, 1.68], [-1.5, -2.1, 1.42]]) face(INK, 14, [s * .05, 1.05, a], [s * .05, h, a - .12], [s * .05, h, b], [s * .05, 1, b])
    })
    for (const [a, b, h] of [[-.45, -.95, 1.96], [-1, -1.5, 1.69], [-1.5, -2.1, 1.43]]) face(LIT, 15, [-.07, h, a], [.07, h, a], [.07, h, b], [-.07, h, b])
    return { name: 'Nubian', F, wheels: [[.95, 1.35, .42, .15, 1], [.98, -1.25, .56, .22, 0]], top: 40, pull: 23, brake: 27, turn: 2.05, mass: 1, press: .8, plane: 11, grip: 1, flip: 3.4, half: 1.05, len: 2 } })()

  // ---- NACUNDA: the big one, after the largest nighthawk, which shows a white belly in flight. So does this
  const nacunda = (() => { const { F, face, both, bar, hull, disc } = kit()
    hull(1, [[2.75, .62, .7, .3, .72, 1.05, 1.2], [2.2, .8, .86, .4, .66, 1.2, 1.38], [.9, .86, .9, .45, .66, 1.3, 1.5], [-1.2, .86, .9, .5, .66, 1.3, 1.36], [-2.6, .74, .78, .5, .86, 1.24, 1.3]], [INK, INK, DOT, INK, INK])
    const belly = [[2.95, .5, .82], [2.1, .84, .46], [-1.4, .84, .46], [-2.7, .66, .8]]; for (let i = 0; i < 3; i++) { const [a, w, y] = belly[i], [b, v, q] = belly[i + 1]; face(LIT, 2, [-w, y, a], [w, y, a], [v, q, b], [-v, q, b]) }
    both(s => { for (let i = 0; i < 3; i++) { const [a, w, y] = belly[i], [b, v, q] = belly[i + 1]; face(LIT, 2, [s * w, y, a], [s * v, q, b], [s * (v + .04), q + .22, b], [s * (w + .04), y + .22, a]) }
      // cab
      face(LIT, 3, [s * .05, 1.5, .92], [s * .74, 1.42, .74], [s * .58, 1.98, .26], [s * .05, 2.02, .32]); face(INK, 4, [s * .86, 1.32, .78], [s * .88, 1.32, -.75], [s * .62, 2.02, -.6], [s * .6, 2, .24]); face(LIT, 5, [s * .85, 1.46, .42], [s * .67, 1.9, .16], [s * .67, 1.92, -.36], [s * .86, 1.46, -.5])
      face(INK, s > 0 ? 6 : 7, [s * .6, 1.36, 2.6], [s * 1.28, 1.24, 2.4], [s * 1.38, 1.36, 1.7], [s * 1.28, 1.26, 1], [s * .7, 1.42, .95])
      face(INK, s > 0 ? 6 : 7, [s * 1.28, 1.24, 2.4], [s * 1.38, 1.36, 1.7], [s * 1.4, 1.12, 1.62], [s * 1.3, .98, 2.42])
      disc(LIT, 8, s * .72, 1.08, 2.74, .19, 'z'); face(INK, 9, [s * .42, 1.26, 2.86], [s * 1.06, 1.12, 2.8], [s * 1.02, 1.34, 2.3], [s * .44, 1.36, 2.3])
      // folded wings along the bed: three white spots, scalloped behind
      const id = s > 0 ? 10 : 11; face(INK, id, [s * .8, 1.36, -.55], [s * 1.36, 1.4, -.85], [s * 1.44, 1.5, -1.6], [s * 1.32, 1.4, -2.3], [s * .78, 1.34, -2.5]); face(INK, id, [s * 1.36, 1.4, -.85], [s * 1.44, 1.5, -1.6], [s * 1.5, 1.18, -1.6], [s * 1.42, 1.08, -.8]); face(INK, id, [s * 1.44, 1.5, -1.6], [s * 1.32, 1.4, -2.3], [s * 1.36, 1.1, -2.4], [s * 1.5, 1.18, -1.6])
      for (const [z, r] of [[-1.05, .17], [-1.55, .14], [-2, .11]]) face(LIT, 12, [s * .98, 1.47, z + r], [s * 1.26, 1.48, z + r * .8], [s * 1.26, 1.48, z - r], [s * .98, 1.46, z - r])
      for (const [x, z] of [[1.22, -3], [.94, -2.92]]) face(INK, id, [s * (x + .16), 1.36, -2.25], [s * x, 1.16, z], [s * (x - .16), 1.36, -2.3])
      for (let i = 0; i < 3; i++) face(LIT, 13, [s * (.46 + i * .04), .98 + i * .11, -2.66], [s * (.74 - i * .02), .98 + i * .11, -2.66], [s * (.74 - i * .02), 1.05 + i * .11, -2.66], [s * (.46 + i * .04), 1.05 + i * .11, -2.66])
      bar(LIT, 14, [s * .62, .7, 1.6], [s * .98, .62, 1.7], .07); bar(LIT, 14, [s * .62, .75, -.9], [s * .98, .64, -1.5], .08)
      bar(INK, 15, [s * .64, 2.0, -.6], [s * .66, 1.36, -1.5], .07)
      face(INK, 18, [s * .05, 1.95, -.55], [s * .05, 2.42, -.85], [s * .05, 2.36, -1.3], [s * .05, 1.4, -1.6]) })
    for (const [x, z] of [[0, -1.72], [0, -2.18]]) { disc(INK, 16, x, 1.72, z, .52, 'z', 10); disc(LIT, 17, x, 1.72, z - .03, .24, 'z'); disc(INK, 19, x, 1.72, z - .05, .1, 'z', 6) }          // two spares, stood up like a clock
    for (let i = -2; i <= 2; i++) disc(LIT, 20, i * .26, 2.14 - Math.abs(i) * .03, .24, .1, 'z', 6)
    for (let i = -3; i <= 3; i++) face(LIT, 21, [i * .11 - .03, .92, 2.95], [i * .11 + .03, .92, 2.95], [i * .1 + .02, 1.16 - Math.abs(i) * .02, 2.84], [i * .1 - .02, 1.16 - Math.abs(i) * .02, 2.84])
    return { name: 'Nacunda', F, wheels: [[1.12, 1.7, .62, .24, 1], [1.14, -1.55, .64, .26, 0]], top: 36, pull: 19, brake: 24, turn: 1.6, mass: 2.4, press: 1.25, plane: 15, grip: 1.1, flip: 2.3, half: 1.2, len: 2.7 } })()

  // ---- COURSER: the desert runner. A sand bike: long pale legs, a white stripe over the eye, a split tail
  const courser = (() => { const q = .667, { F, face, both, bar, disc } = kit()
    both(s => { bar(LIT, 2, [s * .24, .62, 1.62], [s * .16, 1.95, .8], .06); bar(LIT, 2, [s * .24, .66, -1.45], [s * .14, .95, -.05], .07)
      face(INK, 1, [s * .06, 1.95, 1.05], [s * .06, 1.42, 2.15], [s * .2, 1.42, 1.25], [s * .24, 1.75, .75])                                         // beak
      face(LIT, 3, [s * .13, 1.86, 1.12], [s * .09, 1.62, 1.72], [s * .13, 1.55, 1.55], [s * .22, 1.72, .92])                                        // eye stripe
      face(INK, 1, [s * .24, 1.8, .8], [s * .28, 1.25, .55], [s * .22, 1.1, -.25], [s * .18, 1.66, -.4]); face(LIT, 4, [s * .28, 1.58, .5], [s * .3, 1.4, .42], [s * .25, 1.36, -.1], [s * .24, 1.52, -.1])
      face(INK, 5, [s * .04, 1.72, -.3], [s * .3, 1.76, -1.15], [s * .5, 1.98, -2.45], [s * .1, 1.76, -1.5]); face(LIT, 6, [s * .24, 1.79, -1.25], [s * .34, 1.81, -1.4], [s * .4, 1.9, -1.85], [s * .26, 1.83, -1.55])   // split tail
      bar(INK, 7, [s * .08, 1.98, .82], [s * .5, 2.02, .74], .04) })
    face(INK, 1, [-.06, 1.95, 1.05], [.06, 1.95, 1.05], [.06, 1.42, 2.15], [-.06, 1.42, 2.15]); bar(90, 8, [0, .7, .1], [0, 1.2, .12], .26); bar(INK, 9, [0, 1.74, .6], [0, 1.68, -1.05], .17, .1); face(LIT, 10, [-.13, 1.66, -1.3], [.13, 1.66, -1.3], [.1, 1.56, -1.34], [-.1, 1.56, -1.34])
    for (const f of F) for (let i = 2; i < f.length; i++) f[i] = f[i].map(v => v * q)
    return { name: 'Courser', F, bike: 1, wheels: [[0, 1.08, .42, .09, 1], [0, -.97, .46, .15, 0]], top: 46, pull: 26, brake: 24, turn: 2.35, mass: .5, press: .55, plane: 8, grip: .8, flip: 4.8, half: .3, len: 1.5 } })()

  // spun fresh each frame: an eight-sided tyre with a pale hub, and white paddles on the back pair
  function wheel(out, x, y, z, r, w, turn, spin, paddles, id) { const c = Math.cos(turn), s = Math.sin(turn), P = (o, a, k) => { const u = Math.cos(a) * k, v = Math.sin(a) * k; return [x + o * c + u * s, y + v, z - o * s + u * c] }
    for (let i = 0; i < 8; i++) { const a = i / 8 * TAU - spin, b = a + TAU / 8; out.push([INK, id, P(-w, a, r), P(w, a, r), P(w, b, r), P(-w, b, r)]); if (paddles && i % 2) out.push([LIT, id, P(-w * .85, a - .1, r + .03), P(w * .85, a - .1, r + .03), P(w * .85, a + .08, r + .03), P(-w * .85, a + .08, r + .03)]) }
    for (const o of w && x ? [x > 0 ? w : -w] : [w, -w]) { const ring = (k, e) => Array.from({ length: 8 }, (_, i) => P(o * e, i / 8 * TAU - spin, k)); out.push([INK, id, ...ring(r, 1)], [LIT, id + 1, ...ring(r * .5, 1.05)], [INK, id, ...ring(r * .2, 1.1)]) } }

  // ---- PALLID: the sandboard, after the desert bat with the enormous ears
  const pallid = (() => { const { F, face } = kit()
    face(INK, 1, [-.25, .06, -.95], [.25, .06, -.95], [.25, .06, .75], [-.25, .06, .75]); face(INK, 1, [-.18, .22, -1.25], [.18, .22, -1.25], [.25, .06, -.95], [-.25, .06, -.95])
    for (const s of [-1, 1]) { face(INK, 1, [0, .08, .74], [s * .25, .06, .75], [s * .3, .24, 1.12], [s * .2, .36, 1.42]); face(LIT, 2, [s * .07, .12, .82], [s * .2, .12, .84], [s * .22, .29, 1.22]) }
    for (const z of [-.7, 0, .55]) face(LIT, 2, [-.18, .075, z - .07], [.18, .075, z - .07], [.18, .075, z + .07], [-.18, .075, z + .07])
    return { name: 'Pallid', F } })()

  // ---- SPHINX: the parasail, after the sphinx moth. Swept forewings, smaller hindwings, two pale eyes. The rider hangs at the origin
  const sphinx = (() => { const { F, face, bar } = kit(), up = 7.2, pt = (u, z, d = 0) => [Math.sin(u * 1.02) * 5.2, up + Math.cos(u * 1.02) * 2.3 - 2.3 + d, z]
    const U = [0, .28, .56, .84, 1.1], lead = [1.1, 1.25, 1.1, .6, -.35], trail = [-1.1, -.75, -.35, -.55, -.75]
    for (const s of [-1, 1]) { for (let i = 0; i < 4; i++) { const a = s * U[i], b = s * U[i + 1]; face(i % 2 ? DOT : INK, 1 + i, pt(a, lead[i]), pt(b, lead[i + 1]), pt(b, trail[i + 1], -.1), pt((a + b) / 2, (trail[i] + trail[i + 1]) / 2 + .3, .05), pt(a, trail[i], -.1)); face(LIT, 6, pt(a, lead[i], -.02), pt(b, lead[i + 1], -.02), pt(b, lead[i + 1] - .12, -.2), pt(a, lead[i] - .12, -.2)) }
      face(INK, 8, pt(s * .06, -1), pt(s * .5, -.35), pt(s * .62, -1.35, -.25), pt(s * .3, -1.95, -.25))
      const e = Array.from({ length: 8 }, (_, i) => { const a = i / 8 * TAU; return pt(s * (.62 + Math.cos(a) * .13), .4 + Math.sin(a) * .5, -.06) }); face(LIT, 9, ...e); face(INK, 10, ...Array.from({ length: 6 }, (_, i) => { const a = i / 6 * TAU; return pt(s * (.62 + Math.cos(a) * .055), .4 + Math.sin(a) * .22, -.1) }))
      for (const u of [.2, .62, 1.06]) bar(INK, 0, [s * .28, 1.65, 0], pt(s * u, 0, -.1), .018) }
    return { name: 'Sphinx', F } })()

  // him, sitting, standing sideways or hanging. Nightjar's own rider; T places a point
  Parks.POSE.hang = { hip: [0, .42, 0], neck: [.04, .72, 0], head: [.07, .85, 0], knee: [[.14, .3, -.06], [.12, .28, .06]], foot: [[.02, .08, -.06], [-.02, .08, .06]], elb: [[.03, .8, -.16], [.03, .8, .16]], hand: [[.03, 1, -.12], [.03, 1, .12]] }
  function him(pose, wind, id = 30) { const k = Parks.kit(); k.him = id; Parks.him(k, pose, p => p.map(v => v * .667), wind); return k.F }
  return { nubian, nacunda, courser, pallid, sphinx, wheel, him, list: [nubian, nacunda, courser], kit }
})()
