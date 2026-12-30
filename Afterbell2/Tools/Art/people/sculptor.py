"""The Gate Sculptor: a temple guardian carved out of the hill who never finished himself. His right side is smooth and armoured, his left is still quarry stone, and bronze clamps and gold hold the halves together."""
import math
import numpy as np
from mathutils import Vector
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, surface, tear as rip, torso_only

FABRIC.update({
    "hewnstone": ("Rock", (1.95, 1.80, 1.58), 1.1, 0, .4), "carvedstone": ("Plain", (.52, .49, .435), .98, 0, .4), "goldseam": ("Plain", (1.0, .62, .20), .52, 1, 0), "innergold": ("Plain", (.62, .37, .115), .85, .25, 0), "goldlit": ("Glow", (1.0, .52, .10), 2.4, 0, 0), "clampbronze": ("Bronze", (1.05, .90, .74), .9, 1, 0), "quarrymoss": ("Bark", (1.05, 1.42, .52), 1.2, 0, .7), "dustcloth": ("Cloth", (.34, .295, .235), 1, 0, 1), "masonleather": ("Plain", (.175, .098, .055), .95, 0, .5), "ropestraw": ("Rope", (.92, .80, .55), 1.0, 0, 1), "streamer": ("Paper", (.98, .96, .90), 1, 0, .9), "wedgewood": ("Timber", (1.6, 1.35, 1.05), 1.0, 0, .5),
})


