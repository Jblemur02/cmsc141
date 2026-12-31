"""Slate: a cliff ram in a fleece that has never been shorn, with horns that go round once and more."""
import math
import numpy as np
from beast import Head, antler, ear, eye, hoof, lids, shank, tufts
from sculpt import Ball, Line, Loft

NAME, SET, COAT, TRIANGLES, LEVELS = "Slate", "Ram", "ramcoat", 27000, (1.0, .24, .07)
BOX = ((-98, 0, 2), (126, 40, 194)); HEAD = Head((81, 0, 171), (.770, 0, -.638)); NOSE = 45; JAW = (11, 26, (2.8, 6.0)); DOCK = 1.0; TOE = (6, 0, -6); MIDDLE = (0, 0, 1.06)
VIEW, CLOSE = (.10, .98, 7.2), 4.2
HAIR = dict(hair=(.42, 3.6), tuft=(2.2, 7.0), depth=1.2, rough=(.66, .22))


def sculpt(c, r):
    c.add(Loft([(-89, 0, 113, 9, 9, 14), (-80, 0, 112, 16, 16, 22), (-66, 0, 110, 21, 20, 28), (-48, 0, 108, 24, 21.5, 29), (-30, 0, 106.5, 25, 22.5, 29.5), (-10, 0, 105.5, 25.6, 24, 30.5), (10, 0, 105, 25, 25, 32), (28, 0, 106, 23, 26, 32), (42, 0, 107.5, 19.5, 25, 30), (54, 0, 107, 15, 20, 25), (63, 0, 104, 10, 13, 17), (69, 0, 101, 6, 8, 11)]), 1)
    c.add(Loft([(38, 0, 113, 17.5, 20, 26), (50, 0, 124, 15.6, 18, 23), (61, 0, 138, 13.4, 15.5, 19.5), (71, 0, 151, 11.4, 13, 15.5), (79, 0, 163, 9.6, 10.5, 12), (84, 0, 169, 8, 8, 9)], (-.80, 0, .60)), 9)
    c.add(Ball((-58, 11, 119), (22, 11, 12), (1, .08, 0)), 9).add(Ball((14, 14, 121), (18, 7, 12), (.7, 0, -.7)), 7).add(Ball((58, 9, 92), (10, 10, 14), (1, .25, .1)), 8)
    c.add(Ball((40, 20, 104), (21, 8, 13), (.70, .08, -.70)), 6).add(Ball((34, 21, 88), (16, 7, 11), (.8, 0, .55)), 6).add(Ball((-72, 14, 102), (9, 9, 20), (1, 0, .16)), 7).add(Ball((-45, 21, 88), (9, 7, 14), (1, 0, -.3)), 7)
    c.add(Line([(-80, 0, 121), (-88, 0, 118), (-93, 0, 110)], [6, 5, 3.6]), 5)
    shank(c, r, 1.0, 1.08, 1.05); c.soften(1.0); face(c); c.soften(.42)


def face(c):
    q = HEAD
    c.add(Loft(q.rows([(-4, 0, 7.0, 6, 8), (3, 0, 9.8, 8.8, 11), (10, 0, 10.8, 9.8, 13), (17, 0, 10.0, 10.2, 12.4), (24, 0, 8.4, 9.8, 10.4), (31, -.5, 7.1, 8.4, 8.4), (37, -1.4, 6.4, 6.6, 7.0), (41.5, -2.4, 5.8, 5.0, 5.8), (44.5, -3.2, 4.2, 3.4, 4.0), (46, -3.6, 2.4, 2.2, 2.6)]), q.out), 5)
    c.add(Ball(q(12, -6, 6.4), (10, 3.8, 8), q.along, q.out), 3.5).add(Ball(q(13.2, 6.0, 7.4), (6.4, 2.4, 3.0), q.along, q.out), 4.0).add(Ball(q(7, 8.0, 0), (9, 4.6, 7.5), q.along, q.out), 5.0)
    c.add(Ball(q(41.5, -1.0, 3.2), (4.4, 2.3, 2.6), q.along, q.out), 1.8).add(Ball(q(39.5, -7.8, 0), (5.0, 3.4, 2.4), q.along, q.out), 1.8); c.add(Line([q(5, 8.0, 4.4), q(4, 11, 5.4)], [5.0, 5.2]), 5)
    c.cut(Ball(q(15.6, 3.2, 9.4), (2.5, 2.0, 1.8), q.along, q.out), 1.0); c.groove(Line([q(19, 1.2, 8.8), q(23, -1.2, 7.8)], [.8, .3]), .6, 1.4)
    c.cut(Line([q(43.4, -.4, 1.6), q(41.6, .2, 3.4), q(39.8, .4, 4.9)], [.5, .7, .3]), .6).cut(Line([q(45.4, -4.4, 0), q(43.6, -3.4, 1.0), q(43.4, -1.6, 1.8)], [.25, .3, .3]), .5)
    c.cut(Line([q(45.2, -5.6, 0), q(42, -6.2, 3.4), q(37, -6.6, 5.4), q(31, -6.0, 6.6)], [.3, .32, .28, .2]), .5)


