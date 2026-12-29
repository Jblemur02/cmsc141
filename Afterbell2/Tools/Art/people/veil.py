"""Veil: a dusk lynx with ear tufts, long hind legs and feet made for snow. Her harness is wrapped in cloth, so that nothing on it rings."""
import math
import numpy as np
from beast import Head, ear, eye, lids, tufts
from sculpt import Ball, Line, Loft

NAME, SET, COAT, TRIANGLES, LEVELS = "Veil", "Lynx", "lynxcoat", 34000, (1.0, .32, .10)
BOX = ((-94, 0, 2), (120, 34, 184)); HEAD = Head((74, 0, 162), (.945, 0, -.327)); NOSE = 31; JAW = (11, 22, (4.6, 7.6)); DOCK = 1.0; TOE = (9, 0, -3); MIDDLE = (0, 0, 1.03)
VIEW, CLOSE = (.12, .90, 6.0), 3.2
HAIR = dict(hair=(.28, 4.2), tuft=(1.5, 7.0), depth=.9, rough=(.62, .22))


def sculpt(c, r):
    c.add(Loft([(-76, 0, 118, 6, 7, 10), (-67, 0, 117, 12, 12, 17), (-54, 0, 114, 15, 16, 21), (-38, 0, 110.5, 14.8, 17, 19), (-22, 0, 107, 14.6, 18.5, 17.5), (-5, 0, 104.5, 15.8, 20.5, 20), (12, 0, 103.5, 17, 22.5, 23.5), (26, 0, 104, 16.8, 24, 26), (38, 0, 106, 15, 22, 25), (48, 0, 108.5, 12.5, 17, 20), (56, 0, 109, 8, 11, 13)]), 1)
    c.add(Loft([(34, 0, 111, 13.8, 17, 22), (46, 0, 119, 13.0, 16, 21), (57, 0, 130, 12.2, 15, 19), (67, 0, 142, 11.4, 13.5, 16), (75, 0, 152, 10.4, 11.5, 13), (81, 0, 157, 9, 9, 10)], (-.75, 0, .66)), 9)
    c.add(Ball((-55, 8, 119), (21, 9.5, 12), (1, .05, .02)), 8).add(Ball((13, 12, 118), (16, 5.5, 11), (.8, 0, -.6)), 7).add(Ball((50, 7, 94), (9, 8, 13), (1, .2, .1)), 8)
    c.add(Line([(-70, 0, 122), (-78, 0, 118), (-84, 0, 107), (-86.5, 0, 98)], [5.6, 4.6, 4.2, 3.6]), 5)
    # fore leg: heavy, straight, a little turned in
    c.add(Ball((38, 14.5, 101), (18, 6.8, 12), (.72, .10, -.68)), 6).add(Ball((37, 17, 84), (13.5, 6.4, 9.5), (.75, 0, .6)), 5)
    c.add(Loft([(40, 15.5, 95, 6.8, 9, 10), (35.5, 16.2, 83, 6.9, 8.6, 9.4), (31.5, 15.9, 71, 6.4, 7.2, 8.0), (31.5, 15.2, 59, 5.4, 5.9, 6.4), (32, 14.6, 47, 4.8, 5.1, 5.3), (32.6, 14.2, 37, 4.5, 4.7, 4.9), (33.2, 13.8, 29, 4.7, 4.9, 5.0), (34.6, 13.3, 21, 4.5, 4.5, 4.9), (36.6, 13, 13.5, 4.8, 4.5, 4.8), (38.8, 13, 9, 5.4, 4.8, 5.0)], (1, 0, 0)), 4)
    c.add(Ball((25.5, 15.6, 68), (4.5, 3.8, 5)), 4); paw(c, 44.5, 13)
    # hind leg: longer than the fore leg, a great thigh
    c.add(Loft([(-51, 11, 114, 10.5, 16, 16), (-47, 14, 99, 11, 18, 16), (-41, 16.5, 87, 9.8, 15, 13.5), (-41, 17, 76, 7.8, 10.5, 10), (-48.5, 16, 64, 6.0, 7.2, 7.2), (-56, 14.8, 53, 5.0, 5.6, 5.8), (-61.5, 13.9, 43.5, 4.7, 4.7, 5.6), (-62, 13.3, 34, 4.3, 4.3, 4.9), (-60.4, 12.7, 22, 4.2, 4.1, 4.6), (-57.8, 12.2, 13, 4.7, 4.3, 4.6), (-55, 12, 9, 5.3, 4.8, 5.0)], (1, 0, 0)), 5)
    c.add(Ball((-54, 16, 101), (11, 7.4, 20), (1, 0, .2)), 8).add(Ball((-35, 16.5, 84), (7.4, 6.4, 9)), 6); c.add(Line([(-55, 16, 75), (-63, 14.8, 56), (-67.5, 14, 46)], [3.2, 2.2, 2.8]), 2.4)
    c.groove(Line([(-57, 19.4, 73), (-61.5, 17.4, 58), (-63, 16, 49)], .5), 1.2, 1.6); paw(c, -49.5, 12)
    c.soften(1.0); face(c); c.soften(.42)


