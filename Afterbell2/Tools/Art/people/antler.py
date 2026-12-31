"""The Antler King: a starved giant of bark and roots under a stag's skull, with autumn leaves in his mantle of fur."""
import math
import numpy as np
import dress
from cast import FABRIC
from clay import *
from colossus import *
from fittings import tear as dress_tear, torso_only

FABRIC.update({
    "barkskin": ("Bark", (1.55, 1.30, 1.08), 1.05, 0, .4), "mossgreen": ("Bark", (.95, 1.25, .50), 1.2, 0, .6), "deadbone": ("Plain", (.86, .73, .53), .95, 0, .25), "horncore": ("Plain", (.50, .36, .22), .90, 0, .2), "stagfur": ("Hair", (.235, .148, .098), 1.25, 0, .5), "stagpale": ("Hair", (.46, .345, .235), 1.2, 0, .5),
    "autumn": ("Plain", (.62, .085, .030), 1.1, 0, .5), "amberleaf": ("Plain", (.80, .33, .045), 1.1, 0, .5), "rootwood": ("Bark", (1.05, .84, .66), 1.1, 0, .5), "sapglow": ("Glow", (1.0, .50, .08), 3.0, 0, 0), "hideloin": ("Hide", (.21, .135, .085), 1.2, 0, .6), "shrineredcord": ("Cloth", (.46, .045, .035), 1, 0, 1),
})
JAW = np.array([-.045, 0, -.030])  # the hinge, in the skull's own frame


