"""The Basket Maker: she wove herself a body for what is missing. A fish trap for a head, a basket from the neck to the thighs, one arm of cane,
and behind the opening in the basket, where a child would be, the one that she has begun and never finished."""
import math
import numpy as np
import person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import skull, surface
from mathutils import Vector
from wardrobe import scarf

LOOK, SHARES = "BasketMaker", (.95, .24, .085)
FABRIC.update({
    "basketmaker_willow": ("Timber", (4.7, 3.55, 2.2), .85, 0, 1), "basketmaker_dark": ("Timber", (1.65, 1.24, .95), .72, 0, 1), "basketmaker_red": ("Timber", (3.0, .90, .58), .75, 0, 1), "basketmaker_reed": ("Hair", (.30, .245, .135), .70, 0, 1), "basketmaker_green": ("Hair", (.10, .125, .055), .60, 0, 1),
    "basketmaker_cloth": ("Cloth", (.026, .058, .060), 1.0, 0, 1), "basketmaker_mask": ("Cloth", (.020, .024, .026), .85, 0, 1), "basketmaker_bandage": ("Cloth", (.080, .071, .056), 1.0, 0, 1), "basketmaker_hair": ("Hair", (.20, .20, .19), .55, 0, 1), "basketmaker_hollow": ("Plain", (.008, .007, .006), 1.0, 0, 0), "basketmaker_heart": ("Glow", (1.0, .55, .16), 3.2, 0, 0), "basketmaker_eye": ("Glow", (1.0, .62, .18), 3.6, 0, 0),
})
WILLOW, DARK, RED, CLOTH = "basketmaker_willow", "basketmaker_dark", "basketmaker_red", "basketmaker_cloth"
LOW, HIGH, SIDE, OPEN = .560, 1.395, (.905, 1.185), .50      # hem and mouth of the basket, height of the opening in it, and half its width as an angle


def make(_):
    o = Colossus(1.78, 1.0, 1.0, 24, (31, 30, 23), gender=0, age=.85, muscle=.40, weight=.25, height=.5, ideal=.3)
    clothes(o); basket(o); child(o); trap(o); arm(o); lid(o); hung(o); return o.done()


# ---- wickerwork ----

def canes(name, line, out, r, mat, tone=1.0, sides=4, closed=False, follow="body", keep=1.0, ends=False):
    """Many rods at once: `line` and `out` are rods x points x 3, `r` is one radius, or one for each rod, or one for each point."""
    line, out = np.asarray(line, float), np.asarray(out, float); m, n = line.shape[:2]; r = np.asarray(r, float); r = np.broadcast_to(r[:, None] if r.ndim == 1 else r, (m, n))
    way = np.roll(line, -1, 1) - np.roll(line, 1, 1) if closed else np.gradient(line, axis=1); way /= np.maximum(np.linalg.norm(way, axis=2, keepdims=True), 1e-9); x = out - way * (out * way).sum(2, keepdims=True); x /= np.maximum(np.linalg.norm(x, axis=2, keepdims=True), 1e-9); y = np.cross(way, x); g = np.arange(sides) * TAU / sides
    v = line[:, :, None] + r[:, :, None, None] * (x[:, :, None] * np.cos(g)[:, None] + y[:, :, None] * np.sin(g)[:, None]); k = np.arange(m * n * sides).reshape(m, n, sides); a = k if closed else k[:, :-1]; b = np.roll(k, -1, 1) if closed else k[:, 1:]; f = np.stack([a, np.roll(a, -1, 2), np.roll(b, -1, 2), b], -1).reshape(-1, 4).tolist()
    if ends and not closed:
        f += k[:, 0, ::-1].tolist() + k[:, -1].tolist()
    p = Piece(name, v.reshape(-1, 3), f, mat, follow, None, keep); s = np.concatenate([np.zeros((m, 1)), np.cumsum(np.linalg.norm(np.diff(line, axis=1), axis=2), 1)], 1); w = np.abs((np.arange(sides) / sides * 2 + 1) % 2 - 1) * math.pi * r.mean()
    uv = np.stack([np.broadcast_to(w + np.arange(m)[:, None, None] * .137, (m, n, sides)), np.broadcast_to(s[:, :, None], (m, n, sides))], -1).reshape(-1, 2); p.uv = [uv[q] * 5.0 for q in f]; t = np.asarray(tone, float); t = np.broadcast_to(t[:, None] if t.ndim == 1 else t, (m, n)); p.tone = np.repeat(t.reshape(-1), sides); p.light = .25; return p


def loose(name, line, out, r, mat, tone, sides, weigh, k=None):
    """Long loose canes in two versions. Thinning would melt them into large triangles, so farther off a simpler set takes over: every second one, thicker, with fewer bends."""
    n = line.shape[1]; pick = np.unique(np.r_[np.arange(0, n - 1, 2), n - 1]); tone = np.broadcast_to(np.asarray(tone, float)[:, None] if np.ndim(tone) == 1 else tone, line.shape[:2]); r = np.broadcast_to(r, line.shape[:2]); k = np.arange(len(line)) if k is None else k
    a = canes(name, line, out, r, mat, tone, sides); a.paint = .5; b = canes("far", line[::2, pick], out[::2, pick], r[::2, pick] * 1.30 + .0004, mat, tone[::2, pick], 3); b.after = 1; b.paint = 2; return [weigh(a, k, n * sides), weigh(b, k[::2], len(pick) * 3)]


