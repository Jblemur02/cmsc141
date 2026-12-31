"""The Lock Warden: a drowned keeper who carries the gate of his lock on his back. Shut, its two leaves are a red wall behind his head and
their balance beams reach out far to both sides. When he is open the leaves swing away, the beams come forward like horns, and one sees the sky through him."""
import math
import numpy as np
from mathutils import Vector
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, lay, skull, surface, tear as rip
from person import lighter
from wardrobe import bare

LOOK, SHARES = "LockWarden", (.90, .235, .080)
FABRIC.update({
    "lockwarden_oilskin": ("Plain", (.052, .064, .058), .84, 0, 1), "lockwarden_robe": ("Cloth", (.062, .078, .100), 1, 0, 1), "lockwarden_red": ("TimberRed", (.36, .30, .27), 1.15, 0, 1), "lockwarden_wood": ("Timber", (1.35, 1.22, 1.05), .95, 0, 1), "lockwarden_sunk": ("Timber", (.62, .74, .50), .60, 0, 1),
    "lockwarden_slime": ("Plain", (.050, .062, .024), .62, 0, 1), "lockwarden_beard": ("Hair", (.40, .43, .36), .60, 0, 1), "lockwarden_hat": ("Plain", (.125, .098, .054), .74, 0, 1), "lockwarden_water": ("Glow", (.20, .72, .95), 1.7, 0, 0), "lockwarden_lamp": ("Glow", (1.0, .52, .13), 3.0, 0, 0), "lockwarden_tally": ("Timber", (3.2, 2.7, 2.0), 1.0, 0, 1),
    "lockwarden_stone": ("Rock", (1.25, 1.25, 1.10), 1.1, 0, .5),
})
OIL, RED, WOOD, SUNK, BRASS, IRON = "lockwarden_oilskin", "lockwarden_red", "lockwarden_wood", "lockwarden_sunk", "bronze", "rustiron"
OLD = {"torso/torso-scale-horiz-incr": .5, "head/head-oval": .4, "head/head-age-incr": 1.0, "nose/nose-scale-vert-incr": .5, "nose/nose-hump-incr": .7, "nose/nose-point-down": .5, "nose/nose-volume-incr": .3, "chin/chin-prominent-incr": .2, "mouth/mouth-angles-down": .8, "mouth/mouth-laugh-lines-in": .9, "forehead/forehead-temple-decr": .7,
    **{f"{d}/{s}-{n}": k for s in "lr" for d, n, k in (("cheek", "cheek-inner-decr", 1.0), ("cheek", "cheek-volume-decr", .8), ("cheek", "cheek-bones-incr", .7), ("eyes", "eye-bag-incr", 1.0), ("eyes", "eye-bag-out", .6), ("eyes", "eye-eyefold-angle-down", .9), ("eyes", "eye-eyefold-down", .8), ("eyes", "eye-height2-decr", .55), ("eyes", "eye-corner2-down", .7), ("eyes", "eye-push2-in", .5))}}
GATE, HINGE, POST = -.238, .300, .362          # metres: how far behind him the leaves stand, and how far from the middle they turn and their posts stand
SILL, TOP, TIDE = 1.040, 2.085, 1.46           # the foot and the head of the leaves, and how high the river stands on them


def make(_):
    o = Colossus(1.85, .8, 1.0, 22, (29, 27, 22), gender=1, age=.92, muscle=.50, weight=.22, height=.6, ideal=.3, race=(.1, .65, .25), details=OLD)
    o.lids((1, 100 * HINGE, 24), "Back", turn=-96)
    robe(o); harness(o); face = head(o); gate(o); hung(o); o.rules()
    o.out.insert(0, bare(o.t, covered=o.hidden)); return o.t, merge(o.out) + o.t.eyes("eye"), *face


def cape(o, mat, low=.27, pad=.016):
    """An oilskin collar that covers the shoulders. It starts as a tent over everything under it and settles there."""
    H, t = o.H, o.t; n = H["neck01"]; rows, cols = 26, 84; under = [o.shirt.v[np.abs(o.shirt.v[:, 1]) < .33]]; heights = np.linspace(-low, .0, 15); rd = Round(t, under, [n[0] - .012, 0, n[2] - .005], UP, heights, pad=pad, reach=.36, near=.018, ease=2)
    a = np.linspace(0, TAU, cols, endpoint=False); v = []
    R = np.array([rd.radius(a, np.full(cols, h)) for h in heights[::-1]]); R = np.maximum.accumulate(R, 0); R[0] = np.minimum(R[0], .088)
    for u in np.linspace(0, 1, rows):
        k = u * 14; i = min(13, int(k)); r = R[i] * (1 - k + i) + R[i + 1] * (k - i); r = r + .035 * u * (1 + .35 * np.sin(a * 9 + 2)); v.append(np.stack([rd.at[0] + r * np.cos(a), r * np.sin(a), np.full(cols, rd.at[2] - low * u)], 1))
    v = np.concatenate(v); f = [[(i + 1) * cols + j, (i + 1) * cols + (j + 1) % cols, i * cols + (j + 1) % cols, i * cols + j] for i in range(rows - 1) for j in range(cols)]; pin = np.repeat(1 - smooth(np.linspace(0, 1, rows), .02, .16), cols)
    p = Piece("cape", t.drape(v, f, pin, 30, .02, bend=3, extra=[(o.shirt.v, o.shirt.f)]), f, mat, "body", None, .7); p.grid = (rows, cols, True); return p


