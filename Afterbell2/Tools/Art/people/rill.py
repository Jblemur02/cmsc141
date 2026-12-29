"""Rill: a silver wolf as high as a man's belt, in a light harness that nobody would mistake for a horse's."""
import math
import numpy as np
from beast import Head, ear, eye, lids, tufts
from sculpt import Ball, Line, Loft

NAME, SET, COAT, TRIANGLES, LEVELS = "Rill", "Wolf", "wolfcoat", 27000, (1.0, .24, .07)
BOX = ((-88, 0, 2), (142, 34, 176)); HEAD = Head((83, 0, 158), (.945, 0, -.327)); NOSE = 47; JAW = (13, 28, (2.4, 5.4)); DOCK = 1.0; TOE = (9, 0, -3); MIDDLE = (0, 0, 1.04)
VIEW, CLOSE = (.20, .88, 6.0), 3.4
HAIR = dict(hair=(.30, 5.5), tuft=(1.6, 10.0), depth=1.0, rough=(.60, .25))


def sculpt(c, r):
    # trunk: a deep narrow chest, a tucked waist, and thick fur over both
    c.add(Loft([(-78, 0, 113, 7, 8, 10), (-68, 0, 112, 12, 13, 17), (-54, 0, 111, 15, 16, 20), (-38, 0, 110, 14.8, 17.5, 18), (-22, 0, 108, 15.2, 20, 18.5), (-5, 0, 106, 17, 23, 22.5), (12, 0, 105, 18.5, 25, 27), (26, 0, 105, 18, 26, 30), (39, 0, 107, 16, 23, 28), (49, 0, 110, 13.5, 18, 22), (57, 0, 111, 9, 12, 15)]), 1)
    c.add(Loft([(34, 0, 113, 14.8, 19, 24), (47, 0, 122, 14.2, 17.5, 23), (60, 0, 132, 13.2, 16.5, 20.5), (72, 0, 143, 12.2, 14.5, 17), (82, 0, 151, 10.8, 12, 13.5), (88, 0, 154, 9, 9, 10)], (-.75, 0, .66)), 9)
    c.add(Ball((-56, 8, 115), (22, 9, 12), (1, 0, 0)), 8).add(Ball((12, 13, 121), (17, 5.5, 11), (.8, 0, -.6)), 7).add(Ball((52, 7, 95), (9, 8, 14), (1, .2, .1)), 8)
    c.add(Line([(-72, 0, 118), (-79, 0, 116), (-83, 0, 110)], [6.5, 5.5, 4.6]), 6)
    # fore leg
    c.add(Ball((40, 15, 104), (19, 6.5, 12), (.72, .10, -.68)), 6).add(Ball((37, 17, 86), (14, 6, 9.5), (.75, 0, .6)), 5)
    c.add(Loft([(41, 15.5, 97, 6.6, 9, 10), (36, 16.2, 85, 6.5, 8.5, 9.4), (31.5, 15.8, 73, 5.9, 6.8, 7.8), (31.3, 15, 61, 4.9, 5.3, 5.8), (32.2, 14.2, 49, 4.2, 4.4, 4.7), (33, 13.5, 38, 3.9, 4.0, 4.2), (33.6, 13.1, 31, 4.2, 4.3, 4.5), (35, 13, 23, 3.9, 3.8, 4.3), (37.2, 13, 14, 4.1, 3.9, 4.2), (39.5, 13, 9, 4.6, 4.2, 4.4)], (1, 0, 0)), 4)
    c.add(Ball((26, 15.5, 70), (4.5, 3.6, 5)), 4).add(Ball((29.6, 14.0, 27), (1.7, 1.8, 2.4)), 1.6)
    paw(c, 45.5, 13)
    # hind leg
    c.add(Loft([(-56, 11, 111, 10, 15, 16), (-52, 14, 96, 10, 16.5, 14.5), (-46, 16.5, 84, 8.8, 13.5, 12.5), (-46.5, 16.8, 73, 6.8, 9.2, 9.0), (-54, 15.6, 61, 5.2, 6.2, 6.2), (-61.5, 14.2, 50, 4.3, 4.9, 5.0), (-66.5, 13.3, 40.5, 4.1, 4.2, 5.0), (-67, 12.8, 32, 3.8, 3.7, 4.4), (-65.2, 12.4, 21, 3.6, 3.5, 4.0), (-62.6, 12, 13, 4.0, 3.7, 4.0), (-60, 12, 9, 4.6, 4.2, 4.4)], (1, 0, 0)), 5)
    c.add(Ball((-60, 16, 97), (10, 7, 19), (1, 0, .2)), 8).add(Ball((-40, 16.5, 81), (7, 6, 9)), 6)
    c.add(Line([(-60, 15.5, 72), (-68, 14.2, 53), (-72, 13.4, 42.5)], [3.0, 1.9, 2.5]), 2.4)
    c.groove(Line([(-62, 18.8, 70), (-66.5, 16.8, 55), (-68, 15.4, 46)], .5), 1.2, 1.6)
    paw(c, -54.5, 12)
    c.soften(1.0); face(c); c.soften(.42)


