"""The Porcelain Regent: a six-armed giant of blue-painted porcelain over dark steel, cracked and glowing violet. Each pair of forearms can come off at the elbow."""
import math
import numpy as np
import dress, person
from cast import FABRIC
from colossus import *
from fittings import Round, clear_of, lay, plates, skull, surface, tear, torso_only

FABRIC.update({
    "glaze": ("Plain", (1.30, 1.33, 1.38), .30, 0, 0), "blueglaze": ("Plain", (.10, .25, 1.05), .34, 0, 0), "crackglow": ("Glow", (.30, .055, 1.0), 3.2, 0, 0), "darksteel": ("Plain", (.155, .150, .165), .78, 1, .1), "maskiron": ("Plain", (.36, .36, .40), .62, 1, .1),
    "tarnish": ("Plain", (.60, .50, .38), .68, 1, 0), "darkbronze": ("Bronze", (.62, .56, .58), .9, 1, 0), "mourning": ("Cloth", (.060, .056, .078), 1, 0, 1),
})
PORCELAIN, BLUE, STEEL, RIM = "glaze", "blueglaze", "darksteel", "tarnish"


def finished(patch, name, follow, rim=.0055, edges="tblr", spots=(), seed=0, line=.013, wide=.0042, thick=.007, mat=PORCELAIN, keep=.34, trim=RIM, back=1):
    """A porcelain plate with its rolled rim, a blue line inside it and painted flowers."""
    out = [patch.shell(name, mat, thick, follow, keep, back)]; out += patch.rim("rim", trim, rim, follow, edges, 4)
    if line:
        out += paint(patch.line("line", BLUE, line, wide, follow, edges))
    return out + paint(painted(patch, spots, follow, BLUE, seed))


