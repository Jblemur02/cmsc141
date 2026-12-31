"""The Cave Listener: the man who was left below to hear whether anybody knocked. He sat so still that the cave grew over his back and his eyes closed for good. What is left of him are the ears, two torn red sails."""
import math
import numpy as np
from mathutils import Vector
from scipy.interpolate import PchipInterpolator
import dress, person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, surface

LOOK, SHARES = "CaveListener", GIANT
FABRIC.update({
    "cavelistener_skin": ("Plain", (.70, .575, .490), .85, 0, .9), "cavelistener_drip": ("Sand", (1.75, 1.52, 1.16), .55, 0, .8), "cavelistener_ear": ("Plain", (.47, .062, .046), 1.5, 0, 1), "cavelistener_maw": ("Plain", (.20, .030, .030), .45, 0, 1),
    "cavelistener_tooth": ("Plain", (1.30, 1.10, .78), .45, 0, .4), "cavelistener_claw": ("Plain", (.20, .165, .13), .55, 0, .5), "cavelistener_rope": ("Rope", (.86, .74, .56), 1.1, 0, 1), "cavelistener_leather": ("Plain", (.20, .125, .080), 1.05, 0, .7),
    "cavelistener_rag": ("Cloth", (.235, .245, .250), 1.1, 0, 1), "cavelistener_stone": ("Rock", (.60, .58, .60), .85, 0, .5), "cavelistener_bronze": ("Bronze", (.86, .74, .60), 1.0, 1, 0), "cavelistener_thread": ("Rope", (.22, .19, .17), 1.0, 0, 1),
})
SKIN, DRIP, EAR = "cavelistener_skin", "cavelistener_drip", "cavelistener_ear"


# ---- the ears ----

def ear_shape(s):
    """The dish of one ear in centimetres from the head joint, X forward, Y to the left, Z up. Returns the function from (along, across) to points; `across` runs from the inner edge, -1, to the outer edge, 1."""
    line = smooth_line(np.array([(-.5, 7.0, 10), (-1.0, 11.2, 20), (-3.0, 18.5, 36), (-6.5, 27.5, 52), (-12.5, 40.5, 67.5)], float), 12); at = np.linspace(0, 1, len(line)); way = norm(np.gradient(line, axis=0)); front = norm(np.array([1, .10, .16]) - way * (way @ np.array([1, .10, .16]))[:, None]); out = np.cross(way, front); out *= np.sign((out * [0, 1, -1]).sum(1))[:, None]
    # Bites out of the edge, not the same on both sides.
    cuts = [(.36, .34, .020), (.40, .10, .030), (.66, .16, .016), (.80, .22, .014)] if s > 0 else [(.52, .40, .024), (.57, .14, .030), (.74, .12, .018)]
    def f(u, v, lift=0.0, bite=True):
        u, v = np.asarray(u, float), np.asarray(v, float); I = lambda a: np.stack([np.interp(u, at, a[:, k]) for k in range(3)], -1); c, w, d, y = I(line), I(way), I(front), I(out)
        big = np.sin(math.pi * np.clip(u, 0, 1) ** .66); curve = lambda w_: PchipInterpolator([0, .10, .25, .42, .62, .82, .94, 1], w_)(np.clip(u, 0, 1)); wide = np.where(v > 0, curve([3.6, 5.6, 11.0, 14.6, 13.0, 7.4, 2.8, .15]), curve([3.2, 4.6, 7.8, 10.4, 9.6, 5.8, 2.2, .15])); half = np.interp(u, [0, .10, .25, .50, 1], [152, 128, 90, 62, 34]) * math.pi / 180; R = wide / np.sin(np.minimum(half, math.pi / 2))
        if bite:
            for a, deep, thin_ in cuts:
                v = np.where(v > 0, v * (1 - deep * np.exp(-((u - a) / thin_) ** 2)), v)
        a = v * half; y_ = R * np.sin(a) + np.where(half > math.pi / 2, 0, 0); x_ = R * (1 - np.cos(a)); n = -y * np.sin(a)[..., None] + d * np.cos(a)[..., None]
        ruffle = .55 * np.sin(u * 23 + (2 if v is None else 0)) * np.abs(v) ** 3 * big; p = c + y * y_[..., None] + d * (x_ + ruffle)[..., None] - w * (3.0 * v ** 2 * (1 - u) * 1.2)[..., None] + n * np.asarray(lift)[..., None]; return p * [1, s, 1], n * [1, s, 1]
    return f