def paw(c, x, y):
    """A broad pad, four toes side by side, the middle two in front."""
    c.add(Ball((x - 2, y, 5.6), (8.2, 5.8, 4.8)), 3)
    for dy, dx, h in ((-5.0, 3.2, 3.5), (-1.75, 6.6, 3.9), (1.75, 6.6, 3.9), (5.0, 3.2, 3.5)):
        c.add(Ball((x + dx, y + dy, h), (5.4, 2.35, 3.3), (1, dy * .035, 0)), 1.3)
    for dy in (-3.4, 0, 3.4):
        c.groove(Line([(x + 1, y + dy, 8.5), (x + 7, y + dy * 1.05, 7.2), (x + 11, y + dy * 1.1, 3)], .25), 1.1, .8)


def face(c):
    q = HEAD
    c.add(Loft(q.rows([(-4, 0, 7.5, 7.5, 9), (3, 0, 10.8, 9, 11.5), (10, 0, 12.4, 9.2, 12.6), (17, -.4, 11.6, 9.0, 12.0), (22, -2.0, 9.0, 7.0, 9.8), (27, -3.8, 7.2, 5.5, 7.8), (33, -4.8, 6.4, 4.9, 6.8), (39, -5.2, 5.9, 4.5, 6.0), (43.5, -5.4, 4.9, 3.9, 4.9), (46, -5.6, 3.0, 2.8, 3.2)]), q.out), 5)
    c.add(Ball(q(12, -5.5, 8.2), (9, 4.8, 7.5), q.along, q.out), 4)  # cheek
    c.add(Ball(q(17.6, 4.9, 5.4), (5.6, 3.2, 2.8), q.along, q.out), 2.4)  # brow
    c.add(Ball(q(38, -5.8, 3.7), (7.4, 3.0, 3.4), q.along, q.out), 2.2)  # whisker pads
    c.add(Ball(q(35.5, -10.2, 0), (8, 3.6, 2.2), q.along, q.out), 2.2)  # chin
    c.groove(Line([q(10, 8.6, 0), q(18, 7.4, 0), q(24, 4.0, 0)], .5), 1.1, 2.2)  # furrow
    c.cut(Ball(q(20.4, 2.0, 7.4), (2.5, 2.0, 1.9), q.along, q.out), 1.0)
    c.add(Line([q(17.4, 1.7, 8.0), q(19.2, 3.5, 7.5), q(21.4, 3.3, 7.0), q(23.4, 1.2, 6.5)], [.45, .75, .7, .4]), .8).add(Line([q(17.4, 1.5, 8.0), q(19.6, .1, 7.9), q(22, .0, 7.3), q(23.4, 1.0, 6.5)], [.4, .55, .55, .4]), .8)
    c.cut(Line([q(45.5, -7.8, 0), q(43, -8.4, 3.0), q(37, -9.0, 5.2), q(31, -9.0, 6.3), q(25, -8.0, 8.0), q(22, -7.0, 8.8)], [.32, .34, .32, .32, .3, .2]), .6)


