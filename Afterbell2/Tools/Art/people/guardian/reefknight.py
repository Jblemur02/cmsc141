"""The Reef Knight: he swore to stand until the tide went out for good. The reef has grown over the right half of him and bleached there, and what is left alive of it grows from the hole over his heart."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, surface, tear as rip, torso_only
from mathutils import Vector
from person import finer
from scipy.spatial import cKDTree

LOOK, SHARES = "ReefKnight", GIANT
FABRIC.update({
    "reefknight_plate": ("Plain", (.158, .190, .186), .98, 1, .3), "reefknight_trim": ("Bronze", (.86, .84, .70), 1.0, .9, .2), "reefknight_mail": ("Cloth", (.115, .135, .140), .80, .55, .3), "reefknight_rust": ("Plain", (.200, .098, .060), 1.2, .40, .6),
    "reefknight_crust": ("Rock", (1.55, 1.42, 1.25), 1.1, 0, .6), "reefknight_coral": ("Plain", (1.12, 1.04, .92), 1.15, 0, .5), "reefknight_red": ("Plain", (.62, .062, .050), .80, 0, .6), "reefknight_shelf": ("Plain", (.335, .205, .170), 1.1, 0, .8), "reefknight_shell": ("Plain", (.66, .47, .315), .80, 0, .5), "reefknight_nacre": ("Plain", (.92, .60, .52), .34, .15, 0),
    "reefknight_kelp": ("Hair", (.105, .088, .026), .85, 0, 1), "reefknight_surcoat": ("Cloth", (.115, .205, .225), 1, 0, 1), "reefknight_sign": ("Cloth", (.62, .58, .48), 1, 0, 1), "reefknight_mussel": ("Plain", (.040, .052, .095), .45, 0, .3), "reefknight_star": ("Plain", (.52, .185, .055), 1.1, 0, .6), "reefknight_sponge": ("Plain", (.345, .235, .085), 1.2, 0, 1), "reefknight_algae": ("Plain", (.085, .125, .050), 1.0, 0, 1),
    "reefknight_eye": ("Glow", (.14, .92, 1.0), 3.0, 0, 0), "reefknight_heart": ("Glow", (.03, .50, .60), .50, 0, 0), "reefknight_polyp": ("Glow", (.10, .75, .85), 1.0, 0, 0), "reefknight_mauve": ("Plain", (.40, .185, .235), 1.1, 0, .6), "reefknight_dark": ("Plain", (.012, .016, .018), 1.4, 0, .2),
})
PLATE, TRIM, CORAL, CRUST, RED = "reefknight_plate", "reefknight_trim", "reefknight_coral", "reefknight_crust", "reefknight_red"
HEART = np.array([18.5, 8.0, 131.0])  # the hole in his breastplate, centimetres
TAU_ = 2 * math.pi
THIN = {"suit": .42, "plate": .8, "cuirass": .85, "rib": .6, "hand": .8, "mussel": .8, "rim": .7, "algae": .5, "mauve": .6, "crust": .7, "surcoat": .55, "pauldron": .62, "armour": .75, "hoop": .65, "tasset": .7, "gorget": .7, "redcoral": .72, "kelp": .8, "cop": .7, "brain": .75, "visor": .75, "shelf": .75, "shelfrim": .75, "sponge": .7, "staghorn": .85, "whelk": .9, "sabaton": .8, "wing": .6}


def make(_):
    o = Colossus(1.78, .9, 1.0, 24, (29, 27, 24), gender=1, age=.55, muscle=.85, weight=.50, height=.5, ideal=.4, details={"torso/torso-scale-horiz-incr": .6, "torso/torso-vshape-incr": .4})
    o.add(o.suit("reefknight_mail", .007, 1.98, 1.96)); o.out.pop(); q = o.out[-1]; q.grain, q.keep = 9.0, .32; o.only(q, *[a + sd for a in ("arm", "fore", "hand", "leg", "shin", "foot") for sd in "LR"], "torso")  # bends where the plates do
    cuirass(o); limbs(o); helm(o); reef(o); hanging(o)
    for p in o.out:  # so many small things need a budget
        p.keep *= THIN.get(p.name, 1.0)
    return o.done()


def wild(p):
    """How far the reef has come: 1 on his right side, 0 on his left, in centimetres."""
    return smooth(-p[:, 1] - 4.5 + 5.0 * noise(p, 11, 71) + 2.2 * noise(p, 4, 72), -1.5, 3.5)


def meander(p, size=3.4, seed=5):
    """The winding ridges of a brain coral, -1 to 1."""
    q = p + .8 * np.stack([noise(p, 5, seed + k) for k in range(3)], 1); return np.sin(7.5 * noise(q, size * 1.5, seed + 9))


def polyps(p, size, seed):
    """Little cups on the skin of a coral."""
    d = cells(p, size, seed)[0][:, 0]; return np.exp(-((d - .34) / .13) ** 2) - .7 * np.exp(-(d / .20) ** 2)


def tree(roots, rng, depth, bend=.32, lift=.16, spread=(.45, .85), shrink=(.62, .80), fork=.62, free=lambda p: True):
    """The boughs of a stag's horn coral as capsules: from, to, and both radii. A root is a place, a way, a length and a radius. A bough that would leave the `free` space does not grow, nor does anything on it."""
    out = []
    def grow(a, d, L, r, n):
        m = a + d * L * .5; e = norm(d + rng.normal(0, bend, 3) + [0, 0, lift]); b = m + e * L * .5
        if not (free(m) and free(b)):
            return
        out.append((a, m, r, r * .90)); out.append((m, b, r * .90, r * (.80 if n else .55)))
        if n <= 0:
            return
        side = norm(np.cross(e, rng.normal(0, 1, 3))); k = 3 if rng.random() < .35 else 2
        for i in range(k):
            t = TAU_ * i / k + rng.uniform(-.5, .5); w = side * math.cos(t) + np.cross(e, side) * math.sin(t); grow(b if i or rng.random() < fork else m, norm(e + w * rng.uniform(*spread)), L * rng.uniform(*shrink), r * .80, n - 1 - (rng.random() < .18))
    for a, d, L, r in roots:
        grow(np.asarray(a, float), norm(np.asarray(d, float)), L, r, depth)
    return out


