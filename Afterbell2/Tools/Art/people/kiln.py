"""The Kiln Saint: a walking furnace of cracked basalt and cast iron, with fire behind two doors in his chest and a saint's calm bronze face."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, lay, skull, surface, tear as rip, torso_only

FABRIC.update({
    "castiron": ("Plain", (.270, .240, .225), .98, 1, .1), "forgebronze": ("Bronze", (1.05, .86, .68), .92, 1, 0), "basaltcrust": ("Rock", (.42, .38, .37), 1.1, 0, .3), "magma": ("Glow", (1.0, .135, .010), 2.2, 0, 0), "heatplate": ("Glow", (1.0, .085, .006), 1.1, 0, 0), "firecore": ("Glow", (1.0, .34, .045), 3.0, 0, 0), "cinder": ("Rock", (.20, .17, .165), 1.2, 0, .1),
    "smithleather": ("Plain", (.100, .050, .030), .95, 0, .5), "ashcloth": ("Cloth", (.115, .095, .090), 1, 0, 1), "votive": ("Paper", (.80, .70, .52), 1, 0, .8), "candlewax": ("Plain", (.84, .72, .50), .6, 0, 0), "saintbronze": ("Plain", (.66, .40, .215), .66, 1, 0),
})
IRON, BRONZE = "castiron", "forgebronze"
DOOR = (133.5, 13.0, 11.6)  # middle, half height and half width of the opening, centimetres


def kilnsaint(_):
    o = Colossus(1.90, .85, 1.0, 26, gender=1, age=.6, muscle=.95, weight=.72, height=.7, ideal=.35, race=(.4, .3, .3), details={"torso/torso-scale-horiz-incr": .8, "torso/torso-scale-depth-incr": .5, "torso/torso-vshape-incr": .7, "arms/*-upperarm-shoulder-muscle-incr": .9, "arms/*-lowerarm-muscle-incr": 1.0, "arms/*-lowerarm-scale-horiz-incr": .4, "legs/*-lowerleg-muscle-incr": .7, "hands/*-hand-scale-incr": .8, "hands/*-hand-fingers-diameter-incr": .9, "head/head-oval": .6, "chin/chin-prominent-incr": .3})
    H, t, F = o.H, o.t, o.F; add = o.add; S, W, N, K = H["upperarm01.L"], o.waist, H["neck01"], H["lowerleg01.L"]; cm = lambda p: np.asarray(p) * 100; rng = np.random.default_rng(6); cx = cm([0, 0, 0])
    lift = S[2] * 100 - 153.4; dz, dh, dw = DOOR[0] + lift, DOOR[1], DOOR[2]
    # Basalt: a crust over a body of fire. Cracks go right through it.
    def limbs(grow, step):
        b = grown(o, step, 6, N[2] * 100 + 6, 95, grow)
        for s, sd in ((1, "L"), (-1, "R")):
            a, e, w = (cm(H[f"{n}.{sd}"]) for n in ("upperarm01", "lowerarm01", "wrist")); h, k, f = (cm(H[f"{n}.{sd}"]) for n in ("upperleg01", "lowerleg01", "foot"))
            b.add(Ball(a, np.array([9.5, 9.5, 9.5]) + grow), 4).add(Line([a, a * .5 + e * .5, e], np.array([8.6, 8.4, 6.6]) + grow), 3).add(Line([e, e * .65 + w * .35, w], np.array([6.8, 7.8, 5.4]) + grow), 3).add(Line([h + [0, s, -3], h * .5 + k * .5, k], np.array([11.6, 10.6, 8.0]) + grow), 4).add(Line([k, k * .65 + f * .35, f], np.array([8.0, 8.4, 6.0]) + grow), 3)
        return b.cut(Bar((0, 0, dz + 3), (40, 21.5, 22 + 0)), 1)
    b = limbs(0, .9); b.soften(.4)
    def crust(p):
        q = cells(p + 1.6 * np.stack([noise(p, 6, 3), noise(p, 6, 4), noise(p, 6, 5)], 1), 9.0, 7)[0]; gap = q[:, 1] - q[:, 0]; on = smooth(noise(p, 17, 8), -.30, .05); r = cells(p, 4.0, 9)[0]; return 1.0 * smooth(gap, .03, .30) - 1.0 - 2.4 * on * (1 - smooth(gap, .035, .085)) + .40 * smooth(r[:, 1] - r[:, 0], .02, .20) + .16 * noise(p, 1.4, 2)
    b.ripple(crust, 3.6); body = limbless(b.piece("crust", "basaltcrust", 30000), o, 1.95, 1.86); body.keep = .85; body.light = .45; body.grain = 3.6; add(*shells(worn(body, dark=.35, gain=1.1), limbs_of(body, o, 9))); fire = limbs(-1.9, 1.5); fire = limbless(fire.piece("fire", "magma", 5200), o, 1.93, 1.84); fire.calm = 5; add(fire)
    for sd in "LR":  # iron balls, so that a lifted heel does not open a hole over the boot
        q = Piece("joint", *o.t.ball(H[f"foot.{sd}"] + [.004, 0, .030], (.079, .074, .085), 16, 11), IRON, "Ankle" + sd); q.light = .6; add(q)
    for p in hands(o, IRON, .0065, 1.90, .5):
        add(p)
    # Furnace: a riveted barrel with a square mouth.
    z0 = lift; hull = Loft([(0, 0, 109 + z0, 16.5, 14.5, 14), (0, 0, 116 + z0, 20.5, 18.5, 17.5, 2.3, 2.3), (1, 0, 127 + z0, 24.0, 22.5, 20, 2.7, 2.5), (1, 0, 141 + z0, 23.8, 22.0, 20, 2.7, 2.5), (0, 0, 150 + z0, 19.0, 17.0, 17.0, 2.4, 2.4), (-1.5, 0, 157 + z0, 12.5, 11.5, 12.5), (-2, 0, 160 + z0, 10, 9.5, 10)], (1, 0, 0)); lo, hi = (-28, -30, 104 + z0), (34, 30, 166 + z0)
    b = Block(lo, hi, .62); b.add(hull, 0).cut(Bar((16, 0, dz), (13, dw, dh), None, 1.2), .5).ripple(lambda p: .10 * noise(p, 2.2, 1) + .07 * noise(p, 1.0, 2) - .30 * np.exp(-((np.abs(p[:, 1]) - .2) / .22) ** 2) * (np.abs(p[:, 2] - dz) > dh + 2)); barrel = b.piece("barrel", IRON, 6500, "Chest", 1); add(worn(barrel, dark=.45), grown_over(barrel, lambda c, n: noise(c * 100, 7, 31) + .5 * noise(c * 100, 2.4, 32) > .42, "rustiron", .0010, "rust", 0)); tree = surface([barrel])
    b = Block(lo, hi, .55)
    for z, h in ((113.5, 1.5), (118.6, 1.0), (149.0, 1.5)):
        b.add(Both(hull, Slab((0, 0, z + z0), (40, 40, h)), 1.2), .6)
    frame = Both(hull, Bar((24, 0, dz), (12, dw + 3.0, dh + 3.0), None, 2.0), 1.6); b.add(frame, .5).cut(Bar((18, 0, dz), (24, dw - .1, dh - .1), None, 1.0), .5)
    for a in (-52, 52, 128, 180, 232):
        x = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]); b.add(Both(hull, Slab(np.array([0, 0, 134 + z0]) + x * 22, (22, 1.4, 14.5), np.stack([x, np.cross(UP, x), UP])), 1.0), .4)
    b.ripple(lambda p: .08 * noise(p, 1.4, 4)); trim = b.piece("straps", BRONZE, 7500, "Chest", 1); add(worn(trim, dark=.45)); every = surface([barrel, trim]); P, O = [], []
    from mathutils import Vector
    for z in (113.5, 149.0):
        for a in np.linspace(0, TAU, 29)[:-1]:
            d = Vector((math.cos(a), math.sin(a), 0)); h = every.ray_cast(Vector((0, 0, (z + z0) / 100)) + d, -d); P.append(np.array(h[0])); O.append(np.array(d))
    for a in (52, -52, 128, 180, 232):
        for z in (124, 134, 144):
            d = Vector((math.cos(math.radians(a)), math.sin(math.radians(a)), 0)); h = every.ray_cast(Vector((0, 0, (z + z0) / 100)) + d, -d); P.append(np.array(h[0])); O.append(np.array(d))
    for s in (1, -1):
        for z in np.linspace(-dh, dh, 6):
            h = every.ray_cast(Vector((1, s * (dw + 1.5) / 100, (dz + z) / 100)), Vector((-1, 0, 0))); P.append(np.array(h[0])); O.append(np.array([1, 0, 0]))
        for y in np.linspace(1.5, dw - 2, 4):
            for q in (1, -1):
                h = every.ray_cast(Vector((1, s * y / 100, (dz + q * (dh + 1.5)) / 100)), Vector((-1, 0, 0))); P.append(np.array(h[0])); O.append(np.array([1, 0, 0]))
    add(studs(P, O, .0092, IRON, "Chest"))
    # What burns inside.
    add(t.box("hearth", np.array([9.5, 0, dz]) / 100, np.array([1.0, dw + .6, dh + .6]) / 100, np.eye(3), "firecore", "Chest", .05)); r = np.random.default_rng(8); coal, hot = [], []
    for i in range(54):
        q = np.array([r.uniform(11, 19.5), r.uniform(-dw + 2, dw - 2), 0]); q[2] = dz - dh + r.uniform(1, 4) + 8.5 * (1 - (q[0] - 10) / 11) * r.uniform(.4, 1); (hot if i % 3 == 0 else coal).append(t.ball(q / 100, r.uniform(.014, .026, 3), 7, 5))
    add(join("coal", coal, "cinder", "Chest"), join("hotcoal", hot, "magma", "Chest"))
    for y in np.linspace(-8.4, 8.4, 5):
        x = 19.8 - .020 * y * y; add(rod("grate", np.array([[x, y, dz - dh - .5], [x + .8, y, dz], [x, y, dz + dh + .5]]) / 100, .0105, 7, IRON, "Chest"))
    # Two doors with louvres, hinged at the outer edges.
    b = Block((12, -14, dz - dh - 2), (32, 14, dz + dh + 2), .42); b.add(Both(hull, Bar((22, 0, dz), (12, dw - .5, dh - .5), None, 1.0), 1.5), 0).cut(hull, .3)
    for s in (1, -1):
        for i in range(4):
            z = dz + 7.8 - 5.2 * i; b.cut(Bar((22, s * 5.9, z), (14, 3.7, .75), pitched(24), .5), .5); b.add(Both(hull, Bar((22, s * 5.9, z + 1.25), (14, 4.3, .5), pitched(24)), 2.5), .7)
        b.add(Both(hull, Bar((22, s * (dw - 1.3), dz), (14, .8, dh - .6)), 2.1), .4).add(Both(hull, Bar((22, s * 1.4, dz), (14, .7, dh - .6)), 2.1), .4)
    b.cut(Bar((22, 0, dz), (30, .28, 40)), .2).cut(Both(hull, Bar((22, 0, dz), (30, 40, 40)), -.8), .2); doors = b.piece("door", IRON, 6500, "Chest", 1); worn(doors, dark=.42); hx = float(hull.c[np.argmin(np.abs(hull.c[:, 2] - dz))][0]) + 20.2; hinge = np.array([hx, dw - .4, dz]) / 100; c = np.array([doors.v[q].mean(0) for q in doors.f])
    for s, n in ((1, "LidL"), (-1, "LidR")):
        f = [q for q, y in zip(doors.f, c[:, 1] * s > 0) if y]; q = tidy(Piece("door", doors.v, f, IRON, n)); used = np.unique([i for x in f for i in x]); q.tone = doors.tone[used]; add(q); hh = hinge * [1, s, 1]; t.more[n] = (hh, np.eye(3)); q.light = .7; back_ = surface([doors]); g = [np.array(back_.ray_cast(Vector((.08, s * y / 100, (dz + .4) / 100)), Vector((1, 0, 0)))[0]) - [.006, 0, 0] for y in (1.6, 6.0, 10.2)]; add(beam("lining", g, dh * 2 / 100 - .034, .004, (1, 0, 0), "heatplate", n, .1, per=3))
        for z in (-9.0, 0, 9.0):
            add(lathe(hh + [.012, s * .004, (z - 1.9) / 100], UP, [(.0, 0), (.012, .0), (.013, .004), (.013, .034), (.012, .038), (0, .038)], BRONZE, n, 10))
        g = every.ray_cast(Vector((1, s * .014, dz / 100)), Vector((-1, 0, 0)))[0]; add(rod("handle", np.array([[g[0] + .016, s * .014, dz / 100 - .040], [g[0] + .045, s * .014, dz / 100 - .030], [g[0] + .045, s * .014, dz / 100 + .030], [g[0] + .016, s * .014, dz / 100 + .040]]), .0062, 7, BRONZE, n))
    # Chimneys, with a glow in their throats, and louvres in the back.
    for s in (1, -1):
        for y, z, h, r0 in ((11.5, 139, 74, 5.6), (17.0, 134, 50, 4.2)):
            d = norm(np.array([-.13 - .02 * (r0 < 5), s * (.13 if r0 > 5 else .26), 1])); p = np.array([-17.5 if r0 > 5 else -13.5, s * y, z + z0]) / 100; k = r0 / 100; h = h / 100
            add(shade(lathe(p, d, [(k * 1.25, -.06), (k * 1.32, .0), (k * 1.32, .03), (k, .036), (k * .97, h * .46), (k * 1.17, h * .465), (k * 1.17, h * .50), (k * .96, h * .505), (k * .93, h - .075), (k * 1.15, h - .070), (k * 1.36, h - .030), (k * 1.40, h - .008), (k * 1.28, h), (k * 1.02, h - .006), (k * .90, h - .05), (k * .86, h - .10)], IRON, "Chest", 18, "stack"), lambda v, p=p, h=h: 1 - .55 * smooth(v[:, 2], p[2] + h * .55, p[2] + h * .97))); add(Piece("throat", *t.ball(p + d * (h - .10), np.array([k * .9, k * .9, .010]), 14, 6, np.stack([norm(np.cross([0, 1, .01], d)), norm(np.cross(d, np.cross([0, 1, .01], d))), d])), "magma", "Chest")); add(lathe(p + d * h * .47, d, [(k * 1.17, 0), (k * 1.24, .003), (k * 1.24, .013), (k * 1.17, .016)], BRONZE, "Chest", 18))
    for i in range(4):
        z = (122 + 5.2 * i + z0) / 100; h = tree.ray_cast(Vector((-1, 0, z)), Vector((1, 0, 0)))[0]; line = np.array([np.array(tree.ray_cast(Vector((-1, y, z)), Vector((1, 0, 0)))[0]) for y in np.linspace(-.055, .055, 7)]); add(beam("backvent", line + [-.004, 0, 0], .020, .010, (-1, 0, 0), "magma", "Chest", .2, per=1), beam("backlid", line * [1, 1.12, 1] + [-.012, 0, .011], .016, .010, (-1, 0, .9), IRON, "Chest", .2, per=1))
    # Shoulders: iron bells with fire under them.
    for s, sd in ((1, "L"), (-1, "R")):
        b = Block((-24, -24, -14), (24, 24, 24), .55); b.add(Ball((0, 0, -2), (18.5, 17.5, 17.0)), 1).add(Both(Ball((0, 0, -2), (18.5, 17.5, 17.0)), Slab((0, 0, -3.4), (40, 40, 1.6)), 1.5), .5)
        for a in range(0, 360, 60):
            x = np.array([math.cos(math.radians(a + 30)), math.sin(math.radians(a + 30)), 0]); b.add(Both(Ball((0, 0, -2), (18.5, 17.5, 17.0)), Slab(x * 14, (14, 1.1, 30), np.stack([x, np.cross(UP, x), UP])), .9), .5)
        b.cut(Ball((0, 0, -2.6), (16.6, 15.6, 15.2)), .3).cut(Bar((0, 0, -25), (40, 40, 20)), .4)
        for a in range(0, 360, 60):
            for k, w in ((0, 5.6), (1, 4.4), (2, 3.0)):
                x = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]); b.cut(Bar(x * 14 + [0, 0, 1.6 + 4.0 * k], (16, w, .8), np.stack([x, np.cross(UP, x), UP]), .5), .4)
        p = b.piece("kettle", IRON, 5600, "Shoulder" + sd, 1); worn(p, dark=.4); R = pitched(0) @ turn([1, 0, 0], -s * 24); at = S * [1, s, 1] + [-.005, s * .012, .012]; add(set_down(p, at, R))
        for a_ in range(0, 180, 60):  # a cage under the lamp
            x = np.array([math.cos(math.radians(a_)), math.sin(math.radians(a_)), 0]); add(rod("cage", at + np.array([x * -.155 + [0, 0, -.030], [0, 0, -.052], x * .155 + [0, 0, -.030]]) @ R, .0085, 6, IRON, "Shoulder" + sd))
        g_ = np.linspace(0, TAU, 25); add(rod("cage", at + np.stack([np.cos(g_) * .092, np.sin(g_) * .086, np.full(25, -.045)], 1) @ R, .0070, 6, IRON, "Shoulder" + sd)); add(set_down(Piece("glow", *t.ball([0, 0, .030], (.118, .110, .098), 18, 8), "magma", "Shoulder" + sd), at, R)); up = R[2]
        add(lathe(at + up * .146, up, [(.052, -.012), (.056, .000), (.050, .010), (.030, .016), (.024, .030), (.030, .042), (.022, .058), (.010, .066), (.013, .076), (.004, .100), (0, .118)], BRONZE, "Shoulder" + sd, 16))
        a = np.linspace(0, TAU, 15)[:-1]; q = np.stack([np.cos(a) * .194, np.sin(a) * .184, np.full(14, -.034)], 1); add(studs(at + q @ R, norm(q * [1, 1, 0]) @ R, .0085, BRONZE, "Shoulder" + sd))
    # Forearms and shins in iron, with slits of light.
    skin = body.v
    for sd, s in (("L", 1), ("R", -1)):
        near = o.part_of(skin)
        for (p_, q_), f, a0, a1, lo_, hi_, flare in ((("lowerarm01", "wrist"), "Fore", -180, 180, .20, .90, .020), (("lowerleg01", "foot"), "Shin", -180, 180, .20, .92, .012)):
            L = np.linalg.norm(H[f"{q_}.{sd}"] - H[f"{p_}.{sd}"]); rd = o.limb(f"{p_}.{sd}", f"{q_}.{sd}", np.linspace(-.02, 1.02, 13), [skin[np.isin(near, [{"Fore": "fore", "Shin": "shin"}[f] + sd, {"Fore": "arm", "Shin": "leg"}[f] + sd])]], reach=.15, ease=5); u = plate(rd, a0, a1, lambda x, l=lo_, L=L: l * L, lambda x, h=hi_, L=L: h * L, lambda a, v, k=flare: .006 + k * (1 - v) ** 3 + .010 * smooth(v, .82, 1.0) + .004 * np.sin(math.pi * v), 40, 18); add(forged(u, "guard", IRON, f + sd, BRONZE, .0085, "tb", .036, .010, .55))
            for z in (.36, .70):
                g = np.linspace(0, TAU, 41); add(outside(beam("hoop", rd.point(g, np.full(41, (lo_ + (hi_ - lo_) * z) * L), .014), .018, .010, rd.point(g, np.full(41, .5 * L), .2) - rd.at - rd.z * .5 * L, BRONZE, f + sd, .25, per=1)))
            for k, x in enumerate(np.linspace(.0, 1, 9)[:-1]):
                add(paint(crack(u, (x + .06, .42), (x + .06, .62), .0095, f + sd, 60 + k, "magma", forks=0, jag=.004), 2))
        k, f_ = H[f"lowerleg01.{sd}"], H[f"foot.{sd}"]; x = norm(np.array([1.0, .10 * s, 0])); add(set_down(worn(knee(), dark=.4), k + x * .052, np.stack([x, np.cross(UP, x), UP]))); o.out[-1].follow = "Knee" + sd; add(lathe(k + x * .150, x, [(.026, -.02), (.026, .004), (.018, .012), (0, .016)], BRONZE, "Knee" + sd, 12)); e = H[f"lowerarm01.{sd}"]; back = -norm(np.array([1.0, 0, 0])); add(lathe(e + back * .030, back + [0, s * .3, 0], [(.078, -.01), (.080, .012), (.066, .034), (.040, .048), (.020, .054), (.012, .066), (0, .100)], IRON, "Elbow" + sd, 18)); add(lathe(e + back * .030, back + [0, s * .3, 0], [(.079, -.006), (.086, -.002), (.086, .010), (.080, .014)], BRONZE, "Elbow" + sd, 18))
        x = norm((o.h.tail[f"foot.{sd}"] - f_) * [1, 1, 0]); R = np.stack([x, [-x[1], x[0], 0], UP]); b = Block((-16, -14, -1), (28, 14, 26), .6); b.add(Loft([(-9, 0, 5.4, 6.0, 5.5, 5.4, 2.6, 2.6), (0, 0, 6.6, 7.4, 6.8, 6.6, 2.6, 2.8), (9, 0, 5.4, 8.6, 5.8, 5.4, 2.6, 2.8), (17, 0, 4.2, 8.4, 4.8, 4.2, 2.6, 2.8), (22, 0, 3.4, 6.0, 3.6, 3.4, 2.4, 2.8)]), 1).add(Line([(-1, 0, 6), (-1, 0, 11)], [7.2, 6.6]), 2)
        for z in (3.0, 9.5, 16.0):
            b.add(Both(Loft([(-9, 0, 5.4, 6.0, 5.5, 5.4, 2.6, 2.6), (0, 0, 6.6, 7.4, 6.8, 6.6, 2.6, 2.8), (9, 0, 5.4, 8.6, 5.8, 5.4, 2.6, 2.8), (17, 0, 4.2, 8.4, 4.8, 4.2, 2.6, 2.8), (22, 0, 3.4, 6.0, 3.6, 3.4, 2.4, 2.8)]), Slab((z - 2 + (z > 5) * 1, 0, 6), (1.2, 30, 30), pitched(-18)), .9), .3)
        b.add(Both(Loft([(-9, 0, 1, 7.0, 6.5, 8, 2.4, 2.6), (0, 0, 1, 8.4, 8, 8, 2.4, 2.8), (9, 0, 1, 9.7, 8, 8, 2.4, 2.8), (17, 0, 1, 9.4, 8, 8, 2.4, 2.8), (22.8, 0, 1, 6.4, 8, 8, 2.2, 2.6)]), Slab((0, 0, .9), (60, 60, 1.0))), .3).cut(Bar((8, 0, -3), (40, 40, 3.0)), .2).ripple(lambda p: .07 * noise(p, 1.6, 1)); add(set_down(worn(b.piece("boot", IRON, 2800, "Foot" + sd, 1), dark=.4), [f_[0], f_[1], 0], R))
    waist(o, body, skin, rng); face(o); f = lambda v: np.round(np.asarray(v) * [100, -100, 100], 2).tolist(); print("lid", f(t.more["LidR"][0] - F["Chest"][0]), flush=True); return t, merge(o.out), None, None


def knee():
    b = Block((-12, -14, -16), (18, 14, 16), .55); q = Ball((0, 0, 0), (10.5, 9.8, 11.5)); b.add(q, 1).add(Both(q, Slab((0, 0, 0), (40, 1.0, 40)), 1.4), .8).add(Both(q, Slab((0, 0, 7.4), (40, 40, 1.1)), 1.0), .5).add(Both(q, Slab((0, 0, -7.4), (40, 40, 1.1)), 1.0), .5).cut(Ball((-1.5, 0, 0), (9.6, 8.8, 10.4)), .3).cut(Bar((-16, 0, 0), (14, 40, 40)), .4); return b.piece("knee", IRON, 1800, "KneeL", 1)


def waist(o, body, skin, rng):
    """Belt, a smith's apron, iron plates, votive papers and a censer."""
    H, t = o.H, o.t; add = o.add; W, K = o.waist, H["lowerleg01.L"]; near = o.part_of(skin); legs = skin[np.isin(near, ["legL", "legR", "shinL", "shinR"])]; core = np.concatenate([skin[(np.abs(skin[:, 2] - W) < .16) & np.isin(near, ["torso", "legL", "legR"])], torso_only(t, t.v)]); low = K[2] - .10
    hip = Round(t, [core[core[:, 2] < W + .02]], [0, 0, 0], UP, np.linspace(W - .16, W + .02, 6), ease=3); g = np.linspace(0, TAU, 49); z = W - .030; p = hip.point(g, np.full(49, z), .020); out = (p - [0, 0, z]) * [1, 1, 0]; add(beam("belt", p, .080, .022, out, IRON, "Pelvis", .2, per=1)); add(beam("belttrim", hip.point(g, np.full(49, z + .041), .024), .012, .024, out, BRONZE, "Pelvis", .3, per=1), beam("belttrim", hip.point(g, np.full(49, z - .041), .024), .012, .024, out, BRONZE, "Pelvis", .3, per=1)); add(studs(hip.point(g[1:-1:2], np.full(24, z), .031), norm(out[1:-1:2]), .012, BRONZE, "Pelvis"))
    cloth = t.skirt("ashcloth", z - .02, low, 1.50, 60, 9, .06, expand=.03, frames=34, clouds=[core * [1.02, 1.02, 1], legs * [1.04, 1.04, 1]], keep=.7, bend=2, rows=42, cols=110); cloth = rip(cloth, .9, low - .02, low + .26, 6); shade(cloth, lambda v: .45 + .55 * smooth(v[:, 2], low, low + .30)); add(cloth)
    apron = t.skirt("smithleather", z - .015, low + .02, 1.25, 304, 3, .012, expand=.02, frames=30, clouds=[core * [1.04, 1.04, 1], legs * [1.10, 1.04, 1]], keep=1, bend=3, rows=38, cols=26); add(apron)
    hips = Round(t, [cloth.v, core, legs * [1.02, 1.02, 1]], [0, 0, W], UP, np.linspace(-.46, .01, 14), pad=.004, reach=.36, near=.02, ease=5)
    for s in (1, -1):
        for a0, a1, L in ((30, 72, .27), (78, 128, .31), (134, 176, .27)):
            a, b = sorted((s * a0, s * a1)); f = "HipL" if s > 0 else "HipR"; q = plate(hips, a, b, -.055, lambda x, L=L: -L + .045 * np.abs(x) ** 2.4, lambda a, v: .014 + .070 * v ** 1.4 + .006 * np.sin(math.pi * v), 22, 20); add(forged(q, "tasset", IRON, f, BRONZE, .0075, "tblr", .045, .009, .5, 4)); add(paint(crack(q, (.5, .20), (.5, .78), .010, f, a0, "magma", forks=0, jag=.006), 2))
            for u in (.26, .74):
                add(paint(crack(q, (u, .30), (u, .68), .0085, f, a0 + 5, "magma", forks=0, jag=.006), 2))
    for a in (14, -13, 24):  # votive papers, one of them burning
        p = hip.point(np.array(math.radians(a)), np.array(z), .045); L = .22 + .03 * (a > 0); add(beam("paper", [p, p + [.020, 0, -L * .5], p + [.026, .006, -L]], np.full(9, .052), np.full(9, .0022), (1, 0, 0), "votive", "Pelvis", .1, per=4)); add(rod("papercord", [p + [-.01, 0, .01], p + [.006, 0, -.012]], .004, 5, "smithleather", "Pelvis"))
    p = hip.point(np.array(1.95), np.array(z), .055); add(chain([p, p + [0, .012, -.15]], .030, .0055, BRONZE, "HipL")); q = p + [0, .012, -.155]; add(lathe(q, [0, 0, -1], [(.006, -.008), (.018, .0), (.030, .012), (.034, .018), (.030, .024), (.040, .040), (.042, .060), (.034, .080), (.016, .090), (.010, .100), (0, .104)], BRONZE, "HipL", 16), Piece("incense", *t.ball(q + [0, 0, -.050], (.0405, .0405, .008), 14, 6), "magma", "HipL"))