def robe(o):
    """Oilskin over blue cloth, boots to the knee, and everything below the river's mark gone green."""
    H = o.H; K = H["lowerleg01.L"][2]; o.trousers("lockwarden_robe", 1.60, .050); o.top(OIL, 1.90, .018, .024, keep=.32); low = K - .26
    o.coat(OIL, low, 1.55, 30, 7, .055, rows=46, cols=132, bend=2.4); q = rip(o.skirt, .55, low - .02, low + .13, 5); shade(q, lambda v: .55 + .45 * smooth(v[:, 2], low, low + .45)); o.out[[x is o.skirt for x in o.out].index(True)] = q; o.skirt = q
    o.add(grown_over(q, lambda c, n: noise(c * [100, 100, 34], 3.2, 21) + .5 * noise(c * [100, 100, 50], 1.4, 22) > -.55 + 1.7 * smooth(c[:, 2], low + .02, low + .40), "lockwarden_slime", .0016, "slime", .2))
    o.boots("blackleather", .20, .008, .010); o.gloves("blackleather"); c = o.add(cape(o, OIL)); shade(c, lambda v: .70 + .30 * smooth(v[:, 2], 1.30, 1.55)); o.cloak = c
    hem = c.v.reshape(26, 84, 3)[-1]; o.add(outside(Piece("hem", *o.t.tube(np.vstack([hem, hem[:1]]), .0050, 5, cap=False), OIL)))
    n = H["neck01"]; g = np.linspace(.42, TAU - .42, 40); up = [np.stack([n[0] - .006 + (.078 + .020 * u) * np.cos(g), (.074 + .022 * u) * np.sin(g), n[2] - .012 + .062 * u + .012 * np.cos(g) * u * -1], 1) for u in np.linspace(0, 1, 6)]
    P = np.array(up); wall = Patch(lambda u, v: np.array([[np.interp(x, np.linspace(0, 1, 40), np.array([np.interp(y, np.linspace(0, 1, 6), P[:, j, k]) for j in range(40)])) for k in range(3)] for x, y in zip(u, v)]) if len(u) < 9 else P[::-1].reshape(-1, 3), [n[0], 0, n[2]], 40, 6); o.add(wall.shell("collar", OIL, .006, "Neck", 1, 9)); o.add(wall.rim("hem", OIL, .0045, "Neck", "tlr"))


def handwheel(at, out, r, mat, follow, pegs=8, up=UP, wood="lockwarden_wood"):
    """The wheel that raises the paddles: rim, bent spokes, hub, and pegs to grip."""
    z = norm(np.asarray(out, float)); y = norm(np.asarray(up, float) - z * (np.asarray(up, float) @ z)); x = np.cross(y, z); on = lambda a, k, h=0.0: np.asarray(at) + (np.cos(a)[..., None] * x + np.sin(a)[..., None] * y) * k + z * h; g = np.linspace(0, TAU, 41); out_ = [rod("wheel", on(g, r), r * .085, 9, mat, follow, False)]
    out_.append(lathe(at, z, [(r * .30, -.020), (r * .32, -.006), (r * .24, .004), (r * .20, .016), (r * .10, .022), (0, .023)], mat, follow, 16, "hub"))
    for i in range(5):
        a = np.array(.3 + TAU * i / 5); out_.append(rod("spoke", [on(a, r * .22, -.004), on(a + .12, r * .60, -.008), on(a, r)], [r * .085, r * .062, r * .075], 7, mat, follow))
    for i in range(pegs):
        a = np.array(TAU * (i + .5) / pegs); d = on(a, 1.0) - np.asarray(at); out_.append(lathe(on(a, r * 1.04), d, [(r * .060, -.004), (r * .085, .004), (r * .050, .010), (r * .080, r * .22), (r * .088, r * .34), (r * .050, r * .42), (0, r * .43)], wood, follow, 8, "peg"))
    for p in out_[:7]:
        p.keep = 2.5  # it stays a wheel from far away
    return out_