def gatesculptor(_):
    o = Colossus(1.88, .95, 1.0, 26, gender=1, age=.6, muscle=1.0, weight=.62, height=.6, ideal=.4, race=(.5, .3, .2), details={"torso/torso-scale-horiz-incr": .8, "torso/torso-scale-depth-incr": .5, "torso/torso-vshape-incr": .8, "arms/*-upperarm-shoulder-muscle-incr": 1.0, "arms/*-lowerarm-muscle-incr": 1.0, "arms/*-lowerarm-scale-horiz-incr": .5, "legs/*-lowerleg-muscle-incr": .8, "hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-diameter-incr": 1.0, "nose/nose-scale-horiz-incr": .8, "nose/nose-volume-incr": .5, "chin/chin-width-incr": .7, "chin/chin-prominent-incr": .5, "cheek/*-cheek-bones-incr": .9, "head/head-square": .7, "head/head-scale-horiz-incr": .4, "neck/neck-scale-horiz-incr": .8, "mouth/mouth-scale-horiz-incr": .4})
    H, t, F = o.H, o.t, o.F; add = o.add; S, W, N, K = H["upperarm01.L"], o.waist, H["neck01"], H["lowerleg01.L"]; cm = lambda p: np.asarray(p) * 100; rng = np.random.default_rng(12); sz, wz, kz = S[2] * 100, W * 100, K[2] * 100
    raw = lambda p, z0=0.0: smooth(p[:, 1] - 1.5 + .16 * (p[:, 2] - sz + 14) + 2.4 * noise(p, 9, 51) + 1.1 * noise(p, 3.2, 52), -.9, .9)
    def stone(grow, step, detail=True):
        b = grown(o, step, 6, N[2] * 100 + 9, 97, grow); fx = 12.5
        b.add(Ball((3, 8.5, sz - 11), np.array([12.5, 12, 9]) + grow), 3).add(Ball((3, -8.5, sz - 11), np.array([12.5, 12, 9]) + grow), 3).add(Ball((-7, 0, sz - 6), np.array([10, 21, 15]) + grow), 5)
        for s, sd in ((1, "L"), (-1, "R")):
            a, e, w = (cm(H[f"{n}.{sd}"]) for n in ("upperarm01", "lowerarm01", "wrist")); h, k, f = (cm(H[f"{n}.{sd}"]) for n in ("upperleg01", "lowerleg01", "foot")); m = 1.0 if s > 0 else 0.0
            b.add(Ball(a + [0, s * .5, 0], np.array([10, 9.5, 10]) + grow), 3).add(Line([a, a * .5 + e * .5, e], np.array([8.4 + m, 8.6 + m, 6.8 + m]) + grow), 3).add(Line([e, e * .62 + w * .38, w], np.array([7.0 + m, 8.4 + m, 5.8 + m]) + grow), 3).add(Line([h + [0, s, -3], h * .5 + k * .5, k], np.array([12, 11.4, 8.8]) + grow), 4).add(Line([k, k * .62 + f * .38, f + [0, 0, 2]], np.array([8.8, 9.2, 7.0]) + grow), 3)
            if s > 0 and detail:  # blocks that were never cut back
                d = norm(e - a); x = norm(np.cross([0, 1, 0], d)); A = np.stack([x, np.cross(d, x), d]); b.add(Bar(a * .45 + e * .55 + [0, 1, 0], (7.4, 7.2, 7.5), A @ turn(d, 18), 1.0), 1.2)
                d = norm(w - e); x = norm(np.cross([0, 1, 0], d)); A = np.stack([x, np.cross(d, x), d]); b.add(Bar(e * .52 + w * .48, (6.6, 7.0, 8.0), A @ turn(d, -12), 1.0), 1.2); b.add(Bar(h * .5 + k * .5 + [1, 3, 2], (10.0, 9.6, 10), turn(UP, 14), 1.4), 1.6).add(Bar(k * .55 + f * .45 + [0, .5, 0], (8.0, 8.0, 10), turn(UP, -10), 1.2), 1.4)
        if detail:
            b.add(Bar((2, 12.5, sz - 13), (12.5, 7.5, 11.5), turn(UP, -8) @ turn([1, 0, 0], 7), 1.4), 1.8).add(Bar((-10, 10, sz - 8), (9, 12, 15), turn(UP, 6), 1.6), 2).add(Bar((-9, 9, wz + 4), (9.5, 10, 9), turn(UP, -10), 1.4), 2)
        for s, sd in ((1, "L"), (-1, "R")):  # a gap between arm and side, or the armpit would stretch into a web
            a, e = cm(H[f"upperarm01.{sd}"]), cm(H[f"lowerarm01.{sd}"]); d = norm(e - a); i = norm(np.array([0, -s, 0]) - d * (np.array([0, -s, 0]) @ d)); f = np.cross(d, i); w_ = 9.2 if s > 0 else 8.4
            for u in np.linspace(.30, 1.02, 9):
                c = a + (e - a) * u + i * (w_ + 1.1 + (1 - u) * 1.4); b.cut(Bar(c, (13, 1.1, 2.6), np.stack([f, i, d]), .4), .5)
        return b
    b = stone(0, .80); b.soften(.25)
    def carve(p):
        r = raw(p); x, y, z = p.T; q = cells(p, 24, 17)[0]; wide = q[:, 1] - q[:, 0]; split_ = 1.9 * np.exp(-(wide / .020) ** 2); tool = .09 * np.sin((x * .5 + z * .85 + 3 * noise(p, 8, 4)) * 3.4) * smooth(noise(p, 7, 41), -.1, .3)
        return (1 - r) * .09 * noise(p, 1.6, 3) + r * (tool + .10 * noise(p, 1.3, 6)) - split_
    b.ripple(lambda p: raw(p) * (1.5 + 1.1 * noise(p, 11, 42)), 4.2); b.facet(5.6, 5, raw, .55, 4.2); b.facet(2.6, 6, lambda p: raw(p) * smooth(noise(p, 8, 43), .0, .35), .22, 3.0)
    b.ripple(carve, 3.0); body = limbless(b.piece("stone", "hewnstone", 44000, even=1), o, 1.95, 1.84); body.keep = .82; body.light = .45; body.grain = 3.4; worn(body, dark=.38, gain=1.0); m = lambda c, n: raw(c * 100) < .5; body.part = limbs_of(body, o, 3); a, *c = split(body, m, "carvedstone", "carved"); shade(a, lambda v: 1 - .18 * smooth(noise(v * 100, 6, 77), 0, .5)); add(*[x for q in (a, *c) for x in shells(q, q.part)])
    seam = stone(-.95, 1.2, False); seam = limbless(seam.piece("seam", "innergold", 7600), o, 1.93, 1.82); seam.calm = 5; seam.light = .75; add(seam)
    moss = grown_over(body, lambda c, n: (n[:, 2] > .10 - .4 * noise(c * 100, 4, 21)) & (noise(c * 100, 10, 20) > .06) & (raw(c * 100) > .4), "quarrymoss", .0020, "moss", .3); add(*shells(moss, moss.part, 0)); skin = Piece("skin", body.v, body.f, "hewnstone"); tree = surface([skin]); near = o.part_of(body.v); core = body.v[np.isin(near, ["torso", "legL", "legR"])]
    for p, mat in zip(hands(o, "carvedstone", .0070, 1.90, .5), ("hewnstone", "carvedstone")):
        p.mat = mat; add(p)
    def hit(p, d):
        h = tree.ray_cast(Vector(np.asarray(p, float)), Vector(np.asarray(d, float))); return (np.array(h[0]), np.array(h[1])) if h[0] is not None else (None, None)
    # Clamps over the cracks, bands at the joints.
    def staple(p, d, along, L, follow, wide=.026):
        q, n = hit(np.asarray(p) - np.asarray(d) * .5, d)
        if q is None:
            return []
        n = norm(n - .5 * np.asarray(d)); u = norm(np.asarray(along, float) - n * (np.asarray(along, float) @ n)); c = beam("clamp", [q + u * L * k + n * .016 for k in (-.5, -.3, -.1, .1, .3, .5)], wide, .012, n, "clampbronze", follow, .3, per=1); c.light = .5; out = [c]
        for e in (-1, 1):
            c = q + u * e * L * .5 + n * .012; out.append(lathe(c, n, [(wide * .85, -.02), (wide * .85, .010), (wide * .55, .015), (wide * .5, .022), (0, .024)], "clampbronze", follow, 10, "clamp"))
        return out
    for p, d, u, L, f in (((0, .02, S[2] - .06), (-1, 0, 0), (0, 1, .25), .13, "Chest"), ((0, .035, S[2] - .19), (-1, 0, 0), (0, 1, -.2), .13, "Chest"), ((0, .050, W + .06), (-1, 0, 0), (0, 1, .15), .11, "Waist"), ((0, .00, S[2] - .04), (1, 0, 0), (0, 1, .2), .15, "Chest"), ((0, .02, S[2] - .20), (1, 0, 0), (0, 1, -.3), .15, "Chest"), ((0, .19, S[2] - .14), (-1, .2, 0), (.2, .3, 1), .10, "Chest")):
        add(staple(p, d, u, L, f))
    for sd, s in (("L", 1), ("R", -1)):
        for (p_, q_), f, g, w in ((("upperarm01", "lowerarm01"), "Arm", .84, .034), (("lowerarm01", "wrist"), "Fore", .14, .034), (("lowerarm01", "wrist"), "Wrist", .88, .046), (("upperleg01", "lowerleg01"), "Leg", .80, .042), (("lowerleg01", "foot"), "Shin", .14, .040), (("lowerleg01", "foot"), "Shin", .86, .042)):
            A, B = H[f"{p_}.{sd}"], H[f"{q_}.{sd}"]; d = norm(B - A); c = A + (B - A) * g; r = skin.v - c; h = r @ d; m = (np.abs(h) < .025) & (np.linalg.norm(r, axis=1) < .17) & np.isin(body.part, [n + sd for n in (("Shoulder", "Arm", "Elbow", "Fore", "Wrist", "Hand") if "arm" in p_ else ("Hip", "Leg", "Knee", "Shin", "Ankle", "Foot"))]); rd = Round(t, [skin.v[m]], c, d, np.linspace(-.02, .02, 3), (1, 0, 0), .0, .17, .03, 2); a = np.linspace(0, TAU, 33); p = rd.point(a, np.zeros(33), .006); out = p - c; add(beam("band", p, w, .013, out, "clampbronze", f + sd, .25, per=1)); add(studs(rd.point(a[:-1:4], np.zeros(8), .012), norm(out[:-1:4]), .0085, "clampbronze", f + sd))
        # Balls of bronze where the stone would grind.
        for n, f, r in (("lowerarm01", "Elbow", .066), ("lowerleg01", "Knee", .088), ("foot", "Ankle", .077)):
            add(Piece("joint", *t.ball(H[f"{n}.{sd}"] + ([.004, 0, .026] if f == "Ankle" else 0), (r, r, r), 16, 11), "clampbronze", f + sd)); o.out[-1].light = .6
        f_ = H[f"foot.{sd}"]; x = norm((o.h.tail[f"foot.{sd}"] - f_) * [1, 1, 0]); R = np.stack([x, [-x[1], x[0], 0], UP]); b = Block((-16, -14, -1), (28, 14, 22), .55); b.add(Loft([(-8, 0, 5.0, 6.4, 5.5, 5, 2.6, 2.6), (0, 0, 6.8, 7.6, 7.2, 6.8, 2.5, 2.8), (9, 0, 5.0, 8.8, 5.0, 5, 2.4, 3), (15, 0, 3.8, 8.8, 3.6, 3.8, 2.4, 3)]), 1).add(Line([(-1, 0, 6), (-1, 0, 11)], [7.4, 6.8]), 2)
        for i, y in enumerate((-6.2, -3.0, .2, 3.4, 6.8)):
            big = i == (0 if s > 0 else 4); b.add(Ball((17.6 - .10 * (y - (-6 if s > 0 else 6) * .4) ** 2 * .5, y, 2.7), (4.6, 1.7 + .7 * big, 2.7)), .7)
        b.cut(Bar((8, 0, -3), (40, 40, 3.0)), .2); (b.ripple(lambda p: .7 + .5 * noise(p, 6, 9)).facet(4.0, 9, None, .35) if s > 0 else b.ripple(lambda p: .10 * noise(p, 1.4, 2))); foot = worn(b.piece("foot", "hewnstone" if s > 0 else "carvedstone", 3400, "Foot" + sd, 1), dark=.4); add(set_down(foot, [f_[0], f_[1], 0], R))
    # Shoulders: a quarry block with wedge holes on the left, a carved lion-scale guard on the right.
    b = Block((-20, -18, -20), (20, 20, 20), .55); b.add(Bar((0, 2, 0), (13.5, 11.5, 12.5), None, 1.0), 1)
    for x in np.linspace(-11, 11, 7):
        b.cut(Line([(x, 13.6, -14), (x, 13.6, 4 + 3 * math.sin(x))], [1.05, 1.05]), .3)
    b.facet(6.4, 3, None, .8); b.facet(2.8, 4, lambda p: smooth(noise(p, 7, 44), .05, .35), .22); q = b.piece("block", "hewnstone", 5200, "ShoulderL", 1); worn(q, dark=.4); R = turn([1, 0, 0], -22) @ turn(UP, 12); at = S + [-.01, .045, .035]; set_down(q, at, R); q.grain = 3.4; add(q, grown_over(q, lambda c, n: (n[:, 2] > .35 - .4 * noise(c * 100, 4, 23)) & (noise(c * 100, 6, 24) > -.15), "quarrymoss", .0022, "moss", .1)); add(staple(at + R[2] * .13 + R[1] * .02, -R[2], R[0], .15, "ShoulderL", .030)); W1 = at + R[1] * .134 + R[2] * .06
    for x in (-.074, .0, .074):
        add(beam("wedge", [W1 + R[0] * x + R[2] * .055 - R[1] * .012, W1 + R[0] * x - R[2] * .03 - R[1] * .012], [.026, .018], [.020, .008], R[1], "wedgewood", "ShoulderL", .1, rough=.001, seed=4))
    a = S * [1, -1, 1]
    for i in range(4)[::-1]:
        z = bell(a + [-.004, .010, .010], [0, -1, 0], norm(np.array([0, -.34, 1])), [(.10 + .018 * i, .100 - .042 * i), (.146 + .012 * i, .064 - .042 * i), (.170 + .010 * i, .016 - .042 * i), (.182 + .010 * i, -.022 - .042 * i)], -118 + 8 * i, 118 - 8 * i, 1.0, 44, 10); add(forged(z, "guard", "carvedstone", "ShoulderR", "goldseam", .0070, "blr", .040, .016, .7, 4, .0085, .022))
    add(shade(lathe(a + np.array([-.004, .010, .010]) + norm(np.array([0, -.34, 1])) * .088, [0, -.34, 1], [(.110, -.012), (.112, .006), (.090, .024), (.060, .034), (.052, .030), (.040, .040), (.020, .046), (0, .047)], "carvedstone", "ShoulderR", 22), lambda v: np.full(len(v), .95)))
    trunk = Round(t, [body.v[near == "torso"]] if isinstance(near, np.ndarray) else [body.v[np.isin(near, ["torso"])]], [0, 0, 0], UP, np.linspace(W - .04, S[2] - .12, 9), reach=.36, ease=4)
    for i in range(6):
        z0 = W - .045 + .046 * (i + 1.28); add(forged(plate(trunk, -176, -10 + 3 * math.sin(i * 2.4), z0, z0 - .058, lambda a, v: .010 + .008 * v, 44, 6), "lame", "carvedstone", "Waist" if i < 2 else "Chest", "goldseam", .0048, "blr", .036, .012, .7, 4, .0062, .016))
    waist(o, core, tree, skin); face(o, raw); gate(o); return t, merge(o.out), None, None


