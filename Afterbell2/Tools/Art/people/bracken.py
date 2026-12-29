"""Bracken: a red stag in his winter ruff, with a wide pair of antlers. A rope halter, because no bit would hold him."""
import math
import numpy as np
from beast import Head, antler, ear, eye, hoof, lids, shank, tufts
from sculpt import Ball, Line, Loft

NAME, SET, COAT, TRIANGLES, LEVELS = "Bracken", "Stag", "stagcoat", 32000, (1.0, .32, .10)
BOX = ((-100, 0, 2), (124, 34, 232)); HEAD = Head((78, 0, 212), (.829, 0, -.559)); NOSE = 47; JAW = (11, 26, (2.6, 5.6)); DOCK = 1.0; TOE = (6, 0, -6); MIDDLE = (0, 0, 1.24)
VIEW, CLOSE = (.10, 1.45, 9.4), 5.6
HAIR = dict(hair=(.26, 3.4), tuft=(1.5, 6.0), depth=.9, rough=(.58, .22))


def sculpt(c, r):
    c.add(Loft([(-91, 0, 134, 7, 8, 11), (-83, 0, 133, 12.5, 14, 19), (-70, 0, 131, 17, 19, 24), (-54, 0, 129.5, 19.5, 21, 25), (-36, 0, 127.5, 19.8, 21.5, 24.5), (-16, 0, 125.5, 20.5, 23.5, 27.5), (4, 0, 124.5, 21, 25, 31), (22, 0, 125, 20, 27, 33.5), (36, 0, 126.5, 17.8, 27, 33), (48, 0, 127, 14.8, 22, 28), (58, 0, 124, 11, 14, 20), (65, 0, 121, 7, 9, 12)]), 1)
    c.add(Loft([(34, 0, 135, 14.5, 20, 25), (46, 0, 146, 12.8, 18, 23), (56, 0, 163, 11, 15, 19.5), (65, 0, 182, 9.4, 12.5, 15.5), (73, 0, 199, 8.0, 10.5, 12.5), (78, 0, 209, 6.6, 8, 9)], (-.88, 0, .47)), 9)
    c.add(Ball((-58, 9, 142), (24, 11, 12), (1, .08, .06)), 9).add(Ball((12, 13, 142), (17, 5.5, 13), (.7, 0, -.7)), 7).add(Ball((57, 8, 110), (9, 8, 15), (1, .25, .1)), 8)
    c.add(Ball((42, 16, 122), (22, 6.5, 11), (.70, .08, -.70)), 6).add(Ball((34, 18, 104), (16, 6, 10), (.8, 0, .55)), 6)
    c.add(Ball((-76, 11, 122), (8, 8, 21), (1, 0, .16)), 7).add(Ball((-47, 17.5, 106), (8, 6, 15), (1, 0, -.3)), 7).add(Line([(-84, 0, 141), (-90, 0, 139), (-94, 0, 132)], [5, 4.2, 3.0]), 4)
    shank(c, r, .90, .84, 1.0); c.soften(1.0); face(c); c.soften(.42)


