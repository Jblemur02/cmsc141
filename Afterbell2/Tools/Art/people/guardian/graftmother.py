"""The Graftmother: the old woman of the orchard, who kept every dying tree alive by grafting it on to herself. Six of them grow from her head. In the hollow of her trunk, where another has a heart, sleeps a seedling wrapped like a child, and the light goes to it."""
import math
import numpy as np
from mathutils import Vector
from scipy.interpolate import PchipInterpolator
import person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import surface

LOOK, SHARES = "Graftmother", GIANT
FABRIC.update({
    "graftmother_bark": ("Bark", (1.55, 1.30, 1.12), 1.15, 0, .8), "graftmother_wood": ("Hair", (.62, .465, .315), 1.1, 0, .5), "graftmother_inner": ("Hair", (.20, .105, .055), 1.1, 0, .5), "graftmother_light": ("Glow", (1.0, .42, .07), 1.5, 0, 0),
    "graftmother_moss": ("Bark", (.80, 1.25, .38), 1.25, 0, .7), "graftmother_linen": ("Cloth", (.78, .69, .53), 1.1, 0, 1), "graftmother_scarf": ("Cloth", (.105, .135, .215), 1.1, 0, 1), "graftmother_cord": ("Rope", (.62, .090, .070), 1.1, 0, 1),
    "graftmother_tag": ("Timber", (3.4, 2.75, 1.95), 1.0, 0, .5), "graftmother_ink": ("Plain", (.035, .03, .028), .9, 0, 0), "graftmother_iron": ("Bronze", (.42, .36, .33), 1.1, 1, 0), "graftmother_hair": ("Hair", (.40, .39, .36), 1.0, 0, 1),
    "graftmother_ash": ("Bark", (2.3, 2.2, 2.05), 1.1, 0, .7), "graftmother_cherry": ("Bark", (1.35, .80, .66), .8, 0, .7), "graftmother_maple": ("Cloth", (.52, .055, .025), .9, 0, 1), "graftmother_ginkgo": ("Cloth", (.80, .50, .070), .9, 0, 1), "graftmother_pine": ("Cloth", (.065, .125, .055), .9, 0, 1),
    "graftmother_plum": ("Cloth", (1.10, .70, .70), .9, 0, 1), "graftmother_willow": ("Cloth", (.26, .32, .13), .9, 0, 1), "graftmother_fruit": ("Plain", (1.25, .34, .045), .6, 0, .5), "graftmother_egg": ("Plain", (.55, .75, .74), .7, 0, .3),
})
BARK, WOOD, LIGHT, LINEN = "graftmother_bark", "graftmother_wood", "graftmother_light", "graftmother_linen"


def self_hit(tree, p, d):
    h = tree.ray_cast(Vector(np.asarray(p, float) / 100), Vector(norm(np.asarray(d, float)))); return (np.array(h[0]), np.array(h[1])) if h[0] is not None else (None, None)


def furrows(p, size, seed, along=(0, 0, 1), long=3.6, deep=1.3, wide=.12):
    """Old bark: plates that are longer than they are wide, with furrows between them, and threads in each plate."""
    a = norm(np.asarray(along, float)); h = p @ a; q = p - np.outer(h, a) * (1 - 1 / long) + .5 * size * np.stack([noise(p, size * 2.2, seed + k) for k in (1, 2, 3)], 1) * .6; d, i = cells(q, size, seed); high = np.random.default_rng(seed).random(int(i.max()) + 1)[i[:, 0]]; r = (p - np.outer(h, a)); return .55 * (high - .5) - deep * np.exp(-((d[:, 1] - d[:, 0]) / wide) ** 2) + .10 * noise(np.column_stack([r * 1.0, h * .16]) @ np.array([[1, 0, 0], [0, 1, 0], [0, 0, 1.0], [.3, .3, 1]]), .8, seed + 5)


# ---- the trunk ----

def trunk(o):
    H = o.H; cm = lambda n: H[n] * 100; S, W, N = cm("upperarm01.L"), o.waist * 100, cm("neck01"); b = grown(o, .72, W - 20, N[2] + 1, 74, 0, (-36, 34)); o.tree0 = cKDTree(o.h.v)
    b.add(Loft([(-1, 0, 82, 19, 15, 15), (0, 0, 95, 18.5, 15.5, 15), (0, 0, 106, 17, 15.5, 15), (-.5, 0, 118, 18.5, 17, 17), (-1, 0, 131, 21.5, 18.2, 19), (-2.5, 0, 143, 23, 17, 20), (-3, 0, 151, 17.5, 12.5, 15), (-2.2, 0, 159, 8.5, 8, 9), (-1.5, 0, 166, 6.5, 6.5, 7)], (1, 0, 0)), 4).add(Ball((-15, 2, 142), (11, 17, 13)), 6)
    for s, sd in ((1, "L"), (-1, "R")):
        a, e, w = (cm(f"{n}.{sd}") for n in ("upperarm01", "lowerarm01", "wrist")); b.add(Ball(a + [-1, s * .5, 1.5], (8.8, 8.2, 8.2)), 4).add(Line([a, a * .62 + e * .38 + [.6, 0, .4], a * .2 + e * .8, e], [6.6, 5.4, 4.6, 5.2]), 2.5).add(Line([e, e * .72 + w * .28 + [0, s * .6, 0], e * .3 + w * .7, w], [5.0, 4.5, 3.5, 3.3]), 2).add(Ball(e + [-2.5, s * 1, -.5], (3.6, 3.2, 4.2)), 1.5)
    # The hollow, with the thick lip that a tree grows round a wound.
    skin = lambda y, z: -.8 + float(np.interp(z, [106, 118, 131, 143, 151], [15.5, 17, 18.2, 17, 12.5])) * math.sqrt(max(.05, 1 - (y / float(np.interp(z, [106, 118, 131, 143, 151], [17, 18.5, 21.5, 23, 17.5]))) ** 2)); t = np.linspace(0, TAU, 37); rim = [(skin(1.5 + 7.6 * math.sin(k), 129.5 + 15.5 * math.cos(k)) + .4, 1.5 + 7.6 * math.sin(k) * (1 - .10 * math.cos(k)), 129.5 + 15.5 * math.cos(k)) for k in t]; o.rim = np.array(rim)
    b.add(Line(rim, 2.4 + .5 * np.sin(t * 3 + 1)), 2.2); cave = Loft([(20, 1.5, 113.5, 1.0, 9, 9), (16, 1.5, 118, 4.6, 9, 9.5), (14, 1.5, 124, 6.4, 9, 11), (13.4, 1.5, 131, 6.9, 9, 12), (14, 1.5, 138, 5.6, 9, 11), (17, 1.5, 144, 2.4, 9, 9), (20, 1.5, 147, .8, 9, 8)], (1, 0, 0)); b.soften(.45); peel = lambda p: smooth(o.arm[o.tree0.query(p / 100)[1]] + .13 * noise(p, 5, 41) + .10 * noise(p, 2, 42), 1.20, 1.30)
    def scar(p):  # a long strip where lightning took the bark
        return smooth(1 - np.hypot((p[:, 1] + 13 - .10 * (p[:, 2] - 120)) / (3.4 + 1.6 * noise(p * [0, 0, 1], 9, 43)), (p[:, 2] - 118) / 25), -.02, .10) * (p[:, 0] > 0)
    limb = {sd: norm(cm(f"wrist.{sd}") - cm(f"upperarm01.{sd}")) for sd in "LR"}
    def carve(p):
        arm = o.arm[o.tree0.query(p / 100)[1]]; k = np.maximum(peel(p), scar(p)); out = np.where(arm < .12, furrows(p, 4.4, 31, long=3.4), 0.0)
        for s, sd in ((1, "L"), (-1, "R")):
            m = (arm >= .12) & (p[:, 1] * s > 0)
            if m.any():
                out[m] = furrows(p[m], 3.0, 32, limb[sd], 3.4, 1.0)
        near = np.exp(-(cKDTree(o.rim).query(p)[0] / 3.4) ** 2); return (out * (1 - .75 * near) + .25 * near * np.sin(np.arctan2(p[:, 1] - 1.5, (p[:, 2] - 129.5) / 2) * 22)) * (1 - k) - .55 * k + k * .12 * noise(p * [1, 1, .25], .9, 44)
    b.ripple(carve, 3.6).soften(.2); b.cut(cave, 1.0); q = limbless(b.piece("trunk", BARK, 34000, even=1), o, 1.93, 1.88); q.span = .08; q.keep = .9; q.grain = 3.2; q.light = .35; worn(q, .010, .26, 1.3); o.tree = surface([q]); inside = lambda c: cave((c * 100)) < .55
    low = W - 12; q.f = [f for f, z in zip(q.f, np.array([q.v[f][:, 2].mean() for f in q.f])) if z * 100 > low]; q = only(o, tidy(q)); o.bark = q
    light, rest = split(q, lambda c, n: inside(c) & (noise(c * 100 * [1, 1, .4], 3.0, 45) > .10) & (c[:, 0] < .105), LIGHT, "glow"); dark, rest = split(rest, lambda c, n: inside(c), "graftmother_inner", "inner"); pale, rest = split(rest, lambda c, n: np.maximum(peel(c * 100), scar(c * 100)) > .5, WOOD, "peeled"); shade(rest, lambda v: .70 + .30 * smooth(noise(v * 100, 9, 46), -.5, .4)); pale.grain = 4; pale.light = .5; light.light = 1
    o.add(rest, pale, dark, light, grown_over(q, lambda c, n: (n[:, 2] > .25 - .5 * noise(c * 100, 7, 47)) & (noise(c * 100, 12, 48) > -.05) & (c[:, 2] > 1.36) & (np.abs(c[:, 1]) < .30), "graftmother_moss", .0035, "moss", .3)); return q