def near(P, at):
    return np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - at, axis=1, keepdims=True)


def colour(P, N, X, tuft, strand):
    from coat import noise
    from dress import smooth
    head, neck, leg = X[:, :1], X[:, 1:2], X[:, 2:3]; s, o = HEAD.split(P); s, o = s[:, None], o[:, None]; mix = lambda a, b, k: a * (1 - k) + b * k; n = tuft[:, None] - .5
    wool, grey, slate = np.array([.50, .435, .345]), np.array([.20, .18, .165]), np.array([.060, .058, .064]); big = noise(P, 17)[:, None]
    c = mix(np.broadcast_to(wool, P.shape), grey, np.clip(smooth(big + n * .5, .45, .85) * .55 + smooth(-P[:, 2:3] + n * 20, -98, -66) * .35, 0, 1)); c = mix(c, wool * np.array([.70, .60, .46]), smooth(-N[:, 2:3], .2, .8) * .6)
    c = mix(c, slate, leg * (1 - smooth(P[:, 2:3] + n * 12, 40, 66))); face = head * smooth(s + n * 3, 1.0, 7.0); c = mix(c, slate * 1.15, face); c = mix(c, slate * 2.6, face * smooth(s, 33, 40) * .75); c = mix(c, slate * 2.2, face * smooth(o, 5.5, 9) * .4)
    c = mix(c, slate * 2.8, (1 - smooth(near(P, HEAD(15.6, 3.2, 9.4)), 3.0, 5.2)) * .6); c = mix(c, np.array([.016, .014, .014]), 1 - smooth(near(P, HEAD(15.6, 3.2, 9.4)), 2.2, 3.4)); return mix(c, np.array([.030, .024, .024]), head * smooth(s, 42.6, 44.2) * .9)