def ears(o):
    J = o.F["Head"][0]; nu, nv = 78, 45; u, v = np.meshgrid(np.linspace(.0, .995, nu), np.linspace(-1, 1, nv), indexing="ij"); grid = [[i * nv + j, i * nv + j + 1, i * nv + nv + j + 1, i * nv + nv + j] for i in range(nu - 1) for j in range(nv - 1)]
    for s, sd in ((1, "L"), (-1, "R")):
        f = ear_shape(s); mid = np.exp(-(v / .72) ** 4); span = smooth(u, .10, .24) * (1 - smooth(u, .80, .96)); wave = u * 13 + .9 * v ** 2 + .12 * np.sin(v * 5 + s); pleat = np.cos(TAU * wave); ridge = span * mid * (.42 * pleat) * np.interp(u, [.1, .4, .9], [.6, 1, .5]); keel = sum(h * np.exp(-((v - a - b * (u - .4)) / w) ** 2) * (1 - u) for a, b, w, h in ((-.10, .1, .05, .9), (.34, .32, .045, .7), (-.46, -.3, .05, .55)))
        P, N = f(u, v, .30 + ridge + keel); B, M = f(u, v, -.26 + .45 * ridge - .10 * keel); C = P.reshape(-1, 3); q = grid if (normals(C, grid) * N.reshape(-1, 3)).sum() > 0 else [x[::-1] for x in grid]; follow = "Lid" + sd; uv = np.stack([v * 16, u * 60], -1).reshape(-1, 2)
        n3 = np.stack([u.ravel() * 9, v.ravel() * 3.2, np.full(u.size, 3.0 + s)], 1); vein = np.exp(-(noise(n3, 1.0, 11) / .085) ** 2) * .8 + np.exp(-(noise(n3 * 2.1, 1.0, 12) / .09) ** 2) * .45; deep = (.20 + .80 * smooth(u, .06, .62) ** .8) * (.80 + .20 * pleat * span * mid) * (1 - .30 * (1 - np.abs(v)) ** 2 * (1 - u))
        inner = pinned(Piece("ear", J + C / 100, q, EAR, follow), uv); inner.tone = np.clip(deep.ravel() * (1 - .46 * np.clip(vein, 0, 1)) + .22 * (smooth(np.abs(v), .74, 1.0)).ravel(), .1, 1); inner.light = .35; inner.keep = .95; inner.grain = 5
        back = pinned(Piece("earback", J + B.reshape(-1, 3) / 100, [x[::-1] for x in q], SKIN, follow), uv); back.tone = np.clip((.62 + .22 * noise(n3 * 1.6, 1.0, 13)) * (1 - .30 * np.clip(vein, 0, 1)) + .10 * np.abs(v).ravel(), .1, 1); back.light = .3; back.keep = .7; o.add(inner, back)
        # The edge: rolled skin all round, open only at the root.
        a = np.linspace(.0, .995, 96); L, _ = f(a, np.full(96, -1.0)); O, _ = f(a, np.full(96, 1.0)); tip, _ = f(np.full(5, .998), np.linspace(-.9, .9, 5)); rim = np.concatenate([L, tip, O[::-1]]); r = np.concatenate([np.interp(a, [0, .2, .8, 1], [.85, .62, .42, .30]), np.full(5, .30), np.interp(a, [0, .2, .8, 1], [.95, .72, .46, .30])[::-1]]); e = rod("earrim", J + rim / 100, r / 100, 7, SKIN, follow, True, .85); e.tone = np.full(len(e.v), .82); o.add(e)
        # Long hairs that keep the dust out.
        pu, pv = np.random.default_rng(5 + s).uniform((.07, -.60), (.24, .60), (40, 2)).T; p, n = f(pu, pv, .3); o.add(pelt("earhair", "cavelistener_tooth", J + p / 100, n, lambda p_, n_: np.tile([.6, .5 * s, .6], (len(p_), 1)), (.022, .055), .0022, .0008, 8, follow, 1.2, .5, 4, .3, 0, (.35, .8)))
        # What was hung in them: slivers of the stone that rang when he struck it, each on a bronze ring.
        for k, (a, long) in enumerate(((.30, 5.2), (.47, 7.0), (.56, 4.4), (.72, 5.8)) if s > 0 else ((.33, 6.4), (.66, 4.6))):
            p, _ = f(np.array(a), np.array(1.0)); p = J + p / 100 - [0, 0, .002]; g = np.linspace(0, TAU, 13); o.add(rod("earring", p + np.stack([.011 * np.sin(g), 0 * g, .011 * np.cos(g) - .008], 1), .0019, 5, "cavelistener_bronze", follow, False)); c = p - [0, 0, .021]; o.add(rod("cord", [c + [0, 0, .003], c - [0, 0, .016]], .0016, 4, "cavelistener_thread", follow)); o.add(sliver(c - [0, 0, .013], long / 100, .0085, 20 + k + 5 * s, follow))
    # One of them was mended once, by somebody with steady hands.
    f = ear_shape(-1)
    for k, v in enumerate((.58, .68, .78, .88)):
        w = .030 + .008 * k; p, n = f(np.array([.52 - w, .52 - w * .5, .52, .52 + w * .5, .52 + w]) + .006 * (k % 2), np.full(5, v), np.array([.2, .75, .85, .75, .2]), False); o.add(rod("stitch", J + p / 100, .0021, 5, "cavelistener_thread", "LidR"))


def sliver(top, long, wide, seed, follow):
    """A splinter of basalt with a waist cut for its cord."""
    r = np.random.default_rng(seed); k = 6; a = np.arange(k) / k * TAU + r.uniform(0, 1); R = wide * r.uniform(.7, 1.15, k); z = np.array([0, .10, .18, .55, .90, 1.0]) * long; w = np.array([.45, .85, 1.0, 1.05, .80, .25]); V = [top + np.stack([np.cos(a) * R * .55, np.sin(a) * R, np.full(k, 0.0)], 1) * x + [0, 0, -h] + r.normal(0, wide * .05, (k, 3)) for h, x in zip(z, w)] + [[top], [top - [0, 0, long * 1.02]]]; n = len(z)
    f = [[i * k + j, i * k + (j + 1) % k, i * k + k + (j + 1) % k, i * k + k + j] for i in range(n - 1) for j in range(k)] + [[(j + 1) % k, j, n * k] for j in range(k)] + [[(n - 1) * k + j, (n - 1) * k + (j + 1) % k, n * k + 1] for j in range(k)]; p = outside(Piece("sliver", np.concatenate(V), f, "cavelistener_stone", follow)); p.tone = np.concatenate([np.full(k, t) for t in (.6, .8, .9, 1, 1, .9)] + [[.6, .9]]); p.grain = 6; return p


# ---- the body ----