def weave(at, stakes, rows, r, mat, seed=0, kind="rand", gap=0.0, sides=4, name="weave", tone=(.72, 1.0), fine=2, follow="body", bend=1.0):
    """Rows of cane that run round `stakes` uprights, one before and one behind. `at(a, h)` gives points and normals of the form they are woven on.
    kind: "rand" is plain, "twill" goes over two and under two, "wale" is a pair twisted round each other. `gap` leaves an opening of that half angle in front."""
    q = np.random.default_rng(seed); rows = np.asarray(rows, float); S = stakes; out = []
    step = TAU / (S * fine); i0 = int(math.ceil(gap / step)) if gap else 0; i = np.arange(i0, S * fine - i0 + (1 if gap else 0)); a = i * step; m, n = len(rows), len(a)
    for twin in ((0, 1) if kind == "wale" else (0,)):
        turn_ = np.arange(m)[:, None] * (math.pi if kind != "twill" else math.pi / 2) + twin * math.pi; w = a[None] * S / (2 if kind != "twill" else 4) + turn_; A, Z = np.broadcast_to(a, (m, n)), rows[:, None] + .0022 * noise(np.stack([np.cos(a) * 3, np.sin(a) * 3, a * 0], 1), 1.0, seed) + q.normal(0, .0007, (m, n))
        Z = Z + (np.sin(w) * r * .9 if kind == "wale" else 0); p, d = at(A.ravel(), Z.ravel()); p, d = p.reshape(m, n, 3), d.reshape(m, n, 3); lift = np.cos(w) * r * 1.05 * bend * (1.35 if kind == "twill" else 1.0); size = r * q.uniform(.80, 1.14, m); out.append(canes(name, p + d * lift[..., None], d, size, mat, q.uniform(*tone, (m, 1)) * (.80 + .20 * (np.cos(w) > -.2)), sides, not gap, follow, 1.0, bool(gap)))
    return out


def ups(at, angles, h, r, mat, seed=0, sides=5, name="stake", tone=(.55, .85), follow="body"):
    """The uprights."""
    q = np.random.default_rng(seed); A = np.asarray(angles, float); m, n = len(A), len(h); a, z = np.repeat(A, n) + 0, np.tile(h, m); p, d = at(a, z); return canes(name, p.reshape(m, n, 3), d.reshape(m, n, 3), r * q.uniform(.85, 1.1, m), mat, q.uniform(*tone, m), sides, follow=follow, ends=True)


def form(rows, seed=0, bump=.0):
    """A round shape from rows of height, middle x, half depth and half width. Returns at(a, h) -> points and normals."""
    from scipy.interpolate import PchipInterpolator
    R = np.array(sorted(rows)); f = PchipInterpolator(R[:, 0], R[:, 1:])
    def point(a, h):
        k = f(np.clip(h, R[0, 0], R[-1, 0])); g = 1 + bump * noise(np.stack([np.cos(a) * 2, np.sin(a) * 2, h * 9], 1), 1.0, seed); return np.stack([k[:, 0] + k[:, 1] * g * np.cos(a), k[:, 2] * g * np.sin(a), h], 1)
    def at(a, h):
        a, h = np.asarray(a, float), np.asarray(h, float); p = point(a, h); e = .004; u, w = point(a + e, h) - point(a - e, h), point(a, h + e) - point(a, h - e); n = np.cross(u, w); return p, n / np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    return at


def shell(at, h, inset, mat, cols=44, gap=None, name="hollow", follow="body", tone=1.0):
    """The dark behind the weave, seen from both sides."""
    a = np.linspace(0, TAU, cols, endpoint=False); n = len(h); p, d = at(np.tile(a, n), np.repeat(h, cols)); k = np.arange(n * cols).reshape(n, cols); f = np.stack([k[:-1], np.roll(k[:-1], -1, 1), np.roll(k[1:], -1, 1), k[1:]], -1); keep = np.ones(f.shape[:2], bool)
    if gap:
        w, lo, hi = gap; m = .5 * (h[1:] + h[:-1]); b = np.minimum(a + math.pi / cols, TAU - a - math.pi / cols); keep = ~((b[None] < w) & (m[:, None] > lo) & (m[:, None] < hi))
    f = f[keep]; q = Piece(name, np.concatenate([p - d * inset, p - d * (inset + .004)]), np.concatenate([f, f[:, ::-1] + n * cols]).tolist(), mat, follow); q.tone = np.broadcast_to(tone, len(q.v)).copy(); return tidy(q)


# ---- her ----

def thighs(z, y):
    """How much the basket goes with the legs at a height, and which side's. Her knees reach its hem and push it along, or they would come through the weave."""
    return .95 * (1 - smooth(z, .52, .98)), smooth(y, -.17, .17)


def torso(o, p):
    """Weights for whatever belongs to the basket: stiff, carried by the hips, its mouth by the chest, its hem by the thighs."""
    z, y = p.v[:, 2], p.v[:, 1]; w = np.zeros((len(z), len(person.ALL))); up = smooth(z, 1.08, 1.36); leg, left = thighs(z, y); w[:, person.B["Chest"]] = up; w[:, person.B["LegL"]] = leg * left; w[:, person.B["LegR"]] = leg * (1 - left); w[:, person.B["Pelvis"]] = 1 - up - leg; p.bones = w; return p


BODY = [(1.400, .010, .122, .156), (1.360, .012, .156, .198), (1.300, .016, .206, .238), (1.200, .022, .262, .276), (1.100, .026, .296, .294), (1.000, .028, .310, .300), (.900, .026, .304, .294), (.800, .022, .282, .278), (.700, .018, .254, .258), (.600, .014, .228, .240), (.550, .012, .220, .234)]


