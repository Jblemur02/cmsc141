"""Flint: a dun caravan horse, short in the leg and broad in the back, with everything he owns tied to him. Sable's own sculpture, pressed lower and wider."""
import math
import numpy as np
import horse
from beast import Head, eye, frame, tufts
from sculpt import Clay

NAME, SET, COAT, TRIANGLES, LEVELS = "Flint", "Dun", "duncoat", 29000, (1.0, .27, .08)
BOX = ((-104, 0, 2), (136, 36, 208)); HEAD = Head((90, 0, 181), (.729, 0, -.685)); NOSE = 50; JAW = (13, 32, (3.4, 7.2)); DOCK = .30; TOE = (7, 0, -6); MIDDLE = (0, 0, 1.10)
VIEW, CLOSE = (.10, 1.02, 7.8), 4.3
HAIR = dict(hair=(.24, 2.8), tuft=(1.4, 5.0), depth=.75, rough=(.56, .22))
UP = ([0, 19.5, 45, 79, 113, 126, 139, 178, 187, 230], [0, 21.5, 51, 89, 126, 139.5, 152, 196, 205, 248])  # his heights, and where she has the same
WIDE = 1.14


def sculpt(c, r):
    her = Clay((-108, 0, 0), (140, 34, 230), c.step)
    for part in (horse.trunk, horse.fore, horse.hind):
        part(her)
    her.soften(1.1); horse.head(her); her.soften(.45); lo = tuple(slice(0, len(a)) for a in c.ax); p, n = c.at(lo); p[:, 2] = np.interp(p[:, 2], *UP); p[:, 1] /= WIDE; c.d[:] = her.value(p).reshape(n) * .94
    from sculpt import Ball, Line
    c.add(Ball((-60, 13, 134), (24, 13, 12), (1, .08, .04)), 9).add(Ball((62, 9, 100), (10, 11, 14), (1, .2, .1)), 8).add(Line([(48, 0, 146), (62, 0, 164), (76, 0, 181)], [7.5, 6.5, 5.5]), 7); c.soften(.4)


def near(P, at):
    return np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - at, axis=1, keepdims=True)


def colour(P, N, X, tuft, strand):
    from coat import noise
    from dress import smooth
    head, neck, leg = X[:, :1], X[:, 1:2], X[:, 2:3]; s, o = HEAD.split(P); s, o = s[:, None], o[:, None]; mix = lambda a, b, k: a * (1 - k) + b * k; n = tuft[:, None] - .5; y = np.abs(P[:, 1:2]); z = P[:, 2:3]
    dun, dark, pale = np.array([.42, .255, .115]), np.array([.045, .030, .022]), np.array([.62, .47, .29])
    c = mix(np.broadcast_to(dun, P.shape), dun * .72, smooth(noise(P, 13)[:, None] + n * .3, .45, .85) * .6); c = mix(c, pale, smooth(-N[:, 2:3] - n * .3, .2, .85) * (1 - leg) * .8); c = mix(c, dark, leg * (1 - smooth(z + n * 9, 46, 70)))
    bars = leg * smooth(z, 58, 66) * (1 - smooth(z, 84, 92)) * smooth(np.sin(z * .72 + 1.2 * np.sin(P[:, :1] * .3)) + n * .8, .35, .8); c = mix(c, dark, bars * .55)  # the old striping of dun horses
    c = mix(c, dark, smooth(N[:, 2:3], .5, .85) * (1 - smooth(y + n * 1.5, 1.7, 3.2)) * (1 - head) * (P[:, :1] < 60)); cross = (np.abs(P[:, :1] - 26 - .10 * (150 - z)) < 2.6 + n * 1.5) * smooth(z, 104, 118); c = mix(c, dark, cross * .55)
    c = mix(c, dark * 1.6, head * smooth(s + n * 3, 30, 42) * .92); c = mix(c, dark * 1.6, (1 - smooth(near(P, HEAD(14.5, 2.4, 8.4)), 3.2, 5.4)) * .75); c = mix(c, pale * 1.05, head * smooth(o + n, 5.8, 8.0) * (1 - smooth(y, 2.2, 4.2)) * smooth(s, 7, 10) * (1 - smooth(s, 22, 27)))
    return c


def extras(b):
    from dress import Piece, Tailor, outward
    from beast import hoof
    out = []; map_ = lambda p: np.stack([p[:, 0], p[:, 1] * WIDE, np.interp(p[:, 2], UP[1], UP[0])], 1); squash = lambda v: map_(np.asarray(v) * 100) / 100
    for s in (1, -1):
        v, f = Tailor.ball(None, horse.face(15.4, 2.7, s * 7.0) / 100, (.0245,) * 3, 20, 12); out.append((Piece("eye", squash(v), f, "horseeye"), "Head", 1.0)); v, f = horse.ear(s); out.append((Piece("ear", squash(np.asarray(v) / 100), f, "lynxfur"), "EarL" if s > 0 else "EarR", .8))
        for x, y, bone in ((52, 16, "Hoof"), (-59, 16, "Hind")):
            for v, f in hoof((x + 1.0, s * y), 9.0, 7.2, 9.5, cloven=False):
                out.append((outward(Piece("hoof", v, f, "hoofhorn")), bone + ("L" if s > 0 else "R"), 1.0))
    return out