def gaunt(o):
    """A starved man with every rib to be counted. The skin sinks between the bones."""
    H = o.H; cm = lambda n: H[n] * 100; S, W, N, K = cm("upperarm01.L"), o.waist * 100, cm("neck01"), cm("lowerleg01.L"); b = grown(o, .62, 6, N[2] + 4, 82, -.55, (-30, 30)); b.cut(Bar((18, 0, N[2] + 6), (10, 20, 7)), 2)
    b.cut(Ball((15.5, 0, W + 1), (9.5, 14, 13)), 6)
    b.add(Line([(11.6, 0, 145), (12.8, 0, 134), (12.0, 0, 125)], [1.3, 1.5, .9]), 1.6)
    for i in range(17):  # the spine
        z = 98 + 3.45 * i; x = np.interp(z, [96, 106, 118, 134, 148, 156], [-11.0, -8.6, -9.4, -12.4, -10.0, -6.0]); b.add(Ball((x, 0, z), (2.2, 1.25, 1.5), (1, 0, -.35), (.35, 0, 1)), .8)
    for s, sd in ((1, "L"), (-1, "R")):
        a, e, w, h, k, f = (cm(f"{n}.{sd}") for n in ("upperarm01", "lowerarm01", "wrist", "upperleg01", "lowerleg01", "foot"))
        b.add(Line([(9.0, s * 2.2, 147.5), (9.6, s * 8, 149), (5.6, s * 14, 150), (2.5, s * 18.5, 147.5)], [1.4, 1.1, 1.1, 1.5]), 1.0).cut(Ball((7.6, s * 7.5, 153), (2.6, 5.0, 2.4)), 1.6)  # collar bones
        b.add(Line([(-11.4, s * 4.8, 145), (-12.6, s * 6.8, 134), (-11.0, s * 11.0, 127.5), (-9.6, s * 15.6, 140), (-7.6, s * 17.5, 147)], [1.0, 1.3, 1.5, 1.2, 1.4]), 1.2).add(Ball((-11.0, s * 10, 137), (2.0, 6.0, 7.5)), 2.0)  # shoulder blades
        b.add(Line([(7.4, s * 8.6, W - 5.2), (3.6, s * 13.6, W - 1.6), (-4.5, s * 13.4, W - .8), (-9.0, s * 6.0, W - 4.5)], [1.4, 1.5, 1.5, 1.3]), 1.6)  # hip bones
        b.add(Ball(a + [.5, s * .6, .8], (4.6, 4.4, 4.6)), 2.5).add(Ball(e + [-1.2, 0, 0], (3.2, 3.2, 3.6)), 1.6).add(Ball(e + [-3.6, 0, -.6], (1.9, 1.5, 2.0)), .9).add(Ball(k + [2.8, 0, .6], (3.4, 3.7, 4.2)), 1.8).add(Ball(w + [-.4, s * 1.4, 1.6], (1.3, 1.2, 1.4)), .8)
        for q, r in ((.32, 1.5), (.62, 1.3)):  # muscles gone to cords
            m = a + (e - a) * q; b.cut(Ball(m + [0, s * 5.5, 0], (3.6, 2.2, 7.0)), 2.5)
        d = norm(w - e); b.add(Line([e + [2.6, s * .4, -2], e + (w - e) * .5 + [2.5, 0, 0], w + [1.5, 0, 0]], [.9, .75, .6]), .9).add(Line([h * .8 + k * .2 + [6.0, s * 1.0, 0], h * .4 + k * .6 + [5.4, s * .6, 0], k + [4.4, 0, 3]], [1.4, 1.2, .9]), 1.6).add(Line([k * .85 + f * .15 + [5.6, 0, 0], k * .5 + f * .5 + [4.8, 0, 0], f + [3.4, 0, 6]], [1.0, .8, .7]), 1.0)
        b.add(Line([(2.0, s * 5.0, N[2] + 11), (5.0, s * 3.6, N[2] + 3), (8.2, s * 1.8, N[2] - 5.4)], [1.0, .95, .8]), .9)
    for i in range(6):  # wind pipe
        b.add(Ball((8.4 - .30 * i, 0, N[2] - 2 + 2.2 * i), (1.5, 1.7, 1.0)), .7)
    def bones(p):
        """Every rib, and the skin that has sunk in between and below them."""
        a = np.abs(np.arctan2(p[:, 1], p[:, 0] + 1.0)); z = p[:, 2] + 7.5 * (a / math.pi) - 2.5 * (1 - a / math.pi) * smooth(a, .25, 1.0) + 7 * np.cos(a) * (np.cos(a) > 0); low = np.interp(a, [0, .35, 1.1, 2.0, 2.9, math.pi], [139, 131, 117, 112, 114, 114]); on = smooth(p[:, 2], low - 1.5, low + 2.5) * (1 - smooth(p[:, 2], 146, 151)) * smooth(a, .16, .34) * (1 - smooth(a, 2.66, 2.92)) * (1 - smooth(np.abs(p[:, 1]), 19, 22)); r = np.cos(TAU * z / 5.0)
        belly = smooth(p[:, 2], W - 4, W + 3) * (1 - smooth(p[:, 2], low - 3, low + 1)) * (np.abs(p[:, 1]) < 24); margin = np.exp(-((p[:, 2] - low) / 1.2) ** 2) * (a < 1.9) * (np.abs(p[:, 1]) < 22); return on * (.95 * np.sign(r) * np.abs(r) ** .8 - .55) - 1.5 * belly + .75 * margin
    b.ripple(bones, 4.0).ripple(lambda p: .10 * noise(p, 3.0, 1) + .06 * noise(p, 1.1, 2) - .16 * np.exp(-((np.sin(p[:, 2] * 1.5 + .8 * noise(p, 7, 3)) - 1) / .25) ** 2) * (np.abs(p[:, 0]) > 2), 2.4); q = limbless(b.piece("body", SKIN, 50000, even=1), o, 1.93, 1.88); q.keep = .9; q.span = .05; q.grain = 3.4; q.light = .35; worn(q, .010, .30, 1.25); age(q); o.add(q); o.skin3 = q; o.tree = surface([q])
    for h in hands(o, SKIN, .0015, 1.88, .7, "cavelistener_claw", .042):
        if h.name == "hand":  # black from the rock he feels his way along
            worn(h, .006, .35); age(h); mid = H["wrist." + h.follow[-1]]; shade(h, lambda v: .34 + .66 * (1 - smooth(np.linalg.norm(v - mid, axis=1) + .012 * noise(v * 100, 3, 9), .03, .12)))
        o.add(h)
    n = normals(o.h.v, o.t.body_f)
    for s, sd in ((1, "L"), (-1, "R")):  # feet that have not worn a shoe for long
        m = (o.leg > 1.85) & (o.h.v[:, 1] * s > 0); f = [q for q in o.t.body_f if all(m[i] for i in q)]; used = np.unique([i for q in f for i in q]); back = {int(i): k for k, i in enumerate(used)}; q = Piece("foot", o.h.v[used] + n[used] * .0015, [[back[i] for i in q] for q in f], SKIN, "Foot" + sd, None, .8); worn(q, .006, .35); age(q); shade(q, lambda v: .36 + .64 * smooth(v[:, 2], .005, .10)); o.add(q)


