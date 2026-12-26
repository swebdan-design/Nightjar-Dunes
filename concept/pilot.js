// The pilot, straight from Nightjar (concept/pilot.js): the same skeleton, poses and coat, drawn the same way.
// Only the drawing is copied here; how he moves is in foot.js, with his speeds and gravity unchanged.
const Pilot = (() => {
  const TAU = Math.PI * 2, H = 2.7, mod = (a, n) => (a % n + n) % n;
  // A small 3D skeleton posed in code and drawn as flat pixels, the way a sprite sheet would be baked: 8 directions a pose.
  // colours: 1 black, 2 dark seam, 3 paper (scarf, goggles, gloves, boots, wing patches), 4 outline
  // Poses for swinging. pit tips the whole body forward about its middle; th, kn: thigh and knee; q, el: arm and elbow; left limb, then right
  const RIG = {
    throw: { pit: .15, lean: .05, th: [-.35, .95], kn: [.7, 1], q: [-1.1, 2.5], el: [.5, .05], out: .06 },
    swing0: { pit: .85, lean: .02, th: [-.45, -.15], kn: [.55, .25], q: [-.7, 3.1], el: [.3, 0], out: .05 },
    swing1: { pit: .5, lean: 0, th: [-.3, .2], kn: [1.1, .7], q: [-.6, 3.1], el: [.4, 0], out: .05 },
    swing2: { pit: .12, lean: .05, th: [1, 1.45], kn: [1.7, 2.1], q: [-.35, 3.1], el: [.8, 0], out: .06 },
    swing3: { pit: -.22, lean: .06, th: [1.35, 1], kn: [1.1, .8], q: [.5, 3.1], el: [.6, 0], out: .08 },
    swing4: { pit: -.58, lean: .04, th: [1.05, .75], kn: [.3, .2], q: [.8, 3.1], el: [.3, 0], out: .1 },
    swing5: { pit: -.95, lean: 0, th: [.75, .35], kn: [.1, .3], q: [1.1, 3.1], el: [.2, 0], out: .12 },
    launch: { pit: .25, lean: -.07, th: [-.3, -.55], kn: [.2, .7], q: [2.3, 2.3], el: [.1, .1], out: .2 },
    flip0: { pit: 1.1, lean: .2, th: [1.95, 1.95], kn: [2.2, 2.2], q: [1.3, 1.3], el: [.9, .9], out: .01 },
    flip1: { pit: 2.7, lean: .2, th: [1.95, 1.95], kn: [2.2, 2.2], q: [1.3, 1.3], el: [.9, .9], out: .01 },
    flip2: { pit: 4.2, lean: .2, th: [1.95, 1.95], kn: [2.2, 2.2], q: [1.3, 1.3], el: [.9, .9], out: .01 },
    flip3: { pit: 5.6, lean: .2, th: [1.7, 1.7], kn: [1.8, 1.8], q: [1.3, 1.3], el: [.7, .7], out: .04 },
    dive: { pit: 1.45, lean: 0, th: [-.1, .2], kn: [.15, .5], q: [-.4, -.4], el: [.1, .1], out: .14 } };
  const cache = new Map();
  function sprite(k, rel, pose, ph = 0, bank = 0, tilt = .2) {
    const dir = mod(Math.round(rel / TAU * 8), 8), f = pose === 'run' ? mod(Math.floor(ph * 8), 8) : pose === 'glide' || pose === 'idle' ? mod(Math.floor(ph * 2), 2) : 0, b = Math.round(bank * 3), key = [k, dir, pose, f, b, tilt].join();
    if (cache.has(key)) return cache.get(key); if (cache.size > 900) cache.clear();
    const S = k * H, R = Math.ceil(S * 1.25) + 2, W = R * 2 + 1, px = new Uint8Array(W * W), zb = new Float32Array(W * W).fill(-99), a = dir / 8 * TAU, ca = Math.cos(a), sa = Math.sin(a), ct = Math.cos(tilt), st = Math.sin(tilt), cb = Math.cos(b / 3), sb = Math.sin(b / 3);
    // local x right, y up, z forward -> screen. Direction 0 is seen from behind
    const G = RIG[pose], cp = G ? Math.cos(G.pit) : 1, sp = G ? Math.sin(G.pit) : 0;
    const P = ([x, y, z]) => { if (G) [y, z] = [.55 + (y - .55) * cp - z * sp, z * cp + (y - .55) * sp]; [x, y] = [x * cb + y * sb, y * cb - x * sb]; const X = x * ca + z * sa, Z = z * ca - x * sa; return [R + X * S, R + S * .5 - (y * ct + Z * st) * S, -(Z * ct - y * st)]; };
    const dot = (x, y, z, c) => { x = Math.round(x); y = Math.round(y); if (x < 1 || y < 1 || x >= W - 1 || y >= W - 1) return; const i = y * W + x; if (z >= zb[i]) { zb[i] = z; px[i] = c; } };
    const limb = (p, q, r, c, lift = 0) => { const A = P(p), B = P(q), n = Math.ceil(Math.hypot(A[0] - B[0], A[1] - B[1])) + 1, rr = r * S; for (let i = 0; i <= n; i++) { const t = i / n, x = A[0] + (B[0] - A[0]) * t, y = A[1] + (B[1] - A[1]) * t, z = A[2] + (B[2] - A[2]) * t + lift; for (let v = -Math.ceil(rr); v <= rr; v++) for (let u = -Math.ceil(rr); u <= rr; u++) if (u * u + v * v <= rr * rr + .3) dot(x + u, y + v, z, c); } };
    const tri = (p, q, r, c, lift = 0) => { const [A, B, C] = [p, q, r].map(P), d = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]); if (Math.abs(d) < .01) return; for (let y = Math.floor(Math.min(A[1], B[1], C[1])); y <= Math.max(A[1], B[1], C[1]); y++) for (let x = Math.floor(Math.min(A[0], B[0], C[0])); x <= Math.max(A[0], B[0], C[0]); x++) { const u = ((x - A[0]) * (C[1] - A[1]) - (y - A[1]) * (C[0] - A[0])) / d, v = ((B[0] - A[0]) * (y - A[1]) - (B[1] - A[1]) * (x - A[0])) / d; if (u >= -.02 && v >= -.02 && u + v <= 1.02) dot(x, y, A[2] + (B[2] - A[2]) * u + (C[2] - A[2]) * v + lift, c); } };
    const head = (c, fwd) => { limb(c, [c[0], c[1] + .03, c[2]], .075, 1); if (dir > 1 && dir < 7) for (const s of [-1, 1]) limb([c[0] + s * .04, c[1] + .02 + fwd[1] * .07, c[2] + fwd[0] * .07], [c[0] + s * .045, c[1] + .02 + fwd[1] * .07, c[2] + fwd[0] * .07], .02, 3, .06); };
    if (pose === 'glide') {
      const fl = f ? .03 : 0; limb([0, 0, .3], [0, 0, -.12], .1, 1); head([0, .05, .43], [1, 0]); for (const s of [-1, 1]) {
        limb([s * .05, 0, -.12], [s * .07, -.01, -.42], .045, 1); limb([s * .07, -.01, -.42], [s * .08, -.01, -.56], .04, 3, .02);
        const edge = [[.05, .02, .33], [.42, .07 + fl, .46], [.86, .08 + fl, .3], [1.14, .01, -.12]], hem = [[.05, 0, -.34], [.3, 0, -.18], [.44, 0, -.36], [.6, 0, -.16], [.74, 0, -.32], [.88, 0, -.12], [1.14, .01, -.12]], m = p => [p[0] * s, p[1], p[2]];
        for (let i = 0; i < 3; i++) { tri(m(edge[i]), m(edge[i + 1]), m(hem[1 + i * 2]), 1); tri(m(edge[i]), m(hem[i * 2]), m(hem[1 + i * 2]), 1); tri(m(edge[i + 1]), m(hem[1 + i * 2]), m(hem[Math.min(6, 2 + i * 2)]), 1); }
        tri(m([.68, .08 + fl, .3]), m([.92, .07 + fl, .17]), m([.78, .05, -.1]), 3, .12);                                                  // the pale patch a real nightjar has
        limb(m([.12, .03, .3]), m([.42, .06 + fl, .4]), .03, 1);
      }
      limb([-.06, .06, .33], [.06, .06, .33], .035, 3, .04); limb([.03, .07, .3], [.05 + fl, .12, .02], .03, 3, .12);
    } else {
      const run = pose === 'run', jump = pose === 'jump', fall = pose === 'fall', land = pose === 'land', call = pose === 'call', dip = land ? -.17 : run ? Math.abs(Math.sin(f / 8 * TAU)) * .035 : f ? -.012 : 0, lean = G ? G.lean : run ? .13 : land ? .16 : jump ? .06 : 0, hip = [0, .47 + dip, 0], neck = [0, .79 + dip * 1.25, lean];
      limb(hip, [0, neck[1] - .04, neck[2]], .088, 1); limb([-.1, neck[1] - .05, neck[2]], [.1, neck[1] - .05, neck[2]], .055, 1); head([0, neck[1] + .115, neck[2] + .03], [1, 0]);
      [-1, 1].forEach((s, i) => {
        const p = f / 8 * TAU + i * Math.PI, th = G ? G.th[i] : run ? Math.sin(p) * .95 : jump ? (i ? 1.1 : -.35) : fall ? (i ? .5 : -.1) : land ? (i ? 1.25 : .2) : s * .06, kn = G ? G.kn[i] : run ? Math.max(0, Math.cos(p)) * 1.5 + .15 : jump ? 1.3 - i * .4 : fall ? .7 : land ? 1.75 : .05;
        const hipS = [s * .06, hip[1], 0], knee = [s * .075, hip[1] - Math.cos(th) * .235, Math.sin(th) * .235], sh = th - kn, foot = [s * .08, knee[1] - Math.cos(sh) * .22, knee[2] + Math.sin(sh) * .22];
        limb(hipS, knee, .052, 1); limb(knee, foot, .042, 1); limb([foot[0], foot[1] + .05, foot[2]], [foot[0], foot[1], foot[2] + .06], .04, 3, .02);
        const up = call && i, q = G ? G.q[i] : up ? 2.9 : run ? -Math.sin(p) * 1 : jump ? .9 : fall ? 1.9 : land ? -.5 : .05, el = G ? G.el[i] : up ? .1 : run ? 1.4 : fall ? .3 : .25, out = G ? (G.q[i] > 3 ? 0 : G.out) : fall ? .16 : .035, sho = [s * .13, neck[1] - .05, neck[2]], elb = [s * (.14 + out), sho[1] - Math.cos(q) * .16, sho[2] + Math.sin(q) * .16], hnd = [elb[0] + s * out * .6, elb[1] - Math.cos(q + el) * .15, elb[2] + Math.sin(q + el) * .15];
        limb(sho, elb, .042, 1); limb(elb, hnd, .036, 1); limb(hnd, hnd, .038, 3, .02);
        // split coat tails, cut like feathers
        const sw = G ? .3 : run ? .3 + Math.sin(p) * .06 : jump ? .12 : fall ? .3 : land ? .12 : .06, dn = run ? .3 : fall ? -.12 : .4; tri([s * .1, hip[1] + .1, -.05], [s * .01, hip[1] + .06, -.07], [s * .12, hip[1] - dn, -.08 - sw], 1, .01); tri([s * .1, hip[1] + .1, -.05], [s * .15, hip[1] - dn * .62, -.05 - sw * .8], [s * .12, hip[1] - dn, -.08 - sw], 1, .01);
      });
      limb([-.05, neck[1] + .015, neck[2]], [.05, neck[1] + .015, neck[2]], .038, 3, .05); const w = G ? [.1, -.3, -.3] : run ? [f & 1 ? .15 : .09, -.1, -.34] : fall ? [.08, .3, -.12] : jump ? [.08, -.26, -.24] : [.08, -.36, -.13]; for (const e of [0, 1]) limb([.03 - e * .05, neck[1], neck[2] - .07], [w[0] + .03 - e * .1, neck[1] + w[1] * (1 - e * .35), neck[2] + w[2] * (1 - e * .2)], .034, 3, .12);
    }
    const out = px.slice(); for (let y = 1; y < W - 1; y++) for (let x = 1; x < W - 1; x++) { const i = y * W + x; if (!px[i] && (px[i - 1] || px[i + 1] || px[i - W] || px[i + W])) out[i] = 4; }
    const r = { px: out, W, R, foot: R + S * .5 }; cache.set(key, r); return r;
  }
  return { sprite, H };
})();
