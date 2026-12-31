"""The Archivist: he carries the archive of a drowned town on his back, under its own little roof, and has sewn what no longer fitted in onto the hem of his robe. His face is a folded sheet with one line on it that was never finished."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, collar, lay, sleeve, surface, tear as rip, torso_only, tuck
from mathutils import Vector
from person import finer

LOOK, SHARES = "Archivist", GIANT
FABRIC.update({
    "archivist_robe": ("Cloth", (.060, .098, .182), 1, 0, 1), "archivist_linen": ("Cloth", (.62, .585, .50), 1, 0, 1), "archivist_deep": ("Cloth", (.036, .050, .092), 1, 0, 1), "archivist_paper": ("Paper", (1.30, 1.20, .98), 1, 0, 1), "archivist_old": ("Paper", (.98, .82, .56), 1, 0, 1), "archivist_face": ("Plain", (1.52, 1.45, 1.28), 1.05, 0, .5), "archivist_ink": ("Plain", (.018, .020, .030), .55, 0, .2),
    "archivist_lacquer": ("TimberRed", (.62, .50, .46), .72, 0, .4), "archivist_frame": ("Timber", (1.05, .92, .80), .85, 0, .6), "archivist_shelf": ("Timber", (1.55, 1.35, 1.15), 1, 0, .4), "archivist_tile": ("Tile", (1.15, 1.25, 1.42), .8, 0, .5), "archivist_gold": ("Plain", (.92, .62, .25), .66, 1, .1), "archivist_iron": ("Plain", (.13, .125, .12), .95, .9, .3), "archivist_bamboo": ("Plain", (.52, .40, .19), .75, 0, .6),
    "archivist_blue": ("Hide", (.075, .125, .22), .9, 0, .4), "archivist_ochre": ("Hide", (.38, .26, .115), .9, 0, .4), "archivist_oxblood": ("Hide", (.27, .070, .055), .9, 0, .4), "archivist_grey": ("Hide", (.27, .28, .27), .9, 0, .4), "archivist_green": ("Hide", (.10, .19, .14), .9, 0, .4), "archivist_leather": ("Hide", (.20, .115, .065), .85, 0, .4), "archivist_skin": ("Plain", (.78, .60, .47), .95, 0, .4), "archivist_quill": ("Plain", (1.02, .97, .86), .95, 0, .8), "archivist_wax": ("Plain", (.55, .045, .035), .45, 0, 0), "archivist_lamp": ("Glow", (1.0, .39, .10), 1.25, 0, 0),
})
ROBE, PAPER, OLD, INK, WOOD, FRAME, GOLD = "archivist_robe", "archivist_paper", "archivist_old", "archivist_ink", "archivist_lacquer", "archivist_frame", "archivist_gold"
BOOKS = ["archivist_blue", "archivist_ochre", "archivist_oxblood", "archivist_grey", "archivist_green", "archivist_leather"]
X0, X1 = -14.5, -39.0  # the side of the case that lies against his back, and the outer one, centimetres
LOW, STEP_, TOP = 95.0, 141.0, 205.0  # floor of the case, where it steps out over his shoulders, and its eaves
NARROW, WIDE = 23.5, 33.0  # half its width below and above that step


def make(_):
    o = Colossus(1.78, 1.0, 1.0, 22, (32, 31, 19), gender=1, age=.8, muscle=.35, weight=.35, height=.5, ideal=.4)
    robe(o); face(o); case(o); books(o); straps_(o); hanging(o); return o.done()


# ---- paper ----

def sheet(at, right, down, w, h, mat=PAPER, follow="Chest", curl=0.0, wave=0.0, seed=0, nu=4, nv=5, name="page", thick=.0010, dog=True):
    """A loose page from the middle of its upper edge: a little curled, with a bent corner, and seen from both sides."""
    rng = np.random.default_rng(seed); x, z = norm(np.asarray(right, float)), None; d = norm(np.asarray(down, float) - x * (np.asarray(down, float) @ x)); n = np.cross(x, d); u, v = np.meshgrid(np.linspace(-.5, .5, nu), np.linspace(0, 1, nv)); f = curl * v ** 2 * h + wave * np.sin(v * 5 + rng.uniform(0, 6)) * w + rng.uniform(-.12, .12) * u * w * v
    if dog:
        s = rng.choice([-1, 1]); f = f + .22 * w * np.clip(u * 2 * s + v - 1.35, 0, 1) * 2
    G = np.asarray(at, float) + x * (u * w)[..., None] + d * (v * h)[..., None] + n * f[..., None]; k = np.arange(nu * nv).reshape(nv, nu); F = np.stack([k[:-1, :-1], k[:-1, 1:], k[1:, 1:], k[1:, :-1]], -1).reshape(-1, 4).tolist(); g = G.reshape(-1, 3); m = normals(g, F); e = len(g); p = Piece(name, np.vstack([g + m * thick, g - m * thick]), F + [[e + i for i in q[::-1]] for q in F], mat, follow); uv = np.stack([u.ravel() * w + w, v.ravel() * h], 1); pinned(p, np.vstack([uv, uv]), 5.0); p.light = .5; p.grid = (G, n); return p


def lines(page, count, seed=0, name="writing", follow=None, wide=.0034, margin=.14, share=.9):
    """Writing in columns, as strokes of uneven weight on both faces of a page."""
    G, n = page.grid; rng = np.random.default_rng(seed); parts = []; nv, nu = G.shape[:2]
    for c in range(count):
        if rng.random() > share:
            continue
        u = margin + (1 - 2 * margin) * (c + .5) / count; v = np.linspace(.08, rng.uniform(.55, .93), 7); x = u * (nu - 1); j = min(int(x), nu - 2); a = x - j; L = G[:, j] * (1 - a) + G[:, j + 1] * a; q = np.stack([np.interp(v, np.linspace(0, 1, nv), L[:, k]) for k in range(3)], 1); s = norm(G[0, -1] - G[0, 0]); w = wide * rng.uniform(.35, 1.0, 7)[:, None]; m = norm(np.cross(np.gradient(q, axis=0), s))
        for g in (1, -1):
            o = q + m * g * .0022; V = np.concatenate([o - s * w, o + s * w]); F = [[i, i + 1, i + 8, i + 7] for i in range(6)]; parts.append((V, F if g * np.sum(np.cross(V[1] - V[0], V[8] - V[0]) * m[0]) > 0 else [f[::-1] for f in F]))
    if not parts:
        return []
    p = join(name, parts, INK, follow or page.follow); p.light = .5; p.keep = 1.0; return [p]


def boat(at, way, size, follow="Chest", seed=0):
    """A folded paper boat."""
    x = norm(np.asarray(way, float) * [1, 1, 0]); y = np.array([-x[1], x[0], 0]); k = lambda a, b, c: np.asarray(at) + (x * a + y * b + UP * c) * size; V = np.array([k(-1.0, 0, .62), k(-.52, 0, 0), k(.52, 0, 0), k(1.0, 0, .62), k(0, .34, .40), k(0, -.34, .40), k(0, 0, .95), k(-.36, 0, .42), k(.36, 0, .42), k(0, .16, .06), k(0, -.16, .06)]); F = [[0, 1, 9, 4], [1, 2, 9], [2, 3, 4, 9], [0, 5, 10, 1], [1, 10, 2], [2, 10, 5, 3], [0, 4, 7], [4, 3, 8], [0, 7, 5], [5, 8, 3], [7, 4, 6], [6, 4, 8], [7, 6, 5], [6, 8, 5]]; m = len(V); p = Piece("boat", np.vstack([V, V * .999 + np.asarray(at) * .001]), F + [[i + m for i in f[::-1]] for f in F], PAPER, follow); p.light = .4; p.keep = 2; return p


# ---- what he wears ----

def robe(o):
    """A scholar's robe, belted high, wide in the sleeve. Pages are sewn on from the hem upwards, thick as scales below and few above."""
    H, t = o.H, o.t; add = o.add; W = o.waist; rng = np.random.default_rng(14); low = H["foot.L"][2] + .115
    o.trousers("archivist_deep", 1.72, .012); o.wraps("archivist_old", .30, .94); shirt = o.top(ROBE, 1.30, .016, .012, keep=.42); o.cross("archivist_linen", .030, .005, .10); add(collar(t, [shirt], ROBE, W + .02, .052, .006, lift=.006, deep=.13, end=.09)); k0 = len(o.out)
    for p, sd in zip(o.sleeves(ROBE, 1.80, .095, .17, "archivist_deep", .006, keep=.50), "LR"):
        w = ringed(o, p, sd, .16, 1.80); hem = [x for x in o.out[k0:] if x.name == "hem" and x.v[:, 1].mean() * p.v[:, 1].mean() > 0][0]; hem.bones = np.tile(w[-1], (len(hem.v), 1))
    skirt = o.coat(ROBE, low, 1.42, 26, 11, .060, bend=1.6, keep=.55); skirt.light = .25; rip(skirt, .5, low - .01, low + .09, 4); shade(skirt, lambda v: .58 + .42 * smooth(v[:, 2], low, low + .35))
    under = t.skirt("archivist_linen", W - .02, low - .035, 1.24, 0, 7, .03, expand=.02, frames=26, clouds=[o.legs.v], keep=.28, bend=1.5, name="underrobe"); shade(under, lambda v: .40 + .60 * smooth(v[:, 2], low - .05, low + .25)); add(under)
    # The pages. Each is held by a stitch at its upper edge.
    from scipy.spatial import cKDTree
    c, n = scatter(skirt, 5200, rng, lambda c, n: (n * c * [1, 1, 0]).sum(1) > 0); a = np.arctan2(c[:, 1], c[:, 0]); bones = person_weights(o, skirt); tree_ = cKDTree(skirt.v); rows = np.linspace(low + .075, W - .16, 8); parts, ink = {}, {}
    for i, z in enumerate(rows[::-1]):
        i = len(rows) - 1 - i; r = np.median(np.hypot(c[:, 0], c[:, 1])[np.abs(c[:, 2] - z) < .03]); k = int(TAU * r / .074); share = [1.0, .97, .90, .74, .52, .32, .17, .09][i]
        for j in range(k):
            b = (j + .5 * (i % 2) + rng.uniform(-.14, .14)) * TAU / k; b = (b + math.pi) % TAU - math.pi
            if rng.random() > share or abs(b) < .24:
                continue
            q = np.argmin(((c - [r * math.cos(b), r * math.sin(b), z]) ** 2).sum(1)); nn = norm(n[q] * [1, 1, .3]); x = np.cross(UP, nn); w = rng.uniform(.066, .088); h = rng.uniform(.098, .128); at = c[q] + nn * (.004 + .0012 * (i % 3)) + UP * .02; p = sheet(at, x + UP * rng.uniform(-.12, .12), -UP + nn * rng.uniform(.06, .20), w, h, PAPER if rng.random() < .68 else OLD, "body", rng.uniform(-.05, .22), 0, int(rng.integers(1 << 30)), 3, 4); g = bones[tree_.query(at - UP * .05)[1]]
            for e in [p] + (lines(p, 5, int(rng.integers(1 << 30)), wide=.0023, share=.8) if rng.random() < .50 else []):
                e.bones = np.tile(g, (len(e.v), 1)); e.keep = 1.0 if e is not p else .9; e.tone = np.full(len(e.v), (.52 + .48 * min(1, (z - low + .1) / .30)) * rng.uniform(.86, 1.0)) if e is p else np.ones(len(e.v)); add(e)
    o.robe, o.skirt_ = shirt, skirt
    # Hands that have been in the ink up to the wrist.
    for p in hands(o, "archivist_skin", .0022, 1.70, .8):
        side = p.follow[-1]; w = H[f"wrist.{side}"]; d = norm(o.h.head[f"finger3-1.{side}"] - w); p = finer(p, .012); add(*split(p, lambda c, n: ((c - w) @ d) > .030 + .018 * noise(c * 100, 2.2, 5) + .03 * (noise(c * 100, 1.1, 6) > .62), INK, "inkhand"))
    # Sash with a cord, an ink stone, a bundle of seals and a row of spare quills in it.
    o.sash("archivist_deep", None, .115); g = o.girdle; x = np.max(g.v[:, 0]); q = np.linspace(0, TAU, 49); R = Round(t, [g.v], [0, 0, 0], UP, np.linspace(W - .07, W + .05, 5), ease=2)
    for z in (W - .040, W + .008):
        add(rod("cord", R.point(q, np.full(49, z), .006), .0052, 6, "ivoryrope" if "ivoryrope" in FABRIC else OLD, "Pelvis", False))
    for i, a in enumerate((34, 46, 58)):  # ink bottles
        p = R.point(np.radians(a), W - .055, .018); b = lathe(p, UP + [0, 0, 0], [(.0, -.042), (.013, -.042), (.0165, -.034), (.0165, -.008), (.0125, .002), (.0075, .006), (.0075, .012), (.0100, .014), (.0100, .017)], ["archivist_blue", INK, "archivist_iron"][i], "Pelvis", 14, "bottle"); add(b, lathe(p + UP * .016, UP, [(.0085, 0), (.0085, .012), (.006, .016), (0, .017)], "archivist_wax" if i != 1 else "archivist_bamboo", "Pelvis", 10))
    for i, a in enumerate((-30, -38, -46, -55)):
        p = R.point(np.radians(a), W - .10, .012); add(quill(p, UP + norm(p * [1, 1, 0]) * .18 + np.array([0, -.05 * i, 0]), norm(p * [1, 1, 0]), .20 + .02 * (i % 2), .017, "Pelvis", i))