def age(p):
    """Dirt and bad blood under pale skin."""
    c = p.v * 100; return shade(p, lambda v: (.80 + .26 * noise(c, 5.5, 21)) * (1 - .34 * np.exp(-(noise(c * [1, 1, .55], 4.0, 22) / .045) ** 2) * smooth(noise(c, 11, 23), -.2, .3)) * (1 - .34 * smooth(noise(c, 9, 24), .10, .6)))


# ---- the face ----

def face(o):
    J = o.F["Head"][0]; b = Block((-16, -14, -15), (21, 14, 31), .30)
    b.add(Loft([(-3.8, 0, -14, 5.4, 8.6, 4.8), (-3.2, 0, -8, 4.7, 8.6, 4.4), (-2.2, 0, -3, 4.8, 9.6, 4.4), (-1.6, 0, 4, 5.6, 8.0, 4.8), (-1.5, 0, 11, 5.4, 7.0, 4.6)], (1, 0, 0)), 1).add(Ball((-2.2, 0, 16.0), (10.6, 8.0, 10.2), (1, 0, -.18), (.18, 0, 1)), 4).add(Ball((3.2, 0, -2.4), (4.6, 3.9, 3.4)), 2.5).add(Loft([(-1, 0, -3.4, 3.0, 5.6, 3.0), (3.4, 0, -2.6, 3.0, 5.5, 2.6), (7.6, 0, -2.0, 2.0, 4.2, 1.9), (10.4, 0, -1.6, 1.0, 2.6, 1.0)]), 1.6).add(Loft([(1, 0, 10.5, 7.0, 7.0, 6.2), (7, 0, 9.6, 5.8, 5.4, 4.6), (11.5, 0, 8.4, 4.6, 3.4, 3.4), (14.4, 0, 7.2, 3.0, 2.2, 2.3)]), 2)
    for s in (1, -1):
        b.add(Line([(9.8, s * .8, 17.6), (9.4, s * 3.0, 17.8), (7.6, s * 6.2, 14.4), (2.0, s * 7.6, 11.6), (-3, s * 7.4, 11.4)], [.8, .85, .8, .9, .7]), 2.2).add(Line([(10.6, s * 4.2, 8.4), (7.0, s * 6.6, 8.4), (2.0, s * 7.4, 9.4)], [.8, 1.0, .8]), 1.2)  # brow, cheek bone
        b.cut(Ball((9.6, s * 4.0, 12.8), (3.2, 2.6, 2.5)), 1.0).add(Ball((6.0, s * 3.9, 12.5), (2.0, 2.5, 2.1)), 1.0)  # what was an eye has grown shut
        b.cut(Line([(8.6, s * 2.0, 12.5), (8.7, s * 3.6, 11.9), (7.7, s * 5.4, 10.9), (6.6, s * 6.6, 9.9)], [.12, .20, .17, .08]), .3).cut(Line([(8.2, s * 2.2, 13.9), (8.1, s * 3.9, 13.8), (7.0, s * 5.7, 12.6)], [.08, .13, .08]), .3).cut(Ball((6.2, s * 7.2, 5.4), (3.8, 2.2, 3.4)), 1.8).cut(Ball((0, s * 8.8, 16.5), (4.5, 1.8, 4.5)), 2.5)
        for k in range(3):  # and the skin round it hangs
            b.cut(Line([(9.9 - .9 * k, s * (3.2 + 1.2 * k), 10.6 - .1 * k), (8.4 - .9 * k, s * (5.4 + .6 * k), 9.4 - .7 * k)], (.13, .07)), .4)
        # The nose is folded like a leaf: a horseshoe round the nostrils, and a blade that stands up from it.
        b.add(Line([(15.6, s * .5, 6.7), (15.4, s * 2.4, 7.4), (14.4, s * 3.1, 9.4), (13.6, s * 2.2, 11.2)], [.42, .50, .48, .38]), .6).cut(Ball((15.9, s * 1.10, 8.6), (1.5, .62, .95), (1, 0, .3)), .3).add(Line([(13.0, s * 1.9, 11.0), (12.9, s * 2.2, 14.0), (12.7, s * 1.1, 17.6), (13.0, 0, 20.6)], [.45, .42, .38, .20]), .6).add(Line([(5.0, s * 8.0, 8.6), (6.2, s * 9.6, 14), (5.4, s * 11.6, 20.5)], [1.3, 1.0, .22]), 1.0)
        b.add(Line([(14.6, s * .9, 5.3), (12.4, s * 3.5, 4.9), (8.0, s * 5.6, 4.6), (4.6, s * 6.2, 4.2), (2.6, s * 6.2, 2.4)], [.40, .46, .46, .5, .4]), 1.0).cut(Line([(13.6, s * 3.9, 7.0), (10.4, s * 5.5, 5.8), (7.6, s * 6.4, 3.4)], [.16, .2, .1]), .5)  # upper lip
    b.add(Ball((12.9, 0, 14.0), (.55, 2.1, 4.8), (1, 0, .06), (-.06, 0, 1)), .5).add(Line([(14.2, 0, 9.4), (13.7, 0, 13), (13.3, 0, 19.4)], [.45, .5, .25]), .35).add(Ring((0, 0, 0), (0, 0, 1), .01, .01), .01)
    for k in range(4):
        b.cut(Line([(8.8 - 1.9 * k, y, 19.4 + 1.9 * k - .05 * y * y) for y in np.linspace(-4.6 - .4 * k, 4.6 + .4 * k, 7)], .15), .5)
    b.cut(Loft([(-3, 0, 1.6, 3.6, 1.7, 2.6), (3, 0, 2.8, 4.7, 1.7, 3.6), (9, 0, 3.4, 4.0, 1.5, 3.4), (13.0, 0, 3.8, 2.3, 1.1, 3.2), (17, 0, 3.6, 1.4, 1.0, 3.0)]), .5)  # the roof of the mouth
    b.cut(Bar((9.9, 0, 1.75), (8.6, 9, 2.45), None, .5), .5).ripple(lambda p: .07 * noise(p, 1.3, 5) + .05 * noise(p, .6, 6)); q = age(worn(b.piece("head", SKIN, 17000, "Head", 1), .006, .28, 1.3)); near = lambda v, l: np.min([np.linalg.norm(v - a - np.clip((v - a) @ (c - a) / ((c - a) @ (c - a)), 0, 1)[:, None] * (c - a), axis=1) for a, c in zip(np.array(l, float), np.array(l, float)[1:])], 0)
    for s in (1, -1):  # the seam of the lids, and the shadow that lies round them
        shade(q, lambda v: (1 - .66 * np.exp(-(near(v * 100, [(8.0, s * 1.8, 12.6), (8.2, s * 3.6, 11.9), (7.4, s * 5.4, 10.9), (6.6, s * 6.6, 9.8)]) / .34) ** 2)) * (1 - .38 * np.exp(-(np.linalg.norm(v * 100 - [8.0, s * 4.2, 12.4], axis=1) / 3.4) ** 2)))
    q.grain = 5; q.light = .4; o.add(set_down(q, J)); red = grown_over(q, lambda c, n: ((c - J)[:, 2] * 100 < 5.6) & ((c - J)[:, 2] * 100 > 1.5) & (n[:, 2] < -.2) & ((c - J)[:, 0] * 100 > -2.5) & (np.abs(c[:, 1]) * 100 < np.interp((c - J)[:, 0] * 100, [-3, 3, 9, 13, 15], [3.4, 4.3, 3.7, 2.1, .9])), "cavelistener_maw", .0010, "palate", 0); o.add(red)
    # The jaw, modelled shut. It hangs from the head at (3, 0, 3).
    o.jaw((3, 0, 3)); j = Block((-3, -10, -9), (19, 10, 7), .28); j.add(Loft([(1.2, 0, 2.2, 5.7, 2.6, 2.2), (4, 0, 1.0, 5.9, 2.4, 2.2), (8.5, 0, .6, 4.6, 2.5, 1.9), (12, 0, .7, 3.2, 2.5, 1.8), (13.6, 0, 1.0, 2.0, 2.1, 1.7)]), .5)
    for s in (1, -1):
        j.add(Line([(2.0, s * 5.6, 4.6), (2.4, s * 5.7, 1.4), (6, s * 5.0, -.6), (11, s * 2.8, -1.0), (13.6, 0, -.8)], [1.0, .95, .75, .75, .9]), .8).add(Line([(4.8, s * 5.6, 3.2), (8.4, s * 4.8, 3.2), (12.0, s * 3.0, 3.5), (13.9, 0, 3.8)], [.34, .40, .42, .42]), .8)
    j.cut(Loft([(-1, 0, 4.4, 4.2, 2.6, 2.6), (4, 0, 4.2, 4.5, 2.4, 3.0), (9, 0, 4.0, 3.5, 2.4, 2.6), (12.4, 0, 4.0, 2.0, 2.2, 2.0), (13.2, 0, 4.2, .8, 1.6, 1.4)]), .4).ripple(lambda p: .06 * noise(p, 1.1, 7) - .30 * np.exp(-((np.sin(p[:, 1] * 2.1) - 1) / .3) ** 2) * (p[:, 2] < 0)); q = age(worn(j.piece("jaw", SKIN, 6000, "Jaw", 1), .006, .28, 1.3)); q.grain = 5; q.light = .3; o.add(set_down(q, J)); o.add(grown_over(q, lambda c, n: (n[:, 2] > -.1) & ((c - J)[:, 0] < .119) & ((c - J)[:, 2] * 100 < 3.2) & (np.abs(c[:, 1]) * 100 < np.interp((c - J)[:, 0] * 100, [-1, 4, 9, 12.4], [4.3, 4.5, 3.4, 1.9])), "cavelistener_maw", .0010, "tongue", 0))
    for sg, follow, z, up, seed in ((1, "Head", 4.9, -1, 3), (1, "Jaw", 3.3, 1, 4)):  # few teeth, long and thin
        t = np.linspace(-1, 1, 17 if up < 0 else 14); x, y = 14.6 - 8.8 * np.abs(t) ** 1.8, 5.2 * np.sign(t) * np.abs(t) ** .8; long = np.where(np.arange(len(t)) % 4 == 1, 3.4, np.where(np.arange(len(t)) % 2, 1.4, 2.2)) * (1 - .35 * np.abs(t)) * (1 if up < 0 else .8); P = np.stack([x + (.25 if up < 0 else -.7), y * (1.02 if up < 0 else .90), np.full(len(t), z)], 1) / 100 + J; o.add(teeth(P, np.stack([0 * t + .08, 0 * t, 0 * t + up], 1), long / 100, .0027, "cavelistener_tooth", follow, np.stack([0 * t - 1, -y * .2, 0 * t], 1), seed, .14, "teeth", 5))
    P, n = scatter(q, 34, np.random.default_rng(4), lambda c, n: (n[:, 2] < -.1) & ((c - J)[:, 0] > .055)); o.add(pelt("beard", "cavelistener_tooth", P, n, (.2, 0, -1), (.02, .10), .0026, .0009, 6, "Jaw", .25, .8, 5, .25, 0, (.35, .75)))