def only(o, q):
    """The trunk is stiff and hangs from chest and hips. Only what is an arm takes its weights from the arm."""
    parts = [a + b for a in ("arm", "fore", "hand", "leg", "shin", "foot") for b in "LR"]; k = smooth(np.abs(o.h.v[o.tree0.query(q.v)[1]][:, 1]), .10, .16) * smooth(o.arm[o.tree0.query(q.v)[1]], .04, .30); stiff = o.only(q, "torso").bones.copy(); q.bones = stiff * (1 - k)[:, None] + o.only(q, "torso", *parts).bones * k[:, None]; return q


def seedling(o):
    """What sleeps in the hollow."""
    b = Block((-7, -7, -11), (7, 7, 12), .30); b.add(Loft([(0, 0, -9.5, 1.0, 1.0, 1.0), (.2, 0, -6, 2.6, 2.5, 2.3), (.4, 0, -1, 3.5, 3.3, 3.0), (.3, 0, 3.5, 3.0, 2.9, 2.6), (.2, 0, 6.2, 2.5, 2.5, 2.2), (.2, 0, 8.4, 1.2, 1.3, 1.2)], (1, 0, 0)), .5).cut(Ball((3.2, .2, 4.9), (1.7, 1.5, 1.8)), .7)
    b.ripple(lambda p: .30 * np.abs(np.sin(p[:, 2] * .95 + 1.25 * np.arctan2(p[:, 1], p[:, 0]))) - .15 + .10 * noise(p, 1.4, 3)); q = worn(b.piece("bundle", LINEN, 3000, "Chest", 1), .006, .30, 1.3); q.light = .6; at = np.array([.090, .015, 1.305]); T = np.stack([norm(np.array([1.0, 0, .10])), norm(np.array([0, 1.0, .20])), norm(np.array([-.10, -.20, 1.0]))]); parts = [q]; g = np.linspace(0, 2 * TAU, 41)
    for z, r in ((-4.6, 3.15), (-.2, 3.62), (3.2, 3.25)):
        parts.append(rod("tie", np.stack([(.3 + r * np.cos(g)), r * 1.05 * np.sin(g), z + .35 * g / TAU + .3 * np.sin(g)], 1) / 100, .0028, 5, "graftmother_cord", "Chest"))
    stem = np.array([(2.0, .2, 4.6), (2.9, .4, 7.0), (3.0, -.2, 9.6), (3.6, -.6, 11.4)]) / 100; parts.append(horn(stem, [.0040, .0034, .0028, .0022, .0016], "graftmother_moss", "Chest", 6, name="shoot")); tips = np.array([stem[3], stem[2], stem[2] + [0, .002, -.012], stem[1]]); parts.append(leafage("sprout", "graftmother_willow", tips, np.array([[.4, -.6, .8], [.5, 1.0, .4], [.5, -1.0, .2], [.7, .8, .1]]), (.030, .040), 7, "Chest", "oval")[0])
    for p in parts:
        p.paint = getattr(p, "paint", 0); o.add(set_down(p, at, T))
    r = np.random.default_rng(8)
    for k in range(9):  # threads of light that have reached it already
        a = r.uniform(0, TAU); top = at + np.array([-.3 + 2.2 * math.cos(a), 2.4 * math.sin(a), -6.5 + r.uniform(0, 3)]) @ T / 100; foot = np.array([.075 + r.uniform(-.03, .03), .015 + r.uniform(-.045, .045), 1.175 + r.uniform(0, .02)]); m = (top + foot) / 2 + r.normal(0, .009, 3); o.add(horn([foot, m, top], [.0030, .0022, .0014], LIGHT, "Chest", 5, name="thread"))


# ---- leaves ----

SHAPES = {
    "maple": (np.array([(0, -.42), (.10, -.10), (.46, -.26), (.30, .02), (.50, .30), (.18, .22), (0, .62), (-.18, .22), (-.50, .30), (-.30, .02), (-.46, -.26), (-.10, -.10)]), .10), "oval": (np.array([(0, -.5), (.17, -.25), (.21, .05), (.12, .34), (0, .58), (-.12, .34), (-.21, .05), (-.17, -.25)]), .16),
    "fan": (np.array([(0, -.55), (.10, -.15), (.48, .16), (.38, .36), (.16, .40), (.03, .24), (-.16, .42), (-.38, .36), (-.48, .16), (-.10, -.15)]), .12), "petal": (np.array([(0, -.08), (.23, .30), (0, .54), (-.23, .30)]), .20), "narrow": (np.array([(0, -.5), (.085, .02), (0, .62), (-.085, .02)]), .10),
}