def waist(o, core, tree, skin):
    """A mason's belt with his tools, a dusty cloth, and carved plates on the finished side."""
    H, t = o.H, o.t; add = o.add; W, K = o.waist, H["lowerleg01.L"]; near = o.part_of(skin.v); legs = skin.v[np.isin(near, ["legL", "legR", "shinL", "shinR"])]; low = K[2] - .13
    hip = Round(t, [core[core[:, 2] < W + .02]], [0, 0, 0], UP, np.linspace(W - .18, W + .02, 6), ease=3); g = np.linspace(0, TAU, 49); z = W - .035; p = hip.point(g, np.full(49, z), .016); out = (p - [0, 0, z]) * [1, 1, 0]; add(beam("toolbelt", p, .072, .016, out, "masonleather", "Pelvis", .2, per=1)); q = hip.point(np.array(0.0), np.array(z), .028); add(lathe(q, [1, 0, 0], [(.052, -.004), (.056, .004), (.050, .012), (.040, .010), (.034, .016), (.012, .024), (0, .025)], "clampbronze", "Pelvis", 8)); add(lathe(q + [.018, 0, 0], [1, 0, 0], [(.014, 0), (.010, .010), (0, .013)], "goldlit", "Pelvis", 10))
    cloth = t.skirt("dustcloth", z - .02, low, 1.55, 40, 9, .06, expand=.03, frames=34, clouds=[core * [1.02, 1.02, 1], legs * [1.05, 1.05, 1]], keep=.7, bend=2, rows=42, cols=120); cloth = rip(cloth, .8, low - .02, low + .22, 8); shade(cloth, lambda v: .62 + .38 * smooth(v[:, 2], low, low + .35)); add(cloth)
    hips = Round(t, [cloth.v, core, legs * [1.02, 1.02, 1]], [0, 0, W], UP, np.linspace(-.46, .01, 14), pad=.004, reach=.36, near=.02, ease=5)
    for a0, a1, L in ((-8, -52, .28), (-58, -112, .33), (-118, -172, .27)):
        for k in range(4)[::-1]:
            u = plate(hips, a1, a0, -.045 - (L - .03) * k / 4, lambda x, k=k: -.045 - (L - .03) * (k + 1.18) / 4 + (.030 * np.abs(x) ** 2.4 if k == 3 else 0), lambda a, v, k=k: .014 + .016 * (3 - k) + .024 * k + .012 * v, 20, 6); add(forged(u, "tasset", "carvedstone", "HipR", "goldseam", .0052, "blr", .042, .012, .8, 3, .0068, .016))
    b = Block((-12, -14, -34), (14, 14, 2), .6); b.add(Bar((0, 0, -15), (4.6, 10.5, 14.5), turn([0, 0, 1], 0), .8), 1); b.facet(5.0, 13, None, .55); s = b.piece("slab", "hewnstone", 1800, "HipL", 1); worn(s, dark=.4); q = hip.point(np.array(1.25), np.array(z), .075); x = norm((q - [0, 0, z]) * [1, 1, 0]); add(set_down(s, q, np.stack([norm(x + [0, 0, .22]), np.cross(UP, x), norm(UP - .22 * x)]))); s.grain = 3.4; add(grown_over(s, lambda c, n: (noise(c * 100, 6, 26) > .05), "quarrymoss", .0018, "moss", .1))
    for k in (-.055, .055):
        c = q + np.cross(UP, x) * k; add(rod("sling", [c - x * .035 + [0, 0, .02], c + x * .035 + [0, 0, .005], c + x * .062 + [0, 0, -.12], c + x * .050 + [0, 0, -.30]], .0085, 6, "ropestraw", "HipL", True, 1.0, .14))
    for a, L, r in ((.42, .19, .0105), (.56, .16, .0085), (.70, .21, .0095)):  # spare chisels in loops
        q = hip.point(np.array(a), np.array(z + .03), .040); d = norm(np.array([.06, .04, -1])); add(lathe(q, d, [(0, -.030), (r * 1.7, -.026), (r * 1.7, -.012), (r * 1.1, -.004), (r, .01), (r, L * .8), (r * 1.4, L * .92), (r * .25, L)], "clampbronze", "Pelvis", 8, "chisel")); add(rod("loop", hip.point(np.linspace(a - .10, a + .10, 7), np.full(7, z + .004), .030 + .024 * np.sin(np.linspace(0, math.pi, 7))), .0060, 5, "masonleather", "Pelvis"))