def harness(o):
    """Two broad belts that carry the gate, and on the breastbone the wheel that turns it."""
    H, t = o.H, o.t; add = o.add; S, W = H["upperarm01.L"], o.waist; tree = surface([o.cloak, o.shirt, o.skirt]); over = surface([o.cloak]); mid = np.array([.0, 0, 1.38])
    def hit(p, d):
        h = tree.ray_cast(Vector(p), Vector(d)); return np.array(h[0])
    c = hit((1, 0, 1.335), (-1, 0, 0)); o.hub = c
    for s in (1, -1):
        add(lay("belt", [[c[0] + .01, s * .035, 1.350], [.16, s * .085, 1.43], [.11, s * .120, 1.51], [.02, s * .128, 1.60], [-.08, s * .135, 1.58], [-.16, s * .140, 1.50], [-.20, s * .150, 1.42]], over, .052, "leather", "Chest", .008, .003, away=mid)); add(lay("belt", [[c[0] + .01, s * .035, 1.320], [.14, s * .12, 1.27], [.05, s * .19, 1.235], [-.05, s * .185, 1.25], [-.12, s * .12, 1.30]], tree, .044, "leather", "Chest", .008, .003, away=mid))
        for p in ([.150, s * .092, 1.445], [.125, s * .135, 1.265]):
            h = tree.find_nearest(Vector(p)); q, n = np.array(h[0]), np.array(h[1]); n = n if n @ (q - mid) > 0 else -n; w = norm(np.cross(n, np.cross([.2, s * .45, 1.0] if p[2] > 1.4 else [-.4, s, -.55], n))); u = np.cross(n, w); g = np.array([(-1, -1), (1, -1), (1, 1), (-1, 1), (-1, -1)]); add(rod("buckle", q + n * .015 + np.outer(g[:, 0] * .029, u) + np.outer(g[:, 1] * .016, w), .0036, 6, BRASS, "Chest", False)); add(rod("buckle", [q + n * .015 - w * .016, q + n * .019, q + n * .014 + w * .019], .0028, 5, BRASS, "Chest"))
    add(lathe(c + [-.012, 0, 0], [1, 0, .10], [(.078, -.004), (.082, .010), (.074, .017), (.050, .020), (.044, .030), (.022, .034), (.020, .060)], BRASS, "Chest", 20, "boss")); add(handwheel(c + [.052, 0, .004], [1, 0, .10], .094, BRASS, "Chest"))
    g = np.linspace(0, TAU, 7)[:-1] + .5; add(studs(c + np.stack([np.full(6, .006), .066 * np.cos(g), .066 * np.sin(g)], 1), np.tile([1, 0, .1], (6, 1)), .0065, IRON, "Chest"))
    o.sash("leather", None, .062); z = W - .012; hip = Round(t, [o.girdle.v, o.skirt.v], [0, 0, 0], UP, np.linspace(W - .36, W + .02, 11), pad=.004, reach=.30, near=.02, ease=2)
    q = hip.point(np.array(0.0), np.array(z), .006); g = np.linspace(0, TAU, 5) + math.pi / 4; add(rod("buckle", q + np.stack([np.zeros(5), .046 * np.cos(g), .040 * np.sin(g)], 1), .0062, 6, BRASS, "Pelvis", False))
    # The windlass for other people's locks, pushed through the belt, and a line to throw.
    p = hip.point(np.array(1.45), np.array(z), .020); x = norm(p * [1, 1, 0]); y = np.cross(UP, x); q = [p + UP * .085 + y * .004, p + UP * .02, p - UP * .16 + y * .010, p - UP * .185 + y * .020 + x * .004, p - UP * .190 + y * .055 + x * .006, p - UP * .190 + y * .145 + x * .008]; add(rod("windlass", smooth_line(q, 4), .0105, 8, IRON, "HipL")); add(lathe(p + UP * .080, UP, [(.012, -.02), (.021, -.012), (.022, .024), (.015, .030), (0, .030)], IRON, "HipL", 10, "socket")); add(lathe(q[-1] - y * .078, y, [(.012, 0), (.0165, .008), (.0150, .040), (.0170, .072), (.012, .080)], "lockwarden_wood", "HipL", 10, "grip"))
    for k in range(5):
        g = np.linspace(0, TAU, 33); L = .115 + .012 * k; a = -1.50 - .03 * k + np.sin(g) * (.24 + .02 * k); h = z - .03 - L + np.cos(g) * L; add(rod("line", hip.point(a, h, .012 + .011 * (k % 2) + .014 * np.maximum(0, np.cos(g)) ** 3), .0085, 7, "ropewet", "HipR", False))
    # What he sells: every tally is an hour of the river. They hang in bundles from his belt, notched and written on.
    r = np.random.default_rng(5)
    for a, n in ((.62, 5), (.95, 4), (-.60, 4), (-1.02, 5)):
        p = hip.point(np.array(a), np.array(z - .035), .016); x = norm(p * [1, 1, 0]); y = np.cross(UP, x); g = np.linspace(0, TAU, 19); add(rod("ring", p + np.outer(np.cos(g) * .020, UP) + np.outer(np.sin(g) * .020, x) , .0032, 5, BRASS, "Pelvis", False)); f = "HipL" if a > 0 else "HipR"
        for i in range(n):
            b = (i - (n - 1) / 2) * .30; d = norm(-UP + y * math.sin(b) * .62 + x * (.10 + .05 * (i % 2))); L = r.uniform(.085, .125); k = p - UP * .018 + x * .005 * (i % 3); add(shade(beam("tally", [k, k + d * L * .5, k + d * L], .024, .0045, x + y * r.normal(0, .3), "lockwarden_tally", f, .3, per=1, rough=.0006, seed=i), lambda v, w=r.uniform(.6, 1): np.full(len(v), w)))
            for j in range(int(r.integers(2, 5))):
                m = k + d * L * (.35 + .14 * j) + x * .0030; add(beam("notch", [m - y * .008, m + y * .008], .0030, .0014, x, "ink", f, .2))