def ringed(o, p, side, start, end):
    """A wide sleeve turns ring by ring with the arm inside it. By the nearest skin its lower edge would stay behind and tear off the hem."""
    import person
    n = 30; s = np.repeat(np.linspace(start, end, n), len(p.v) // n); w = np.zeros((len(p.v), len(person.ALL))); b = lambda k: person.B[k + side]
    up = smooth(s, .0, .34); e = smooth(s, .80, 1.0); f = smooth(s, 1.0, 1.22); w[:, b("Shoulder")] = 1 - up; w[:, b("Arm")] = up * (1 - e); w[:, b("Elbow")] = up * e * (1 - f); w[:, b("Fore")] = up * e * f; p.bones = w; return w


def person_weights(o, piece):
    """Which bones carry each point of the robe, so that what is sewn on it goes with it."""
    import person
    t = o.t; ids = t.ids[np.isin(t.part, ["torso", "legL", "legR", "shinL", "shinR"])]; from scipy.spatial import cKDTree
    W_ = person.body_weights(t, o.F)[ids]; d, i = cKDTree(t.h.v[ids]).query(piece.v, k=10); k = 1 / (d + .004) ** 2; w = np.einsum("ij,ijk->ik", k / k.sum(1, keepdims=True), W_[i]); return np.pad(w, ((0, 0), (0, len(person.ALL) - w.shape[1])))


def quill(at, way, out, length, wide, follow, seed=0, bend=.16, dark=.24, dipped=False):
    """A feather with a shaft, a vane that has split in places, and a tip that has been dipped. Its nib is at `at`."""
    rng = np.random.default_rng(seed + 50); d = norm(np.asarray(way, float)); o = norm(np.asarray(out, float) - d * (np.asarray(out, float) @ d)); s = np.cross(d, o); n = 10; v = np.linspace(0, 1, n); C = np.asarray(at, float) + d * (v * length)[:, None] + o * (bend * length * v ** 2)[:, None]; w = wide * np.interp(v, [0, .20, .24, .5, .86, 1], [0, 0, .60, 1.0, .80, .12]); parts, tone = [], []
    for g in (1, -1):
        cut = np.ones(n); cut[rng.integers(4, n - 1)] = .55; e = C + s * (g * w * cut * (1.0 if g > 0 else .7))[:, None] + d * (w * .55)[:, None] - o * (w * .22)[:, None]; V = np.concatenate([C, e]); F = [[i, i + 1, n + i + 1, n + i] for i in range(2, n - 1)]; parts += [(V + o * .0008, F), (V - o * .0008, [f[::-1] for f in F])]; k = np.concatenate([np.linspace(.62, 1, n), np.ones(n) * .92]) * rng.uniform(.62, 1.0) * (np.tile(np.interp(v, [0, .42 + .2 * rng.random(), .72, 1], [1, 1, .14, .04]), 2) if dipped else 1.0); tone += [k, k * .8]
    q = join("vane", parts, "archivist_quill", follow); q.tone = np.concatenate(tone); q.light = .5; q.keep = 1.0; c = q.v; r = rod("shaft", C, np.interp(v, [0, .06, .2, 1], [.0006, .0030, .0032, .0010]) * (wide / .02) ** .5, 5, OLD, follow); out_ = [q, r]
    if dark:
        out_.append(rod("nib", C[:3] + 0, np.array([.0010, .0036, .0037]) * (wide / .02) ** .5, 5, INK, follow))
    return out_


def face(o):
    """A sheet folded into a head: every plane has a crease, and there is nothing on it but one line that runs down like a tear."""
    H, t = o.H, o.t; add = o.add; hd = H["head"]; C = hd + [.012, 0, .028]; rng = np.random.default_rng(6)
    P = lambda x, y, z: C + np.array([x, y, z]) * .01
    # Right half, seen from the front: forehead flap, brow, cheek, jaw, side and back of the head.
    pts = {"top": (1.5, 0, 14.2), "fore": (9.3, 0, 9.6), "brow": (11.9, 0, 3.6), "nose": (12.9, 0, -2.4), "lip": (10.6, 0, -6.2), "chin": (8.6, 0, -13.4), "foreS": (6.0, 7.0, 10.4), "browS": (8.6, 6.4, 3.2), "eye": (9.0, 3.2, -.4), "cheek": (8.0, 6.6, -4.2), "jaw": (5.2, 5.0, -10.6), "temple": (1.4, 8.6, 4.8), "ear": (.2, 8.2, -4.0), "hinge": (-.8, 6.0, -9.2), "topS": (-1.0, 5.8, 12.8), "backS": (-6.6, 6.2, 6.0), "back": (-9.0, 0, 7.2), "napeS": (-5.8, 5.2, -5.2), "nape": (-7.6, 0, -5.2), "topB": (-5.2, 0, 13.0), "under": (1.0, 0, -11.2)}
    tri = "top fore foreS|fore brow foreS|brow browS foreS|brow eye browS|brow nose eye|nose cheek eye|eye cheek browS|nose lip cheek|lip jaw cheek|lip chin jaw|foreS browS temple|browS cheek ear|browS ear temple|cheek jaw hinge|cheek hinge ear|top foreS topS|foreS temple topS|topS temple backS|temple ear backS|ear napeS backS|ear hinge napeS|topS backS topB|top topS topB|topB backS back|back backS napeS|back napeS nape|chin under jaw|jaw under hinge|under nape hinge|hinge nape napeS"
    V, F = [], []
    for s in (1, -1):
        for f in tri.split("|"):
            q = [np.array(pts[k]) * [1, s, 1] for k in f.split()]; q = q if s > 0 else q[::-1]; n = np.cross(q[1] - q[0], q[2] - q[0]); q = q if n @ (np.mean(q, 0) - [0, 0, 0]) > 0 else q[::-1]; b = len(V); V += q; F.append([b, b + 1, b + 2])
    p = Piece("sheetface", C + np.array(V) * .01, F, "archivist_face", "Head"); p = finer(p, .016); v = p.v; tone = np.ones(len(v))
    E = [(C + np.array(pts[a]) * [.01, .01 * s, .01], C + np.array(pts[b]) * [.01, .01 * s, .01]) for f in tri.split("|") for a, b in zip(f.split(), f.split()[1:] + f.split()[:1]) for s in (1, -1)]
    for a, b in E:  # creases catch dirt
        k = np.clip(((v - a) @ (b - a)) / max(1e-9, (b - a) @ (b - a)), 0, 1); d = np.linalg.norm(v - a - k[:, None] * (b - a), axis=1); tone = np.minimum(tone, .72 + .28 * smooth(d, .0004, .004))
    p.tone = tone * (.82 + .18 * smooth(v[:, 2], C[2] - .13, C[2] - .02)); p.keep, p.light, p.flat = 1.0, .35, 1; add(p); tree = surface([p])
    # Flaps of the folding: an envelope's lip over the forehead, two at the jaw.
    for pts_, k in ((((1.6, -6.6, 13.9), (1.6, 6.6, 13.9), (11.4, 0, 5.6)), 0),):
        q = np.array(pts_, float); m = q.mean(0); n = norm(np.cross(q[1] - q[0], q[2] - q[0])); n = n if n @ m > 0 else -n; Q = C + (q + n * (.55 if k == 0 else .35)) * .01; f = finer(Piece("flap", np.vstack([Q, Q - n * .0016]), [[0, 1, 2], [5, 4, 3], [0, 3, 4, 1], [1, 4, 5, 2], [2, 5, 3, 0]] if (np.cross(Q[1] - Q[0], Q[2] - Q[0]) @ n) > 0 else [[2, 1, 0], [3, 4, 5], [1, 4, 3, 0], [2, 5, 4, 1], [0, 3, 5, 2]], "archivist_face", "Head"), .03); f.light = .35; add(f)
    # The seal on the forehead flap, broken long ago, and the one line.
    q = np.array([11.0, 0, 6.7]) * .01 + C; n = norm(np.array([.80, 0, .52])); b = Block((-3, -3, -1.5), (3, 3, 1.8), .16); b.add(Ball((0, 0, 0), (1.55, 1.65, .55)), 0).cut(Ball((0, 0, .75), (1.0, 1.0, .45)), .2).cut(Bar((.2, .9, 0), (.10, 1.4, 2), turn([0, 0, 1], 20)), .05).ripple(lambda p: .20 * noise(p, 1.3, 2)); add(set_down(worn(b.piece("seal", "archivist_wax", 700, "Head", 1), dark=.5), q, np.stack([norm(np.cross([0, 1, 0], n)), [0, 1, 0], n])))
    g = np.array([[13, 4.9, 1.6], [13, 4.3, .1], [13, 3.7, -1.6], [13, 3.75, -4.4], [13, 3.5, -7.4], [13, 3.1, -10.2]]) * .01 + C; g = np.array([np.array(h[0]) if (h := tree.ray_cast(Vector(p_), Vector((-1, 0, 0))))[0] is not None else p_ for p_ in smooth_line(g, 5)]); w = .0075 * np.interp(np.linspace(0, 1, len(g)), [0, .06, .25, .6, .85, 1], [.25, .80, .55, .33, .22, .08]); add(stroke(g, w, tree)); add(set_blot(g[-1] + [0, .000, -.004], .0052, tree)); add(set_blot(g[0] + [.0, .002, .002], .0060, tree))
    # The neck: paper wound round and round.
    n0 = H["neck01"]; ax = norm(hd - n0 + [0, 0, .02]); neck = Round(t, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .12]], n0, ax, np.linspace(-.04, .13, 9), reach=.09, near=.012, ease=3)
    for i, z in enumerate(np.linspace(-.012, .080, 6)):
        a = np.linspace(0, TAU, 33); u = neck.point(a, z + .010 * np.sin(a + i * 1.7), .004 + .002 * (i % 2)); add(beam("wrap", u, .026, .003, norm(u - n0 - np.outer((u - n0) @ ax, ax)), OLD if i % 3 == 1 else PAPER, "Neck", .3, per=1))
    # Quills for hair, pushed in by the nib wherever he needed a place for one. Many have been used up.
    for ring_, (k, spread, back, length, rise) in enumerate(((19, 96, .62, .240, .066), (16, 90, 1.15, .215, .060), (11, 74, 2.1, .185, .050))):
        for i in range(k):
            a = math.radians(-spread + 2 * spread * (i + rng.uniform(-.34, .34)) / (k - 1)); L = length * rng.uniform(.70, 1.22) * (1 + .16 * math.cos(a)); r = np.array([-.026 - .018 * ring_, math.sin(a) * rise, .055 + math.cos(a) * rise]); d = norm(np.array([-back + rng.uniform(-.12, .12), math.sin(a + rng.uniform(-.16, .16)), math.cos(a + rng.uniform(-.16, .16)) + .10])); add(quill(C + r - d * .030, d, (1, 0, .2), L, rng.uniform(.0115, .0165), "Head", 70 + 40 * ring_ + i, rng.uniform(-.24, -.02), 0, rng.random() < .72))