def grown_coral(boughs, name, mat, tris, follow, step=.55, cup=(1.05, .11), seed=3, extra=()):
    """One piece of clay from the boughs, with cups all over it and pale tips."""
    P = np.array([q for b in boughs for q in b[:2]]); R = max(b[2] for b in boughs) + 2; b_ = Block(P.min(0) - R, P.max(0) + R, step)
    for a, b, r, q in boughs:
        b_.add(Line([a, b], [r, q]), .7)
    for s in extra:
        b_.add(s, 1.0)
    b_.ripple(lambda p: .22 * noise(p, 3.0, seed) + cup[1] * polyps(p, cup[0], seed)); return worn(b_.piece(name, mat, tris, follow, 1), dark=.42, gain=1.2)


def mussels(points, out, size, seed, follow):
    """Blue-black shells that sit edge up in the cracks."""
    rng = np.random.default_rng(seed); parts = []
    for p, n in zip(points, out):
        z = norm(n + rng.normal(0, .35, 3)); x = norm(np.cross(z, rng.normal(0, 1, 3))); s = rng.uniform(*size); v, f = outer_ball(8, 6); w = v * [.42, .30, 1.0]; w[:, :2] *= (1 - .55 * np.clip(-v[:, 2], 0, 1))[:, None]; parts.append((p + (w * s) @ np.stack([x, np.cross(z, x), z]) + z * s * .55, f))
    q = join("mussel", parts, "reefknight_mussel", follow); q.grain = 8; return q


def outer_ball(n, m):
    a = np.linspace(0, TAU_, n, endpoint=False); v = [[0, 0, -1.0]] + [[math.cos(x) * math.sin(b), math.sin(x) * math.sin(b), -math.cos(b)] for b in np.linspace(0, math.pi, m + 1)[1:-1] for x in a] + [[0, 0, 1.0]]; e = len(v) - 1
    return np.array(v), [[0, 1 + (j + 1) % n, 1 + j] for j in range(n)] + [[1 + i * n + j, 1 + i * n + (j + 1) % n, 1 + (i + 1) * n + (j + 1) % n, 1 + (i + 1) * n + j] for i in range(m - 2) for j in range(n)] + [[e, 1 + (m - 2) * n + j, 1 + (m - 2) * n + (j + 1) % n] for j in range(n)]


def overgrown(o, piece, mask, count, size, seed, follow=None):
    """Barnacles where the reef has come."""
    rng = np.random.default_rng(seed); q, n = scatter(piece, max(5, int(count * .30)), rng, mask); o.add(barnacles(q, n, size, seed, "reefknight_crust", follow or piece.follow))


def crusted(o, piece, where, lift, step=.015, seed=60):
    """Dead reef over a plate, with patches of the mauve kind that still lives."""
    q = finer(piece, step); q.keep = .42; c = grown_over(q, where, CRUST, lift, "crust", .1); o.add(c, grown_over(c, lambda c_, n: noise(c_ * 100, 5, seed) + .6 * noise(c_ * 100, 1.7, seed + 1) > .40, "reefknight_mauve", .0012, "mauve", .1))