def colour(P, N, X, tuft, strand):
    from dress import smooth
    head, neck, leg = X[:, :1], X[:, 1:2], X[:, 2:3]; s, o = HEAD.split(P); s, o = s[:, None], o[:, None]; back, y = N[:, 2:3], np.abs(P[:, 1:2]); mix = lambda a, b, k: a * (1 - k) + b * k; n = tuft[:, None] - .5
    dark, silver, pale = np.array([.060, .063, .070]), np.array([.235, .245, .262]), np.array([.50, .495, .48])
    c = mix(np.broadcast_to(silver, P.shape), dark, smooth(back + n * 1.1 + strand[:, None] * .5 - .25, .0, .75) * (1 - leg)); c = mix(c, pale, smooth(-back - n * .7, .05, .7)); c = mix(c, pale * .92, leg * (.62 + .38 * smooth(-P[:, :1] * 0 + n + .4, 0, .8))); c = mix(c, pale, neck * smooth(P[:, :1] - .55 * P[:, 2:3] + n * 10, -38, -14) * .8)
    front = leg * smooth(N[:, :1], .45, .9) * (P[:, :1] > 0) * smooth(P[:, 2:3], 24, 44); c = mix(c, silver * .7, front * .6)
    mask = head * smooth(o - .0 + n * 3, -1.0, 4.2) * (1 - smooth(s, 26, 40) * .55); c = mix(c, dark * 1.25, mask * .72); cheek = head * smooth(-o + n * 3, -.6, 4) * smooth(s, 3, 12); c = mix(c, pale * 1.02, cheek)
    e = HEAD(20.4, 2.0, 7.4); d = np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - e, axis=1, keepdims=True); c = mix(c, np.array([.02, .02, .022]), 1 - smooth(d, 2.5, 4.4)); brow = HEAD(16.4, 5.8, 5.4); d = np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - brow, axis=1, keepdims=True); c = mix(c, pale, (1 - smooth(d, 1.6, 4.0)) * .8)
    lip = head * (1 - smooth(np.abs(o + 8.0 - .0 * s), .2, .9)) * smooth(s, 26, 30); c = mix(c, np.array([.03, .028, .03]), lip * .85); c = mix(c, dark * 1.1, neck * smooth(back + n, .1, .7) * .7); return mix(c, np.array([.03, .028, .03]), head * smooth(s, 43.0, 44.4) * smooth(o, -8.0, -6.6))


def extras(b):
    from dress import Piece, Tailor, join, outward
    out = []; q = HEAD; ball = lambda a, r, x=(1, 0, 0), z=(0, 0, 1): (lambda k: (k[0] / 100, k[1]))(Tailor.ball(None, np.asarray(a, float), np.asarray(r, float), 18, 12, [np.asarray(x, float), np.cross(z, x), np.asarray(z, float)]))
    nose = join("nose", [ball(q(44.6, -3.7), (2.8, 3.3, 2.4), q.along, q.out), ball(q(45.2, -5.6), (1.6, 1.5, 2.0), q.along, q.out)], "wetnose"); out.append((nose, "Head", 1.0))
    for s in (1, -1):
        look = q.along * .72 + np.array([0, s * .70, .16]); out += eye(q(19.9, 1.7, s * 6.7), 2.25, look, "wolfeye", pupil=.50) + lids(q(19.9, 1.7, s * 6.7), 2.25, look, q.out, tilt=s * .38, high=.55, low=.50)
        v, f = ear(q(5.5, 7.4, s * 7.8), (-.16, s * .30, 1), (.80, s * .55, .1), 5.0, 17.5, open_=1.05, flat=.72, tip=2.4); out.append((Piece("ear", v / 100, f, "greyfur"), "EarL" if s > 0 else "EarR", .75))
        for x, y, bone in ((45.5, 13, "Hoof"), (-54.5, 12, "Hind")):
            claws, pads = [], []
            for dy, dx, h in ((-5.0, 8.0, 2.6), (-1.75, 11.6, 2.9), (1.75, 11.6, 2.9), (5.0, 8.0, 2.6)):
                a = np.array([x + dx - .4, s * y + dy, h]); claws.append(Tailor.tube(None, np.array([a, a + [1.5, 0, -.1], a + [2.7, 0, -.9], a + [3.3, 0, -1.8]]) / 100, np.array([.0085, .0078, .005, .001]), 7)); pads.append(ball((x + dx - 3.6, s * y + dy, .95), (2.8, 1.8, 1.0)))
            pads.append(ball((x - 3.5, s * y, 1.2), (4.2, 4.0, 1.3))); L = "L" if s > 0 else "R"; out.append((outward(join("claws", claws, "hoofhorn")), bone + L, 1.0)); out.append((join("pads", pads, "pad"), bone + L, 1.0))
    # the core of the brush
    c = chain(b.rest); r = np.interp(np.linspace(0, 1, 26), [0, .15, .45, .75, .95, 1], [3.6, 4.4, 6.4, 5.6, 2.6, .8]); p = along(c, np.linspace(0, .97, 26)); v, f = Tailor.tube(None, p / 100, r / 100, 14); k = np.interp(-v[:, 2] * 100, -p[:, 2], np.linspace(0, .97, 26)); out.append((outward(Piece("brush", v, f, "greyfur")), tail(b, k), .55)); return out


def chain(rest):
    t = [rest[f"Tail{i}"] for i in range(1, 6)]; return np.array(t + [t[-1] * 2 - t[-2]])


def along(c, u):
    s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(c, axis=0), axis=1))]; return np.stack([np.interp(np.asarray(u) * s[-1], s, c[:, k]) for k in range(3)], -1)