def stroke(line, w, tree, name="line"):
    """A brush stroke that lies on the folded sheet."""
    L = np.asarray(line, float) + [.0012, 0, 0]; d = norm(np.gradient(L, axis=0)); s = norm(np.cross(d, [1.0, 0, 0])); A, B = L + s * w[:, None], L - s * w[:, None]
    for q in (A, B):
        for i, p in enumerate(q):
            h = tree.ray_cast(Vector((p[0] + .05, p[1], p[2])), Vector((-1, 0, 0))); q[i, 0] = h[0][0] + .0011 if h[0] is not None else p[0]
    n = len(L); p = Piece(name, np.vstack([A, B]), [[i, i + n, i + n + 1, i + 1] for i in range(n - 1)], INK, "Head"); p.f = p.f if normals(p.v, p.f)[:, 0].mean() > 0 else [f[::-1] for f in p.f]; p.light, p.keep = .5, 2; return p


def set_blot(at, r, tree):
    a = np.linspace(0, TAU, 15)[:-1]; q = np.asarray(at) + np.stack([0 * a, np.cos(a) * r * (1 + .25 * np.sin(a * 3)), np.sin(a) * r * (1.15 + .2 * np.cos(a * 2))], 1); q = np.vstack([q, [at]])
    for i, p in enumerate(q):
        h = tree.ray_cast(Vector((p[0] + .05, p[1], p[2])), Vector((-1, 0, 0))); q[i, 0] = h[0][0] + .0014 if h[0] is not None else p[0]
    p = Piece("blot", q, [[i, (i + 1) % 14, 14] for i in range(14)], INK, "Head"); p.light, p.keep = .5, 2; return p