def pack(H, at, half, axes, mat, seed=1):
    """A stuffed bag: a rounded box with a flap, two straps and a buckle on each."""
    from dress import Piece, Tailor, outward
    rng = np.random.default_rng(seed); u, f = Tailor.ball(None, np.zeros(3), np.ones(3), 32, 18); q = np.sign(u) * np.abs(u) ** .42; q *= (1 + .035 * np.sin(q[:, :1] * 5 + seed) * np.cos(q[:, 2:] * 4)); q[:, 1] *= 1 + .10 * (1 - q[:, 2] ** 2) * (1 - q[:, 0] ** 2); at, half, A = np.asarray(at, float), np.asarray(half, float), np.asarray(axes, float); go = lambda p: at + (np.asarray(p) * half) @ A
    H.add(outward(Piece("pack", go(q), f, mat, "coat"), at)); flap = [[(x, 1.06, z) if z < .95 else (x, y, 1.03) for y, z in ((-.8, 1), (0, 1), (.8, 1), (1.05, .7), (1.08, .3), (1.09, -.05 - .12 * (1 - x * x)))] for x in np.linspace(-.93, .93, 9)]; from horse import sheet
    H.add(sheet("pack", [go(r) for r in flap], 9, 6, .006, mat, "coat", at))
    for x in (-.5, .5):
        t = np.linspace(0, 2 * math.pi, 40); c, s = np.cos(t), np.sin(t); line = go(np.stack([np.full(40, x), np.sign(c) * np.abs(c) ** .42 * 1.10, np.sign(s) * np.abs(s) ** .42 * 1.05], 1)); H.add(outward(H.t.strip("tie", line, A[0], .026, "tack", thick=.005))); H.out[-1].follow = "coat"; p = go((x, 1.17, .05)); H.loop(p, .014, .0032, A[1], "bronze", "coat", "tie")