def tail(b, u):
    """Weights for points a share `u` of the way down the tail."""
    pos = np.clip(np.asarray(u) * 5 - .5, 0, 3.999); i = pos.astype(int); f = pos - i; w = np.zeros((len(pos), len(b.names))); k = np.arange(len(pos)); w[k, [b.ix[f"Tail{x + 1}"] for x in i]] = 1 - f; w[k, [b.ix[f"Tail{x + 2}"] for x in i]] += f; return w


def harness(H, r):
    dy = .0
    H.cloth(-.30, .27, lambda x: .47 - .10 * max(0, (-.16 - x) / .14) ** 2 - .10 * max(0, (x - .15) / .12) ** 2, "tidecloth", fringe="teal", fringe_long=.040, tufts=80, n=30, m=22)
    H.seat([-.215, -.195, -.14, -.05, .06, .15, .20, .225], [-.010, .026, .020, -.002, -.010, .004, .024, -.004], [.105, .135, .150, .138, .124, .118, .105, .080], "saddle", "tack", base=.022)
    H.girth(.135, .060, "tack", "teal"); H.girth(-.13, .045, "tack")
    # the collar: a broad band round the ruff with a ring on each side that carries the reins, and a grip on top
    c, n = np.array([.54, 0, 1.24]), np.array([.80, 0, .60]); n = n / np.linalg.norm(n); up = np.array([-n[2], 0, n[0]]); a = np.linspace(-math.pi * .5, math.pi * 1.5, 60); loop = [H.S.ray(c, up * math.sin(q) + np.array([0, 1.0, 0]) * math.cos(q))[0] for q in a]
    H.strap("collar", loop, .055, "tack", thick=.009, lift=.010, snap=False, away=c); H.strap("collar", loop, .016, "teal", thick=.004, lift=.021, snap=False, away=c)
    for k in np.linspace(0, 58, 15).astype(int)[:-1]:
        H.stud(loop[k], .010, lift=.021)
    for s in (1, -1):
        p, m = H.near(H.S.ray(c, up * .25 + np.array([0, s * 1.0, 0]))[0], .026); H.loop(p, .024, .0042, (0.2, s, 0), "bronze")
        H.strap("strap", [(.44, s * .13, 1.32), (.30, s * .15, 1.33), (.20, s * .12, 1.36)], .034, "tack"); H.strap("strap", [(.605, s * .01, 1.00), (.54, s * .13, 1.01), (.36, s * .20, .97), (.17, s * .19, .90)], .034, "tack")
        H.strap("strap", [(-.20, s * .13, 1.24), (-.40, s * .15, 1.18), (-.62, s * .12, 1.10), (-.735, s * .05, 1.10)], .024, "tack"); H.stud((.44, s * .19, .99), .016); H.stud((-.42, s * .16, 1.17), .013)
    p = H.near((.60, 0, 1.00), .012)[0]; H.loop(p + [.010, 0, -.012], .020, .0042, (1, 0, .2)); H.bell(p + [.016, 0, -.040], .021)
    H.tube([(.205, -.070, 1.345), (.225, -.062, 1.42), (.245, 0, 1.455), (.225, .062, 1.42), (.205, .070, 1.345)], .0115, "tack", "Loin", "grip", 9, 24)
    H.stirrups(x=.0, tall=.115)