def cuirass(o):
    """Breast and back, forged in one bellied shape with a keel, and a skirt of hoops."""
    H, t = o.H, o.t; add = o.add; S, W = H["upperarm01.L"] * 100, o.waist * 100; z = W - 105.9
    hull = Loft([(1, 0, 103 + z, 17.0, 16.0, 12), (1, 0, 109 + z, 17.0, 17.0, 12.5), (1.5, 0, 120 + z, 20.0, 19.5, 14.0), (1, 0, 131 + z, 23.4, 20.0, 15.5), (0, 0, 141 + z, 23.0, 17.0, 15.0), (-1, 0, 149 + z, 18.5, 13.0, 13.0), (-1.5, 0, 155 + z, 13.2, 11.5, 11.5), (-1.5, 0, 159 + z, 11.6, 10.8, 10.6)], (1, 0, 0)); o.hull = hull
    b = Block((-26, -30, 98 + z), (32, 30, 166 + z), .58); b.add(hull, 0)
    for s in (1, -1):
        b.cut(Ball((2, s * 28.5, S[2] + 1), (11.0, 9.5, 11.5)), 1.0); b.add(Both(hull, Ball((2, s * 28.5, S[2] + 1), (12.6, 11.2, 13.2)), 1.0), .7).cut(Ball((2, s * 28.5, S[2] + 1), (11.0, 9.5, 11.5)), .4)
    b.add(Both(hull, Slab((0, 0, 104.2 + z), (50, 50, 1.4)), 1.1), .5).add(Both(hull, Slab((0, 0, 157.6 + z), (50, 50, 1.5)), 1.4), .5)
    keel = lambda p: 1.5 * np.exp(-(p[:, 1] / 1.5) ** 2) * (p[:, 0] > 3) * smooth(p[:, 2], 104 + z, 112 + z) * (1 - smooth(p[:, 2], 144 + z, 150 + z)); flute = lambda p: (p[:, 0] > 2) * smooth(p[:, 2], 110 + z, 116 + z) * (1 - smooth(p[:, 2], 143 + z, 147 + z)) * -.42 * np.exp(-((np.mod(np.degrees(np.arctan2(p[:, 1], p[:, 2] - 88 - z)) + 4.5, 9) - 4.5) / .9) ** 2) * (np.abs(p[:, 1]) > 2.5)
    b.ripple(lambda p: keel(p) + flute(p) * (1 - wild(p)) + .10 * noise(p, 2.4, 1) + .22 * noise(p, 7, 2))
    b.ripple(lambda p: wild(p) * (1.5 + .9 * noise(p, 5, 11) + .42 * meander(p, 3.2, 6)), 3.4)
    # The hole over the heart, its edges bent out by what grew through.
    out = norm(np.array([.90, .36, .05])); b.add(Both(hull, Ball(HEART + [0, 0, z], (9, 7.4, 8.4)), .9), 2.0); q = HEART + [0, 0, z]; ang = lambda p: np.arctan2(p[:, 2] - q[2], p[:, 1] - q[1]); b.ripple(lambda p: -6.0 * smooth(-(np.hypot(p[:, 1] - q[1], p[:, 2] - q[2]) - 4.6 - 1.2 * np.sin(ang(p) * 3 + .6) - .7 * np.sin(ang(p) * 7)), 0, .5) * (p[:, 0] > 5), 3.5); b.cut(Ball(q + [1.5, 0, 0], (7, 4.2, 4.6)), .3)
    p = b.piece("cuirass", CRUST, 15500, "Chest", 1); worn(p, dark=.40, gain=1.1); p.grain = 4.5; a, *c = split(p, lambda c, n: wild(c * 100) < .45, PLATE, "plate"); add(a, *c); o.shell = surface([p]); o.body = p; add(*[grown_over(k, lambda c, n: noise(c * 100, 6, 35) + .6 * noise(c * 100, 1.8, 36) > .46, "reefknight_mauve", .0012, "mauve", .1) for k in c])
    add(grown_over(a, lambda c, n: noise(c * 100, 6, 31) + .6 * noise(c * 100, 1.8, 32) > .42, "reefknight_rust", .0010, "rust", 0), grown_over(p, lambda c, n: (noise(c * 100, 8, 33) + .5 * noise(c * 100, 2.2, 34) > .52) & (c[:, 2] < (126 + z) / 100), "reefknight_algae", .0014, "algae", .1)); overgrown(o, p, lambda c, n: (wild(c * 100) > .25) & (noise(c * 100, 9, 12) > -.1), 90, (.005, .013), 4); overgrown(o, p, lambda c, n: (wild(c * 100) < .3) & (noise(c * 100, 6, 15) > .30), 45, (.003, .008), 5)
    add(Piece("heart", *t.ball((q - out * 3.6) / 100, (.026, .058, .062), 14, 9), "reefknight_heart", "Chest"))
    # Riveted rims on the side the sea has left alone.
    g = np.radians(np.arange(8, 176, 13)); P, N = [], []
    for zz in (104.2, 157.6):
        for x in g:
            d = Vector((math.cos(x), math.sin(x), 0)); h = o.shell.ray_cast(Vector((0, 0, (zz + z) / 100)) + d, -d)
            if h[0] is not None:
                P.append(np.array(h[0])); N.append(np.array(d))
    add(studs(P, N, .0075, TRIM, "Chest"))
    # Hoops of the skirt, three deep, and a plate over each thigh.
    legs = o.skin[np.isin(o.part_of(o.skin), ["legL", "legR", "torso"]) & (np.abs(o.skin[:, 2] * 100 - W + 12) < 18)]; hip = Round(t, [legs, np.array([[17.2 * math.cos(x), 17.4 * math.sin(x), 103 + z] for x in g.tolist() + (-g).tolist() + [0, math.pi]]) / 100], [0, 0, 0], UP, np.linspace((W - 26) / 100, (W + 1) / 100, 9), reach=.36, ease=4); o.hip = hip
    for i in range(3)[::-1]:
        z0 = (W - .5 - 5.0 * i) / 100; u = plate(hip, -178, 178, z0, z0 - .068, lambda a, v, i=i: .020 + .013 * i + .012 * v, 72, 7); q_ = forged(u, "hoop", PLATE, "Waist" if i == 0 else "Pelvis", TRIM if i == 2 else None, .0050, "b", .062 if i == 2 else 0, .006, .7, 3, .0060, .014); worn(q_[0], dark=.5); add(q_)
        if i < 3:
            crusted(o, q_[0], lambda c, n: wild(c * 100) + .5 * noise(c * 100, 3, 40 + i) > .55, .0050, .018, 90 + i); overgrown(o, q_[0], lambda c, n: (c[:, 1] < .02) & ((c * n).sum(1) > 0), 24, (.004, .010), 20 + i)
    for s, f in ((1, "HipL"), (-1, "HipR")):
        a, b_ = sorted((s * 14, s * 74)); low = lambda x: (W - 40) / 100 + .055 * np.abs(x) ** 2.2; u = plate(hip, a, b_, (W - 15.5) / 100, low, lambda a, v: .055 + .030 * v + .012 * np.sin(math.pi * v), 22, 18); q_ = forged(u, "tasset", PLATE, f, TRIM, .0055, "tblr", .070, .007, .7, 3, .0068, .016); worn(q_[0], dark=.5); add(q_)
        for k in (.33, .66):
            add(u.ribbon("line", np.full(12, k), np.linspace(.10, .86, 12), .010, TRIM, f, .0014, None, False))
        if s < 0:
            crusted(o, q_[0], lambda c, n: ((c * n * [1, 1, 0]).sum(1) > 0) & (noise(c * 100, 6, 51) + .4 * noise(c * 100, 2, 52) > .10), .0065, .014, 94); overgrown(o, q_[0], lambda c, n: (c * n * [1, 1, 0]).sum(1) > 0, 40, (.005, .012), 26, f)


