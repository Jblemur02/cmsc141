"""The Keeper of Fares: he became the balance he weighs with. The beam lies across his shoulders, one pan holds every coin he ever took, the other one stone, and it does not sink. He has paid himself already: two coins are tied over his eyes."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, collar, lay, surface, tear as rip, torso_only
from mathutils import Vector
from person import finer

LOOK, SHARES = "KeeperOfFares", GIANT
FABRIC.update({
    "keeperoffares_coat": ("Cloth", (.020, .118, .118), 1, 0, 1), "keeperoffares_lining": ("Cloth", (.20, .035, .030), 1, 0, 1), "keeperoffares_shirt": ("Cloth", (.62, .54, .42), 1, 0, 1), "keeperoffares_trousers": ("Cloth", (.090, .082, .078), 1, 0, 1), "keeperoffares_braid": ("Rope", (1.75, 1.35, .72), .9, .25, .6), "keeperoffares_sash": ("Cloth", (.26, .055, .036), 1, 0, 1),
    "keeperoffares_gold": ("Plain", (1.02, .68, .25), .62, 1, .1), "keeperoffares_coin": ("Plain", (.66, .43, .19), .74, .95, .1), "keeperoffares_copper": ("Bronze", (.95, .80, .66), .95, .85, .2), "keeperoffares_green": ("Bronze", (.55, .92, .80), 1.15, .5, .3), "keeperoffares_patina": ("Bronze", (.62, .74, .60), 1.05, .7, .2), "keeperoffares_iron": ("Plain", (.14, .14, .14), .95, .9, .3),
    "keeperoffares_skin": ("Plain", (.70, .50, .385), .98, 0, .5), "keeperoffares_flush": ("Plain", (.62, .335, .255), .95, 0, .5), "keeperoffares_palm": ("Plain", (.82, .60, .47), .95, 0, .5), "keeperoffares_scar": ("Plain", (.42, .22, .16), .9, 0, .4), "keeperoffares_hair": ("Hair", (1.18, 1.10, .94), 1.0, 0, 1), "keeperoffares_nail": ("Plain", (.55, .42, .30), .6, 0, 0),
    "keeperoffares_lacquer": ("Plain", (.040, .044, .050), .52, .1, .2), "keeperoffares_oak": ("Timber", (1.9, 1.55, 1.25), .85, 0, .5), "keeperoffares_leather": ("Hide", (.21, .115, .060), .85, 0, .4), "keeperoffares_stone": ("Rock", (1.15, 1.20, 1.22), .75, 0, .4), "keeperoffares_ticket": ("Paper", (1.15, 1.0, .72), 1, 0, 1), "keeperoffares_ink": ("Plain", (.03, .025, .03), .8, 0, .2),
})
COAT, GOLD, COIN, COPPER, OAK, SKIN, HAIR, BRAID = "keeperoffares_coat", "keeperoffares_gold", "keeperoffares_coin", "keeperoffares_copper", "keeperoffares_oak", "keeperoffares_skin", "keeperoffares_hair", "keeperoffares_braid"
HAND = 1.34  # how much his hands have grown with the taking
BEAM = np.array([-15.0, 0, 146.5])  # middle of the beam, centimetres


def make(_):
    o = Colossus(1.62, .35, .35, 8, (32, 30, 26), gender=1, age=.6, muscle=.80, weight=1.0, height=.4, ideal=.2, details={"torso/torso-scale-horiz-incr": 1.0, "torso/torso-scale-depth-incr": 1.0, "hands/*-hand-scale-incr": 1.0, "hands/*-hand-fingers-diameter-incr": 1.0, "stomach/stomach-pregnant-incr": 1.15, "stomach/stomach-tone-decr": .8, "neck/neck-double-incr": 1.0})
    # The four fingers of each hand are one lid: modelled half open, they close into the palm and stretch out from there.
    o.lids((-1.3, 0, -12.1), "HandL", "HandR", axis=(0, 1, 0), turn=-22, shut=58)
    clothes(o); palms(o); head(o); hat(o); balance(o); hanging(o); return o.done()


# ---- coins ----

def coin(at, out, r, seed=0, fine=1, thick=.10):
    """A coin with a square hole: points and faces. `at` is its middle, `out` the way it lies."""
    n = 16 if fine > 1 else 12 if fine else 8; rng = np.random.default_rng(seed); z = norm(np.asarray(out, float)); x = norm(np.cross(z, rng.normal(0, 1, 3))); y = np.cross(z, x); a = np.arange(n) / n * TAU; c = np.stack([np.cos(a), np.sin(a)], 1); q = c / np.abs(c @ turn([0, 0, 1], 45)[:2, :2]).max(1)[:, None] if n % 4 == 0 else c
    rings = [(c, 1, -thick), (c, 1, thick), (c, .84, thick), (c, .82, thick * .45), (q, .36, thick * .45), (q, .34, thick), (q, .23, thick), (q, .23, -thick)] if fine > 1 else [(c, 1, -thick), (c, 1, thick), (c, .80, thick * .6), (q, .30, thick * .6), (q, .26, -thick)] if fine else [(c, 1, -thick), (c, 1, thick), (q, .26, thick), (q, .26, -thick)]
    V = np.concatenate([np.asarray(at, float) + (k[:, :1] * x + k[:, 1:] * y) * r * s + z * r * h for k, s, h in rings]); m = len(rings); F = [[i * n + j, i * n + (j + 1) % n, ((i + 1) % m) * n + (j + 1) % n, ((i + 1) % m) * n + j] for i in range(m) for j in range(n)]; return V, F


def strung(line, r, mat, follow, seed=0, step=None, name="coins", out=None, fine=0):
    """Coins on a string. With `out`, the way they face, they lie over each other like scales, otherwise they hang on it edge to edge."""
    L = smooth_line(line, 12); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))]; n = max(3, int(s[-1] / (step or r * .85))); g = np.linspace(0, s[-1], n); P = np.stack([np.interp(g, s, L[:, k]) for k in range(3)], 1); d = norm(np.gradient(P, axis=0)); rng = np.random.default_rng(seed); O = out(P) if callable(out) else None; way = norm(O - d * (O * d).sum(1, keepdims=True)) + d * .42 if O is not None else d; way = norm(way + rng.normal(0, .09 if O is not None else .22, way.shape)); q = join(name, [coin(p, w, r * rng.uniform(.90, 1.08), int(rng.integers(1 << 30)), fine, .10) for p, w in zip(P, way)], mat, follow); q.tone = np.repeat(rng.uniform(.55, 1.0, n), len(q.v) // n); q.grain = 9; q.keep = 1.0; return [q, rod("string", L[::3], .0022, 3, "keeperoffares_sash", follow)]


# ---- what he wears ----

def ringed(o, p, side, start, end):
    """A wide sleeve turns ring by ring with the arm inside it. By the nearest skin its lower edge would stay behind and tear off the hem."""
    import person
    n = 30; s = np.repeat(np.linspace(start, end, n), len(p.v) // n); w = np.zeros((len(p.v), len(person.ALL))); b = lambda k: person.B[k + side]
    up = smooth(s, .0, .34); e = smooth(s, .80, 1.0); f = smooth(s, 1.0, 1.22); w[:, b("Shoulder")] = 1 - up; w[:, b("Arm")] = up * (1 - e); w[:, b("Elbow")] = up * e * (1 - f); w[:, b("Fore")] = up * e * f; p.bones = w; return w


def flaps(o, p):
    """The skirts of the coat go with the thigh under them nearly all the way, or it would come through the cloth at every long step."""
    import person
    H = o.H; hip, knee = H["upperleg01.L"][2], H["lowerleg01.L"][2]; z, y = p.v[:, 2], p.v[:, 1]; go = smooth(hip + .07 - z, 0, .24) * .93; left = smooth(y, -.10, .10); shin = smooth(knee + .03 - z, 0, .30) * .4; w = np.zeros((len(p.v), len(person.ALL))); w[:, person.B["Pelvis"]] = 1 - go
    for a, m in (("L", left), ("R", 1 - left)):
        w[:, person.B["Leg" + a]] = go * m * (1 - shin); w[:, person.B["Shin" + a]] = go * m * shin
    p.bones = w; return p


def under_it(o, legs, low):
    """What the coat covers of the trousers lies closer to the leg."""
    v = legs.v; H = o.H; round_ = np.abs(np.degrees(np.arctan2(v[:, 1], v[:, 0]))); by = .020 * smooth(round_, 50, 76) * smooth(v[:, 2], low + .01, low + .09) * smooth(o.waist - .02 - v[:, 2], 0, .06)
    for sd, s in (("L", 1), ("R", -1)):
        a, b = H[f"upperleg01.{sd}"], H[f"lowerleg01.{sd}"]; k = np.clip((v[:, 2] - b[2]) / (a[2] - b[2]), 0, 1)[:, None]; d = (v - (b + (a - b) * k)) * [1, 1, 0]; far = np.linalg.norm(d, axis=1); one = v[:, 1] * s > 0; v[one] -= (d / np.maximum(far, 1e-6)[:, None] * np.minimum(by, far * .3)[:, None])[one]


def clothes(o):
    """A ferry officer's coat that no longer closes, over a shirt stretched by fifty years of dinners."""
    H, t = o.H, o.t; add = o.add; W = o.waist; S = H["upperarm01.L"]; K = H["lowerleg01.L"][2]; rng = np.random.default_rng(3)
    legs = o.trousers("keeperoffares_trousers", 1.40, .040, expand=.06, keep=.32); shirt = o.top("keeperoffares_shirt", 1.92, .012, .016, keep=.42); o.cross("keeperoffares_shirt", .030, .005, .08); body = [torso_only(t, shirt.v)]
    # The coat, cut open in front where it would never meet over him.
    edge = lambda z: np.interp(z, [W - .05, W + .04, W + .16, S[2] - .06, S[2] + .02, S[2] + .06], [.150, .162, .170, .120, .088, .080]); coat = t.top(COAT, W - .015, 1.10, loose=.034, arm=.030, expand=.05, neck=.0, frames=34, keep=.5); whole = surface([Piece("coat", coat.v.copy(), [list(q) for q in coat.f], COAT)]); front = lambda c, n: (c[:, 0] > .0) & (np.abs(c[:, 1]) < edge(c[:, 2])); c = np.array([coat.v[q].mean(0) for q in coat.f]); keep = ~front(c, None); coat.uv = [u for u, k in zip(coat.uv, keep) if k] if coat.uv is not None else None; coat.f = [q for q, k in zip(coat.f, keep) if k]; jacket = tidy(coat) if coat.uv is None else coat; add(jacket); worn(jacket, .02, .6, .5); mid = np.array([0, 0, W + .2]); jacket.keep = .34
    c = np.array([jacket.v[q].mean(0) for q in jacket.f]); short = np.ones(len(jacket.f), bool)
    for sd in "LR":  # its own sleeves end well inside the wide ones, whose elbow they would come through
        a, b = H[f"upperarm01.{sd}"], H[f"lowerarm01.{sd}"]; short &= ~((((c - a) @ (b - a)) / ((b - a) @ (b - a)) > .46) & (np.abs(c[:, 1]) > S[1]))
    jacket.f = [q for q, k in zip(jacket.f, short) if k]; jacket.uv = [u for u, k in zip(jacket.uv, short) if k] if jacket.uv is not None else None
    under = np.array([shirt.v[q].mean(0) for q in shirt.f]); hidden = (np.abs(under[:, 1]) < S[1] + .12) & (under[:, 2] > W - .03) & ((under[:, 0] < 0) | (np.abs(under[:, 1]) > edge(under[:, 2]) + np.interp(under[:, 2], [S[2] - .06, S[2]], [.035, .008]))); shirt.f = [q for q, k in zip(shirt.f, hidden) if not k]; shirt.uv = None; tidy(shirt)  # what the coat covers must not push through it
    def at(y, z, x=1.0):
        h = whole.ray_cast(Vector((x, y, z)), Vector((-1, 0, 0))); return np.array(h[0]) if h[0] is not None else np.array([.1, y, z])
    low = K - .045; skirt = t.skirt(COAT, W + .015, low, 1.46, 84, 13, .050, expand=.02, frames=34, clouds=[torso_only(t, jacket.v), legs.v], keep=.5, bend=2.0, rows=34, cols=130); rip(skirt, .30, low - .01, low + .06, 5); shade(skirt, lambda v: .60 + .40 * smooth(v[:, 2], low, low + .25)); add(skirt); flaps(o, skirt); under_it(o, legs, low); o.jacket, o.skirt_ = jacket, skirt
    # Broad gold braid on every edge of it, and two rows on the skirt.
    G = skirt.v[:130 * 34].reshape(34, 130, 3); out = lambda q: norm(q * [1, 1, 0] - [0, 0, 0])
    for q in (G[:, 0], G[:, -1]):
        q = q[1:-1]; add(flaps(o, beam("braid", q[::2] + out(q[::2]) * .004, .026, .006, out(q[::2]), BRAID, "skirt", .3, per=1)))
    for r, w in ((31, .024), (28, .010)):
        q = G[r][::3]; add(flaps(o, beam("braid", q + out(q) * .005, w, .005, out(q), BRAID, "skirt", .3, per=1)))
    n0 = H["neck01"]; half = [at(edge(z), z) for z in np.linspace(W - .008, S[2] + .035, 11)]; up_ = [[.012, .083, n0[2] - .004], [-.050, .074, n0[2] + .006], [-.092, .034, n0[2] + .008]]; line = np.array(half + up_ + [[-.100, 0, n0[2] + .008]] + [[x, -y, z] for x, y, z in up_[::-1]] + [q * [1, -1, 1] for q in half[::-1]]); add(o.only(lay("braid", line, whole, .034, BRAID, "body", .007, .003, away=mid, count=74), "torso")); add(o.only(lay("braid", line * [1, 1, 1] + np.sign(line[:, 1:2]) * [0, .030, 0], whole, .008, BRAID, "body", .006, .003, away=mid, count=74), "torso"))
    for i in range(5):  # buttons that will not see their holes again, and the cords that bridge the belly
        z = W + .055 + .050 * i
        for g in (1, -1):
            q = at(g * (edge(z) + .042), z); n = norm(q - [0, 0, z] + [.05, 0, 0]); add(o.only(join("button", [coin(q + n * .006, n, .0165, i, 2, .14)], GOLD, "body"), "torso"))
        if i in (1, 3):
            y = np.linspace(-edge(z) - .010, edge(z) + .010, 17); both = surface([shirt, jacket]); q = []
            for k in y:
                h = both.ray_cast(Vector((1, k, z - .020 * math.cos(k / y[-1] * math.pi / 2))), Vector((-1, 0, 0))); q.append(np.array(h[0]) + [.010, 0, 0])
            add(o.only(rod("frog", smooth_line(np.array(q)[::2], 3), .0062, 6, BRAID, "body", ridge=.12), "torso"))
    # Nothing under the wide sleeves between shoulder and fore arm: it would show at the elbow whenever he bends it.
    c = np.array([shirt.v[q].mean(0) for q in shirt.f]); gone = np.zeros(len(c), bool)
    for sd in "LR":
        a, b, w = H[f"upperarm01.{sd}"], H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; up, fore = (((c - p) @ (q - p)) / ((q - p) @ (q - p)) for p, q in ((a, b), (b, w))); gone |= (up > .30) & (fore < .30) & (c[:, 1] * a[1] > S[1] * abs(a[1]))
    shirt.f = [q for q, k in zip(shirt.f, gone) if not k]; tidy(shirt)
    # Sleeves that end above the wrist, turned back and braided.
    for sd, side in zip(o.sleeves(COAT, 1.52, .115, .10, None, .006, keep=.5), "LR"):
        o.hidden.append((o.arm > .30) & (o.arm < 1.28)); turn = ringed(o, sd, side, .16, 1.52); q = sd.v.reshape(30, 44, 3); e = q[-1]; c = e.mean(0)
        for r, w in ((28, .024), (25, .009)):
            k = q[r][list(range(0, 44, 2)) + [0]]; m = k[:-1].mean(0); b = beam("braid", k + norm(k - m) * .005, w, .006, norm(k - m), BRAID, "body", .3, per=1); b.bones = np.tile(turn[r * 44], (len(b.v), 1)); add(b)
    for sd, s in (("L", 1), ("R", -1)):  # shoulder boards, so that everybody can see who asks
        A = H[f"upperarm01.{sd}"]; y = bell(A + [-.004, -s * .015, .002], [0, s, 0], [0, -.42 * s, 1.0], [(.020, .096), (.070, .090), (.112, .062), (.132, .018)], -62, 62, .85, 24, 10); q = forged(y, "board", COAT, "Shoulder" + sd, BRAID, .0070, "tblr", 0, .006, .8, 5); add(q); w = np.linspace(-1, 1, 13)
        for i in range(13):
            e = y.on(np.array([.5 + .47 * w[i]]), np.array([.995]), .004)[0]; add(rod("fringe", [e, e + [0, s * .010, -.020], e + [0, s * .011, -.052]], [.0065, .0068, .0056], 5, BRAID, "Shoulder" + sd, keep=.8))
        m = y.on(np.array([.5]), np.array([.42]), .0)[0]; hit = surface(q if isinstance(q, list) else [q]).ray_cast(Vector(m + [0, 0, .12]), Vector((0, 0, -1))); n = np.array(hit[1]) * (1 if hit[1][2] > 0 else -1); add(join("badge", [coin(np.array(hit[0]) + n * .0035, n, .027, 7, 2, .12)], GOLD, "Shoulder" + sd))
    # A sash as wide as a door, a girdle of rope, and for its buckle the token of the turnstile.
    around = [skirt.v[skirt.v[:, 2] > W - .10], torso_only(t, jacket.v)[torso_only(t, jacket.v)[:, 2] < W + .08], body[0][body[0][:, 2] < W + .08], legs.v[legs.v[:, 2] > W - .10]]; R = Round(t, around, [0, 0, 0], UP, np.linspace(W - .085, W + .07, 9), ease=3, reach=.40); o.gird = R
    u = plate(R, -180, 180, W + .060, W - .070, lambda a, v: .006 + .006 * np.sin(math.pi * v) + .0022 * np.sin(v * 21 + np.radians(a) * 2), 80, 14); add(u.shell("sash", "keeperoffares_sash", .008, "Pelvis", .7, 3)); a = np.linspace(-math.pi, math.pi, 73)
    for z in (W + .030, W - .034):
        add(rod("girdle", R.point(a, np.full(73, z), .020), .0095, 8, BRAID, "Pelvis", False, 1.0, .14))
    c = R.point(np.array([0.0]), np.array([W - .002]), .030)[0]; add(join("token", [coin(c, (1, 0, .02), .068, 0, 2, .10)], GOLD, "Pelvis")); o.token = c
    for k in range(4):  # signs on the token
        q = c + [.007, .040 * math.cos(k * math.pi / 2), .040 * math.sin(k * math.pi / 2)]; add(*[rod("sign", [q + [0, y0, z0], q + [0, y1, z1]], .0026, 4, "keeperoffares_iron", "Pelvis") for y0, z0, y1, z1 in ((-.009, .006, .009, .006), (0, .011, 0, -.010), (-.007, -.004, .007, -.007 + .004 * (k % 2)))])
    for b in o.t.boots("blackleather", "rubber", .50, .012, .012):
        b.light = .3; add(b)
    for sd in "LR":  # puttees up to the knee
        k, f = H[f"lowerleg01.{sd}"], H[f"foot.{sd}"]; L = np.linalg.norm(f - k); rd = o.limb(f"lowerleg01.{sd}", f"foot.{sd}", np.linspace(.0, .8, 11), [legs.v, o.skin], reach=.12, ease=3)
        for i in range(6):
            a = np.linspace(-math.pi, math.pi, 25); z = (.20 + .075 * i) * L + .012 * np.sin(a + i); q = rd.point(a, z, .008); add(beam("puttee", q, .040, .006, norm(q - (rd.at + rd.z * (.20 + .075 * i) * L)), "keeperoffares_shirt", "Shin" + sd, .35, per=1))
    # Coins on strings across his chest, from every line he ever ran.
    tree = surface([shirt, jacket])
    for i, (y0, z0, y1, z1) in enumerate(((.115, S[2] + .020, -.130, W + .115), (.135, S[2] + .005, -.150, W + .080))):
        g = []
        for k in np.linspace(0, 1, 9):
            y, z = y0 + (y1 - y0) * k, z0 + (z1 - z0) * k - .025 * math.sin(math.pi * k); h = tree.ray_cast(Vector((1, y, z)), Vector((-1, 0, 0))); g.append(np.array(h[0]) + [.018, 0, 0])
        for q in strung(np.array(g) - [.006, 0, 0], .0235, COIN, "Chest", 60 + i, None, "coins", lambda q: q - [0, 0, W + .15] + [.12, 0, 0], 1):
            add(q)