def face(c):
    q = HEAD
    c.add(Loft(q.rows([(-3, 0, 5.8, 5.4, 7), (4, 0, 8.2, 7.2, 10), (11, 0, 9.4, 7.6, 11.6), (17, -.3, 8.8, 7.2, 10.8), (23, -1.0, 7.0, 6.2, 8.8), (30, -1.8, 5.4, 5.2, 6.9), (37, -2.5, 4.8, 4.6, 5.6), (42.5, -2.9, 4.8, 4.2, 5.0), (45.5, -3.2, 3.9, 3.4, 4.0), (47.5, -3.4, 2.4, 2.2, 2.6)]), q.out), 5)
    c.add(Ball(q(12, -5.6, 5.4), (9, 3.4, 7), q.along, q.out), 3.5).add(Ball(q(13.2, 5.0, 6.6), (5.2, 2.4, 2.2), q.along, q.out), 2.4).add(Line([q(19, .6, 7.2), q(27, -.8, 6.0), q(34, -1.6, 4.4)], [1.2, 1.0, .7]), 1.8)
    c.add(Ball(q(43, -1.2, 2.7), (3.8, 1.9, 2.2), q.along, q.out), 1.8).add(Ball(q(41.5, -6.9, 0), (4.4, 2.8, 2.0), q.along, q.out), 1.8)
    c.add(Line([q(3.6, 6.4, 3.9), q(3.2, 11, 4.6)], [2.8, 2.6]), 2.4)  # where the antlers grow
    c.cut(Ball(q(15.8, 2.5, 8.0), (2.4, 1.9, 1.7), q.along, q.out), 1.0); c.groove(Line([q(18.6, 1.0, 7.6), q(22.5, -1.0, 6.6)], [.8, .3]), 1.0, .9)
    c.cut(Ball(q(45.4, -1.0, 2.6), (1.4, 1.3, 1.1), q.along, q.out), .8).cut(Line([q(46.8, -4.9, 0), q(44, -5.4, 2.8), q(39, -5.8, 4.2), q(34, -5.4, 5.0)], [.28, .3, .26, .2]), .5)
    c.groove(Line([q(24, 2.6, 5.0), q(34, 1.4, 3.6)], .4), .7, 1.6)


def near(P, at):
    return np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - at, axis=1, keepdims=True)


def colour(P, N, X, tuft, strand):
    from dress import smooth
    head, neck, leg = X[:, :1], X[:, 1:2], X[:, 2:3]; s, o = HEAD.split(P); s, o = s[:, None], o[:, None]; back = N[:, 2:3]; mix = lambda a, b, k: a * (1 - k) + b * k; n = tuft[:, None] - .5
    red, dark, pale = np.array([.165, .078, .038]), np.array([.042, .024, .016]), np.array([.40, .30, .20])
    c = mix(np.broadcast_to(red, P.shape), red * .62, smooth(back + n * .8, .45, 1.0)); c = mix(c, pale * .8, smooth(-back - n * .5, .35, .95) * (1 - leg * .7)); c = mix(c, dark * 1.6, leg * (1 - smooth(P[:, 2:3] + n * 10, 42, 74))); c = mix(c, dark, neck * (.62 + .3 * smooth(-back + n, -.2, .8)))
    rump = np.linalg.norm((P - np.array([-92, 0, 128])) / np.array([24, 17, 20]), axis=1, keepdims=True) + n * .25; c = mix(c, pale * 1.25, 1 - smooth(rump, .78, 1.0)); c = mix(c, dark, smooth(rump, .80, .98) * (1 - smooth(rump, 1.02, 1.3)) * .75)
    # two rows of faint flecks beside the spine
    u = P[:, :1] / 9.0; k = np.abs(P[:, 1:2]); fleck = np.exp(-((u - np.round(u)) * 9 / 1.5) ** 2 - ((k - 6.5 - 1.4 * np.sin(np.round(u) * 2.4)) / 1.3) ** 2) + np.exp(-((u + .5 - np.round(u + .5)) * 9 / 1.4) ** 2 - ((k - 13 - 1.6 * np.sin(np.round(u + .5) * 1.7)) / 1.3) ** 2); c = mix(c, pale * 1.05, np.clip(fleck, 0, 1) * (P[:, :1] > -78) * (P[:, :1] < 36) * (back > .1) * (1 - neck) * .75)
    c = mix(c, red * .9, head * .85); c = mix(c, dark * 1.3, head * smooth(o + n * 2, 2.6, 5) * (1 - smooth(s, 34, 42)) * .6); c = mix(c, pale, head * smooth(-o + n * 2, 3.8, 7.4) * .8); c = mix(c, pale * 1.1, head * smooth(s, 36.5, 39.5) * .7)
    c = mix(c, pale, (1 - smooth(near(P, HEAD(15.8, 2.5, 8.0)), 3.0, 5.0)) * .55); c = mix(c, np.array([.02, .015, .012]), 1 - smooth(near(P, HEAD(15.8, 2.5, 8.0)), 2.2, 3.4)); c = mix(c, np.array([.02, .015, .012]), (1 - smooth(near(P, HEAD(20.6, 0, 7.1)), 1.0, 2.6)) * .8)
    return mix(c, np.array([.022, .018, .017]), head * smooth(s, 42.2, 43.8) * smooth(o, -6.4, -5.0))