def hair(b, F):
    from dress import smooth
    z = lambda P: P[:, 2]; head = b.region("Head", "Jaw"); ix = b.ix
    in_ = lambda W, *n: sum(W[:, i] for k, i in ix.items() if k.startswith(n)); saddle = lambda P: (P[:, 0] > -34) * (P[:, 0] < 31) * (P[:, 2] > 84)
    # ruff: long hair from the cheeks to the shoulders
    F.add("ruff", None, 1250, lambda P, N, W: (in_(W, "Neck") + .55 * in_(W, "Chest") * (P[:, 0] > 34)) * (1 - in_(W, "Head", "Jaw")) * (.35 + .65 * (N[:, 2] < .55)), lambda P, N: np.interp(P[:, 2], [85, 120, 150], [17, 15, 10]), 1.55, .28, .30, 7, .6, seed=2)
    F.add("ruff", None, 300, lambda P, N, W: in_(W, "Neck", "Chest") * (P[:, 0] > 26) * smooth(N[:, 2], .3, .8), lambda P, N: np.interp(P[:, 0], [28, 60, 85], [12, 13, 8]), 1.4, .38, .20, 6, .6, seed=3)
    F.add("cheek", None, 190, lambda P, N, W: in_(W, "Head", "Jaw", "Neck3") * (np.abs(N[:, 1]) > .30) * smooth(-HEAD.split(P)[1], -2, 5) * (HEAD.split(P)[0] < 13) * (HEAD.split(P)[0] > -6), lambda P, N: np.interp(-HEAD.split(P)[1], [-3, 6], [5, 11]), 1.3, .34, .25, 6, .4, seed=4)
    F.add("bib", None, 380, lambda P, N, W: in_(W, "Neck", "Chest") * (P[:, 0] > 44) * smooth(N[:, 0] - N[:, 2] * .5, .4, .9), 15, 1.5, .24, .40, 7, .5, seed=5)
    # body coat, lying close
    F.add("coat", None, 520, lambda P, N, W: in_(W, "Pelvis", "Loin", "Femur") * smooth(N[:, 2], .15, .75) * ~saddle(P), 9, 1.4, .14, .10, 5, .25, seed=6, every=4)
    F.add("coat", None, 760, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest", "Femur", "Scapula", "Humerus", "Tibia") * smooth(-N[:, 2], -.5, .3) * ~saddle(P) * (P[:, 2] > 60), 8.5, 1.4, .13, .16, 5, .25, seed=7, every=4)
    F.add("belly", None, 230, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest") * smooth(-N[:, 2], .35, .8), 8.5, 1.6, .28, .30, 5, .4, seed=8, every=4)
    # breeches behind the thighs and feathers behind the fore legs
    F.add("breech", None, 260, lambda P, N, W: in_(W, "Femur", "Tibia", "Pelvis") * smooth(-N[:, 0], .35, .8) * (P[:, 2] > 50) * (P[:, 0] < -52), 12, 1.5, .28, .45, 6, .4, seed=9)
    F.add("feather", None, 150, lambda P, N, W: in_(W, "Radius", "Humerus") * smooth(-N[:, 0], .3, .8) * (P[:, 2] > 34), 6.5, 1.1, .26, .45, 5, .3, seed=10, every=4)
    # inside of the ears
    rng = np.random.default_rng(11); c = chain(b.rest)
    for s in (1, -1):
        k = 16; o = HEAD(5.5, 7.4, s * 7.8) + np.stack([rng.uniform(.5, 2.4, k), rng.uniform(-3, 3, k), rng.uniform(1.0, 6, k)], 1); way = np.stack([rng.uniform(-.1, .4, k), rng.normal(0, .25, k), np.ones(k)], 1); L = o[:, None] + way[:, None] / np.linalg.norm(way, axis=1)[:, None, None] * np.linspace(0, 1, 5)[None, :, None] * rng.uniform(6, 10, k)[:, None, None]; w = np.zeros(len(b.names)); w[ix["EarL" if s > 0 else "EarR"]] = 1; F.put("tufts", "whitefur", tufts(L, .013, .002, np.tile([1.0, s * .5, 0], (k, 1)), rng, shade=(.5, .85)), [w] * k, 3)
    # the brush
    for k, mat, seed, lo, hi, light in ((520, "greyfur", 12, 0, .92, 1.0), (340, "silverfur", 13, .05, .80, .62), (120, "blackfur", 14, .74, .95, 1.0)):
        rng = np.random.default_rng(seed); u = rng.uniform(lo, hi, k); a = rng.uniform(0, 2 * math.pi, k) if mat != "silverfur" else rng.uniform(-2.2, 2.2, k); o = along(c, u); d = along(c, u + .02) - along(c, u - .02); d /= np.linalg.norm(d, axis=1, keepdims=True); x = np.cross(d, [0, 1.0, 0]); x /= np.linalg.norm(x, axis=1, keepdims=True); y = np.cross(d, x); q = x * np.cos(a)[:, None] + y * np.sin(a)[:, None]; r = np.interp(u, [0, .15, .45, .75, .95], [3.0, 4.0, 5.8, 5.0, 2.0]); L = rng.uniform(11, 18, k) * np.interp(u, [0, .2, .8, 1], [.6, 1, 1, .8]); n = 7; t = np.linspace(0, 1, n)
        line = o[:, None] + q[:, None] * (r[:, None, None] * .7 + (L[:, None] * (.42 * t - .16 * t * t))[..., None]) + d[:, None] * (L[:, None] * t * .92)[..., None]; line[:, :, 1] += (rng.normal(0, .9, k)[:, None] * t ** 2); W = [tail(b, np.clip(ui + t.repeat(3) * li / 90 * .8, 0, 1)) for ui, li in zip(u, L)]; F.put("brush", mat, tufts(line, .017 if mat != "blackfur" else .015, .005, q, rng, shade=(.62 * light, light)), W, 3)