# ---- what the cave did to him ----

def dripstone(o):
    """Flowstone from the neck over the shoulder blades to a point at the small of his back, with a hem of stalactites. He crouched for so many years that the stones on his back stand up straight when he crouches. And a row of spikes behind each arm."""
    rng = np.random.default_rng(12); H = o.H; cm = lambda n: H[n] * 100; b = Block((-44, -30, 78), (12, 30, 172), .62); b.body(Flesh(o.skin3.v, o.skin3.f), 1.0); back = lambda y, z: (lambda h: h[0] * 100 if h is not None else None)(self_hit(o.tree, (-40, y, z), (1, 0, 0)))
    wide = lambda z: np.interp(z, [100, 104, 112, 122, 132, 143, 150, 154, 160], [-3, 3.0, 6.0, 9.5, 13.5, 17.5, 18.5, 12, 6]); front = lambda p: -2.0 + 7.5 * smooth(p[:, 2], 144, 151) + 2.4 * noise(p * [0, 1, 1], 5, 6); g, n = b.at(); out = np.maximum.reduce([np.abs(g[:, 1]) - wide(g[:, 2]) - 2.4 * noise(g * [0, 1, 1], 4.5, 7) - 1.2 * noise(g * [0, 1, 1], 2.2, 8), g[:, 0] - front(g), g[:, 2] - 158 - 2 * noise(g, 5, 9)]); b.d = np.maximum(b.d, out.reshape(n).astype(np.float32)); b.soften(.5)
    for s in (1, -1):  # what ran down has gathered along the edge and hangs from it
        for z in np.r_[np.linspace(146, 104, 12) + rng.normal(0, .7, 12)]:
            y = s * max(.4, float(wide(z)) - rng.uniform(.3, 1.6)); xs = [x for x in (back(y, z - k) for k in (0, 4, 8, 12)) if x is not None]
            if not xs:
                continue
            x = min(xs) - .7; L = rng.uniform(6, 13) + 5 * (rng.random() < .3); r = rng.uniform(.75, 1.25); b.add(Line([(xs[0] - .4, y * .93, z + 5), (x - .2, y, z), (x - .5, y * 1.01, z - L * .5), (x - .5, y * 1.01, z - L)], [r * .7, r * 1.15, r * .70, .18]), 1.5)
    for y, z, L, r in ((0, 153, 12, 1.7), (5.5, 151, 17, 2.1), (-6.5, 150, 13, 1.8), (1.0, 144, 22, 2.5), (10, 146, 12, 1.7), (-11, 145, 17, 2.1), (-3.5, 136, 17, 2.0), (6, 135, 13, 1.8), (-.5, 127, 13, 1.6), (14.5, 150, 9, 1.4), (-15, 150, 7, 1.3), (2.5, 118, 8, 1.2)):
        x = back(y, z); x = (-9 if x is None else x) + .4; d = norm(np.array([-.80, y * .022, .62 - (150 - z) * .008])); p = np.array([x, y, z]); bend = np.array([0, 0, .10 * L]); L = min(L, (170 - z) / max(d[2] + .1, .1)); b.add(Line([p, p + d * L * .5, p + d * L + bend], [r * 1.5, r, r * .62]), 1.6)
        for k in range(int(L / 2.7)):
            u = (1.8 + 2.7 * k) / L; b.add(Ring(p + d * L * u + bend * max(0, u * 2 - 1), d, r * (1.18 - .52 * u), .36), .6)
    b.ripple(lambda p: .55 * np.abs(np.cos(math.pi * (p[:, 1] + 1.1 * noise(p, 6, 8)) / 2.7)) * (p[:, 0] < 0) * smooth(p[:, 0], -20, -15) - .30 + .55 * noise(p, 5, 10) + .12 * noise(p, 1.3, 9), 3.5); q = b.piece("flow", DRIP, 24000, even=1); q = worn(o.only(q, "torso"), .009, .30, 1.3); q.grain = 4; q.light = .35; q.keep = .8; q.calm = 10; shade(q, lambda v: (.70 + .30 * smooth(v[:, 2], .95, 1.5)) * (1 - .30 * smooth(noise(v * 100, 6, 31), .05, .5))); o.add(q)
    for s, sd in ((1, "L"), (-1, "R")):
        a, e, w = cm(f"upperarm01.{sd}"), cm(f"lowerarm01.{sd}"), cm(f"wrist.{sd}")
        for p, q_, n_, long, follow, seed in ((e, w, 10, (9, 21), "Fore" + sd, 3), (a, e, 8, (4, 11), "Arm" + sd, 4)):
            d = norm(q_ - p); u = norm(np.array([-1.0, 0, -.25]) - d * (np.array([-1.0, 0, -.25]) @ d)); side = np.cross(u, d); R = np.stack([d, side, u]); L = np.linalg.norm(q_ - p); c = Block((-6, -6, -4), (L + 3, 6, 27), .45); r = np.random.default_rng(seed + (s > 0) * 10); skin = lambda t: (lambda h: 3.0 if h is None else float((h * 100 - p) @ u))(self_hit(o.tree, p + d * t + u * 14, -u)); ts = np.linspace(.04 if n_ > 8 else .14, .84, n_) * L; hs = [min(skin(t), 6.5) for t in ts]
            c.add(Line([(t, .0, h - .7) for t, h in zip(ts, hs)], np.interp(np.linspace(0, 1, n_), [0, .3, 1], [1.7, 1.9, .9])), .8)
            for t, h in zip(ts, hs):
                k = math.sin(math.pi * min(1, (t / L + .22))) ** .8; l = (long[0] + (long[1] - long[0]) * r.random() ** .8) * (.45 + .55 * k); x, y = r.normal(0, .5), r.normal(0, .45); c.add(Line([(t, 0, h - 1.2), (t + x * .5, y * .4, h + l * .30), (t + x, y, h + l * .7), (t + x * 1.5, y * 1.2, h + l)], [1.45, 1.0, .58, .16]), 1.0)
                if r.random() < .6:
                    c.add(Line([(t + 1.5, .8, h - 1.2), (t + 1.6, 1.0, h + l * .4)], [.8, .15]), .7)
            c.ripple(lambda v: .13 * np.sin(v[:, 2] * 2.4 + 1.4 * noise(v, 4, 8)) + .10 * noise(v, 1.2, 9)); f = worn(c.piece("spikes", DRIP, 3600 if n_ > 8 else 2300, follow, 1), .007, .36, 1.2); f.grain = 4; f.light = .3; f.keep = .75; shade(f, lambda v: .78 + .22 * smooth(v[:, 2] * 100, 2, 12)); o.add(set_down(f, p / 100, R))
    thin_ = grown_over(o.skin3, lambda c, n: (n[:, 2] > .05) & (noise(c * 100, 6, 41) + .5 * n[:, 2] > .50) & (c[:, 2] > .20) & (np.abs(c[:, 1]) < .5), DRIP, .0012, "crust", .3); o.add(thin_)