def face(o, raw):
    """A guardian's scowl, carved on the right and hardly begun on the left, with a crown and a beard of stone curls."""
    H, t = o.H, o.t; add = o.add; hd = H["head"] * 100; ex, ey, ez = H["eye.L"] * 100; b = Block((hd[0] - 18, -17, H["neck01"][2] * 100 - 13), (hd[0] + 26, 17, ez + 28), .36); b.body(Flesh(o.h.v, o.t.body_f), .35); fx = ex + 1.5; beard = []
    for s in (1, -1):
        b.add(Line([(fx + 1.8, s * .9, ez + .8), (fx + 1.4, s * 2.6, ez + 1.9), (fx + .2, s * 4.6, ez + 3.6), (fx - 3.5, s * 6.8, ez + 4.6)], [.75, 1.15, 1.2, .6]), .6).add(Line([(fx + .6, s * 1.6, ez + .9), (fx + .6, s * 3.2, ez + 1.5), (fx - .6, s * 4.8, ez + 1.2)], [.4, .5, .4]), .4).add(Line([(fx + .4, s * 1.8, ez - 1.6), (fx + .2, s * 3.4, ez - 1.9), (fx - 1.0, s * 4.8, ez - 1.0)], [.4, .5, .4]), .4)
        b.cut(Ball((fx + .2, s * 3.25, ez - .1), (1.5, 1.55, 1.05)), .3).add(Line([(fx + 1.4, s * .8, ez - 7.2), (fx + .8, s * 2.8, ez - 8.2), (fx - 1.8, s * 4.8, ez - 10.2), (fx - 2.4, s * 6.0, ez - 9.4)], [.8, 1.0, .8, .4]), .5)
        b.add(Ball((hd[0] + .5, s * 8.6, ez - 1.5), (2.6, 1.4, 4.2)), 1.0).add(Ball((hd[0] + .5, s * 8.6, ez - 7.4), (1.4, 1.2, 2.4)), .8)
    for row, (z, x, n, R) in enumerate(((-11.4, -.6, 5, 2.1), (-14.2, -.2, 5, 2.2), (-17.0, -.4, 4, 2.2), (-19.6, -1.2, 3, 2.0), (-21.8, -1.8, 2, 1.6))):
        for i in range(n):  # a beard of snail curls
            y = (i - (n - 1) / 2) * 2.9 * (1 - .06 * row); q = np.array([fx + x - .10 * y * y, y, ez + z - .06 * y * y * (row < 1) + .02 * y * y]); beard.append((*q, R)); b.add(Ball(q, (R, R * .92, R * .95)), .5); a = np.linspace(0, 1.6 * TAU, 26); rr = R * .72 * (1 - .8 * a / a[-1]); b.cut(Line(np.stack([np.full(26, q[0] + R * .92) - .06 * rr ** 2, q[1] + np.cos(a) * rr * (1 if i % 2 else -1), q[2] + np.sin(a) * rr], 1), .20), .15)
    top = o.h.v[:, 2].max() * 100; mid = np.array([hd[0] - .5, 0, ez + 3.5]); skull_ = o.h.v[o.h.v[:, 2] > ez / 100 - .10] * 100; tree = __import__("scipy.spatial", fromlist=["cKDTree"]).cKDTree(norm(skull_ - mid)); g = np.arange(230); u = 1 - 1.55 * (g + .5) / 230; a = g * 2.399963; d = np.stack([np.sqrt(1 - u * u) * np.cos(a), np.sqrt(1 - u * u) * np.sin(a), u], 1); far = np.linalg.norm(skull_[tree.query(d)[1]] - mid, axis=1); q = mid + d * (far + .5)[:, None]
    for x in q[(q[:, 2] > ez + 5.2 - 9.0 * smooth(fx - q[:, 0], 6, 10)) & (q[:, 2] < top + 3)]:
        b.add(Ball(x, (1.45, 1.45, 1.45)), .25)
    knot = np.array([hd[0] - 2.0, 0, top + 3.0]); b.add(Ball(knot, (5.4, 5.2, 5.6)), .8)
    for x in np.stack([np.sqrt(1 - u * u) * np.cos(a), np.sqrt(1 - u * u) * np.sin(a), u], 1)[::4]:
        if x[2] > -.3:
            b.add(Ball(knot + x * [5.5, 5.3, 5.7], (1.35, 1.35, 1.35)), .25)
    c = np.array([hd[0] + 1.6, 0, ez + 5.4]); band = Loft([(c[0], 0, c[2] - 1.6, 9.7, 10.8, 10.4), (c[0], 0, c[2] + 2.0, 9.4, 10.4, 10.2)], (1, 0, 0)); b.add(Both(band, Bar(c, (30, 30, 1.25), None, .4)), .3).add(Ball(c + [10.6, 0, 1.4], (1.1, 3.0, 3.4)), .5)
    rough = lambda p: smooth(p[:, 1] - 4.8 + .24 * (p[:, 2] - ez) + 1.0 * noise(p, 5, 61) + .4 * noise(p, 2, 62), -.40, .40); b.cut(Ball((fx + .5, 3.3, ez - .1), (1.4, 1.45, 1.0)), .3)
    b.ripple(lambda p: rough(p) * (1.2 + .7 * noise(p, 6, 8)) + (1 - rough(p)) * .04 * noise(p, 1.0, 1), 3.5); b.facet(4.4, 8, rough, .40); b.ripple(lambda p: -.9 * np.exp(-((rough(p) - .5) / .30) ** 2))
    q = b.piece("head", "hewnstone", 17000, "Head", 1); c_ = np.array([q.v[f].mean(0) for f in q.f]); beard = np.array(beard); own = (np.linalg.norm(c_[:, None] * 100 - beard[None, :, :3], axis=2) < beard[:, 3] + .8).any(1); q.f = [f for f, z, k in zip(q.f, c_[:, 2], own) if k or z > H["neck01"][2] - .005]; q = tidy(q); worn(q, dark=.35, gain=1.2); q.grain = 4.5; a, *rest = split(q, lambda c, n: rough(c * 100) < .5, "carvedstone", "face"); add(a, *rest)
    add(Piece("eye", *t.ball(np.array([fx - .35, -3.25, ez - .1]) / 100, (.0118, .0140, .0092), 14, 9), "goldlit", "Head"), Piece("eye", *t.ball(np.array([fx - .30, 3.25, ez - .1]) / 100, (.0118, .0140, .0092), 12, 8), "goldlit", "Head"))
    tr = surface([q]); line = []
    for z in np.linspace(ez + 7, ez - 13, 30):  # gold poured between the halves
        ys = np.linspace(-1.5, 11.5, 131); y = ys[np.argmin(np.abs(rough(np.stack([np.full(131, fx), ys, np.full(131, z)], 1)) - .5))]; h = tr.ray_cast(Vector((1, y / 100, z / 100)), Vector((-1, 0, 0)))
        if h[0] is not None:
            line.append(np.array(h[0]) - [.001, 0, 0])
    add(rod("seam", np.array(line), .0036, 6, "goldseam", "Head"))
    c = c / 100; add(lathe(c + [.116, 0, .014], [1, 0, .1], [(.019, -.008), (.0205, .0), (.0165, .005), (.013, .003)], "goldseam", "Head", 14), lathe(c + [.116, 0, .014], [1, 0, .1], [(.012, .0), (.009, .007), (0, .010)], "goldlit", "Head", 12))