def limbs(o):
    """Pauldrons, arms and legs in plate. The left is as the smith made it, the right is half rock."""
    H, t = o.H, o.t; add = o.add; skin = o.skin; near = o.part_of(skin); rng = np.random.default_rng(8)
    for sd, s in (("L", 1), ("R", -1)):
        A = H[f"upperarm01.{sd}"]; up = norm(np.array([0, -.30 * s, 1.0]))
        for i in range(4)[::-1]:  # lames that ride over each other
            y = bell(A + [-.004, s * .008, .008], [0, s, 0], up, [(.058 + .024 * i, .118 - .046 * i), (.118 + .012 * i, .082 - .046 * i), (.142 + .008 * i, .030 - .046 * i), (.150 + .008 * i, -.010 - .046 * i)], -116 + 7 * i, 116 - 7 * i, 1.0, 44, 10); q = forged(y, "pauldron", PLATE, "Shoulder" + sd, TRIM, .0058, "blr", .056, .007, .7, 4, .0070, .015); worn(q[0], dark=.5); add(q)
            if s < 0:
                crusted(o, q[0], lambda c, n, A=A: ((c - A) * n).sum(1) > 0 if i == 0 else (((c - A) * n).sum(1) > 0) & (noise(c * 100, 5, 60 + i) > -.15), .0080, .015, 100 + i); overgrown(o, q[0], lambda c, n, A=A: ((c - A) * n).sum(1) > 0, 26, (.005, .013), 30 + i)
        c = A + [-.004, s * .008, .008] + up * .118; add(shade(lathe(c, up, [(.060, -.010), (.062, .004), (.046, .014), (.030, .020), (.026, .030), (.012, .040), (0, .044)], TRIM, "Shoulder" + sd, 20), lambda v: np.full(len(v), .95)))
        # Standing guard on the left shoulder.
        if s > 0:
            y = bell(A + [-.004, .008, .008], [0, 1, 0], [-.05, .30, 1.0], [(.150, .035), (.140, .075), (.150, .115), (.168, .145)], 128, 238, 1.0, 26, 9); q = forged(y, "guard", PLATE, "ShoulderL", TRIM, .0065, "tblr", .050, .007, .7, 9, .006, .015); worn(q[0], dark=.5); add(q)
        for (p_, q_), f, lo_, hi_, flare, ang in ((("upperarm01", "lowerarm01"), "Arm", .34, .80, .004, 180), (("lowerarm01", "wrist"), "Fore", .18, .97, .016, 180), (("upperleg01", "lowerleg01"), "Leg", .24, .84, .006, 122), (("lowerleg01", "foot"), "Shin", .10, .95, .010, 180)):
            P, Q = H[f"{p_}.{sd}"], H[f"{q_}.{sd}"]; L = np.linalg.norm(Q - P); names = {"Arm": ["arm", "fore"], "Fore": ["fore", "arm"], "Leg": ["leg", "shin"], "Shin": ["shin", "leg"]}[f]; rd = o.limb(f"{p_}.{sd}", f"{q_}.{sd}", np.linspace(-.02, 1.02, 13), [skin[np.isin(near, [n + sd for n in names])]], reach=.16 if "leg" in p_ else .12, ease=4)
            def lift(a, v, k=flare, f=f):
                x = np.cos(np.radians(a)); return .013 + k * ((1 - v) ** 3 if f != "Fore" else v ** 4) + .007 * np.sin(math.pi * v) + (.012 * np.exp(-((np.degrees(np.arccos(np.clip(x, -1, 1)))) / 13) ** 2) if f == "Shin" else 0)
            u = plate(rd, -ang, ang, lo_ * L, hi_ * L, lift, 46, 18); q = forged(u, "armour", PLATE, f + sd, TRIM, .0055, "tb" if ang > 170 else "tblr", 0, .006, .5, 3); worn(q[0], dark=.5); add(q)
            if s < 0:
                out_ = lambda c, n, P=P, d=norm(Q - P): (((c - P) - ((c - P) @ d)[:, None] * d) * n).sum(1) > 0; crusted(o, q[0], lambda c, n, f=f, out_=out_: out_(c, n) & ((noise(c * 100, 7, 64) + .4 * noise(c * 100, 2, 65) > -.05) | (f == "Fore")), .0056, .015, 110 + len(f)); overgrown(o, q[0], lambda c, n, P=P, d=norm(Q - P): ((((c - P) - ((c - P) @ d)[:, None] * d) * n).sum(1) > 0) & (noise(c * 100, 6, 66) > -.2), 34, (.004, .012), 40 + len(o.out))
            elif f in ("Shin", "Fore"):
                overgrown(o, q[0], lambda c, n, P=P, d=norm(Q - P): ((((c - P) - ((c - P) @ d)[:, None] * d) * n).sum(1) > 0) & (c[:, 2] < .30 if f == "Shin" else noise(c * 100, 5, 67) > .25), 36 if f == "Shin" else 14, (.003, .009), 50 + len(o.out))
        # Elbows and knees: a dome with a fan at the outer side. Brain coral has taken the right ones.
        for n, f, r, fw, wing in (("lowerarm01", "Elbow", .062, np.array([-.75, .55 * s, 0]), .070), ("lowerleg01", "Knee", .080, np.array([1.0, .10 * s, 0]), .085)):
            J = H[f"{n}.{sd}"]; x = norm(fw); y = np.cross(UP, x)
            if s < 0:
                k = r * 100; b = Block((-k - 3, -k - 4, -k - 4), (k + 7, k + 4, k + 4), .42); b.add(Ball((2.0, 0, 0), (k + .8, k + 1.4, k + 1.6)), 1).add(Ball((3.5, 2.5, 3.0), (k * .7, k * .7, k * .6)), 1.5).cut(Ball((-2, 0, 0), (k * .98, k * .98, k * 1.02)), .3).cut(Bar((-k - 6, 0, 0), (k + 4.4, 40, 40)), .4).ripple(lambda p: .5 * noise(p, 4, 3) + .42 * meander(p, 2.8, 8)); q = worn(b.piece("brain", CRUST, 2300, f + sd, 1), dark=.35, gain=1.5); q.grain = 4; add(set_down(q, J, np.stack([x, y, UP])))
            else:
                b = Block((-14, -15, -16), (16, 15, 16), .5); k = r * 100; q = Ball((0, 0, 0), (k + 2.4, k + 2.0, k + 2.8)); b.add(q, 1).add(Both(q, Slab((0, 0, 0), (40, .9, 40)), 1.3), .7).add(Both(q, Slab((0, 0, k * .72), (40, 40, .9)), .9), .5).add(Both(q, Slab((0, 0, -k * .72), (40, 40, .9)), .9), .5).cut(Ball((-1.2, 0, 0), (k + 1.2, k + .8, k + 1.6)), .3).cut(Bar((-16, 0, 0), (15, 40, 40)), .4); add(set_down(worn(b.piece("cop", PLATE, 1900, f + sd, 1), dark=.45), J, np.stack([x, y, UP]))); side = s if f == "Knee" else -s; w = y * (1 if y[1] * s > 0 else -1); g = np.linspace(-1, 1, 7); c = J + w * (r + .012) + x * .012; tip = np.array([c + UP * wing * .95 * math.sin(a * 1.25) - x * wing * math.cos(a * 1.25) * .9 + w * .014 for a in g]); root = np.array([c + x * .020 + UP * .030 * a for a in g]); add(fan(root, tip, PLATE, f + sd, .0030, .10, "wing", TRIM, 5, .0)); add(lathe(c + x * .012 + w * .006, w, [(.022, -.01), (.022, .003), (.014, .009), (0, .011)], TRIM, f + sd, 14))
        for p in hands(o, PLATE, .0075, 1.90, .6) if s > 0 else ():
            add(p)
        k, f_ = H[f"lowerleg01.{sd}"], H[f"foot.{sd}"]; x = norm((o.h.tail[f"foot.{sd}"] - f_) * [1, 1, 0]); R = np.stack([x, [-x[1], x[0], 0], UP]); shoe = Loft([(-9, 0, 5.0, 5.4, 5.4, 5.0, 2.6, 2.6), (0, 0, 6.2, 6.8, 6.6, 6.2, 2.6, 2.8), (9, 0, 4.9, 7.8, 5.2, 4.9, 2.4, 2.8), (16, 0, 3.9, 6.8, 4.0, 3.9, 2.4, 2.8), (22, 0, 3.0, 3.8, 2.8, 3.0, 2.2, 2.6)]); b = Block((-16, -13, -1), (30, 13, 24), .55); b.add(shoe, 1).add(Line([(-1, 0, 6), (-1, 0, 11)], [7.4, 7.0]), 2)
        for i in range(6):
            b.add(Both(shoe, Slab((.5 + 3.6 * i, 0, 5), (1.95, 30, 30), pitched(-20)), .28 + .20 * (i % 2)), .2)
        b.add(Both(Loft([(-9, 0, 1, 6.2, 6, 7, 2.4, 2.6), (0, 0, 1, 7.6, 7, 7, 2.4, 2.8), (9, 0, 1, 8.7, 7, 7, 2.4, 2.8), (16, 0, 1, 7.7, 7, 7, 2.4, 2.8), (23.2, 0, 1, 4.6, 7, 7, 2.2, 2.6)]), Slab((0, 0, .8), (60, 60, .9))), .3).cut(Bar((8, 0, -3), (40, 40, 3.0)), .2)
        b.ripple((lambda p: .07 * noise(p, 1.6, 1)) if s > 0 else (lambda p: .55 + .5 * noise(p, 4, 12) + .30 * meander(p, 2.6, 13))); q = worn(b.piece("sabaton", PLATE if s > 0 else CRUST, 2400 if s > 0 else 2800, "Foot" + sd, 1), dark=.4); add(set_down(q, [f_[0], f_[1], 0], R)); overgrown(o, q, lambda c, n: (n[:, 2] > -.1) & (c[:, 2] < .09), 30, (.003, .009), 60 + s)
    # The iron on his left shin.
    p, q = H["lowerleg01.L"], H["foot.L"]; d = norm(q - p); h = o.place("ShinL", (-14, 0, -34)); c = p + d * ((h - p) @ d); add(worn(lathe(c + d * .024, -d, [(.074, 0), (.092, -.002), (.100, .006), (.100, .040), (.092, .048), (.074, .046)], "reefknight_rust", "ShinL", 26, "shackle"), dark=.5)); b = norm((h - c) - d * ((h - c) @ d)); add(beam("lug", [c + b * .088, c + b * .118], .044, .026, d, "reefknight_rust", "ShinL", .25)); side = np.cross(d, b); g = np.linspace(-.4, math.pi + .4, 13); add(rod("eye", [c + b * (.112 + .030 * math.sin(x)) + side * .020 * math.cos(x) for x in g], .0072, 8, "reefknight_rust", "ShinL")); add(studs([c + side * .101 * k + b * .02 for k in (1, -1)], [side, -side], .012, "reefknight_rust", "ShinL")); o.shin = (c, b, d)