# ---- what he carries ----

def case(o):
    """The archive: a lacquered case that steps out over his shoulders, open to both sides, with a tiled roof that has sagged."""
    add = o.add; m = lambda *p: np.array(p, float) * .01; bar = lambda name, a, b, w, h, out, mat=WOOD, k=.22, rough=0.0, seed=0: add(worn(beam(name, [m(*a), m(*b)], w * .01, h * .01, out, mat, "Chest", k, rough=rough, seed=seed), dark=.55)); xs = (X0 - 1.4, X1 + 1.4); F, U = (1, 0, 0), (0, 0, 1)
    for s in (1, -1):
        for x in xs:
            bar("post", (x, s * NARROW, LOW - 5), (x, s * NARROW, STEP_ + 1), 3.2, 3.2, F); bar("post", (x, s * WIDE, STEP_ - 3), (x, s * WIDE, TOP + 1), 3.0, 3.0, F)
            for z in (LOW - 5, TOP - 1):  # shoes of iron and bronze
                y = NARROW if z < 120 else WIDE; add(beam("shoe", [m(x, s * y, z), m(x, s * y, z + 4.5)], .038, .038, F, GOLD, "Chest", .2))
            add(worn(beam("brace", [m(x, s * (NARROW + .5), STEP_ - 16), m(x, s * (NARROW + 5.5), STEP_ - 9), m(x, s * (WIDE - .2), STEP_ - 1.5)], .022, .026, F, WOOD, "Chest", .25), dark=.5))
        # Side walls: panels below, a lattice above.
        add(worn(beam("panel", [m(.5 * sum(xs), s * (NARROW - .2), LOW), m(.5 * sum(xs), s * (NARROW - .2), STEP_)], abs(xs[1] - xs[0]) * .01, .010, (0, s, 0), WOOD, "Chest", .3), dark=.5))
        for i in range(4):
            x = xs[0] + (xs[1] - xs[0]) * (i + .5) / 4; bar("lattice", (x, s * WIDE, STEP_), (x, s * WIDE, TOP), 1.0, 1.0, (0, s, 0), FRAME)
        for z in np.linspace(STEP_ + 9, TOP - 9, 5):
            bar("lattice", (xs[0], s * (WIDE + .2), z), (xs[1], s * (WIDE + .2), z), 1.0, .9, (0, s, 0), FRAME)
    o.boards = [LOW + 1.2, LOW + 17.5, LOW + 32, STEP_ + .5, STEP_ + 17, STEP_ + 33.5, STEP_ + 49, TOP - .5]
    for i, z in enumerate(o.boards):
        y = NARROW if z < STEP_ - 2 else WIDE; big = i in (0, 3, 7); u = np.linspace(-1, 1, 7); sag = lambda k: z - (.7 if not big else .3) * (1 - k * k); add(worn(beam("board", [m(.5 * sum(xs), k * (y + (2.6 if big else 0)), sag(k)) for k in u], (abs(xs[1] - xs[0]) + (4.6 if big else .8)) * .01, (2.4 if big else 1.5) * .01, U, WOOD if big else "archivist_shelf", "Chest", .25, per=1), dark=.5))
        if big:
            for x in (X0 + .75, X1 - .75):
                bar("goldline", (x, -y - 1.8, z), (x, y + 1.8, z), .7, .5, F, GOLD)
    for s in (1, -1):  # a wall in the middle, so that both sides have shelves
        add(worn(beam("wall", [m(.5 * sum(xs), 0, LOW), m(.5 * sum(xs), 0, STEP_)], 2 * NARROW * .01, .008, F, FRAME, "Chest", .3), dark=.4)) if s > 0 else None
    add(worn(beam("wall", [m(.5 * sum(xs), 0, STEP_), m(.5 * sum(xs), 0, TOP)], 2 * WIDE * .01, .008, F, FRAME, "Chest", .3), dark=.4)); add(studs([m(x + (1.7 if x > -25 else -1.7), s * y, z) for x in xs for s in (1, -1) for y, z in ((NARROW, LOW + 9), (NARROW, STEP_ - 20), (WIDE, STEP_ + 6), (WIDE, TOP - 8))], [(1 if i < 8 else -1, 0, 0) for i in range(16)], .010, GOLD, "Chest"))
    roof(o)