def head(o):
    """A face the river had for a long time: hollow, grey, with a beard like weed, under a sou'wester whose brim runs far down his neck."""
    H, t = o.H, o.t; add = o.add; rd, c, top = skull(t); rng = np.random.default_rng(3); rows, cols = 24, 72; a = np.linspace(0, TAU, cols, endpoint=False); rim = .036; high = top + .026; R = rd.radius(a, np.full(cols, rim)) + .012; back = .5 - .5 * np.cos(a); v = []
    wide = .058 + .050 * np.sin(a) ** 2 + .120 * back ** 3; drop = -.004 + .030 * np.sin(a) ** 2 + .095 * back ** 2.4; wave = .006 * np.sin(a * 5 + 1) + .004 * np.sin(a * 9)
    for u in np.linspace(1, 0, 9):
        v.append(np.stack([rd.at[0] + (R + wide * u) * np.cos(a), (R + wide * u) * np.sin(a), rd.at[2] + rim - drop * u ** 1.5 + wave * u - .010 * (u > .98)], 1))
    for u in np.linspace(.08, 1, 14):
        k = (1 - u ** 2.6) ** (1 / 2.6); seam = .0035 * np.exp(-((np.mod(a / TAU * 6, 1) - .5) / .06) ** 2); v.append(np.stack([rd.at[0] + (R * k + seam) * np.cos(a), (R * k + seam) * np.sin(a), np.full(cols, rd.at[2] + rim + (high - rim) * u)], 1))
    n = len(v); g = np.array(v); g[..., 2] -= .16 * (g[..., 0] - rd.at[0]) * (g[..., 0] > rd.at[0]); cap = Patch(lambda x, y: np.concatenate([g, g[:, :1]], 1)[::-1].reshape(-1, 3), rd.at + [0, 0, .03], cols + 1, n); hat = cap.shell("hat", "lockwarden_hat", .0045, "Head", .8, 11); worn(hat, dark=.4, gain=1.4); shade(hat, lambda p: 1 - .30 * smooth(noise(p * 100, 5, 9), 0, .5)); add(hat, rod("hem", np.vstack([g[0], g[0][:1]]), .0045, 6, "lockwarden_hat", "Head", False))
    b = rd.point(np.linspace(0, TAU, 49), np.full(49, rim + .012), .0165); b[:, 2] -= .16 * np.maximum(b[:, 0] - rd.at[0], 0); add(beam("band", b, .022, .004, (b - rd.at) * [1, 1, 0], "leather", "Head", .3, per=1)); add(lathe(rd.point(np.array(0.0), np.array(rim + .008), .018), [1, 0, .25], [(.022, -.004), (.024, .003), (.015, .007), (.012, .005), (0, .009)], BRASS, "Head", 14))
    # Beard and hair in wet locks.
    m = o.t.h.tail["oris01"] * .8 + o.t.h.tail["oris05"] * .2; face = Piece("f", o.h.v, t.body_f, "x"); chin = lambda c_, n_: (c_[:, 2] < m[2] - .012) & (c_[:, 2] > m[2] - .075) & (c_[:, 0] > c[0] + .012) & (np.abs(c_[:, 1]) < .062) & (n_[:, 2] < .4); cheek = lambda c_, n_: (np.abs(c_[:, 1]) > .030) & (np.abs(c_[:, 1]) < .085) & (c_[:, 2] < m[2] + .012 + .55 * (np.abs(c_[:, 1]) - .030)) & (c_[:, 2] > m[2] - .06) & (c_[:, 0] > c[0] - .020); lip = lambda c_, n_: (c_[:, 2] > m[2] + .004) & (c_[:, 2] < m[2] + .016) & (c_[:, 0] > m[0] - .02) & (np.abs(c_[:, 1]) < .030)
    p, q = scatter(face, 360, rng, chin); add(pelt("beard", "lockwarden_beard", p, q, lambda x, y: np.stack([np.full(len(x), .10), -x[:, 1] * 2.6, np.full(len(x), -1.0)], 1), (.14, .34), .0150, .0045, 1, "Head", .16, 1.8, 6, .07)); p, q = scatter(face, 330, rng, cheek); add(pelt("beard", "lockwarden_beard", p, q, lambda x, y: np.stack([np.full(len(x), .10), -x[:, 1] * 1.4, np.full(len(x), -1.0)], 1), (.08, .22), .0130, .0040, 2, "Head", .12, 1.6, 5, .09))
    p, q = scatter(face, 70, rng, lip); add(pelt("beard", "lockwarden_beard", p, q, lambda x, y: np.stack([np.full(len(x), .02), np.sign(x[:, 1]) * .8, np.full(len(x), -1.0)], 1), (.06, .13), .0110, .0038, 3, "Head", .04, 2.4, 5, .035)); g = np.linspace(1.30, TAU - 1.30, 96); p = rd.point(g + rng.normal(0, .02, 96), rng.uniform(-.01, .030, 96), .004); add(pelt("hair", "lockwarden_beard", p, norm((p - rd.at) * [1, 1, 0]), [-.1, 0, -1], (.17, .36), .0150, .0042, 4, "Head", .10, 1.5, 6, .08))
    # From far away the locks are too fine to be drawn: there the beard is one tapering body.
    q = lathe(m + [-.030, 0, -.012], [.05, 0, -1], [(0, -.028), (.040, -.018), (.054, .012), (.056, .055), (.046, .115), (.032, .185), (.017, .250), (0, .300)], "lockwarden_beard", "Head", 9); q.v[:, 0] = m[0] - .026 + (q.v[:, 0] - m[0] + .026) * .62; q.name = "beard"; q.after = q.paint = 2; add(q)
    for s in (1, -1):  # heavy brows that hang over the eyes
        e = H["eye.L"] * [1, s, 1]; brow = lambda c_, n_: (np.abs(c_[:, 2] - e[2] - .0175 - .10 * (c_[:, 1] - e[1]) * -s * .9) < .0055) & (np.abs(c_[:, 1] - e[1]) < .024) & (c_[:, 0] > e[0] - .012); p, q = scatter(face, 46, rng, brow); add(pelt("brow", "lockwarden_beard", p, q, [.1, s * .75, -.35], (.018, .036), .0052, .0022, 5 + s, "Head", .45, 1.0, 4, .16))
    return dict(tone=(.50, .515, .46), brow=(.50, .52, .46), blush=-.22, seed=41, age=1.0, brow_thick=2.0, liner=1.1, lips=(.30, .32, .31)), dict(iris=(.62, .72, .70))