def extras(b):
    from dress import Piece, outward
    out = []; q = HEAD
    for s in (1, -1):
        look = q.along * .34 + np.array([0, s * .92, .12]); at = q(15.8, 2.3, s * 7.5); out += eye(at, 2.45, look, "horseeye") + lids(at, 2.45, look, q.out, tilt=s * .10, high=.66, low=.60)
        v, f = ear(q(1.8, 4.6, s * 7.2), (-.30, s * 1.0, .42), (.72, s * .30, -.10), 4.6, 21.5, open_=1.12, flat=.78, tip=2.6, n=20); out.append((Piece("ear", v / 100, f, "rufffur"), "EarL" if s > 0 else "EarR", .95))
        o = q(3.2, 10.4, s * 4.6); m = lambda *p: [o + np.array([x, s * y, z]) for x, y, z in p]
        out.append(antler(m((0, 0, 0), (-4, 5, 10), (-12, 16, 24), (-17, 29, 40), (-15, 39, 56), (-7, 45, 70), (3, 46, 82)), [3.3, 2.7, 2.35, 2.2, 2.1, 1.8, .45], 60, seed=3))
        out.append(antler(m((-.6, -.4, 1.2), (.2, .2, 2.2)), [4.1, 3.9], 6, seed=4, rough=.12, tip=.6))
        for k, (pts, rad) in enumerate((([(0, 1, 3), (8, 4, 5), (16, 7, 10), (21, 8, 19)], [2.0, 1.7, 1.2, .35]), ([(-4, 6, 11), (4, 11, 15), (11, 15, 22), (14, 16, 31)], [1.9, 1.5, 1.1, .3]), ([(-16, 27, 38), (-6, 31, 42), (4, 34, 50), (8, 35, 60)], [1.9, 1.6, 1.15, .3]), ([(-14, 40, 58), (-20, 47, 66), (-22, 51, 77)], [1.7, 1.2, .3]), ([(-9, 44, 68), (-8, 53, 75), (-6, 58, 84)], [1.5, 1.05, .3]))):
            out.append(antler(m(*pts), rad, 26, seed=5 + k))
        L = "L" if s > 0 else "R"
        for x, y, bone in ((48, 11, "Hoof"), (-58, 11, "Hind")):
            for v, f in hoof((x + 1.2, s * y), 4.9, 3.7, 6.6):
                out.append((outward(Piece("hoof", v, f, "hoofhorn")), bone + L, 1.0))
            for d in (2.6, -2.6):  # dew claws
                a = np.array([x - (8.4 if x > 0 else 9.6), s * y + d * .8, 17.5]); out.append((outward(Piece("dew", *_ball(a, (1.2, 1.0, 1.7)), "hoofhorn")), ("Pastern" if x > 0 else "Ankle") + L, 1.0))
    return out


def _ball(a, r):
    from dress import Tailor
    v, f = Tailor.ball(None, np.asarray(a, float), np.asarray(r, float), 10, 7); return v / 100, f