# ---- the hands ----

def palms(o):
    """Hands larger than his head. In each palm is the mark of the coin, worn into it by all the others."""
    H = o.H; add = o.add; h = o.h
    for p in hands(o, SKIN, .0015, 1.90, 1.0):
        sd = p.follow[-1]; s = 1 if sd == "L" else -1; w = H[f"wrist.{sd}"]; o.fingers(p, sd); knuck = np.mean([h.head[f"finger{i}-1.{sd}"] for i in (2, 3, 4, 5)], 0); d = norm(knuck - w); across = norm(h.head[f"finger2-1.{sd}"] - h.head[f"finger5-1.{sd}"]); tips = np.mean([h.tail[f"finger{i}-3.{sd}"] for i in (2, 3, 4, 5)], 0); face = np.cross(d, across); face = norm(face if face @ (tips - knuck) > 0 else -face); mid = w + (knuck - w) * .62
        grow = lambda v: w + (v - w) * HAND
        q = finer(p, .0085); q.bones = p.bones if len(p.bones) == len(q.v) else q.bones; c = q.v - mid; r = np.linalg.norm(c - np.outer(c @ face, face), axis=1); deep = (c @ face > -.004) & (normals(q.v, q.f) @ face > .15); q.v = q.v + np.outer(deep * (-.0032 * np.exp(-((r - .0185) / .0035) ** 2) + .0015 * np.exp(-((r - .025) / .004) ** 2)), face)
        def inner(c_, n, m=mid, f=face):
            return (n @ f > .30) & ((c_ - m) @ f > -.03)
        def ring(c_, n, m=mid, f=face):
            e = c_ - m; k = np.linalg.norm(e - np.outer(e @ f, f), axis=1); return (n @ f > .2) & (e @ f > -.004) & ((np.abs(k - .0185) < .0028) | (np.abs(e @ across) < .0056) & (np.abs(e @ d) < .0066) & ((np.abs(e @ across) > .0030) | (np.abs(e @ d) > .0038)))
        q.v = grow(q.v); g = lambda f: (lambda c_, n: f(w + (c_ - w) / HAND, n)); parts = split_keeping(q, g(ring), "keeperoffares_scar", "scar"); out = [x for x in parts if x.name == "scar"]
        for x in parts:
            if x.name != "scar":
                out += split_keeping(x, g(inner), "keeperoffares_palm", "palm")
        for x in out:
            x.light = .45; x.keep = .62; add(shade(x, lambda v: .66 + .30 * smooth(noise(v * 100, 2.4, 9), -.9, .5)))
        # Rings that no longer come off, and nails.
        for i, mat in ((3, GOLD), (5, COPPER)):
            a, b = grow(h.head[f"finger{i}-1.{sd}"]), grow(h.tail[f"finger{i}-1.{sd}"]); e = norm(b - a); c_ = a + (b - a) * .52; near = q.v[np.abs((q.v - c_) @ e) < .006]; rr = np.linalg.norm((near - c_) - np.outer((near - c_) @ e, e), axis=1); rr = np.median(rr[rr < .028]) + .0012; add(lathe(c_, e, [(rr, -.008), (rr + .004, -.007), (rr + .005, 0), (rr + .004, .007), (rr, .008)], mat, "Lid" + sd, 18, "finger")); 
            if i == 3:
                k = -norm(face - e * (face @ e)); add(join("signet", [coin(c_ + k * (rr + .006), k, .0145, 1, 2, .22)], GOLD, "Lid" + sd))
        # The cuff: rope over leather, worn smooth.
        e, L = H[f"lowerarm01.{sd}"], np.linalg.norm(w - H[f"lowerarm01.{sd}"]); ax = norm(w - e); add(lathe(w - ax * .070, ax, [(.040, -.045), (.050, -.044), (.052, -.020), (.050, .010), (.054, .040), (.061, .072), (.064, .076), (.058, .078), (.050, .055), (.044, .03)], "keeperoffares_leather", "Fore" + sd, 28, "cuff"))
        for k in range(4):
            a = np.linspace(0, TAU, 25); x_ = norm(np.cross(ax, UP)); y_ = np.cross(ax, x_); add(rod("binding", w - ax * (.105 - .0135 * k) + (np.outer(np.cos(a), x_) + np.outer(np.sin(a), y_)) * .0545, .0068, 6, BRAID, "Fore" + sd, False, ridge=.12))


