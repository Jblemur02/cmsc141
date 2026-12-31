"""The Pillar Bearer: a quarryman who caught the falling face on his shoulders and never put it down. One sees a broken causeway with legs, and deep under it a small bowed head in the glow of its cracks."""
import math
import numpy as np
from mathutils import Vector
from scipy.spatial import Voronoi, cKDTree
import dress, person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, surface, tear as rip

LOOK, SHARES = "PillarBearer", GIANT
FABRIC.update({
    "pillarbearer_basalt": ("Rock", (.58, .56, .58), .92, 0, .5), "pillarbearer_crust": ("Rock", (.76, .71, .69), 1.0, 0, .5), "pillarbearer_ash": ("Rock", (1.78, 1.46, 1.22), 1.15, 0, .5),
    "pillarbearer_heat": ("Glow", (1.0, .17, .018), 2.6, 0, 0), "pillarbearer_eye": ("Glow", (1.0, .42, .08), 5.0, 0, 0), "pillarbearer_rope": ("Rope", (.80, .62, .42), 1.1, 0, 1), "pillarbearer_strap": ("Plain", (.21, .115, .062), 1.0, 0, .5),
    "pillarbearer_sack": ("Blanket", (.52, .44, .36), 1.1, 0, 1), "pillarbearer_bronze": ("Bronze", (.86, .74, .60), 1.0, 1, 0), "pillarbearer_moss": ("Bark", (.86, 1.20, .42), 1.25, 0, .7), "pillarbearer_grass": ("Bark", (1.5, 1.35, .62), 1.2, 0, .7), "pillarbearer_prop": ("Timber", (1.05, .86, .66), 1.1, 0, .6), "pillarbearer_bib": ("Cloth", (.46, .045, .035), 1.0, 0, 1),
})
BASALT = "pillarbearer_basalt"


# ---- stone that cooled in columns ----