def extras(b):
    from dress import Piece, outward
    from bracken import _ball
    out = []; q = HEAD
    for s in (1, -1):
        look = q.along * .30 + np.array([0, s * .94, .10]); at = q(15.4, 3.0, s * 9.3); out += eye(at, 2.65, look, "rameye", pupil=.62, slot=(.42, 1.30)) + lids(at, 2.65, look, q.out, tilt=s * .06, high=.60, low=.56, wide=1.02)
        v, f = ear(q(5.5, 1.5, s * 9.0), (-.34, s * 1.0, -.22), (.72, s * .20, -.30), 3.6, 14.5, open_=1.1, flat=.8, tip=2.6); out.append((Piece("ear", v / 100, f, "greywool"), "EarL" if s > 0 else "EarR", .5))
        # the horn: up out of the brow, back, down behind the ear, forward past the cheek and up again
        n = 150; u = np.linspace(0, 1, n); a = np.radians(52 + 405 * u); R = 17.0 * (1 - .30 * u) * np.interp(u, [0, .08, 1], [.93, 1, 1]); o = q(4.2, 10.5, 5.0); c = o - np.array([math.cos(a[0]) * R[0], 0, math.sin(a[0]) * R[0] * .96]); line = np.stack([c[0] + np.cos(a) * R + 3.0 * u, s * (5.0 + 21 * u ** .92), c[2] + np.sin(a) * R * .96 - 1.5 * u], 1)
        rib = 27 * u ** .9; wave = 1 + .085 * np.abs(np.sin(math.pi * rib)) ** .5 - .05; thick = np.interp(u, [0, .05, .35, .70, .92, 1], [5.6, 6.0, 5.4, 3.7, 1.7, .5]) * wave; p, bone, shade = antler(line, thick, n, "ramhorn", 14, rough=.012, seed=3); p.uv = [x * [1.4, 1.6] for x in p.uv]; g = np.repeat(.62 + .38 * np.abs(np.sin(math.pi * rib)) ** .6, 14); shade = shade * np.r_[g, np.full(len(shade) - len(g), .8)] * 1.12; out.append((p, "Head", np.clip(shade, 0, 1)))
        L = "L" if s > 0 else "R"
        for x, y, bone in ((46, 15, "Hoof"), (-55, 15, "Hind")):
            for v, f in hoof((x + 1.5, s * y), 6.4, 5.6, 8.0, splay=.16):
                out.append((outward(Piece("hoof", v, f, "hoofhorn")), bone + L, 1.0))
            for d in (3.0, -3.0):
                out.append((outward(Piece("dew", *_ball((x - 10.0, s * y + d, 14.5), (1.5, 1.3, 2.0)), "hoofhorn")), ("Pastern" if x > 0 else "Ankle") + L, 1.0))
    return out


def harness(H, r):
    H.cloth(-.34, .26, lambda x: .44, "canvas", lift=.045, fringe=None, n=30, m=20); H.cloth(-.29, .22, lambda x: .36, "blanket", lift=.055, fringe="brown", fringe_long=.035, tufts=80, n=30, m=20)
    H.seat([-.245, -.225, -.17, -.06, .06, .15, .20, .225], [.000, .046, .034, .000, -.012, .010, .050, .010], [.120, .160, .175, .160, .145, .138, .125, .095], "saddle", "tack", base=.062); H.stirrups(x=.03, tall=.12, metal="iron")
    H.girth(.10, .070, "tack", lift=.030); H.girth(-.16, .055, "tack", lift=.030)
    H.tube([(.205, -.085, 1.36), (.225, -.075, 1.465), (.240, 0, 1.505), (.225, .075, 1.465), (.205, .085, 1.36)], .0135, "iron", "Loin", "grip", 10, 24)
    for s in (1, -1):
        H.strap("strap", [(.20, s * .19, 1.26), (.42, s * .22, 1.16), (.58, s * .13, 1.06), (.68, 0, 1.00)], .045, "tack", thick=.010, lift=.035); H.strap("strap", [(-.24, s * .19, 1.24), (-.50, s * .22, 1.18), (-.74, s * .16, 1.12), (-.89, 0, 1.10)], .040, "tack", thick=.009, lift=.035)
        H.loop(H.near((.42, s * .22, 1.16), .05)[0], .026, .0055, (0, 1, .1), "iron"); q = lambda a, u, y: HEAD(a, u, s * y) / 100
        # a rope coiled on each side: she is a cliff animal and so is her rider
        p, n = H.near((-.30, s * .24, 1.04), .085); from beast import frame; X, Y, _ = frame(np.array([0, s, .15]) / math.hypot(1, .15)); t = np.linspace(0, 2 * math.pi * 4.75, 130); w = np.sin(t * .23) * .012
        H.tube(p + (X * np.cos(t)[:, None] * (.088 + w)[:, None] + Y * np.sin(t)[:, None] * (.105 + w)[:, None]) + np.outer(np.sin(t * .9) * .012, [0, s, 0]), .0085, "ropework", "coat", "bedroll", 7); H.strap("strap", [(-.30, s * .20, 1.27), (-.30, s * .24, 1.10)], .028, "tack", lift=.060)
        H.strap("halter", [q(6, -7, 8), q(16, -8, 8), q(25, -6, 8), q(31, -4, 7)], .016, "tack", "Head", .006, away=HEAD(18, -2) / 100)
    c = HEAD(31, -.5) / 100; H.strap("halter", H.around(c, HEAD.out), .020, "tack", "Head", .007, away=c, snap=False)
    for s in (1, -1):
        H.loop(H.near(HEAD(31, -4, s * 7) / 100, .012)[0], .017, .004, (.1, 1, .1), "iron", "Head")
    p = H.near((.665, 0, .97), .055)[0]; H.bell(p + [.01, 0, -.02], .036)