def basket(o):
    """The great basket. Near by every cane is there, farther off a coarser weave of the same colours takes over."""
    at = form(BODY, 3, .018); S = 44; add = lambda *ps: [o.add(torso(o, p)) for p in ps]; near = lambda ps: [setattr(p, "paint", .5) or p for p in (ps if isinstance(ps, list) else [ps])]; rng = np.random.default_rng(4)
    q = near(ups(at, np.arange(S) * TAU / S, np.linspace(LOW - .01, HIGH + .006, 19), .0054, DARK, 1)); keep = q[0]; mid = keep.v.reshape(S, 19, 5, 3).mean(2); a = np.arange(S) * TAU / S; a = np.minimum(a, TAU - a); h = np.linspace(LOW - .01, HIGH + .006, 19)
    drop = {i * 95 + j for i in range(S) if a[i] < OPEN - .02 for j in range(0)}; cut = [f for f in keep.f if not (len(f) == 4 and all(a[k // 95] < OPEN - .03 and SIDE[0] - .01 < h[(k % 95) // 5] < SIDE[1] + .01 for k in f))]; keep.uv = [u for u, f in zip(keep.uv, keep.f) if not (len(f) == 4 and all(a[k // 95] < OPEN - .03 and SIDE[0] - .01 < h[(k % 95) // 5] < SIDE[1] + .01 for k in f))]; keep.f = cut; add(keep)
    rows = lambda lo, hi, n: np.linspace(lo, hi, n)
    for lo, hi, n, mat, kind, r, gap, seed, tone in ((.567, .597, 2, DARK, "wale", .0076, 0, 1, (.8, 1)), (.612, .781, 12, DARK, "rand", .0070, 0, 2, (.62, 1)), (.796, .831, 3, RED, "rand", .0064, 0, 3, (.65, 1)), (.847, .894, 4, WILLOW, "rand", .0066, 0, 4, (.55, .85)), (.909, 1.179, 19, WILLOW, "rand", .0072, OPEN, 5, (.55, .95)),
                                                   (1.194, 1.212, 2, DARK, "wale", .0066, 0, 6, (.8, 1)), (1.227, 1.261, 3, WILLOW, "rand", .0068, 0, 7, (.6, .95)), (1.273, 1.295, 3, RED, "rand", .0054, 0, 8, (.65, 1)), (1.306, 1.371, 6, DARK, "rand", .0060, 0, 9, (.65, 1)), (1.384, 1.396, 2, DARK, "wale", .0074, 0, 10, (.8, 1))):
        add(*near(weave(at, S, rows(lo, hi, n), r, mat, seed, kind, gap, 4 if kind == "wale" else 3, tone=tone)))
    # Farther off.
    for L, s2, step, sides in ((1, 36, 1.45, 3), (2, 24, 2.5, 3)):
        far = lambda ps, k=L: [setattr(p, "after", k) or setattr(p, "paint", k) or p for p in ps]
        for lo, hi, n, mat, gap in ((.568, .596, 3, DARK, 0), (.611, .782, 14, DARK, 0), (.796, .832, 3, RED, 0), (.846, .894, 4, WILLOW, 0), (.908, 1.180, 23, WILLOW, OPEN), (1.194, 1.212, 2, DARK, 0), (1.226, 1.262, 4, WILLOW, 0), (1.273, 1.295, 3, RED, 0), (1.305, 1.396, 9, DARK, 0)):
            k = max(1, int(round(n / step))); d = (hi - lo) / k; add(*far(weave(at, s2, lo + d * (np.arange(k) + .5), .0040 * step + .0018, mat, 3, "rand", gap, sides, fine=1, tone=(.5, .95), bend=.85)))
    add(shell(at, np.linspace(LOW + .002, HIGH, 15), .012, "basketmaker_hollow", gap=(OPEN + .03, .890, 1.200)))
    # The edge of the opening, bound with split cane.
    g = np.linspace(0, TAU, 73)[:-1]; w, z0, z1 = OPEN, *SIDE; c, s = np.cos(g), np.sin(g); A = w * np.sign(c) * np.abs(c) ** .42; Z = (z0 + z1) / 2 + (z1 - z0) / 2 * np.sign(s) * np.abs(s) ** .42; p, d = at(A, Z)
    for k in (0, math.pi):
        u = g * 18 + k; v = np.gradient(np.vstack([p[-1:], p, p[:1]]), axis=0)[1:-1]; v = np.cross(v / np.linalg.norm(v, axis=1, keepdims=True), d); add(canes("edge", (p + d * (np.cos(u) * .0062 + .004)[:, None] + v * (np.sin(u) * .0062)[:, None])[None], d[None], .0062, DARK if k else WILLOW, .9, 5, True))
    # What is left of the stakes in the opening: two stand, one is snapped off.
    for a0, z in ((-.17, (z0, z1)), (.10, (1.075, z1)), (.27, (z0, z1)), (.10, (z0, .955))):
        h = np.linspace(z[0], z[1], 7); p, d = at(np.full(7, a0), h); p = p + d * (.012 * np.sin((h - z0) / (z1 - z0) * math.pi))[:, None]; add(canes("stake", p[None], d[None], np.linspace(.0050, .0050 if z == (z0, z1) else .0020, 7)[None], DARK, .7, 5, ends=True))
    # The hem was never finished: the stakes hang on as loose canes. Here and there one has sprung out of the weave.
    m = 171; n = 8; a = np.sort(rng.uniform(0, TAU, m)); L = rng.uniform(.16, .50, m) * (1 - .34 * smooth(np.cos(a), .35, .85)); L[::4] *= .5; s = np.linspace(0, 1, n); p, d = at(a, np.full(m, LOW + .004)); side = np.stack([-np.sin(a), np.cos(a), 0 * a], 1); out = d * [1, 1, 0]
    line = p[:, None] - UP * (L[:, None, None] * s[None, :, None]) + out[:, None] * (L[:, None] * (rng.uniform(.02, .20, m)[:, None] * s - rng.uniform(.0, .20, m)[:, None] * s ** 2 + rng.uniform(.0, .30, m)[:, None] * s ** 5))[..., None] + side[:, None] * (L[:, None] * (rng.normal(0, .13, m)[:, None] * s + rng.normal(0, .16, m)[:, None] * s ** 2.4))[..., None]; line[..., 2] = np.maximum(line[..., 2], .022 + .02 * rng.random((m, 1)))
    def trail(q, k, points):  # each goes with one leg, so that none is torn between the two
        root = np.repeat(line[k, 0, 1], points); z = q.v[:, 2]; w = np.zeros((len(z), len(person.ALL))); go, left = thighs(np.minimum(z, LOW), root); shin = smooth(.52 - z, 0, .30) * .55
        w[:, person.B["Pelvis"]] = 1 - go; w[:, person.B["LegL"]], w[:, person.B["LegR"]] = go * left * (1 - shin), go * (1 - left) * (1 - shin); w[:, person.B["ShinL"]], w[:, person.B["ShinR"]] = go * left * shin, go * (1 - left) * shin; q.bones = w; return q
    for i, mat in enumerate((DARK, DARK, WILLOW)):
        k = np.arange(i, m, 3); o.add(loose("loose", line[k], np.repeat(d[k, None], n, 1), np.interp(s, [0, .5, 1], [.0056, .0042, .0014]), mat, rng.uniform(.40, .90, len(k))[:, None] * np.interp(s, [0, .55, 1], [1, .85, .45]), 4, trail, k))
    k = rng.integers(0, m, 70); j = rng.integers(4, n - 1, 70); q = pelt("leaf", "basketmaker_green", line[k, j], d[k], lambda x, y: y * .4 - UP, (.026, .050), .0095, .0014, 16, "body", .20, .7, 4, .25, tone=(.45, .85)); q.paint = .5; o.add(trail(q, k, 10))
    m = 26; a, h = rng.uniform(OPEN + .1, TAU - OPEN - .1, m), rng.uniform(.68, 1.30, m); p, d = at(a, h); side = np.stack([-np.sin(a), np.cos(a), 0 * a], 1) * rng.choice([-1, 1], m)[:, None]; L = rng.uniform(.04, .11, m)[:, None, None]; s = np.linspace(0, 1, 5)[None, :, None]; add(canes("sprung", p[:, None] + (side[:, None] * s + d[:, None] * .55 * s ** 1.6 - UP * .15 * s ** 2) * L, np.repeat(d[:, None], 5, 1), np.linspace(.0050, .0022, 5)[None].repeat(m, 0), WILLOW, rng.uniform(.6, 1, m), 4)); o.out[-1].paint = .5
    # Water weed that stayed in the weave when she came out of the river.
    a, h = rng.uniform(.2, TAU - .2, 80), rng.uniform(.57, .88, 80); p, d = at(a, h); q = pelt("weed", "basketmaker_green", p + d * .006, d, [0, 0, -1], (.05, .20), .012, .0025, 8, "body", .10, 1.5, 5, .18); add(q)
    # A cord round the neck of the basket, and the straps by which she carries it.
    for z, r in ((1.350, .0070), (1.338, .0062)):
        a = np.linspace(0, TAU, 45)[:-1]; p, d = at(a, np.full(44, z)); add(canes("cord", (p + d * .010)[None], d[None], r, "ropestraw", .8, 6, True))


def child(o):
    """The small one in the hollow: a swaddled shape of split cane with a round head and no face. It has got as far as the hips. A light is in it."""
    at0 = np.array([.212, .006, .915]); tilt = turn([1, 0, 0], 12) @ turn([0, 1, 0], -10); f = form([(.0, 0, .046, .050), (.05, 0, .056, .062), (.11, 0, .056, .066), (.155, 0, .040, .050), (.172, 0, .024, .028)]); out = []
    out += weave(f, 14, np.linspace(.012, .165, 17), .0040, WILLOW, 2, "rand", tone=(.75, 1.0), name="child"); out.append(ups(f, np.arange(14) * TAU / 14, np.linspace(0, .172, 7), .0032, DARK, 3, 4, "child")); rng = np.random.default_rng(6); c = np.array([.006, 0, .212])
    for i in range(15):  # its head, wound like a ball of string
        n = norm(rng.normal(0, 1, 3)); u = norm(np.cross(n, [.3, .5, .8])); v = np.cross(n, u); g = np.linspace(0, TAU, 21)[:-1]; d = np.outer(np.cos(g), u) + np.outer(np.sin(g), v); out.append(canes("child", (c + d * [.037, .035, .043] * rng.uniform(.96, 1.05))[None], d[None], .0040, WILLOW, rng.uniform(.75, 1), 4, True))
    m = 26; a = rng.uniform(0, TAU, m); p, d = f(a, np.full(m, .006)); s = np.linspace(0, 1, 5)[None, :, None]; L = rng.uniform(.03, .09, m)[:, None, None]; out.append(canes("child", p[:, None] - UP * L * s + d[:, None] * L * .45 * s ** 1.6, np.repeat(d[:, None], 5, 1), np.linspace(.0034, .0012, 5)[None].repeat(m, 0), WILLOW, rng.uniform(.6, .95, m), 4))
    out.append(outside(Piece("heart", *o.t.ball([.0, 0, .105], (.026, .030, .036), 12, 8), "basketmaker_heart"))); ball = outside(Piece("child", *o.t.ball(c, (.032, .030, .037), 12, 8), "basketmaker_hollow")); out.append(ball)
    for q in out:
        o.add(torso(o, set_down(q, at0, tilt)))
    top = at0 + np.array([.0, 0, .24]) @ tilt; at = form(BODY, 3, .018); e, d = at(np.array([-.30, .02, .33]), np.full(3, SIDE[1] - .002))
    for p in e:  # it hangs from the edge on threads
        o.add(torso(o, rod("thread", [p - [.006, 0, 0], .5 * (p + top) - [0, 0, .010], top], .0016, 4, "ropestraw", "body")))


def trap(o):
    """A fish trap, turned over. Canes stand up where the bait was tied, and two lights look out between the bars."""
    H = o.H; e = H["eye.L"][2]; o.headskin("basketmaker_mask").keep = .30; near = lambda ps: [setattr(p, "paint", .5) or p for p in (ps if isinstance(ps, list) else [ps])]; add = lambda ps: [o.add(p) for p in ps]; x = .034
    at = form([(1.535, x - .006, .092, .092), (1.570, x, .118, .114), (1.625, x + .006, .146, .138), (1.690, x + .006, .152, .146), (1.750, x, .134, .130), (1.805, x - .006, .098, .096), (1.850, x - .012, .058, .058), (1.885, x - .014, .036, .036)], 7, .02); S = 24; o.trap = at
    q = near(ups(at, (np.arange(S) + .5) * TAU / S, np.linspace(1.530, 1.885, 15), .0052, WILLOW, 1, 5, tone=(.55, .95), follow="Head")); add(q)
    for z, n, r, kind, mat in ((1.540, 3, .0062, "wale", DARK), (1.606, 2, .0050, "wale", DARK), (1.632, 1, .0050, "wale", WILLOW), (1.704, 1, .0050, "wale", WILLOW), (1.728, 2, .0050, "wale", DARK), (1.776, 2, .0048, "wale", WILLOW), (1.812, 2, .0046, "wale", DARK), (1.846, 4, .0046, "rand", RED)):
        add(near(weave(lambda a, h: at(a + TAU / S / 2, h), S, z + np.arange(n) * r * 2.5, r, mat, n + int(z * 100), kind, 0, follow="Head", tone=(.7, 1.0))))
    far = canes("far", *[x_.reshape(16, 8, 3) for x_ in at(np.repeat((np.arange(16) + .5) * TAU / 16, 8), np.tile(np.linspace(1.530, 1.885, 8), 16))], .0075, WILLOW, .75, 3, follow="Head"); far.after = 1; far.paint = 2; o.add(far)
    for z in (1.548, 1.612, 1.716, 1.780, 1.820, 1.860):
        a = np.linspace(0, TAU, 25)[:-1]; p, d = at(a, np.full(24, z)); q = canes("far", p[None], d[None], .0095, DARK, .8, 3, True, "Head"); q.after = 1; q.paint = 2; o.add(q)
    back = shell(at, np.linspace(1.545, 1.86, 9), .030, "basketmaker_hollow", 30, (.72, 1.60, 1.72), follow="Head"); o.add(back)
    for s in (1, -1):  # the lights: deep in, a little uneven, not quite where eyes would be
        c = np.array([x + .112, s * .036, e - .004 + s * .002]); o.add(outside(Piece("eye", *o.t.ball(c, (.010, .0135, .0115), 12, 8), "basketmaker_eye", "Head"))); g = np.linspace(0, TAU, 15)[:-1]; o.add(canes("socket", (c + np.stack([0 * g - .002, np.cos(g) * .019, np.sin(g) * .017], 1))[None], np.tile([1.0, 0, 0], (1, 14, 1)), .0040, DARK, .8, 5, True, "Head"))
    # The ends of the canes were never trimmed. They stand up out of the binding and fall all round her like a willow in the rain, and a few are still in leaf.
    rng = np.random.default_rng(3); m = 168; a = (np.arange(m) * TAU / m + rng.normal(0, .04, m)) % TAU; side = np.minimum(a, TAU - a); L = rng.uniform(.62, 1.0, m) * np.interp(side, [0, .42, .75, 1.15, 1.8, 2.6], [.16, .20, .42, .60, .82, 1.02]); n = 12; p, d = at(a, np.full(m, 1.880)); d = d * [1, 1, 0]; d /= np.linalg.norm(d, axis=1, keepdims=True); go = d * rng.uniform(.25, .70, m)[:, None] + UP * rng.uniform(.45, .95, m)[:, None] + rng.normal(0, .12, (m, 3)) - [.10, 0, 0]; pts = [p]; pull = rng.uniform(.75, 1.15, m)[:, None] * np.minimum(1.0, .45 / L)[:, None] ** .3
    for i in range(n - 1):
        go /= np.linalg.norm(go, axis=1, keepdims=True); pts.append(pts[-1] + go * (L * (.40 + 1.2 * i / (n - 2)) / (n - 1))[:, None]); go = go - UP * pull * .80 + rng.normal(0, .07, (m, 3))
        q = pts[-1]; c = np.array([.034, 0]); away = q[:, :2] - c; far = np.linalg.norm(away, axis=1); least = np.interp(q[:, 2], [.95, 1.20, 1.35, 1.50, 1.60, 1.70, 1.78, 1.85, 1.90], [.350, .330, .275, .215, .175, .170, .145, .085, .0]) + .012; push = np.maximum(least - far, 0) * np.interp(i, [0, 3], [0, 1]); q[:, :2] += away / np.maximum(far, 1e-3)[:, None] * push[:, None]
    line = np.stack(pts, 1)
    def fall(q, *_):  # what lies on her back stays with the back when she turns her head
        k = smooth(q.v[:, 2], 1.30, 1.62); w = np.zeros((len(k), len(person.ALL))); w[:, person.B["Head"]] = k; w[:, person.B["Chest"]] = 1 - k; q.bones = w; return q
    for i, mat in enumerate((DARK, DARK, WILLOW)):
        o.add(loose("crown", line[i::3], np.repeat(d[i::3, None], n, 1), np.interp(np.linspace(0, 1, n), [0, .5, 1], [.0052, .0040, .0012]), mat, rng.uniform(.45, .95, len(line[i::3])), 3, fall))
    k, j = rng.integers(0, m, 260), rng.integers(4, n, 260); o.add(fall(pelt("leaf", "basketmaker_green", line[k, j] + rng.normal(0, .003, (260, 3)), d[k], lambda x, y: y * .5 - UP, (.028, .055), .0095, .0014, 6, "Head", .20, .7, 4, .25, tone=(.6, 1.0)))); o.out[-1].paint = .5
    for i in range(5):
        a = np.linspace(0, TAU, 21)[:-1]; p, d = at(a, np.full(20, 1.862 + .0085 * i)); o.add(canes("cord", (p + d * .008)[None], d[None], .0050, "ropestraw", .85, 5, True, "Head"))
    # Her hair, long and wet, falls out under the rim.
    m = 90; a = np.linspace(.95, TAU - .95, m) + rng.normal(0, .03, m); p, d = at(a, np.full(m, 1.552) + rng.uniform(-.01, .02, m)); o.add(pelt("hair", "basketmaker_hair", p - d * .010, d, [0, 0, -1], (.16, .40), .0150, .0040, 5, "Head", .16, 1.7, 6, .07))


def clothes(o):
    """Teal cloth that never dries, a cape of reeds on her shoulders, and shoes of straw."""
    H, t = o.H, o.t; K = H["lowerleg01.L"][2]; o.trousers(CLOTH, 1.72, .012); o.top(CLOTH, 1.90, .016, .020); rng = np.random.default_rng(2)
    under = surface([o.shirt]); A, B_ = H["upperarm01.L"], H["lowerarm01.L"]; along = lambda c: (c - A) @ (B_ - A) / ((B_ - A) @ (B_ - A))
    # Nothing of her is inside the basket, and the left sleeve ends where the arm of cane begins.
    for q, keep in ((o.shirt, lambda c: np.where(c[:, 1] > .10, (along(c) < .36) & (c[:, 2] > 1.30), (c[:, 2] > 1.335) | (c[:, 1] < -.225))), (o.legs, lambda c: c[:, 2] < .645)):
        c = np.array([q.v[list(f)].mean(0) for f in q.f]); k = keep(c); q.f = [f for f, x in zip(q.f, k) if x]; q.uv = [u for u, x in zip(q.uv, k) if x] if q.uv is not None else None
    o.shirt.keep, o.legs.keep = .45, .30; v = o.legs.v
    for a, sg in (("L", 1), ("R", -1)):  # inside the basket the legs of the trousers are gathered, or they would come through it when she kneels
        A, B2 = H["upperleg01." + a], H["lowerleg01." + a]; on = v[:, 1] * sg > 0; c = A + (B2 - A) * ((v[on, 2:3] - A[2]) / (B2[2] - A[2])) - [.030, 0, 0]; v[on, :2] += (c - v[on])[:, :2] * (.72 * smooth(v[on, 2], .525, .625))[:, None]
    b = o.boots("basketmaker_bandage", K - .16, .006, .004); b.keep = .45; o.gloves("basketmaker_bandage")
    # The reed cape: two layers.
    n = H["neck01"]
    for m, u0, u1, L, seed, mat, tone in ((250, .45, 1.0, (.20, .36), 1, "basketmaker_green", (.40, .85)), (310, .22, .95, (.18, .34), 2, "basketmaker_reed", (.45, 1.0)), (200, .0, .50, (.14, .26), 3, "basketmaker_reed", (.5, 1.0))):
        a = rng.uniform(0, TAU, m); u = rng.uniform(u0, u1, m); y = np.sin(a) * (.066 + .205 * u); x = np.cos(a) * (.070 + .080 * u) + n[0] - .004; hits = [under.ray_cast(Vector((float(i), float(j), 1.75)), Vector((0, 0, -1))) for i, j in zip(x, y)]; ok = np.array([h[0] is not None and h[0][2] > 1.33 for h in hits]); P = np.array([h[0] for h, k in zip(hits, ok) if k]) + UP * .006; N = np.array([h[1] for h, k in zip(hits, ok) if k]); N *= np.sign(N[:, 2:3]); a = a[ok]; front = smooth(np.cos(a), .1, .8)
        W = np.stack([np.cos(a), np.sin(a) * 1.3, np.full(len(a), -.9)], 1)
        for on, k in ((front > .5, .62), (front <= .5, 1.0)):
            o.add(pelt("cape", mat, P[on], N[on], lambda p_, n_, W=W[on]: W, (L[0] * k, L[1] * k), .0130, .0028, seed, "body", .14, 1.25, 6, .16, tone=tone, keep=.85))
    o.add(scarf(t, CLOTH, [o.shirt.v], 1.75, 1.05, 4))
    for s, sg in (("L", 1), ("R", -1)):  # cords that hold the bandages
        A, B_ = H["foot." + s], H["lowerleg01." + s]
        for k in range(10):  # wound up the shin
            z = .11 + .034 * k; c = A + (B_ - A) * np.clip((z - A[2]) / (B_[2] - A[2]), 0, 1); r = .0535 + .0016 * k; g = np.linspace(0, TAU, 25); o.add(rod("cord", c + np.stack([np.cos(g) * r * 1.02 - .006, np.sin(g) * r, .012 * np.cos(g * 1 + k * 2.4) + 0 * g + (z - c[2])], 1), .0042, 5, "ropestraw", "Shin" + s, False, .9))


def arm(o):
    """Her left arm is gone. She made a new one of cane, with a hand that holds."""
    H = o.H; A, B_, C = H["upperarm01.L"], H["lowerarm01.L"], H["wrist.L"]; pts = np.array([A + (B_ - A) * .22, A + (B_ - A) * .6, B_ - (B_ - A) * .06, B_ + (C - B_) * .10, B_ + (C - B_) * .5, C + (C - B_) * .02]); line = smooth_line(pts, 10); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; s /= s[-1]; way = np.gradient(line, axis=0); way /= np.linalg.norm(way, axis=1, keepdims=True); ref = np.array([.8, -.2, .55]); size = lambda h: np.interp(h, [0, .25, .48, .56, .70, .92, 1], [.054, .052, .043, .047, .045, .033, .034])
    def at(a, h):
        a, h = np.asarray(a, float), np.asarray(h, float); c = np.stack([np.interp(h, s, line[:, i]) for i in range(3)], 1); d = np.stack([np.interp(h, s, way[:, i]) for i in range(3)], 1); d /= np.linalg.norm(d, axis=1, keepdims=True); x = ref - d * (d @ ref)[:, None]; x /= np.linalg.norm(x, axis=1, keepdims=True); y = np.cross(d, x); n = x * np.cos(a)[:, None] + y * np.sin(a)[:, None]; return c + n * size(h)[:, None], n
    follow = lambda p: o.only(p, "armL", "foreL"); near = lambda p: setattr(p, "paint", .5) or p
    for p in [ups(at, np.arange(14) * TAU / 14, np.linspace(0, 1, 17), .0046, DARK, 4)] + weave(at, 14, np.linspace(.015, .30, 13), .0056, WILLOW, 5) + weave(at, 14, np.linspace(.325, .42, 5), .0056, RED, 6) + weave(at, 14, np.linspace(.60, .90, 14), .0052, WILLOW, 7) + weave(at, 14, np.array([.445, .555, .925, .965]), .0062, DARK, 8, "wale"):
        o.add(near(follow(p)))
    for h in np.linspace(.03, .97, 13):
        a = np.linspace(0, TAU, 11)[:-1]; p, d = at(a, np.full(10, h)); q = canes("far", p[None], d[None], .0135, WILLOW, .75, 3, True); q.after = 1; q.paint = 1 if int(h * 100) % 2 else 2; o.add(follow(q))
    q = shell(at, np.linspace(0, 1, 12), .010, "basketmaker_hollow", 12); o.add(follow(q)); W = "HandL"; n = norm(np.cross(H["finger3-1.L"] - C, H["finger5-1.L"] - H["finger2-1.L"])); rng = np.random.default_rng(8)
    for i in range(1, 6):  # each finger is three canes bound at the joints
        J = np.array([C + (H[f"finger{i}-1.L"] - C) * .10, H[f"finger{i}-1.L"], H[f"finger{i}-2.L"], H[f"finger{i}-3.L"], o.h.tail[f"finger{i}-3.L"]]); l = smooth_line(J, 4); d = np.gradient(l, axis=0); d /= np.linalg.norm(d, axis=1, keepdims=True); x = np.cross(d, n); x /= np.linalg.norm(x, axis=1, keepdims=True); y = np.cross(x, d)
        for k in range(3):
            g = TAU * k / 3 + .4; r = np.interp(np.linspace(0, 1, len(l)), [0, .3, .9, 1], [.0085, .0066, .0052, .0020]); o.add(canes("finger", (l + x * (np.cos(g) * r)[:, None] + y * (np.sin(g) * r)[:, None])[None], (x * np.cos(g) + y * np.sin(g))[None], (r * .80)[None], (WILLOW, DARK, WILLOW)[k], rng.uniform(.7, 1), 5, follow=W, ends=True))
        for j in (4, 8, 12):
            g = np.linspace(0, TAU, 11)[:-1]; o.add(canes("binding", (l[j] + np.outer(np.cos(g), x[j]) * .0125 + np.outer(np.sin(g), y[j]) * .0125)[None], (np.outer(np.cos(g), x[j]) + np.outer(np.sin(g), y[j]))[None], .0030, "ropestraw", .8, 4, True, W))
    o.out = [p for p in o.out if not (p.name == "gloves" and False)]


def lid(o):
    """The lid of the basket, on her left hand. It is her shield, and it is what she shuts herself in with."""
    H = o.H; C = H["wrist.L"]; palm = .5 * (C + H["finger3-1.L"]); d = norm(H["wrist.L"] - H["lowerarm01.L"]); z = norm(np.array([.18, 1.0, .10]) - d * (d @ np.array([.18, 1.0, .10]))); x = d; y = np.cross(z, x); R = .215
    def at(a, h):
        a, h = np.asarray(a, float), np.asarray(h, float); u = np.outer(np.cos(a), x) + np.outer(np.sin(a), y); r = h * R; p = palm + z * .052 + u * r[:, None] + z * (.050 * (1 - h ** 2.2) + .004 * np.sin(a * 3))[:, None]; n = z + u * (.42 * h ** 1.2)[:, None]; return p, n / np.linalg.norm(n, axis=1, keepdims=True)
    near = lambda p: setattr(p, "paint", .5) or p; W = "HandL"
    for p in [ups(at, np.arange(24) * TAU / 24, np.linspace(.10, 1.0, 8), .0044, DARK, 5, 4, follow=W)] + weave(at, 24, np.linspace(.15, .40, 5), .0056, DARK, 1, follow=W) + weave(at, 24, np.linspace(.45, .72, 6), .0056, WILLOW, 2, follow=W) + weave(at, 24, np.linspace(.77, .83, 2), .0056, RED, 3, follow=W) + weave(at, 24, np.array([.88, .93]), .0056, DARK, 4, follow=W) + weave(at, 24, np.array([1.0]), .0074, DARK, 5, "wale", follow=W):
        o.add(near(p))
    for h, mat in ((.18, DARK), (.34, DARK), (.52, WILLOW), (.68, WILLOW), (.82, RED), (.99, DARK)):
        a = np.linspace(0, TAU, 21)[:-1]; p, n = at(a, np.full(20, h)); q = canes("far", p[None], n[None], .0150, mat, .8, 3, True, W); q.after = 1; q.paint = 2; o.add(q)
    o.add(shell(at, np.linspace(.02, 1.0, 7), .006, "basketmaker_hollow", 24, follow=W)); o.add(lathe(at(np.zeros(1), np.zeros(1))[0][0], z, [(.030, -.004), (.031, .006), (.022, .012), (.014, .014), (.012, .026), (.019, .032), (.019, .040), (0, .046)], "bronze", W, 14, "knob"))
    for k in (-1, 1):
        o.add(rod("handle", [palm + z * .068 + x * .075 * k, palm + z * .030 + x * .055 * k, palm + z * .006], [.008, .008, .009], 6, "leather", W, True))


def hung(o):
    """At the rim: her knife on the right, and on the left a bundle of split canes for whatever is missing next."""
    for s in (-1, 1):
        f, top, end = o.hang("Pelvis", (4, 33 * s, -4), 26, 1.2, (0, s, 0)); o.add(rod("cord", [top + [0, -s * -.004, .012], top, top - [0, 0, .055]], .0040, 5, "ropestraw", f)); k = top - UP * .050
        if s < 0:
            rng = np.random.default_rng(1); m = 30; g = rng.uniform(0, TAU, m); r = np.sqrt(rng.uniform(0, 1, m)) * .024; u = np.linspace(0, 1, 6); L = rng.uniform(.17, .235, m); base = k + np.stack([np.cos(g) * r, np.sin(g) * r, rng.uniform(-.01, .03, m)], 1); out = np.stack([np.cos(g), np.sin(g), 0 * g], 1); squeeze = np.interp(u, [0, .30, .6, 1], [1.1, .82, .95, 1.5]); line = np.stack([k[0] + (np.cos(g) * r)[:, None] * squeeze, k[1] + (np.sin(g) * r)[:, None] * squeeze, base[:, 2:3] - L[:, None] * u], -1)
            for i, mat in enumerate((WILLOW, RED, DARK)):
                o.add(canes("bundle", line[i::3], np.repeat(out[i::3, None], 6, 1), .0050, mat, rng.uniform(.6, 1, len(line[i::3])), 5, follow=f, ends=True))
            for z in (.050, .062, .150, .162):
                g = np.linspace(0, TAU, 17)[:-1]; o.add(canes("binding", (k - UP * z + np.stack([np.cos(g), np.sin(g), 0 * g], 1) * .027)[None], np.stack([np.cos(g), np.sin(g), 0 * g], 1)[None], .0050, "ropestraw", .9, 5, True, f))
        else:
            o.add(lathe(k, -UP, [(0, -.004), (.013, 0), (.015, .012), (.0125, .040), (.014, .070), (.016, .086)], "basketmaker_dark", f, 10, "grip")); o.add(lathe(k - UP * .084, -UP, [(.019, 0), (.020, .008), (.017, .014)], "bronze", f, 10, "collar"))
            u = np.linspace(0, 1, 7); w = np.interp(u, [0, .2, .7, 1], [.020, .024, .019, .003]); c = np.stack([.018 * u ** 2, 0 * u, -.096 - .112 * u], 1) + k; h = np.array([1.0, 0, 0]); q = Piece("sheath", np.concatenate([c + h * w[:, None], c + [0, .0085, 0], c - h * w[:, None], c - [0, .0085, 0]]), [[i + 7 * j, i + 1 + 7 * j, i + 1 + 7 * ((j + 1) % 4), i + 7 * ((j + 1) % 4)] for i in range(6) for j in range(4)], "leather", f); o.add(outside(q))
            for i in range(5):
                z = -.112 - .017 * i; ww = float(np.interp((i * .017 + .016) / .112, u, w)) + .002; x = .018 * ((i * .017 + .016) / .112) ** 2; g = np.linspace(0, TAU, 13)[:-1]; o.add(canes("binding", (k + np.stack([x + np.cos(g) * ww, np.sin(g) * .0105, np.full(12, z)], 1))[None], np.stack([np.cos(g), np.sin(g), 0 * g], 1)[None], .0030, "ropestraw", .85, 4, True, f))