def self_hit(tree, p, d):
    h = tree.ray_cast(Vector(np.asarray(p, float) / 100), Vector(norm(np.asarray(d, float)))); return np.array(h[0]) if h[0] is not None else None


# ---- what he still has from above ----

def strip(root, out, side, long, wide, mat, seed, name="rag", folds=1.0, rows=17):
    """A long rag from two points of a belt: folded, with a ragged lower end, both sides drawn. `root`: middle of its upper edge in metres."""
    r = np.random.default_rng(seed); cols = 13; u, w = np.meshgrid(np.linspace(-1, 1, cols), np.linspace(0, 1, rows)); jag = np.interp(u, np.linspace(-1, 1, 7), r.uniform(.55, 1.0, 7)); z = w * long * (jag * w + 1 - w); a, b, c = r.uniform(0, TAU, 3); bite = lambda k: np.interp(w, np.linspace(0, 1, 9), np.r_[0, 0, r.uniform(-.06, .30, 7)] * np.linspace(0, 1.3, 9)); half = wide * .5 * (1 - np.where(u > 0, bite(0), bite(1))); wave = folds * wide * (.13 * np.sin(u * 4.4 + a) + .08 * np.sin(u * 9 + b)) * (.35 + .65 * w) + .014 * np.sin(w * 4 + c) * w
    g = (np.asarray(root) + np.asarray(side) * (u * half)[..., None] + np.asarray(out) * (wave + .010 * w)[..., None] - UP * z[..., None]).reshape(-1, 3); q = [[i * cols + j, i * cols + j + 1, i * cols + cols + 1 + j, i * cols + cols + j] for i in range(rows - 1) for j in range(cols - 1)]; n = normals(g, q); m = len(g)
    if (n @ np.asarray(out)).sum() < 0:
        q = [x[::-1] for x in q]; n = -n
    e = [(i, i + 1) for i in range((rows - 1) * cols, rows * cols - 1)] + [(i * cols, i * cols + cols) for i in range(rows - 1)] + [(i * cols + cols - 1, i * cols + 2 * cols - 1) for i in range(rows - 1)]; uv = np.stack([u * half * 100, z * 100], -1).reshape(-1, 2); p = Piece(name, np.concatenate([g + n * .0018, g - n * .0018]), q + [[i + m for i in x[::-1]] for x in q] + [[a_, b_, b_ + m, a_ + m] for a_, b_ in e], mat, "Pelvis"); p = pinned(p, np.tile(uv, (2, 1))); p.tone = np.tile(np.clip((.50 + .50 * (1 - w)) * (.78 + .22 * np.sin(u * 4.4 + a)) * r.uniform(.7, 1.05), 0, 1).ravel(), 2); p.light = .4; return p