def helm(o):
    """The great whelk that took the place of his helm. The point lies backwards, the mouth is where he looks out."""
    H, t = o.H, o.t; add = o.add; hd = H["head"] * 100; rng = np.random.default_rng(2); C = np.array([hd[0] - 1.5, 0, hd[2] + 5.0]); a = norm(np.array([-.78, .26, .56])); u = norm(np.cross(a, [0, 1.0, 0])); u = u if u[2] > 0 else -u; w = np.cross(a, u); g = 1.62; N = 4.6; T = np.linspace(-.15, N, 200); s = g ** -T; th = -TAU_ * T + 2.3
    c = C + a * (47 * (1 - s))[:, None] + (6.6 * s)[:, None] * (np.cos(th)[:, None] * u + np.sin(th)[:, None] * w); r = 8.9 * s + .25; b = Block((C[0] - 46, -25, C[2] - 22), (C[0] + 26, 32, C[2] + 42), .60)
    for i in range(0, len(T) - 4, 4):
        b.add(Line(c[[i, i + 4]], r[[i, i + 4]]), .5)
    b.add(Ball(C + [2, 0, -1.5], (13.8, 13.0, 15.4)), 2.5); tree_ = cKDTree(c)
    for i, k in enumerate(np.arange(-.02, 3.6, 1 / 8.5)):  # knobs along the shoulder of every whorl
        j = np.argmin(np.abs(T - k)); rad = norm(np.cos(th[j]) * u + np.sin(th[j]) * w); way = norm(rad + a * .45); L = 6.4 * s[j] * rng.uniform(.8, 1.2)
        if c[j][2] + rad[2] * r[j] > C[2] - 7:
            b.add(Line([c[j] + way * r[j] * .80, c[j] + way * (r[j] + L * .5), c[j] + way * (r[j] + L)], [2.7 * s[j], 1.6 * s[j], .35]), 1.0)
    def skin(p):
        i = tree_.query(p)[1]; q = p - c[i]; rad = np.cos(th[i])[:, None] * u + np.sin(th[i])[:, None] * w; f = np.arctan2(q @ a, (q * rad).sum(1)); return (.17 * np.cos(f * 11) + .13 * np.cos(T[i] * TAU_ * 22 + .8 * np.sin(f * 3))) * np.clip(s[i] * 1.3, .25, 1) + .10 * noise(p, 1.6, 4)
    # Mouth: a long slit with a thick lip, and rusted iron in it with a gap for the eyes.
    mouth = Ball((C[0] + 10, 0, C[2] - 2.5), (12.5, 7.6, 12.0)); b.add(Both(Ball(C + [2, 0, -2.0], (15.2, 12.4, 16.2)), Ball((C[0] + 13, 0, C[2] - 2.5), (13, 9.8, 14.4)), .6), 1.4); b.ripple(skin); b.cut(mouth, 1.0).cut(Bar((C[0], 0, C[2] - 23.5), (40, 40, 8.0)), .8); p = worn(b.piece("whelk", "reefknight_shell", 14000, "Head", 1), dark=.32, gain=1.4); p.grain = 4
    i = tree_.query(p.v * 100)[1]; band = noise(np.stack([T[i] * 30, np.zeros(len(i)), p.v[:, 2] * 8], 1), 1.0, 6); shade(p, lambda v: (.50 + .50 * smooth(band, -.30, .20)) * (1 - .30 * smooth(noise(v * 100, 7, 9), .0, .6))); q, *rest = split(p, lambda c_, n: mouth(c_ * 100) < 1.0, "reefknight_nacre", "lip"); add(q, *rest); add(grown_over(p, lambda c_, n: (n[:, 2] > -.2) & (noise(c_ * 100, 7, 14) + .5 * noise(c_ * 100, 2.2, 15) > .38), "reefknight_algae", .0014, "algae", .15)); overgrown(o, p, lambda c_, n: (mouth(c_ * 100) > 1.5) & (noise(c_ * 100, 8, 17) > .12), 70, (.004, .011), 70)
    cz, cx = C[2] - 2.5, C[0] + 10; f = lambda y, z: np.array([cx + 1.6 - .085 * y * y - .010 * (z - cz) ** 2, y, z]) / 100
    b = Block((cx - 8, -9, cz - 14), (cx + 8, 9, cz + 14), .36); face = Both(Ball((cx - 8.6, 0, cz), (11.0, 10.2, 21)), Ball((cx, 0, cz), (13, 7.9, 12.4))); b.add(face, 0).cut(Ball((cx - 10.0, 0, cz), (11.0, 10.2, 21)), .2).add(Both(Ball((cx - 8.6, 0, cz), (11.0, 10.2, 21)), Slab((0, 0, 0), (60, .55, 60)), .8), .5).cut(Bar((cx, 0, cz + 3.2), (14, 6.6, .95), None, .5), .25)
    for y in (-4.2, -2.5, 2.5, 4.2):
        for z in (-2.6, -5.0, -7.4):
            b.cut(Bar((cx, y, cz + z), (14, .38, .85), None, .3), .2)
    b.ripple(lambda p: .10 * noise(p, 1.4, 5) + .10 * noise(p, 3, 6)); q = worn(b.piece("visor", "reefknight_rust", 3600, "Head", 1), dark=.4); add(q); add(Piece("dark", *t.ball(np.array([cx - 9.5, 0, cz]) / 100, (.100, .082, .124), 16, 12), "reefknight_dark", "Head")); add(beam("eyes", [np.array([cx + .3 - .05 * y * y, y, cz + 3.2]) / 100 for y in np.linspace(-5.6, 5.6, 9)], .010, .004, (1, 0, 0), "reefknight_eye", "Head", .2, per=1)); o.out[-1].v[:, 2] += 0; o.helm = surface([p]); o.whelk = p
    # Collar of mail and a gorget under it.
    n = H["neck01"]; neck = Round(t, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .14]], n + [0, 0, -.02], (.10, 0, 1), np.linspace(-.06, .14, 9), pad=.0, reach=.13, near=.014, ease=5)
    for i, (z0, z1, l0, l1) in enumerate(((.105, .030, .016, .030), (.055, -.030, .032, .066))):
        q = forged(plate(neck, -180, 180, z0, z1, lambda a, v, l0=l0, l1=l1: l0 + (l1 - l0) * v ** 1.3, 44, 8), "gorget", PLATE, "Neck" if i == 0 else "Chest", TRIM, .0055, "tb", .056, .006, .6, 3, .0055, .014); worn(q[0], dark=.5); add(q)