def roof(o):
    """Two slopes with rows of tiles, turned-up eaves, a ridge with a wave at each end, and moss where the water stands."""
    add = o.add; xm = .5 * (X0 + X1); half, run = WIDE + 11.0, 25.5; n = 17
    lift = lambda y: 5.0 * np.abs(y / half) ** 3.2; top = TOP + 19.0
    def slope(s):
        def at(u, v):
            y = (2 * u - 1) * half * (.86 + .14 * v); x = xm + s * run * v; k = u * n; r = np.abs(np.sin(k * math.pi)); step = .75 * ((v * 6) % 1.0); return np.stack([x, y, top - 17.5 * v ** .80 + lift(y) * v + 1.05 * r ** .8 - step - .5 * np.sin(math.pi * v) + .5 * np.sin(y * .11 + 1)], 1) * .01
        return at
    for s in (1, -1):
        p = Patch(slope(s), [xm * .01, 0, TOP * .01 - .2], 8 * n + 1, 25); q = p.shell("tiles", "archivist_tile", .012, "Chest", .30, 3); worn(q, dark=.42, gain=1.3); add(q); add(grown_over(q, lambda c, nn: (nn[:, 2] > .1) & (noise(c * 100, 6, 5 + s) + .5 * noise(c * 100, 1.8, 7) > .44), "moss" if "moss" in FABRIC else "archivist_green", .0030, "moss", .2))
        for i in range(n + 1):  # round ends along the eaves
            y = (2 * i / n - 1) * half; c = np.array([xm + s * (run + .3), y, top - 17.5 + lift(y) + .3 + .5 * math.sin(y * .11 + 1) - .9]) * .01; add(lathe(c, (s, 0, -.12), [(.0, -.03), (.0150, -.03), (.0165, .004), (.0130, .007), (.0115, .0045), (.005, .006), (0, .0065)], "archivist_tile", "Chest", 10, "tileend"))
        g = np.linspace(-1, 1, 15); e = np.stack([np.full(15, xm + s * (run - 1.5)), g * (half - 1.5), top - 20.6 + lift(g * half)], 1) * .01; add(worn(beam("fascia", e, .034, .018, (s, 0, 0), WOOD, "Chest", .2, per=1), dark=.5))
        for y in np.linspace(-half + 6, half - 6, 13):  # rafters
            add(beam("rafter", [np.array([xm + s * 9, y, TOP + 6.2 + lift(y) * .3]) * .01, np.array([xm + s * (run + .5), y, top - 20.2 + lift(y)]) * .01], .017, .020, UP, FRAME, "Chest", .2))
    g = np.linspace(-1, 1, 13); L = np.stack([np.full(13, xm), g * (half * .90), top + .6 + 3.6 * np.abs(g) ** 3 + .5 * np.sin(g * half * .11 + 1)], 1); add(worn(beam("ridge", L * .01, .046, .044, UP, "archivist_tile", "Chest", .25, per=1), dark=.5)); add(rod("ridgecap", (L + [0, 0, 2.6]) * .01, .021, 9, "archivist_tile", "Chest")); add(rod("ridgeline", (L + [2.4, 0, .3]) * .01, .004, 5, GOLD, "Chest"), rod("ridgeline", (L + [-2.4, 0, .3]) * .01, .004, 5, GOLD, "Chest"))
    for s in (1, -1):  # a wave curls up at each end of the ridge
        e = L[-1 if s > 0 else 0]; b = Block((-5, -9, -5), (5, 11, 15), .42); a = np.linspace(-.4, 4.4, 22); r = np.linspace(6.0, 1.3, 22); b.add(Line(np.stack([0 * a, 2.2 - np.cos(a) * r * .95, 4.6 + np.sin(a - .3) * r], 1), np.linspace(2.5, .8, 22)), .6).add(Ball((0, -2.5, 0), (3.0, 4.5, 3.4)), 1.5); [b.add(Line([(0, 4.6 + .4 * k, -1 + 3.2 * k), (0, 7.4 + 1.4 * k, .5 + 3.8 * k)], [1.4, .35]), .8) for k in range(3)]; b.ripple(lambda p: .22 * np.cos(np.hypot(p[:, 1] - 2.2, p[:, 2] - 4.6) * 3.6)); q = worn(b.piece("wave", "archivist_tile", 1500, "Chest", 1), dark=.4); add(set_down(q, (e + [0, s * -1.0, 1.0]) * .01, np.stack([[1, 0, 0], [0, s, 0], [0, 0, 1.0]]) if s > 0 else np.stack([[-1, 0, 0], [0, -1, 0], [0, 0, 1.0]])))
    # Gables: a board with a round window that looks like an eye.
    for s in (1, -1):
        p = Patch(lambda u, v, s=s: np.stack([xm + (2 * u - 1) * run * .80 * v, np.full_like(u, s * (half * .80)), top - 1.5 - 14.0 * v ** .8], 1) * .01, [xm * .01, 0, TOP * .01], 13, 8); add(p.shell("gable", WOOD, .012, "Chest", .8, 8)); add(lathe(np.array([xm, s * (half * .80 + .3), top - 9.6]) * .01, (0, s, 0), [(.036, -.004), (.040, .004), (.034, .010), (.028, .006), (.026, .001), (0, .001)], GOLD, "Chest", 20))