def arm(o):
    """One arm in three stiff parts that meet in dark ball joints. Made on the left."""
    H, t = o.H, o.t; a, b, c = (H[f"{n}.L"] for n in ("upperarm01", "lowerarm01", "wrist")); d, e = norm(b - a), norm(c - b); La, Lb = np.linalg.norm(b - a), np.linalg.norm(c - b); out = []
    hand = o.skin[o.part_of(o.skin) == "handL"]
    ball = lambda at, r, mat, f, n=14: out.append(Piece("ball", *t.ball(at, (r, r, r), n, n * 2 // 3), mat, f))
    # Upper arm: shoulder ball, ringed core, painted sleeve.
    ball(a, .066, STEEL, "ArmL", 16); ball(b, .046, STEEL, "ArmL", 14)
    out.append(lathe(a, d, [(.045, .02), (.052, .05), (.052, .062), (.046, .066), (.050, .10), (.050, La - .10), (.044, La - .075), (.049, La - .068), (.049, La - .052), (.040, La - .046), (.036, La - .01)], STEEL, "ArmL", 16))
    up = o.limb("upperarm01.L", "lowerarm01.L", np.linspace(-.02, 1.02, 12), reach=.10, ease=5); s = plate(up, -180, 180, lambda x: .26 * La - .030 * np.cos(math.pi * x) ** 2 * (np.abs(x) > .5), lambda x: .80 * La + .018 * np.cos(math.pi * x), lambda g, v: .017 + .010 * np.sin(math.pi * v) + .006 * smooth(v, .82, 1.0), 38, 16); up_ = s
    out += finished(s, "sleeve", "ArmL", .0052, "tb", [(.28, .48, .036), (.52, .42, .038), (.76, .52, .034), (.03, .55, .032)], 3)
    for h in (.090, La - .060):
        out.append(lathe(a + d * h, d, [(.050, -.007), (.056, -.005), (.057, .002), (.052, .007)], RIM, "ArmL", 16))
    # A cup guards the point of the elbow.
    back = -norm(np.array([1.0, 0, 0]) - d * d[0]); cup = bell(b - d * .004, d, back, [(.002, .074), (.022, .071), (.043, .058), (.056, .034), (.062, .010)], -180, 180, 1.0, 26, 9); out += finished(cup, "elbow", "ArmL", .0042, "b", (), 0, .010, .003, .005)
    out.append(lathe(b + back * .070, back, [(.010, -.004), (.013, .004), (.009, .010), (.004, .024), (.0005, .034)], RIM, "ArmL", 10))
    # Forearm: a long painted guard, flared at the elbow. Its broken inside glows when it lies on the ground.
    out.append(lathe(b, e, [(.004, .034), (.030, .036), (.034, .050), (.040, .058), (.040, Lb - .035), (.034, Lb - .015), (.034, Lb + .01)], STEEL, "ForeL", 14)); out.append(lathe(b, e, [(.0005, .032), (.012, .031), (.026, .0335), (.029, .0355)], "violet", "ForeL", 14))
    lo = o.limb("lowerarm01.L", "wrist.L", np.linspace(-.02, 1.02, 12), reach=.085, ease=5); s = plate(lo, -180, 180, lambda x: .115 * Lb - .050 * np.exp(-((np.abs(x) - 1) / .22) ** 2), lambda x: .90 * Lb + .014 * np.cos(math.pi * x), lambda g, v: .015 + .024 * (1 - v) ** 4 + .009 * np.sin(math.pi * v) + .008 * smooth(v, .86, 1.0), 40, 22)
    out += finished(s, "guard", "ForeL", .0055, "tb", [(.05, .34, .034), (.95, .66, .030), (.28, .54, .036), (.50, .30, .034), (.52, .72, .030), (.74, .48, .036)], 5); out += paint(crack(s, (.80, .02), (.62, .55), .0045, "ForeL", 4, forks=2), 2)
    for h in (.36, .80):
        k = lo.radius(np.linspace(0, TAU, 48, endpoint=False), np.full(48, h * Lb)); q = lo.point(np.linspace(0, TAU, 49), np.full(49, h * Lb), .0215); out.append(rod("band", q, .0036, 5, RIM, "ForeL", False))
    # Gauntlet.
    m = (o.arm > 1.80) & (o.h.v[:, 1] > 0); f = [q for q in t.body_f if all(m[i] for i in q)]; n = dress.normals(o.h.v, t.body_f); used = np.unique([i for q in f for i in q]); back_ = {int(i): k for k, i in enumerate(used)}; out.append(Piece("hand", o.h.v[used] + n[used] * .0045, [[back_[i] for i in q] for q in f], STEEL, "HandL", None, .30))
    out.append(lathe(c, e, [(.036, -.030), (.045, -.024), (.047, -.010), (.043, .004), (.037, .010)], RIM, "HandL", 14))
    F = o.F["HandL"][1]; knuckles = .25 * sum(H[f"finger{i}-1.L"] for i in range(2, 6)); down = norm(knuckles - c); side = norm(np.cross(F[1], down)); palm = o.h.tail["finger3-2.L"] - knuckles; side = side if side @ palm < 0 else -side; L = np.linalg.norm(knuckles - c)
    near = hand[np.linalg.norm(hand - .5 * (c + knuckles), axis=1) < .09]; rd = Round(t, [near], c, down, np.linspace(.0, L * 1.05, 8), side, .004, .07, .014, 4); g = plate(rd, -62, 62, .012, lambda x: L * .93 - .012 * x * x, lambda a_, v: .006 + .003 * np.sin(math.pi * v), 16, 10); out += finished(g, "handguard", "HandL", .0032, "tblr", (), 2, 0, 0, .004, keep=.5)
    for i in range(2, 6):  # a small scale on every first finger bone
        p, q = H[f"finger{i}-1.L"], H[f"finger{i}-2.L"]; z = norm(q - p); x = norm(side - z * (side @ z)); w = .0098; out.append(t.box("scale", .5 * (p + q) + x * .0125, np.array([.0032, w, np.linalg.norm(q - p) * .46]), [x, np.cross(z, x), z], PORCELAIN, "HandL", .45))
    return out


def shoulder(o, a, out_, follow, scale=1.0, layers=3, seed=0):
    """Layered shoulder guard with a lifted, curling edge."""
    out = []; up = norm(UP + np.asarray(out_) * .30); at = a + np.array([-.004, 0, .008])
    curl = lambda k: lambda g, v, r, h: (r * (1 + .05 * np.cos(2 * g) * v), h + k * np.clip(v - .62, 0, 1) ** 2 * (1 + .9 * np.cos(g * 1.0) ** 2) * 2.2 - .030 * np.sin(np.abs(g)) ** 3 * v)
    shapes = ([(.010, .134), (.075, .126), (.125, .096), (.165, .062), (.200, .044), (.232, .046)], [(.105, .070), (.135, .044), (.158, .014), (.180, -.006), (.206, -.010)], [(.092, .020), (.112, -.012), (.130, -.040), (.150, -.058), (.168, -.062)])
    for i in range(layers)[::-1]:
        P = np.array(shapes[i]) * scale; wide = (132, 118, 104)[i]; s = bell(at, out_, up, P, -wide, wide, 1.02, 54 if i == 0 else 40, 20 if i == 0 else 12, curl((.13, .06, .04)[i] * scale)); spots = (([(.50, .55, .052), (.24, .60, .044), (.76, .60, .044)] if scale < .8 else [(.50, .55, .052), (.24, .60, .044), (.76, .60, .044), (.08, .62, .030), (.92, .62, .030), (.37, .84, .020), (.63, .84, .020)]) if i == 0 else [(x, .55, .028) for x in ((.12, .31, .5, .69, .88) if scale > .8 else (.25, .75))])
        out += finished(s, "shoulder", follow, .0070 * scale if i == 0 else .0055, "blr", [(u, v, r * scale) for u, v, r in spots], seed + i, .016, .0052, .009, keep=.36, back=20 if i == 0 else 4)
        if i == 0:
            out += paint(crack(s, (.60, .98), (.52, .22), .007, follow, seed + 2, jag=.03), 2) + paint(crack(s, (.18, .98), (.30, .35), .0055, follow, seed + 9, jag=.03), 2)
            # The corners roll up into scrolls.
            for u, sg in ((.0, 1), (1.0, -1)):
                p, q = s.on(u, 1.0), s.on(abs(u - .06), 1.0); d = norm(p - q); n = norm(np.cross(d, np.asarray(out_))) ; n = n if n[2] > 0 else -n; g = np.linspace(0, 1.45 * TAU, 30); r = .026 * scale * (1 - .80 * g / g[-1]); line = p + np.outer(np.sin(g) * r, d) + np.outer(.026 * scale - np.cos(g) * r - (.026 * scale - r) * 0, n); out.append(rod("scroll", line[::2], np.linspace(.0085, .0045, 15) * scale, 5, RIM, follow))
    out.append(lathe(at + up * .134 * scale, up, [(.024, -.006), (.030, .000), (.026, .008), (.014, .014), (.016, .020), (.009, .032), (.001, .052)], RIM, follow, 14)); return out


def regent(_):
    o = Colossus(1.88, 1.0, 1.0, 24, gender=1, age=.5, muscle=.95, weight=.42, height=.62, ideal=.75, race=(.2, .4, .4), details={"torso/torso-vshape-incr": .9, "torso/torso-scale-horiz-incr": .55, "torso/torso-scale-depth-incr": .4, "arms/*-upperarm-shoulder-muscle-incr": .6, "arms/*-lowerarm-muscle-incr": .8, "legs/*-lowerleg-muscle-incr": .5, "head/head-rectangular": .7, "chin/chin-prominent-incr": .5, "cheek/*-cheek-bones-incr": 1.0, "cheek/*-cheek-volume-decr": 1.0, "nose/nose-hump-incr": .5, "nose/nose-scale-vert-incr": .4, "neck/neck-scale-horiz-incr": .4, "hands/*-hand-scale-incr": .5, "hands/*-hand-fingers-diameter-incr": .6})
    H, t, F = o.H, o.t, o.F; W, S, N = o.waist, H["upperarm01.L"][2], H["neck01"][2]; add = o.add
    o.suit(STEEL, .004, .12, 1.98); o.out[-1].keep = .30; o.boots(STEEL, .70, .006, .004); o.out[-1].keep = .5
    trunk = o.trunk_(W - .06, S + .02, ease=6)
    # Cuirass: breast with a keel, back with a spine ridge, dark lames at the sides.
    pec = lambda a, v: .024 + .030 * np.exp(-((np.abs(a) - 27) / 21) ** 2) * np.exp(-((v - .46) / .27) ** 2) + .012 * np.exp(-(a / 6.5) ** 2) * smooth(v, .05, .5) + .016 * smooth(v, .80, 1.0)
    breast = plate(trunk, -84, 84, lambda x: S - .004 - .085 * np.clip(np.abs(x) - .52, 0, 1) ** 1.3 / .385 - .022 * np.exp(-(x / .26) ** 2), lambda x: W + .150 + .060 * np.abs(x) ** 1.6 - .030 * np.exp(-(x / .20) ** 2), pec, 62, 34, 1)
    add(finished(breast, "breast", "Chest", .0068, spots=[(.5, .40, .066), (.27, .52, .046), (.73, .52, .046), (.38, .74, .026), (.62, .74, .026), (.13, .66, .028), (.87, .66, .028), (.30, .22, .024), (.70, .22, .024)], seed=1, line=.016, wide=.0055, thick=.010, keep=.36))
    add(*paint(crack(breast, (.42, .98), (.33, .50), .0068, "Chest", 3, jag=.030), 2)); add(*paint(crack(breast, (.70, .98), (.80, .45), .0060, "Chest", 5, jag=.030), 2)); add(*paint(crack(breast, (.12, .10), (.22, .36), .0050, "Chest", 8, forks=1, jag=.02), 2))
    back = plate(trunk, 98, 262, lambda x: S + .004 - .080 * np.clip(np.abs(x) - .55, 0, 1) ** 1.3 / .354, lambda x: W + .115 + .050 * np.abs(x) ** 1.6 - .030 * np.exp(-(x / .2) ** 2), lambda a, v: .024 + .018 * np.exp(-((np.abs(a - 180) - 34) / 24) ** 2) * np.exp(-((v - .38) / .3) ** 2) + .012 * smooth(v, .80, 1.0), 56, 30, 1)
    add(finished(back, "backplate", "Chest", .0068, spots=[(.5, .42, .060), (.25, .45, .046), (.75, .45, .046), (.36, .76, .028), (.64, .76, .028)], seed=6, line=.016, wide=.0055, thick=.010, keep=.36)); add(*paint(crack(back, (.55, .98), (.66, .30), .0062, "Chest", 12, jag=.03), 2))
    for i in range(4):  # spine
        z = W + .16 + .062 * i; p = trunk.point(np.array(math.pi), np.array(z), .040); add(outside(Piece("spine", *t.ball(p, (.016, .024, .024), 12, 8), RIM, "Chest")))
    for s in (1, -1):
        for i in range(4):
            z = W + .205 + .040 * i; add(*[x for x in finished(plate(trunk, s * 91 - 17, s * 91 + 17, z + .046, z, .010 + .001 * i, 12, 6), "sidelame", "Chest", .003, "b", (), 0, 0, 0, .004, STEEL, 1.0, STEEL)])
    # Belly: overlapping dark ribs, split by light.
    for i in range(6)[::-1]:
        z = W - .030 + .034 * i; k = plate(trunk, -96, 96, lambda x, z=z: z + .046 + .010 * np.abs(x), lambda x, z=z: z - .008 * np.exp(-(x / .3) ** 2) + .006 * np.abs(x), lambda a, v: .008 + .008 * v + .007 * np.exp(-((np.abs(a) - 24) / 15) ** 2) * np.sin(math.pi * v), 40, 8); add(k.shell("rib", STEEL, .005, "Waist", .42, 1)); add(*k.rim("ribrim", STEEL, .0030, "Waist", "b", 5))
        add(*paint(crack(k, (.18 + .08 * (i % 3), .05), (.30 + .10 * (i % 2), .95), .0060, "Waist", 20 + i, forks=2, jag=.05), 3)); add(*paint(crack(k, (.80 - .07 * (i % 3), .05), (.66 - .08 * (i % 2), .95), .0060, "Waist", 30 + i, forks=2, jag=.05), 3)); add(*paint(crack(k, (.47 + .04 * (i % 2), .0), (.50, 1.0), .0068, "Waist", 40 + i, forks=1, jag=.03), 3))
    add(Piece("core", *t.ball(trunk.point(np.array(0.0), np.array(W + .060), .012), (.016, .022, .022), 16, 10), "violet", "Waist"))
    # Legs.
    left = []; n0 = len(o.out)
    for (p_, q_), f, lo, hi, reach in ((("upperleg01.L", "lowerleg01.L"), "LegL", .20, .885, .125), (("lowerleg01.L", "foot.L"), "ShinL", .13, .93, .125)):
        L = np.linalg.norm(H[q_] - H[p_]); rd = o.limb(p_, q_, np.linspace(-.02, 1.02, 13), reach=reach, ease=5)
        if f == "LegL":
            s = plate(rd, -168, 62, lambda x: lo * L + .05 * np.clip(x - .2, 0, 1), lambda x: hi * L - .020 * np.cos(math.pi * x), lambda a, v: .024 + .010 * np.sin(math.pi * v) + .010 * smooth(v, .84, 1), 40, 24); left += finished(s, "cuisse", f, .0060, spots=[(.66, .42, .054), (.36, .58, .048), (.86, .72, .028), (.12, .40, .030), (.58, .80, .028)], seed=9, line=.015, wide=.005, thick=.008); left += paint(crack(s, (.74, .98), (.48, .30), .0055, f, 14, forks=2, jag=.03), 2)
        else:
            s = plate(rd, -180, 180, lambda x: lo * L - .022 * np.cos(math.pi * x), lambda x: hi * L + .010 * np.cos(math.pi * x), lambda a, v: .018 + .014 * np.exp(-(((a + 180) % 360 - 180) / 13) ** 2) * np.sin(math.pi * np.clip(v * 1.1, 0, 1)) + .012 * (1 - v) ** 5 + .012 * smooth(v, .86, 1), 48, 26); left += finished(s, "greave", f, .0060, "tb", [(.40, .34, .042), (.60, .60, .040), (.24, .60, .034), (.77, .34, .034), (.42, .80, .024), (.02, .45, .036), (.98, .74, .026)], 11, .015, .005, .008); left += paint(crack(s, (.55, .02), (.47, .62), .005, f, 17, forks=2, jag=.02), 2)
    knee, up_, dn = H["lowerleg01.L"], norm(H["upperleg01.L"] - H["lowerleg01.L"]), norm(H["foot.L"] - H["lowerleg01.L"]); ax = norm(dn - up_); rd = Round(t, [o.skin], knee, ax, np.linspace(-.12, .12, 11), (1, 0, 0), .0, .10, .02, 5)
    s = plate(rd, -104, 104, lambda x: -.080 + .046 * np.abs(x) ** 1.7, lambda x: .082 - .042 * np.abs(x) ** 1.7, lambda a, v: .024 + .036 * np.exp(-(a / 40) ** 2) * np.sin(math.pi * v) ** 1.2 + .012 * smooth(np.abs(2 * v - 1), .7, 1), 36, 18); left += finished(s, "kneecup", "KneeL", .0056, spots=[(.5, .5, .040), (.2, .5, .022), (.8, .5, .022)], seed=2, line=.012, wide=.0042, thick=.007)
    side = norm(np.array([-.10, 1, 0])); left.append(lathe(knee + side * (float(rd.radius(np.radians(-90), 0.0)) + .010), side, [(.036, .0), (.038, .008), (.030, .012), (.026, .010), (.012, .016), (.0, .018)], RIM, "KneeL", 18))
    foot, toe = H["foot.L"], o.h.tail["foot.L"]; x = norm(np.array([toe[0] - foot[0], toe[1] - foot[1], 0])); shoe = o.out[[p.name for p in o.out].index("boots")]; base = np.array([foot[0], foot[1], .030]) - x * .01; cl = shoe.v[(shoe.v[:, 1] > 0) & (shoe.v[:, 2] < .16)]; L = ((cl - base) @ x).max() - .040; rd = Round(t, [cl], base, x, np.linspace(-.03, L + .035, 14), UP, .0, .16, .016, 3)
    for i in range(5)[::-1]:
        h = .012 + (L + .024) * i / 5; left += finished(plate(rd, -88, 88, h - .010, h + (L + .024) / 5 + .012, lambda a, v: .008 + .005 * (4 - i) / 4 + .004 * v, 24, 7), "sabaton", "FootL", .0040, "b", [(.5, .5, .018)] if i < 4 else (), i, 0, 0, .005, keep=.5)
    left += finished(plate(Round(t, [cl], foot + [0, 0, .0], UP, np.linspace(-.04, .06, 6), (1, 0, 0), .0, .12, .016, 3), -180, 180, .050, -.030, lambda a, v: .012 + .010 * v, 30, 7), "ankle", "FootL", .0040, "tb", (), 0, 0, 0, .005, keep=.5)
    add(left + mirror(left)); [cut_under(p, H['lowerleg01.L'], H['foot.L'], .16, .86) for p in o.out if p.name in ("suit", "boots")]
    # Dark cloth under the skirt of plates: a long back half and a narrow panel between the knees.
    body = t.v[np.isin(t.part, ["legL", "legR", "shinL", "shinR"])] * [1.22, 1.13, 1]; low = H["lowerleg01.L"][2] - .17; tear_ = lambda p, k, seed: tear(p, k, low - .02, low + .22, seed)
    cloth = t.skirt("mourning", W + .012, low, 1.75, 150, 12, .085, expand=.03, frames=36, clouds=[torso_only(t, t.v), body], keep=.6, bend=2, rows=44, cols=110); cloth = tear_(cloth, .85, 5); add(cloth)
    front = t.skirt("mourning", W + .012, low + .30, 1.10, 318, 9, .03, expand=.03, frames=30, clouds=[torso_only(t, t.v), body * [1.05, 1, 1]], keep=.5, bend=2, rows=44, cols=20); front = tear(front, .8, low + .28, low + .46, 9); add(front)
    shell = [p for p in o.out if p.name in ("cuisse", "greave", "kneecup", "rim") and p.follow in ("LegL", "LegR", "ShinL", "ShinR", "KneeL", "KneeR")]; [clear_of(p, shell, .012) for p in (cloth, front)]
    hips = Round(t, [cloth.v, front.v, body, torso_only(t, t.v)], [0, 0, W], UP, np.linspace(-.46, .01, 14), pad=.004, reach=.36, near=.02, ease=5)
    for s in (1, -1):
        for a0, a1, L, big in ((7, 58, .285, .050), (61, 116, .330, .056), (119, 171, .270, .046)):
            g = sorted((s * a0, s * a1)); f = "HipL" if s > 0 else "HipR"
            q = plate(hips, g[0], g[1], -.020, lambda x, L=L: -L + .060 * np.abs(x) ** 2.6, lambda a, v: .008 + .085 * v ** 1.5 + .012 * np.sin(math.pi * v), 28, 26); add(finished(q, "tasset", f, .0062, spots=[(.5, .60, big), (.30, .30, .024), (.70, .32, .024), (.24, .84, .022), (.76, .84, .022)], seed=int(a0 + 10 * s) % 13, line=.015, wide=.0050, thick=.008, keep=.36, back=4)); add(*paint(crack(q, (.35 + .2 * (a0 % 2), .0), (.55, .75), .0055, f, int(a0) + s + 2, forks=2, jag=.03), 2))
            q = plate(hips, g[0] - 1, g[1] + 1, -.004, lambda x, L=L: -L * .36 + .018 * np.abs(x) ** 2, lambda a, v: .024 + .055 * v ** 1.4, 24, 9); add(finished(q, "fauld", f, .0050, "tblr", [(.5, .55, .022), (.2, .55, .016), (.8, .55, .016)], int(a0) % 7, 0, 0, .007, keep=.45))
    q = plate(hips, -10, 10, -.004, lambda x: -.215 - .045 * (1 - np.abs(x)), lambda a, v: .034 + .070 * v ** 1.6, 14, 18); add(finished(q, "apron", "Pelvis", .0052, spots=[(.5, .46, .030), (.5, .16, .016), (.5, .78, .018)], seed=4, line=.011, wide=.004, keep=.5))
    belt = add(outward(t.band("belt", [t.v[np.isin(t.part, ["torso", "legL", "legR"])], cloth.v[cloth.v[:, 2] > W - .03]], [0, 0, W + .000], (0, 0, 1), .052, .013, STEEL, pad=.012, count=72, reach=.30))); belt.follow = "Pelvis"
    for z in (-.026, .026):
        e = add(outward(t.band("beltrim", [belt.v], [0, 0, W + z], (0, 0, 1), .009, .004, RIM, pad=.0, count=72, near=.012))); e.follow = "Pelvis"
    x = belt.v[:, 0].max(); add(lathe([x - .010, 0, W], [1, 0, 0], [(.046, .0), (.050, .006), (.046, .012), (.040, .011), (.036, .016), (.020, .021)], RIM, "Pelvis", 24), lathe([x + .008, 0, W], [1, 0, 0], [(.022, .0), (.020, .008), (.012, .014), (.001, .017)], "violet", "Pelvis", 16))
    # Arms: three pairs, all alike.
    one = arm(o); chest = F["Chest"][0]; main = F["ArmL"][0]; new = {}
    for k, off, d1, d2 in (("2", (-.085, -.020, .085), (-.06, .86, .34), (.22, .72, .66)), ("3", (-.050, -.045, -.150), (.02, .80, -.60), (.42, .74, -.52))):
        A, E = aim(d1), aim(d2); La, Lb = np.linalg.norm(F["ForeL"][0] - F["ArmL"][0]), np.linalg.norm(F["HandL"][0] - F["ForeL"][0]); p = main + np.array(off); q = p + norm(np.array(d1)) * La; r = q + norm(np.array(d2)) * Lb
        for n, fr in (("Arm", (p, A)), ("Fore", (q, E)), ("Hand", (r, F["HandL"][1] @ F["ForeL"][1].T @ E))):
            new[n + "L" + k] = fr; t.more[n + "R" + k] = (fr[0] * [1, -1, 1], fr[1] * [[1, -1, 1], [-1, 1, -1], [1, -1, 1]]); t.more[n + "L" + k] = fr
        # Sockets in the shoulder blades, and a smaller guard over each.
        s = [Piece("socket", *t.ball(p - [.006, .018, 0], (.074, .074, .074), 18, 12), STEEL, "Chest"), lathe(p + np.array([-.004, -.006, 0]), norm(np.array(d1) * [1, 1, .4]), [(.070, -.020), (.082, -.014), (.084, .000), (.076, .008)], RIM, "Chest", 22)]; add(s + mirror(s))
        extra = one + shoulder(o, F["ArmL"][0], (.0, 1, 0), "ArmL", .56, 2, int(k)); more = rehang(extra, F, new, {n + "L": n + "L" + k for n in ("Arm", "Fore", "Hand")}); add(more + mirror(more))
    add(one + mirror(one)); s = shoulder(o, main + np.array([-.012, .000, .000]), norm(np.array([.06, 1, 0])), "ShoulderL", 1.14); add(s + mirror(s))
    head(o); return t, merge(o.out), None, None


def head(o):
    """Iron face, porcelain helmet with horns and a tall finial, collar, and the ring behind it all."""
    H, t = o.H, o.t; add = o.add; N = H["neck01"]; o.headskin("maskiron", .002); o.hood.follow = "body"
    for s in "LR":
        e = H[f"eye.{s}"]; add(Piece("eye", *t.ball(e + [.004, 0, 0], (.0125, .0135, .0080), 14, 9), "violet", "Head"))
    # A frown of raised iron, and light that runs from the eyes like tears.
    face = surface([o.hood]); mid = np.array([H["head"][0], 0, H["eye.L"][2]]); ez, ey, ex = H["eye.L"][2], H["eye.L"][1], H["eye.L"][0]
    for sg in (1, -1):
        add(lay("frown", [[ex + .05, sg * .006, ez + .004], [ex + .05, sg * .020, ez + .016], [ex + .04, sg * .042, ez + .029], [ex + .01, sg * .062, ez + .034]], face, [.006, .014, .015, .004], RIM, "Head", .009, -.001, away=mid))
        add(lay("tear", [[ex + .04, sg * (ey + .001), ez - .014], [ex + .04, sg * (ey + .002), ez - .045], [ex + .03, sg * (ey - .002), ez - .080], [ex + .03, sg * (ey - .006), ez - .102]], face, [.004, .0062, .0045, .0012], "crackglow", "Head", .0016, .0004, away=mid))
        add(lay("cheekbone", [[ex + .03, sg * (ey + .034), ez - .004], [ex + .03, sg * (ey + .022), ez - .030], [ex + .03, sg * (ey + .012), ez - .062]], face, [.004, .012, .003], "maskiron", "Head", .007, -.001, away=mid))
    rd, c, top = skull(t, 0.0, -.10, .10); rim, high = .036, top + .040; bowl = lambda a, u: (1 - np.clip(u, 0, .999) ** 2.4) ** (1 / 2.4)
    def at(u, v):
        a = np.radians(-180 + 360 * u); k = 1 - v; R = rd.radius(a, np.full(len(a), rim)) + .017 + .007 * np.abs(np.cos(4 * a)) * np.sin(math.pi * k); r = R * bowl(a, k * .985); z = rim + .020 * np.cos(a) * (1 - k) ** 2 + (high - rim) * k; return rd.at + (r * np.cos(a))[:, None] * rd.x + (r * np.sin(a))[:, None] * rd.y + z[:, None] * rd.z
    cap = Patch(at, rd.at + rd.z * rim, 64, 18); add(finished(cap, "helm", "Head", .0062, "b", [(.5, .55, .030), (.36, .62, .026), (.64, .62, .026), (.20, .60, .028), (.80, .60, .028), (.02, .60, .030)], 7, .013, .0042, .006, keep=.45))
    # Brow band and the long nose guard, a jewel between horns.
    q = lambda a, z, l: rd.point(np.radians(a), np.full_like(np.asarray(a, float), z), l); add(outside(Piece("brow", *t.tube(np.array([rd.point(np.radians(a), rim - .012 + .020 * math.cos(math.radians(a)), .021) for a in np.linspace(-118, 118, 50)]), np.r_[np.linspace(.004, .010, 12), np.full(26, .010), np.linspace(.010, .004, 12)], 8), RIM, "Head")))
    x0 = float(rd.radius(0.0, rim)) + .020; add(lathe(rd.at + [x0, 0, rim + .030], [1, 0, .22], [(.021, .0), (.023, .005), (.019, .010), (.015, .009)], RIM, "Head", 18), lathe(rd.at + [x0 + .006, 0, rim + .032], [1, 0, .22], [(.015, .0), (.013, .007), (.007, .011), (.0005, .013)], "violet", "Head", 14))
    add(horn([rd.at + [x0 - .002, 0, rim + .012], rd.at + [x0 + .012, 0, rim - .010], rd.at + [x0 + .014, 0, rim - .034], rd.at + [x0 + .010, 0, rim - .052]], [.012, .009, .007, .002], RIM, "Head", 8))
    for s in (1, -1):
        for line, r in (([[x0 - .028, .040, rim + .016], [x0 - .010, .082, rim + .050], [x0 - .020, .112, rim + .118], [x0 - .045, .098, rim + .190], [x0 - .050, .070, rim + .232]], [.013, .0145, .012, .008, .001]), ([[x0 - .060, .078, rim + .008], [x0 - .062, .112, rim + .018], [x0 - .078, .132, rim + .056], [x0 - .092, .126, rim + .092]], [.009, .010, .007, .001])):
            add(horn([rd.at + np.array([p[0], p[1] * s, p[2]]) for p in line], r, PORCELAIN if r[0] > .01 else RIM, "Head", 10))
        # Cheek guards follow the jaw.
        g = sorted((s * 42, s * 100)); k = plate(rd, g[0], g[1], lambda x: rim + .000, lambda x, s=s: -.090 + .040 * (x * s * .5 + .5) ** 2, lambda a, v: .014 + .010 * v, 18, 16); add(finished(k, "cheek", "Head", .0042, spots=[(.5, .45, .021)], seed=3, line=.009, wide=.003, thick=.005, keep=.5))
        add(lathe(rd.point(np.array(s * 1.62), np.array(rim - .010), .020), [0, s, .1], [(.026, .0), (.028, .006), (.021, .011), (.017, .009), (.009, .014), (.0005, .016)], RIM, "Head", 18))
    for i in range(4)[::-1]:  # neck lames
        z = rim - .004 - .031 * i; k = plate(rd, 104, 256, z, z - .042, lambda a, v, i=i: .015 + .011 * i + .013 * v, 34, 6); add(finished(k, "nape", "Head", .0038, "blr", [(x, .5, .013) for x in ((.2, .5, .8) if i % 2 else (.35, .65))], i, 0, 0, .004, keep=.5))
    peak = rd.at + rd.z * (high - .004); add(lathe(peak, UP, [(.030, -.006), (.032, .002), (.022, .008), (.013, .014), (.017, .026), (.020, .036), (.014, .050), (.008, .060), (.011, .068), (.006, .080), (.0035, .110), (.0005, .150)], RIM, "Head", 16))
    ridge = [rd.at + np.array([math.cos(b) * (x0 - .002), 0, rim + (high - rim + .008) * math.sin(b)]) for b in np.linspace(.35, math.pi - .1, 14)]; add(horn(ridge, [.005, .009, .011, .010, .006], RIM, "Head", 7))
    # Collar.
    neck = Round(t, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .13]], N + [.0, 0, -.02], (.10, 0, 1), np.linspace(-.05, .12, 9), pad=.0, reach=.12, near=.014, ease=5)
    for i, (z0, z1, l0, l1, m) in enumerate(((.105, .040, .016, .014, STEEL), (.062, -.004, .030, .034, PORCELAIN), (.020, -.050, .044, .072, PORCELAIN))):
        k = plate(neck, -180, 180, lambda x, z0=z0: z0 - .012 * np.cos(math.pi * x), lambda x, z1=z1: z1 - .010 * np.cos(math.pi * x), lambda a, v, l0=l0, l1=l1: l0 + (l1 - l0) * v + .010 * (1 - v) ** 4, 44, 9); add(finished(k, "collar", "Neck" if i == 0 else "Chest", .0046, "tb", [(x, .55, .018) for x in (.10, .30, .5, .70, .90)] if i else (), i, 0, 0, .006, m, 1.0))
    # The ring: thin, dark, with a crown of buds.
    c = np.array([N[0] - .150, 0, H["eye.L"][2] + .085]); a = np.linspace(0, TAU, 73); y, z = np.array([0, 1.0, 0]), norm(np.array([-.10, 0, 1])); R = .265; ring = lambda r, d=0.0: c + np.outer(np.cos(a) * r, y) + np.outer(np.sin(a) * r, z) + np.cross(y, z) * d
    add(rod("halo", ring(R), .0115, 8, "darkbronze", "Chest", False), rod("halo", ring(R - .026), .0050, 6, "darkbronze", "Chest", False), rod("halo", ring(R + .019), .0040, 6, RIM, "Chest", False))
    for i in range(14):
        b = TAU * (i + .5) / 14 + math.pi / 2 + TAU / 28; d = math.cos(b) * y + math.sin(b) * z; k = 1.5 if i == 13 else 1.0 if i % 2 else .62; add(lathe(c + d * (R + .006), d, [(.010 * k, -.004), (.013 * k, .004), (.008 * k, .012 * k), (.015 * k, .024 * k), (.013 * k, .036 * k), (.005 * k, .050 * k), (.0055 * k, .056 * k), (.0008, .094 * k)], "darkbronze", "Chest", 10))
        add(outside(Piece("spoke", *t.tube(np.array([c + d * (R - .026), c + d * (R - .006)]), .0035, 5), "darkbronze", "Chest")))
    for s in (1, -1):
        add(horn([[N[0] - .10, s * .055, N[2] - .10], [c[0] - .010, s * .070, N[2] - .04], [c[0], s * .100, c[2] - R * .93]], [.012, .009, .008], "darkbronze", "Chest", 8))