def leafage(name, mat, points, ways, size, seed, follow, kind, wild=.35, far=0):
    """Leaves of one kind that stand off along `ways`, both sides drawn. With `far` a second set of fewer and larger ones is made for the distance, because small leaves cannot be thinned."""
    rng = np.random.default_rng(seed); star, cup = SHAPES[kind]; out = []; P, D = np.asarray(points, float), np.asarray(ways, float)
    for step, grow in ((1, 1.0),) + (((far, far ** .5 * 1.05),) if far else ()):
        V, F, T, b = [], [], [], 0
        for p, d in zip(P[::step], D[::step]):
            y = norm(norm(d) + rng.normal(0, wild, 3)); x = norm(np.cross(y, rng.normal(0, 1, 3) + [0, 0, 2.0])); z = np.cross(x, y); s = rng.uniform(*size) * grow; h = cup * (4 * star[:, 0] ** 2 - .5 * star[:, 1] ** 2) * rng.uniform(-.6, 1.4) - .10 * (star[:, 1] + .5) ** 2; q = p + y * s * .5 + (star[:, :1] * x + star[:, 1:] * y + h[:, None] * z) * s; k = len(star); t = rng.uniform(.62, 1.0); V += [q, [p + y * s * .5]]; T += [np.full(k, t), [t * .72]]
            F += [[b, b + 1, b + 2, b + 3], [b + 3, b + 2, b + 1, b]] if k == 4 else [[b + i, b + (i + 1) % k, b + k] for i in range(k)] + [[b + (i + 1) % k, b + i, b + k] for i in range(k)]; b += k + 1
        q = Piece(name, np.concatenate(V), F, mat, follow); q.tone = np.concatenate(T); q.grain = 6; q.light = .6
        if far:
            q.paint = .5 if step == 1 else 2; q.after = 0 if step == 1 else 1
        out.append(q)
    return out


def bough(base, way, length, radius, rng, depth=2, up=.35, wild=.22, twigs=4, spread=.85):
    """A branch and what branches off it. Returns lines with their radii, and the ends with their directions."""
    n = 7; line = [np.asarray(base, float)]; d = norm(np.asarray(way, float))
    for i in range(n - 1):
        line.append(line[-1] + d * length / (n - 1)); d = norm(d + rng.normal(0, wild, 3) + [0, 0, up * .22])
    line = np.array(line); r = np.linspace(radius, radius * .42 if depth else radius * .22, n); out = [(line, r)]; tips = [(line[-1], d)] + [(line[k], norm(line[k] - line[k - 1])) for k in range(3, n - 1)] if depth < 2 else [(line[-1], d)]
    if depth:
        for k in range(twigs):
            u = .30 + .66 * (k + rng.random() * .5) / twigs; i = min(n - 2, int(u * (n - 1))); p = line[i] + (line[i + 1] - line[i]) * (u * (n - 1) - i); w = norm(line[i + 1] - line[i]); s = norm(np.cross(w, rng.normal(0, 1, 3))); side = norm(w * (1 - spread * .55) + s * spread * (1 if k % 2 else -1) * 1.0); a, t = bough(p, side, length * rng.uniform(.42, .66) * (1.1 - .45 * u), float(np.interp(u, np.linspace(0, 1, n), r)) * .62, rng, depth - 1, up, wild * 1.15, max(2, twigs - 1), spread); out += a; tips += t
    return out, tips


def wooden(o, name, lines, mat, follow, sides=(8, 4, 3)):
    """The rods of a bough in one piece, thinner ones with fewer sides."""
    parts, uv = [], []; big = max(r[0] for _, r in lines)
    for line, r in lines:
        k = sides[0] if r[0] > big * .8 else sides[1] if r[0] > big * .4 else sides[2]; q = rod(name, smooth_line(line, 2), np.interp(np.linspace(0, 1, 2 * len(line) - 1), np.linspace(0, 1, len(r)), r), k, mat, follow, ridge=.10 if k > 6 else 0); parts.append((q.v, q.f)); uv += q.uv
    q = join(name, parts, mat, follow); q.uv = uv; q.light = .4; return q


def bandage(o, line, r, seed, follow, turns=4, mat=LINEN, cord=True):
    """Cloth wound round a graft, with a red cord and one end that hangs out."""
    line = np.asarray(line, float); L = np.linalg.norm(line[-1] - line[0]); g = np.linspace(0, turns * TAU, turns * 11 + 1); u = g / g[-1]; d = norm(line[-1] - line[0]); x = norm(np.cross(d, [.3, .9, .1])); y = np.cross(d, x); c = np.stack([np.interp(u, np.linspace(0, 1, len(line)), line[:, k]) for k in range(3)], 1); rng = np.random.default_rng(seed); ring = (np.cos(g)[:, None] * x + np.sin(g)[:, None] * y); q = c + ring * (r * (1 + .05 * np.sin(g * 1.7 + seed)) + .0015)[:, None] if np.ndim(r) else c + ring * (r * (1 + .05 * np.sin(g * 1.7 + seed)))[:, None]
    out = [beam("bandage", q, L / turns * 1.6, .0045, ring, mat, follow, .3, .9, per=1)]; out[0].tone = np.clip(.80 + .2 * np.random.default_rng(seed).random(len(out[0].v)), 0, 1)
    if cord:
        g = np.linspace(0, 2 * TAU, 29); m = line[0] * .45 + line[-1] * .55; rr = (np.max(r) if np.ndim(r) else r) * 1.07 + .0035; out.append(rod("cord", m + np.cos(g)[:, None] * x * rr + np.sin(g)[:, None] * y * rr + d * (g / TAU * .007)[:, None], .0032, 5, "graftmother_cord", follow))
    return out


def tag(o, top, follow, size=(.046, .092), seed=0, out=(1, 0, 0)):
    """A name on a slip of wood. `top` is where its cord is tied."""
    r = np.random.default_rng(seed); z = -UP; y = norm(np.cross(UP, np.asarray(out, float))); x = np.cross(y, UP); w, h = size; a = np.asarray(top, float) + z * .022; corner = np.array([(-w * .5, .012), (-w * .22, 0), (w * .22, 0), (w * .5, .012), (w * .5, h), (-w * .5, h)]); t = .0034; V = [a + y * u + z * v + x * t * k + x * .004 * v / h for k in (1, -1) for u, v in corner]; F = [list(range(6)), list(range(11, 5, -1))] + [[i, i + 6, (i + 1) % 6 + 6, (i + 1) % 6] for i in range(6)]; p = outside(Piece("tag", V, F, "graftmother_tag", follow)); p.tone = np.full(len(p.v), r.uniform(.72, 1.0)); p.grain = 6; p.light = .5
    strokes = []; row = .022
    while row < h - .016:  # what is written on it
        k = r.integers(1, 4)
        for _ in range(k):
            u0, u1 = sorted(r.uniform(-w * .32, w * .32, 2)); v0, v1 = row + r.uniform(0, .010), row + r.uniform(0, .010); m = np.array([u1 - u0, v1 - v0]); m = m / max(np.linalg.norm(m), 1e-4); s = np.array([-m[1], m[0]]) * .0013
            for q_ in (1,):
                base = len(strokes) * 4; strokes.append([a + y * u + z * v + x * (t + .0006 + .004 * v / h) for u, v in ((u0 - s[0], v0 - s[1]), (u1 - s[0], v1 - s[1]), (u1 + s[0], v1 + s[1]), (u0 + s[0], v0 + s[1]))])
        row += .015
    s = Piece("name", np.concatenate(strokes), [[4 * i, 4 * i + 1, 4 * i + 2, 4 * i + 3] for i in range(len(strokes))], "graftmother_ink", follow); n = np.array([np.cross(s.v[f[1]] - s.v[f[0]], s.v[f[2]] - s.v[f[0]]) for f in s.f]); s.f = [f if k @ x > 0 else f[::-1] for f, k in zip(s.f, n)]; s.paint = .5; g = np.linspace(0, TAU, 9); loop = np.asarray(top, float) + np.stack([0 * g, .004 * np.sin(g), -.013 + .014 * np.cos(g)], 1); return [p, s, rod("tagcord", loop, .0018, 4, "graftmother_cord", follow, False)]