def hair(b, F):
    from dress import smooth
    ix = b.ix; in_ = lambda W, *n: sum(W[:, i] for k, i in ix.items() if k.startswith(n)); H = lambda P: HEAD.split(P); under = lambda P: (P[:, 0] > -36) * (P[:, 0] < 28) * (P[:, 2] > 96); manes = np.array([b.rest[f"Mane{i}"] for i in range(1, 5)])

    def hang(line, w):
        n = len(line); u = np.linspace(0, 1, n); front = np.clip((line[0, 0] - np.interp(line[0, 2], [98, 118, 134, 150, 165], [44, 47, 60, 71, 80])) / 14, 0, 1); k = np.repeat(np.clip(u * 1.1 - .12, 0, .85) * front, 3)[:, None]; pos = np.interp(line[:, 2], manes[:, 2], np.arange(4)); i = np.minimum(pos.astype(int), 2); f = pos - i; m = np.zeros((n, len(w))); r = np.arange(n); m[r, [ix[f"Mane{x + 1}"] for x in i]] = 1 - f; m[r, [ix[f"Mane{x + 2}"] for x in i]] += f; return np.repeat(m, 3, 0) * k + w * (1 - k)

    wool = dict(wave=1.5, thick=.006, taper=(.75, 1.0, .85, .22))
    F.add("wool", None, 1500, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest", "Femur", "Scapula", "Humerus", "Tail", "Tibia") * ~under(P) * (P[:, 2] > 66) * (N[:, 2] > -.6), lambda P, N: np.interp(P[:, 2], [66, 95, 125], [15, 14, 9]), 2.1, .20, .42, 7, .8, seed=2, **wool)
    F.add("skirt", None, 620, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest", "Femur", "Humerus", "Tibia") * (P[:, 2] < 104) * (P[:, 2] > 62) * (N[:, 2] > -.95) * (np.abs(P[:, 1]) > 5), 19, 2.0, .14, .60, 8, 1.0, seed=3, **wool)
    F.add("ruff", None, 760, lambda P, N, W: in_(W, "Neck", "Chest") * (P[:, 0] > 38) * (1 - in_(W, "Head", "Jaw")), lambda P, N: np.interp(P[:, 2], [90, 125, 165], [22, 19, 11]) * np.interp(N[:, 0], [-.6, .4], [.65, 1]), 2.0, .20, .50, 8, 1.0, seed=4, carry=hang, **wool)
    F.add("poll", "wool", 230, lambda P, N, W: in_(W, "Head", "Neck3") * (H(P)[0] < 11.5 - .10 * P[:, 1] ** 2) * (H(P)[0] > -8) * smooth(H(P)[1], 1, 6), 6.2, 1.7, .34, .3, 6, .8, seed=5, shade=(.42, .72), **wool); F.add("beard", "greywool", 90, lambda P, N, W: in_(W, "Head", "Jaw") * smooth(-H(P)[1], 5, 8.5) * (H(P)[0] > 8) * (H(P)[0] < 38), lambda P, N: np.interp(H(P)[0], [8, 36], [10, 16]), 1.3, .15, .6, 7, .6, seed=6, shade=(.35, .75))
    F.add("knee", None, 260, lambda P, N, W: in_(W, "Radius", "Shank", "Tibia", "Humerus") * (P[:, 2] > 42) * (P[:, 2] < 80), 10, 1.7, .16, .5, 6, .7, seed=7, every=4, **wool); F.add("fetlock", "greywool", 110, lambda P, N, W: in_(W, "Cannon", "Pastern", "Shank", "Ankle") * smooth(-N[:, 0], -.1, .5) * (P[:, 2] > 15) * (P[:, 2] < 30), 8, 1.2, .2, .55, 5, .4, seed=8, every=4, shade=(.25, .5))
