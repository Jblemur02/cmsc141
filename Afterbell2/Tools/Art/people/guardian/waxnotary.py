"""The Wax Notary: a man in black who has signed so much that he runs. Ivory wax drips from his face, his shoulders and the brim of a tall hat full
of candles. A stole of red wax hangs from his neck, the great seal sits on his breast, and he carries every deed he ever closed behind his hips."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, on_arm, sleeve, surface, tuck
from guardian.copperherdsman import bar, crust
from guardian.sandauditor import column, feather, like
from mathutils import Vector
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import ConvexHull

LOOK, SHARES = "WaxNotary", (.95, .235, .080)
FABRIC.update({
    "waxnotary_wax": ("Plain", (.70, .54, .32), .42, 0, 0), "waxnotary_candle": ("Plain", (.78, .64, .43), .50, 0, 0), "waxnotary_red": ("Plain", (.24, .008, .007), .34, 0, 0), "waxnotary_robe": ("Cloth", (.026, .024, .029), .95, 0, 1), "waxnotary_felt": ("Cloth", (.021, .019, .021), .80, 0, 1),
    "waxnotary_sash": ("Cloth", (.23, .018, .015), .9, 0, 1), "waxnotary_paper": ("Paper", (.78, .68, .49), 1.0, 0, .5), "waxnotary_old": ("Paper", (.55, .44, .28), 1.0, 0, .5), "waxnotary_ink": ("Plain", (.018, .015, .016), .8, 0, .5), "waxnotary_gilt": ("Plain", (1.0, .64, .22), .50, 1, 0),
    "waxnotary_brass": ("Bronze", (1.05, .90, .62), .75, 1, 0), "waxnotary_flame": ("Glow", (1.0, .46, .10), 4.2, 0, 0), "waxnotary_ember": ("Glow", (1.0, .22, .04), 4.5, 0, 0), "waxnotary_hollow": ("Plain", (.012, .008, .006), 1.0, 0, 0), "waxnotary_quill": ("Hair", (.13, .12, .13), .75, 0, 1), "waxnotary_tip": ("Hair", (.60, .54, .44), .85, 0, 1),
    "waxnotary_handle": ("Timber", (.75, .40, .28), .6, 0, .5),
})
WAX, CANDLE, RED, ROBE, FELT, PAPER, INK, GILT, BRASS = ("waxnotary_" + n for n in ("wax", "candle", "red", "robe", "felt", "paper", "ink", "gilt", "brass"))
X, Y = np.array([1.0, 0, 0]), np.array([0, 1.0, 0])


def make(_):
    o = Colossus(1.78, .62, 1.0, 22, (29, 27, 19), gender=1, age=.7, muscle=.45, weight=.40, height=.5, ideal=.4)
    robe(o); mantle(o); deed(o); stole(o); great(o); face(o); hat(o); grip(o); belt(o); scrolls(o); return o.done()


class Disc:
    """A poured disc across the X axis: `edge` gives its radius for every angle."""

    def __init__(self, at, r, half, edge=None, round_=.8):
        self.at, self.r, self.h, self.e, self.k = np.asarray(at, float), r, half, edge or (lambda a: 0 * a), round_; m = np.array([half + 4, r + 5, r + 5]); self.lo, self.hi = self.at - m, self.at + m

    def __call__(self, p):
        q = p - self.at; a = np.arctan2(q[:, 2], q[:, 1]); u = np.hypot(q[:, 1], q[:, 2]) - self.r - self.e(a) + self.k; v = np.abs(q[:, 0]) - self.h + self.k; return np.hypot(np.maximum(u, 0), np.maximum(v, 0)) + np.minimum(np.maximum(u, v), 0) - self.k


def ripe(p, dark=.40):
    """Wax is lighter where it is thin and darker in every fold."""
    return worn(p, .010, dark, 1.0)


def drops(points, length, r, mat, follow, seed=0, sides=5, keep=1.0, name="drip"):
    """Runs of wax that hang free, each with a bead at its end."""
    rng = np.random.default_rng(seed); parts, uv = [], []
    for p in points:
        L = rng.uniform(*length); w = r * rng.uniform(.7, 1.25); d = rod(name, [p + UP * w, p - UP * L * .30, p - UP * L * .72, p - UP * (L - w), p - UP * (L + w * .3), p - UP * (L + w * 1.1)], [w * 1.3, w * .85, w * .62, w * 1.05, w * .95, w * .30], sides, mat, follow); parts.append((d.v, d.f)); uv += d.uv
    q = join(name, parts, mat, follow, keep); q.uv = uv; q.light = .25; q.keep = min(keep, .75); return q


def candle(at, up, h, r, seed, follow="Head", bones=None, lit=True):
    """One candle: it has run, its top is a little cup, and it burns."""
    rng = np.random.default_rng(seed); up = norm(np.asarray(up, float)); at = np.asarray(at, float); x = norm(np.cross(up, [.3, .9, .1])); y = np.cross(up, x); out = [lathe(at, up, [(r * 1.45, -.010), (r * 1.20, .004), (r * .98, h * .25), (r * .95, h * .70), (r * 1.06, h - .004), (r * .95, h), (r * .60, h - .005), (0, h - .007)], CANDLE, follow, 12, "candle")]
    for a in np.arange(5) * TAU / 5 + rng.uniform(0, TAU) + rng.normal(0, .25, 5):
        L = h * rng.uniform(.25, .95); d = x * math.cos(a) + y * math.sin(a); w = r * rng.uniform(.16, .27); line = [at + up * (h - z) + d * r * k for z, k in ((-.001, .92), (.012, 1.05), (L * .6, 1.0), (L - w, 1.02), (L + w * .8, 1.0))]; out.append(rod("run", line, [w * .8, w, w * .75, w * 1.45, w * .4], 6, CANDLE, follow))
    top = at + up * (h - .006); out.append(rod("wick", [top, top + up * .012 + x * .001], [.0014, .0012], 4, INK, follow))
    if lit:
        f = lathe(top + up * .008, up, [(0, -.004), (.0050, .002), (.0078, .012), (.0062, .024), (.0030, .036), (0, .050)], "waxnotary_flame", follow, 8, "flame"); f.keep = 3; out.append(f)
    for p in out:
        if p.name in ("candle", "run"):
            z = (p.v - at) @ up; p.tone = np.clip(.62 + .38 * z / h, .5, 1); p.light = .5
        if p.name == "candle":
            p.keep = 2
        if bones is not None:
            p.follow = "body"; p.bones = np.tile(bones, (len(p.v), 1))
    return out


def stamp(at, out, r, follow, seed=0, mat=RED, high=.006, gilt=True):
    """A small seal: a pressed drop of wax with a raised cross in it."""
    rng = np.random.default_rng(seed); at, out = np.asarray(at, float), norm(np.asarray(out, float)); q = lathe(at, out, [(r * .9, -high * .8), (r * 1.05, 0), (r * 1.02, high * .8), (r * .88, high * 1.15), (r * .76, high * .95), (r * .72, high * .45), (0, high * .45)], mat, follow, 18, "stamp"); d = q.v - at; h = d @ out; d = d - np.outer(h, out); a = np.arctan2(d @ norm(np.cross(out, [.1, .2, 1.0])), d[:, 2]); q.v = q.v + d * (.10 * np.sin(a * 3 + seed) + .06 * np.sin(a * 5 + 2 * seed))[:, None] * (h < high)[:, None]; res = [q]
    x = norm(np.cross(UP + out * .01, out)); y = np.cross(out, x); m = GILT if gilt else mat; c = at + out * high * .75
    for a, b in ((x * .52, y * 0), (y * .52, x * 0), (x * .26 + y * .30, x * -.26 + y * .30)):
        p0, p1 = (c - (a - b) * r, c + (a - b) * r) if not b.any() else (c + a * r, c + b * r); res.append(beam("device", [p0, p1], r * .15, high * .8, out, m, follow, .3))
    return res


def script(patch, rows, seed, follow, u0=.10, u1=.90, v0=.08, v1=.92, wide=.0021, tall=.40, like_=None, paint=1):
    """Handwriting: words of loops, line under line, with the last line of every clause left short."""
    r = np.random.default_rng(seed); out = []; W, H = np.linalg.norm(patch.gu, axis=-1).mean(), np.linalg.norm(patch.gv, axis=-1).mean(); dv = (v1 - v0) / rows; step = dv * H / W * .26
    for i in range(rows):
        v = v0 + dv * (i + .5); u = u0; end = u1 - (r.uniform(.2, .5) if i % 4 == 3 else r.uniform(0, .04))
        while u < end - step * 2:
            n = int(r.integers(5, 17)); n = min(n, int((end - u) / step)); k = np.arange(n + 1); z = np.where(k % 2, 1, -1) * r.uniform(.35, 1.0, n + 1) * dv * tall * .5; z[r.integers(0, n + 1)] *= 1.9; out.append(patch.ribbon("script", u + step * k + step * .3 * np.sin(k * 1.7), v + z, wide * r.uniform(.8, 1.2), INK, follow, .0011)); u += step * (n + 2.6)
    for p in out:
        p.paint = paint
        if like_ is not None:
            like(p, like_)
    return out


def robe(o):
    """The black gown: a close body, wide sleeves, a skirt to the ground whose hem has stood in red wax."""
    t = o.t; rng = np.random.default_rng(5); o.top(ROBE, .42, .016, .004, keep=.20); o.sleeve_ = [o.add(sleeve(t, s, ROBE, .02, 1.90, .135, .25, .011)) for s in "LR"]
    for p in o.sleeve_:
        s = p.name[-1]; tuck(o.shirt, p, .05, only=on_arm(t, o.shirt.v, s)); o.add(o.only(Piece("hem", *t.tube(p.v.reshape(30, 44, 3)[-1][list(range(44)) + [0]], .0062, 6, cap=False), RED), "arm" + s, "fore" + s)).keep = .8; o.only(p, "arm" + s, "fore" + s); shade(p, lambda v: .72 + .28 * smooth(noise(v * 100, 7, 3), -.5, .5)); rim = p.v.reshape(30, 44, 3)[-1]; low = np.argsort(rim[:, 2])[:18]; q = drops(rim[low] - UP * .002, (.012, .060), .0052, RED, "body", 11); o.add(o.only(q, "arm" + s, "fore" + s))
        f = o.add(crust(p, lambda c: .55 * noise(c * 100, 3.2, 8) - 1.0 + 1.9 * smooth(-np.linalg.norm(c[:, None] - rim[None], axis=2).min(1), -.055, 0), RED, .0032, "dipped", .3)); f.tone = np.ones(len(f.v))
    arm = np.where(np.char.startswith(t.part, "arm"), t.t, np.where(np.char.startswith(t.part, "fore"), 1 + t.t, np.where(np.char.startswith(t.part, "hand"), 9, -1.0))); v, f = t.cut((arm > 1.45) & (arm < 1.99), np.full(len(t.v), -.0025), 1, 2); q = Piece("forearm", v, f, WAX, keep=.7); q.v = q.v + normals(q.v, q.f) * (.0012 * noise(q.v * [100, 100, 40], 1.6, 9))[:, None]; o.add(ripe(q))
    high, low = o.waist + .020, .040; trunk = t.v[(np.abs(t.v[:, 1]) < .20) & (t.v[:, 2] < 1.2) & (t.v[:, 2] > .4)]; calves = t.v[(t.v[:, 2] < .62) & (t.v[:, 2] > .16)]
    s = t.skirt(ROBE, high, low, 1.75, 0, 19, .095, .02, 30, [trunk, calves], .55, 1.8, 60, 176, name="robe"); s.v[:, 0] -= .035 * smooth(.95 - s.v[:, 2], 0, .60) * smooth(-s.v[:, 0], -.04, .06); s.v[:, 1] *= 1 + .08 * smooth(.95 - s.v[:, 2], 0, .60); o.add(column(o, s)); o.robe = o.skirt = s; worn(s, .02, .25, .6)
    around = lambda c: np.stack([np.arctan2(c[:, 1], c[:, 0]) * 24, 0 * c[:, 0], c[:, 2] * 0], 1); line = lambda c: .125 + .050 * noise(around(c), 9, 41) + .055 * np.maximum(0, noise(around(c), 2.6, 42)) + .012 * noise(c * 100, 1.2, 43)
    d = o.add(crust(s, lambda c: (line(c) - c[:, 2]) * 20, RED, .0042, "dipped", .3)); d.tone = np.clip(.75 + .25 * noise(d.v * 100, 3, 6), 0, 1); d.keep = .9
    edge = s.v.reshape(60, 176, 3)[-1]; o.add(column(o, drops(edge[rng.permutation(176)[:58]], (.006, .026), .0060, RED, "body", 12)))
    for mat, seed, cut in ((WAX, 51, .62), (RED, 57, .72)):  # what has fallen on him in the course of business
        o.add(crust(s, lambda c: noise(c * [100, 100, 38], 2.2, seed) + .35 * noise(c * 100, 7, seed + 1) - cut - .5 * smooth(-c[:, 0], -.02, .05), mat, .0030, "spill", .3))
    tree = Round(t, [s.v], [0, 0, 0], UP, np.linspace(.30, 1.06, 20), pad=.0, reach=.5, near=.02, ease=2); z = np.linspace(1.03, .34, 26); p = tree.point(0 * z, z, .003); o.add(column(o, rod("placket", p, .0042, 6, "waxnotary_sash", "body"))); k = np.linspace(1.00, .42, 13); p = tree.point(0 * k, k, .007); o.add(column(o, studs(p, np.tile(X, (13, 1)), .0085, BRASS, "body", .8, 9, "button")))
    boots = len(o.out); o.boots("waxnotary_felt", .55, .003, .0); [setattr(p, "keep", p.keep * .30) for p in o.out[boots:]]; n = o.H["neck01"]; g = np.linspace(0, TAU, 45)
    P = np.array([np.stack([n[0] + .006 + (.082 + .016 * u) * np.cos(g), (.074 + .018 * u) * np.sin(g), n[2] - .030 + (.098 - .055 * smooth(np.cos(g), .55, 1)) * u], 1) for u in np.linspace(1, 0, 7)]); wall = Patch(lambda u, v: P.reshape(-1, 3), [n[0], 0, n[2] + .03], 45, 7); o.add(wall.shell("collar", FELT, .006, "Neck", 1, 7)); o.add(rod("piping", P[0], .0036, 6, "waxnotary_sash", "Neck", False)); o.add(rod("neck", [n - UP * .06, n + UP * .02, o.H["head"] + UP * .02], [.062, .060, .056], 16, WAX, "Neck"))


def coat_(o, flesh, base, runs, thick):
    """How deep the wax lies at every point: a poured skin above `base` that ends in runs."""
    def T(p):
        a = np.arctan2(p[:, 1], p[:, 0] - 1.5); s = a * 16; z = p[:, 2]; b = base(a) + 1.3 * noise(np.stack([s, 0 * s, 0 * s], 1), 7, 61); d = -1.4 + (1.4 + thick * (1 + .25 * noise(p, 4, 62))) * smooth(z - b, -1.2, 1.6)
        for c, w, L, zb in runs:
            t = ((s - c + 50.27) % 100.53 - 50.27) / w; on = (np.abs(t) < 1) & (z < zb + 5); e = np.clip((z[on] - (zb - L)) / (1.3 * w), 0, 1); r = np.sqrt(1 - t[on] ** 2); h = (thick * .55 + .32 * w) * r * np.sqrt(1 - (1 - e) ** 2) + .45 * w * r * np.exp(-((z[on] - (zb - L) - 1.2 * w) / (1.0 * w)) ** 2) * (e > 0) - 1.4 * (e <= 0); d[on] = sculpt.smax(d[on], h, .35)
        return d
    return T


def mantle(o):
    """Wax from many candles has run together on his shoulders."""
    H = o.H; cm = lambda q: np.asarray(q) * 100; rng = np.random.default_rng(17); skin = Flesh(o.h.v, o.t.body_f); shirt = Flesh(o.shirt.v, o.shirt.f); neck = cm(H["neck01"]); tubes = []
    for p in o.sleeve_:
        a, e = cm(H["upperarm01." + p.name[-1]]), cm(H["lowerarm01." + p.name[-1]]); tubes.append((Flesh(p.v, p.f), a + .02 * (e - a), norm(e - a)))
    def deep(p):
        d = np.minimum(skin(p) - 1.0, np.maximum(shirt(p), p[:, 2] - neck[2]))
        for f, c, w in tubes:
            d = np.minimum(d, np.maximum(f(p), -((p - c) @ w)))
        return d
    runs = []
    for c in np.arange(-50, 50, 2.75):
        c = c + rng.uniform(-.8, .8); a = c / 16; side = math.sin(a) ** 2; back = max(0, -math.cos(a)); runs.append((c, rng.uniform(.85, 1.6), rng.choice([rng.uniform(1.5, 5), rng.uniform(5, 8 + 3 * side + 9 * back)]), 144.5 - 2.6 * side - 1.5 * back))
    T = coat_(o, None, lambda a: 145.5 - 2.6 * np.sin(a) ** 2 - 2.0 * np.maximum(0, -np.cos(a)), runs, .95); b = Block((-19, -30, 114), (22, 30, 157), .55); p, n = b.at(); near = np.full(len(p), 9.0); q = np.abs(np.minimum(skin.tree.query(p)[0], shirt.tree.query(p)[0])) < 7; near[q] = deep(p[q]) - T(p[q]); b.d = near.reshape(n).astype(np.float32); b.soften(.35)
    m = b.piece("mantle", WAX, 60000); c = np.array([m.v[f].mean(0) for f in m.f]) * 100; keep = (deep(c) > -.12) & ~((np.hypot(c[:, 0] - neck[0], c[:, 1]) < 6.5) & (c[:, 2] > 148)); m.f = [f for f, k in zip(m.f, keep) if k]; tidy(m); m = whole(m); m = thin("mantle", m.v, np.array(m.f), 11500, WAX); o.only(m, "torso", "armL", "armR"); ripe(m); o.add(m); o.mantle = m
    k = 0
    for s in (1, -1):  # and what is left of the candles
        for x, y, h, r in ((.045, .152, .070, .017), (-.012, .176, .118, .021), (-.058, .150, .090, .018), (.030, .205, .052, .019), (-.045, .208, .075, .016)):
            x += rng.uniform(-.008, .008); near = np.hypot(m.v[:, 0] - x, m.v[:, 1] - s * y) < .012; i = np.flatnonzero(near)[m.v[near, 2].argmax()]; h *= rng.uniform(.85, 1.15); k += 1; o.add(candle(m.v[i] - UP * .004, [rng.normal(0, .05), s * .06, 1], h, r, 70 + k, "body", m.bones[i])); o.add(like(drops(m.v[i] + np.stack([np.cos(g := np.arange(5) * TAU / 5), np.sin(g), 0 * g], 1) * r * 1.3 + UP * .004, (.010, .022), .0050, CANDLE, "body", 80 + k), m))


def whole(p):
    """Only the largest part of a piece that fell into several."""
    e = np.array([(f[i], f[i - 1]) for f in p.f for i in range(len(f))]); part = connected_components(coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (len(p.v),) * 2), False)[1]; at = part[[f[0] for f in p.f]]; most = np.bincount(at).argmax(); p.f = [f for f, k in zip(p.f, at) if k == most]; return tidy(p)


def over(line, wide, tree, lift, nv=40, nu=13, ease=3):
    """A band laid on a surface, every thread of it: its rows of points follow the shape under them."""
    line = smooth_line(line, 12); d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; line = np.stack([np.interp(np.linspace(0, d[-1], nv), d, line[:, k]) for k in range(3)], 1); hits = [tree.find_nearest(Vector(p)) for p in line]; n = np.array([np.array(h[1]) for h in hits]); n = np.where(((line - [0.0, 0, 1.40]) * n).sum(1)[:, None] < 0, -n, n)
    for _ in range(6):
        n[1:-1] = norm(.5 * n[1:-1] + .25 * (n[:-2] + n[2:]))
    side = norm(np.cross(n, norm(np.gradient(line, axis=0)))); g = np.zeros((nv, nu, 3))
    for i in range(nv):
        for j, a in enumerate(np.linspace(-.5, .5, nu)):
            q = line[i] + side[i] * a * wide; h = tree.ray_cast(Vector(q + n[i] * .06), Vector(-n[i]), .12); g[i, j] = (np.array(h[0]) if h[0] is not None else q) + n[i] * lift
    for _ in range(ease):  # it lies on the hills and bridges the valleys
        s = g.copy(); s[1:-1] = .5 * g[1:-1] + .25 * (g[:-2] + g[2:]); s[:, 1:-1] = .5 * s[:, 1:-1] + .25 * (s[:, :-2] + s[:, 2:]); up = ((s - g) * n[:, None]).sum(2, keepdims=True); g = np.where(up > 0, s, g + (s - g) * .3)
    return g, n


def deed(o):
    """A contract pinned to his back, where everyone can read it but he."""
    tree = surface([o.shirt]); g, n = over([[-.10, 0, 1.455], [-.115, 0, 1.38], [-.11, 0, 1.27], [-.105, 0, 1.17], [-.105, 0, 1.120]], .285, tree, .006, 34, 21, 6); k = np.linspace(0, 1, 34)[:, None]; g[:, :, 0] -= .030 * np.clip((k - .86) / .14, 0, 1) ** 2 + .010 * np.clip((np.abs(np.linspace(-1, 1, 21)) - .8) / .2, 0, 1)[None] ** 2 * k; p = Patch(lambda u, v: g.reshape(-1, 3), [0, 0, 1.28], 21, 34); q = p.shell("deed", PAPER, .0018, "body", 1, 40); q.light = .2; t = o.shirt; o.only(t, "torso", "armL", "armR"); like(q, o.shirt); shade(q, lambda v: (.80 + .20 * noise(v * 100, 6, 33)) * (.75 + .25 * smooth(v[:, 2], 1.13, 1.22))); o.add(q); o.deed = q
    o.add(script(p, 15, 7, "body", .09, .91, .20, .80, .0022, .42, q)); o.add([like(x, q) for x in p.line("margin", "waxnotary_sash", .010, .0024, "body", "lr", .0014)])
    c = np.array([t.v[list(f)].mean(0) for f in t.f]); hid = ((c[:, 0] < 0) & (np.abs(c[:, 1]) < .118) & (c[:, 2] > 1.155) & (c[:, 2] < 1.43)) | ((c[:, 0] > .06) & (np.abs(c[:, 1]) < .085) & (c[:, 2] > 1.20) & (c[:, 2] < 1.35)); t.f = [f for f, k in zip(t.f, hid) if not k]; t.uv = [u for u, k in zip(t.uv, hid) if not k] if t.uv is not None else None  # what he bends must not come through the paper or the seal
    for i, (u, r) in enumerate(((.24, .026), (.50, .032), (.76, .025))):
        c = p.on(np.array([u]), np.array([.885]), .001)[0]; w = norm(p._at(p.n, np.array([u]), np.array([.885])))[0]
        for s in (-1, 1):
            z = np.linspace(0, 1, 6)[:, None]; o.add(like(bar("tail", c + np.hstack([-.014 * z, s * (.004 + .016 * z), -.062 * z]) + w * .002, .013, .0014, w, "waxnotary_sash", "body", .2), q))
        for x in stamp(c, w, r, "body", 5 + i, gilt=i == 1):
            o.add(like(x, q))


def stole(o):
    """Two lengths of red wax. They cooled while they hung, and their ends never stopped running."""
    for s in (-1, 1):
        a, hook, mid = o.hang("Chest", (18.5, 10.4 * s, 2), 30, 3, (1, 0, 0), 11); b, _, end = o.below(a, 27, 3, 11); y = -s; W = .122; tree = surface([o.mantle, o.shirt]); hx, hz = hook[0], hook[2]
        g, n = over([[-.075, y * .020, 1.555], [-.055, y * .070, 1.560], [.010, y * .108, 1.555], [.085, y * .112, 1.50], [.140, y * .110, 1.40], [.165, y * .107, 1.27], [hx - .012, y * .104, hz + .04], [hx - .002, y * .104, hz - .012]], W, tree, .0045, 46, 13, 8)
        k = smooth(1.30 - g[:, :, 2:], 0, .15); g[:, :, 0:1] = np.maximum(g[:, :, 0:1], (.166 + (hx - .166) * k) * (k > 0)); up = Patch(lambda u, v: g.reshape(-1, 3), [0, 0, 1.35], 13, 46); q = up.shell("stole", RED, .0075, "body", 1, 3); o.only(q, "torso", "arm" + ("L" if y > 0 else "R")); q.tone = np.clip(.82 + .18 * noise(q.v * 100, 4, 3), 0, 1); o.add(q); lines = up.line("gilt", GILT, .012, .0034, "body", "lr", .0010); o.add([like(x, q) for x in lines])
        for j, v in enumerate((.46, .955)):
            o.add([like(x, q) for x in stamp(up.on(np.array([.5]), np.array([v]))[0], norm(up._at(up.n, np.array([.5]), np.array([v])))[0], (.034, .044)[j], "body", 30 + j)])
        L = hz - end[2]; low = Patch(lambda u, v: np.stack([hx - .012 + .010 * np.sin(v * 5) * v - .012 * (2 * u - 1) ** 2, hook[1] + (u - .5) * W * (1 + .16 * v) + .004 * np.sin(v * 6 + s), hz + .010 - (L - .02) * v + .010 * np.cos(u * 17 + s) * (v > .97)], 1), [0, hook[1], hz - L / 2], 13, 40); q = low.shell("stole", RED, .0085, a, 1, 40); q.tone = np.clip(.80 + .20 * noise(q.v * 100, 4, 5), 0, 1); w = lambda p: (setattr(p, "bones", links(p, a, b, mid[2])), p)[1]; o.add(w(q)); o.add([w(x) for x in low.line("gilt", GILT, .012, .0034, a, "lr", .0010)])
        for v in (.20, .34):
            u = np.linspace(.12, .88, 9); o.add(w(low.ribbon("gilt", u, 0 * u + v, .0030, GILT, a, .0010, None, False)))
        o.add([w(x) for x in stamp(low.on(np.array([.5]), np.array([.27]))[0], X, .026, a, 40, gilt=True)]); u = np.linspace(.5 - .30, .5 + .30, 7)
        for j, v in enumerate(np.linspace(.42, .78, 7)):  # the clauses he fights by, one above the other
            m = [(np.array([.22, .5, .78]), v), (np.array([.30, .5, .70]), v)][j % 2]; o.add(w(low.ribbon("gilt", m[0], 0 * m[0] + m[1] + (.018 * (m[0] - .5) if j % 3 else 0), .0046, GILT, a, .0010, None, False)))
        o.add([w(x) for x in stamp(low.on(np.array([.5]), np.array([.885]))[0], X, .038, a, 44)]); e = low.on(np.linspace(.04, .96, 12), np.full(12, .99)); d = drops(e - X * .003, (.014, .075), .0068, RED, b, 23 + s, 7); o.add(d); o.add(w(drops(np.concatenate([low.on(np.full(6, k), np.linspace(.25, .8, 6)) for k in (.0, 1.0)]) - X * .004, (.010, .026), .0050, RED, a, 27 + s, 6)))


def links(p, a, b, z, soft=.035):
    """Something long on two links: the upper half follows the first bone, the lower half the second."""
    w = np.zeros((len(p.v), len(person.ALL))); k = smooth(z - p.v[:, 2], -soft, soft); w[:, person.B[a]] = 1 - k; w[:, person.B[b]] = k; return w


def great(o):
    """The great seal of the house. Whoever pressed it did not wait until the wax had stopped."""
    c = np.array([18.6, 0, 127.8]); rng = np.random.default_rng(9); edge = lambda a: .9 * np.sin(3 * a + 1) + .7 * np.sin(5 * a + 2.2) + .45 * np.sin(9 * a + .5); b = Block((11.5, -16, 103), (25, 16, 144), .30); b.add(Disc(c - [.8, 0, 0], 11.6, 2.6, edge, 1.9), .1)
    for a in np.arange(13) * TAU / 13 + rng.normal(0, .1, 13):  # lobes that were squeezed out
        r = 11.4 + float(edge(np.array(a))); b.add(Ball(c + [-1.0, math.cos(a) * r, math.sin(a) * r], (2.2, *rng.uniform(1.7, 2.9, 2))), 1.4)
    for y, L in ((-8.6, 5.0), (-6.0, 10.5), (-3.2, 6.5), (-.8, 14.0), (2.0, 8.0), (4.6, 12.0), (7.3, 5.5), (9.4, 8.0)):  # runs
        z = c[2] - math.sqrt(max(1, 128 - y * y)) + 1; b.add(Line([(c[0] - .6, y, z), (c[0] - .9, y, z - L * .5), (c[0] - .8, y, z - L)], np.array([1.7, .95, 1.25]) * rng.uniform(.8, 1.1)), 1.5)
    b.add(Ring(c + [1.9, 0, 0], X, 9.6, 1.05), .8); b.cut(Disc(c + [2.6, 0, 0], 8.7, 1.5, None, .7), .5); b.ripple(lambda p: .12 * noise(p, 2.2, 4) + .05 * noise(p, .8, 5)); q = b.piece("greatseal", RED, 9500, "Chest", 1); q.f = [f for f in q.f if q.v[f, 0].mean() > .150]; tidy(q); ripe(q, .45); o.add(q)
    P = lambda y, z, x=0.0: np.array([c[0] + 1.35 + x, y, c[2] + z]) / 100; G = lambda name, line, wide, thick=.006: o.add(beam(name, line, wide, thick, X, GILT, "Chest", .3)); g = np.linspace(0, TAU, 49); o.add(rod("ring", np.array([P(7.9 * math.cos(a), 7.9 * math.sin(a)) for a in g]), .0030, 6, GILT, "Chest", False))
    for i in range(17):  # an inscription nobody has ever been able to read twice
        a = TAU * i / 17; m = np.array([math.cos(a), math.sin(a)]) * 6.55; u, w = m / 6.55, np.array([-math.sin(a), math.cos(a)]); f = lambda p, q: P(*(m + u * p + w * q)); k = rng.integers(0, 4)
        for p, q in ((((-.6, -.4), (.6, -.4)), ((.5, -.5), (.5, .5))), (((-.6, 0), (.6, 0)), ((-.5, -.5), (-.5, .5))), (((-.6, .4), (.6, -.4)), ((-.6, -.4), (0, 0))), (((.5, -.5), (.5, .5)), ((-.4, -.5), (-.4, .5))))[k]:
            G("letter", [f(*p), f(*q)], .0036, .005)
    for s in (-1, 1):  # his three clauses, one through the other: the stamp, the cut and the lines
        G("stamp", [P(s * 3.6, -3.95), P(s * 3.6, 3.95)], .0080, .007); G("stamp", [P(-3.6, s * 3.6), P(3.6, s * 3.6)], .0080, .007)
    G("cut", [P(-4.9, -4.9, .25), P(4.7, 4.7, .25)], .0105, .009); G("cut", [P(-4.4, -2.2, .25), P(-2.2, -4.4, .25)], .0070, .009)
    for y0, y1, z in ((-2.6, .1, 2.0), (-2.6, -1.4, .6), (.9, 2.6, -1.0), (-.4, 2.6, -2.4)):
        G("line", [P(y0, z), P(y1, z)], .0065)


def face(o):
    """He has been warm once too often. One eye has run shut, the other sits behind a glass with something burning at the back of it."""
    rng = np.random.default_rng(21); b = Block((-7, -12.5, 137), (25, 12.5, 181), .36); b.body(Flesh(o.h.v, o.t.body_f), .55); b.cut(Bar((0, 0, 132), (60, 60, 22.5), None, .5), .8); b.soften(.62); e = np.array([14.2, 3.0, 167.0]); f = 16.4
    for q, k in ((Line([(13.6, -5.8, 170.2), (16.0, -3.0, 170.9), (16.6, 0, 170.3), (16.0, 3.0, 170.6), (13.6, 6.0, 169.6)], [1.0, 1.45, 1.2, 1.5, 1.2]), 1.6), (Line([(16.6, 0, 169.5), (18.2, .1, 165.5), (18.9, .2, 162.6), (18.7, .3, 160.6)], [.9, 1.1, 1.25, .5]), 1.1), (Line([(11.6, -7.0, 166), (12.8, -6.2, 160), (12.2, -5.6, 155)], [1.5, 1.7, 1.2]), 2.0), (Line([(11.6, 7.0, 166), (12.9, 6.2, 159), (12.4, 5.4, 154)], [1.5, 1.9, 1.3]), 2.0), (Ball((13.4, 0, 155.6), (3.4, 4.6, 3.0)), 2.4)):
        b.add(q, k)
    b.cut(Ball((15.9, -3.15, 166.9), (3.9, 2.25, 2.0)), .9); b.cut(Ball((12.6, -3.0, 166.9), (3.2, 1.7, 1.6)), .4); b.cut(Ball((16.6, .5, 159.4), (4.4, 1.95, 2.55), z=(0, .16, 1)), .9); b.cut(Ball((13.0, .4, 159.0), (3.4, 1.5, 2.0)), .5)
    for q, k in ((Line([(16.2, 2.0, 170.4), (16.7, 2.7, 167.4), (16.0, 3.1, 163.5), (15.2, 3.4, 160.0)], [1.2, 1.25, .95, .8]), 1.1), (Line([(15.6, 4.6, 170.0), (15.7, 4.6, 166.5), (14.6, 5.0, 162.6)], [1.2, 1.15, .7]), 1.0), (Line([(16.4, 1.2, 169.6), (16.4, 1.6, 165.8)], [.8, .5]), .8), (Line([(15.0, -5.6, 169.0), (14.7, -5.9, 164.5), (14.3, -5.9, 161.0)], [.8, .6, .7]), .9)):
        b.add(q, k)  # the left eye, under what came down from the brow
    for i, a in enumerate(np.linspace(-98, 98, 18)):  # his beard
        r = math.radians(a + rng.normal(0, 2)); p = np.array([8.6 + 8.0 * math.cos(r), 7.4 * math.sin(r), 154.6 + 6.5 * (1 - math.cos(r)) + rng.uniform(-.5, .5)]); L = (5.0 + 11.5 * max(0, math.cos(r)) ** 1.5) * rng.uniform(.55, 1.10); w = rng.uniform(.50, .82); d = np.array([math.cos(r), math.sin(r), 0]) * .5; b.add(Line([p - d * 2.4 + UP * 1.6, p, p + d * .6 - UP * L * .45, p + d * .8 - UP * L * .86, p + d * .8 - UP * L], [w * 1.5, w * 1.15, w * .70, w * 1.12, w * .75]), .55)
    b.ripple(lambda p: .20 * noise(p * [1, 1, .16], 1.3, 5) + .16 * noise(p * [1, 1, .4], 3.2, 6)); q = b.piece("face", WAX, 15000, "Head", 1); ripe(q, .30)
    hole = lambda at, r: 1 - np.exp(-np.maximum(0, np.linalg.norm((q.v * 100 - at) / r, axis=1) - .35) ** 2 * 2.4); q.tone = q.tone * (.06 + .94 * hole((13.2, -3.1, 166.9), (3.0, 1.9, 1.7))) * (.06 + .94 * hole((13.0, .45, 159.2), (3.0, 1.6, 2.2))); o.add(q)
    for p, r, m in (((11.2, -3.05, 166.9), (1.1, 2.2, 2.1), "waxnotary_hollow"), ((10.6, .4, 159.2), (1.1, 2.2, 2.6), "waxnotary_hollow"), ((13.0, -3.05, 166.8), (.55, .55, .62), "waxnotary_ember")):
        o.add(Piece("deep", *o.t.ball(np.array(p) / 100, np.array(r) / 100, 14, 10), m, "Head")).light = .8
    for y, x0, z0, z1, w in ((-.7, 16.3, 162.1, 157.0, .20), (.5, 16.7, 162.3, 156.6, .28), (1.5, 16.2, 161.9, 157.4, .16)):
        o.add(rod("string", np.array([(x0, y, z0), (x0 - .5, y + .1, .5 * (z0 + z1)), (x0 - .9, y + .3, z1)]) / 100, np.array([w * 1.5, w * .75, w * 1.5]) / 100, 6, WAX, "Head"))
    d = norm(np.array([1.0, -.26, .02])); lens = np.array([17.0, -3.45, 166.9]) / 100; x = norm(np.cross(d, UP)); z = np.cross(x, d); g = np.linspace(0, TAU, 31); ring = lens + np.outer(np.cos(g), x) * .0262 + np.outer(np.sin(g), z) * .0255
    o.add(rod("monocle", ring, .0025, 7, BRASS, "Head", False)).keep = 2; o.add(rod("monocle", ring - d * .004, .0019, 6, BRASS, "Head", False)); k = ring[4] ; o.add(rod("arm", [lens + x * .027, lens + x * .034 - d * .010, lens + x * .036 - d * .030], [.0024, .0020, .0016], 6, BRASS, "Head"))
    c = [lens + x * .027 - UP * .003]; c += [c[0] + np.array([-.004 * i, -.0030 * i, -.0165 * i + .0007 * i * i]) for i in range(1, 9)]; o.add(rod("chain", np.array(c), .0013, 4, BRASS, "Head"))


def hat(o):
    """A chimney of black felt. He has burned candles on it for so long that it is mostly candle."""
    rng = np.random.default_rng(31); at = np.array([.056, 0, 1.742]); p_, r_ = math.radians(-5), math.radians(3.5); A = np.array([math.cos(p_), 0, -math.sin(p_)]); C = np.array([math.sin(p_), 0, math.cos(p_)]); B = Y * math.cos(r_) + C * math.sin(r_); C = np.cross(A, B); R = np.stack([A, B, C]); add = o.add; top = .425
    rx = lambda h: np.interp(h, [-.02, 0, .08, .24, top], [.118, .118, .113, .121, .142]); ry = lambda h: np.interp(h, [-.02, 0, .08, .24, top], [.100, .100, .099, .115, .139]); mid = lambda h: np.stack([-.045 * (h / top) ** 2 + .008 * np.sin(h * 15), .012 * np.sin(h * 9 + .6), h], -1)
    def wall(a, h, lift=0.0):
        a, h = np.broadcast_arrays(np.asarray(a, float), np.asarray(h, float)); dent = .0065 * noise(np.stack([a * 6.2 * 0 + np.cos(a) * 12, np.sin(a) * 12, h * 70], -1).reshape(-1, 3), 7, 3).reshape(a.shape) * smooth(h, 0, .06); k = .0040 * np.sin(h * 88 + 1.6 * np.sin(a * 2 + 1)) * smooth(h, .05, .15) * (1 - smooth(h, .30, .40)); d = dent + k + lift; return at + (mid(h) + np.stack([np.cos(a) * (rx(h) + d), np.sin(a) * (ry(h) + d), 0 * h], -1)) @ R
    a = np.linspace(0, TAU, 73)[:-1]; hs = np.r_[np.linspace(-.012, top, 40)]; V = [wall(a, np.full(72, h)) for h in hs]; lip = [wall(a, np.full(72, top), .005) + C * .004, wall(a, np.full(72, top), .003) + C * .010, wall(a, np.full(72, top), -.010) + C * .006, wall(a, np.full(72, top), -.050) - C * .004]; V = np.concatenate(V + lip); n = len(hs) + 4; F = [[i * 72 + j, i * 72 + (j + 1) % 72, (i + 1) * 72 + (j + 1) % 72, (i + 1) * 72 + j] for i in range(n - 1) for j in range(72)] + [[(n - 1) * 72 + j for j in range(72)]]; q = outside(Piece("hat", V, F, FELT, "Head", None, .8)); worn(q, .02, .4, 1.0); q.tone *= np.clip(.85 + .25 * noise(q.v * 100, 5, 9), .5, 1); add(q)
    def rim(a, t, lift=0.0):
        a, t = np.broadcast_arrays(np.asarray(a, float), np.asarray(t, float)); w = .092 + .006 * np.sin(a * 3 + 1) + .004 * np.sin(a * 7); up = t ** 1.6 * (.026 * np.sin(a) ** 2 - .012 * np.cos(a) ** 2 + .006 * np.sin(a * 3 + 2) + .003 * np.sin(a * 8)); return at + np.stack([np.cos(a) * (rx(0) - .004 + w * t), np.sin(a) * (ry(0) - .004 + w * t), up + lift], -1) @ R
    a = np.linspace(0, TAU, 97)[:-1]; ts = np.r_[0, .25, .5, .75, .95, 1.0]; V = [rim(a, np.full(96, t), .0035) for t in ts] + [rim(a, np.full(96, 1.03), 0)] + [rim(a, np.full(96, t), -.0035) for t in ts[::-1]]; V = np.concatenate(V); n = 13; F = [[i * 96 + j, i * 96 + (j + 1) % 96, (i + 1) * 96 + (j + 1) % 96, (i + 1) * 96 + j] for i in range(n - 1) for j in range(96)]; q = outside(Piece("brim", V, F, FELT, "Head")); worn(q, .02, .4, 1.0); add(q); g = np.linspace(0, TAU, 97); add(rod("binding", rim(g, np.full(97, 1.0)), .0044, 6, "waxnotary_sash", "Head", False))
    band = Patch(lambda u, v: wall(u * TAU, .050 - .046 * v, .0045), at + C * .02, 73, 5); add(band.shell("band", "waxnotary_sash", .003, "Head", 1, 9)); bu = lambda y, z: wall(np.array([y / .118]), np.array([z]), .009)[0]
    for l in ([bu(-.026, .006), bu(.026, .006)], [bu(.026, .006), bu(.026, .048)], [bu(.026, .048), bu(-.026, .048)], [bu(-.026, .048), bu(-.026, .006)], [bu(0, .008), bu(0, .044)]):
        add(beam("buckle", l, .0065, .004, A, BRASS, "Head", .3))
    for q in feather(wall(np.array([-1.15]), np.array([.040]), .010)[0], -A * .55 - B * .45 + C * 1.0, -B * .55 + A * .75, .42, .046, 44, "Head", .12):
        q.mat = {"sandauditor_feather": "waxnotary_quill", "sandauditor_dip": "waxnotary_tip"}.get(q.mat, q.mat); add(q)
    a0 = .85; note = Patch(lambda u, v: wall(a0 + (u - .5) * .46 + .10 * (.5 - v), .150 - .118 * v, .0075 + .006 * (1 - v) ** 2), at + C * .1, 9, 10); add(note.shell("note", PAPER, .0014, "Head", 1, 9)); add(script(note, 5, 3, "Head", .12, .88, .10, .70, .0016, .4, None, .5)); add(stamp(wall(np.array([a0 + .02]), np.array([.058]), .010)[0], norm(wall(np.array([a0]), np.array([.06]), .1)[0] - wall(np.array([a0]), np.array([.06]))[0]), .017, "Head", 3))
    # Candles on the brim, the wax that joins them, and what hangs from the edge.
    b = Block((-24, -23, 158), (34, 23, 184), .42); cm = lambda q: np.asarray(q) * 100
    for i in range(9):
        a = math.radians(40 * i + 20 + rng.uniform(-6, 6)); t = rng.uniform(.46, .60); p = rim(a, t, .003); h = .058 + .029 * ((i * 5) % 4) + rng.uniform(-.006, .006); add(candle(p, C + (rim(a, 1.0) - rim(a, 0)) * .5, h, .0155 + .002 * (i % 3), 50 + i)); c = cm(p); b.add(Ball(c, (3.4, 3.4, 1.2)), 1.2)
        for j in range(3):
            e = a + (j - 1) * .17 + rng.uniform(-.05, .05); L = rng.choice([rng.uniform(1.5, 4), rng.uniform(4, 8.5)]) * (1 - .35 * (abs(math.cos(a)) > .8 and math.cos(a) > 0)); w = rng.uniform(.55, .95); s, m, x = cm(rim(a + (e - a) * .5, t + .12, .003)), cm(rim(e, .93, .004)), cm(rim(e, 1.05, -.004)); b.add(Line([c, s, m, x, x - UP * L * .45, x - UP * L * .88, x - UP * L], [w * 1.5, w * 1.35, w * 1.3, w * 1.2, w * .72, w * 1.1, w * .8]), 1.0)
        n = a + math.radians(20); b.add(Line([c, cm(rim(n, .5, .001)), cm(rim(a + math.radians(40), .5, .001))], [1.5, .9, 1.5]), 1.6)
    b.ripple(lambda p: .10 * noise(p, 1.6, 8)); q = b.piece("brimwax", WAX, 10500, "Head", 1); add(ripe(q))
    # The top has become a candle itself.
    lo = cm(at + mid(np.array(top)) @ R); b = Block(lo - [18, 18, 34], lo + [18, 18, 6], .45); b.add(Ball(lo + C * .8, (13.6, 13.6, 1.9), A, C), .5)
    for i in range(21):
        a = TAU * i / 21 + rng.uniform(-.08, .08); L = rng.choice([rng.uniform(.02, .07), rng.uniform(.07, .20), rng.uniform(.18, .29)], p=[.35, .45, .2]); w = rng.uniform(.75, 1.25); z = np.array([0, .004, L * .4, L * .8, L]); line = np.array([cm(wall(np.array([a]), np.array([top - k]), .006 if k > 0 else .002)[0]) for k in z]); b.add(Line(np.vstack([cm(wall(np.array([a]), np.array([top]), -.03)[0] + C * .012), line]), w * np.array([1.2, 1.3, 1.25, .85, 1.0, 1.05])), 1.3)
    b.ripple(lambda p: .12 * noise(p, 2.0, 9)); q = b.piece("crownwax", WAX, 9500, "Head", 1); c = np.array([q.v[f].mean(0) for f in q.f]); rel = (c - at) @ R.T; h = rel[:, 2]; m = mid(np.clip(h, 0, top)); inside = np.hypot((rel[:, 0] - m[:, 0]) / rx(h), (rel[:, 1] - m[:, 1]) / ry(h)) < .97; q.f = [f for f, k in zip(q.f, ~(inside & (h < top - .005))) if k]; tidy(q); add(ripe(q))
    for i, (x, y, h, r) in enumerate(((.035, -.020, .052, .030), (-.040, .030, .078, .026), (-.045, -.055, .036, .022), (.030, .060, .030, .021))):
        add(candle(at + (mid(np.array(top)) + [x, y, .018]) @ R, C + rng.normal(0, .05, 3), h, r, 90 + i))


def grip(o):
    """His hands run too."""
    o.add([ripe(q) for q in hands(o, WAX, .0050, 1.88, .95)]); H = o.H
    for s in "LR":
        w, k = H["wrist." + s], [H[f"finger{i}-1.{s}"] for i in range(2, 6)]; tree = cKDTree(o.skin); p = np.array([w * (1 - u) + q * u for q in k for u in (.25, .75)]); p = p - UP * .03; p = o.skin[tree.query(p)[1]]; o.add(drops(p, (.010, .034), .0042, WAX, "Hand" + s, 61)); tips = [o.h.tail[f"finger{i}-3.{s}"] for i in range(1, 6)]
        if s == "L":
            o.add(drops(np.array(tips), (.008, .030), .0045, WAX, "HandL", 62))
        f = H["lowerarm01." + s]; p = np.array([f + (w - f) * u - UP * .034 for u in (.70, .80, .90, .97)]); q = drops(p, (.016, .050), .0055, WAX, "Fore" + s, 63); o.add(q)


def belt(o):
    """A red sash, a strap over it, and the tools of his office."""
    s = o.sash("waxnotary_sash", "blackleather", .080, None, .36, BRASS)
    for p in o.out:
        if p.name in ("sash", "belt"):
            o.only(p, "torso")
    rd = Round(o.t, [s.v], [0, 0, 0], UP, np.linspace(o.waist - .04, o.waist + .02, 5), pad=.004, reach=.4, near=.02, ease=2); at = lambda deg, z=-.035: rd.point(np.array(math.radians(deg)), np.array(o.waist + z), .012); P_ = "Pelvis"
    for i, (deg, L, r) in enumerate(((-62, .060, .019), (-74, .075, .023), (-86, .052, .016))):  # hand stamps
        c = at(deg); add = o.add; add(rod("loop", [c + UP * .030, c + UP * .012, c], .0030, 6, "leather", P_)); add(lathe(c, -UP, [(.004, -.004), (.010, .002), (.013, .012), (.009, .022), (.0065, L * .6), (.0095, L), (.012, L + .004)], "waxnotary_handle", P_, 12, "handle")); add(lathe(c - UP * (L + .003), -UP, [(.010, 0), (r, .006), (r, .017), (r * .9, .020), (0, .020)], BRASS, P_, 16, "die")); add(lathe(c - UP * (L + .022), -UP, [(r * .85, 0), (r * .80, .003), (0, .003)], RED, P_, 14, "face"))
    c = at(66, -.03); o.add(lathe(c, -UP, [(0, -.034), (.012, -.034), (.013, -.020), (.010, -.016), (.012, -.010), (.030, .002), (.034, .018), (.034, .044), (.030, .052), (0, .053)], "waxnotary_brass", P_, 20, "inkpot")); o.add(rod("loop", [c + UP * .055 - X * .004, c + UP * .02 + [.012, .002, 0], c - UP * .012 + [.030, .012, 0]], .0034, 6, "leather", P_))
    for i in range(5):  # sticks of wax, tied together
        q = at(82 + 5.5 * i, -.020) + np.array([0, .004 * (i % 2), .006 * (i * 2 % 3)]); o.add(bar("stick", [q, q - UP * (.105 + .012 * (i * 3 % 4))], .0125, .0125, norm(q * [1, 1, 0]), RED, P_, .2))
    q = np.array([at(d, -.055) + norm(at(d) * [1, 1, 0]) * .009 for d in np.linspace(78, 108, 7)]); o.add(rod("tie", q, .0032, 6, "ropestraw", P_))
    for s in (-1, 1):  # ribbons with his seal on them
        f, hook, end = o.hang(P_, (17, 16 * s, 4), 40, 4, (.8, .6 * s, 0), 11); d = norm(np.array([.8, -.6 * s, 0])); x = np.cross(UP, d); L = .40; o.add(rod("loop", [at(-s * 42, -.01), hook + UP * .010, hook - UP * .008], .0042, 6, "waxnotary_sash", P_))
        for j, (shift, w, l, mat) in enumerate(((-.012, .056, .385, PAPER), (.026, .034, .33, "waxnotary_sash"), (-.036, .030, .29, "waxnotary_sash"))):
            sh = Patch(lambda u, v: hook + np.outer((u - .5) * w + shift * (.3 + .7 * v), x) + np.outer(.006 * np.sin(v * 8 + j) * v - .0040 * j, d) - np.outer(v * l - (.018 * np.abs(2 * u - 1) * (v > .98) if j else 0), UP), hook - d * .3 - UP * .2, 7, 16); q = sh.shell("ribbon", mat, .0014, f, 1, 40); q.light = .3; o.add(q)
            if not j:
                o.add(script(sh, 11, 12 + s, f, .14, .86, .08, .66, .0017, .42, None, .5)); o.add(stamp(sh.on(np.array([.5]), np.array([.80]))[0], d, .034, f, 8 + s, high=.008)); o.add(drops(sh.on(np.array([.30, .52, .72]), np.array([.875, .89, .87])) + d * .003, (.012, .030), .0050, RED, f, 9))


def scrolls(o):
    """What he has closed. It is tied up behind his hips, and it is never opened."""
    rng = np.random.default_rng(41); x0 = float(o.robe.v[(o.robe.v[:, 2] > .92) & (np.abs(o.robe.v[:, 1]) < .1), 0].min()); F = "Pelvis"; pile = []
    for i, (dx, z, L, r, skew, y) in enumerate(((-.040, 1.030, .52, .036, 4, .015), (-.044, .955, .60, .040, -3, -.02), (-.040, .880, .47, .034, 5, .03), (-.108, .992, .56, .037, -6, .01), (-.112, .915, .50, .035, 3, -.03), (-.100, 1.063, .42, .030, 8, -.01), (-.168, .955, .44, .033, -9, .02))):
        c = np.array([x0 + dx, y, z]); a = math.radians(skew); d = norm(np.array([math.sin(a) * .35, math.cos(a), math.sin(a)])); mat = (PAPER, "waxnotary_old", PAPER, "waxnotary_old", PAPER, PAPER, "waxnotary_old")[i]; h = L / 2; q = lathe(c, d, [(r * .55, -h + .010), (r * .90, -h + .002), (r, -h), (r * 1.01, -h + .02), (r * .985, -h * .4), (r * .985, h * .4), (r * 1.01, h - .02), (r, h), (r * .90, h - .002), (r * .55, h - .010)], mat, F, 22, "scroll"); q.v = q.v + normals(q.v, q.f) * (.0016 * noise(q.v * [100, 25, 100], 2.2, 3 + i))[:, None]; q.tone = np.clip(.80 + .20 * noise(q.v * 100, 5, i), 0, 1); q.keep = 1.0; o.add(q); u = norm(np.cross(d, [.2, 0, 1.0])); w = np.cross(d, u); pile.append((c, d, r))
        for e in (-1, 1):  # the paper goes round and round
            g = np.linspace(0, TAU * 2.6, 34); rr = np.linspace(r * .95, r * .20, 34); o.add(rod("coil", c + d * e * (h - .0005) + np.outer(np.cos(g) * rr, u) + np.outer(np.sin(g) * rr, w), .0017, 3, mat, F)); k = lathe(c + d * e * (h - .009), d * e, [(r * .9, 0), (0, .001)], "waxnotary_hollow", F, 14, "end"); k.light = .3; o.add(k)
        g = np.linspace(0, TAU, 27)
        for e in ((-.26, .26) if i % 2 else (.05,)):
            o.add(rod("tie", c + d * e * L + np.outer(np.cos(g) * (r * 1.02 + .001), u) + np.outer(np.sin(g) * (r * 1.02 + .001), w), [.0036] * 27, 5, "waxnotary_sash", F, False))
        if i in (3, 4, 5, 6):
            e = (-.26, .05, .05, .26)[i - 3]; q = c + d * e * L + norm(np.array([-1.0, 0, .25])) * r * 1.02; o.add(stamp(q, [-1.0, 0, .25], .022, F, 20 + i, gilt=False)); o.add(drops(q[None] - UP * .016 + [-.002, 0, 0], (.012, .03), .0045, RED, F, 21 + i))
    # Two straps hold the pile to the belt.
    g = np.linspace(0, TAU, 25)[:-1]; m = np.mean([c for c, _, _ in pile], 0)
    for y in (-.115, .115):
        q = np.concatenate([np.stack([p[0] + (r + .004) * np.cos(g), p[2] + (r + .004) * np.sin(g)], 1) for c, d, r in pile for p in [c + d * (y - c[1]) / d[1]]]); q = q[ConvexHull(q).vertices]; q = np.vstack([q, q[:1]]); k = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]; u = np.linspace(0, k[-1], 41); line = np.stack([np.interp(u, k, q[:, 0]), np.full(41, y), np.interp(u, k, q[:, 1])], 1); hull = line; o.add(bar("strap", hull, .030, .0055, hull - [m[0], y, m[2]], "blackleather", F, .3, per=1)); i = int(np.argmin(line[:, 0])); o.add(stamp(line[i] - X * .003, -X, .020, F, 33, BRASS, .005, False)); k = line[np.argmax(line[:, 2])]; o.add(bar("strap", [k, .5 * (k + [x0 + .02, y, o.waist]) + UP * .012, [x0 + .03, y, o.waist - .01]], .030, .0055, UP - X * .4, "blackleather", F, .3))