def paw(c, x, y):
    c.add(Ball((x - 2.5, y, 6.0), (9.0, 7.2, 5.3)), 3)
    for dy, dx, h in ((-6.1, 2.6, 3.9), (-2.15, 6.2, 4.3), (2.15, 6.2, 4.3), (6.1, 2.6, 3.9)):
        c.add(Ball((x + dx, y + dy, h), (5.4, 2.9, 3.7), (1, dy * .03, 0)), 1.5)
    for dy in (-4.1, 0, 4.1):
        c.groove(Line([(x + 1, y + dy, 9.0), (x + 7, y + dy * 1.05, 7.8), (x + 11, y + dy * 1.1, 3)], .25), .9, .9)


def face(c):
    """A cat's: a round skull that falls away between the eyes, both eyes looking ahead, and a short square muzzle."""
    q = HEAD
    c.add(Loft(q.rows([(-5, 0, 8.4, 6.8, 8), (1, 0, 12.2, 9.4, 11), (7, 0, 14.4, 10.6, 12.8), (12.5, -.2, 14.0, 10.2, 12.6), (16.5, -.9, 12.0, 8.4, 11.8), (19.6, -2.2, 9.2, 6.2, 10.6), (22.6, -3.4, 7.4, 4.8, 9.4), (26, -4.2, 6.6, 4.1, 8.2), (28.6, -4.6, 5.8, 3.3, 6.8), (30.4, -5.0, 4.0, 2.4, 4.6)]), q.out), 4)
    c.add(Ball(q(11, -5.5, 10.4), (7.4, 5.4, 7.2), q.along, q.out), 4).add(Ball(q(15.6, 6.0, 5.6), (4.4, 2.9, 3.4), q.along * .8 - q.out * .5, q.out), 2.2)
    c.add(Line([q(17.5, 2.6, 0), q(22, .4, 0), q(28.6, -1.6, 0)], [3.4, 3.0, 2.9]), 1.8)
    c.add(Ball(q(26.2, -6.8, 4.3), (4.7, 4.1, 4.6), q.along, q.out), 1.5).add(Ball(q(24.8, -11.6, 0), (4.6, 3.6, 3.4), q.along, q.out), 2.0)
    c.cut(Ball(q(19.4, 1.4, 6.9), (2.9, 2.7, 3.0), q.along, q.out), 1.2); c.groove(Line([q(31, -5.8, 0), q(30.4, -8.8, 0)], .3), .6, .9).cut(Line([q(*p) for p in LIP], [.24, .26, .24, .16]), .45)


LIP = ((30.0, -9.1, 0), (28.4, -10.0, 2.8), (25.0, -10.8, 5.4), (20.5, -9.6, 7.8)); EYE = (18.0, 1.6, 6.6); BALL = 2.95


def near(P, at):
    return np.linalg.norm(P * [1, 0, 1] + np.abs(P) * [0, 1, 0] - at, axis=1, keepdims=True)