def harness(H, r):
    H.cloth(-.44, .30, lambda x: .56 + .015 * math.sin(x * 22), "stripes", uv=2.4, fringe="ivory", fringe_long=.055, tufts=120, n=40, m=28); H.cloth(-.33, .20, lambda x: .26, "leather", lift=.020, n=24, m=14)
    H.seat([-.27, -.25, -.19, -.06, .06, .16, .22, .25], [-.004, .046, .034, .000, -.012, .012, .066, .010], [.130, .172, .190, .172, .150, .142, .125, .095], "saddle", "tack", base=.030); H.flap(-.13, .15, .11, lambda x: .40 - .06 * abs(x), "saddle", "tack", lift=.034); H.girth(.10, .075, "tack"); H.girth(-.30, .050, "tack"); H.stirrups(x=.05, tall=.13)
    back = H.S.section(-.36, 1, .0, z=H.mid[2])[0][0][2]
    H.roll((-.355, -.30, back + .115), (-.355, .30, back + .115), .080, "blanket", ties=2); H.roll((-.475, -.25, back + .075), (-.475, .25, back + .075), .058, "teal", ties=2); H.roll((-.415, -.22, back + .215), (-.415, .22, back + .215), .050, "canvas", ties=2)
    for s in (1, -1):
        p, n = H.near((-.47, s * .28, 1.02), .115); y = np.array([-.10, s, .10]); y /= np.linalg.norm(y); x = np.cross(y, [0, 0, 1.0]) * -s; x = np.array([1.0, 0, 0]) - y * y[0]; x /= np.linalg.norm(x); z = np.cross(x, y) * s; z = z if z[2] > 0 else -z; pack(H, p, (.165, .088, .155), np.array([x, y, z]), "canvas", 3 + s)
        H.strap("strap", [(-.40, s * .10, 1.36), (-.42, s * .22, 1.27), (-.45, s * .27, 1.16)], .034, "tack", lift=.05); H.strap("strap", [(-.54, s * .10, 1.36), (-.54, s * .22, 1.27), (-.52, s * .27, 1.16)], .034, "tack", lift=.05)
        # a water skin, a pan and a coil of rope: the caravan rides along
        if s > 0:
            H.ball(H.near((-.20, s * .30, .93), .070)[0], .072, "leather", "coat", "pack", 20); q = H.near((-.20, s * .30, 1.02), .060)[0]; H.tube([q + [0, 0, -.02], q + [.01, 0, .05]], .016, "leather", "coat", "pack"); H.strap("tie", [(-.20, s * .27, 1.24), (-.20, s * .30, 1.05)], .016, "ropework", lift=.03)
        else:
            q, m = H.near((-.20, s * .30, .96), .055); t = np.linspace(0, 2 * math.pi * 3.75, 90); X, Y, _ = frame(np.array([0, float(s), .1])); H.tube(q + X * np.cos(t)[:, None] * .078 + Y * np.sin(t)[:, None] * .095 + np.outer(np.sin(t * .8) * .012, [0, s, 0]), .0085, "ropework", "coat", "pack", 7); H.strap("tie", [(-.20, s * .27, 1.24), (-.20, s * .30, 1.05)], .016, "ropework", lift=.03)
        H.strap("breast", [(.22, s * .22, 1.22), (.46, s * .24, 1.12), (.63, s * .14, 1.05), (.72, 0, 1.02)], .046, "tack", thick=.009); H.strap("breast", [(.22, s * .22, 1.22), (.46, s * .24, 1.12), (.63, s * .14, 1.05), (.72, 0, 1.02)], .015, "stripes", thick=.004, lift=.013); H.strap("crupper", [(-.44, s * .16, 1.33), (-.68, s * .19, 1.24), (-.90, s * .11, 1.16), (-.985, 0, 1.14)], .036, "tack")
        for p in ((.40, .24, 1.14), (.56, .19, 1.08)):
            q, n = H.near((p[0], s * p[1], p[2]), .02); H.tassel(q, .07, "brown", count=14, wide=.8)
        q = lambda a, u, y: HEAD(a, u, s * y) / 100; A = HEAD(20, -3) / 100
        H.strap("bridle", [q(4, 6, 4), q(5.5, .5, 8), q(14, -6, 9), q(26, -6.5, 7.2), q(39, -6.0, 5.4)], .019, "tack", "Head", .006, away=A); H.strap("bridle", [q(2.5, 7.0, .5), q(3, 5, 5), q(4.5, .5, 8)], .019, "tack", "Head", .006, away=A); H.strap("bridle", [q(8.5, 8, .3), q(7.5, 5.5, 5), q(5.5, .5, 8.4)], .019, "stripes", "Head", .006, away=A); H.strap("bridle", [q(4.5, .5, 8), q(5, -8, 6.5), q(6, -14, 1)], .016, "tack", "Head", .006, away=A)
        H.loop(H.near(q(41, -6.4, 5.6), .010)[0], .022, .0042, (.05, 1, .05), "bronze", "Head")
    c = HEAD(30, -1.5) / 100; H.strap("bridle", H.around(c, HEAD.out), .022, "tack", "Head", .006, away=c, snap=False); H.bell(H.near((.735, 0, 1.00), .03)[0], .030)