def plank_work(p):
    """Grain that stands up where the soft wood has been washed out."""
    return .20 * noise(p * [1, 1, .075], .9, 5) + .10 * noise(p * [1, 1, .12], .45, 6) + .22 * noise(p, 6, 7)


def wet(p, name, follow, tris=None):
    """Cuts a timber at the river's mark: faded paint or bare wood above, black green wood below."""
    worn(p, .012, .40, 1.2); p.grain = 2.6; p.follow = follow; m = lambda c, n: c[:, 2] + .030 * noise(c * 100, 5, 71) + .014 * noise(c * 100, 1.8, 72) < TIDE; p.tone = p.tone * (1 - .45 * smooth(noise(p.v * [100, 100, 40], 9, 73), .0, .55)) * (.55 + .45 * smooth(p.v[:, 2], TIDE, TIDE + .22)) if name == "leaf" else p.tone; low = split(p, m, SUNK, name); shade(low[0], lambda v: .62 + .38 * smooth(v[:, 2], SILL, TIDE)); return low


def boards(leaf, s, x0, y0, y1, wide, follow):
    """The leaf for every distance. Thinned as far as the last one asks for, its boards melt and let the sky through, so there it is made of plain boards."""
    out = []
    for p in leaf:
        q = lighter(p, .28); p.paint = .5; q.after = q.paint = 1; out += [p, q]
    far = []; y = lambda v: s * v / 100; X = np.array([1.0, 0, 0])
    for i in range(4):
        c = y(y0 + wide * (i + .5))
        for lo, hi, mat, tone in ((TIDE - .005, TOP - .01, RED, (.95, .72, 1.0, .82)[i]), (SILL + .02, TIDE + .005, SUNK, .8)):
            q = beam("far", [[(x0 + 1.2) / 100, c, lo], [(x0 + 1.2) / 100, c, hi]], wide / 100 - .004, .031, X, mat, follow, .1); q.tone = np.full(len(q.v), tone); far.append(q)
    for z in (113, 146, 179, 203):
        q = beam("far", [[(x0 - 2.2) / 100, y(y0), z / 100], [(x0 - 2.2) / 100, y(y1), z / 100]], .070, .042, X, RED if z > TIDE * 100 else SUNK, follow, .1); far.append(q)
    for q in far:
        q.after = q.paint = 2; q.grain = 2.6
    return out + far