def gate(o):
    """What he was carving: a small gate, worn like a halo, with a straw rope and paper streamers."""
    H, t = o.H, o.t; add = o.add; S = H["upperarm01.L"]; x0 = -.255; lean = np.array([-.10, 0, 1.0]); at = lambda y, h: np.array([x0, y, S[2] - .22]) + norm(lean) * h
    def cut_(b, tris, name, mat, seed, size=6.0, tilt=.13):
        b.facet(size, seed, None, tilt * 5); b.facet(size * .45, seed + 1, lambda p: smooth(noise(p, 9, seed), .05, .4), tilt * 1.5); p = b.piece(name, mat, tris, "Chest", 1); worn(p, dark=.4); p.grain = 3.4; return p
    R = np.stack([norm(np.cross([0, 1, 0], lean)), [0, 1, 0], norm(lean)]); o0 = at(0, 0)
    b = Block((-9, 14, -4), (9, 34, 74), .75); b.add(Bar((0, 24.5, 35), (5.2, 5.2, 37), turn([1, 0, 0], 3), .8), 1).add(Bar((0, 22.8, 2), (6.6, 6.6, 3.4), turn([1, 0, 0], 3), .8), .6)
    left = cut_(b, 2600, "post", "hewnstone", 31, 6.5, .16); add(set_down(left, o0, R))
    b = Block((-9, -34, -4), (9, -14, 74), .75); b.add(Bar((0, -24.5, 35), (4.8, 4.8, 37), turn([1, 0, 0], -3), .6), 1).add(Bar((0, -22.8, 2), (6.4, 6.4, 3.2), turn([1, 0, 0], -3), .6), .4); right = worn(b.piece("post", "carvedstone", 900, "Chest", 1), dark=.5); add(set_down(right, o0, R))
    y = np.linspace(-46, 46, 9); up = lambda y: 74 + 7.5 * np.abs(y / 46) ** 2.4; b = Block((-14, -56, 50), (14, 58, 98), .8)
    for a, c in zip(y, y[1:]):
        m, s = (a + c) / 2, (up(c) - up(a)) / (c - a); b.add(Bar((0, m, up(m)), (6.2, (c - a) * .56, 3.6), turn([1, 0, 0], math.degrees(math.atan(s))), .6), .8).add(Bar((0, m, up(m) + 5.0), (8.4, (c - a) * .60, 1.9), turn([1, 0, 0], math.degrees(math.atan(s))), .5), .5)
    b.add(Bar((0, 0, 57), (4.0, 33, 3.2), None, .5), .5).add(Bar((0, 0, 65), (3.0, 6.0, 6.0), None, .5), .5); b.cut(Bar((0, 50, 82), (30, 6, 14), turn([1, 0, 0], 24), .3), .3)
    m = lambda p: smooth(p[:, 1] - 8 + 4 * noise(p, 9, 33), -1.5, 1.5); b.ripple(lambda p: m(p) * .7 + (1 - m(p)) * .06 * noise(p, 1.6, 1)); b.facet(6.0, 34, m, .75); q = worn(b.piece("lintel", "hewnstone", 6500, "Chest", 1), dark=.4); q.grain = 3.4; a, *c = split(q, lambda c, n: m(c * 100) < .5, "carvedstone", "lintel"); moss = grown_over(q, lambda c, n: (n[:, 2] > .3) & (noise(c * 100, 7, 36) > -.05) & (c[:, 1] > -.10), "quarrymoss", .0022, "moss", .1)
    for p in (a, *c, moss):
        add(set_down(p, o0, R))
    g = np.linspace(-1, 1, 25); rope = o0 + np.stack([np.full(25, 6.4), g * 24, 52 - 8.5 * (1 - g ** 2)], 1) / 100 @ R; add(rod("shimenawa", rope, .0165 + .011 * (1 - g ** 2), 9, "ropestraw", "Chest", True, 1.0, .16))
    for k in (4, 9, 15, 20):  # folded paper
        p = rope[k] + [.012, 0, -.012]; z = [p]
        for i in range(4):
            z += [z[-1] + np.array([.002, .022 * (-1) ** i, -.030])]
        add(beam("streamer", z, .034, .0020, (1, 0, 0), "streamer", "Chest", .1, per=1))
    for s in (1, -1):
        p = o0 + np.array([[0, s * 24.5, 57]]) / 100 @ R; add(beam("cap", np.vstack([p + R[2] * q for q in (-.045, .045)]), [.115, .115], .115, R[0], "clampbronze", "Chest", .12)); add(beam("strut", [o0 + np.array([0, s * 22, 6]) / 100 @ R, [-.10, s * .13, S[2] - .14]], .034, .034, (0, 0, 1), "clampbronze", "Chest", .25))