def stag(o):
    """The skull, looking along its own X, with its origin between the ears. Returns pieces in the body's place."""
    at, R = o.H["head"] + [.050, 0, .105], pitched(27); out = []
    c = Block((-16, -14, -14), (38, 14, 15), .36)
    c.add(Ball((-3, 0, 2.6), (9.6, 7.4, 6.8)), 1).add(Loft([(2, 0, 1.8, 6.8, 5.4, 5.0), (9, 0, 1.0, 5.4, 4.6, 4.4), (16, 0, -.6, 3.9, 3.6, 3.5), (23, 0, -2.2, 3.1, 2.9, 2.9), (29, 0, -3.5, 2.9, 2.3, 2.3), (33, 0, -4.4, 2.3, 1.5, 1.6)]), 4)
    for s in (1, -1):
        c.add(Ball((4.6, s * 5.9, 3.0), (4.6, 2.7, 4.2)), 2.5).add(Line([(12.5, s * 4.6, -1.6), (6.5, s * 7.7, -1.9), (.5, s * 8.3, -1.0), (-5.5, s * 6.9, -.4)], [1.2, 1.15, .95, 1.0]), 1.4).add(Line([(-1.5, s * 4.0, 7.2), (-3.4, s * 5.6, 12.0)], [2.5, 2.05]), 2.2).add(Ball((-3.4, s * 5.7, 12.0), (2.9, 2.9, 1.2), (1, 0, .25), (-.25, s * .3, 1)), .8)
        c.add(Line([(10.5, s * 4.3, -3.6), (17, s * 3.3, -4.4), (22, s * 2.7, -5.2)], [1.4, 1.2, 1.0]), 1.4).add(Line([(24, s * 1.9, -3.8), (30, s * 1.6, -4.9), (34, s * .9, -5.3)], [1.2, 1.1, .8]), 1.2)
    for s in (1, -1):
        c.cut(Ball((5.0, s * 7.6, 3.0), (3.3, 4.4, 3.1)), .9).cut(Ball((-1.8, s * 7.3, 1.2), (4.2, 1.8, 2.6)), 1.5).cut(Ball((10.8, s * 5.2, 1.6), (2.7, 1.3, 1.0), (1, 0, -.35)), .7)
        c.add(Ring((4.9, s * 6.9, 3.1), (.30, s, .10), 3.35, .72), .9)
    c.cut(Ball((29.5, 0, -1.2), (6.2, 1.75, 1.7), (1, 0, -.22)), .8).cut(Ball((-4, 0, -4.4), (5.5, 3.2, 2.6)), 1.5)
    c.ripple(lambda p: .16 * noise(p * [.5, 1, 1], 1.6, 3) - .42 * np.exp(-((p[:, 1] + .5 * noise(p, 1.4, 9)) / .16) ** 2) * (p[:, 2] > 2) - .34 * np.exp(-((p[:, 0] - 3.4 + .8 * noise(p, 1.6, 11)) / .17) ** 2) * (p[:, 2] > 3) - .38 * np.clip(noise(p, 2.6, 21) - .55, 0, 1))
    skull = worn(c.piece("skull", "deadbone", 13000, "Head"), dark=.18, gain=2.2); shade(skull, lambda v: (1 - .35 * smooth(-v[:, 0], -.02, .10) - .30 * smooth(noise(v * 100, 5, 4), .05, .5)) * (1 - .55 * np.exp(-((np.linalg.norm((v * 100 - [5, 0, 3]) * [1, 0, 1], axis=1) / 2.6) ** 4)) * (np.abs(v[:, 1]) < .072))); parts = [skull]
    xs = np.linspace(10.6, 21.5, 7)
    for s in (1, -1):
        for i, x in enumerate(xs):
            q = o.t.box("molar", np.array([x, s * np.interp(x, [10, 17, 22], [4.3, 3.35, 2.75]), np.interp(x, [10, 17, 22], [-5.1, -5.6, -6.3])]) / 100, np.array([.0080, .0052, .0088]), pitched(8, -s * 8), "deadbone", "Head", .3); q.keep = .6; parts.append(q)
        parts.append(teeth(np.array([[25.5, s * 2.3, -4.9], [28.6, s * 2.0, -5.5]]) / 100, [[.10, s * .12, -1], [.05, s * .10, -1]], [.042, .024], [.0058, .0045], "deadbone", "Head", np.array([[-1, 0, 0], [-1, 0, 0]]), 3, .25))
        parts.append(Piece("eye", *o.t.ball(np.array([4.6, s * 4.9, 2.9]) / 100, (.0095, .0085, .0095), 12, 8), "sapglow", "Head"))
    # Lower jaw on its own bone.
    j = Block((-14, -14, -22), (36, 14, 6), .40)
    for s in (1, -1):
        j.add(Line([(-4.5, s * 6.9, -2.2), (-4.2, s * 6.7, -6.2), (-1.0, s * 6.0, -9.6)], [1.25, 1.5, 1.7]), 1.2).add(Line([(-1.0, s * 6.0, -9.6), (6, s * 4.8, -10.2), (14, s * 3.6, -9.6), (21, s * 2.4, -9.0), (28, s * 1.3, -8.8), (31, s * .8, -8.3)], [1.7, 1.55, 1.35, 1.1, 1.1, .8]), 1.6)
    j.cut(Ball((9, 0, -10), (20, 1.0, 5)), .5).ripple(lambda p: .15 * noise(p, 1.6, 5)); jaw = shade(worn(j.piece("jaw", "deadbone", 3200, "Jaw"), dark=.35), lambda v: np.full(len(v), .92)); parts.append(jaw)
    for s in (1, -1):
        for x in np.linspace(8.5, 19.5, 6):
            q = o.t.box("molar", np.array([x, s * np.interp(x, [8, 21], [4.5, 2.5]), np.interp(x, [8, 21], [-8.4, -7.9])]) / 100, np.array([.0078, .0046, .0080]), pitched(-3, -s * 8), "deadbone", "Jaw", .3); q.keep = .6; parts.append(q)
    parts.append(teeth(np.array([[29.6, .9 * s * k, -8.0] for s in (1, -1) for k in (.7, 1.8)]) / 100, [.45, 0, 1], .017, .0042, "deadbone", "Jaw", None, 5))
    # Antlers: a heavy beam that sweeps out and back, then forward, with long tines.
    beam = np.array([(-3.2, 5.4, 11.5), (-9, 15, 20), (-13, 28, 31), (-8, 40, 46), (5, 47, 63), (15, 44, 82), (17, 36, 97)], float); rad = [.026, .023, .021, .0195, .017, .0135, .0035]
    tines = [(.05, [(5, 1, 3), (14, 0, 6), (21, -2, 14), (24, -3, 23)], .0125), (.20, [(6, 3, 3), (14, 6, 8), (19, 6, 17)], .0115), (.38, [(7, 1, 4), (17, 0, 9), (24, -3, 19), (26, -5, 29)], .0130), (.55, [(-6, 5, 3), (-13, 10, 9), (-16, 11, 19)], .0110), (.68, [(8, -3, 3), (17, -7, 9), (22, -10, 19)], .0115), (.82, [(-5, 5, 5), (-9, 9, 13), (-9, 10, 22)], .0095), (.90, [(6, -2, 6), (11, -5, 13)], .0080)]
    for s in (1, -1):
        rng = np.random.default_rng(5 + s); L = beam * [1, s, 1] / 100 + rng.normal(0, .007, beam.shape) * (np.arange(len(beam)) > 0)[:, None]; k = smooth_line(L, 9)
        def bone(line, r, sides, per=5, name="antler", base=.0, far=1.0):
            q = horn(line, r, "horncore", "Head", sides, .13, 0, name); n = len(smooth_line(line, 6)); u = np.r_[np.repeat(np.linspace(base, far, n), sides), far, base]; q.tone = np.clip(.42 + .62 * u ** 1.6 + .12 * noise(q.v * 100, 3, 8), .2, 1); q.keep = .8; return q
        parts.append(bone(L, rad, 12, base=0, far=.62)); parts.append(shade(lathe(L[0] - [0, 0, .004], L[1] - L[0], [(.022, -.010), (.034, -.004), (.036, .002), (.030, .008), (.024, .012)], "horncore", "Head", 16, "burr", ridge=.10, ridges=7), lambda v: np.full(len(v), .5)))
        for t, line, r in tines:
            i = int(t * (len(k) - 1)); p = np.vstack([k[i]] + [k[i] + (np.array(q) * [1, s, 1] + rng.normal(0, .8, 3)) / 100 for q in line]); parts.append(bone(p, [r, r * .95, r * .7, r * .12] if len(p) < 5 else [r, r * .97, r * .8, r * .5, r * .1], 8, base=.2 + .3 * t))
        # Velvet that came off in strips, moss, a red cord with a bell from a shrine he walked through.
        hang = k[[7, 11, 16, 20, 24, 29, 33, 38]]; parts.append(strand(np.repeat(hang, 3, 0) + rng.normal(0, .010, (24, 3)), 7 + s, (.07, .24), "mossgreen", "Head", "moss", .0045)); g = k[22]; parts.append(rod("cord", [g + [0, 0, .015], g + [.004, .010 * s, -.05], g + [.002, 0, -.12]], .0032, 5, "shrineredcord", "Head"))
        parts.append(lathe(g + [.002, 0, -.120], [0, 0, -1], [(.004, -.002), (.012, .004), (.017, .016), (.019, .032), (.024, .042), (.022, .043), (.014, .030)], "bronze", "Head", 14)); parts.append(rod("cord", np.array([k[21] + np.array([math.cos(a) * .021, math.sin(a) * .010, math.sin(a) * .019]) for a in np.linspace(0, TAU, 13)]), .0034, 5, "shrineredcord", "Head"))
    for q in parts:
        set_down(q, at, R)
    return parts, at + JAW @ R