def colour(P, N, X, tuft, strand):
    from dress import smooth
    from scipy.spatial import cKDTree
    head, neck, leg, tl = X[:, :1], X[:, 1:2], X[:, 2:3], X[:, 3:4]; s, o = HEAD.split(P); s, o = s[:, None], o[:, None]; back = N[:, 2:3]; mix = lambda a, b, k: a * (1 - k) + b * k; n = tuft[:, None] - .5; y = np.abs(P[:, 1:2])
    dusk, dark, pale = np.array([.245, .185, .150]), np.array([.040, .031, .033]), np.array([.56, .49, .43])
    c = mix(np.broadcast_to(dusk, P.shape), dusk * np.array([.58, .57, .66]), smooth(back + n * .9, .25, .95)); c = mix(c, pale, smooth(-back - n * .5, .15, .8) * (1 - leg * .6)); c = mix(c, pale * .95, neck * smooth(P[:, :1] - .55 * P[:, 2:3] + n * 9, -30, -10) * .85)
    # spots: every one its own size, longer along the hair; bars on the legs and streaks along the spine
    rng = np.random.default_rng(21); t = P[rng.choice(len(P), min(len(P), 9000), replace=False)]; keep = np.empty((0, 3)); r = np.interp(t[:, 2], [5, 60, 110], [4.6, 6.0, 7.2])
    for p, w in zip(t, r):
        if not len(keep) or np.min(((keep - p) ** 2).sum(1)) > w * w:
            keep = np.vstack([keep, p])
    way = np.array([1.0, .8, .62]); warp = np.stack([_noise(P + 9 * k, 3.4) for k in range(3)], 1) - .5; d, i = cKDTree(keep * way).query((P + warp * 2.6) * way); size = rng.uniform(1.25, 2.35, len(keep))[i] * np.interp(P[:, 2], [5, 50, 110], [.62, .85, 1.0]); spot = (1 - smooth((d - size)[:, None] + n * .7, -.35, .45)) * (1 - smooth(-back, .35, .8)) * (1 - head * .75) * (1 - neck * .45)
    c = mix(c, dark, spot * .88)
    c = mix(c, dark * 1.4, smooth(back, .8, .97) * smooth(-np.abs(y - 2.6 - 1.2 * np.sin(P[:, :1] * .21)) + n * 1.4, -1.0, -.1) * (1 - head) * (P[:, :1] < 60) * .8)
    # the mask: pale round the eyes and the muzzle, two dark lines down the cheek, a dark M on the brow
    c = mix(c, dusk * .95, head * .7); c = mix(c, pale * 1.1, head * smooth(-o + n * 2.5, 4.0, 9)); c = mix(c, pale * 1.2, head * smooth(s, 21.5, 24.5) * smooth(-o + y * .4, 1.0, 4.4)); e = HEAD(*EYE); c = mix(c, pale * 1.35, (1 - smooth(near(P, e), 4.9, 7.2)) * .8 * head); c = mix(c, dark * .6, 1 - smooth(near(P, e), 3.4, 4.5))
    # stripes, measured on the skin: seen from the side for the cheeks, from above for the brow
    for side, a, b, w in ((0, (18.6, -1.6), (5, -4.6), 1.0), (0, (18.8, -5.2), (6, -9.8), .95), (0, (21.4, .3), (25.2, -2.6), .6), (1, (17.2, 5.2), (3, 8.0), .8), (1, (16.8, 1.8), (3, 2.9), .75)):
        a, b = np.array(a), np.array(b); q = np.hstack([s, y if side else o]); u = np.clip(((q - a) @ (b - a)) / ((b - a) @ (b - a)), 0, 1); d = np.linalg.norm(q - a - u[:, None] * (b - a), axis=1, keepdims=True); c = mix(c, dark, head * (1 - smooth(d + n * .7, w * .55, w * 1.6)) * (smooth(o, 4.0, 5.6) if side else smooth(y, 3.4, 5.0) * (1 - smooth(o, 4.5, 6.0))) * .85)
    for a, b in zip(LIP, LIP[1:]):
        a, b = HEAD(*a), HEAD(*b); q = P * [1, 0, 1] + np.abs(P) * [0, 1, 0]; u = np.clip(((q - a) @ (b - a)) / ((b - a) @ (b - a)), 0, 1); d = np.linalg.norm(q - a - u[:, None] * (b - a), axis=1, keepdims=True); c = mix(c, dark, head * (1 - smooth(d, .5, 1.2)) * .85)
    c = mix(c, dark * .8, head * (1 - smooth(near(P, HEAD(30.4, -4.2, 0)), 2.6, 4.2)) * .8); tip = smooth(-(P[:, 2:3]) + n * 3, -107, -102) * tl; return mix(c, dark * .55, np.clip(tip * 1.2, 0, 1))