def face(o):
    """A calm bronze face over a grille, an iron cowl, a crown of candles and a halo of rays."""
    H, t = o.H, o.t; add = o.add; o.headskin("saintbronze", .003); o.hood.follow = "body"
    for s in "LR":
        e = H[f"eye.{s}"]; add(Piece("eye", *t.ball(e + [.0035, 0, 0], (.0130, .0142, .0070), 14, 9), "firecore", "Head"))
    tree = surface([o.hood]); ex, ey, ez = H["eye.L"]; mid = np.array([H["head"][0], 0, ez])
    for s in (1, -1):
        add(lay("brow", [[ex + .05, s * .010, ez + .016], [ex + .05, s * .026, ez + .028], [ex + .04, s * .046, ez + .026], [ex + .01, s * .060, ez + .014]], tree, [.003, .007, .007, .002], BRONZE, "Head", .006, -.001, away=mid))
        add(lay("tear", [[ex + .04, s * ey, ez - .012], [ex + .04, s * (ey + .003), ez - .040], [ex + .03, s * (ey + .001), ez - .072]], tree, [.0035, .0058, .0012], "magma", "Head", .0016, .0004, away=mid))
    rd, c, top = skull(t, 0.0, -.12, .10); rim, high = .030, top + .050
    grille = plate(rd, -36, 36, lambda x: -.052 - .010 * np.abs(x) ** 2, lambda x: -.110 + .012 * np.abs(x) ** 2, .010, 20, 10); add(forged(grille, "muzzle", IRON, "Head", BRONZE, .0042, "tblr", .018, .006, 1.0, 4, .0036, .007))
    for i in range(6):
        u = .17 + .132 * i; add(paint(crack(grille, (u, .20), (u, .80), .0060, "Head", i, "firecore", forks=0, jag=.0), 2))
    bowl = lambda k: (1 - np.clip(k, 0, .999) ** 2.6) ** (1 / 2.6)
    def at(u, v):
        a = np.radians(-180 + 360 * u); k = 1 - v; R = rd.radius(a, np.full(len(a), rim)) + .022; r = R * bowl(k * .985); z = rim - .012 * np.cos(2 * a) * (1 - k) ** 2 + (high - rim) * k; return rd.at + (r * np.cos(a))[:, None] * rd.x + (r * np.sin(a))[:, None] * rd.y + z[:, None] * rd.z
    add(forged(Patch(at, rd.at + rd.z * rim, 48, 14), "cowl", IRON, "Head", BRONZE, .0080, "b", .024, .008, .8, 4, .0052, .014))
    neck = Round(t, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .13]], H['neck01'] + [0, 0, -.02], (.10, 0, 1), np.linspace(-.06, .12, 9), pad=.0, reach=.12, near=.014, ease=5)
    for i, (z0, z1, l0, l1) in enumerate(((.095, .020, .014, .030), (.045, -.050, .030, .075))):
        add(forged(plate(neck, -180, 180, z0, z1, lambda a, v, l0=l0, l1=l1: l0 + (l1 - l0) * v ** 1.3, 44, 8), "gorget", IRON, "Neck" if i == 0 else "Chest", BRONZE, .0055, "tb", .035, .007, .6, 3, .005, .014))
    p = rd.at + rd.z * (high - .012); add(lathe(p, rd.z, [(.040, -.012), (.042, .010), (.034, .018), (.020, .022), (.016, .032), (.022, .042), (.020, .054), (.009, .062), (.010, .070), (.003, .092), (0, .108)], BRONZE, "Head", 18))
    for i in range(4)[::-1]:
        z = rim - .004 - .040 * i; add(forged(plate(rd, 52 + 5 * i, 308 - 5 * i, z, z - .054, lambda a, v, i=i: .020 + .010 * i + .012 * v, 40, 6), "cape", IRON, "Head", BRONZE, .0048, "blr", .030, .006, .7, 4, .0045, .012))
    n = 9
    for i in range(n):  # candles along the front of the cowl
        a = math.radians(-100 + 200 * i / (n - 1)); p = rd.point(np.array(a), np.array(rim + .014), .034); h = .060 + .045 * math.cos(a * .9) ** 2; out = norm(rd.point(np.array(a), np.array(rim), .1) - rd.at - rd.z * rim); add(lathe(p, UP + out * .12, [(.004, -.012), (.014, -.010), (.017, -.002), (.017, .002), (.0095, .003), (.0095, h), (.0060, h + .002), (0, h)], "candlewax", "Head", 10, "candle")); d = norm(UP + out * .12); add(horn([p + d * h, p + d * (h + .012), p + d * (h + .030), p + d * (h + .050)], [.0025, .0085, .0060, .0005], "firecore", "Head", 7, name="flame")); add(lathe(p, d, [(.017, -.003), (.021, .0), (.021, .004), (.016, .006)], BRONZE, "Head", 12))
    # Halo of rays behind the cowl.
    c = np.array([H["head"][0] - .130, 0, ez + .070]); y, z = np.array([0, 1.0, 0]), norm(np.array([-.12, 0, 1.0])); g = np.linspace(0, TAU, 61); ring = lambda r: c + np.outer(np.cos(g) * r, y) + np.outer(np.sin(g) * r, z); x = np.cross(y, z)
    add(beam("halo", ring(.205), .026, .010, x, BRONZE, "Head", .25, per=1), beam("halo", ring(.170), .010, .008, x, BRONZE, "Head", .25, per=1))
    for i in range(24):
        a = TAU * i / 24 + math.pi / 2; d = math.cos(a) * y + math.sin(a) * z; long = i % 2 == 0
        if math.sin(a) < -.62:
            continue
        add(beam("ray", [c + d * .165, c + d * .215, c + d * (.330 if long else .270)], [.012, .020 if long else .014, .0015], [.006, .008, .002], x, BRONZE, "Head", .3, per=1)); add(lathe(c + d * .188 + x * .004, x, [(.0085, -.012), (.0085, .004), (0, .008)], "magma" if long else BRONZE, "Head", 8))
    add(rod("stay", [c + z * -.10, c + [.05, 0, -.14], [H["head"][0] - .04, 0, H["head"][2] - .02]], .010, 7, IRON, "Head"))