def gate(o):
    """Posts, sill, a yoke board across his shoulders, and two leaves with their balance beams."""
    H = o.H; add = o.add; x0 = GATE * 100; rng = np.random.default_rng(11); hinges = {1: "LidL", -1: "LidR"}
    for s, sd in ((1, "L"), (-1, "R")):
        # A post with a hollow that the leaf turns in.
        b = Block((x0 - 9, min(s * 29, s * 44), 96), (x0 + 10, max(s * 29, s * 44), 212), .6); b.add(Bar((x0, s * POST * 100, 153), (5.2, 4.9, 54.5), None, .7), 1).add(Bar((x0, s * POST * 100, 103), (6.6, 6.2, 5.5), None, .8), .8).cut(Line([(x0, s * 30.3, 90), (x0, s * 30.3, 215)], [3.0, 3.0]), .6).ripple(plank_work); b.facet(5.0, 7 + s, lambda p: smooth(noise(p, 9, 15), .1, .4), .30); add(wet(b.piece("post", WOOD, 3400, "Chest", 1), "post", "Chest")); at = np.array([GATE, s * POST, 0])
        for z, h in ((1.985, .034), (1.165, .030)):  # iron round the post
            w = .0555; k = np.array([(1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1)]) * [w, w - .002]; line = np.stack([at[0] + k[:, 0], at[1] + k[:, 1], np.full(5, z)], 1); q = [beam("strap", [line[i], line[i + 1]], h, .009, line[i] + line[i + 1] - 2 * (at + [0, 0, z]), IRON, "Chest", .2) for i in range(4)]; add([shade(x, lambda v: np.full(len(v), .85)) for x in q])
        add(lathe(at + [0, 0, 2.072], UP, [(.066, -.014), (.069, .004), (.052, .018), (.030, .024), (.026, .050), (.034, .056), (.030, .074), (0, .082)], BRASS, "Chest", 14, "cap", ridge=.02, ridges=4))
        # The leaf: four boards, a frame behind them, and a brace.
        y0, y1 = .35, 100 * HINGE; b = Block((x0 - 9, min(s * -1, s * 36), SILL * 100 - 4), (x0 + 8, max(s * -1, s * 36), TOP * 100 + 5), .5); wide = (y1 - y0) / 4; r = np.random.default_rng(20 + s)
        for i in range(4):
            top = TOP * 100 - 1.0 - (i in (1, 3)) * r.uniform(0, 1.0); foot = SILL * 100 + 1.5 + r.uniform(0, 3.5); b.add(Bar((x0 + 1.2 + r.uniform(-.25, .25), s * (y0 + wide * (i + .5)), (top + foot) / 2), (1.55, wide / 2 - .16, (top - foot) / 2), turn([1, 0, 0], r.uniform(-.25, .25)), .35), .05)
        for z in (113, 146, 179, 203):
            b.add(Bar((x0 - 2.2, s * (y0 + y1) / 2, z), (2.1, (y1 - y0) / 2 - .2, 3.6), None, .5), .3)
        for z0, z1 in ((116, 143), (149, 176)):
            u = np.array([0, s * (y1 - y0 - 3), z1 - z0]); L = np.linalg.norm(u); b.add(Bar((x0 - 2.4, s * (y0 + y1) / 2, (z0 + z1) / 2), (1.7, 2.6, L / 2), np.stack([[1, 0, 0], np.cross(norm(u), [1, 0, 0]), norm(u)]), .4), .3)
        b.add(Line([(x0, s * 30.3, SILL * 100 + 1), (x0, s * 30.3, TOP * 100 + 2)], [2.5, 2.5]), .5); b.cut(Bar((x0, s * 15, 128), (12, 6.0, 7.0), None, .8), .4)  # a hatch for the water
        b.ripple(plank_work); b.ripple(lambda p: -.9 * smooth(noise(p * [1, 1, .25], 2.6, 30 + s), .15, .6) * smooth(-p[:, 2], -SILL * 100 - 16, -SILL * 100)); leaf = b.piece("leaf", RED, 11000, hinges[s], 1); add(boards(wet(leaf, "leaf", hinges[s]), s, x0, y0, y1, wide, hinges[s]))
        for y in np.linspace(10.6, 19.4, 5):  # bars in the hatch, and light behind them
            add(rod("bar", np.array([(x0 + .8, s * y, 120), (x0 + .8, s * y, 136)]) / 100, .0052, 6, IRON, hinges[s]))
        for z, L in ((2.000, .235), (1.700, .215), (1.235, .225)):  # strap hinges, front and back
            for x in (.0325, -.0475):
                p = np.array([GATE + x, s * HINGE, z]); add(beam("strap", [p + [0, s * .012, 0], p - [0, s * L * .55, 0], p - [0, s * L, 0]], [.040, .034, .020], .008, (1, 0, 0), IRON, hinges[s], .25, per=1)); k = np.linspace(.03, L - .02, 5); add(studs(p + np.stack([np.full(5, math.copysign(.004, x)), -s * k, np.zeros(5)], 1), np.tile([math.copysign(1, x), 0, 0], (5, 1)), .0068, IRON, hinges[s]))
            add(lathe([GATE, s * HINGE, z - .030], UP, [(.0, 0), (.030, .0), (.032, .008), (.032, .052), (.030, .060), (0, .060)], BRASS, hinges[s], 12, "knuckle"))
        # The river's light where the leaves meet.
        z = np.linspace(SILL + .03, TIDE - .01, 22); w = .0045 * (.35 + np.clip(noise(np.stack([z * 0, z * 0 + s, z * 100], 1), 5, 44) + .5, 0, 1.4)); add(rod("glint", np.stack([np.full(22, GATE + .006), np.full(22, s * .0016), z], 1), w, 6, "lockwarden_water", hinges[s]))
        beam_(o, s, hinges[s])
    b = Block((x0 - 9, -46, 94), (x0 + 10, 46, 108), .6); b.add(Bar((x0, 0, 100.4), (6.4, 42.5, 3.6), None, .8), 1).ripple(lambda p: .20 * noise(p * [1, .08, 1], .9, 5) + .2 * noise(p, 6, 7)); b.cut(Bar((x0 - .5, 0, 104.4), (3.4, 31, 1.0), None, .2), .2); add(wet(b.piece("sill", WOOD, 2200, "Chest", 1), "sill", "Chest")[0:])
    b = Block((x0 + 1, -42, 129), (x0 + 16, 42, 150), .6); b.add(Bar((x0 + 7.6, 0, 139.5), (1.9, 38, 5.6), None, .6), 1); [b.add(Bar((x0 + 5.0, q * 35.5, 139.5), (3.6, 3.6, 7.0), None, .6), .6) for q in (1, -1)]; b.ripple(lambda p: .20 * noise(p * [1, .08, 1], .9, 5) + .2 * noise(p, 6, 7)); q = b.piece("yoke", WOOD, 2200, "Chest", 1); add(wet(q, "yoke", "Chest"))
    for y in (.13, -.13):
        for z in (1.375, 1.415):
            add(studs(np.array([[GATE + .097, y, z]]), np.array([[1.0, 0, 0]]), .009, IRON, "Chest"))
    # Weed hangs from the sill, shells sit where the river reaches.
    r = np.random.default_rng(9); n = 74; y = r.uniform(-.42, .42, n); q = np.stack([GATE + r.choice([-.062, .062], n), y, r.uniform(.975, 1.03, n)], 1); add(pelt("weed", "weed", q, np.stack([np.sign(q[:, 0] - GATE), 0 * y, 0 * y], 1), [0, 0, -1], (.08, .30), .020, .003, 6, "Chest", .10, 1.5, 6, .14))
    for s, sd in ((1, "L"), (-1, "R")):
        m = 34; z = r.uniform(SILL + .03, TIDE - .02, m); q = np.stack([GATE + r.choice([-.055, .055], m), s * r.uniform(.325, .400, m), z], 1); add(pelt("weed", "weed", q, np.stack([np.sign(q[:, 0] - GATE), 0 * z, 0 * z], 1), [0, 0, -1], (.06, .20), .018, .003, 7 + s, "Chest", .12, 1.5, 5, .16)); q = q[:26] + r.normal(0, .010, (26, 3)) * [0, 1, 1]; add(barnacles(q, np.stack([np.sign(q[:, 0] - GATE), 0 * q[:, 0], 0 * q[:, 0]], 1), (.007, .016), 3 + s, follow="Chest"))
        m = 26; q = np.stack([np.where(r.random(m) < .5, GATE + .030, GATE - .046), s * r.uniform(.02, .28, m), r.uniform(SILL + .08, TIDE + .01, m)], 1); add(pelt("weed", "weedpale", q, np.stack([np.sign(q[:, 0] - GATE), 0 * q[:, 0], 0 * q[:, 0]], 1), [0, 0, -1], (.05, .17), .015, .0026, 12 + s, hinges[s], .10, 1.5, 5, .14))