def reef(o):
    """What has grown on him: a bleached stag's horn coral over the right shoulder, shelves on the arm, sponges behind, and the living red one."""
    H, t = o.H, o.t; add = o.add; S = H["upperarm01.R"] * 100; rng = np.random.default_rng(21); z = o.waist * 100 - 105.9
    white = tree([((-3, -19, S[2] + 8), (.05, -.55, 1), 23, 3.5), ((-11, -15, S[2] + 6), (-.62, -.30, 1), 21, 3.1), ((3, -24, S[2] + 6), (.40, -.95, .8), 17, 2.7), ((-12, -22, S[2] + 1), (-.7, -1.0, .55), 17, 2.6)], rng, 4, .26, .20, (.42, .80), (.66, .84), .62, lambda p: np.linalg.norm((p - H["head"] * 100 - [-6, 3, 6]) / [1.6, 1, 1]) > 21.5); q = grown_coral(white, "staghorn", CORAL, 17500, "Chest", .60, (1.15, .13), 3, (Ball((-4, -19, S[2] + 5), (12, 9, 5.5)),)); d = np.linalg.norm(q.v * 100 - [-4, -18, S[2] + 5], axis=1); shade(q, lambda v: .60 + .40 * smooth(d, 8, 30)); q.light = .3; add(q); add(grown_over(q, lambda c, n: (n[:, 2] > -.3) & (c[:, 2] * 100 < S[2] + 24 + 8 * noise(c * 100, 6, 8)) & (noise(c * 100, 3, 9) > -.25), "reefknight_algae", .0012, "algae", .1))
    # Shelves, like roofs over each other.
    for i, (at, r, tilt) in enumerate((((1, -36, S[2] + 5), 13.5, 10), ((-6, -40, S[2] - 6), 11.0, 16), ((6, -38, S[2] - 13.5), 8.5, 20))):
        b = Block((-20, -20, -8), (20, 20, 7), .48); b.add(Ball((0, 0, 0), (r, r * .92, 1.25)), 0).add(Line([(0, 5, -7), (0, 2, -2), (0, 0, 0)], [2.6, 2.2, 3.4]), 2.0); b.ripple(lambda p, r=r, i=i: 1.5 * smooth(np.hypot(p[:, 0], p[:, 1]), r * .5, r) * noise(np.stack([np.arctan2(p[:, 1], p[:, 0]) * 5, np.hypot(p[:, 0], p[:, 1]) * .15, np.zeros(len(p)) + i], 1), 1.6, 15) + .32 * (p[:, 2] > 0) * polyps(p, 1.5, 16 + i) - .30 * (p[:, 2] < 0) * np.abs(np.sin(np.arctan2(p[:, 1], p[:, 0]) * 17)) + .4 * noise(p, 5, 17)); q = worn(b.piece("shelf", "reefknight_shelf", 3600 - 600 * i, "ShoulderR", 1), dark=.4, gain=1.2); c = np.hypot(q.v[:, 0], q.v[:, 1]) * 100; shade(q, lambda v: .62 + .38 * smooth(c, r * .62, r)); q, *e = split(q, lambda c_, n, r=r: np.hypot(c_[:, 0], c_[:, 1]) * 100 > r * .90 + .5 * noise(c_ * 100, 2, 18), CORAL, "shelfrim"); R = turn([1, 0, 0], tilt) @ turn([0, 1, 0], (-6, 10, -14)[i])
        for p in (q, *e):
            add(set_down(p, np.array(at) / 100, R))
    # Tubes of sponge on the back, and mussels wherever two plates meet.
    for i in range(9):
        a = rng.uniform(0, TAU_); p = np.array([-13.5 - rng.uniform(0, 5), -9 + 8 * math.cos(a), 138 + z + 9 * math.sin(a)]) / 100; d = norm(np.array([-.75, rng.uniform(-.5, .3), rng.uniform(.6, 1.2)])); L, r = rng.uniform(.09, .20), rng.uniform(.016, .027); q = lathe(p, d, [(r * .8, -.03), (r * .9, .0), (r * 1.05, L * .4), (r * .95, L * .75), (r * 1.18, L * .97), (r * 1.05, L), (r * .70, L * .97), (r * .55, L * .8), (r * .4, L * .7), (0, L * .7)], "reefknight_sponge", "Chest", 13, "sponge", ridge=.05, ridges=5); q.v += .0035 * np.stack([noise(q.v * 100, 2.2, 80 + k) for k in range(3)], 1); shade(q, lambda v, p=p, d=d, L=L: .55 + .45 * smooth((v - p) @ d, .0, L)); add(q)
    P, N = scatter(o.body, 24, rng, lambda c, n: (np.abs(c[:, 1] + .05 + .06 * noise(c * 100, 12, 3)) < .045) & (c[:, 2] < 1.40 + z / 100) & (c[:, 0] > 0)); add(mussels(P, N, (.012, .024), 7, "Chest")); P, N = scatter(o.body, 18, rng, lambda c, n: (np.abs(c[:, 1] + .02) < .10) & (c[:, 0] < -.05) & (c[:, 2] < 1.28 + z / 100)); add(mussels(P, N, (.012, .022), 8, "Chest"))
    # The red coral still lives. It has its root in him.
    q = HEART + [0, 0, z]; red = tree([(q - [4, 0, 0], (1.0, .35, .55), 7.5, 1.05), (q - [4, -1, 1], (.9, 1.0, -.10), 7.0, .90), (q - [4, 1, 1], (1.0, -.55, .15), 6.5, .90), (q - [4, 0, 2], (.9, .15, -.75), 6.0, .80)], rng, 4, .30, .06, (.5, .9), (.66, .84)); q_ = grown_coral(red, "redcoral", RED, 7000, "Chest", .34, (.8, .06), 9); q_.light = .45; add(q_); tips = np.array([b[1] for b in red if b[3] < .52])[::4]; add(join("polyp", [t.ball(p / 100, (.0040, .0040, .0040), 6, 4) for p in tips], "reefknight_polyp", "Chest"))
    # A star on the left breast, where the plate is bare, and one on the thigh.
    for at, way, r, f, sp in ((None, (1, .55, .1), 5.2, "ShoulderL", .3),):
        b = Block((-3, -8, -8), (4, 8, 8), .32); [b.add(Line([(0, 0, 0), (.0, math.cos(k) * r * .6, math.sin(k) * r * .6), (-.5, math.cos(k + .12) * r * 1.25, math.sin(k + .12) * r * 1.25)], [1.55, 1.15, .45]), .9) for k in np.linspace(0, TAU_, 6)[:-1] + sp]; b.cut(Bar((-3.2, 0, 0), (2.4, 20, 20)), .3).ripple(lambda p: .16 * polyps(p, 1.0, 4)); A = H["upperarm01.L"]; x = norm(np.array([.80, .62, .28])); y = norm(np.cross(UP, x)); add(set_down(worn(b.piece("star", "reefknight_star", 1500, f, 1), dark=.5), A + [-.004, .008, .0] + x * .172, np.stack([x, y, np.cross(x, y)])))