def split_keeping(p, where, mat, name):
    """`split` for a piece with weights of its own, which stay with its points."""
    out = split(p, where, mat, name)
    if hasattr(p, "bones"):
        from scipy.spatial import cKDTree
        tree = cKDTree(p.v)
        for q in out:
            q.bones = p.bones[tree.query(q.v)[1]]
    return out


# ---- the head ----

def head(o):
    """A broad face with a river's worth of moustache. The coins are tied on with a cord through their holes."""
    H, t = o.H, o.t; add = o.add; hd = H["head"]; rng = np.random.default_rng(12); p = o.headskin(SKIN, .0012); o.out.remove(p); p.follow = "body"; p.f = [q for q in p.f if not (abs(p.v[q][:, 1].mean()) > .092 and p.v[q][:, 2].mean() < 1.43)]; p.uv = None; p = tidy(finer(p, .014)); E = np.array([.121, .027, 1.519]); eyes = [E * [1, s, 1] for s in (1, -1)]
    nose = lambda v: np.exp(-(((v - [.150, 0, 1.488]) / [.030, .026, .020]) ** 2).sum(1)); p.v = p.v + normals(p.v, p.f) * (nose(p.v) * .0065)[:, None]
    q = split(p, lambda c, n: (nose(c) > .32) | ((np.exp(-(((np.abs(c[:, 1]) - .055) / .016) ** 2 + ((c[:, 2] - 1.482) / .014) ** 2)) > .55) & (c[:, 0] > .07)), "keeperoffares_flush", "flush")
    for x in q:
        x.light = .25; x.keep = .5; shade(x, lambda v: .86 + .14 * smooth(noise(v * 100, 2.0, 8), -.8, .3)); add(x)
    face = surface([p])
    for s, e in zip((1, -1), eyes):
        e = e + [0, s * .0035, .001]; h = face.ray_cast(Vector((e[0] + .1, e[1], e[2])), Vector((-1, 0, 0))); n = norm(np.array([1.0, .34 * s, .06 * s])); c = np.array(h[0]) + n * .0055; add(join("eyecoin", [coin(c, n, .0275, 4 + s, 2, .15)], GOLD, "Head")); y = norm(np.cross(UP, n)); z = np.cross(n, y); add(Piece("eyehole", *t.ball(c - n * .003, (.0085, .0085, .0085), 9, 6), "keeperoffares_iron", "Head"))
        for k in range(4):
            a = k * math.pi / 2 + .5 * s; add(rod("sign", [c + n * .0034 + (y * math.cos(a) + z * math.sin(a)) * .0165 + (y * -math.sin(a) + z * math.cos(a)) * .0045 * g for g in (-1, 1)], .0015, 4, "keeperoffares_iron", "Head"))
        R = Round(t, [p.v[np.linalg.norm(p.v - hd, axis=1) < .15]], [hd[0] - .01, 0, 1.40], UP, np.linspace(.05, .20, 9), reach=.16, ease=3); a = np.linspace(.62, math.pi, 15); g = R.point(a * s, .121 + .006 * np.sin(a * 2), .004); add(rod("eyecord", np.vstack([[c + n * .001 + y * s * .008, c + n * .005 + y * s * .029], g]), .0034, 5, "keeperoffares_sash", "Head"))
    # Moustache: two falls of white water.
    b = Block((4, -19, 125), (28, 19, 152), .42)
    for s in (1, -1):
        b.add(Line([(16.3, s * .8, 146.9), (16.9, s * 4.2, 146.0), (14.4, s * 8.6, 143.0), (12.6, s * 11.0, 138.4), (13.0, s * 11.8, 133.6), (14.2, s * 11.0, 130.0)], [1.5, 2.5, 2.5, 2.1, 1.35, .30]), .8).add(Line([(16.6, s * 2.0, 146.0), (16.2, s * 5.4, 143.0), (14.6, s * 7.8, 139.2), (14.8, s * 8.4, 135.4)], [1.5, 1.9, 1.4, .30]), .8)
    b.ripple(lambda p_: .34 * np.sin(6.2 * np.hypot(np.abs(p_[:, 1]) + 3.0, (p_[:, 2] - 131) * .80) + 1.2 * noise(p_, 3, 3)) + .20 * noise(p_, 1.5, 4)); m = worn(b.piece("moustache", HAIR, 3400, "Head", 1), .006, .34, 1.7); m.light = .3; shade(m, lambda v: .62 + .38 * smooth(np.abs(v[:, 1]), .004, .055)); add(m)
    v = m.v; n = normals(v, m.f); pick = rng.choice(len(v), 90, replace=False); add(pelt("moustache", HAIR, v[pick], n[pick], lambda q, n_: np.stack([.0 * q[:, 0] + .1, np.sign(q[:, 1]) * np.interp(np.abs(q[:, 1]), [0, .08, .12], [1.0, .5, -.05]), np.interp(np.abs(q[:, 1]), [0, .05, .12], [-.15, -.8, -1.0])], 1), (.020, .042), .0070, .0030, 5, "Head", .12, .35, 4, .10, 1.0, (.55, 1.0)))
    # Brows, whiskers and a thin queue under the hat.
    P, N = [], []
    for s in (1, -1):
        for i in range(26):
            y = s * rng.uniform(.008, .062); z = 1.5455 - .06 * abs(abs(y) - .034) + rng.uniform(-.004, .005); h = face.ray_cast(Vector((.3, y, z)), Vector((-1, 0, 0))); P.append(np.array(h[0])); N.append(np.array([1.0, s * .3, .1]))
        for i in range(34):
            z = rng.uniform(1.405, 1.520); x = .040 + .025 * (1.52 - z) / .1 + rng.uniform(-.012, .016); h = face.ray_cast(Vector((x, s * .3, z)), Vector((0, -s, 0)))
            if h[0] is not None:
                P.append(np.array(h[0])); N.append(np.array([.2, s * 1.0, 0]))
    add(pelt("brow", HAIR, np.array(P), norm(np.array(N)), lambda q, n_: np.stack([.45 + 0 * q[:, 0], np.sign(q[:, 1]) * .8, np.where(q[:, 2] > 1.535, .25, -.9)], 1), (.018, .040), .0085, .0036, 9, "Head", .45, .35, 4, .22, 1.0, (.55, 1.0))); add(rod("queue", smooth_line([[-.078, 0, 1.50], [-.118, .006, 1.46], [-.128, .012, 1.40], [-.150, .018, 1.36]], 5), np.linspace(.013, .004, 16), 8, HAIR, "Head", ridge=.12))
    n0 = H["neck01"]; g = np.linspace(-1.9, 1.9, 15); add(strung_collar(o))