def _noise(p, cell):
    from coat import noise
    return noise(p, cell)


def extras(b):
    from dress import Piece, Tailor, join, outward
    out = []; q = HEAD; rng = np.random.default_rng(5); ball = lambda a, r, x=(1, 0, 0), z=(0, 0, 1): (lambda k: (k[0] / 100, k[1]))(Tailor.ball(None, np.asarray(a, float), np.asarray(r, float), 18, 12, [np.asarray(x, float), np.cross(z, x), np.asarray(z, float)]))
    out.append((join("nose", [ball(q(30.4, -3.0), (1.8, 3.7, 1.5), q.along, q.out), ball(q(30.9, -4.4), (1.6, 2.5, 1.8), q.along, q.out), ball(q(31.0, -5.6), (1.2, 1.2, 1.5), q.along, q.out)], "pinknose"), "Head", 1.0))
    for s in (1, -1):
        look = q.along * .90 + np.array([0, s * .42, .16]); at = q(EYE[0], EYE[1], s * EYE[2]); out += eye(at, BALL, look, "lynxeye", pupil=.42, slot=(.72, 1.25)) + lids(at, BALL, look, q.out, tilt=s * .42, high=.47, low=.45, wide=1.16)
        v, f = ear(q(3.0, 6.4, s * 8.6), (-.14, s * .46, 1), (.86, s * .50, .05), 7.4, 17.5, open_=1.0, flat=.62, outline=([0, .12, .35, .65, .9, 1], [.92, 1.0, .80, .46, .15, .03]), n=20); out.append((Piece("ear", v / 100, f, "duskfur"), "EarL" if s > 0 else "EarR", .9))
        for x, y, bone in ((44.5, 13, "Hoof"), (-49.5, 12, "Hind")):
            pads = []; L = "L" if s > 0 else "R"; claws = []
            for dy, dx, h in ((-6.1, 7.4, 2.4), (-2.15, 11.0, 2.7), (2.15, 11.0, 2.7), (6.1, 7.4, 2.4)):
                a = np.array([x + dx - .2, s * y + dy, h]); claws.append(Tailor.tube(None, np.array([a, a + [.8, 0, -.2], a + [1.3, 0, -.9], a + [1.5, 0, -1.6]]) / 100, np.array([.0055, .0048, .003, .0007]), 6)); pads.append(ball((x + dx - 3.6, s * y + dy, .95), (2.8, 2.0, 1.0)))
            pads.append(ball((x - 3.5, s * y, 1.2), (4.6, 4.6, 1.3))); out.append((outward(join("claws", claws, "hoofhorn")), bone + L, 1.0)); out.append((join("pads", pads, "pad"), bone + L, 1.0))
        whisk = []
        for i in range(9):
            a = q(26.2 + rng.uniform(-1.5, 2.0), -5.6 - (i % 3) * 1.3, s * 7.4); d = q.along * rng.uniform(-.35, .25) + np.array([0, s, rng.uniform(-.25, .12)]); d /= np.linalg.norm(d); L = rng.uniform(9, 14); whisk.append(Tailor.tube(None, np.array([a + d * L * t + np.array([-1.0, 0, -1.2]) * (t * t * 2.0) for t in np.linspace(0, 1, 6)]) / 100, np.array([.0007, .0007, .0006, .0005, .0004, .0002]), 3))
        out.append((outward(join("whiskers", whisk, "ivory")), "Head", 1.0))
    return out