# ---- the crown ----

def crown(o):
    J = o.F["Head"][0]; rng = np.random.default_rng(21); hooks = []
    # way: 0 is forward, 90 her left. Every tree is another kind, and each has its own habit.
    trees = (("maple", 48, .66, 40, .026, BARK, 5), ("plum", -44, .60, 38, .023, "graftmother_cherry", 5), ("ginkgo", 108, .50, 46, .025, "graftmother_ash", 5), ("pine", -104, .62, 43, .027, BARK, 5), ("fruit", 178, .20, 50, .024, "graftmother_ash", 5), ("willow", -160, .75, 40, .022, BARK, 5))
    for kind, turn_, lean, long, r, mat, seed in trees:
        a = math.radians(turn_); f = np.array([math.cos(a), math.sin(a), 0]); base = J + np.array([-1.6, 0, 11.5]) / 100 + f * .045; d = norm(f * lean + UP); own = np.random.default_rng(seed * 31 + turn_ % 360); stub = np.array([base, base + d * .05, base + d * .115]); o.add(wooden(o, "stock", [(stub, np.array([r * 1.45, r * 1.25, r * 1.18]))], WOOD, "Head")); o.add(bandage(o, [base + d * .070, base + d * .125], r * 1.27, turn_ % 97, "Head", 3)); up = {"willow": .15, "pine": .15, "plum": .5, "fruit": .35}.get(kind, .35); lines, tips = bough(base + d * .095, norm(f * lean * 1.15 + UP * .9), long / 100, r, own, 2, up, .27 if kind in ("plum", "pine") else .20, 5, .95 if kind != "ginkgo" else .7); q = wooden(o, kind, lines, mat, "Head"); worn(q, .02, .5); o.add(q); P, D = np.array([t[0] for t in tips]), np.array([t[1] for t in tips]); n = len(P)
        more = lambda k, s: (np.concatenate([P + own.normal(0, s, P.shape) for _ in range(k)]), np.concatenate([D + own.normal(0, .5, D.shape) for _ in range(k)]))
        if kind == "maple":
            p, w = more(3, .022); o.add(leafage("mapleleaf", "graftmother_maple", p, w * [1, 1, .4] - [0, 0, .25], (.050, .078), 3, "Head", "maple", .45, 5))
        elif kind == "ginkgo":
            p, w = more(3, .018); o.add(leafage("ginkgoleaf", "graftmother_ginkgo", p, w * [1, 1, .4] - [0, 0, .2], (.044, .064), 4, "Head", "fan", .45, 5))
        elif kind == "plum":  # five petals and a heart
            p, w = more(1, .006); p = np.concatenate([p] + [l[i] + own.normal(0, .004, 3)[None] for l, _ in lines for i in (2, 4)]); w = np.concatenate([w, own.normal(0, 1, (len(p) - len(w), 3)) + [0, 0, .6]]); P5, D5 = [], []
            for c, z in zip(p, w):
                z = norm(z); x = norm(np.cross(z, [.3, .2, 1.0])); y = np.cross(z, x); s = own.uniform(0, TAU)
                for k in range(5):
                    P5.append(c); D5.append(math.cos(s + k * TAU / 5) * x + math.sin(s + k * TAU / 5) * y + z * .55)
            o.add(leafage("blossom", "graftmother_plum", P5, D5, (.030, .036), 6, "Head", "petal", .10)); o.out[-1].paint = .5; far = leafage("farblossom", "graftmother_plum", p[::2], w[::2], (.075, .095), 7, "Head", "maple", .3)[0]; far.after, far.paint = 1, 2; o.add(far)
        elif kind == "pine":
            m = [];  W = []
            for c, z in zip(P, D):
                for k in range(15):
                    m.append(c - norm(z) * own.uniform(0, .05)); W.append(norm(z) * .9 + own.normal(0, .62, 3) + [0, 0, .25])
            o.add(leafage("needles", "graftmother_pine", m, W, (.062, .096), 8, "Head", "narrow", .05)); o.out[-1].paint = .5; far = leafage("farneedles", "graftmother_pine", np.array(m)[::8], np.array(W)[::8], (.12, .16), 9, "Head", "oval", .2)[0]; far.after, far.paint = 1, 2; o.add(far)
        elif kind == "fruit":  # it kept its fruit and lost its leaves
            for c, z in [(P[i], D[i]) for i in own.permutation(n)[:7]]:
                s = own.uniform(.020, .027); b = c + [0, 0, -.026 - s]; o.add(rod("stalk", [c, c + [.002, 0, -.014], b + [0, 0, s * .8]], .0022, 4, mat, "Head")); q = Piece("fruit", *o.t.ball(b, (s, s, s * .84), 14, 9), "graftmother_fruit", "Head"); q.tone = np.clip(.72 + 8 * (q.v[:, 2] - b[2]), .4, 1); o.add(q); o.add(leafage("calyx", "graftmother_moss", [b + [0, 0, s * .80]] * 4, [[1, 0, -.1], [-1, 0, -.1], [0, 1, -.1], [0, -1, -.1]], (.020, .024), 3, "Head", "oval", .1))
        else:  # the willow lets everything hang
            m, W = [], []
            for c in np.concatenate([P, P + own.normal(0, .02, P.shape)]):
                L = own.uniform(.18, .42); sway = own.normal(0, .035, 2); line = np.array([c + [sway[0] * u, sway[1] * u, -L * u - .02 * math.sin(u * 6)] for u in np.linspace(0, 1, 5)]); o.add(rod("withe", line, [.0026, .0021, .0016, .0011, .0006], 3, "graftmother_willow", "Head"))
                for u in np.linspace(.06, 1, int(L / .032)):
                    m.append(c + np.array([sway[0] * u, sway[1] * u, -L * u])); W.append([own.normal(0, .6), own.normal(0, .6), -1.0])
            o.add(leafage("willowleaf", "graftmother_willow", m, W, (.040, .062), 10, "Head", "narrow", .25, 6))
        hooks.append((kind, P, lines))
    # Four of the names swing. Each hangs from the nearest branch.
    for s in (-1, 1):
        for at in ((12, 17 * s, 36), (-10, 25 * s, 38)):
            bone, top, end = o.hang("Head", at, 14, 3); near = np.concatenate([smooth_line(l, 4) for _, _, ls in hooks for l, _ in ls]); above = near[(near[:, 2] > top[2] - .02)]; p = above[np.linalg.norm(above - top, axis=1).argmin()]; o.add(rod("branchcord", smooth_line([p, (p + top) / 2 + [0, 0, .006], top], 3), .0022, 5, "graftmother_cord", "Head")); o.add(rod("swing", [top + [0, 0, .004], top - [0, 0, .030]], .0020, 5, "graftmother_cord", bone)); o.add(tag(o, top - [0, 0, .024], bone, (.050, .098), 60 + at[0] + at[1]))


# ---- the face ----