def strung_collar(o):
    """The neckcloth, knotted, that hides where his chin ends."""
    H, t = o.H, o.t; n0 = H["neck01"]; R = Round(t, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .15]], n0 + [0, 0, -.02], (.12, 0, 1), np.linspace(-.05, .10, 7), reach=.16, near=.014, ease=4); u = plate(R, -180, 180, .062, -.022, lambda a, v: .006 + .012 * np.sin(math.pi * v) + .0030 * np.sin(v * 17 + np.radians(a) * 3), 48, 11); return u.shell("neckcloth", "keeperoffares_sash", .006, "Neck", .7, 3)


def hat(o):
    """The hat of the line: lacquer over straw, as broad as a gate, with the fare on its front and strings of small change behind."""
    H, t = o.H, o.t; add = o.add; hd = H["head"] * 100; c = np.array([hd[0] + .2, 0, 161.0]); tip = pitched(3); wob = lambda a, r: 1.2 * np.sin(2 * a + .6) * smooth(r, 14, 31) + .5 * np.sin(5 * a + 1) * smooth(r, 20, 31)
    def turned(prof, name, mat, n=80):
        a = np.arange(n) / n * TAU; R = np.array([q[0] for q in prof]); Z = np.array([q[1] for q in prof]); V = np.concatenate([np.stack([r * np.cos(a) * (1 + .006 * np.sin(a * 7 + r)), r * np.sin(a) * (1 + .006 * np.sin(a * 7 + r)), z + wob(a, np.full(n, r)) + .05 * np.sin(a * n * .5)], 1) for r, z in zip(R, Z)]); F = [[i * n + j, i * n + (j + 1) % n, i * n + n + (j + 1) % n, i * n + n + j] for i in range(len(R) - 1) for j in range(n)]; p = Piece(name, V * .01, F, mat, "Head"); uv = [[((x % n) if not (x % n == 0 and max(y % n for y in q) == n - 1) else n) * 9.0 / n, R[x // n] * .05] for q in F for x in q]; k = iter(uv); p.uv = [[next(k) for _ in q] for q in F]; return p
    rows = np.linspace(11.6, 31.4, 25); hump = lambda r: np.interp(r, [11.4, 14, 22, 29, 31.5], [1.6, .9, .1, -1.6, -2.6]); top = turned([(.1, 8.9), (4, 8.9), (8.4, 8.4), (9.6, 7.4), (10.3, 5.6), (10.8, 1.9)] + [(r, hump(r) + (.16 if i % 2 else -.10)) for i, r in enumerate(rows)], "hat", "keeperoffares_lacquer"); low = turned([(31.2, hump(31.2) - .5)] + [(r, hump(r) - .9 + (.10 if i % 2 else -.10)) for i, r in enumerate(rows[::-2])] + [(10.3, .4), (9.7, 4.5), (8.0, 7.6), (.1, 7.9)], "underhat", "straw")
    shade(top, lambda v: .62 + .38 * smooth(noise(v * 100, 5, 5) + .5 * noise(v * 100, 1.5, 6), -.9, .1)); shade(low, lambda v: .40 + .35 * smooth(np.hypot(v[:, 0], v[:, 1]), .12, .30))
    for x in (outside(top), outside(low)):
        x.keep = .8; add(set_down(x, c * .01, tip))
    put = lambda v: c * .01 + np.asarray(v, float) * .01 @ tip; a = np.linspace(0, TAU, 73); add(rod("brim", put(np.stack([31.4 * np.cos(a), 31.4 * np.sin(a), -2.5 + 1.2 * np.sin(2 * a + .6)], 1)), .0085, 8, COPPER, "Head", False)); add(beam("hatband", put(np.stack([10.9 * np.cos(a[::2]), 10.9 * np.sin(a[::2]), 3.6 + 0 * a[::2]], 1)), .034, .006, norm(np.stack([np.cos(a[::2]), np.sin(a[::2]), 0 * a[::2]], 1) @ tip), "keeperoffares_sash", "Head", .3, per=1)); add(rod("hatcord", put(np.stack([11.5 * np.cos(a), 11.5 * np.sin(a), 2.2 + 0 * a], 1)), .0055, 6, BRAID, "Head", False, ridge=.12))
    m = put([12.0, 0, 5.4]); n = np.array([1.0, 0, .14]) @ tip; add(join("badge", [coin(m + n * .004, n, .046, 0, 2, .12)], GOLD, "Head"))
    for i, k in enumerate(np.radians([62, 76, 90, 104, 118, 132, 146, 160, 174, 188, 202, 216, 230, 244, 258, 272, 286, 298])):  # small change along the edge behind his ears
        e = put([30.4 * math.cos(k), 30.4 * math.sin(k), -3.4 + 1.2 * math.sin(2 * k + .6)]); L = .050 + .028 * (i % 3 == 1); [add(x) for x in strung([e, e - UP * L * .5, e - UP * L], .0085, COIN, "Head", 200 + i, .0125, "change")]; add(Piece("bead", *t.ball(e - UP * (L + .006), (.0060, .0060, .0075), 7, 5), "keeperoffares_sash", "Head"))


# ---- the balance ----

def balance(o):
    """The yoke: a beam of ship's oak in bronze, with a carp's head at each end that holds the hook of a pan. The needle has rusted fast in the middle."""
    add = o.add; m = lambda *p: np.array(p, float) * .01; g = np.linspace(-1, 1, 25); half = 57.0; arch = lambda y: 2.6 * (1 - (y / half) ** 2) + 2.2 * np.abs(y / half) ** 6; L = np.stack([np.full(25, BEAM[0]), g * half, BEAM[2] + arch(g * half) - 1.0], 1); wide = np.interp(np.abs(g), [0, .25, 1], [6.4, 5.4, 3.7]); add(worn(beam("beam", L * .01, wide * .01, wide * .0088, UP, OAK, "Chest", .30, per=1, rough=.0008, seed=3), dark=.5))
    at = lambda y: np.array([BEAM[0], y, BEAM[2] + arch(y) - 1.0]); add(rod("edge", (L[3:-3] + np.stack([0 * g[3:-3], 0 * g[3:-3], wide[3:-3] * .46], 1)) * .01, .0052, 6, GOLD, "Chest"))
    for y in (-44, -31, -17.5, 17.5, 31, 44):
        w = float(np.interp(abs(y) / half, [0, .25, 1], [6.4, 5.4, 3.7])); c = at(y); add(worn(beam("band", m(*c) + np.array([[0, -.016, 0], [0, .016, 0]]), (w + .9) * .01, (w * .88 + .9) * .01, UP, COPPER, "Chest", .30), dark=.5)); add(studs([m(*(c + [w * .5 + .4, 0, 0])), m(*(c + [-w * .5 - .4, 0, 0]))], [(1, 0, 0), (-1, 0, 0)], .0085, GOLD, "Chest"))
    # Marks of the weights along the front of it.
    for i, y in enumerate(np.r_[np.arange(-40, -19, 3.0), np.arange(20, 41, 3.0)]):
        w = float(np.interp(abs(y) / half, [0, .25, 1], [6.4, 5.4, 3.7])); c = at(y) + [w * .5 + .02, 0, 0]; k = 1.35 if i % 3 == 0 else .8; add(beam("mark", [m(*(c + [0, 0, -k])), m(*(c + [0, 0, k]))], .0036, .0018, (1, 0, 0), GOLD, "Chest", .2))
    # A pad of rope and leather where it lies on him.
    for s in (1, -1):
        for i in range(7):
            y = s * (8.5 + 1.75 * i); a = np.linspace(0, TAU, 19); c = at(y); w = float(np.interp(abs(y) / half, [0, .25, 1], [6.4, 5.4, 3.7])) * .5 + .8; q = np.stack([c[0] + np.cos(a) * w * 1.05, c[1] + .5 * np.sin(a), c[2] + np.sin(a) * w * .95], 1); add(rod("lashing", q * .01, .0090, 6, "keeperoffares_braid", "Chest", False, ridge=.12))
        q = np.array([[-17, s * 13.5, 146], [-13, s * 13.8, 141.5], [-5, s * 14.2, 140.5], [4.5, s * 13.6, 138.0], [13.0, s * 13.0, 130.0], [17.5, s * 13.4, 121.0], [20.0, s * 12.8, 111.0], [20.5, s * 11.5, 100.5]]) * .01; tree = surface([o.jacket, o.shirt]); add(lay("harness", q, tree, .052, "keeperoffares_leather", "Chest", .010, .008, away=np.array([0, 0, 1.28]))); add(lay("harnessedge", q, tree, .036, "keeperoffares_iron", "Chest", .0115, .008, away=np.array([0, 0, 1.28])))
    # The fork and its needle, over the middle.
    c = at(0); add(worn(lathe(m(c[0], 0, c[2] + 2.4), UP, [(.050, -.012), (.052, .004), (.040, .012), (.030, .016), (.027, .034), (.034, .040), (.030, .050), (.012, .054), (0, .054)], COPPER, "Chest", 22, "hub"), dark=.5))
    for s in (1, -1):  # carp's heads
        b = Block((-7, -9, -9), (7, 14, 9), .36); b.add(Line([(0, -6, 0), (0, 0, .2), (0, 5.0, 0), (0, 8.4, -.6)], [2.6, 3.9, 3.7, 2.3]), 1.0).add(Line([(0, 6, 1.4), (0, 9.4, 1.9), (0, 11.0, 3.0)], [2.2, 1.55, .9]), .9).add(Line([(0, 5.4, -2.0), (0, 8.6, -3.0), (0, 10.0, -3.0)], [1.9, 1.25, .8]), .9).cut(Line([(-6, 9.4, -.8), (0, 7.4, -.9), (6, 9.4, -.8)], [1.05, 1.0, 1.05]), .5)
        for k in (1, -1):
            b.add(Ball((k * 2.9, 4.6, 1.8), (1.25, 1.5, 1.5)), .4).cut(Ball((k * 4.0, 4.7, 1.8), (.55, .72, .72)), .2).add(Line([(k * 1.8, 9.2, 1.2), (k * 3.8, 10.4, -.6), (k * 4.4, 9.6, -3.6), (k * 3.6, 9.8, -5.6)], [.55, .5, .42, .14]), .3)
            for i in range(3):
                b.add(Line([(k * 2.6, -1.6 - 1.7 * i, 3.4), (k * 4.4, -2.6 - 1.8 * i, .4), (k * 3.0, -1.9 - 1.7 * i, -3.0)], [.35, .85, .35]), .4)
        b.add(Line([(0, 3.4, 3.6), (0, -.6, 6.6), (0, -4.8, 7.4), (0, -7.0, 6.6)], [.7, .95, .8, .2]), .8).ripple(lambda p: .20 * np.clip(polyscale(p, 1.7), -1, 1) * (p[:, 1] < 3) + .07 * noise(p, 1.2, 3)); q = worn(b.piece("carp", COPPER, 4200, "Chest", 1), .008, .38, 1.4); add(set_down(q, m(*at(s * (half + .5))), np.array([[s * 1.0, 0, 0], [0, s, 0], [0, 0, 1.0]]))); e = at(s * (half + .5))
        for k in (1, -1):
            add(Piece("pearl", *o.t.ball(m(*(e + [k * 3.7, s * 4.7, 1.8])), (.0058, .0070, .0070), 9, 7), GOLD, "Chest"))


def polyscale(p, size):
    """Scales in rows, like roof tiles."""
    a = np.arctan2(p[:, 2], p[:, 0]) * 3.6 / size * 1.2; y = p[:, 1] / size; r = np.floor(y); f = y - r; u = a + .5 * (r % 2); u = u - np.floor(u) - .5; return 1.2 - 2.4 * np.hypot(u * 1.2, 1 - f)


def hanging(o):
    """The pans, and the purse. What is in them stays in them: it moves with the pan."""
    add = o.add; H = o.H; m = lambda *p: np.array(p, float) * .01; rng = np.random.default_rng(44)
    for s in (-1, 1):  # his right first
        b, a, e = o.hang("Chest", (-17.2, 66.5 * -s, 42.0), 44, .9); c = a - UP * .395; r = .165; up = a - UP * .055
        add(chain([a + UP * .020, a - UP * .035], .034, .0052, "keeperoffares_iron", b)); add(lathe(up, UP, [(0, -.022), (.012, -.018), (.024, -.004), (.026, .004), (.014, .012), (.010, .020), (0, .022)], COPPER, b, 14, "boss"))
        for i in range(3):
            k = TAU * i / 3 + .5; rim = c + np.array([math.cos(k), math.sin(k), 0]) * r * .985; top = up + np.array([math.cos(k), math.sin(k), 0]) * .018 - UP * .008; add(chain([top, rim + UP * .012], .0300, .0036, "keeperoffares_iron", b)); add(torus(rim + UP * .006, (-math.sin(k), math.cos(k), 0), .010, .0032, GOLD, b))
        q = lathe(c, UP, [(.0, -.056), (.070, -.054), (.118, -.040), (.150, -.018), (.163, .0), (.171, .003), (.171, .009), (.163, .010), (.154, -.004), (.142, -.018), (.112, -.034), (.066, -.047), (0, -.049)], COPPER, b, 40, "pan"); worn(q, dark=.55); add(q); add(torus(c - UP * .050, UP, .050, .0060, GOLD, b, 24)); a_ = np.linspace(0, TAU, 25)[:-1]; add(studs([c + np.array([math.cos(x), math.sin(x), 0]) * .171 + UP * .006 for x in a_], [(math.cos(x), math.sin(x), 0) for x in a_], .0060, GOLD, b, sides=5))
        if s < 0:  # what was paid: a heap of coins
            h = Block((-16, -16, -6), (16, 16, 10), .6); h.add(Ball((0, 0, -3.2), (12.8, 12.8, 8.6)), 0).ripple(lambda p: .7 * noise(p, 3, 2)); w = h.piece("heap", COIN, 1100, b, 1); shade(w, lambda v: .35 + 0 * v[:, 0]); set_down(w, c, np.eye(3)); parts, tone = [], []
            for i in range(80):
                x, y = rng.normal(0, 5.4, 2); d = math.hypot(x, y)
                if d > 12.6:
                    continue
                z = -3.2 + 8.6 * math.sqrt(max(0, 1 - (d / 12.8) ** 2)) + rng.uniform(-.1, .8); n = norm(np.array([x * .055, y * .055, 1.0]) + rng.normal(0, .30, 3)); v, f = coin(c + m(x, y, z), n, .0215 * rng.uniform(.8, 1.12), i, 0 if i % 3 else 1, .11); parts.append((v, f)); tone += [rng.uniform(.62, 1.0)] * len(v)
            z = join("coins", parts, COIN, b); z.tone = np.array(tone); z.grain = 9; z.keep = 1.0; add(w, z); g = join("goldcoins", [coin(c + m(*p), norm(np.array(k)), .022, 5 + i, 2, .12) for i, (p, k) in enumerate((((3, 3, 5.9), (.3, .2, 1)), ((7.5, -5, 3.4), (.8, -.4, .7)), ((-6, 6.5, 3.8), (-.5, .6, .8)), ((9.8, 6.6, 1.6), (.7, .5, .5)), ((-2, -8.8, 3.6), (-.1, -.7, .7))))], GOLD, b); g.keep = 1.0; add(g); [add(x) for i, k in enumerate((.7, 2.5, 5.2)) for x in strung([c + np.array([math.cos(k), math.sin(k), 0]) * .10 + UP * .012, c + np.array([math.cos(k), math.sin(k), 0]) * .165 + UP * .020, c + np.array([math.cos(k), math.sin(k), 0]) * .182 - UP * .020, c + np.array([math.cos(k), math.sin(k), 0]) * .180 - UP * (.075 + .02 * i)], .0175, COIN, b, 90 + i, None, "coins", lambda q, m=c: q - m + UP * .05)]
        else:  # what it weighs against: one stone from the far shore, with a name on it that he cannot read
            h = Block((-14, -14, -7), (14, 14, 13), .55); h.add(Ball((0, 0, 1.6), (10.4, 9.0, 6.6)), 0).ripple(lambda p: .9 * noise(p, 8, 5) + .35 * noise(p, 3, 6) + .10 * noise(p, 1.0, 7)); w = worn(h.piece("stone", "keeperoffares_stone", 2600, b, 1), dark=.5); w.grain = 4; add(set_down(w, c + UP * .002, turn([0, 0, 1], 25))); tree = surface([w])
            for ax in ((1.0, .25), (-.25, 1.0)):  # rope crossed over it
                g = []
                for k in np.linspace(-1.35, 1.35, 15):
                    d = np.array([ax[0] * math.sin(k), ax[1] * math.sin(k), math.cos(k)]); d = norm(d); x = tree.ray_cast(Vector(c + UP * .02 + d * .3), Vector(-d)); g.append(np.array(x[0]) + d * .005 if x[0] is not None else c + d * .09)
                add(rod("ropework", g, .0072, 7, BRAID, b, ridge=.12))
            add(rod("knot", [c + UP * .092 + np.array([.014 * math.cos(k), .014 * math.sin(k), .006 * math.sin(2 * k)]) for k in np.linspace(0, TAU, 13)], .0075, 6, BRAID, b, False)); tag = beam("tag", [c + m(6.4, 3.0, 8.4), c + m(10.5, 4.2, 5.6), c + m(13.6, 5.0, 1.0)], .040, .0022, (.6, .2, .8), "keeperoffares_ticket", b, .2, per=3); add(tag); [add(rod("tagline", [c + m(8.4 + 1.7 * i, 2.7 + .4 * i, 7.35 - 1.6 * i), c + m(8.4 + 1.7 * i, 4.8 + .4 * i, 7.15 - 1.6 * i)], .0016, 4, "keeperoffares_ink", b)) for i in range(3)]
    b, a, e = o.hang("Pelvis", (28, 15, -5), 17, 1.2, (1, 0, 0)); c = a - UP * .105; h = Block((-9, -9, -10), (9, 9, 12), .45); h.add(Ball((0, 0, -1.4), (6.2, 6.8, 6.4)), 0).add(Line([(0, 0, 2), (0, 0, 6.2)], [3.6, 1.7]), 2.4).add(Ball((0, 0, 8.6), (3.4, 3.6, 1.8)), 1.0).cut(Ball((0, 0, 10.4), (2.6, 2.8, 1.5)), .5).ripple(lambda p: .30 * np.cos(np.arctan2(p[:, 1], p[:, 0]) * 11) * smooth(p[:, 2], -3, 6) + .30 * noise(p, 3, 4)); w = worn(h.piece("purse", "keeperoffares_leather", 1900, b, 1), dark=.4); add(set_down(w, c, np.eye(3))); add(rod("purse_string", [c + UP * .066 + np.array([.024 * math.cos(k), .025 * math.sin(k), 0]) for k in np.linspace(0, TAU, 15)], .0048, 6, BRAID, b, False), rod("purse_string", [a + UP * .02, a - UP * .038], .0040, 5, BRAID, b)); add(*strung([c + UP * .062 + [.026, .004, 0], c + UP * .020 + [.070, .006, 0], c - UP * .045 + [.074, .010, 0]], .0135, COIN, b, 77, None, "coins", lambda q: q * 0 + [1.0, 0, .3]))
    # The ladle for those who came without a coin, pushed through the sash at his back, and a roll of tickets at his side.
    y = -.175; g = np.array([[-.232, y - .02, o.waist + .30], [-.228, y, o.waist + .10], [-.225, y + .02, o.waist - .12], [-.215, y + .035, o.waist - .24]]); add(rod("ladle", smooth_line(g, 5), np.linspace(.0095, .0120, 16), 8, OAK, "Pelvis")); add(set_down(lathe([0, 0, 0], UP, [(0, -.046), (.030, -.042), (.050, -.024), (.056, .002), (.053, .003), (.046, -.022), (.027, -.036), (0, -.039)], COPPER, "Pelvis", 22, "ladlebowl"), g[-1] + [-.046, .010, -.020], np.stack([UP * .2 + [.98, 0, 0], [0, 1, 0], [-.2, 0, .98]])))
    R = o.gird; q = R.point(np.array([1.25]), np.array([o.waist - .095]), .050)[0]; d = norm(q * [1, 1, 0]); side = np.cross(UP, d); add(lathe(q - side * .022, side, [(.010, 0), (.036, 0), (.038, .002), (.038, .042), (.036, .044), (.010, .044)], "keeperoffares_ticket", "Pelvis", 20, "roll")); add(rod("spindle", [q - side * .034, q + side * .034], .0085, 8, COPPER, "Pelvis"), rod("bracket", [q - side * .032, q - side * .032 + UP * .06 - d * .03], .0050, 6, "keeperoffares_iron", "Pelvis"), rod("bracket", [q + side * .032, q + side * .032 + UP * .06 - d * .03], .0050, 6, "keeperoffares_iron", "Pelvis")); add(beam("tickets", [q + d * .037, q + d * .040 - UP * .03, q + d * .032 - UP * .08, q + d * .036 - UP * .13], .042, .0018, d, "keeperoffares_ticket", "Pelvis", .2, per=3)); [add(rod("perforation", [q + d * .0385 - UP * (.035 + .028 * i) - side * .019, q + d * .0385 - UP * (.035 + .028 * i) + side * .019], .0012, 4, "keeperoffares_ink", "Pelvis")) for i in range(3)]


def torus(at, axis, r, thin_, mat, follow, n=14):
    z = norm(np.asarray(axis, float)); x = norm(np.cross(z, [.3, .2, 1.0])); y = np.cross(z, x); a = np.linspace(0, TAU, n + 1); return rod("ring", np.asarray(at) + np.outer(np.cos(a), x) * r + np.outer(np.sin(a), y) * r, thin_, 6, mat, follow, False)