def books(o):
    """Ledgers, rolls, cards and folded boats, packed by somebody who knew where everything was."""
    add = o.add; rng = np.random.default_rng(23); bd = o.boards; xm = .5 * (X0 + X1); sides = ((1, X0 - 1.0), (-1, X1 + 1.0)); parts, afar = {}, {}
    def book(at, up, out, h, d, t, k):
        """One ledger by the middle of its foot at the spine: rounded spine with bands, boards that stand over the pages."""
        z, x = norm(np.asarray(up, float)), None; x = norm(np.asarray(out, float) - z * (np.asarray(out, float) @ z)); y = np.cross(z, x); prof = np.array([[-d, -t * .5], [-.35, -t * .5], [.05, -t * .40], [.30, -t * .15], [.30, t * .15], [.05, t * .40], [-.35, t * .5], [-d, t * .5]]); n = len(prof); V = np.concatenate([np.asarray(at) + (prof[:, :1] * x + prof[:, 1:] * y + z * e) for e in (0, h)]) * .01; F = [[i, (i + 1) % n, n + (i + 1) % n, n + i] for i in range(n - 1)] + [list(range(n))[::-1], list(range(n, 2 * n))]; p = Piece("book", V, F, "x"); c = p.v.mean(0); F = [f if np.cross(V[f[1]] - V[f[0]], V[f[2]] - V[f[0]]) @ (V[f].mean(0) - c) > 0 else f[::-1] for f in F]; parts.setdefault(BOOKS[k], []).append((V, F)); afar.setdefault(BOOKS[k], []).append((np.array([np.asarray(at) + x * .55 + y * t * g + z * h * e for g, e in ((-.46, 0), (.46, 0), (.46, 1), (-.46, 1))]) * .01, [[0, 1, 2, 3]])); b = Piece("b", *cube(np.asarray(at) - x * (d * .5 + .1) + z * h * .5, [x, y, z], [d * .5 - .15, t * .5 - .28, h * .5 + .02]), "x"); parts.setdefault(PAPER if k % 2 else OLD, []).append((b.v * .01, b.f))
        for e in ((.18, .82) if h > 9 else (.5,)):
            q = prof[1:7] * [1.0, 1.05] + [.10, 0]; W_ = np.concatenate([np.asarray(at) + (q[:, :1] * x + q[:, 1:] * y + z * (h * e + g)) for g in (-.28, .28)]) * .01; G = [[i, i + 1, i + 7, i + 6] for i in range(5)]; G = [f if np.cross(W_[f[1]] - W_[f[0]], W_[f[2]] - W_[f[0]]) @ (W_[f].mean(0) - c) > 0 else f[::-1] for f in G]; parts.setdefault(GOLD, []).append((W_, G))
    for i in range(len(bd) - 1):
        z, room = bd[i] + (1.5 if i in (0, 3) else .9), bd[i + 1] - bd[i] - 2.6; half = (NARROW if bd[i] < STEP_ - 2 else WIDE) - 2.4
        for s, x in sides:
            if i == 5 and s < 0 or i == 1 and s > 0:  # rolls, laid in a heap
                r = 2.05; row = 0; y = -half + r
                while row < 3:
                    e = rng.uniform(.85, 1.1); L = rng.uniform(9, 11.0); c = np.array([x - s * 1.0 + s * rng.uniform(-.8, 1.4), y + r * (row % 2), z + r + row * r * 1.78 - .5 * (row > 0)]); parts.setdefault(PAPER if rng.random() < .6 else OLD, []).append(roll(c * .01, (s, rng.uniform(-.04, .04), 0), r * e * .0098, L * .01)); parts.setdefault([GOLD, "archivist_wax", "archivist_deep"][int(rng.integers(3))], []).append(ring((c - [s * 2.2, 0, 0]) * .01, (s, 0, 0), r * e * .0102, .006)); y += 2 * r * 1.02
                    if y + r * (1 + row % 2) > half or (row == 2 and rng.random() < .12):
                        row += 1; y = -half + r
                continue
            if i in (3,) and s < 0 or i == 2 and s > 0:  # drawers with cards
                n = 6 if half > 25 else 4; w = 2 * half / n
                for k in range(n):
                    for j in range(2):
                        c = np.array([x - s * 4.2, -half + w * (k + .5), z + room * (.26 + .50 * j)]); out = 5.2 if (k, j) in ((1, 1), (4, 0)) else 0; parts.setdefault("archivist_shelf", []).append(cube((c + [s * out, 0, 0]) * .01, np.eye(3), np.array([4.0, w * .47, room * .235]) * .01)); parts.setdefault(GOLD, []).append(ring((c + [s * (out + 4.6), 0, -.6]) * .01, (0, 1, 0), .011, .0035)); parts.setdefault(PAPER, []).append(cube((c + [s * (out + 4.05), 0, room * .12]) * .01, np.eye(3), np.array([.06, w * .22, 1.0]) * .01))
                        if out:
                            for e in range(7):
                                parts.setdefault(PAPER if e % 3 else OLD, []).append(cube((c + [s * (out - 3 + e * .95), rng.uniform(-.3, .3), room * .235 + rng.uniform(.4, 1.6)]) * .01, turn([0, 1, 0], s * rng.uniform(4, 22)), np.array([.05, w * .36, 1.6]) * .01))
                continue
            y = -half; gap = rng.uniform(-half * .3, half * .3); did = False
            while y < half - 2:
                t = rng.uniform(1.9, 4.4); h = min(room - .8, rng.uniform(.62, .97) * room); d = rng.uniform(8.0, 10.6)
                if not did and y > gap and i != 0:  # a gap where one was taken out: the next one leans, or a boat sits there
                    did = True
                    if i % 2:
                        add(boat(np.array([x - s * 3.8, y + 5.2, z]) * .01, (s * .5, 1, 0), .044, "Chest")); y += 10.8
                    else:
                        a = math.radians(17); book((x - s * 1.0, y + 4.4 + h * math.sin(a) * .5 - 1.5, z), (0, -math.sin(a), math.cos(a)), (s, 0, 0), h, d, t, int(rng.integers(6))); y += h * math.sin(a) + t + 3.4
                    continue
                if y + t > half:
                    break
                book((x - s * rng.uniform(.4, 1.6), y + t * .5, z), (0, 0, 1), (s, 0, 0), h, d, t * .96, int(rng.integers(6))); y += t
    for mat, g in parts.items():
        q = join("shelved", g, mat, "Chest"); q.keep = 1.0; q.light = .15; add(q)
    for mat, g in afar.items():  # from far away a book is only its back, in its own colour
        q = join("spines", g, mat, "Chest"); q.keep = 99; q.after = 2; q.light = .5; add(q)
    # Pages that stick out, about to fall.
    for i in range(16):
        s, x = sides[i % 2]; k = int(rng.integers(0, len(bd) - 1)); half = (NARROW if bd[k] < STEP_ - 2 else WIDE) - 4; at = np.array([x + s * .5, rng.uniform(-half, half), bd[k] + rng.uniform(2, 11)]) * .01; p = sheet(at, (0, s, rng.uniform(-.4, .4)), (s, 0, -rng.uniform(.25, 1.6)), .075, .11, PAPER if i % 3 else OLD, "Chest", -.35 * s, .02, 300 + i, 3, 5); add(p, *lines(p, 6, i, wide=.0022))
    # A ladder hooked on at his left, and rolled maps in a sling at his right.
    y = WIDE + 5.6; g = np.linspace(LOW - 2, TOP - 12, 9)
    for x in (X0 - 5.2, X1 + 4.4):
        add(rod("ladder", np.array([[x, y + 1.8 * (1 - (z - LOW) / 100), z] for z in g]) * .01, .0135, 9, "archivist_bamboo", "Chest")); [add(lathe(np.array([x, y + 1.8 * (1 - (z - LOW) / 100), z]) * .01, UP, [(.0135, -.006), (.0160, -.001), (.0160, .001), (.0135, .006)], "archivist_bamboo", "Chest", 9, "node")) for z in np.arange(LOW + 6, TOP - 14, 17.5)]
    for z in np.arange(LOW + 6, TOP - 16, 13.5):
        yy = y + 1.8 * (1 - (z - LOW) / 100); add(rod("rung", np.array([[X0 - 2.6, yy, z], [X1 + 1.8, yy, z]]) * .01, .0095, 7, "archivist_bamboo", "Chest")); [add(torus(np.array([x, yy, z]) * .01, (.1, 1, 0), .0155, .0045)) for x in (X0 - 5.2, X1 + 4.4)]
    for z in (TOP - 14.5, STEP_ + 6):
        for x in (X0 - 5.2, X1 + 4.4):
            add(rod("hook", np.array([[x, WIDE, z + 1], [x, WIDE + 3.4, z + 2.0], [x, WIDE + 7.0, z + 1.2], [x, WIDE + 7.6, z - 1.2], [x, WIDE + 6.2, z - 2.8]]) * .01, .0048, 6, "archivist_iron", "Chest"))
    for i in range(5):
        a = TAU * i / 5; c = np.array([xm + 4.0 * math.cos(a), -(WIDE + 6.0 + 3.2 * math.sin(a)), STEP_ + 1 + 3 * (i % 3)]); L = 44 + 7 * (i % 3); v, f = roll(c * .01 + UP * L * .01, (.03 * math.cos(a), -.05, 1), .026, L * .01); add(Piece("map", v, f, PAPER if i % 2 else OLD, "Chest")); add(Piece("mapring", *ring((c + [0, 0, L * .8]) * .01, (0, 0, 1), .0272, .012), "archivist_wax" if i % 2 else "archivist_deep", "Chest"))
    q = lathe(np.array([xm, -(WIDE + 6.2), STEP_ - 4]) * .01, UP, [(.0, -.01), (.070, -.01), (.082, .02), (.086, .12), (.090, .20), (.094, .205), (.090, .21), (.082, .20), (.076, .05), (0, .04)], "archivist_leather", "Chest", 18, "sling"); add(q, torus(np.array([xm, -(WIDE + 6.2), STEP_ + 13]) * .01, UP, .092, .0045, GOLD))
    for z in (STEP_ + 5, STEP_ + 14):
        add(rod("tie", np.array([[xm + 6, -WIDE, z], [xm + 9.4, -(WIDE + 6), z], [xm, -(WIDE + 15.4), z - .6], [xm - 9.4, -(WIDE + 6), z], [xm - 6, -WIDE, z]]) * .01, .0050, 6, "archivist_leather", "Chest"))