def antlerking(_):
    o = Colossus(1.90, .8, 1.0, 20, gender=1, age=.62, muscle=.80, weight=.22, height=.70, ideal=.35, race=(.3, .4, .3), details={"torso/torso-vshape-incr": .8, "torso/torso-scale-horiz-incr": .55, "stomach/stomach-tone-incr": .8, "hands/*-hand-fingers-length-incr": .7, "hands/*-hand-scale-incr": .6, "neck/neck-scale-horiz-incr": .5, "arms/*-lowerarm-scale-horiz-decr": .2, "torso/torso-scale-depth-incr": .4})
    H, t, F = o.H, o.t, o.F; rng = np.random.default_rng(11); add = o.add; S, W, N, K = H["upperarm01.L"], o.waist, H["neck01"], H["lowerleg01.L"]
    # Body: hide of bark over long muscles, a hollow belly, roots wound round the limbs.
    cm = lambda p: np.asarray(p) * 100; hd = cm(H["head"]); b = grown(o, .85, 6, hd[2] + 16, 92); b.cut(Bar((0, 0, N[2] * 100 + 38), (60, 60, 30)), 1); b.add(Line([cm(N) - [2, 0, 4], cm(N) + [1, 0, 5], hd + [2.5, 0, 9]], [7.5, 6.8, 5.4]), 4)
    chest = cm([0, 0, S[2]]); fx = float(np.percentile(o.skin[(np.abs(o.skin[:, 2] - S[2] + .09) < .02) & (np.abs(o.skin[:, 1]) < .1)][:, 0], 97)) * 100
    for s in (1, -1):
        b.add(Ball((fx - 7.5, s * 9.5, chest[2] - 11), (6.5, 9.5, 6.5), (1, -s * .35, 0)), 3.5).add(Ball((-7.5, s * 10, chest[2] - 4), (6.5, 10, 12)), 5).add(Ball((-1.5, s * 7.5, chest[2] + 5), (6.5, 11, 5.5)), 5)
        for i in range(4):  # ribs
            z = chest[2] - 19 - 4.6 * i; b.add(Line([(-9, s * 14, z + 7), (0, s * 16.3 - i, z + 3), (8, s * 11.5 - i, z - .5), (fx - 6.5 - i, s * 4.5, z + 1.5)], [.8, 1.25, 1.15, .6]), 1.8)
    for i in range(7):
        b.add(Ball((-12.5, 0, chest[2] + 4 - 7.4 * i), (3.8, 2.0, 2.4), (1, 0, .3)), 2.4)
    b.cut(Ball((fx + 1.0, 0, W * 100 + 7.5), (8.0, 8.5, 10)), 5)
    roots = []
    for s, sd in ((1, "L"), (-1, "R")):
        for (p, q), r0, seed in (((f"upperarm01.{sd}", f"lowerarm01.{sd}"), 5.6, 1), ((f"lowerarm01.{sd}", f"wrist.{sd}"), 4.6, 2), ((f"upperleg01.{sd}", f"lowerleg01.{sd}"), 9.4, 3), ((f"lowerleg01.{sd}", f"foot.{sd}"), 6.2, 4)):
            A, B_ = cm(H[p]), cm(H[q]); d = norm(B_ - A); x = norm(np.cross(d, [.3, .9, .1])); y = np.cross(d, x); L = np.linalg.norm(B_ - A); rg = np.random.default_rng(seed * 7 + s)
            for j in range(4):
                u = np.linspace(rg.uniform(-.05, .2), rg.uniform(.8, 1.02), 9); a = rg.uniform(0, TAU) + u * rg.uniform(1.2, 3.4) * rg.choice([-1, 1]); r = r0 * (1.05 - .30 * u) * rg.uniform(.92, 1.08); roots.append(Line(A + np.outer(u * L, d) + np.outer(np.cos(a) * r, x) + np.outer(np.sin(a) * r, y), np.interp(np.linspace(0, 1, 9), [0, .5, 1], [1.4, 1.1, .6]) * rg.uniform(.8, 1.2)))
    for j in range(9):
        a = rng.uniform(-1.9, 1.9, 1)[0] if j < 6 else rng.uniform(2.2, 4.0); u = np.linspace(0, 1, 9); z = W * 100 - 6 + u * 46; c = o.trunk_(W - .10, S[2], n=12); q = c.point(a + .7 * np.sin(u * 4 + j) * .5, z / 100, .002) * 100; roots.append(Line(q, np.interp(u, [0, .4, 1], [1.5, 1.1, .5])))
    for r in roots:
        b.add(r, 1.3)
    b.soften(.30); b.ripple(lambda p: .55 * noise(p * [1, 1, .22], 2.0, 1) + .32 * noise(p * [1, 1, .3], .95, 2) + .5 * noise(p, 7, 3) - .55 * np.clip(noise(p * [1, 1, .25], 3.4, 6) - .45, 0, 1))
    body = limbless(b.piece("body", "barkskin", 34000), o, 1.95, 1.80); body.keep = .82; worn(body, dark=.30, gain=1.3); body.grain = 3.2
    add(body, grown_over(body, lambda c, n: (n[:, 2] > .05 - .45 * noise(c * 100, 7, 31)) & (noise(c * 100, 11, 30) > .18) & (c[:, 2] > .35), "mossgreen"))
    # Something still burns behind the ribs.
    add(Piece("ember", *t.ball(np.array([fx / 100 - .085, 0, W + .095]), (.030, .045, .055), 14, 10), "sapglow", "Waist"))
    for p in hands(o, "barkskin", .0040, 1.90, .55, "horncore", .034):
        add(shade(p, lambda v: np.full(len(v), .62)))
    # Legs end in cloven hooves with long hair over them.
    for s, sd in ((1, "L"), (-1, "R")):
        f = H[f"foot.{sd}"]; x = norm((o.h.tail[f"foot.{sd}"] - f) * [1, 1, 0]); y = np.array([-x[1], x[0], 0]); R = np.stack([x, y, UP]); c = Block((-14, -12, -1), (22, 12, 20), .45); c.add(Line([(-1.5, 0, 17), (1.2, 0, 11), (4.0, 0, 7.5)], [5.0, 4.4, 4.6]), 1)
        for e in (1, -1):
            c.add(Loft([(1.5, e * 2.9, 8.2, 3.0, 3.2, 3.0), (4.5, e * 3.2, 5.4, 3.5, 4.4, 4.0), (8.5, e * 3.3, 3.4, 3.6, 4.6, 3.6), (13.5, e * 2.9, 1.9, 2.7, 3.0, 2.1), (16.8, e * 2.0, 1.0, 1.0, 1.2, 1.0)]), .8).add(Ball((-3.6, e * 3.2, 6.4), (1.6, 1.5, 2.6)), 1.0)
        c.cut(Bar((8, 0, -3), (30, 30, 3.0)), .3); hoof = c.piece("hoof", "horncore", 2600, "Foot" + sd); hoof.v = hoof.v / 1.0; shade(worn(hoof, dark=.4), lambda v: .42 + .25 * smooth(v[:, 2], .02, .13)); set_down(hoof, [f[0] - x[0] * .02, f[1] - x[1] * .02, 0], R); add(hoof)
        P = np.array([[math.cos(a) * .055, math.sin(a) * .052, z] for z in (.115, .155, .20) for a in np.linspace(0, TAU, 27)[:-1]]) @ R + [f[0], f[1], 0]; O = norm((P - [f[0], f[1], 0]) * [1, 1, 0]); add(pelt("feather", "stagfur", P, O, [0, 0, -1], (.07, .12), .015, .0045, 20 + s, "Foot" + sd, .30, .3))
    # Fur: the outside of the shins and thighs, the hips, and a heavy mantle over shoulders and back.
    skin = Piece("skin", body.v, body.f, "barkskin"); down = lambda p, n: np.array([-.25, 0, -1.0]) + n * [.3, .3, 0]
    q, n = scatter(skin, 620, rng, lambda c, n: (c[:, 2] < K[2] + .30) & (c[:, 2] > .15) & (np.abs(c[:, 1]) < .5) & ((n[:, 0] < .35) | (c[:, 2] < K[2] - .22))); add(pelt("legfur", "stagfur", q, n, down, (.08, .16), .017, .0045, 31, "body", .22, .5, wild=.20))
    def mantle(c, n):
        r = np.hypot(c[:, 0] + .02, c[:, 1]); return (c[:, 2] > S[2] - .115 + .10 * (c[:, 0] > .05)) & (np.abs(c[:, 1]) < S[1] + .115) & (o.t.part[cKDTree(o.t.v).query(c)[1]] != "none")
    away = lambda p, n: norm(np.stack([p[:, 0] + .03, p[:, 1] * 1.6, np.full(len(p), -.10)], 1)) + [0, 0, -.55]
    q, n = scatter(skin, 1250, rng, lambda c, n: mantle(c, n) & (c[:, 2] < N[2] + .03)); add(pelt("mantle", "stagfur", q + n * .008, n, away, (.13, .24), .021, .0055, 5, "body", .50, .85, 5))
    q, n = scatter(skin, 520, rng, lambda c, n: (c[:, 2] > N[2] - .045) & (np.hypot(c[:, 0], c[:, 1]) < .17)); add(pelt("ruff", "stagpale", q + n * .012, n, away, (.13, .21), .018, .005, 6, "Chest", .70, .7, 5)); q, n = scatter(skin, 420, rng, lambda c, n: (c[:, 2] > N[2] + .010) & (c[:, 2] < H['head'][2] + .075) & ((c[:, 0] < H['head'][0] + .010) | (c[:, 2] < H['head'][2] + .015))); add(pelt("nape", "stagpale", q, n, away, (.09, .16), .017, .0045, 8, "Neck", .7, .6))
    q, n = scatter(skin, 260, rng, lambda c, n: (np.abs(c[:, 1]) < .09) & (c[:, 0] < -.02) & (c[:, 2] > W) & (c[:, 2] < S[2])); add(pelt("spinefur", "stagfur", q, n, [-.1, 0, -1], (.12, .20), .019, .005, 9, "body", .5, .5))
    for sd in "LR":  # cuffs
        a, c = H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; q, n = scatter(skin, 170, rng, lambda p, m, a=a, c=c: (np.linalg.norm(p - (a + (c - a) * .16), axis=1) < .10)); add(pelt("cuff", "stagfur", q, n, c - a, (.08, .14), .016, .0045, 12, "body", .30, .25))
    fur = [p for p in o.out if p.name in ("mantle", "ruff")]; every = join("m", [(p.v, p.f) for p in fur], "stagfur")
    for mat, k, seed in (("autumn", 95, 3), ("amberleaf", 60, 4)):
        rg = np.random.default_rng(seed); q, n = scatter(every, k, rg, lambda c, n: (n[:, 2] > .2) & (c[:, 2] < N[2] + .02)); add(leaves("leaf", mat, q, norm(n + [0, 0, .6]), (.050, .095), seed))
    # Waist: a belt of twisted roots, a deer hide in front and behind, small skulls and red cords.
    c = o.trunk_(W - .14, W + .06, n=8)
    for j in range(3):
        a = np.linspace(0, TAU, 60); add(rod("rootbelt", np.vstack([c.point(a, W - .025 + .016 * np.sin(a * 5 + j * 2.1) + .008 * (j - 1), .018 + .008 * np.cos(a * 5 + j * 2.1))]), .0135 - .002 * j, 6, "rootwood", "Pelvis", False))
    body_ = t.v[np.isin(t.part, ["legL", "legR", "shinL", "shinR"])] * [1.20, 1.12, 1]; low = K[2] - .02
    for gap, seed, amount, short in ((292, 5, .9, .0), (262, 6, 1.0, -.06)):
        p = t.skirt("hideloin", W - .01, low + short, 1.35, gap, 3, .02, expand=.02, frames=30, clouds=[torso_only(t, t.v), body_], keep=1.0, bend=2.2, rows=40, cols=30); p = dress_tear(p, amount, low + short, low + short + .26, seed)
        if seed == 6:
            p.v = p.v * [-1, 1, 1]; p.f = [q[::-1] for q in p.f]; p.uv = [u[::-1] for u in p.uv] if p.uv is not None else None
        add(p)
    q, n = scatter(skin, 420, rng, lambda c, n: (np.abs(c[:, 2] - W + .045) < .035) & (np.abs(c[:, 1]) < .25)); add(pelt("hipfur", "stagfur", q + n * .012, n, [0, 0, -1], (.10, .24), .019, .005, 14, "skirt", .30, .6))
    parts, hinge = stag(o); add(parts); t.more["Jaw"] = (hinge, F["Head"][1]); print("jaw", np.round((hinge - F["Head"][0]) @ F["Head"][1].T * [100, -100, 100], 2)); return t, merge(o.out), None, None