def harness(H, r):
    H.cloth(-.36, .27, lambda x: .50 + .05 * math.cos((x + .05) * 9), "mosscloth", fringe="ivory", fringe_long=.045, tufts=90, n=34, m=24)
    H.seat([-.245, -.225, -.17, -.06, .06, .15, .20, .225], [-.012, .034, .026, -.004, -.014, .002, .030, -.002], [.115, .150, .165, .150, .132, .124, .110, .085], "saddle", "tack", base=.020)
    H.flap(-.11, .13, .10, lambda x: .36 - .06 * abs(x), "saddle", "tack"); H.girth(.11, .055, "ropework"); H.girth(-.17, .030, "ropework"); H.stirrups(x=.03, tall=.12)
    for s in (1, -1):  # breast rope with bells
        H.strap("rope", [(.09, s * .19, 1.36), (.26, s * .19, 1.38), (.42, s * .17, 1.33), (.56, s * .10, 1.24), (.63, 0, 1.19)], .026, "ropework", thick=.012)
        for p in ((.33, .19, 1.38), (.47, .15, 1.31), (.575, .08, 1.225)):
            q, n = H.near((p[0], s * p[1], p[2]), .022); H.bell(q + [0, 0, -.012], .017)
        H.strap("rope", [(-.20, s * .13, 1.45), (-.48, s * .14, 1.44), (-.70, s * .12, 1.40), (-.84, s * .05, 1.38)], .022, "ropework", thick=.010)
        # halter: cheeks, nose, brow and the ring the reins are tied to
        q = lambda a, u, y: HEAD(a, u, s * y) / 100
        H.strap("halter", [q(3.5, -3, 8), q(12, -5.5, 8.5), q(22, -5, 7), q(31.5, -4.5, 5.2)], .016, "ropework", "Head", .008, away=HEAD(18, -3) / 100); H.strap("halter", [q(9, -4.5, 8.5), q(14, -9.5, 5.5), q(16, -11.5, 1)], .014, "ropework", "Head", .008, away=HEAD(14, -3) / 100); H.strap("halter", [q(1.5, 4.5, 3), q(1.2, 1, 6.5), q(3.5, -3, 8)], .016, "ropework", "Head", .008, away=HEAD(4, -2) / 100)
        H.loop(H.near(q(31.5, -5.5, 5.4), .012)[0], .016, .0038, (0.1, 1, 0.1), "bronze", "Head")
    c = HEAD(32, -2.4) / 100; H.strap("halter", H.around(c, HEAD.out), .018, "ropework", "Head", .008, away=c, snap=False)
    H.tassel(H.near((.645, 0, 1.17), .02)[0], .10, "teal", count=18)