def hair(b, F):
    ix = b.ix; rng = np.random.default_rng(12); k = len(b.names); S = b.clay; crest = []
    from dress import smooth
    in_ = lambda W, *n: sum(W[:, i] for q, i in ix.items() if q.startswith(n)); ear_ = [b.rest["EarL"], b.rest["EarR"]]
    for x in np.linspace(30, 90, 70):
        z = np.arange(200, 130, -.3); d = S.value(np.stack([np.full(len(z), x), np.zeros(len(z)), z], 1)); i = np.argmax(d < 0); crest.append((x, 0, z[i]))
    crest = np.array(crest); l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(crest, axis=0), axis=1))]; manes = [36, 50, 63, 76]; W = lambda p: b.W[b.near.query(np.asarray(p) / 100)[1]]
    # cut short so that it stands: black in the middle, cream on both sides
    for mat, count, y, lo, hi, shade in (("blackfur", 230, 1.0, 10.5, 13.5, (.7, 1.0)), ("whitefur", 420, 2.9, 7.5, 10.5, (.40, .72))):
        u = rng.random(count); q = np.stack([np.interp(u * l[-1], l, crest[:, j]) for j in range(3)], 1); side = np.where(rng.random(count) < .5, -1.0, 1.0); off = rng.normal(0, .5, count) if mat == "blackfur" else side * rng.uniform(1.2, y, count); q[:, 1] = off; q[:, 2] -= 1.0 + np.abs(off) * .5; t = np.gradient(crest, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True); T = np.stack([np.interp(u * l[-1], l, t[:, j]) for j in range(3)], 1); up = np.stack([-T[:, 2], np.zeros(count), T[:, 0]], 1); d = up + np.stack([rng.normal(-.10, .10, count), off * .10 + rng.normal(0, .05, count), rng.normal(0, .06, count)], 1); d /= np.linalg.norm(d, axis=1, keepdims=True); L = rng.uniform(lo, hi, count) * np.interp(u, [0, .08, .9, 1], [.45, 1, 1, .8]); line = q[:, None] + d[:, None] * (L[:, None] * np.linspace(0, 1, 5))[..., None]; w = []
        for i in range(count):
            m = np.interp(q[i, 0], manes, range(4)); a = int(min(m, 2)); own = np.zeros(k); own[ix[f"Mane{a + 1}"]] = 1 - (m - a); own[ix[f"Mane{a + 2}"]] = m - a; g = np.repeat(np.linspace(0, .5, 5), 3)[:, None]; w.append(W((q[i, 0], 0, q[i, 2])) * (1 - g) + own * g)
        F.put("mane", mat, tufts(line, .015, .003, np.stack([np.zeros(count), side, np.zeros(count)], 1), rng, shade=shade), w)
    n = 46; y = rng.normal(0, 1.8, n); q = np.stack([rng.uniform(85.5, 90.5, n), y, np.full(n, 186.5)], 1); d = np.stack([np.ones(n), y * .10 + rng.normal(0, .2, n), np.full(n, .35)], 1)
    from beast import grow
    line = grow(S, q, d, rng.uniform(15, 24, n), 8, .50, rng, .6, .4); own = np.zeros(k); own[ix["Head"]] = 1
    for mat, m in (("blackfur", np.abs(y) < 1.1), ("whitefur", np.abs(y) >= 1.1)):
        F.put("mane", mat, tufts(line[m], .015, .003, np.tile(HEAD.out, (int(m.sum()), 1)), rng, shade=(.45, .8) if mat == "whitefur" else (.7, 1)), [own] * int(m.sum()))
    # the tail: cream above, black below, to the hocks
    chain = np.array([b.rest[f"Tail{i}"] for i in range(1, 6)]); chain = np.vstack([chain, chain[-1] * 2 - chain[-2]]); c = np.r_[0, np.cumsum(np.linalg.norm(np.diff(chain, axis=0), axis=1))]; count = 380; r = rng.random(count); a = rng.uniform(-2.0, 2.0, count); o = np.array([-93, 0, 132.0]) + np.stack([-6.5 * r, np.zeros(count), -16 * r], 1) + np.stack([-np.cos(a), np.sin(a), .2 * np.ones(count)], 1) * 2.2; L = rng.uniform(.72, 1.0, count) * (92 - 14 * r); n = 12; t = np.linspace(0, 1, n); s = np.maximum(0, 130 - o[:, 2])[:, None] + L[:, None] * t; line = np.stack([np.interp(s, c, chain[:, j]) for j in range(3)], 2); body = np.interp(t, [0, .12, .45, .8, 1], [0, 3.6, 8.0, 6.6, 2.4])[None] * (rng.uniform(.25, 1.0, count) ** .6)[:, None]; ph = rng.uniform(0, 6.28, (count, 2)); line = line + np.stack([-np.cos(a)[:, None] * body * .8 + np.sin(ph[:, :1] + t * 6) * 1.6 * t, np.sin(a)[:, None] * body + np.sin(ph[:, 1:] + t * 5) * 1.6 * t, np.zeros((count, n))], 2); g = np.clip(t / .16, 0, 1)[None, :, None]; line = o[:, None] * (1 - g) + line * g
    pos = np.clip(s / c[-1] * 5 - .4, 0, 3.999); pale = np.abs(a) > .95
    for mat, m in (("blackfur", ~pale), ("whitefur", pale)):
        w = []
        for i in np.flatnonzero(m):
            q = np.zeros((n, k)); j = pos[i].astype(int); f = pos[i] - j; q[np.arange(n), [ix[f"Tail{x + 1}"] for x in j]] = 1 - f; q[np.arange(n), [ix[f"Tail{x + 2}"] for x in j]] += f; w.append(np.repeat(q, 3, 0))
        F.put("tail", mat, tufts(line[m], .018, .003, np.stack([-np.cos(a[m]), np.sin(a[m]), np.zeros(int(m.sum()))], 1), rng, shade=(.40, .72) if mat == "whitefur" else (.75, 1)), w)
    F.add("feather", "blackfur", 420, lambda P, N, W: in_(W, "Pastern", "Ankle", "Cannon", "Shank") * smooth(-N[:, 0], -.35, .5) * (P[:, 2] > 13) * (P[:, 2] < 34), 13, 1.2, .24, .55, 6, .6, seed=8, shade=(.7, 1.3)); F.add("jaw", None, 110, lambda P, N, W: in_(W, "Head", "Jaw") * smooth(-HEAD.split(P)[1], 6, 11) * (HEAD.split(P)[1] > -17) * (HEAD.split(P)[0] < 26) * (HEAD.split(P)[0] > 5), 6, 1.0, .2, .5, 5, .4, seed=9)
    F.add("belly", None, 240, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest") * smooth(-N[:, 2], .4, .9), 6.5, 1.3, .2, .4, 5, .4, seed=10, every=4)