def beam_(o, s, follow):
    """The balance beam on top of a leaf. It is heavier at its far end, because that is what moves the river."""
    b = Block((-12, -4, -10), (12, 88, 12), .6); L = 82
    for i in range(12):
        u0, u1 = i / 12, (i + 1) / 12; m = (u0 + u1) / 2; w = 3.6 + 2.6 * m ** 1.5; b.add(Bar((0, m * L, 1.6 * m * m), (w, L / 24 + .7, w * .92), None, .9), .9)
    b.ripple(lambda p: .22 * noise(p * [1, .07, 1], .9, 5) + .10 * noise(p * [1, .12, 1], .45, 6) + .3 * noise(p, 7, 7)); b.facet(5.0, 31 + s, lambda p: smooth(noise(p, 9, 16 + s), .12, .4) * smooth(p[:, 1], 6, 12) * (1 - smooth(p[:, 1], 70, 76)), .3); q = b.piece("balance", WOOD, 3600, follow, 1); q.grain = 2.6; worn(q, .012, .42, 1.2); at = np.array([GATE, s * .012, TOP + .046]); q.uv = None
    if s < 0:
        q.v = q.v * [1, -1, 1]; q.f = [list(f)[::-1] for f in q.f]
    q.v = q.v + at; o.add(turned(q, s)); far = at + [0, s * L * .01, .016]
    for y, w, h in ((.775, .1235, .040), (.350, .088, .030), (HINGE - .012, .084, .044)):
        c = at + [0, s * y, .016 * (y / .82) ** 2]; k = np.array([(1, 1), (-1, 1), (-1, -1), (1, -1), (1, 1)]) * w * .5; line = np.stack([c[0] + k[:, 0], np.full(5, c[1]), c[2] + k[:, 1] * .93], 1); o.add([beam("strap", [line[i], line[i + 1]], h, .009, (line[i] + line[i + 1]) * .5 - c, IRON, follow, .2) for i in range(4)])
    g = np.linspace(-math.pi * .5, math.pi * .5, 11); c = at + [0, s * .600, -.040]; o.add(rod("grip", c + np.stack([0 * g, np.sin(g) * .070, -np.cos(g) * .060], 1), .0085, 7, BRASS, follow)).keep = 3
    o.add(lathe(at + [0, s * (HINGE - .012), .044], UP, [(.030, -.006), (.032, .010), (.022, .016), (.016, .030), (.020, .036), (0, .046)], BRASS, follow, 12, "pin"))