def face(o):
    J = o.F["Head"][0]; b = Block((-14, -13, -16), (18, 13, 20), .30); form = [(3.2, 0, -12.5, 2.0, 2.0, 2.6), (3.6, 0, -9, 3.5, 3.9, 4.6), (2.8, 0, -3, 5.6, 6.6, 6.6), (1.6, 0, 4, 6.8, 8.0, 8.2), (.4, 0, 11, 7.0, 8.2, 8.6), (-1.2, 0, 16.5, 4.6, 5.2, 6.2)]; b.add(Loft(form, (1, 0, 0)), 1).add(Line([(-3.0, 0, -16), (-1.6, 0, -4)], [6.4, 5.8]), 2.5)
    for s in (1, -1):
        b.add(Line([(10.0, s * .9, 8.6), (9.8, s * 3.0, 8.9), (7.8, s * 5.6, 6.6), (5.6, s * 6.6, 3.6)], [.9, 1.15, 1.05, .7]), 1.4).add(Line([(9.3, s * 2.4, 1.4), (7.4, s * 5.0, 1.4), (4.6, s * 6.4, 2.0)], [.9, 1.15, .8]), 1.4)  # brow and cheek bone
        b.cut(Ball((9.8, s * 3.25, 4.9), (3.2, 1.95, 1.35), (1, 0, 0), (0, s * .34, 1)), .8).cut(Loft([(8.4, s * 5.0, -.6, 1.6, 2.6, 2.6), (7.6, s * 4.4, -4.0, 1.5, 2.2, 2.2), (6.8, s * 3.4, -7.0, .8, 1.4, 1.4)], (1, 0, 0)), 1.6).cut(Line([(11.0, s * 1.5, .4), (10.2, s * 2.9, -2.4), (8.8, s * 3.4, -5.6)], [.18, .26, .14]), .7)
        b.add(Line([(8.2, s * 1.6, 5.9), (8.4, s * 3.3, 6.1), (7.0, s * 5.0, 4.6)], [.42, .5, .4]), .5).cut(Ball((11.7, s * .85, -.3), (.7, .5, .42)), .3)
    b.add(Loft([(9.6, 0, 8.6, .9, 1.0, 1.4), (10.9, 0, 5.0, .85, 1.0, 1.4), (12.0, 0, 1.8, 1.15, 1.2, 1.4), (11.6, 0, -.1, 1.25, 1.0, 1.3), (10.4, 0, -1.2, .7, .5, .8)], (1, 0, .2)), .9).add(Line([(8.6, -2.6, -4.4), (10.0, 0, -3.6), (8.6, 2.6, -4.4)], [.5, .66, .5]), .9).add(Line([(8.2, -2.3, -5.9), (9.6, 0, -5.6), (8.2, 2.3, -5.9)], [.55, .72, .55]), .9)
    b.cut(Line([(7.4, -3.7, -6.1), (9.2, -2.0, -5.0), (10.4, 0, -4.7), (9.2, 2.0, -5.0), (7.4, 3.7, -6.1)], [.12, .26, .30, .26, .12]), .3).cut(Line([(9.4, 1.6, 15.5), (9.6, 2.3, 11.0), (9.9, 2.0, 8.2)], [.30, .26, .10]), .3).cut(Line([(5.0, -6.8, 1.0), (6.2, -5.8, -3.2), (5.4, -4.6, -7.5), (5.8, -3.0, -10.5)], [.14, .24, .22, .1]), .3)
    knot = np.array([8.6, -3.4, 12.6]); b.soften(.18)
    def grain(p):  # the wood runs down her face and round the eyes, as it does round a branch that was there
        k = np.minimum(np.hypot(np.abs(p[:, 1]) - 3.25, (p[:, 2] - 4.9) * 1.1), 6); d = np.linalg.norm(p - knot, axis=1); y = p[:, 1] + np.sign(p[:, 1]) * 1.3 * np.exp(-(k / 2.6) ** 2) + .55 * noise(p * [1, 1, .22], 2.6, 3); f = .13 * np.sin(y * 5.4) + .07 * np.sin(y * 12.1 + 1); w = np.exp(-(d / 2.4) ** 2); return f * (1 - w) * (p[:, 0] > 1) + w * (.17 * np.cos(d * 5.0) + .30 * np.exp(-(d / 1.5) ** 2)) + .05 * noise(p * [1, 1, .3], .8, 4)
    b.ripple(grain); q = worn(b.piece("face", WOOD, 13500, "Head", 1), .0055, .24, 1.5); m = q.v * 100; q.grain = 6; q.light = .45
    for s in (1, -1):
        shade(q, lambda v: 1 - .62 * np.exp(-(np.linalg.norm((v * 100 - [9.0, s * 3.2, 4.8]) * [.7, 1, 1.35], axis=1) / 1.9) ** 2))
    shade(q, lambda v: (.80 + .20 * smooth(noise(v * 100 * [1, 1, .3], 2.4, 9), -.4, .4)) * (.72 + .28 * smooth(v[:, 2], -.12, .02))); o.add(set_down(q, J)); o.skull = surface([q])
    for s in (1, -1):  # a light far in, like a lamp in a house one passes at night
        o.add(Piece("eye", *o.t.ball(J + np.array([7.4, s * 3.15, 4.75]) / 100, (.0055, .0072, .0046), 10, 7), LIGHT, "Head"))
    # A head cloth, as women wear in the orchard, tied under the chin.
    c = Block((-15, -14, -20), (17, 14, 23), .34); big = [(x, y, z, w + g, u + g * .7, dn + g) for (x, y, z, w, u, dn), g in zip(form[2:], (1.3, 1.3, 1.2, 1.3))]; c.add(Loft([(-3.4, 0, -13, 7.6, 5.0, 8.0), (-1.4, 0, -7, 7.2, 5.6, 8.4)] + big + [(-2.0, 0, 18.6, 2.2, 2.4, 3.0)], (1, 0, 0)), 1.2); c.ripple(lambda p: .42 * np.sin(6.5 * np.arctan2(p[:, 1], 4 - p[:, 2] * .9) + 1.6 * noise(p, 7, 5)) * smooth(-p[:, 0], -7, 3) + .28 * noise(p, 3.5, 6), 3.0); c.cut(Loft([(12.5, 0, -14, 5.4, 9.0, 4.6), (12.5, 0, -8, 6.0, 9, 6.2), (12.5, 0, 0, 7.0, 9, 7.4), (12.5, 0, 7, 6.9, 9, 5.6), (13.0, 0, 11.4, 4.6, 9, 3.4)], (1, 0, 0)), .5); inner = Block((-15, -14, -20), (17, 14, 23), .34); inner.d = c.d; c.cut(Ball((2.5, 0, 4.5), (6.0, 5.2, 10)), .5)
    for s in (1, -1):
        c.add(Line([(5.8, s * 6.6, -1.5), (6.0, s * 5.2, -7.5), (6.4, s * 2.0, -12.4), (6.8, 0, -13.0)], [1.0, 1.25, 1.1, 1.2]), 1.4).add(Loft([(7.4, s * .4, -13.2, 1.0, .8, .8), (8.0, s * 2.6, -15.2, 1.7, .6, .6), (8.4, s * 4.2, -18.6, 2.1, .45, .45)], (1, 0, 0)), .6)
    c.add(Ball((7.6, 0, -13.0), (1.5, 1.5, 1.35)), .5).ripple(lambda p: .10 * noise(p, 1.2, 7)); q = worn(c.piece("scarf", "graftmother_scarf", 5600, "Head", 1), .007, .34, 1.2); q.grain = 7; q.light = .4; q.keep = .8; o.add(set_down(q, J)); rng = np.random.default_rng(6); P, n = scatter(q, 160, rng, lambda c_, n_: (n_[:, 2] > -.4) & (c_[:, 2] > J[2] - .05)); dots = []
    keep = []
    for i, p in enumerate(P):
        if all(np.linalg.norm(p - P[j]) > .026 for j in keep):
            keep.append(i)
    for p, z in zip(P[keep], n[keep]):  # the pattern: small white crosses
        x = norm(np.cross(z, [.2, .1, 1.0])); y = np.cross(z, x)
        for a, b_ in ((x, y), (y, x)):
            dots.append(np.array([p + z * .0010 + a * .0052 * i + b_ * .0013 * j for i, j in ((-1, -1), (1, -1), (1, 1), (-1, 1))]))
    s = Piece("stitch", np.concatenate(dots), [[4 * i, 4 * i + 1, 4 * i + 2, 4 * i + 3] for i in range(len(dots))], LINEN, "Head"); fn = [np.cross(s.v[f[1]] - s.v[f[0]], s.v[f[2]] - s.v[f[0]]) for f in s.f]; nn = np.repeat(n[keep], 2, 0); s.f = [f if k @ z > 0 else f[::-1] for f, k, z in zip(s.f, fn, nn)]; s.paint = .5; o.add(s)
    # Thin grey hair that comes out under it.
    P, n = scatter(q, 60, rng, lambda c_, n_: (c_[:, 2] < J[2] - .05) & (c_[:, 0] < .02) & (np.abs(c_[:, 1]) > .03)); o.add(pelt("hair", "graftmother_hair", P, n, (-.1, 0, -1), (.05, .12), .006, .002, 5, "Head", .10, .6, 6, .10, 1.0, (.45, 1.0)))