def kelp(line, side, wide, seed, follow, ruffle=.012, nv=22):
    """A blade of kelp: a rib down the middle and edges that are longer than it is."""
    rng = np.random.default_rng(seed); L = smooth_line(line, 8); s = np.linspace(0, 1, nv); C = np.stack([np.interp(s, np.linspace(0, 1, len(L)), L[:, i]) for i in range(3)], 1); d = norm(np.gradient(C, axis=0)); y = norm(np.asarray(side, float) - d * (d @ np.asarray(side, float))[:, None]); n = np.cross(d, y); u = np.linspace(-1, 1, 7); w = wide * .5 * np.interp(s, [0, .10, .35, .75, 1], [.25, .75, 1.0, .85, .08]); ph = rng.uniform(0, 6, 2); G = C[:, None] + y[:, None] * (u[None, :, None] * w[:, None, None]) + n[:, None] * (ruffle * np.abs(u[None, :, None]) ** 2 * np.sin(s[:, None, None] * 34 + ph[0] + (u[None, :, None] > 0) * ph[1]) + .010 * np.abs(u[None, :, None]))
    m = 7; g = G.reshape(-1, 3); f = [[i * m + j, i * m + j + 1, i * m + m + j + 1, i * m + m + j] for i in range(nv - 1) for j in range(m - 1)]; nn = normals(g, f); e = len(g); q = Piece("kelp", np.vstack([g + nn * .0011, g - nn * .0011]), f + [[e + i for i in x[::-1]] for x in f], "reefknight_kelp", follow); uv = np.stack([np.tile(np.linspace(0, wide, m), nv), np.repeat(s * np.linalg.norm(np.diff(C, axis=0), axis=1).sum(), m)], 1); pinned(q, np.vstack([uv, uv]), 5.0); q.tone = np.tile(np.clip(.62 + .38 * np.abs(np.tile(u, nv)) + .10 * rng.normal(0, 1, e), .4, 1), 2); q.light = .4; return [q, rod("rib", C + n * .001, np.interp(s, [0, 1], [.0042, .0012]), 3, "reefknight_kelp", follow)]