def harness(H, r):
    H.cloth(-.30, .27, lambda x: .46 - .11 * max(0, (-.14 - x) / .16) ** 2 - .10 * max(0, (x - .15) / .12) ** 2, "duskcloth", fringe="ink", fringe_long=.030, tufts=80, n=30, m=22)
    H.seat([-.215, -.195, -.14, -.05, .06, .15, .20, .225], [-.012, .022, .016, -.006, -.014, .000, .022, -.006], [.105, .135, .150, .138, .124, .118, .105, .080], "blackleather", "ink", nails=None, base=.022); H.girth(.13, .058, "blackleather", "ink"); H.girth(-.13, .042, "blackleather")
    c, n = np.array([.50, 0, 1.21]), np.array([.80, 0, .60]); up = np.array([-n[2], 0, n[0]]); a = np.linspace(-math.pi * .5, math.pi * 1.5, 60); loop = [H.S.ray(c, up * math.sin(q) + np.array([0, 1.0, 0]) * math.cos(q))[0] for q in a]
    H.strap("collar", loop, .060, "ink", thick=.012, lift=.010, snap=False, away=c); H.strap("collar", loop, .018, "blackleather", thick=.004, lift=.024, snap=False, away=c)
    for s in (1, -1):
        p, m = H.near(H.S.ray(c, up * .25 + np.array([0, s * 1.0, 0]))[0], .026); H.loop(p, .023, .0055, (.2, s, 0), "ink")
        H.strap("strap", [(.42, s * .13, 1.29), (.29, s * .15, 1.30), (.20, s * .12, 1.33)], .034, "blackleather"); H.strap("strap", [(.575, s * .01, .98), (.50, s * .13, .98), (.34, s * .19, .95), (.16, s * .18, .89)], .034, "blackleather")
        H.strap("wrap", [(-.20, s * .13, 1.25), (-.38, s * .15, 1.23), (-.58, s * .12, 1.20), (-.70, s * .05, 1.21)], .024, "blackleather")
    H.tassel(H.near((.575, 0, .98), .02)[0], .085, "ink", count=16, wide=.8, bead=None)
    H.tube([(.205, -.066, 1.325), (.222, -.058, 1.40), (.240, 0, 1.432), (.222, .058, 1.40), (.205, .066, 1.325)], .0120, "ink", "Loin", "grip", 9, 24); H.stirrups("blackleather", "blackleather", x=.0, tall=.115)