def cube(at, axes, half, c=.16):
    """A block with broken edges: points and faces."""
    h = np.asarray(half, float); k = min(h) * c; V = np.array([[sx * (h[0] - (k if a else 0)), sy * (h[1] - (0 if a else k)), sz * h[2]] for sz in (-1, 1) for sx, sy, a in ((1, -1, 0), (1, 1, 0), (1, 1, 1), (-1, 1, 1), (-1, 1, 0), (-1, -1, 0), (-1, -1, 1), (1, -1, 1))]); F = [[i, (i + 1) % 8, 8 + (i + 1) % 8, 8 + i] for i in range(8)] + [list(range(8))[::-1], list(range(8, 16))]; return np.asarray(at, float) + V @ np.asarray(axes, float), F


def roll(at, axis, r, L, n=11):
    """A rolled sheet whose end shows the turns of the paper. `at` is the middle of the near end."""
    z = norm(np.asarray(axis, float)); x = norm(np.cross(z, [.3, .2, 1.0] if abs(z[2]) < .9 else [1.0, 0, 0])); y = np.cross(z, x); a = np.linspace(0, TAU, n, endpoint=False); c = np.outer(np.cos(a), x) + np.outer(np.sin(a), y); V = np.concatenate([np.asarray(at) - z * L + c * r, np.asarray(at) + c * r, np.asarray(at) + c * r * .72, np.asarray(at) - z * r * .5 + c * r * .62, np.asarray(at) - z * r * .1 + c * r * .42, np.asarray(at) - z * r * .9 + c * r * .16]); F = [[i * n + j, i * n + (j + 1) % n, i * n + n + (j + 1) % n, i * n + n + j] for i in range(5) for j in range(n)] + [[5 * n + j for j in range(n)], list(range(n))[::-1]]; return V, F


def ring(at, axis, r, wide, n=11):
    z = norm(np.asarray(axis, float)); x = norm(np.cross(z, [.3, .2, 1.0] if abs(z[2]) < .9 else [1.0, 0, 0])); y = np.cross(z, x); a = np.linspace(0, TAU, n, endpoint=False); c = np.outer(np.cos(a), x) + np.outer(np.sin(a), y); V = np.concatenate([np.asarray(at) - z * wide * .5 + c * r, np.asarray(at) - z * wide * .4 + c * r * 1.07, np.asarray(at) + z * wide * .4 + c * r * 1.07, np.asarray(at) + z * wide * .5 + c * r]); return V, [[i * n + j, i * n + (j + 1) % n, i * n + n + (j + 1) % n, i * n + n + j] for i in range(3) for j in range(n)]