def hair(b, F):
    from dress import smooth
    ix = b.ix; in_ = lambda W, *n: sum(W[:, i] for k, i in ix.items() if k.startswith(n)); manes = np.array([b.rest[f"Mane{i}"] for i in range(1, 5)])

    def hang(line, w):  # the ruff swings below the throat, on bones of its own
        n = len(line); u = np.linspace(0, 1, n); front = np.clip((line[0, 0] - np.interp(line[0, 2], [110, 137, 161, 185, 207], [48, 47, 59, 68, 76])) / 14, 0, 1); k = np.repeat(np.clip(u * 1.1 - .12, 0, .85) * front, 3)[:, None]; pos = np.interp(line[:, 2], manes[:, 2], np.arange(4)); i = np.minimum(pos.astype(int), 2); f = pos - i; m = np.zeros((n, len(w))); r = np.arange(n); m[r, [ix[f"Mane{x + 1}"] for x in i]] = 1 - f; m[r, [ix[f"Mane{x + 2}"] for x in i]] += f; return np.repeat(m, 3, 0) * k + w * (1 - k)

    ruff = lambda P, N, W: (in_(W, "Neck") + .5 * in_(W, "Chest") * (P[:, 0] > 40) * (P[:, 2] > 100)) * (1 - in_(W, "Head", "Jaw"))
    F.add("ruff", None, 1500, lambda P, N, W: ruff(P, N, W) * (.45 + .55 * (N[:, 0] - .4 * N[:, 2] > 0)), lambda P, N: np.interp(P[:, 2], [100, 135, 175, 205], [17, 24, 20, 10]) * np.interp(N[:, 0], [-.6, .4], [.55, 1]), 1.7, .32, .40, 7, .5, seed=2, carry=hang)
    F.add("ruff", "rufffur", 420, lambda P, N, W: ruff(P, N, W) * smooth(N[:, 0], .0, .6), lambda P, N: np.interp(P[:, 2], [100, 140, 180, 205], [18, 28, 23, 11]), 1.7, .38, .42, 8, .9, seed=3, carry=hang, shade=(.45, .75))
    F.add("throat", None, 130, lambda P, N, W: in_(W, "Head", "Jaw") * smooth(-HEAD.split(P)[1], 3, 8) * (HEAD.split(P)[0] < 18), 8, 1.2, .25, .4, 6, .4, seed=4)
    F.add("rump", None, 170, lambda P, N, W: (P[:, 0] < -74) * (P[:, 2] > 108) * smooth(-N[:, 0], .2, .7), 7, 1.3, .22, .35, 5, .3, seed=5); F.add("belly", None, 260, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest") * smooth(-N[:, 2], .3, .85), 7.5, 1.4, .24, .35, 5, .4, seed=6, every=4)
    F.add("coat", None, 420, lambda P, N, W: in_(W, "Chest", "Loin", "Pelvis", "Femur", "Scapula") * (P[:, 2] > 95) * ((P[:, 0] > 30) | (P[:, 0] < -36)), 6, 1.2, .08, .15, 5, .15, seed=7, every=4); F.add("hock", None, 90, lambda P, N, W: in_(W, "Shank", "Tibia") * smooth(-N[:, 0], .4, .9) * (P[:, 2] > 44) * (P[:, 2] < 74), 5, 1.0, .25, .4, 5, .3, seed=8, every=4)
    F.add("crown", "rufffur", 70, lambda P, N, W: in_(W, "Head", "Neck3") * (HEAD.split(P)[0] < 8) * (HEAD.split(P)[0] > -4) * smooth(HEAD.split(P)[1], 3, 7), 8, 1.3, .5, .3, 6, .5, seed=9, shade=(.6, .95))
    # the tail, short and pale, dark on top
    rng = np.random.default_rng(12); k = 130; o = np.array([-90, 0, 139.0]) + rng.normal(0, 1, (k, 3)) * [1.6, 2.0, 1.2]; t = np.linspace(0, 1, 6); d = np.stack([rng.normal(-.42, .16, k), rng.normal(0, .20, k), np.full(k, -1.0)], 1); d /= np.linalg.norm(d, axis=1, keepdims=True); L = rng.uniform(12, 19, k); line = o[:, None] + d[:, None] * (L[:, None] * t)[..., None] + np.array([-1.0, 0, 0]) * (np.sin(t * 2.6) * 3.2)[None, :, None]
    for mat, pick, lo in (("rufffur", d[:, 0] < -.46, .7), ("whitefur", d[:, 0] >= -.46, .5)):
        w = []
        for i in np.flatnonzero(pick):
            m = np.zeros((6, len(b.names))); z = np.interp(-line[i][:, 2], [-141, -137, -133, -129, -124], np.arange(5)); j = np.minimum(z.astype(int), 3); m[np.arange(6), [ix[f"Tail{x + 1}"] for x in j]] = 1 - (z - j); m[np.arange(6), [ix[f"Tail{x + 2}"] for x in j]] += z - j; w.append(np.repeat(m, 3, 0))
        F.put("tail", mat, tufts(line[pick], .016, .003, np.tile([-1.0, 0, .3], (int(pick.sum()), 1)), rng, shade=(lo * .7, lo * 1.2)), w)
    for s in (1, -1):  # hair in the ears
        k = 22; o = HEAD(1.8, 4.6, s * 7.2); d = np.stack([rng.uniform(-.1, .35, k), s * np.ones(k), rng.uniform(.05, .6, k)], 1); d /= np.linalg.norm(d, axis=1, keepdims=True); a = o + np.stack([rng.uniform(1.0, 2.4, k), s * rng.uniform(1, 9, k), rng.uniform(-1.5, 2.5, k) + .4 * 4], 1); line = a[:, None] + d[:, None] * (rng.uniform(5, 9, k)[:, None] * np.linspace(0, 1, 5))[..., None]; w = np.zeros(len(b.names)); w[ix["EarL" if s > 0 else "EarR"]] = 1; F.put("tufts", "whitefur", tufts(line, .011, .002, np.tile([1.0, s * .3, .2], (k, 1)), rng, shade=(.45, .75)), [w] * k)
