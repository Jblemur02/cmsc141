"""The Keel Eater: a drowned hulk with a whale's jaw and a long tail, grown through by the ship it swallowed."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, surface, tear as rip, torso_only
from mathutils import Vector

FABRIC.update({
    "drowned": ("Plain", (.185, .262, .238), .66, 0, 1), "algae": ("Plain", (.150, .185, .060), .95, 0, 1), "palebelly": ("Plain", (.50, .50, .385), .62, 0, 1), "maw": ("Plain", (.36, .050, .058), .45, 0, 1), "fishtooth": ("Plain", (.90, .84, .62), .55, 0, .5), "barnacle": ("Rock", (1.75, 1.72, 1.55), 1.05, 0, .5), "weed": ("Hair", (.070, .098, .038), .55, 0, 1), "weedpale": ("Hair", (.135, .150, .058), .55, 0, 1),
    "finskin": ("Plain", (.115, .235, .245), .50, 0, 1), "wreck": ("Timber", (1.15, 1.02, .90), .95, 0, 1), "rustiron": ("Plain", (.30, .165, .105), 1.1, .55, .6), "ropewet": ("Rope", (.62, .55, .42), 1.0, 0, 1), "sailrag": ("Cloth", (.40, .385, .31), 1, 0, 1), "deeplight": ("Glow", (.10, .85, 1.0), 2.6, 0, 0), "claw": ("Plain", (.115, .105, .090), .45, 0, .5), "pupil": ("Plain", (.01, .012, .015), .2, 0, 0),
})
LINKS = (.52, .48, .44)


def maw(o):
    """Head and lower jaw round the head joint. Centimetres, X forward."""
    at, R = o.H["head"] + [.045, 0, .015], pitched(9); parts = []; W_ = lambda x: float(np.interp(x, [-16, -4, 10, 22, 31, 36], [15, 18.6, 18.2, 13.8, 8.3, 4.2])); under = lambda x: float(np.interp(x, [-8, 10, 24, 34], [-3.2, -1.4, -.9, -1.2]))
    c = Block((-28, -30, -16), (42, 30, 30), .60)
    c.add(Loft([(-20, 0, 1, 12, 9, 9), (-14, 0, 2.5, 15.5, 11, 13), (-4, 0, 4, 19, 13, 12), (10, 0, 4, 18.5, 11.5, 7, 2.4, 2.4), (22, 0, 2.5, 14, 8.5, 5.4, 2.3, 2.4), (31, 0, 1, 8.5, 5.6, 4), (36, 0, .3, 4.4, 3.2, 2.6)]), 1)
    for s in (1, -1):
        c.add(Line([(29, s * 4.4, 4.6), (24, s * 8.4, 7.4), (17.5, s * 13.0, 11.0), (8, s * 16.4, 13.4), (-3, s * 16.0, 13.2), (-14, s * 11, 9.5)], [1.4, 2.1, 2.9, 2.9, 2.5, 1.6]), 3.0).add(Line([(33, s * 6.2, -.6), (24, s * 12.6, .2), (12, s * 17.6, .2), (0, s * 18.4, -2.0), (-9, s * 16.2, -5.6)], [1.5, 1.7, 1.9, 1.9, 1.6]), 1.8)
        c.cut(Ball((17.6, s * 13.8, 6.6), (3.5, 3.4, 2.5)), .9).add(Line([(23.5, s * 9.2, 6.6), (20.5, s * 12.9, 8.4), (16.5, s * 15.6, 9.6), (12.5, s * 16.8, 9.4)], [.9, 1.35, 1.45, 1.0]), 1.2).add(Line([(22.6, s * 10.6, 4.6), (18.5, s * 15.0, 4.0), (13.5, s * 16.9, 5.0)], [.7, .95, .7]), 1.0).cut(Ball((24.5, s * 9.3, 6.0), (1.9, 2.0, 1.6)), .8).cut(Ball((9.5, s * 17.6, 8.0), (2.1, 2.0, 1.7)), .8).cut(Ball((34.6, s * 2.2, 2.6), (1.5, .8, .9), (.8, s * .4, .5)), .5)
        for i in range(4):  # gills
            c.cut(Line([(-10.5 - 2.7 * i, s * 17.5, 5.5), (-9.3 - 2.7 * i, s * 18.2, 0), (-9.8 - 2.7 * i, s * 16.0, -6)], [.35, .62, .35]), .7)
    c.cut(Loft([(-14, 0, -13, 12, 4.4, 12), (-6, 0, -11, 15.4, 4.6, 12), (10, 0, -6.4, 15.6, 5.8, 14), (24, 0, -5, 10.8, 5.0, 14), (34, 0, -4.4, 5.0, 3.6, 14), (40, 0, -4.4, 3.4, 3.0, 14)]), 1.2)
    c.ripple(lambda p: .30 * noise(p, 2.2, 1) + .16 * noise(p, 1.0, 2) + .55 * (np.clip(.34 - cells(p, 4.2, 3)[0][:, 0], 0, 1) * (p[:, 2] > 4)) * 1.8); head = worn(c.piece("head", "drowned", 17000, "Head"), dark=.25, gain=1.5); shade(head, lambda v: (.52 + .48 * smooth(-v[:, 2], -.13, .02)) * (1 - .30 * smooth(noise(v * 100, 6, 40), .0, .5))); parts.append(head); parts.append(grown_over(head, lambda c, n: (n[:, 2] > .15 - .3 * noise(c * 100, 3, 13)) & (noise(c * 100, 7, 14) > .22), "algae", .0016, "algae", .15))
    m = head.v[:, 2] * 100 < -.2; parts.append(grown_over(head, lambda c, n: (n[:, 2] < -.35) & (c[:, 2] < .012) & (c[:, 0] > -.15) & (np.abs(c[:, 1]) * 100 < np.interp(c[:, 0] * 100, [-16, -4, 10, 22, 31, 36], [13, 16.2, 15.8, 11.4, 6.2, 2.4])), "maw", .0012, "palate", 0))
    j = Block((-24, -30, -30), (44, 30, 6), .60); j.add(Loft([(-12, 0, -13.0, 16.5, 4.0, 6), (4, 0, -12.2, 18.4, 5.2, 8.5, 2.5, 2.2), (18, 0, -11.8, 15.6, 5.2, 7.8, 2.4, 2.2), (30, 0, -10.6, 10, 4.8, 6), (37.5, 0, -8.6, 4.6, 3.2, 4)]), 1)
    j.cut(Loft([(-18, 0, -9.0, 11, 5, 5.5), (-4, 0, -8, 14.4, 5, 7), (8, 0, -6.2, 15.4, 5, 10), (19, 0, -6, 12.4, 5, 9.4), (29, 0, -5.4, 7.2, 5, 7.4), (35, 0, -4, 2.6, 4, 4.2)]), 1.0)
    for s in (1, -1):
        j.add(Line([(-13, s * 15.0, -9.8), (0, s * 17.4, -9.2), (12, s * 16.3, -7.6), (24, s * 12.0, -6.6), (33, s * 6.6, -5.8), (37, s * 2.2, -5.6)], [2.2, 2.0, 1.8, 1.7, 1.6, 1.5]), 1.6).add(Ball((-13, s * 14.8, -8.6), (4.6, 2.6, 5.0)), 2.5)
    j.add(Loft([(0, 0, -13, 6.5, 3.6, 3), (12, 0, -13.4, 6.2, 4.4, 3), (22, 0, -13.0, 3.8, 3.4, 2)]), 2.5); j.ripple(lambda p: .28 * noise(p, 2.2, 5) + .14 * noise(p, 1.0, 6) - .55 * np.exp(-((np.sin(p[:, 1] * 1.25) - 1) / .35) ** 2) * (p[:, 2] < -12.5)); jaw = worn(j.piece("jaw", "drowned", 11000, "Jaw"), dark=.25, gain=1.4); parts.append(jaw)
    inner = lambda c: np.abs(c[:, 1]) * 100 < np.interp(c[:, 0] * 100, [-14, 0, 12, 24, 33, 37], [13.6, 16.0, 14.9, 10.6, 5.4, 1.4]); parts.append(grown_over(jaw, lambda c, n: (n[:, 2] > -.35) & (c[:, 2] < -.040) & inner(c) & (n[:, 2] + .6 > 0) & ((c * n * [1, 1, 0]).sum(1) < .05), "maw", .0012, "tongue", 0)); parts.append(grown_over(jaw, lambda c, n: (n[:, 2] < -.12 + .35 * noise(c * 100, 6, 8)) & (c[:, 2] < -.118), "palebelly", .0012, "chin", 0))
    rng = np.random.default_rng(3)
    for s in (1, -1):
        x = np.linspace(1, 33.5, 13); y = np.array([W_(q) - .9 for q in x]); L = np.interp(x, [0, 14, 25, 34], [2.2, 4.4, 6.6, 4.2]) * np.where(np.arange(13) % 2, .62, 1.0); parts.append(teeth(np.stack([x, s * y, np.interp(x, [0, 12, 34], [-3.6, -1.0, -1.0])], 1) / 100, np.stack([np.full(13, .12), np.full(13, s * .10), np.full(13, -1)], 1), L / 100 * 1.15, .0030 + L / 100 * .125, "fishtooth", "Head", np.stack([np.full(13, -.6), np.full(13, -s * .8), np.zeros(13)], 1), int(5 + s), .16))
        x = np.linspace(2.5, 36, 12); y = np.array([np.interp(q, [0, 12, 24, 33, 37], [17.4, 16.3, 12.0, 6.6, 2.4]) for q in x]); L = np.interp(x, [0, 16, 27, 37], [2.0, 3.8, 6.2, 4.6]) * np.where(np.arange(12) % 2, 1.0, .58); parts.append(teeth(np.stack([x, s * y, np.interp(x, [0, 12, 37], [-8.6, -6.4, -5.2])], 1) / 100, np.stack([np.full(12, .16), np.full(12, s * .16), np.full(12, 1)], 1), L / 100 * 1.15, .0030 + L / 100 * .120, "fishtooth", "Jaw", np.stack([np.full(12, -.6), np.full(12, -s * .8), np.zeros(12)], 1), int(9 + s), .16))
        for q, r in (((17.0, s * 12.9, 6.7), 2.45), ((24.2, s * 8.6, 6.0), 1.15), ((9.4, s * 16.7, 8.0), 1.30)):
            q = np.array(q) / 100; d = norm(np.array([.62, s * .74, .10])); parts.append(Piece("eye", *o.t.ball(q, np.ones(3) * r / 100, 18, 12), "deeplight", "Head")); parts.append(Piece("slit", *o.t.ball(q + d * r / 100 * .74, np.array([r / 100 * .30, r / 100 * .20, r / 100 * .74]), 10, 7, np.stack([d, norm(np.cross(UP, d)), norm(np.cross(d, np.cross(UP, d)))])), "pupil", "Head"))
        # Side frills.
        a = np.radians(np.linspace(74, -48, 7)); root = np.stack([-13 - 1.5 * np.cos(a * 1.2), s * (16.6 + .6 * np.cos(a)), 2 + 9.5 * np.sin(a)], 1) / 100; tip = root + np.stack([-.13 - .02 * np.cos(a), s * (.05 + .13 * np.cos(a)), .17 * np.sin(a)], 1) * (1.0 + .25 * np.cos(a))[:, None]; parts += fan(root, tip, "finskin", "Head", seed=3)
        parts.append(strand(np.array([[30, s * 6.6, -13.5], [22, s * 10, -16], [12, s * 11.5, -18]]) / 100, 5 + s, (.07, .13), "drowned", "Jaw", "barbel", .0052, .10, 7, 6))
    # The light it fishes with.
    parts.append(horn(np.array([(6, 0, 14.5), (10, 0, 25), (20, 1, 34), (33, 2, 34), (40, 2, 27)]) / 100, [.0150, .0100, .0070, .0055, .0050], "drowned", "Head", 8, name="lure")); parts.append(lathe(np.array([40, 2, 27.5]) / 100, [.25, 0, -1], [(.006, -.004), (.013, .004), (.012, .012), (.018, .020)], "drowned", "Head", 12)); parts.append(Piece("bulb", *o.t.ball(np.array([40.8, 2, 23.6]) / 100, (.022, .022, .028), 14, 10), "deeplight", "Head")); parts.append(strand(np.array([[40.8 + a, 2 + b, 22] for a, b in ((0, 1.2), (1, -.8), (-1, -.4))]) / 100, 8, (.05, .10), "finskin", "Head", "thread", .0022, .2))
    for i, x in enumerate(np.linspace(12, -20, 7)):  # crest
        z = np.interp(x, [-20, -14, -4, 10, 22], [9, 13, 16.6, 15, 10.6]); L = 6 + 5 * math.sin(math.pi * (i + .6) / 7); parts.append(horn(np.array([(x + 1, 0, z - 1.5), (x - 1.5, 0, z + L * .55), (x - 5.5, 0, z + L)]) / 100, [.016, .010, .001], "claw", "Head", 7, name="spine"))
    q, n = scatter(head, 120, rng, lambda c, n: (n[:, 2] > .1) & (c[:, 2] > .06) & (noise(c * 100, 9, 12) > .02)); parts.append(barnacles(q, n, (.006, .015), 4, follow="Head"))
    for q in parts:
        set_down(q, at, R)
    return parts, at + np.array([-.115, 0, -.045]) @ R


def keeleater(_):
    o = Colossus(1.70, .75, .9, 26, gender=1, age=.55, muscle=.95, weight=.85, height=.5, ideal=.2, race=(.3, .4, .3), details={"torso/torso-scale-horiz-incr": .9, "torso/torso-scale-depth-incr": .7, "torso/torso-vshape-incr": .5, "hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-diameter-incr": .9, "hands/*-hand-fingers-length-incr": .5, "arms/*-lowerarm-scale-horiz-incr": .7, "arms/*-lowerarm-muscle-incr": 1.0, "arms/*-upperarm-shoulder-muscle-incr": 1.0, "neck/neck-scale-horiz-incr": 1.0})
    H, t, F = o.H, o.t, o.F; add = o.add; S, W, N, K = H["upperarm01.L"], o.waist, H["neck01"], H["lowerleg01.L"]; cm = lambda p: np.asarray(p) * 100; rng = np.random.default_rng(4); sz, wz = S[2] * 100, W * 100; hd = cm(H["head"])
    b = grown(o, .95, 6, hd[2] + 8, 95); b.cut(Bar((0, 0, N[2] * 100 + 36), (60, 60, 30)), 1); b.add(Loft([(-6, 0, sz - 4, 17, 14, 16), (-2, 0, sz + 6, 15, 13, 15), (2, 0, hd[2] - 2, 13, 12, 12)], (1, 0, 0)), 5)
    b.add(Ball((-13, 0, sz - 1), (15, 27, 17)), 7).add(Ball((8, 0, wz + 7), (15, 20, 17)), 6).add(Ball((7, 0, sz - 14), (13, 22, 13)), 6).add(Ball((-3, 0, wz - 8), (17, 20, 12)), 6)
    for s, sd in ((1, "L"), (-1, "R")):
        a, e, w = cm(H[f"upperarm01.{sd}"]), cm(H[f"lowerarm01.{sd}"]), cm(H[f"wrist.{sd}"]); h, k, f = cm(H[f"upperleg01.{sd}"]), cm(H[f"lowerleg01.{sd}"]), cm(H[f"foot.{sd}"])
        b.add(Ball(a + [-1, s * 1, 1], (12, 11.5, 12)), 5).add(Line([a, a * .55 + e * .45, e], [9.0, 8.6, 6.6]), 4).add(Line([e, e * .7 + w * .3, w], [6.8, 8.6, 5.6]), 4).add(Line([h + [0, s * 1, -2], h * .5 + k * .5, k + [0, 0, 3]], [12.5, 11.2, 8.0]), 5).add(Line([k, k * .65 + f * .35 + [-2, 0, 0], f + [0, 0, 3]], [8.2, 8.8, 5.8]), 4)
        b.add(Ball(e + (a - e) * .02 + [-4, 0, 0], (4.4, 3.6, 4.4)), 2).add(Ball(k + [6, 0, 1], (4.0, 5.4, 6.0)), 2.5)
    b.soften(.5); joint = [np.array([-.125, 0, F["Pelvis"][0][2] - .015])]
    down = [np.array([-math.sqrt(1 - q * q), 0, -q]) for q in (.70, .56, .36)]
    for d, L in zip(down, LINKS):
        joint.append(joint[-1] + d * L)
    belly = lambda p: smooth(p[:, 0], 0, 9) * smooth(p[:, 2], wz - 16, wz - 4) * (1 - smooth(p[:, 2], sz - 14, sz - 4)) * (1 - smooth(np.abs(p[:, 1]), 15, 21))
    def hide(p):
        q = cells(p, 5.4, 3)[0]; back = np.clip(smooth(-p[:, 0], -3, 7) + smooth(np.abs(p[:, 1]), 24, 34), 0, 1) * (p[:, 2] > K[2] * 100 - 5); return .28 * noise(p, 2.4, 1) + .14 * noise(p, 1.15, 2) + .75 * noise(p, 9, 7) + 1.15 * back * smooth(q[:, 1] - q[:, 0], .02, .34) - .50 - .75 * belly(p) * np.exp(-((np.sin(p[:, 1] * .95) - 1) / .42) ** 2)
    b.ripple(hide); body = limbless(b.piece("body", "drowned", 38000), o, 1.94, 1.84); body.keep = .85; body.grain = 3.0; worn(body, dark=.25, gain=1.4); shade(body, lambda v: (.55 + .45 * np.clip(smooth(v[:, 0], -.10, .12) + smooth(-v[:, 2], -.60, -.2), 0, 1)) * (1 - .32 * smooth(noise(v * 100, 7, 41), .0, .5)))
    add(body, grown_over(body, lambda c, n: belly(c * 100) + .18 * noise(c * 100, 4, 9) > .5, "palebelly", .0016, "belly", 0), grown_over(body, lambda c, n: (n[:, 2] > -.05 - .5 * noise(c * 100, 4, 15)) & (noise(c * 100, 10, 16) > .20) & (belly(c * 100) < .2), "algae", .0016, "algae", .15)); skin = Piece("skin", body.v, body.f, "drowned"); near = o.part_of(body.v); core = body.v[np.isin(near, ["torso", "legL", "legR"])]; tree = surface([skin])
    # Tail.
    q = np.array(joint) * 100; c = Block((q[-1][0] - 8, -22, 2), (4, 22, q[0][2] + 22), .85); r = [(q[0] + [13, 0, 3], 15, 14), (q[0], 14.5, 13.5), (q[0] * .5 + q[1] * .5, 12.2, 12), (q[1], 9.6, 10), (q[1] * .5 + q[2] * .5, 7.6, 8.4), (q[2], 6.0, 7.2), (q[2] * .5 + q[3] * .5, 4.0, 5.4), (q[3], 1.8, 3.0)]; c.add(Loft([(*p, w, h, h * .92) for p, w, h in r]), 1)
    c.ripple(lambda p: .22 * noise(p, 2.2, 1) + .12 * noise(p, 1.1, 2) + 1.0 * smooth(np.diff(cells(p, 5.0, 5)[0], axis=1)[:, 0], .02, .34) - .5); tail = c.piece("tail", "drowned", 11000); tail.grain = 3.0; worn(tail, dark=.28, gain=1.3); shade(tail, lambda v: .82 - .26 * smooth(noise(v * 100, 7, 42), .0, .5)); names = ["Tail1", "Tail2", "Tail3"]; long = lambda p: along_chain(p, joint, names, .10, "Pelvis"); add(long(tail)); add(long(grown_over(tail, lambda c, n: n[:, 2] < -.55 + .3 * noise(c * 100, 5, 3), "palebelly", .0014, "tailbelly", 0)))
    for k, d in enumerate(down):
        t.more[names[k]] = (joint[k], aim(d, (0, 0, 1)))
    top = lambda u: (np.array([np.interp(u, np.linspace(0, 1, 8), [x[0][i] for x in r]) for i in range(3)]) + np.array([.5, 0, .86]) * np.interp(u, np.linspace(0, 1, 8), [x[2] for x in r])) / 100
    for u in np.linspace(.14, .80, 9):
        p = top(u); L = .09 - .05 * u; add(long(horn([p - [.0, 0, .02], p + [-L * .5, 0, L * .7], p + [-L * 1.2, 0, L * 1.0]], [.017 - .008 * u, .010 - .004 * u, .001], "claw", "body", 7, name="spine")))
    e = joint[-1]; d = down[-1]; up = norm(np.array([0, 0, 1.0]) - d * d[2]); a = np.radians(np.linspace(100, -84, 9)); root = e + np.outer(np.cos(a), d) * .01 - d * .10 + np.outer(np.sin(a), up) * .034; tip = e - d * .04 + np.outer(.13 + .17 * np.abs(np.sin(a)) ** 1.5, d) + np.outer(np.sin(a) * np.where(np.sin(a) < 0, .035, .27), up); add([along_chain(p, joint, names, .10, "Pelvis") for p in fan(root, tip, "finskin", "body", seed=6, name="fluke")])
    # Hands with webs, feet with three clawed toes.
    heels = {}
    for p in hands(o, "drowned", .0060, 1.90, .7, "claw", .042):
        add(p)
    for sd in "LR":
        fi = [H[f"finger{i}-1.{sd}"] * .15 + H[f"finger{i}-2.{sd}"] * .85 for i in range(2, 6)]; ro = [H[f"finger{i}-1.{sd}"] for i in range(2, 6)]; add([p for p in fan(ro, fi, "finskin", "Hand" + sd, .0012, .30, "web", None, 3, 0) if p.name == "web"])
        f = H[f"foot.{sd}"]; x = norm((o.h.tail[f"foot.{sd}"] - f) * [1, 1, 0]); R = np.stack([x, [-x[1], x[0], 0], UP]); c = Block((-14, -16, -1), (28, 16, 20), .6); c.add(Line([(-.5, 0, 9.5), (.5, 0, 7.5), (3, 0, 5.5)], [5.4, 5.8, 5.6]), 1).add(Ball((-6, 0, 4), (4, 4.4, 4.2)), 3); z = []
        for a in (-26, 0, 26):
            u = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]); c.add(Line([u * 2 + [0, 0, 5.5], u * 12 + [0, 0, 5.2], u * 20 + [0, 0, 2.6]], [3.8, 3.1, 2.3]), 1.8); z.append((u * 20 + [0, 0, 2.8], u))
        c.cut(Bar((8, 0, -3), (40, 40, 3.0)), .3).ripple(lambda p: .22 * noise(p, 1.8, 4)); foot = worn(c.piece("foot", "drowned", 3600, "Foot" + sd), dark=.3); set_down(foot, [f[0], f[1], 0], R); add(foot); heels[sd] = foot.v; base = np.array([f[0], f[1], 0])
        for p, u in z:
            add(shade(rod("claw", (np.array([p - u * 1.5, p + u * 3 + [0, 0, .8], p + u * 7 + [0, 0, -2.2]]) / 100) @ R + base, [.019, .014, .001], 8, "claw", "Foot" + sd), lambda v: np.full(len(v), .9)))
        add([p for p in fan([(z[i][1] * 6 + [0, 0, 4]) / 100 @ R + base for i in range(3)], [(z[i][1] * 21 + [0, 0, 1.4]) / 100 @ R + base for i in range(3)], "finskin", "Foot" + sd, .003, .35, "web", None, 2, 0) if p.name == "web"])
    # The wreck: keel, ribs that close round him, some strakes, bolts.
    on = lambda p, r=0.0: (lambda h: np.array(h[0]) + np.array(h[1]) * r)(tree.find_nearest(Vector(p)))
    zb = np.array([W - .06, W + .10, S[2] - .12, S[2] + .02]); xb = [float(tree.ray_cast(Vector((-1, .0, z)), Vector((1, 0, 0)))[0][0]) for z in zb]; keel = np.array([(xb[0] - .010, 0, zb[0]), (xb[1] - .012, 0, zb[1]), (xb[2] - .012, 0, zb[2]), (xb[3] - .020, 0, zb[3]), (xb[3] - .035, 0, S[2] + .20), (xb[3] + .045, 0, S[2] + .42), (xb[3] + .17, 0, S[2] + .56)]); add(shade(beam("keel", keel, np.linspace(.085, .060, 25), np.linspace(.095, .070, 25), (-1, 0, 0), "wreck", "Chest", .18, per=4, rough=.0022, seed=2), lambda v: .72 + .28 * smooth(v[:, 2], W, S[2] + .4)))
    ends = {}
    for i, z in enumerate(np.linspace(W + .10, S[2] + .10, 5)):
        for s in (1, -1):
            x0 = float(np.interp(z, zb, xb)) - .030; reach = (1.0, .82, 1.0, .70, .92)[i] if s > 0 else (.80, 1.0, .66, 1.0, .78)[i]; g = np.linspace(0, 1, 7) * reach; a = g * 1.5; ry = .44; p = np.stack([x0 - .10 * np.sin(a * 1.4) + .17 * g ** 2, s * (np.sin(a) ** .9) * ry * (.80 + .07 * i), z + .02 + .20 * g ** 2.2 * (.4 + .25 * i)], 1); q = beam("shiprib", p, np.linspace(.050, .030, 25), np.linspace(.044, .026, 25), np.stack([np.full(25, -1.0), s * np.linspace(0, .9, 25), np.linspace(0, .5, 25)], 1), "wreck", "Chest", .2, per=4, rough=.0018, seed=i * 2 + s + 1); add(shade(q, lambda v, s=s, y=ry: .66 + .34 * smooth(np.abs(v[:, 1]), 0, y))); ends[i, s] = p
            add(lathe(p[0] + np.array([-.030, s * .035, 0]), [-1, 0, 0], [(.013, -.004), (.013, .006), (.008, .010), (0, .011)], "rustiron", "Chest", 8))
    for i, s, a, bb in ((0, 1, 2, 5), (2, -1, 1, 4), (1, -1, 2, 5), (3, 1, 1, 3)):
        p, q = ends[i, s], ends[i + 1, s]
        for k in range(2):
            w = .28 + .34 * k; line = np.array([p[j] * (1 - w) + q[j] * w for j in range(a, bb + 1)]); add(shade(beam("strake", line + [-.026, 0, 0], .056, .014, (-1, s * .25, 0), "wreck", "Chest", .15, per=4, rough=.0022, seed=i * 5 + k), lambda v: np.full(len(v), .80 + .1 * k)))
    # Iron girdle with the rings his chains run to, shackles, rope.
    hoop = Round(t, [core], [0, 0, 0], UP, np.linspace(S[2] - .26, S[2] - .08, 6), pad=.0, ease=3); g = np.linspace(0, TAU, 57)[:-1]; z = S[2] - .165; p = hoop.point(g, z, .010); add(shade(beam("girdle", np.vstack([p, p[:1]]), .070, .016, np.vstack([(p - [0, 0, z]) * [1, 1, 0], ((p - [0, 0, z]) * [1, 1, 0])[:1]]).repeat(1, 0), "rustiron", "Chest", .2, per=1), lambda v: .75 + .25 * (noise(v * 100, 4, 3) > 0)))
    for a in np.linspace(0, TAU, 17)[:-1]:
        q = hoop.point(np.array(a), np.array(z), .016); add(lathe(q, norm((q - [0, 0, z]) * [1, 1, 0]), [(.012, -.004), (.012, .004), (.007, .009), (0, .010)], "rustiron", "Chest", 7))
    for a in (0, 2.3, -2.3):
        q = hoop.point(np.array(a), np.array(z), .016); d = norm((q - [0, 0, z]) * [1, 1, 0]); add(lathe(q, d, [(.030, -.006), (.030, .008), (.022, .014), (.012, .015)], "rustiron", "Chest", 12)); g = np.linspace(0, TAU, 25); s_ = np.cross(UP, d); add(rod("ring", q + d * .016 + np.outer(np.cos(g) * .046, s_) + np.outer(np.sin(g) * .046 - .040, UP) + np.outer(.012 * (1 - np.sin(g)), d), .0125, 7, "rustiron", "Chest", False))
    q = hoop.point(np.array(0.0), np.array(z), .040); add(chain(np.array([q + [0, 0, -.075], q + [.012, .01, -.20], q + [.010, -.01, -.34]]), .046, .0095, "rustiron", "Chest"))
    for sd, s in (("L", 1), ("R", -1)):
        e, w = H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; d = norm(w - e); c = e + (w - e) * .80; rr = float(np.percentile(np.linalg.norm((skin.v - c) - np.outer((skin.v - c) @ d, d), axis=1)[(np.abs((skin.v - c) @ d) < .02) & (np.linalg.norm(skin.v - c, axis=1) < .14)], 92)); add(lathe(c, d, [(rr - .012, -.036), (rr + .010, -.034), (rr + .015, -.026), (rr + .009, -.020), (rr + .009, .020), (rr + .015, .026), (rr + .010, .034), (rr - .012, .036)], "rustiron", "Fore" + sd, 22)); y = norm(np.cross(d, [1, 0, 0])) * -s; p = c + y * (rr + .012); add(chain(np.array([p, p + [0, s * .02, -.09], p + [.01, s * .03, -.24]]), .042, .0085, "rustiron", "Fore" + sd))
    # Old rope wound round the ankles, over the joint where the foot turns in the shin.
    for sd in "LR":
        f = H[f"foot.{sd}"]; near_ = [v[(np.linalg.norm(v[:, :2] - f[:2], axis=1) < .13) & (v[:, 2] > .05) & (v[:, 2] < .26)] for v in (skin.v, heels[sd])]; w = Round(t, near_, [f[0], f[1], 0], UP, np.linspace(.08, .24, 6), pad=.0, ease=2); g = np.linspace(0, TAU * 4, 110); add(rod("anklerope", w.point(g, .112 + .078 * g / g[-1] + .004 * np.sin(g * 1.5), .010), .0135, 7, "ropewet", "Shin" + sd, True, 1.0, .14))
    for k, (a0, z0, a1, z1) in enumerate(((.95, S[2] + .06, -1.0, W - .01), (.80, S[2] + .08, -.70, W + .015), (-2.2, S[2] - .02, 2.0, W + .02))):
        u = np.linspace(0, 1, 46); line = np.array([on((np.cos(a0 + (a1 - a0) * x) * .42, np.sin(a0 + (a1 - a0) * x) * .42, z0 + (z1 - z0) * x), .010) for x in u]); add(rod("rope", line, .0125, 7, "ropewet", "body", True, 1.0, .14))
    # Rags, weed and barnacles.
    legs = body.v[(body.v[:, 2] < W - .05) & (body.v[:, 2] > K[2] - .15) & np.isin(near, ["legL", "legR", "shinL", "shinR"])] * [1.03, 1.03, 1]; low = K[2] - .06; rag = t.skirt("sailrag", W - .015, low, 1.45, 120, 8, .05, expand=.03, frames=30, clouds=[core * [1.02, 1.02, 1], legs], keep=.8, bend=2, rows=40, cols=90); rag = rip(rag, 1.05, low - .02, low + .42, 4); add(rag)
    p = Round(t, [core[np.abs(core[:, 2] - W) < .10]], [0, 0, 0], UP, np.linspace(W - .06, W + .05, 5), ease=2); g = np.linspace(0, TAU, 50)
    for k in range(2):
        add(rod("beltrope", p.point(g, W - .012 + .022 * k + .004 * np.sin(g * 3), .014), .0150, 7, "ropewet", "Pelvis", False, 1.0, .14))
    q, n = scatter(skin, 210, rng, lambda c, n: (n[:, 2] > -.1) & (np.clip(-c[:, 0] * 9 + 1, 0, 1) + (c[:, 2] > S[2] - .04) > .5) & (c[:, 2] > W) & (noise(c * 100, 12, 12) > .05)); add(barnacles(q, n, (.008, .022), 5)); q, n = scatter(skin, 90, rng, lambda c, n: (np.abs(c[:, 1]) > .32) & (noise(c * 100, 9, 14) > .1) | (c[:, 2] < K[2] + .1) & (noise(c * 100, 9, 15) > .2)); add(barnacles(q, n, (.006, .015), 6))
    P = np.concatenate([ends[i, s][2:] for i, s in ends]); i = rng.integers(0, len(P), 60); add(pelt("weed", "weed", P[i] + rng.normal(0, .012, (60, 3)), np.tile([-.3, 0, .2], (60, 1)), lambda p, n: np.stack([np.zeros(len(p)), np.sign(p[:, 1]) * .3, np.full(len(p), -1.0)], 1), (.20, .55), .024, .0030, 7, "Chest", .1, 1.4, 6, .22)); q, n = scatter(skin, 85, rng, lambda c, n: (c[:, 2] > S[2] - .02) & (n[:, 2] > 0)); add(pelt("weed", "weedpale", q, n, [-.2, 0, -1], (.14, .34), .026, .0035, 8, "body", .3, 1.3, 6, .25)); q = p.point(rng.uniform(0, TAU, 60), W + rng.uniform(-.02, .02, 60), .020); add(pelt("weed", "weed", q, norm(q * [1, 1, 0]), [0, 0, -1], (.18, .48), .028, .0035, 9, "skirt", .15, 1.2, 6, .2))
    parts, hinge = maw(o); add(parts); t.more["Jaw"] = (hinge, F["Head"][1]); f = lambda v: np.round(np.asarray(v) * [100, -100, 100], 2).tolist(); print("jaw", f(hinge - F["Head"][0]), "tail", f(joint[0] - F["Pelvis"][0]), flush=True); return t, merge(o.out), None, None