def hanging(o):
    """The rags of his surcoat with his sign on them, kelp, and the first links of the anchor chain."""
    H, t = o.H, o.t; add = o.add; W = o.waist; rng = np.random.default_rng(31)
    for x, L in ((20, 44), (-20, 50)):
        s = 1 if x > 0 else -1; b, a, e = o.hang("Pelvis", (x, 0, 2), L, 4, (s, 0, 0), 13); nu, nv = 23, 34
        u, v = np.meshgrid(np.linspace(-1, 1, nu), np.linspace(-.03, 1, nv)); w = (9.0 if s > 0 else 12.5) + 1.5 * v; X = s * (-.022 * (u * w) ** 2 + 1.0 * np.sin(u * 5.2 + v * 1.8 + s) * np.clip(v * 1.5 + .1, 0, 1) + .5 * np.sin(u * 10 + 2 * v)); G = np.stack([X + a[0] * 100, u * w, a[2] * 100 - v * L], -1) * .01; pt = Patch(lambda uu, vv, G=G: grid_at(G, uu, vv), [0, 0, W - .3], nu, nv); q = rip(pt.shell("surcoat", "reefknight_surcoat", .004, b, .9, 40), .55, e[2] - .02, e[2] + .20, 11 + s); shade(q, lambda v_: .50 + .50 * smooth(v_[:, 2], e[2] - .02, e[2] + .34)); along_chain(q, [a, e], [b], .06, "Pelvis"); add(q)
        if s > 0:  # an anchor under three waves, nearly washed out
            p = lambda pts, wd: add(pt.ribbon("sign", .5 + np.array([k[0] for k in pts]) / 19.5, np.array([k[1] for k in pts]), wd, "reefknight_sign", b, .0016, None, False)); p([(0, .26 + .035 * i) for i in range(11)], .013); p([(-4 + .8 * i, .33) for i in range(11)], .011); g = np.linspace(-1.2, 1.2, 15); p([(5.4 * math.sin(k), .50 + .135 * math.cos(k)) for k in g], .013); g = np.linspace(0, TAU_, 13); p([(1.3 * math.sin(k), .225 + .030 * math.cos(k)) for k in g], .008)
        for i, (y, l, wd) in enumerate((((-7.5, 1.02, .060), (8.0, .86, .052)) if s > 0 else ((-10, .98, .070), (-2.5, 1.06, .066), (6.0, .92, .060), (11.0, .72, .050)))):
            z = -L * l; add(*[along_chain(q_, [a, e], [b], .06, "Pelvis") for q_ in kelp(np.array([[a[0] * 100 + s * k, y + dy, a[2] * 100 + zz] for k, dy, zz in ((-1.5, 0, 3), (1.6, rng.uniform(-1, 1), z * .33), (2.4, rng.uniform(-2, 2), z * .68), (2.0, rng.uniform(-2, 2), z))]) / 100, (0, 1, 0), wd, 40 + i + 10 * s, b)])
    for s in (-1, 1):
        b, a, e = o.hang("Pelvis", (2, 23 * s, 2), 40, 4, (0, s, 0), 13); y = a[1] * 100
        for i, (x, l, wd) in enumerate(((-7.0, .95, .064), (-1.0, 1.05, .070), (5.5, .86, .058))):
            z = -40 * l; add(*[along_chain(q_, [a, e], [b], .06, "Pelvis") for q_ in kelp(np.array([[a[0] * 100 + x + dx, y - s * k, a[2] * 100 + zz] for k, dx, zz in ((2.4, 0, 3), (.2, rng.uniform(-1, 1), z * .33), (-.5, rng.uniform(-2, 2), z * .68), (.0, rng.uniform(-2, 2), z))]) / 100, (1, 0, 0), wd, 80 + i + 10 * s, b)])
    # A rope belt that all of it is tied to.
    g = np.linspace(0, TAU_, 61); p = o.hip.point(g, np.full(61, W - .055), .062) * [1, 1, 1] + np.stack([0 * g, 0 * g, .008 * np.sin(g * 3)], 1); add(rod("ropebelt", p, .0135, 9, "ropewet" if "ropewet" in FABRIC else "straw", "Pelvis", False, 1.0, .16)); 
    a, h, e = o.hang("ShinL", (-14, 0, -34), 9, .6, (-1, 0, 0)); b2, h2, e2 = o.below(a, 9, .6); add(chain([h + [0, 0, .012], h - [0, 0, .088]], .056, .0085, "reefknight_rust", a), chain([h2 + [0, 0, .004], h2 - [0, 0, .095]], .056, .0085, "reefknight_rust", b2))
    # Kelp over the left shoulder, like what is left of a cloak.
    for i in range(5):
        y = .19 - .055 * i; top = np.array([-.05, y, H["neck01"][2] + .005 - .035 * (y > .13)]); q = np.array([top, [-.155, y * 1.05, H["neck01"][2] - .12], [-.180, y * 1.1 + .01, H["neck01"][2] - .30], [-.170, y * 1.12, H["neck01"][2] - .46 - .05 * (i % 2)]]); tr = []
        for k in q[1:3]:
            h = o.shell.ray_cast(Vector((-1, k[1], k[2])), Vector((1, 0, 0))); tr.append(np.array(h[0]) - [.012, 0, 0] if h[0] is not None else k)
        q[1:3] = tr; q[3][0] = min(q[2][0] - .01, q[3][0]); add(*kelp(q, (0, 1, 0), .075, 120 + i, "Chest", .012, 24))


def grid_at(G, u, v):
    """Reads a grid of points between its lines."""
    nv, nu = G.shape[:2]; x, y = u * (nu - 1), v * (nv - 1); j, i = np.minimum(x.astype(int), nu - 2), np.minimum(y.astype(int), nv - 2); a, b = (x - j)[:, None], (y - i)[:, None]; return (G[i, j] * (1 - a) + G[i, j + 1] * a) * (1 - b) + (G[i + 1, j] * (1 - a) + G[i + 1, j + 1] * a) * b