def turned(p, s):
    """Texture coordinates for a timber that lies across, so that its grain runs along it."""
    q = p.v[:, [0, 2, 1]]; n = normals(p.v, p.f); p.uv = []
    for f in p.f:
        a = int(np.abs(n[f].sum(0)).argmax()); i = {0: 2, 2: 0, 1: 0}[a]; p.uv.append(np.stack([p.v[f][:, i], p.v[f][:, 1] if a != 1 else p.v[f][:, 2]], 1) * 2.6 + a * .37)
    return p


def hung(o):
    """Two irons reach out behind the posts. On the left hangs the lantern that the boats follow, on the right the vessel that counts the hours, drop by drop."""
    add = o.add
    for s in (1, -1):
        f, top, end = o.hang("Back", (-8, -47 * s, 28), 36, .7); a = np.array([GATE - .02, s * (POST + .02), 1.90]); add(rod("iron", [a, a + [-.03, s * .04, .035], top + [.01, -s * .02, .022], top + [0, 0, .006], top + [0, s * .012, -.004]], [.011, .010, .009, .008, .005], 8, IRON, "Chest")); add(chain(np.array([top, top - [0, 0, .11]]), .024, .0042, BRASS, f)); at = top - [0, 0, .125]
        if s > 0:
            add(lathe(at, -UP, [(.0, -.012), (.012, -.010), (.016, 0), (.040, .016), (.074, .034), (.078, .044), (.060, .048)], BRASS, f, 8, "roof")); add(lathe(at, -UP, [(.040, .050), (.047, .085), (.044, .150), (.034, .168)], "lockwarden_lamp", f, 10, "flame")); add(lathe(at, -UP, [(.058, .166), (.066, .172), (.066, .186), (.048, .200), (.022, .214), (.010, .232), (0, .236)], BRASS, f, 8, "foot"))
            for i in range(8):
                g = TAU * i / 8; d = np.array([math.cos(g), math.sin(g), 0]); add(rod("cage", [at + d * .062 - UP * .044, at + d * .067 - UP * .11, at + d * .060 - UP * .172], .0042, 5, IRON, f))
            for z in (.082, .130):
                g = np.linspace(0, TAU, 21); add(rod("cage", at + np.stack([.0655 * np.cos(g), .0655 * np.sin(g), np.full(21, -z)], 1), .0034, 5, IRON, f, False))
        else:
            add(shade(lathe(at, -UP, [(.052, .018), (.058, .014), (.062, .022), (.056, .030), (.066, .070), (.068, .120), (.060, .165), (.040, .196), (.018, .212), (.009, .216), (.008, .232), (0, .233)], BRASS, f, 20, "vessel"), lambda v: np.full(len(v), .9))).keep = 3; add(lathe(at, -UP, [(.0, .024), (.054, .024)], "lockwarden_water", f, 16, "water"))
            for z, r in ((.062, .0675), (.094, .0705), (.126, .0705), (.158, .0645)):
                g = np.linspace(0, TAU, 25); add(rod("hour", at + np.stack([r * np.cos(g), r * np.sin(g), np.full(25, -z)], 1), .0032, 5, "tarnish", f, False))
            for i in range(3):
                g = TAU * i / 3 + .4; d = np.array([math.cos(g), math.sin(g), 0]); add(rod("sling", [at + [0, 0, .010], at + d * .036 - UP * .002, at + d * .058 - UP * .020], .0032, 5, BRASS, f))