def column(corners, low, high, rng, drum=(9, 21), tilt=.10, bevel=.55, dish=.5, hot=False, shrink=.965, jag=0.0, waist=True):
    """One column over a polygon, in centimetres: drums that sit a little askew on each other, and a hollow top. Returns points, faces, tones, and the glowing seams of a hot one."""
    c = corners.mean(0); d = corners - c; a, b = d + (np.roll(d, 1, 0) - d) * .055, d + (np.roll(d, -1, 0) - d) * .055; ring = np.stack([a, b], 1).reshape(-1, 2) * shrink; m = len(ring); cuts = [low]
    while high - cuts[-1] > drum[1] * 1.15:
        cuts.append(cuts[-1] + rng.uniform(*drum))
    cuts.append(high); V, T, glow = [], [], []; age = rng.uniform(.70, 1.0); r = np.linalg.norm(ring, axis=1).mean(); G, H = rng.normal(0, tilt, 2), rng.normal(0, tilt * 1.6, 2); torn = rng.uniform(-jag, jag * .3, m)
    for i, (z0, z1) in enumerate(zip(cuts, cuts[1:])):
        s, move = rng.uniform(.965, 1.0), rng.normal(0, .020 * r, 2); q = ring * s @ np.array([[math.cos(w := rng.normal(0, .018)), -math.sin(w)], [math.sin(w), math.cos(w)]]); e = min(bevel, (z1 - z0) * .2); shade = age * rng.uniform(.88, 1.0)
        for z, k, t in ((z0, .91, .42), (z0 + e, 1.0, .92), *(((z0 + (z1 - z0) * rng.uniform(.4, .6), 1.0, .86),) if waist else ()), (z1 - e, .992, 1.0), (z1, .91, .60)):
            p = c + move + q * k * (1 if k < 1 else rng.uniform(.985, 1.012, (m // 2, 1)).repeat(2, 0)); last = z1 == high and z >= z1 - e; up = (p - c) @ (G if last else H if z0 == low and z <= z0 + e else np.zeros(2)); V.append(np.column_stack([p, z + up + torn * last])); T.append(np.full(m, t * shade))
        if hot and i:
            p = c + move + q * .955; glow.append(np.concatenate([np.column_stack([p, np.full(m, z0 + h)]) for h in (-bevel * .55, bevel * .55)]))
    n = len(V); top = V[-1]; mid = top.mean(0); V += [mid + (top - mid) * [.5, .5, .5] - [0, 0, dish], [mid - [0, 0, dish * 1.3]], [V[0].mean(0) + [0, 0, bevel]]]; T += [np.full(m, .86 * age), [.80 * age], [.3]]
    f = [[i * m + j, i * m + (j + 1) % m, i * m + m + (j + 1) % m, i * m + m + j] for i in range(n) for j in range(m)] + [[n * m + j, n * m + (j + 1) % m, (n + 1) * m] for j in range(m)] + [[(j + 1) % m, j, (n + 1) * m + 1] for j in range(m)]
    return np.concatenate(V), f, np.concatenate(T), glow, top


def plain(corners, low, high, top):
    """The same column from afar: one piece, sharp edges."""
    q = corners.mean(0) + (corners - corners.mean(0)) * .925; m = len(q); f = [[j, (j + 1) % m, m + (j + 1) % m, m + j] for j in range(m)]; z = top[:, 2].reshape(-1, 2).mean(1); return np.concatenate([np.column_stack([q, np.full(m, low)]), np.column_stack([q, z]), [top.mean(0)]]), f + [[m + j, m + (j + 1) % m, 2 * m] for j in range(m)], np.r_[np.full(m, .55), np.full(m, .92), .80]


def built(name, parts, R, at, mat, follow, keep=1.0):
    """Joins what `column` gives and stands it up on the axes `R` (rows) at `at`, in metres."""
    V, F, T, b = [], [], [], 0
    for v, f, t in parts:
        V.append(v); T.append(t); F += [[i + b for i in q] for q in f]; b += len(v)
    p = Piece(name, np.asarray(at, float) + np.concatenate(V) @ R / 100, F, mat, follow, None, keep); p.tone = np.concatenate(T); p.grain = 3.0; p.light = .15; return p


def seams(rings, R, at, follow):
    """The heat between two drums."""
    parts = [(g, [[j, (j + 1) % (len(g) // 2), len(g) // 2 + (j + 1) % (len(g) // 2), len(g) // 2 + j] for j in range(len(g) // 2)], np.ones(len(g))) for g in rings]; p = built("heat", parts, R, at, "pillarbearer_heat", follow); p.light = 1.0; p.paint = 2; return p


def causeway(size, inside, base, top, rng, wander=.27, reach=70, hot=lambda c: False, **kw):
    """Columns packed as the cooling left them: five, six or seven sides, none alike. The functions get the middle of a column."""
    k = int(reach / size) + 2; g = np.array([(i * size + (j % 2) * size * .5, j * size * .866) for i in range(-k, k + 1) for j in range(-k, k + 1)]) + rng.uniform(-wander, wander, ((2 * k + 1) ** 2, 2)) * size; net = Voronoi(g); parts, rings, tops, far = [], [], [], []
    for i, c in enumerate(g):
        q = net.regions[net.point_region[i]]
        if -1 in q or not inside(*c):
            continue
        q = net.vertices[q]; q = q[np.argsort(np.arctan2(*(q - q.mean(0)).T[::-1]))]; lo, hi = base(*c), top(*c)
        if hi - lo < 5:
            continue
        q = np.concatenate([[x] for x, y in zip(q, np.roll(q, -1, 0)) if np.linalg.norm(x - y) > .13 * size]) if len(q) > 4 else q; v, f, t, glow, crown = column(q, lo, hi, rng, hot=hot(c), **kw); parts.append((v, f, t)); rings += glow; tops.append(crown); far.append(plain(q, lo, hi, crown))
    return parts, rings, tops, far


def cushions(tops, rng, R, at, share=.4, high=1.3):
    """Moss that sits on the hollow tops."""
    V, F, T, b = [], [], [], 0
    for q in tops:
        if rng.random() > share:
            continue
        m = len(q); c = q.mean(0); off = rng.normal(0, .10, 2) * np.linalg.norm(q - c, axis=1).mean(); w = rng.uniform(.62, 1.0)
        for k, h in ((1.02, -.9), (.86, .45), (.52, 1.0)):
            V.append(c + np.append(off * (1 - k), 0) + (q - c) * (k * w * rng.uniform(.86, 1.08, (m, 1))) + [0, 0, 1] * (high * h * rng.uniform(.8, 1.2, (m, 1)))); T.append(np.full(m, .55 + .4 * max(h, 0)))
        V.append([c + [0, 0, high * 1.05]]); T.append([1.0]); F += [[b + i * m + j, b + i * m + (j + 1) % m, b + i * m + m + (j + 1) % m, b + i * m + m + j] for i in range(2) for j in range(m)] + [[b + 2 * m + j, b + 2 * m + (j + 1) % m, b + 3 * m] for j in range(m)]; b += 3 * m + 1
    p = Piece("moss", np.asarray(at, float) + np.concatenate(V) @ R / 100, F, "pillarbearer_moss", "Chest"); p.tone = np.concatenate(T); p.grain = 6.0; p.light = .5; p.paint = 1; return p


# ---- the man under it ----

def bowed(o, v):
    """The head pushed forward and down by what lies on the neck. The joint stays where the rules have it."""
    n, h = o.H["neck01"], o.H["head"]; v = np.asarray(v, float); k = (smooth(v[..., 2], n[2] - .015, n[2] + .085) * (1 - smooth(np.abs(v[..., 1]), .13, .17)))[..., None]; c = h + [.02, 0, .04]; a = turn([0, 1, 0], 13); return v * (1 - k) + ((v - c) @ a + c + [.105, 0, -.060]) * k


def clad(o, piece, v, calm=24, parts=None):
    """Weights from the skin as it lies after `bowed`, or from some parts of the body only."""
    ids = np.unique([i for q in o.t.body_f for i in q]) if parts is None else o.t.ids[np.isin(o.t.part, parts)]; W = person.body_weights(o.t, o.F)[ids]; d, i = cKDTree(v[ids]).query(piece.v, k=10); k = 1 / (d + .004) ** 2; w = np.einsum("ij,ijk->ik", k / k.sum(1, keepdims=True), W[i]); w = np.pad(w, ((0, 0), (0, len(person.ALL) - w.shape[1]))); piece.bones = dress.iron(w, piece.f, np.ones(len(w)), calm) if calm else w; return piece


def tiles(p, size, seed, relief=1.5, depth=1.9, wide=.10):
    """Skin that broke like cooling stone: flat heads of columns, some higher and some lower, with deep joints."""
    d, i = cells(p, size, seed); h = np.random.default_rng(seed).random(int(i.max()) + 1)[i[:, 0]]; return relief * (h - .45) - depth * np.exp(-((d[:, 1] - d[:, 0]) / wide) ** 2)


def body(o):
    H, F = o.H, o.F; cm = lambda n: H[n] * 100; o.bent = v = bowed(o, o.h.v); S, W, N, K = cm("upperarm01.L"), o.waist * 100, cm("neck01"), cm("lowerleg01.L"); tree = cKDTree(o.h.v); b = Block((-46, -80, 4), (46, 80, N[2] + 6), .72); b.body(Flesh(v, o.t.body_f), .3)
    b.add(Ball((-4, 0, S[2] + 2), (12, 25, 10.5)), 7).add(Ball((-7, 0, S[2] - 10), (11, 27, 18)), 7).add(Ball((9.5, 0, W + 3), (14.5, 20, 15)), 7)
    for s, sd in ((1, "L"), (-1, "R")):
        a, e, w, h, k, f = (cm(f"{n}.{sd}") for n in ("upperarm01", "lowerarm01", "wrist", "upperleg01", "lowerleg01", "foot"))
        b.add(Ball(a + [-1, s * 1.5, 1.5], (11.5, 10.5, 11.5)), 4).add(Line([a, a * .5 + e * .5 + [1.5, 0, 0], e], (9.6, 9.6, 7.4)), 3).add(Line([e, e * .66 + w * .34, w], (8.0, 9.4, 5.7)), 3).add(Line([h + [0, s * 1.5, -4], h * .5 + k * .5 + [1, 0, 0], k], (13, 12.4, 9.2)), 4).add(Line([k, k * .62 + f * .38 + [-1.5, 0, 0], f + [0, 0, 3]], (9.4, 10.6, 8.2)), 3).add(Ball((11, s * 11, S[2] - 9), (7.5, 11.5, 8.5)), 4)
        d = norm(e - a); i = norm(np.array([0, -s, 0]) - d * (np.array([0, -s, 0]) @ d)); q = np.cross(d, i)
        for u in np.linspace(.26, 1.02, 10):  # room between arm and side, or the armpit would stretch into a web
            b.cut(Bar(a + (e - a) * u + i * (11.0 + (1 - u) * 1.6), (13, 1.0, 2.4), np.stack([q, i, d]), .4), .5)
    def crust(p):
        i = tree.query(p / 100)[1]; arm, leg = o.arm[i], o.leg[i]; m = np.where(arm > -1, np.maximum(2.4 * smooth(arm, .74, 1.08) - .8, np.where(arm < .8, np.abs(p[:, 1]) * .10 - 3.6, -1) - .02 * p[:, 0]), np.where(leg > -1, 2.6 * smooth(leg, .60, 1.0) - 1.0, (1.5 - p[:, 0]) * .13)); return smooth(m + .55 * noise(p, 13, 31) + .25 * noise(p, 5, 32), -.12, .30)
    b.soften(.3).ripple(lambda p: -1.7 * smooth(p[:, 2], K[2] + 4, K[2] + 12) * (1 - smooth(p[:, 2], W - 12, W - 3)), 5); inner = Block((-46, -80, 4), (46, 80, N[2] + 6), .72); inner.d = b.d + 1.35
    def carve(p):
        r = crust(p); d, _ = cells(p, 12, 41); dry = -.55 * np.exp(-((d[:, 1] - d[:, 0]) / .028) ** 2) * smooth(noise(p, 9, 42), -.15, .25); return r * (tiles(p, 6.6, 43) + .35) + (1 - r) * (.16 * noise(p, 2.2, 44) + .28 * noise(p, 5.5, 45) + dry) + .06 * noise(p, 1.1, 46)
    b.ripple(carve, 4.2).soften(.42); q = limbless(b.piece("stone", "pillarbearer_crust", 60000, even=1), o, 1.93, 1.80); q.keep = .86; q.light = .35; q.grain = 3.2; worn(q, dark=.32, gain=1.1); clad(o, q, v, 14); o.add(*split(q, lambda c, n: crust(c * 100) < .5, "pillarbearer_ash", "ash")); o.stone = q
    g = limbless(inner.piece("glow", "pillarbearer_heat", 5000, even=1), o, 1.86, 1.70); near = lambda c: tree.query(c)[1]; hot = lambda c, n: (noise(c * 100, 14, 47) > .10) & (crust(c * 100) > .7) & (o.arm[near(c)] < 1.55) & (np.abs(o.arm[near(c)] - 1) > .22) & (o.leg[near(c)] < -1); g.calm = 14; clad(o, g, v, 14); g.light = .6; o.add(*[setattr(q, "paint", .5) or q for q in split(g, lambda c, n: ~hot(c, n), "pillarbearer_basalt", "deep")]); o.tree = surface([q])
    for h in hands(o, "pillarbearer_crust", .0080, 1.88, .6):
        o.add(h)
    for s, sd in ((1, "L"), (-1, "R")):
        f_ = H[f"foot.{sd}"]; x = norm((o.h.tail[f"foot.{sd}"] - f_) * [1, 1, 0]); R = np.stack([x, [-x[1], x[0], 0], UP]); b = Block((-16, -15, -1), (30, 15, 24), .55); b.add(Loft([(-9, 0, 5.4, 7.0, 6.2, 5.4, 2.6, 2.6), (0, 0, 7.6, 8.4, 8.6, 7.6, 2.5, 2.8), (10, 0, 5.6, 9.8, 5.8, 5.6, 2.4, 3), (16, 0, 4.2, 9.8, 4.2, 4.2, 2.4, 3)]), 1).add(Line([(-1, 0, 7), (-1, 0, 14)], [8.4, 8.0]), 2)
        for i, y in enumerate((-7.0, -3.4, .1, 3.7, 7.4)):
            big = i == (0 if s > 0 else 4); b.add(Ball((18.4 - .05 * (y + 6 * s * .4) ** 2, y, 3.0), (5.0, 1.8 + .8 * big, 3.0)), .8)
        b.cut(Bar((8, 0, -3), (44, 44, 3.0)), .2); b.ripple(lambda p: smooth(16 - p[:, 0] + 2 * noise(p, 4, 9), -2, 2) * tiles(p, 5.6, 51, 1.3, 1.3) + .08 * noise(p, 1.4, 2), 3.2).soften(.3); q = worn(b.piece("foot", "pillarbearer_crust", 4600, "Foot" + sd, 1), dark=.35); q.grain = 3.2; o.add(set_down(q, [f_[0], f_[1], 0], R))


def crater(R, at, r, seed):
    """The hot heart of a fresh break: a crust that skins over and cracks. `R[2]` looks out."""
    b = Block((-r - 2, -r - 2, -5), (r + 2, r + 2, 4), .42); b.add(Ball((0, 0, -2.2), (r, r * .94, 3.0)), .5).ripple(lambda p: .7 * noise(p, 5, seed) - .3); hot = Block((-r - 2, -r - 2, -5), (r + 2, r + 2, 4), .42); hot.d = b.d + .85; b.ripple(lambda p: tiles(p, 4.4, seed, 1.1, 1.9, .13), 2.5).soften(.24); q = worn(b.piece("crater", BASALT, 700, "Chest", 1), .008, .35); h = hot.piece("heat", "pillarbearer_heat", 220, "Chest", 1); h.light = 1.0; return [set_down(q, at, R), set_down(h, at, R)]


def hill(o):
    """What he carries: the lying pillar across both shoulders, and the causeway that came down on it. Over his head the timber of the adit still holds, and he holds the timber."""
    rng = np.random.default_rng(7); z = np.array([-.10, .035, 1.0]); R = np.stack([norm(np.cross([0, 1, 0], z)), norm(np.cross(z, np.cross([0, 1, 0], z))), norm(z)]); at = np.array([-.15, 0, 1.50])
    steps = lambda y: np.interp(y, [-58, -47, -45, -35, -33, -22, -20, -8, -6, 5, 7, 20, 22, 33, 35, 46, 56], [20, 23, 32, 34, 43, 45, 53, 55, 66, 70, 79, 82, 66, 62, 48, 44, 27])
    inside = lambda x, y: -44 < x + .004 * y * y and x < 21 - .017 * y * y and abs(y) < 55
    def base(x, y):
        over = x > -15 + .008 * y * y
        return (46 + rng.uniform(-1.2, 1.5) if abs(y) < 25 and x > -4 else 24 + rng.uniform(-2, 3) if abs(y) > 15 else 44) if over else -27 + .010 * y * y + .55 * max(0, -x - 17) + rng.uniform(-9, 7)
    top = lambda x, y: steps(y) - max(0, x - 8) * .55 - max(0, -x - 22) * .75 + rng.uniform(-3.5, 3.5) + 5 * (rng.random() < .15)
    parts, rings, tops, far = causeway(11.8, inside, base, top, rng, hot=lambda c: abs(c[1] - 2) < 24 and rng.random() < .5); near = built("causeway", parts, R, at, BASALT, "Chest"); near.paint = .5; away = built("farcauseway", far, R, at, BASALT, "Chest"); away.after, away.paint = 1, 2; o.add(near, away, seams(rings, R, at, "Chest"), cushions(tops, rng, R, at))
    # The lying pillar. Its ends are fresh breaks, still hot.
    a = np.arange(6) / 6 * TAU + .28; hexa = np.stack([np.cos(a), np.sin(a)], 1) * 11.0 * np.array([1.0, .94]); o.yoke = y0 = np.array([-.105, 0, 1.610]); Y = np.stack([[1, 0, 0], [0, 0, -1], [0, 1, 0]]).astype(float) @ turn([1, 0, 0], 1.6)
    for far, A, sd in ((61, Y, 3), (66, Y * [[1], [-1], [-1]], 4)):
        own = np.random.default_rng(sd); v, f, t, glow, end = column(hexa * [1, 1 if A is Y else -1], 0, far, own, (15, 27), .10, .6, 1.6, True, 1.0, 3.4); o.add(outside(built("yoke", [(v, f, t)], A, y0, BASALT, "Chest")), seams(glow, A, y0, "Chest")); o.add(crater(A, y0 + (end.mean(0) - [0, 0, .5]) @ A / 100, 7.4, sd))
    far = lambda g: np.min([np.linalg.norm(m) / np.maximum(np.cos(g - math.atan2(m[1], m[0])), .2) for m in (hexa + np.roll(hexa, -1, 0)) / 2], 0)
    def ring(y, lift, n, soft=0.0):
        g = np.linspace(0, TAU, n); r = far(g); r = r * (1 - soft) + soft * 10.6 + lift; return y0 + np.stack([np.cos(g) * r, np.sin(g) * r, np.full(n, y * 100)], 1) @ Y / 100
    for s in (-1, 1):
        out = ring(0, 9, 37) - ring(0, 0, 37); o.add(beam("band", ring(s * .475, .5, 37), .038, .011, out, "pillarbearer_bronze", "Chest", .25, per=1), studs(ring(s * .475, 1.0, 37)[1:-1:4], norm(out)[1:-1:4], .0075, "pillarbearer_bronze", "Chest")); g_ = np.linspace(0, TAU, 25)
        for k in range(6):  # lashings
            o.add(rod("lashing", ring(s * (.205 + .024 * k), 1.3 + .4 * (k % 2), 25, .45) + np.stack([0 * g_, .010 * np.sin(g_ + k), 0 * g_], 1), .0125, 6, "pillarbearer_rope", "Chest", False, .8, .14))
    # The mouth of the adit: two posts on the lying pillar, a cap piece, and heat behind it.
    P = lambda x, y, z_: np.asarray(at) + np.array([x, y, z_]) @ R / 100; wood = lambda p, q, w, h, out, sd: o.add(worn(beam("prop", np.linspace(p, q, 6) + np.random.default_rng(sd).normal(0, .0016, (6, 3)), w, h, out, "pillarbearer_prop", "Chest", .14, per=1, rough=.0016, seed=sd), .02, .5))
    wood(P(7, 18.5, 17), P(9, 16.5, 41), .068, .062, R[0], 1); wood(P(7, -18.5, 17), P(9, -16.0, 41.5), .064, .066, R[0], 2); wood(P(9.5, 28, 43.0), P(9.5, -29, 44.2), .062, .078, R[2], 3); wood(P(7.5, 14.2, 21), P(8.5, 5, 39), .034, .030, R[0], 4)
    for y in (17.5, -17):
        o.add(beam("cleat", [P(13.3, y - 4.2, 38.5), P(13.3, y + 4.2, 38.9)], .040, .007, R[0], "pillarbearer_bronze", "Chest", .3, per=1), studs(np.array([P(13.7, y + d, 38.7) for d in (-3, 3)]), np.tile(R[0], (2, 1)), .0065, "pillarbearer_bronze", "Chest"))
    b = Block((-22, -26, 12), (8, 26, 52), .9); b.add(Bar((-9, 0, 31), (6, 21, 17), None, 2), 1).ripple(lambda p: 1.2 * noise(p, 7, 3) + tiles(p, 8, 71, 2.6, 0)); hot = Block((-22, -26, 12), (8, 26, 52), .9); hot.d = b.d + 1.0; b.ripple(lambda p: tiles(p, 8, 71, 0, 2.7, .085), 4).soften(.5); q = b.piece("deep", "pillarbearer_basalt", 3200, "Chest", 1); h = hot.piece("heat", "pillarbearer_heat", 900, "Chest", 1); h.light = 1.0
    for p in (worn(q, dark=.3), h):
        o.add(set_down(p, at, R))
    # Somebody's wayside guardian still stands on the road that went over it, with the bib that was tied on it for a child.
    c = min(tops, key=lambda q: np.hypot(q[:, 0].mean() - 2, q[:, 1].mean() + 39)); foot = np.asarray(at) + (c.mean(0) - [0, 0, .7]) @ R / 100; b = Block((-7, -7, -2), (7, 7, 24), .35); b.add(Bar((0, 0, 0), (4.6, 4.8, 1.6), None, .6), .3).add(Loft([(0, 0, 1.0, 3.5, 3.0, 3.2), (0, 0, 7, 3.3, 2.7, 2.7), (0, 0, 11, 2.9, 2.2, 2.2), (0, 0, 13.4, 1.6, 1.5, 1.5)], (1, 0, 0)), .6).add(Ball((.3, 0, 16.0), (2.5, 2.4, 2.8)), .7).add(Line([(1.4, -2.0, 9.6), (2.9, 0, 8.8), (1.4, 2.0, 9.6)], .9), .7).add(Ball((2.7, 0, 15.6), (.4, .4, .6)), .4)
    for s in (-1, 1):
        b.add(Ball((0, s * 2.4, 15.6), (.6, .35, 1.1)), .3).cut(Line([(2.75, s * .5, 16.4), (2.45, s * 1.4, 16.2)], .16), .15)
    b.cut(Ball((1.5, 3.6, 18.6), (2.4, 2.2, 1.6)), .3).ripple(lambda p: .12 * noise(p, 1.4, 5)); q = worn(b.piece("wayside", "pillarbearer_crust", 2200, "Chest", 1), .008, .35); q.grain = 6.0; T = np.stack([[1.0, 0, .05], [0, 1.0, .06], [-.05, -.06, 1.0]]); o.add(set_down(q, foot, T)); u = np.linspace(-1.9, 1.9, 13); w = np.linspace(0, 1, 7); U, V_ = np.meshgrid(u, w); r = 2.75 + 1.2 * V_ + .18 * np.sin(U * 9) * V_; g = np.stack([np.cos(U) * r * .86, np.sin(U) * r * 1.02, 13.3 - 4.4 * V_ * (1 - .30 * (U / 1.9) ** 2)], -1).reshape(-1, 3); f = [[i * 13 + j, i * 13 + j + 1, i * 13 + 14 + j, i * 13 + 13 + j] for i in range(6) for j in range(12)]; m = len(g); n = normals(g, f); n = n if (n * g).sum() > 0 else -n; q = Piece("bib", np.concatenate([g, g - n * .18]) / 100, f + [[i + m for i in x[::-1]] for x in f], "pillarbearer_bib", "Chest"); q = q if (normals(q.v, q.f)[:m] * g).sum() > 0 else Piece("bib", q.v, [x[::-1] for x in q.f], q.mat, q.follow); q.light = .5; q.tone = np.tile(.75 + .25 * V_.ravel(), 2); o.add(set_down(q, foot, T))
    # Grass that has had time to grow.
    P = np.concatenate([np.asarray(at) + (q.mean(0) + (q[rng.integers(0, len(q), 9)] - q.mean(0)) * rng.uniform(.2, .8, (9, 1))) @ R / 100 for q in tops if rng.random() < .30]); o.add(pelt("grass", "pillarbearer_grass", P, np.tile(UP, (len(P), 1)), lambda p, n: np.stack([np.sin(p[:, 0] * 90), np.cos(p[:, 1] * 80), 0 * p[:, 0]], 1), (.035, .10), .0065, .002, 5, "Chest", 1.3, .55, 4, .30)); o.out[-1].paint = .5


def head(o):
    H = o.H; v = o.bent; at = lambda n: bowed(o, H[n][None])[0] * 100; e, hd = at("eye.L"), at("head"); ex, ey, ez = e; b = Block((hd[0] - 22, -15, H["neck01"][2] * 100 - 8), (ex + 12, 15, ez + 20), .32); b.body(Flesh(v, o.t.body_f), .25); fx = ex + 1.3; o.eye = e
    b.add(Loft([(fx + .8, 0, ez + 1.8, 1.0, 1.0, 1.4), (fx + 2.2, 0, ez - .6, 1.05, 1.0, 1.4), (fx + 3.2, 0, ez - 3.0, 1.35, 1.2, 1.5), (fx + 2.6, 0, ez - 4.3, 1.1, .9, 1.2)], (1, 0, .3)), .9)
    for s in (1, -1):
        b.add(Ball((fx + 1.7, s * 1.45, ez - 3.7), (1.25, .95, .95)), .5).add(Line([(fx + 1.6, s * .9, ez + 1.7), (fx + 1.5, s * 2.6, ez + 2.9), (fx + .2, s * 4.9, ez + 2.4), (fx - 3.0, s * 6.8, ez + .4)], (.9, 1.35, 1.3, .7)), .8).cut(Ball((fx + .2, s * 3.2, ez + .0), (1.7, 1.8, 1.25)), .7).add(Line([(fx - .2, s * 1.7, ez + .9), (fx + .3, s * 3.3, ez + .95), (fx - .7, s * 4.8, ez - .1)], (.35, .55, .4)), .35).add(Line([(fx - .1, s * 1.8, ez - 1.1), (fx + .1, s * 3.3, ez - 1.45), (fx - .9, s * 4.8, ez - 1.0)], (.4, .55, .4)), .4)
        b.add(Ball((fx - .6, s * 4.9, ez - 3.2), (1.9, 1.9, 1.3)), 1.2).cut(Ball((fx - 1.2, s * 6.0, ez - 6.6), (2.6, 1.6, 2.6)), 1.6).cut(Line([(fx + 1.5, s * 2.2, ez - 3.8), (fx + 1.0, s * 3.4, ez - 5.8), (fx - .2, s * 4.1, ez - 8.6)], (.26, .34, .2)), .8).cut(Ball((fx + 2.0, s * .75, ez - 4.75), (.6, .38, .3)), .2)
    b.add(Ball((fx + .9, 0, ez - 5.8), (1.5, 3.0, 1.2)), 1.0).add(Line([(fx - .4, -3.0, ez - 8.4), (fx + 1.2, 0, ez - 7.8), (fx - .4, 3.0, ez - 8.4)], (.6, .85, .6)), .6).add(Ball((fx - .2, 0, ez - 10.6), (2.4, 3.2, 2.0)), 1.4).cut(Line([(fx - .6, -3.4, ez - 8.0), (fx + 1.9, -1.4, ez - 7.0), (fx + 2.3, 0, ez - 6.85), (fx + 1.9, 1.4, ez - 7.0), (fx - .6, 3.4, ez - 8.0)], (.22, .34, .38, .34, .22)), .35)
    for i, z in enumerate((4.6, 6.1, 7.6)):
        b.cut(Line([(fx + 1.0 - .55 * i, y, ez + z - .035 * y * y) for y in np.linspace(-4.4, 4.4, 7)], .19), .6)
    for s in (-1, 1):
        b.cut(Line([(fx + 1.9, s * .55, ez + 1.6), (fx + 1.5, s * .7, ez + 4.0)], (.22, .15)), .5)
    crust = lambda p: smooth((hd[0] + 1.0 - p[:, 0]) * .22 + (p[:, 2] - ez - 8.5) * .16 + .6 * noise(p, 6, 61) + .25 * noise(p, 2.4, 62), -.15, .3)
    b.ripple(lambda p: crust(p) * tiles(p, 3.6, 63, .95, .9, .11) + (1 - crust(p)) * (.07 * noise(p, .9, 64) + .10 * noise(p, 2.2, 65)), 2.4).soften(.17); q = b.piece("head", "pillarbearer_crust", 20000, "Head", 1); c = np.array([q.v[f].mean(0) for f in q.f]); q.f = [f for f, z in zip(q.f, c[:, 2]) if z > H["neck01"][2] - .035]; q = worn(tidy(q), .007, .30, 1.3); q.grain = 4.5; clad(o, q, v, 8); o.add(*split(q, lambda c, n: crust(c * 100) < .5, "pillarbearer_ash", "face")); o.skull = surface([q])
    for s in (1, -1):
        o.add(Piece("eye", *o.t.ball(np.array([fx - .55, s * 3.25, ez - .15]) / 100, (.0095, .0125, .0062), 12, 8), "pillarbearer_eye", "Head"))
    # A beard of little columns, like organ pipes, longest at the chin.
    rng = np.random.default_rng(9); chin = np.array([fx - 1.0, 0, ez - 8.6]); own = lambda c, n: (lambda g: (g[:, 2] < -.9 + .25 * g[:, 1] ** 2) & (g[:, 2] < 5.5) & ((g[:, 2] < .4) | (g[:, 0] < -2.2)) & (g[:, 2] > -7.5) & (g[:, 0] > -8.5) & (np.abs(g[:, 1]) < 8) & (n[:, 2] < .75))(c * 100 - chin); P, N_ = scatter(q, 2600, rng, own); keep = []
    for i, p in enumerate(P):  # not nearer to each other than they are thick
        if all(np.linalg.norm(p - P[j]) > .0118 for j in keep):
            keep.append(i)
    parts = []
    for p, n in zip(P[keep] * 100, N_[keep]):
        g = p - chin; L = (12.5 * math.exp(-(g[1] / 4.6) ** 2) + 3.6 + .25 * g[2]) * rng.uniform(.72, 1.1); r = rng.uniform(.60, .92); a = np.arange(6) / 6 * TAU + rng.uniform(0, 1); w = np.stack([np.cos(a), np.sin(a)], 1) * r * rng.uniform(.88, 1.12, (6, 1)); d = norm(np.array([n[0] * .20, n[1] * .22, -1])); x = norm(np.cross([0, 1.0, 0], d)); u, f, t, *_ = column(w, 0, max(3.0, L), rng, (2.6, 5.2), .20, .14, .10, waist=False); parts.append((u @ np.stack([x, np.cross(d, x), d]) + p - n * .15 - d * .5, f, t))
    for s in (1, -1):  # and a moustache of the same
        for k in range(7):
            a = k / 6; p = np.array([fx + 2.0 - 2.3 * a ** 1.6, s * (.75 + 3.3 * a), ez - 5.35 - 1.3 * a ** 1.4]); d = norm(np.array([.10 - .10 * a, s * (.55 - .25 * a), -1.0])); x = norm(np.cross([0, 1.0, 0], d)); r = .58 - .10 * abs(a - .4); g = np.arange(6) / 6 * TAU + k; u, f, t, *_ = column(np.stack([np.cos(g), np.sin(g)], 1) * r, 0, 2.4 + 2.4 * a * rng.uniform(.8, 1.2), rng, (1.6, 3.0), .2, .12, .08, waist=False); parts.append((u @ np.stack([x, np.cross(d, x), d]) + p, f, t))
    p = built("beard", parts, np.eye(3), (0, 0, 0), "pillarbearer_crust", "Head"); p.grain = 6.0; p.paint = .5; o.add(p); far = [rod("pipe", np.array([v[:12].mean(0), v[-14:-2].mean(0)]) / 100, [.0095, .0085], 5, "pillarbearer_crust", "Head") for v, f, t in parts[::2]]; q = join("farbeard", [(r.v, r.f) for r in far], "pillarbearer_crust", "Head"); q.after, q.paint = 1, 2; o.add(q)


def self_hit(tree, p, d):
    h = tree.ray_cast(Vector(np.asarray(p, float) / 100), Vector(np.asarray(d, float))); return np.array(h[0]) if h[0] is not None else None


def harness(o):
    """What binds him to it: ropes over the chest, a pad on each shoulder, and the strap over his forehead that carriers use."""
    H = o.H; tree = o.tree; S = H["upperarm01.L"]; front = lambda y, z, lift=.012: (lambda h: h + [lift, 0, 0] if h is not None else np.array([.12, y, z]))(self_hit(tree, (90, y * 100, z * 100), (-1, 0, 0))); ringat = front(0, S[2] - .215, .030)
    for s in (-1, 1):
        for k in (0, 1):
            y = .185 + .042 * k; line = [np.array([-.02, s * (y + .01), 1.725]), np.array([.045, s * y, 1.690])] + [front(s * (y - .16 * u ** 1.3 - .012 * k * u), S[2] + .045 - .235 * u + .02 * k * (1 - u), .013) for u in np.linspace(.08, .94, 8)]; line = smooth_line(np.array(line + [ringat + [.0, s * .035, .028 - .02 * k]]), 3); p = rod("sling", line, .0135, 7, "pillarbearer_rope", "body", True, 1.0, .14); o.add(clad(o, p, o.bent, 0, ["torso"]))
        line = [ringat + [0, s * .035, -.028]] + [front(s * y, S[2] - .245 - .06 * (y / .25) ** 1.5, .011) for y in np.linspace(.07, .19, 5)] + [self_hit(tree, (x * 100, 0, z_ * 100), (0, s, 0)) + [0, s * .012, 0] for x, z_ in ((.05, S[2] - .300), (-.03, S[2] - .285))]; o.add(clad(o, rod("sling", smooth_line(np.array(line), 3), .0125, 7, "pillarbearer_rope", "body", True, 1.0, .14), o.bent, 0, ["torso"]))
        b = Block((-16, -13, -9), (16, 13, 9), .6); b.add(Bar((0, 0, 0), (12.5, 9.5, 2.6), None, 2.2), 1).add(Bar((-1, .5, 3.0), (11.0, 8.6, 1.9), turn(UP, 7), 1.6), .3).ripple(lambda p: .5 * np.sin(p[:, 0] * .55 + 2 * noise(p, 9, 3)) * smooth(np.abs(p[:, 0]), 3, 12) + .35 * noise(p, 3, 4)); p = worn(b.piece("pad", "pillarbearer_sack", 1800, "Chest", 1), dark=.4); p.grain = 6.0; o.add(set_down(p, [-.055, s * .265, S[2] + .068], turn([1, 0, 0], -9 * s) @ turn([0, 1, 0], 6)))
    g = np.linspace(0, TAU, 25); o.add(rod("ring", ringat + np.stack([0 * g, np.cos(g) * .044, np.sin(g) * .044], 1), .0095, 9, "pillarbearer_bronze", "Chest", False))
    ex, ey, ez = o.eye; line = []
    for a in np.linspace(-1, 1, 21):  # the strap
        t = math.radians(118) * a; d = np.array([-math.cos(t), -math.sin(t), 0]); c = np.array([ex - 7.0, 0, ez + 5.4 + 1.6 * abs(a) ** 2]); h = self_hit(o.skull, c - d * 30, d); line.append(h if h is not None and abs(a) < .80 else None)
    ends = [np.array([-.05, s * .150, 1.712]) for s in (-1, 1)]; first, last = [i for i, x in enumerate(line) if x is not None][0], [i for i, x in enumerate(line) if x is not None][-1]; pts = np.array([ends[0]] + line[first:last + 1] + [ends[1]]); c = np.array([(ex - 7.0) / 100, 0, 0]); out = norm((pts - c) * [1, 1, 0]); pts = pts + out * .006; n = len(pts); wide = np.interp(np.abs(np.linspace(-1, 1, 2 * (n - 1) + 1)), [0, .45, 1], [.050, .036, .024])
    pts2 = smooth_line(pts, 2); p = beam("strap", pts2, np.interp(np.abs(np.linspace(-1, 1, len(pts2))), [0, .45, 1], [.050, .036, .024]), .0085, np.array([norm((x - c) * [1, 1, 0]) for x in pts2]), "pillarbearer_strap", "Head", .3, per=1); w = np.zeros((len(p.v), len(person.ALL))); k = smooth(np.abs(p.v[:, 1]) - .5 * p.v[:, 0], .045, .165); w[:, person.B["Chest"]] = k; w[:, person.B["Head"]] = 1 - k; p.bones = w; o.add(p)


def sides(o, cloth):
    """A kilt of two halves, each of which goes with its own thigh. In one piece it would stretch between them, or let the raised knee through."""
    c = np.array([cloth.v[q].mean(0) for q in cloth.f]); top = o.H["upperleg01.L"][2] + .06
    for s, sd in ((1, "L"), (-1, "R")):
        m = c[:, 1] * s > 0; q = Piece("kilt", cloth.v.copy(), [f for f, k in zip(cloth.f, m) if k], cloth.mat, "skirt", [u for u, k in zip(cloth.uv, m) if k], cloth.keep); q.tone = cloth.tone; q = tidy(q); k = smooth(top - q.v[:, 2], 0, .17); q.bones = np.zeros((len(q.v), len(person.ALL))); q.bones[:, person.B["Pelvis"]] = 1 - k; q.bones[:, person.B["Leg" + sd]] = k; o.add(q)


def girdle(o):
    H, t, W = o.H, o.t, o.waist; near = o.part_of(o.stone.v); core = o.stone.v[np.isin(near, ["torso", "legL", "legR"]) & (o.stone.v[:, 2] < W + .16)]; legs = o.stone.v[np.isin(near, ["legL", "legR", "shinL", "shinR"])]; K = H["lowerleg01.L"]; z = W - .035; low = K[2] - .05
    hip = Round(t, [core], [0, 0, 0], UP, np.linspace(W - .16, W + .06, 7), ease=3); g = np.linspace(0, TAU, 57)
    p = hip.point(g, np.full(57, z), .013); o.add(beam("belt", p, .088, .017, (p - [0, 0, z]) * [1, 1, 0], "pillarbearer_strap", "Pelvis", .2, per=1))
    for dz in (.030, -.030):
        o.add(rod("beltrope", hip.point(g, np.full(57, z + dz), .026), .0078, 6, "pillarbearer_rope", "Pelvis", False, .8, .14))
    q = hip.point(np.array(0.0), np.array(z), .026); o.add(lathe(q, [1, 0, 0], [(.066, -.006), (.070, .004), (.062, .012), (.050, .009), (.044, .015), (.016, .026), (0, .027)], "pillarbearer_bronze", "Pelvis", 6, "buckle")); o.add(studs(q + np.array([[.010, math.cos(a) * .056, math.sin(a) * .056] for a in np.arange(6) / 6 * TAU]), np.tile([1.0, 0, 0], (6, 1)), .0065, "pillarbearer_bronze", "Pelvis"))
    cloth = t.skirt("pillarbearer_sack", z - .02, low, 1.35, 0, 8, .07, expand=.028, frames=34, clouds=[core * [1.03, 1.03, 1], legs * [1.06, 1.06, 1]], keep=.75, bend=2.4, rows=46, cols=132); cloth = rip(cloth, .95, low - .02, low + .30, 5); shade(cloth, lambda v: .50 + .50 * smooth(v[:, 2] + .03 * noise(v * 100, 9, 5), low, low + .36)); sides(o, cloth)
    u, w = np.meshgrid(np.linspace(-1, 1, 15), np.linspace(0, 1, 27))  # a leather lap between the two halves, before and behind
    for f, long in ((1, .47), (-1, .40)):
        root = hip.point(np.where(f > 0, 0, math.pi) + f * u[0] * .36, np.full(15, z - .015), .017); drop = np.stack([f * (.055 * w ** .8 * (.7 + .3 * np.cos(u * 1.4)) + .006 * np.sin(u * 9 + 1) * w), u * .012 * w, -long * w * (1 + .035 * np.sin(u * 7 + f) - .10 * u ** 2)], -1); g = (root[None] + drop).reshape(-1, 3); q = [[i * 15 + j, i * 15 + j + 1, i * 15 + 16 + j, i * 15 + 15 + j] for i in range(26) for j in range(14)]; n = normals(g, q); n = n if (n[:, 0] * f).sum() > 0 else -n; m = len(g); q = Piece("lap", np.concatenate([g + n * .003, g - n * .003]), q + [[i + m for i in x[::-1]] for x in q], "pillarbearer_strap", "Pelvis"); q = q if (normals(q.v, q.f)[:m, 0] * f).sum() > 0 else Piece("lap", q.v, [x[::-1] for x in q.f], q.mat, q.follow)
        q.tone = .62 + .38 * smooth(q.v[:, 2], z - long, z - .1); k = smooth(z - .04 - q.v[:, 2], 0, .26) * .80; q.bones = np.zeros((len(q.v), len(person.ALL))); q.bones[:, person.B["Pelvis"]] = 1 - k; q.bones[:, person.B["LegL"]] = q.bones[:, person.B["LegR"]] = k / 2; o.add(q)
    for s, sd in ((1, "L"), (-1, "R")):  # wrapped wrists
        a, b = H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; d = norm(b - a); near_ = o.stone.v[np.linalg.norm(o.stone.v - (a + (b - a) * .86), axis=1) < .15]; rd = Round(t, [near_], a, d, np.linspace(.66, .98, 6) * np.linalg.norm(b - a), (1, 0, 0), .0, .13, .02, 3); u = np.linspace(0, 6 * TAU, 6 * 16); h = np.linspace(.70, .95, len(u)) * np.linalg.norm(b - a); o.add(rod("wrap", rd.point(u, h, .009), .0085, 5, "pillarbearer_rope", "Wrist" + sd, True, .8, .10))


def chains(o):
    """The rail of the causeway hung on chains. Two ends are left."""
    for s in (-1, 1):
        bone, top, end = o.hang("Back", (-14, 22 * s, -34), 26, .6, (-1, 0, 0)); links = chain([top + [0, 0, .015], end + [0, 0, .015]], .050, .0085, "pillarbearer_bronze", bone); last = np.array([end[0], end[1], links.v[:, 2].min()]); o.add(links)
        o.add(lathe(top + [0, 0, .075], (0, 0, -1), [(.030, -.05), (.034, 0), (.026, .02), (.014, .045), (.010, .07)], "pillarbearer_bronze", "Chest", 10)); a = np.linspace(0, 1.5 * math.pi, 9)
        # A hook that goes through the last ring. What hung from it is gone.
        eye = last[None] + np.stack([0 * a, .015 * np.sin(a), .002 + .015 * np.cos(a)], 1); bend = last + np.array([[0, 0, -.030], [0, .006, -.050], [0, .020, -.066], [0, .034, -.054], [0, .034, -.036]]); o.add(rod("shackle", np.concatenate([eye, bend]), [.0065] * 10 + [.0080, .0080, .0070, .0025], 7, "pillarbearer_bronze", bone))


STEPS = [chains, body, hill, head, harness, girdle]


def make(_):
    # He keeps the arms the rules know. Everything else is broad and pressed down.
    o = Colossus(1.78, 1.0, 1.0, 14, (29, 27, 28), gender=1, age=.6, muscle=1.0, weight=.80, height=.5, ideal=.3, details={"torso/torso-scale-horiz-incr": 1.0, "torso/torso-scale-depth-incr": .7, "torso/torso-vshape-incr": .6, "hands/*-hand-scale-incr": .8, "hands/*-hand-fingers-diameter-incr": 1.0, "nose/nose-volume-incr": .4, "chin/chin-width-incr": .6, "cheek/*-cheek-bones-incr": .8})
    for step in STEPS:
        step(o)
    return o.done()