def hair(b, F):
    from dress import smooth
    ix = b.ix; in_ = lambda W, *n: sum(W[:, i] for k, i in ix.items() if k.startswith(n)); saddle = lambda P: (P[:, 0] > -34) * (P[:, 0] < 31) * (P[:, 2] > 82); H = lambda P: HEAD.split(P); manes = np.array([b.rest[f"Mane{i}"] for i in range(1, 5)])

    def hang(line, w):
        n = len(line); u = np.linspace(0, 1, n); front = np.clip((line[0, 0] - np.interp(line[0, 2], [96, 113, 129, 144, 157], [40, 46, 59, 69, 79])) / 14, 0, 1); k = np.repeat(np.clip(u - .15, 0, .7) * front, 3)[:, None]; pos = np.interp(line[:, 2], manes[:, 2], np.arange(4)); i = np.minimum(pos.astype(int), 2); f = pos - i; m = np.zeros((n, len(w))); r = np.arange(n); m[r, [ix[f"Mane{x + 1}"] for x in i]] = 1 - f; m[r, [ix[f"Mane{x + 2}"] for x in i]] += f; return np.repeat(m, 3, 0) * k + w * (1 - k)

    # the long cheek ruffs that make the face of a lynx
    ruff = lambda P, N, W: in_(W, "Head", "Jaw", "Neck3") * (np.abs(N[:, 1]) > .25) * smooth(-H(P)[1], -2, 4) * (H(P)[0] < 13) * (H(P)[0] > -5)
    F.add("ruff", None, 560, ruff, lambda P, N: np.interp(-H(P)[1], [-2, 9], [7, 16]), 1.75, .62, .20, 7, .5, seed=2, shade=(.66, 1.0)); F.add("ruff", "blackfur", 130, lambda P, N, W: ruff(P, N, W) * smooth(-H(P)[1], 4, 7), 15.5, 1.3, .62, .20, 7, .7, seed=3, shade=(.7, 1.0))
    F.add("poll", None, 150, lambda P, N, W: in_(W, "Head", "Neck3") * smooth(H(P)[1], 1, 5) * (H(P)[0] < 5) * (H(P)[0] > -9), 4.6, 1.1, .20, .1, 5, .3, seed=12, every=4)
    F.add("neck", None, 760, lambda P, N, W: in_(W, "Neck", "Chest") * (P[:, 0] > 34) * ((H(P)[0] < 15) | (P[:, 2] < 128)) * (1 - in_(W, "Head", "Jaw")), lambda P, N: np.interp(P[:, 2], [85, 120, 150], [7.5, 6.5, 5.5]), 1.25, .14, .18, 6, .4, seed=4, carry=hang)
    F.add("bib", None, 260, lambda P, N, W: in_(W, "Neck", "Chest") * (P[:, 0] > 42) * ((H(P)[0] < 15) | (P[:, 2] < 128)) * smooth(N[:, 0] - N[:, 2] * .5, .4, .9), 8.5, 1.4, .18, .32, 6, .5, seed=5, carry=hang)
    F.add("coat", None, 900, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest", "Femur", "Scapula", "Humerus", "Tibia") * ~saddle(P) * (P[:, 2] > 60) * (N[:, 2] > -.5), 5.6, 1.15, .11, .12, 5, .2, seed=6, every=4)
    F.add("belly", None, 300, lambda P, N, W: in_(W, "Pelvis", "Loin", "Chest") * smooth(-N[:, 2], .3, .8), 8.5, 1.5, .28, .32, 5, .4, seed=7, every=4); F.add("breech", None, 260, lambda P, N, W: in_(W, "Femur", "Tibia", "Pelvis") * smooth(-N[:, 0], .35, .8) * (P[:, 2] > 50) * (P[:, 0] < -46), 9.5, 1.4, .26, .42, 6, .4, seed=8)
    F.add("feather", None, 180, lambda P, N, W: in_(W, "Radius", "Cannon", "Humerus") * smooth(-N[:, 0], .3, .8) * (P[:, 2] > 20), 5.0, 1.1, .24, .4, 5, .3, seed=9, every=4); F.add("tail", None, 170, lambda P, N, W: in_(W, "Tail"), 6.5, 1.2, .28, .2, 5, .3, seed=10)
    rng = np.random.default_rng(11)
    for s in (1, -1):
        w = np.zeros(len(b.names)); w[ix["EarL" if s > 0 else "EarR"]] = 1; o = HEAD(3.0, 6.4, s * 8.6); up = np.array([-.14, s * .46, 1.0]); up /= np.linalg.norm(up); k = 34; a = o + up * rng.uniform(14.2, 17.0, k)[:, None] + rng.normal(0, .35, (k, 3)); d = up + rng.normal(0, .10, (k, 3)) + np.array([-.12, 0, 0]); d /= np.linalg.norm(d, axis=1, keepdims=True); t = np.linspace(0, 1, 6); line = a[:, None] + d[:, None] * (rng.uniform(7, 12, k)[:, None] * t)[..., None] + np.array([-1.0, s * .5, -.25]) * (t ** 2 * 2.4)[None, :, None]; F.put("tufts", "blackfur", tufts(line, .0075, .002, np.tile([.4, s * 1.0, 0], (k, 1)), rng, shade=(.8, 1.0)), [w] * k, 2)
        k = 26; a = o + np.stack([rng.uniform(.6, 2.4, k), rng.uniform(-3.6, 3.6, k), rng.uniform(.5, 5, k)], 1); d = np.stack([rng.uniform(-.1, .4, k), rng.normal(s * .2, .28, k), np.ones(k)], 1); d /= np.linalg.norm(d, axis=1, keepdims=True); line = a[:, None] + d[:, None] * (rng.uniform(6, 10, k)[:, None] * np.linspace(0, 1, 5))[..., None]; F.put("tufts", "whitefur", tufts(line, .010, .002, np.tile([1.0, s * .5, 0], (k, 1)), rng, shade=(.45, .75)), [w] * k)