# ---- roots ----

def roots(o):
    """She stands on nineteen roots. Half of them go with one leg, half with the other: when she steps, the ground lets go of them."""
    H = o.H; W = o.waist * 100; b = Block((-34, -58, -2), (34, 58, W + 8), .85); far = Block((-34, -58, -2), (34, 58, W + 8), 1.5); rng = np.random.default_rng(15); tips = []; o.lines = []
    for s, sd in ((1, "L"), (-1, "R")):
        h, k, f = H[f"upperleg01.{sd}"] * 100, H[f"lowerleg01.{sd}"] * 100, H[f"foot.{sd}"] * 100; leg = Line([h + [0, s * 1, 4], h * .5 + k * .5 + [0, s * 1, 0], k, k * .5 + f * .5, f + [0, 0, -2]], [9.0, 8.2, 6.8, 5.4, 4.8]); b.add(leg, 4); far.add(leg, 4)
        for t in (-68, -30, 4, 40, 80):  # her feet are roots as well
            d = np.array([math.cos(math.radians(t)), s * math.sin(math.radians(t)), 0]); L = rng.uniform(12, 16); y = f + d * L; y[1] = s * max(3.4, y[1] * s); toe = Line(smooth_line([np.append(f[:2], 7.5) + d * 1.5, np.append((f[:2] * .55 + y[:2] * .45), 4.4), np.append(y[:2], .9)], 5), np.linspace(3.2, .9, 11)); b.add(toe, 1.6); far.add(toe, 1.6)
        for i, a in enumerate(np.linspace(-108, 112, 10) + rng.normal(0, 4, 10)):
            t = math.radians(a); out = np.array([math.sin(t), s * math.cos(t), 0]); top = np.array([math.sin(t) * 15.5, s * (5.5 + 13.0 * max(0, math.cos(t))), W - 3 + rng.uniform(-3, 4)]); wide = np.array([17.5, 23.0, 0]) * rng.uniform(.82, 1.05); c = np.array([f[0] + 2.0, f[1] - s * .5, 0]); foot = c + out * wide; foot[1] = s * max(3.6, foot[1] * s); foot[0] = np.clip(foot[0], -20, 23); sway = rng.normal(0, 1.7, (3, 3)) * [1, 1, .3]; swirl = np.array([-out[1], out[0], 0]) * s * rng.uniform(1, 4)
            line = [top, top * .55 + foot * .45 + [0, s * 1.0, 0] + (0, 0, 66 - (top[2] * .55)) + sway[0], np.append((top * .28 + foot * .72)[:2], 36) + swirl + sway[1], np.append((top * .10 + foot * .82 + c * .08)[:2], 13) + swirl * .5 + sway[2] * .6, np.append(foot[:2], 2.0), np.append(foot[:2] + out[:2] * rng.uniform(4, 7), .3)]; line = np.array(line); line[:, 1] = s * np.maximum(line[:, 1] * s, 3.0); r = np.array([4.0, 3.5, 2.9, 2.5, 1.7, .7]) * rng.uniform(.82, 1.18); q = smooth_line(line, 6); q[:, 1] = s * np.maximum(q[:, 1] * s, 2.6); thick = np.interp(np.linspace(0, 1, len(q)), np.linspace(0, 1, 6), r); b.add(Line(q, thick), 1.5); far.add(Line(q[::3], np.maximum(1.5, thick[::3] + .3)), 1.5); o.lines.append((s, q)); tips.append(q[-1])
            if i % 2:  # a side root
                j = int(len(q) * rng.uniform(.42, .60)); p = q[j]; e = np.append(p[:2] + (out[:2] * rng.uniform(.3, 1) + np.array([-out[1], out[0]]) * rng.uniform(-1, 1)) * 9, .6); e[1] = s * max(4, e[1] * s); e[0] = np.clip(e[0], -21, 24); m = p * .45 + e * .55 + [0, 0, 5]; b.add(Line(smooth_line([p, m, e], 6), np.linspace(1.9, .45, 13)), 1.0)
    hips = Loft([(-.5, 0, W - 16, 15.5, 13.5, 13.0), (0, 0, W - 7, 17.5, 15.2, 14.6), (0, 0, W + 3, 16.8, 15.4, 15)], (1, 0, 0)); b.add(hips, 3).soften(.4); far.add(hips, 3).cut(Bar((0, 0, -4), (60, 70, 4.0)), .3); tree = cKDTree(np.concatenate([q for _, q in o.lines])); way = np.concatenate([norm(np.gradient(q, axis=0)) for _, q in o.lines])
    def bark(p):
        i = tree.query(p)[1]; d = way[i]; h = (p * d).sum(1); r = p - d * h[:, None]; return furrows(p, 3.6, 51, long=3.8, deep=.95, wide=.13) * smooth(p[:, 2], 1, 9) + .16 * noise(np.column_stack([r[:, 0] + r[:, 2] * .5, r[:, 1], h * .15]), 1.0, 52)
    b.ripple(bark, 3).cut(Bar((0, 0, -4), (60, 70, 4.0)), .3); q = b.piece("roots", BARK, 23000, even=1); q.grain = 3.2; q.keep = .9; q.light = .3; q.span = .08; worn(q, .012, .26, 1.2); shade(q, lambda v: (.55 + .45 * smooth(v[:, 2], .0, .45)) * (.75 + .25 * smooth(noise(v * 100, 8, 53), -.4, .4))); stepping(o, q); o.both = surface([o.bark, q]); q.paint = .5; plain = far.piece("farroots", BARK, 7000, even=1); plain.grain = 3.2; plain.light = .3; plain.keep = 4; plain.after = 1; worn(plain, .02, .30, 1.2); shade(plain, lambda v: .50 + .40 * smooth(v[:, 2], .0, .45)); stepping(o, plain); o.add(plain, q, grown_over(q, lambda c, n: (n[:, 2] > -.1) & (noise(c * 100, 7, 54) + .6 * (1 - c[:, 2] / .5) * n[:, 2] > .42), "graftmother_moss", .003, "moss", .3))
    for s, l in o.lines:  # hair roots
        for j in rng.integers(len(l) // 3, len(l) - 3, 3):
            p = l[j]; d = np.append(rng.normal(0, 1, 2), 0) + [0, s * .6, 0]; e = p + d * 6 + [0, 0, -min(p[2] - .5, 14)]; e[1] = s * max(2.5, e[1] * s); e[0] = np.clip(e[0], -21, 24); w = rod("hairroot", smooth_line(np.array([p, p * .5 + e * .5 + [0, 0, 2.5], e]) / 100, 4), np.linspace(.0062, .0014, 9), 4, BARK, "body"); w.light = .4; stepping(o, w); o.add(w)


def stepping(o, q):
    """Weights of the roots: the top goes with the hips, then with thigh, shin and foot of their own side."""
    H, B = o.H, person.B; z = q.v[:, 2]; hip, knee = H["upperleg01.L"][2], H["lowerleg01.L"][2]; a = smooth(hip + .04 - z, 0, .24); b = smooth(knee + .07 - z, 0, .15); c = smooth(.15 - z, 0, .08); left = smooth(q.v[:, 1], -.018, .018); w = np.zeros((len(z), len(person.ALL))); w[:, B["Pelvis"]] = 1 - a
    for k, sd in ((left, "L"), (1 - left, "R")):
        w[:, B["Leg" + sd]] = a * (1 - b) * k; w[:, B["Shin" + sd]] = a * b * (1 - c) * k; w[:, B["Foot" + sd]] = a * b * c * k
    q.bones = w; return q


# ---- cloth, names, hands ----

def strip(root, out, side, long, wide, mat, seed, name="cloth", folds=1.0, rows=25, cols=15, jag=.12, flare=.1, rounded=0.0):
    """A cloth that hangs from two points, folded, with a worn hem, both sides drawn. `root`: middle of its upper edge."""
    r = np.random.default_rng(seed); u, w = np.meshgrid(np.linspace(-1, 1, cols), np.linspace(0, 1, rows)); a, b, c = r.uniform(0, TAU, 3); z = w * long * (1 - jag * w * np.interp(u, np.linspace(-1, 1, 9), r.random(9))) * (1 - rounded * w * u ** 4); half = wide * .5 * (1 + flare * w); wave = folds * wide * (.055 * np.sin(u * 5.2 + a) + .035 * np.sin(u * 11 + b)) * (.25 + .75 * w) + .010 * np.sin(w * 5 + c) * w - .16 * wide * u ** 2 * (1 - .4 * w)
    g = (np.asarray(root) + np.asarray(side) * (u * half)[..., None] + np.asarray(out) * wave[..., None] - UP * z[..., None]).reshape(-1, 3); q = [[i * cols + j, i * cols + j + 1, i * cols + cols + 1 + j, i * cols + cols + j] for i in range(rows - 1) for j in range(cols - 1)]; n = normals(g, q); m = len(g)
    if (n @ np.asarray(out)).sum() < 0:
        q = [x[::-1] for x in q]; n = -n
    e = [(i, i + 1) for i in range((rows - 1) * cols, rows * cols - 1)] + [(i, i + 1) for i in range(cols - 1)] + [(i * cols, i * cols + cols) for i in range(rows - 1)] + [(i * cols + cols - 1, i * cols + 2 * cols - 1) for i in range(rows - 1)]; uv = np.stack([u * half * 100, z * 100], -1).reshape(-1, 2); p = pinned(Piece(name, np.concatenate([g + n * .0018, g - n * .0018]), q + [[i + m for i in x[::-1]] for x in q] + [[a_, b_, b_ + m, a_ + m] for a_, b_ in e], mat, "Pelvis"), np.tile(uv, (2, 1))); p.tone = np.tile(np.clip((.72 + .28 * (1 - w ** 2)) * (.84 + .16 * np.sin(u * 5.2 + a)), 0, 1).ravel(), 2); p.light = .4; return p


def apron(o):
    """Linen over the roots, in two lengths, with a pocket full of names that have no tree yet."""
    B = person.B; a, top, mid = o.hang("Pelvis", (18, 0, 6), 40, 3.5, (1, 0, 0), 14); b, _, end = o.below(a, 28, 3.5, 14)
    def two(q):
        k = smooth(mid[2] + .045 - q.v[:, 2], 0, .09); q.bones = np.zeros((len(q.v), len(person.ALL))); q.bones[:, B[a]] = 1 - k; q.bones[:, B[b]] = k; return q
    o.add(two(strip(top + [0, 0, .012], [1, 0, 0], [0, 1, 0], .69, .31, LINEN, 4, "apron", 1.0, 37, 19, .07, -.10, .24))); pocket = two(strip(top + [.012, .012, -.135], [1, 0, 0], [0, 1, 0], .155, .19, LINEN, 9, "pocket", .5, 11, 15, .02, -.05)); pocket.tone = pocket.tone * .86; o.add(pocket)
    for k, (y, z, t) in enumerate(((-.062, .020, -.10), (-.030, .034, .05), (.004, .026, -.04), (.036, .038, .09), (.064, .022, .16))):
        for q in tag(o, top + [.007, .012 + y, -.135 + z + .022], a, (.034, .085), 50 + k)[:2]:
            c = top + [.007, .012 + y, -.17]; R = turn([1, 0, 0], math.degrees(t)); q.v = (q.v - c) @ R + c; q.follow = a; o.add(q)
    o.add(rod("hem", top + np.stack([.004 - .16 * .31 * np.linspace(-1, 1, 15) ** 2, np.linspace(-.158, .158, 15), np.full(15, .010)], 1), .0055, 6, "graftmother_cord", a)); W = o.waist
    # The belt it is tied to goes twice round the trunk.
    g = np.linspace(0, 2 * TAU, 97); ring = []
    for t in g:
        d = np.array([math.cos(t), math.sin(t), 0]); far = .15; p = np.array([0, 0, W - .022])
        for _ in range(12):  # outwards through roots and bark, and no further than her arms
            p, n = self_hit(o.both, p * 100 + d * .1, d)
            if p is None or p @ d > .235:
                break
            far = max(far, p @ d)
        ring.append(d * far + UP * (W - .022))
    ring = np.array(ring); far = np.hypot(ring[:, 0], ring[:, 1])
    for _ in range(3):
        far = np.maximum(far, .5 * far + .25 * (np.roll(far, 1) + np.roll(far, -1)))
    ring = np.stack([np.cos(g) * (far + .006), np.sin(g) * (far + .006), W - .040 + .036 * g / g[-1] + .004 * np.sin(g * 1.5)], 1); belt = beam("belt", ring, .046, .009, ring * [1, 1, 0], "graftmother_scarf", "Pelvis", .3, .9, per=1); o.add(belt); k = ring[8] * [1.04, 1.04, 1]; face_ = norm(k * [1, 1, 0]); side = np.cross(UP, face_)
    o.add(Piece("beltknot", *o.t.ball(k, (.026, .022, .026), 12, 8), "graftmother_scarf", "Pelvis"))
    for j, (l, y) in enumerate(((.30, -.018), (.24, .020))):
        q = strip(k + side * y + face_ * .012 - UP * .010, face_, side, l, .055, "graftmother_scarf", 12 + j, "beltend", 1.0, 11, 7, .2, .5); w = smooth(k[2] - .02 - q.v[:, 2], 0, .16) * .9; q.bones = np.zeros((len(q.v), len(person.ALL))); q.bones[:, B["Pelvis"]] = 1 - w; q.bones[:, B["LegL"]] = w; o.add(q)


def details(o):
    H = o.H; rng = np.random.default_rng(33)
    # Names nailed to the bark.
    for k, (a, z, s) in enumerate(((52, 137, .9), (-58, 131, 1.0), (-38, 112, .85), (74, 121, 1.0), (118, 139, .9), (-112, 137, 1.0), (150, 124, .9), (-150, 127, 1.0), (180, 114, .9), (-82, 114, .9))):
        t = math.radians(a); p, n = self_hit(o.tree, (60 * math.cos(t), 60 * math.sin(t), z), (-math.cos(t), -math.sin(t), 0))
        if p is None or np.hypot(p[0], p[1]) > .32:
            continue
        out = norm(np.array([math.cos(t), math.sin(t), 0]) * .6 + n * [.4, .4, 0]); q = tag(o, p + out * .010 + [0, 0, .022], "Chest", (.036 * s, .080 * s), 70 + k, out); R = turn(out, rng.uniform(-14, 14))
        for x in q[:2]:
            x.v = (x.v - p) @ R + p; o.add(type(o).only(o, x, "torso"))
        o.add(studs(np.array([p + out * .015 - [0, 0, .006]]), out[None], .0042, "graftmother_iron", "Chest"))
    # Shelves of fungus on the side that never dries.
    for z, a, r in ((121, -128, 5.0), (127, -122, 3.8), (116, -136, 3.4), (150, 132, 3.6)):
        t = math.radians(a); p, n = self_hit(o.tree, (60 * math.cos(t), 60 * math.sin(t), z), (-math.cos(t), -math.sin(t), 0))
        if p is None:
            continue
        b = Block((-3, -7, -3), (9, 7, 3), .3); b.add(Ball((0, 0, 0), (r, r * 1.15, 1.25)), .3).cut(Ball((0, 0, -1.6), (r * .95, r * 1.1, 1.2)), .4).ripple(lambda v: .12 * np.sin(np.hypot(v[:, 0], v[:, 1]) * 4.2) * (v[:, 2] > 0)); q = worn(b.piece("fungus", "graftmother_tag", 700, "Chest", 1), .006, .4); q.tone = q.tone * np.clip(.35 + .65 * smooth(np.hypot(q.v[:, 0], q.v[:, 1]), .01, r / 100), 0, 1); x = norm(np.array([math.cos(t), math.sin(t), 0])); o.add(set_down(q, p - x * .008, np.stack([x, np.cross(UP, x), UP])))
    # A nest in the crook of her shoulder. Nobody has come back to it yet.
    p, n = self_hit(o.tree, (-7, 15, 190), (0, 0, -1)); p = p + [0, 0, .012]; q = []
    for k in range(120):
        a, r, h = rng.uniform(0, TAU), rng.uniform(.040, .068), rng.uniform(-.012, .022); c = p + [r * math.cos(a), r * math.sin(a), h + (r - .04) * .5]; d = np.array([-math.sin(a), math.cos(a), rng.normal(0, .22)]) + rng.normal(0, .25, 3); L = rng.uniform(.03, .065); q.append(rod("straw", [c - norm(d) * L, c + [0, 0, .003], c + norm(d) * L - np.array([math.cos(a), math.sin(a), 0]) * .008], [.0012, .0020, .0010], 4, "graftmother_ash", "Chest"))
    nest = join("nest", [(x.v, x.f) for x in q], "graftmother_ash", "Chest"); nest.uv = [u for x in q for u in x.uv]; nest.tone = np.repeat(rng.uniform(.5, 1, len(q)), [len(x.v) for x in q]); nest.paint = .5; o.add(nest); g = np.linspace(0, TAU, 17); bowl = rod("bowl", p + np.stack([.052 * np.cos(g), .052 * np.sin(g), 0 * g + .002], 1), .019, 7, "graftmother_inner", "Chest", False); o.add(bowl)
    for a, r in ((.3, .017), (2.4, .018), (4.5, .016)):
        o.add(Piece("egg", *o.t.ball(p + [r * math.cos(a), r * math.sin(a), .010], (.0105, .0130, .0100), 10, 7), "graftmother_egg", "Chest"))
    # Arms: bandages where something was set in, and young shoots that took.
    for sd, u, follow, seed, r in (("L", .42, "ArmL", 3, .060), ("R", .52, "ArmR", 4, .058)):
        a, b = H[f"upperarm01.{sd}"], H[f"lowerarm01.{sd}"]; d = norm(b - a); c = a + (b - a) * u; o.add(bandage(o, [c - d * .035, c + d * .035], r, seed, follow, 4)); s = 1 if sd == "L" else -1; root = c + norm(np.array([.2, s, .5])) * r * .9; lines, tips = bough(root, (.15, s * .8, .9), .15, .0085, np.random.default_rng(seed + 8), 1, .3, .2, 3); o.add(wooden(o, "graft", lines, "graftmother_cherry", follow)); o.add(leafage("graftleaf", "graftmother_willow" if s > 0 else "graftmother_maple", [t[0] for t in tips] * 2, [t[1] for t in tips] * 2, (.035, .055), 5, follow, "oval" if s > 0 else "maple", .5, 3))
    for sd, u, r in (("L", .30, .046), ("R", .78, .036)):
        a, b = H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; d = norm(b - a); c = a + (b - a) * u; o.add(bandage(o, [c - d * .030, c + d * .030], r, 9, ("Fore" if u < .5 else "Wrist") + sd, 4))
    # The hand that holds the hook is still a hand. The other has grown out.
    for h in hands(o, WOOD, .0050, 1.88, .7):
        worn(h, .006, .30, 1.2); shade(h, lambda v: .70 + .30 * smooth(noise(v * 100, 2.5, 8), -.4, .4)); h.grain = 6; h.light = .4; o.add(h)
    lines = []; wrist = H["wrist.L"]
    for i in range(1, 6):
        a, b = o.h.head[f"finger{i}-3.L"], o.h.tail[f"finger{i}-3.L"]; d = norm(b - a); r = np.random.default_rng(i + 40); L = (.10 if i == 1 else .15 + .02 * (i == 3)) * r.uniform(.9, 1.1); q = [a - d * .004]; e = d
        for k in range(5):
            q.append(q[-1] + e * L / 5); e = norm(e + r.normal(0, .20, 3) + [0, 0, -.06])
        q = np.array(q); lines.append((q, np.array([.0092, .0080, .0062, .0050, .0036, .0010]))); s = norm(np.cross(d, [0, 0, 1.0])) * r.choice([-1, 1]); lines.append((np.array([q[2], q[2] + (d + s * .8) * .022, q[2] + (d * 1.2 + s) * .040]), np.array([.0042, .0030, .0008])))
    q = wooden(o, "twigs", lines, WOOD, "HandL", (7, 6, 5)); q.tone = np.full(len(q.v), .82); o.add(q); o.add(leafage("bud", "graftmother_willow", [l[-1] for l, _ in lines[1::2]], [l[-1] - l[-2] for l, _ in lines[1::2]], (.020, .028), 5, "HandL", "oval", .2))


STEPS = [trunk, roots, seedling, face, crown, apron, details]


def make(_):
    o = Colossus(1.82, .8, 1.0, 24, (32, 33, 23), gender=0, age=.6, muscle=.5, weight=.40, height=.5, ideal=.4)
    for step in STEPS:
        step(o)
    return o.done()