def belongings(o):
    W, F, B = o.waist, o.F, person.B; v = o.skin3.v; near = o.part_of(v); core = v[np.isin(near, ["torso", "legL", "legR"]) & (v[:, 2] < W + .16) & (v[:, 2] > W - .24)]; hip = Round(o.t, [core], [0, 0, 0], UP, np.linspace(W - .20, W + .10, 9), pad=.0, ease=3); z = W - .055; rng = np.random.default_rng(3)
    for s, name in ((1, "front"), (-1, "back")):  # the two that swing
        bone, top, end = o.hang("Pelvis", (15 * s, 0, 4), 34, 4, (s, 0, 0), 10); q = strip(top + [-.004 * s, 0, .012], [s, 0, 0], [0, 1, 0], .47, .155, "cavelistener_leather" if s > 0 else "cavelistener_rag", 40 + s, name, .55, 25); q.follow = bone; o.add(q)
        r = strip(top + [-.012 * s, .012, .010], [s, 0, 0], [0, 1, 0], .39, .20, "cavelistener_rag" if s > 0 else "cavelistener_leather", 50 + s, name, .6, 21); r.follow = bone; o.add(r)
    for i in range(15):
        a = (i + .5) / 15 * TAU + rng.normal(0, .05); c, s_ = math.cos(a), math.sin(a)
        if abs(c) > .93:
            continue
        p = hip.point(np.array(a), np.array(z), .010); out = norm(p * [1, 1, 0]); q = strip(p, out, np.cross(UP, out), rng.uniform(.26, .46), rng.uniform(.085, .13), ["cavelistener_rag", "cavelistener_leather", "cavelistener_rag"][i % 3], 60 + i, folds=.8); k = smooth(z - .05 - q.v[:, 2], 0, .20) * .92; q.bones = np.zeros((len(q.v), len(person.ALL))); q.bones[:, B["Pelvis"]] = 1 - k; q.bones[:, B["LegL" if s_ > 0 else "LegR"]] = k; o.add(q)
    # The signal rope: one pull for up, two for down. It is wound round him and nobody holds the other end.
    g = np.linspace(0, 4 * TAU, 4 * 30 + 1); o.add(rod("rope", hip.point(g, z + .035 - .066 * g / g[-1] + .004 * np.sin(g * 3), .018 + .004 * np.sin(g * 2.3)), .0105, 7, "cavelistener_rope", "Pelvis", True, .85, .14)); k = hip.point(np.array(.95), np.array(z + .01), .032); g = np.linspace(0, 1, 24) * TAU * 1.5
    o.add(rod("knot", k + np.stack([.012 * np.sin(g * 2), .024 * np.cos(g), .022 * np.sin(g)], 1), .0100, 7, "cavelistener_rope", "Pelvis", True, .85, .14)); tail = np.stack([k + [.004, .010, -.01], k + [.020, .016, -.09], k + [.018, .010, -.18], k + [.026, .020, -.26]]); r = rod("ropeend", smooth_line(tail, 6), .0098, 7, "cavelistener_rope", "Pelvis", True, .85, .14); w = smooth(k[2] - .03 - r.v[:, 2], 0, .16) * .9; r.bones = np.zeros((len(r.v), len(person.ALL))); r.bones[:, B["Pelvis"]] = 1 - w; r.bones[:, B["LegL"]] = w; o.add(r)
    # A pit lamp at his hip that he has not lit for years.
    c = hip.point(np.array(-1.35), np.array(z - .01), .055); o.add(lathe(c + [0, 0, -.125], UP, [(0, 0), (.030, .001), (.038, .008), (.040, .030), (.036, .038), (.022, .043), (.020, .046)], "cavelistener_bronze", "Pelvis", 16, "lamp"), lathe(c + [0, 0, -.040], UP, [(.030, 0), (.031, .006), (.022, .016), (.010, .024), (.007, .028)], "cavelistener_bronze", "Pelvis", 16, "lampcap"), lathe(c + [0, 0, -.081], UP, [(.0085, 0), (.010, .010), (.0085, .028), (.006, .034), (0, .035)], DRIP, "Pelvis", 10, "wick"))
    for a in np.arange(5) / 5 * TAU:
        o.add(rod("lampbar", [c + [.027 * math.cos(a), .027 * math.sin(a), -.082], c + [.028 * math.cos(a), .028 * math.sin(a), -.038]], .0024, 5, "cavelistener_bronze", "Pelvis"))
    g = np.linspace(0, TAU, 17); o.add(rod("lampring", c + np.stack([0 * g, .016 * np.cos(g), .004 + .016 * np.sin(g)], 1), .0026, 5, "cavelistener_bronze", "Pelvis", False))
    # Round his neck the stones that answered, and a bell with its tongue tied, so that it does not disturb him.
    chest = v[np.isin(near, ["torso"]) & (v[:, 2] > W + .10)]; J = o.H["neck01"]; ch = Round(o.t, [chest], [0, 0, 0], UP, np.linspace(1.18, J[2] + .02, 12), pad=.0, ease=3, near=.03); a = np.linspace(-math.pi, math.pi, 73); low = J[2] - .015 - .175 * np.maximum(0, np.cos(a)) ** 1.5 + .010 * (1 - np.cos(a)) * 0; ring = ch.point(a, low, .016); cape = np.abs(a) > 1.7; ring[cape] += norm(ring[cape] * [1, 1, 0]) * .012; o.add(rod("string", ring, .0034, 5, "cavelistener_thread", "Chest", False, .8)); r = np.random.default_rng(6)
    for k in range(-5, 6):
        if not k:
            continue
        i = 36 + k * 4; o.add(sliver(ring[i] + [.006, 0, -.002], r.uniform(.045, .085), r.uniform(.009, .014), 70 + k, "Chest"))
    c = ring[36] + [.014, 0, -.004]; o.add(lathe(c + [0, 0, -.058], UP, [(.018, .003), (.030, 0), (.031, .004), (.024, .016), (.020, .034), (.015, .046), (.006, .051), (.005, .058)], "cavelistener_bronze", "Chest", 18, "bell")); g = np.linspace(0, 4 * TAU, 65); o.add(rod("bound", c + [0, 0, -.052] + np.stack([(.031 - .010 * g / g[-1]) * np.cos(g), (.031 - .010 * g / g[-1]) * np.sin(g), -.006 + .012 * np.sin(g * .75)], 1), .0050, 6, "cavelistener_rag", "Chest", True, .8)); o.add(Piece("bound", *o.t.ball(c + [0, 0, -.062], (.019, .019, .015), 12, 8), "cavelistener_rag", "Chest"))
    for s, sd in ((1, "L"), (-1, "R")):  # rags round knees and wrists
        for a_, b_, lo, hi, n, f in ((o.H[f"lowerarm01.{sd}"], o.H[f"wrist.{sd}"], .80, .98, 5, "Wrist" + sd), (o.H[f"lowerleg01.{sd}"], o.H[f"foot.{sd}"], .62, .90, 6, "Shin" + sd)):
            L = np.linalg.norm(b_ - a_); own = v[np.linalg.norm(v - (a_ + (b_ - a_) * .82), axis=1) < .16]; rd = Round(o.t, [own], a_, norm(b_ - a_), np.linspace(lo - .04, hi + .02, 6) * L, (1, 0, 0), .0, .11, .02, 3); g = np.linspace(0, n * TAU, n * 18); h = np.linspace(lo, hi, len(g)) * L; p = rd.point(g, h + .006 * np.sin(g * 1.3), .0055 + .0022 * np.sin(g * 1.7)); mid = a_ + (b_ - a_) * .8; o.add(beam("wrap", p, L * (hi - lo) / n * 1.55, .0050, p - (a_ + np.outer((p - a_) @ norm(b_ - a_), norm(b_ - a_))), "cavelistener_rag", f, .3, .8, per=1))


STEPS = [ears, gaunt, face, dripstone, belongings]


def make(_):
    o = Colossus(1.78, .5, .5, 14, (37, 37, 20), gender=1, age=.6, muscle=.42, weight=.12, height=.5, ideal=.2, details={"hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-length-incr": 1.0, "torso/torso-scale-depth-incr": .3, "stomach/stomach-tone-incr": .3})
    # The ears, modelled standing up and out to the sides, fold back against the skull. The mouth is modelled shut.
    o.lids((-1, 6, 9), "Head", turn=70, rattle=1)
    for step in STEPS:
        step(o)
    return o.done()