def torus(at, axis, r, thin_, mat="archivist_leather", n=14):
    z = norm(np.asarray(axis, float)); x = norm(np.cross(z, [.3, .2, 1.0])); y = np.cross(z, x); a = np.linspace(0, TAU, n + 1); return rod("lashing", np.asarray(at) + np.outer(np.cos(a), x) * r + np.outer(np.sin(a), y) * r, thin_, 5, mat, "Chest", False)


def straps_(o):
    """Two broad straps with buckles, and one across, that hold all of it on an old man."""
    add = o.add; H = o.H; S = H["upperarm01.L"]; W = o.waist; tree = surface([o.robe])
    for s in (1, -1):
        g = np.array([[-.145, s * .100, S[2] + .010], [-.075, s * .112, S[2] + .052], [.0, s * .115, S[2] + .040], [.080, s * .104, S[2] - .020], [.115, s * .102, S[2] - .12], [.085, s * .135, S[2] - .22], [.0, s * .165, S[2] - .27], [-.085, s * .135, S[2] - .28], [-.150, s * .100, S[2] - .28]]); add(lay("strap", g, tree, .046, "archivist_leather", "Chest", .008, .004, away=np.array([0, 0, S[2] - .12]))); add(lay("strapedge", g, tree, .034, "archivist_ochre", "Chest", .0095, .004, away=np.array([0, 0, S[2] - .12])))
        h = tree.ray_cast(Vector((1, s * .102, S[2] - .10)), Vector((-1, 0, 0))); c = np.array(h[0]) + [.016, 0, 0]; add(rod("buckle", [c + np.array([0, y, z]) for y, z in ((-.030, -.020), (.030, -.020), (.030, .020), (-.030, .020), (-.030, -.020))], .0045, 6, GOLD, "Chest", False), rod("tongue", [c + [0, -.004, -.022], c + [.004, 0, .022]], .0032, 5, GOLD, "Chest"))
    z = S[2] - .115; g = np.array([[.13, y, z + .010 * math.cos(y * 20)] for y in np.linspace(-.10, .10, 7)]); add(lay("strap", g, tree, .030, "archivist_leather", "Chest", .007, .006, away=np.array([0, 0, z]))); h = tree.ray_cast(Vector((1, 0, z)), Vector((-1, 0, 0))); c = np.array(h[0]) + [.013, 0, .008]; add(lathe(c, (1, 0, 0), [(.026, -.006), (.028, .002), (.022, .006), (.018, .004), (.012, .008), (0, .009)], GOLD, "Chest", 18, "clasp"))
    # A key ring, and tickets of the ferry pinned to his chest.
    for i in range(5):
        y = -.030 - .020 * i; h = tree.ray_cast(Vector((1, y, S[2] - .17)), Vector((-1, 0, 0))); n = norm(np.array(h[1])); n = n if n[0] > 0 else -n; p = sheet(np.array(h[0]) + n * .006, (.1, 1, .1 * (i % 3 - 1)), -UP + n * .1, .034, .060, OLD if i % 2 else PAPER, "Chest", .10, 0, 400 + i, 3, 4); add(p, *lines(p, 2, i, wide=.0030)); add(Piece("pinhead", *o.t.ball(np.array(h[0]) + n * .010, (.0045, .0045, .0045), 7, 5), "archivist_wax", "Chest"))


def hanging(o):
    """Strips of the register under the case, two at his belt that say who he is, and a paper lamp under the eaves."""
    add = o.add; rng = np.random.default_rng(9)
    for i, y in enumerate((-20, -7, 7, 20)):
        L = (38, 46, 42, 35)[i]; b, a, e = o.hang("Back", (-13, y, -62), L, 5, (-1, 0, 0)); p = sheet(a + [0, 0, .015], (0, 1, 0), (0, 0, -1), .105 - .012 * (i % 2), L * .01 + .015, PAPER if i % 3 else OLD, b, .02, .045, 500 + i, 5, 15, "strip", dog=False); shade(p, lambda v: .62 + .38 * smooth(v[:, 2], e[2] - .05, e[2] + .2)); add(rip(p, .30, e[2] - .02, e[2] + .06, i) or p); add(*lines(p, 6, 60 + i, wide=.0036)); s = Piece("seal", *o.t.ball(e + UP * (.09 + .03 * (i % 2)) + [-.004, .02, 0], (.004, .020, .020), 14, 6), "archivist_wax", b); add(s, rod("stick", [a + [0, -.062, .014], a + [0, .062, .014]], .006, 7, "archivist_bamboo", b))
    for s in (-1, 1):
        b, a, e = o.hang("Pelvis", (15, 8 * s, 4), 50, 5, (1, 0, 0), 9); p = sheet(a + [0, 0, .012], (0, 1, 0), (0, 0, -1), .088, .51, PAPER, b, -.015, .035, 520 + s, 5, 16, "strip", dog=False); shade(p, lambda v: .62 + .38 * smooth(v[:, 2], e[2] - .05, e[2] + .2)); rip(p, .30, e[2] - .02, e[2] + .06, 7 + s); add(p); add(*lines(p, 4, 70 + s, wide=.0042)); add(rod("stick", [a + [.002, -.052, .010], a + [.002, .052, .010]], .0055, 7, "archivist_bamboo", b)); add(Piece("seal", *o.t.ball(a + [.006, .012 * s, -.035], (.006, .019, .019), 14, 6), "archivist_wax", b))
    xm = .5 * (X0 + X1); at = np.array([(X0 + 11.0) * .01, (WIDE + 5.5) * .01, 2.045]); y = o.local("Back", at); b, a, e = o.hang("Back", [round(v, 1) for v in y], 30, 1.4, (1, 0, 0)); c = a - UP * .175; add(rod("lampcord", [a + UP * .02, a - UP * .085], .0030, 5, "archivist_leather", b)); g = np.linspace(-1, 1, 15); p = lathe(c, UP, [(.030 + .052 * math.sqrt(max(0, 1 - (k * .92) ** 2)) + .0030 * (i % 2), k * .082) for i, k in enumerate(g)], "archivist_lamp", b, 18, "lamp"); shade(p, lambda v: .55 + .45 * (1 - np.abs((v[:, 2] - c[2]) / .085))); add(p)
    for z in (1, -1):
        add(lathe(c + UP * .082 * z, UP * z, [(.0, -.006), (.050, -.006), (.052, .004), (.044, .010), (.020, .012), (0, .012)], WOOD, b, 18, "lampcap"))
    for i in range(5):
        add(rod("tasselthread", [c - UP * .09 + [.004 * math.cos(i * 1.26), .004 * math.sin(i * 1.26), 0], c - UP * .128 + [.009 * math.cos(i * 1.26), .009 * math.sin(i * 1.26), 0]], .0032, 4, "archivist_wax", b))
