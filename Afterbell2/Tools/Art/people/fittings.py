"""Armour, headgear, hair and trimmings that go over the clothes of dress.py. All sizes in metres, X forward, Y to the left."""
import math
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
import dress
from dress import Piece, grid, join, norm, normals, outward, smooth

TAU = 2 * math.pi


class Round:
    """The outside of whatever stands around an axis: a radius for every angle and height."""

    def __init__(self, t, clouds, at, axis, heights, fwd=(1, 0, 0), pad=0.0, reach=None, near=.02, ease=2):
        self.at, self.h = np.asarray(at, float), np.asarray(heights, float); axis = norm(np.asarray(axis, float)); rows = []
        for h in self.h:
            _, R, self.x, self.y, self.z = t.outline(clouds, self.at + axis * h, axis, np.asarray(fwd, float), near, 72, pad, reach); rows.append(R)
        R = np.array(rows); ok = np.nonzero(~np.isnan(R).any(1))[0]  # heights past the end of the cloth borrow the nearest ring
        R = R[ok[np.abs(np.arange(len(R))[:, None] - ok[None]).argmin(1)]]
        for _ in range(ease):
            R = .5 * R + .25 * (np.vstack([R[:1], R[:-1]]) + np.vstack([R[1:], R[-1:]]))
        self.R = R

    def radius(self, a, h):
        a = np.mod(np.asarray(a, float), TAU) / TAU * 72; i = np.floor(a).astype(int) % 72; k = a - np.floor(a); h = np.clip(np.asarray(h, float), self.h.min(), self.h.max())
        o = np.argsort(self.h); f = np.interp(h, self.h[o], np.arange(len(o))); r = np.clip(np.floor(f).astype(int), 0, len(o) - 2); q = f - r; R = self.R[o]
        return (R[r, i] * (1 - k) + R[r, (i + 1) % 72] * k) * (1 - q) + (R[r + 1, i] * (1 - k) + R[r + 1, (i + 1) % 72] * k) * q

    def point(self, a, h, lift=0.0):
        a, h = np.asarray(a, float), np.asarray(h, float); r = self.radius(a, h) + lift
        return self.at + (r * np.cos(a))[..., None] * self.x + (r * np.sin(a))[..., None] * self.y + h[..., None] * self.z


def plates(name, rd, rows, spans, wide, mat, follow="body", lift=.003, tip=.010, bulge=.0035, flare=None, lace=None, point=.72, thick=.004, stagger=True, keep=1.0):
    """Scales in rows. `rows` holds (top, bottom) heights, `spans` angle ranges in degrees. Each scale keeps its shape when the body bends."""
    us, vs = np.array([-.5, -.25, .25, .5]), np.array([0, .07, .5, .88, 1.0]); V, F, G, LV, LF, LG = [], [], [], [], [], []; count = 0
    border = [j for j in range(4)] + [i * 4 + 3 for i in range(1, 5)] + [16 + j for j in (2, 1, 0)] + [i * 4 for i in (3, 2, 1)]
    for r, (top, bot) in enumerate(rows):
        for a0, a1 in spans:
            mid = math.radians((a0 + a1) / 2); R = float(np.mean(rd.radius(np.radians(np.linspace(a0, a1, 9)), np.full(9, (top + bot) / 2)))) + (flare((top + bot) / 2) if flare else 0)
            n = max(1, round(math.radians(a1 - a0) * R / wide)); da = math.radians(a1 - a0) / n
            for j in range(n):
                c = math.radians(a0) + da * (j + .5 + (.5 if stagger and r % 2 and a1 - a0 >= 359 else 0)); u, v = np.meshgrid(us, vs); w = np.where(v > .95, point, np.where(v > .8, .5 + .5 * point, 1.0))
                a = c + u * w * da * .97; h = top + (bot - top) * v; edge = (np.abs(u) > .45) | (v < .01) | (v > .99)
                out = lift + (tip - lift) * v + bulge * (1 - (2 * u) ** 2) * np.sin(np.pi * np.clip(v, .08, .95)) - edge * .0022 + (flare(h) if flare else 0)
                p = rd.point(a.ravel(), h.ravel(), out.ravel()); q = rd.point(a.ravel()[border], h.ravel()[border], out.ravel()[border] - thick); b = len(V) * 34; V.append(np.vstack([p, q]))
                F += [[b + i * 4 + k, b + (i + 1) * 4 + k, b + (i + 1) * 4 + k + 1, b + i * 4 + k + 1] for i in range(4) for k in range(3)]
                F += [[b + border[k], b + border[(k + 1) % 14], b + 20 + (k + 1) % 14, b + 20 + k] for k in range(14)]; G += [count] * 34
                if lace:
                    for s in (-.2, .2):
                        a_ = c + (s + np.array([-.045, .045, .045, -.045])) * da; h_ = top + (bot - top) * np.array([.16, .16, .40, .40]); o_ = lift + (tip - lift) * np.array([.16, .16, .4, .4]) + bulge * .9 + .0016 + (flare(h_) if flare else 0)
                        LF.append([len(LV) * 4 + k for k in (3, 2, 1, 0)]); LV.append(rd.point(a_, h_, o_)); LG += [count] * 4
                count += 1
    V = np.concatenate(V); mid = rd.at + rd.z * np.mean([x for y in rows for x in y]); p = Piece(name, V, F, mat, follow, keep=keep); p.group = np.array(G)
    n = normals(p.v, p.f)[:20]; o = p.v[:20] - mid; o -= np.outer(o @ rd.z, rd.z)
    if np.sum(n * o) < 0:
        p.f = [q[::-1] for q in p.f]
    out = [p]
    if lace:
        l = Piece(name + "lace", np.concatenate(LV), LF, lace, follow); l.group = np.array(LG); n = normals(l.v, l.f)[:4]; o = l.v[:4] - mid; o -= np.outer(o @ rd.z, rd.z)
        if np.sum(n * o) < 0:
            l.f = [q[::-1] for q in l.f]
        out.append(l)
    return out


def surface(pieces):
    v, f, b = [], [], 0
    for p in pieces:
        v += [tuple(x) for x in p.v]; f += [[i + b for i in q] for q in p.f]; b += len(p.v)
    return BVHTree.FromPolygons(v, f)


def lay(name, line, tree, wide, mat, follow="body", thick=.003, lift=.002, ends=1.0, count=None, away=None, curl=0.0, ease=2):
    """A ribbon laid on a surface through rough points: collars, shoulder straps, trim. `away` is a point inside, to tell out from in."""
    line = np.asarray(line, float); d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; n = count or max(4, int(d[-1] / .012)); s = np.linspace(0, d[-1], n)
    p = np.stack([np.interp(s, d, line[:, k]) for k in range(3)], 1)
    for _ in range(ease * 2):
        p[1:-1] = .5 * p[1:-1] + .25 * (p[:-2] + p[2:])
    q, m = [], []
    for x in p:
        hit = tree.find_nearest(Vector(x)); y, z = (np.array(hit[0]), np.array(hit[1])) if hit[0] is not None else (x, np.array([1.0, 0, 0]))
        if away is not None and z @ (y - away) < 0:
            z = -z
        q.append(y); m.append(z)
    q, m = np.array(q), np.array(m)
    for _ in range(ease * 2):
        q[1:-1] = .5 * q[1:-1] + .25 * (q[:-2] + q[2:]); m[1:-1] = .5 * m[1:-1] + .25 * (m[:-2] + m[2:])
    m = norm(m); q = q + m * (lift + thick * .5); w = np.broadcast_to(np.asarray(wide, float) if np.ndim(wide) else wide, n) if np.ndim(wide) == 0 or len(wide) == n else np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(wide)), wide)
    side = norm(np.cross(m, norm(np.gradient(q, axis=0)))); prof = [(-.5, -.5), (-.5, .2), (-.40, .5), (-.12, .5 + curl), (.12, .5 + curl), (.40, .5), (.5, .2), (.5, -.5)]; k = len(prof); v = np.concatenate([[q[i] + side[i] * a * w[i] + m[i] * b * thick for a, b in prof] for i in range(n)])
    f = [[i * k + j, i * k + j + 1, (i + 1) * k + j + 1, (i + 1) * k + j] for i in range(n - 1) for j in range(k - 1)]; f += [[k - 1 - j for j in range(k)], [(n - 1) * k + j for j in range(k)]]; o = Piece(name, v, f, mat, follow)
    t = normals(o.v, o.f)
    if np.sum(t.reshape(n, k, 3)[:, 3] * m) < 0:
        o.f = [q_[::-1] for q_ in o.f]
    return o


def torso_only(t, v):
    """Those points of a garment that lie on the trunk, not on the arms."""
    from scipy.spatial import cKDTree
    _, i = cKDTree(t.v).query(v); return v[np.isin(t.part[i], ["torso", "legL", "legR"])]


def on_arm(t, v, side, start=.40, radius=.078):
    """Which points belong to the arm itself, past `start` along the upper arm, and not to the chest beside it."""
    H = t.h.head; a, b, c = H[f"upperarm01.{side}"], H[f"lowerarm01.{side}"], H[f"wrist.{side}"]; v = np.asarray(v); out = np.zeros(len(v), bool)
    for p, q, lo in ((a, b, start), (b, c, -.05)):
        d = q - p; u = (v - p) @ d / (d @ d); out |= (u > lo) & (u < 1.1) & (np.linalg.norm(v - p - np.outer(u, d), axis=1) < radius)
    return out


def slim(piece, h, k, top, full):
    """Draws leg cloth towards the leg inside it: not at all at height `top`, by `k` from `full` down."""
    for s in "LR":
        line = np.array([h[f"{b}.{s}"] for b in ("upperleg01", "lowerleg01", "foot")]); v = piece.v; on = (v[:, 1] > 0) == (line[1, 1] > 0); z = np.clip(v[:, 2], line[2, 2], line[0, 2])
        c = np.stack([np.interp(z, line[::-1, 2], line[::-1, i]) for i in (0, 1)], 1); w = (k * np.clip((top - v[:, 2]) / max(top - full, 1e-6), 0, 1) * on)[:, None]; piece.v[:, :2] = v[:, :2] * (1 - w) + c * w


def crumbs(piece, least=.08):
    """Forgets the small scraps that are left when most of a layer has been cut away."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    if not piece.f:
        return
    e = np.array([(q[i], q[i - 1]) for q in piece.f for i in range(len(q))]); n = len(piece.v); _, g = connected_components(coo_matrix((np.ones(len(e)), (e[:, 0], e[:, 1])), (n, n)), directed=False)
    own = np.array([g[q[0]] for q in piece.f]); size = np.bincount(own, minlength=g.max() + 1); keep = [i for i, a in enumerate(own) if size[a] >= least * size.max() and size[a] > 24]
    piece.uv = [piece.uv[i] for i in keep] if piece.uv else None; piece.f = [piece.f[i] for i in keep]


def clear_of(piece, others, gap=.014, wide=5.0, tall=.035):
    """Moves hanging cloth outward until it hangs over what is worn beneath it."""
    q = np.concatenate([o.v for o in others]); a, r = np.degrees(np.arctan2(q[:, 1], q[:, 0])), np.hypot(q[:, 0], q[:, 1]); v = piece.v; b, s = np.degrees(np.arctan2(v[:, 1], v[:, 0])), np.hypot(v[:, 0], v[:, 1]); need = np.zeros(len(v))
    for i in range(len(v)):
        m = (np.abs((a - b[i] + 180) % 360 - 180) < wide) & (np.abs(q[:, 2] - v[i, 2]) < tall); need[i] = max(0, r[m].max() + gap - s[i]) if m.any() else 0
    n, m = piece.grid[:2]; g = need.reshape(n, m)
    for i in range(1, n):  # what is pushed out above stays out below
        g[i] = np.maximum(g[i], g[i - 1] * .985)
    from scipy import ndimage
    g = np.maximum(ndimage.gaussian_filter(g, (1.2, 2.0), mode="nearest"), g * .8).reshape(-1); piece.v[:, 0] += np.cos(np.radians(b)) * g; piece.v[:, 1] += np.sin(np.radians(b)) * g


def tuck(inner, outer, reach=.035, edge=.012, only=None):
    """Drops the faces of an inner layer that lie under an outer one, so that nothing pokes through."""
    from scipy.spatial import cKDTree
    tree = surface([outer]); cnt = {}
    for q in outer.f:
        for a, b in zip(q, q[1:] + q[:1]):
            cnt[(min(a, b), max(a, b))] = cnt.get((min(a, b), max(a, b)), 0) + 1
    rim = sorted({i for e, c in cnt.items() if c == 1 for i in e}); rim = cKDTree(outer.v[rim]) if rim else None; hit = np.zeros(len(inner.v), bool)
    for i, p in enumerate(inner.v):
        q = tree.find_nearest(Vector(p), reach)
        hit[i] = q[0] is not None and (rim is None or rim.query(np.array(q[0]))[0] > edge)
    if only is not None:
        hit &= only
    group = getattr(inner, "group", None)
    if group is not None and len(group) == len(hit):  # a scale goes or stays whole
        n = np.bincount(group); hit = (np.bincount(group, hit) / np.maximum(n, 1) > .5)[group]
    keep = [k for k, q in enumerate(inner.f) if not all(hit[i] for i in q)]; used = np.unique([i for k in keep for i in inner.f[k]]).astype(int); back = {int(a): i for i, a in enumerate(used)}
    if group is not None and len(group) == len(hit):
        inner.group = np.unique(group[used], return_inverse=True)[1]
    inner.uv = [inner.uv[k] for k in keep] if inner.uv is not None else None; inner.f = [[back[i] for i in inner.f[k]] for k in keep]; inner.v = inner.v[used]


def under_hem(inner, outer, gap=.011, bloom=.85):
    """Draws trousers in below a tunic's hem and lets them fill out again further down."""
    from scipy.spatial import cKDTree
    o = outer.v; a = np.arctan2(o[:, 1], o[:, 0]); r = np.hypot(o[:, 0], o[:, 1]); k = 48
    b = ((a + math.pi) / (2 * math.pi) * k).astype(int) % k; hem = np.array([o[b == i, 2].min() if (b == i).any() else np.nan for i in range(k)])
    ok = ~np.isnan(hem); hem = np.interp(np.arange(k), np.arange(k)[ok], hem[ok]); hem = (np.roll(hem, 1) + hem * 2 + np.roll(hem, -1)) / 4
    tree = cKDTree(np.column_stack([np.cos(a) * .22, np.sin(a) * .22, o[:, 2]])); p = inner.v; A = np.arctan2(p[:, 1], p[:, 0]); R = np.hypot(p[:, 0], p[:, 1])
    h = np.interp(((A + math.pi) / (2 * math.pi) * k) % k, np.arange(k + 1), np.append(hem, hem[0])); near = p[:, 2] < h + .16
    q = tree.query(np.column_stack([np.cos(A) * .22, np.sin(A) * .22, np.maximum(p[:, 2], h + .004)]), 6)[1]; most = r[q].min(1) - gap + np.maximum(h - p[:, 2], 0) * bloom
    w = .012; soft = most - w * np.log1p(np.exp(np.clip((most - R) / w, -50, 50))) + 0.0; new = np.where(near, np.minimum(R, np.where(R > most - 3 * w, soft, R)), R)
    p[:, :2] *= (new / np.maximum(R, 1e-6))[:, None]


def collar(t, on, mat, low, wide=.045, thick=.005, back=.012, lift=.002, left_over=True, end=.085, deep=.125, name="collar"):
    """The crossed front edges of a robe. The upper one runs from the back of the neck to the waist, the lower one ends under it."""
    H = t.h.head; n = H["neck01"]; tree = surface(on); out = []; mid = np.array([n[0] - .01, 0, n[2] - .12])
    for s in ((-1, 1) if left_over else (1, -1)):
        z = lambda k: n[2] + back + k; line = [[n[0] - .062, 0, z(.012)], [n[0] - .048, s * .040, z(.010)], [n[0] - .012, s * .068, z(.0)], [n[0] + .030, s * .062, z(-.022)], [n[0] + .062, s * .044, z(-.45 * deep)], [n[0] + .085, s * .010, z(-deep)], [n[0] + .10, -s * .022, z(-deep * 1.35)], [n[0] + .10, -s * .050, (z(-deep) + low) / 2], [n[0] + .11, -s * end, low]]
        line = line[:6] if s == (-1 if left_over else 1) else line
        out.append(lay(name, line, tree, wide, mat, thick=thick, lift=lift + (.004 if s == (1 if left_over else -1) else 0), away=mid, curl=.15))
    return out


def sleeve(t, side, mat, start=.16, end=1.92, wide=.11, drop=.16, pad=.017, expand=.03, frames=36, keep=.6, extra=(), name="sleeve"):
    """A wide hanging sleeve as a grid from `start` to `end` along the arm (0 shoulder, 1 elbow, 2 wrist). Returns the piece; its grid is 30 rings of 44."""
    H = t.h.head; P = [H[f"upperarm01.{side}"], H[f"lowerarm01.{side}"], H[f"wrist.{side}"]]; n, m = 30, 44; v = []
    along = lambda u: P[int(min(u, 1.999))] + (P[int(min(u, 1.999)) + 1] - P[int(min(u, 1.999))]) * (u - int(min(u, 1.999)))
    d0, d1 = norm(P[1] - P[0]), norm(P[2] - P[1]); skinv = t.h.v[np.unique([i for q in t.body_f for i in q])]
    for i in range(n):
        u = i / (n - 1); s = start + (end - start) * u; c = along(s); d = norm(d0 * (1 - smooth(s, .85, 1.15)) + d1 * smooth(s, .85, 1.15)); g = norm(np.array([0, 0, -1.0]) - d * -d[2]); x = np.cross(d, g)
        _, R, *_ = t.outline([skinv[np.linalg.norm(skinv - c, axis=1) < .13]], c, d, g, .02, m, pad, .11); k = smooth(u, .30, 1.0)
        for j in range(m):
            a = TAU * j / m; r = R[j] * (1 - k) + wide * .62 * k; v.append(c + g * (math.cos(a) * r + max(0, math.cos(a)) ** .8 * drop * k) + x * math.sin(a) * r * (1 - .25 * k) + d * (.04 * k * max(0, math.cos(a))))
    v = np.array(v); f = [[i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j] for i in range(n - 1) for j in range(m)]
    pin = np.repeat(1 - smooth(np.linspace(0, 1, n), .02, .30), m); out = t.drape(v, f, pin, frames, expand, bend=1.0, extra=extra)
    uv = [[(((x % m) if not (x % m == 0 and max(y % m for y in q) == m - 1) else m) * 2 / m, (x // m) * .055) for x in q] for q in f]
    p = Piece(name + side, out, f, mat, "body", uv, keep); c = along((start + end) / 2)
    if np.sum((p.v - c) * normals(p.v, p.f)) < 0:
        p.f = [q[::-1] for q in p.f]; p.uv = [q[::-1] for q in p.uv]
    p.grid = (n, m, True); return p


def spiral(x, y, r, turns=1.4, start=0.0, hand=1, n=22):
    a = start + hand * np.linspace(0, turns * TAU, n); k = r * (1 - .80 * np.linspace(0, 1, n) ** .8); return np.stack([x + np.cos(a) * k, y + np.sin(a) * k], 1)


def cloud(x, y, s, hand=1):
    """One curling cloud of the hem as a few strokes, in metres on the cloth."""
    out = [spiral(x, y, s * .30, 1.3, math.pi * 1.2, hand)]
    for i, (dx, dy, r) in enumerate(((.34, -.08, .23), (-.36, -.10, .24), (.66, -.22, .16), (-.68, -.24, .17), (.02, .30, .20))):
        out.append(spiral(x + hand * dx * s, y + dy * s, r * s, 1.05, math.pi * (.9 if dx > 0 else .1), hand if dx > 0 else -hand, 16))
    u = np.linspace(-1, 1, 22); out.append(np.stack([x + hand * u * s * .95, y - s * (.36 + .10 * np.cos(u * 3) - .10 * u)], 1)); out.append(np.stack([x + hand * u * s * .70, y - s * (.47 + .06 * np.cos(u * 4))], 1)); return out


def stitch(name, p, strokes, wide, mat, lift=.0022, follow="skirt", both=False):
    """Embroidery: strokes given as (column, row) paths on a draped grid, drawn as thin raised ribbons that share its folds."""
    n, m, closed = p.grid; V = p.v[:n * m].reshape(n, m, 3); N = normals(p.v, p.f)[:n * m].reshape(n, m, 3); v, f = [], []
    def at(A, c, r):
        c = np.mod(c, m) if closed else np.clip(c, 0, m - 1.001); r = np.clip(r, 0, n - 1.001); i, j = np.floor(r).astype(int), np.floor(c).astype(int); a, b = (r - i)[:, None], (c - j)[:, None]; k = (j + 1) % m
        return (A[i, j] * (1 - b) + A[i, k] * b) * (1 - a) + (A[i + 1, j] * (1 - b) + A[i + 1, k] * b) * a
    for s in strokes:
        s = np.asarray(s, float); q, z = at(V, s[:, 0], s[:, 1]), norm(at(N, s[:, 0], s[:, 1])); d = norm(np.gradient(q, axis=0)); x = norm(np.cross(z, d)); L = len(s); w = wide * (.35 + .65 * np.sin(np.linspace(.12, .95, L) * math.pi))[:, None]
        for sg in ((1, -1) if both else (1,)):
            b = len(v); v += list(q + x * w * .5 + z * sg * lift) + list(q - x * w * .5 + z * sg * lift); g = [[b + i, b + i + 1, b + L + i + 1, b + L + i] for i in range(L - 1)]; f += g if sg > 0 else [y[::-1] for y in g]
    o = Piece(name, np.array(v), f, mat, follow); c = normals(o.v, o.f); d, i = __import__("scipy.spatial", fromlist=["cKDTree"]).cKDTree(p.v).query(o.v[:40])
    if not both and np.sum(c[:40] * normals(p.v, p.f)[i]) < 0:
        o.f = [y[::-1] for y in o.f]
    return o


# ---- head ----

def skull(t, pad=0.0, low=-.02, high=.10):
    """Outline of the head, with height measured from the eyes."""
    h = t.h; e = .5 * (h.head["eye.L"] + h.head["eye.R"]); body = h.v[np.unique([i for q in t.body_f for i in q])]; top = body[:, 2].max() - e[2]
    near = body[(body[:, 2] > e[2] - .16) & (np.abs(body[:, 1]) < .13)]; c = np.array([h.head["head"][0] + .010, 0, e[2]])
    return Round(t, [near], c, (0, 0, 1), np.linspace(low, min(high, top - .022), 12), pad=pad, near=.012), c, top


def dome(name, rd, rim, top, mat, pad=.012, power=2.2, rows=12, cols=48, follow="Head", peak=0.0, brim=None):
    """A bowl over the skull from height `rim` to `top`. `brim` is a list of (out, down) steps that carry its edge outward."""
    a = np.linspace(0, TAU, cols, endpoint=False); R = rd.radius(a, np.full(cols, rim)) + pad; v = []
    for o, d in (brim or [])[::-1]:
        v.append(rd.at + ((R + o) * np.cos(a))[:, None] * rd.x + ((R + o) * np.sin(a))[:, None] * rd.y + (rim - d) * rd.z)
    for i in range(rows):
        u = i / rows; k = (1 - u ** power) ** (1 / power); v.append(rd.at + (R * k * np.cos(a))[:, None] * rd.x + (R * k * np.sin(a))[:, None] * rd.y + (rim + (top - rim) * u + peak * u ** 6) * rd.z)
    n = len(v); v = np.concatenate(v + [(rd.at + (top + peak) * rd.z)[None]]); f = [[i * cols + j, i * cols + (j + 1) % cols, (i + 1) * cols + (j + 1) % cols, (i + 1) * cols + j] for i in range(n - 1) for j in range(cols)] + [[(n - 1) * cols + j, (n - 1) * cols + (j + 1) % cols, len(v) - 1] for j in range(cols)]
    return outward(Piece(name, v, f, mat, follow))


def helmet(t, metal, trim, plume=None, neck=None, lace=None, cheeks=True, crest=None):
    """A riveted bowl with ribs, a brow band, and hanging scales round the neck."""
    rd, c, top = skull(t); rim, high = .046, top + .034; out = [dome("bowl", rd, rim, high, metal, .014, 2.3, 10, 48)]
    for i in range(8):
        a = TAU * (i + .5) / 8; line = []
        for u in np.linspace(0, .97, 9):
            k = (1 - u ** 2.3) ** (1 / 2.3); r = (float(rd.radius(a, rim)) + .014) * k + .001; line.append(rd.at + rd.x * r * math.cos(a) + rd.y * r * math.sin(a) + rd.z * (rim + (high - rim) * u))
        out.append(outward(Piece("rib", *t.tube(line, .0032, 5), trim, "Head")))
    b = np.linspace(0, TAU, 49)[:-1]; R = rd.radius(b, np.full(48, rim)); v = []
    for o, z in ((.012, -.014), (.019, -.012), (.021, .0), (.019, .012), (.012, .014)):
        v.append(rd.at + ((R + o) * np.cos(b))[:, None] * rd.x + ((R + o) * np.sin(b))[:, None] * rd.y + (rim + z) * rd.z)
    out.append(outward(Piece("brow", np.concatenate(v), [[i * 48 + j, i * 48 + (j + 1) % 48, (i + 1) * 48 + (j + 1) % 48, (i + 1) * 48 + j] for i in range(4) for j in range(48)], trim, "Head")))
    peak = rd.at + rd.z * high; v, f = t.ball(peak + [0, 0, .004], (.014, .014, .010), 12, 8); out.append(Piece("knob", v, f, trim, "Head"))
    v, f = t.tube([peak, peak + [0, 0, .03], peak + [0, 0, .05]], np.array([.006, .005, .002]), 8); out.append(outward(Piece("spike", v, f, trim, "Head")))
    if plume:
        rng = np.random.default_rng(3); parts = []
        for i in range(46):
            a = rng.uniform(0, TAU); d = np.array([math.cos(a) * .6 - .25, math.sin(a) * .6, 0]); q = peak + [0, 0, .045]; L = rng.uniform(.10, .15); line = [q + d * .008]
            for u in np.linspace(.2, 1, 6):
                line.append(q + d * (.012 + .075 * u ** .8 * L / .13) + [0, 0, .018 * math.sin(u * 2.2) - .105 * u ** 2 * L / .13])
            parts.append(t.tube(line, np.array([.004, .006, .0062, .006, .0055, .005, .002]), 4))
        out.append(join("plume", parts, plume, "Head"))
    if crest:
        for s in (1, -1):
            line = [rd.at + rd.x * (float(rd.radius(0, rim)) + .022) + [0, s * .006, rim + .006]] + [rd.at + rd.x * (float(rd.radius(0, rim)) + .020 - .018 * u) + [0, s * (.010 + .085 * math.sin(u * 1.5)), rim + .006 + .125 * u ** 1.3] for u in np.linspace(.15, 1, 7)]
            out.append(outward(Piece("crest", *t.tube(line, np.array([.007, .0085, .0085, .008, .007, .006, .004, .0015]), 6), crest, "Head")))
    if neck:
        grow = lambda h: .016 + np.clip(rim - np.asarray(h), 0, .2) * .42
        out += plates("nape", rd, [(rim + .002, rim - .042), (rim - .034, rim - .078), (rim - .070, rim - .114)], [(82, 278)], .030, neck, "Head", .002, .007, .002, grow, lace, 1.0)
        if cheeks:
            out += plates("cheek", rd, [(rim - .004, rim - .050), (rim - .040, rim - .088)], [(52, 80), (280, 308)], .034, neck, "Head", .004, .006, .002, lambda h: .012 + np.clip(rim - np.asarray(h), 0, .2) * .10, lace, .8)
    return out


def straw(t, mat, radius=.27, height=.125, rim=.052, cord=None, sag=.012, tilt=0.0):
    """A wide pointed hat of woven straw, ridged in rings, with a chin cord."""
    rd, c, top = skull(t); a = np.linspace(0, TAU, 60, endpoint=False); rng = np.random.default_rng(2); w = .004 * np.sin(a * 5 + 1) + .003 * np.sin(a * 11); v = []; at = c + [0, 0, 0]; rows = np.r_[np.linspace(.02, 1, 34)]; peak = top + .030
    base = rim + .012; h = lambda k: peak - (peak - base) * k ** .92 - sag * k ** 6
    for k in rows:
        v.append(np.stack([at[0] + k * radius * np.cos(a), at[1] + k * radius * np.sin(a), at[2] + h(k) + w * k + .0014 * np.sin(k * 190) + .0008 * np.sin(a * 60) * (k > .1)], 1))
    v.append(v[-1] * 1.0 - [0, 0, .007]); inner = []
    for k in rows[::-3]:
        inner.append(np.stack([at[0] + k * radius * np.cos(a) * .985, at[1] + k * radius * np.sin(a) * .985, at[2] + h(k) + w * k - .008], 1))
    v += inner; n = len(v); tilt = math.radians(tilt); V = np.concatenate(v); q = V - at; V = at + np.stack([q[:, 0] * math.cos(tilt) + (q[:, 2] - .05) * math.sin(tilt), q[:, 1], (q[:, 2] - .05) * math.cos(tilt) - q[:, 0] * math.sin(tilt) + .05], 1)
    f = [[i * 60 + j, i * 60 + (j + 1) % 60, (i + 1) * 60 + (j + 1) % 60, (i + 1) * 60 + j] for i in range(n - 1) for j in range(60)]; f.append(list(range(60))[::-1]); m = normals(V, f)
    if m[60 * 10:60 * 20, 2].mean() < 0:
        f = [x[::-1] for x in f]
    out = [Piece("straw", V, f, mat, "Head", keep=.8)]
    if cord:
        body = surface([Piece("b", t.h.v, t.body_f, "x")]); chin = np.array([c[0] + .052, 0, c[2] - .118])
        for s in (1, -1):
            out.append(lay("cord", [[c[0] + .010, s * .092, c[2] + .050], [c[0] + .012, s * .084, c[2] - .01], [c[0] + .030, s * .066, c[2] - .075], [c[0] + .045, s * .030, c[2] - .112], chin], body, .007, cord, "Head", .004, .001, away=c - [0, 0, .03]))
    return out


def facecloth(t, mat, low=-.115, high=-.016, pad=.006, name="mask", folds=.0022):
    """Cloth tied over nose and mouth."""
    rd, c, top = skull(t, 0, -.125, .05); n, m = 14, 44; a = np.radians(np.linspace(-128, 128, m)); v = []
    for i in range(n):
        u = i / (n - 1); h = low + (high - low) * u + .012 * (1 - np.cos(a)) * (1 - u); r = rd.radius(a, h); v.append(r)
    R = np.array(v); nose = R.max(0)
    for i in range(n - 2, -1, -1):
        R[i] = np.maximum(R[i], R[i + 1] - .0065)
    for _ in range(3):
        R[:, 1:-1] = .5 * R[:, 1:-1] + .25 * (R[:, :-2] + R[:, 2:])
    v = []
    for i in range(n):
        u = i / (n - 1); h = low + (high - low) * u + .012 * (1 - np.cos(a)) * (1 - u); r = R[i] + pad + folds * np.sin(u * 17 + np.abs(a) * 3.5) * np.minimum(1, np.abs(a) + .2); v.append(rd.at + (r * np.cos(a))[:, None] * rd.x + (r * np.sin(a))[:, None] * rd.y + h[:, None] * rd.z)
    return outward(Piece(name, np.concatenate(v), grid(None, None, n, m), mat, "Head"), c - [.03, 0, .03])


def hood(t, mat, open_=62, deep=.022, down=.20, pad=.022, name="hood", frames=18, trim=None, peak=.02):
    """A hood that comes down over the shoulders, open in front."""
    rd, c, top = skull(t, 0, -.125, .10); H = t.h.head; n, m = 34, 56; v = []; body = t.h.v[np.unique([i for q in t.body_f for i in q])]
    sh = Round(t, [torso_only(t, t.v)], np.array([H["neck01"][0] - .005, 0, H["neck01"][2]]), (0, 0, 1), np.linspace(-.14, .02, 8), near=.025, ease=3)
    for i in range(n):
        u = i / (n - 1); a_ = math.radians(open_) * (1 - smooth(u, .02, .30) * .22) * (1 - .45 * smooth(u, .70, 1.0)); a = np.linspace(a_, TAU - a_, m); z = -.125 - down + (top + peak + .125 + down) * u; k = smooth(z, -.16, -.07)
        rs = np.where(z < -.07, 1, 0); r0 = rd.radius(a, np.full(m, np.clip(z, -.10, .09))) + pad; dz = c[2] + z - H["neck01"][2]; r1 = sh.radius(a, np.full(m, np.clip(dz, -.14, .02))) + .016; r = r0 * k + np.maximum(r1, r0 * .98) * (1 - k)
        cap = np.clip((z - .055) / (top + peak - .055), 0, 1); r = r * (1 - cap ** 2.4) ** .5; r += deep * np.clip(np.cos(a) - .1, 0, 1) * smooth(u, .3, .6)
        v.append(np.stack([c[0] + r * np.cos(a), r * np.sin(a), np.full(m, c[2] + z) + .010 * np.cos(a) * smooth(u, .5, .8)], 1))
    V = np.concatenate(v); f = grid(None, None, n, m); u = np.repeat(np.linspace(0, 1, n), m); e = np.tile(np.minimum(np.arange(m), m - 1 - np.arange(m)), n); pin = np.maximum(1 - smooth(e, 0, 3), smooth(u, .45, .66))  # rows crowd together at the crown, so nothing moves there
    out = t.drape(V, f, pin, frames, .02, bend=1.0, thick=.006, own=False); W = Piece(name, out, f, mat, "body", None, .8); W = outward(W, c - [0, 0, .04]); W.grid = (n, m, False); res = [W]
    # The two sides meet over the crown.
    r = out.reshape(n, m, 3)[-1]; res.append(outward(Piece(name + "top", np.vstack([r, r.mean(0) + [0, 0, .003]]), [[j, j + 1, m] for j in range(m - 1)] + [[m - 1, 0, m]], mat, "body"), c))
    if trim:
        for j in (0, m - 1):
            res.append(outward(Piece("hem", *t.tube(out.reshape(n, m, 3)[:, j], .0055, 6), trim, "body")))
    return res


def tear(p, amount, low, high, seed=2, across=34.0, along=5.0):
    """Rips a hem: long slits that follow the weave, wider towards the bottom. `amount` of the lowest edge is gone."""
    rng = np.random.default_rng(seed); c = np.array([p.v[q].mean(0) for q in p.f]); a = np.arctan2(c[:, 1] - np.where(np.abs(c[:, 1]) > .04, np.sign(c[:, 1]) * .09, 0), c[:, 0]); z = np.clip((c[:, 2] - low) / max(high - low, 1e-3), 0, 1)
    def noise(x, y, k):
        g = np.random.default_rng(seed + k).random((97, 53)); i, j = np.floor(x).astype(int), np.floor(y).astype(int); u, w = smooth(x - i, 0, 1), smooth(y - j, 0, 1); G = lambda i, j: g[i % 97, j % 53]
        return (G(i, j) * (1 - u) + G(i + 1, j) * u) * (1 - w) + (G(i, j + 1) * (1 - u) + G(i + 1, j + 1) * u) * w
    n = .62 * noise(a / TAU * across + 40, c[:, 2] * along * 1.3 + 9, 0) + .38 * noise(a / TAU * across * 2.7 + 80, c[:, 2] * along * 3 + 5, 1); keep = n > amount * (1 - z) ** 1.3; old = _edge(p.f); f = [q for q, k in zip(p.f, keep) if k]; uv = [q for q, k in zip(p.uv, keep) if k] if p.uv is not None else None
    new = _edge(f); touched = {i for e in new - old for i in e}; near = {}
    for x, y in new:
        near.setdefault(x, []).append(y); near.setdefault(y, []).append(x)
    v = p.v.copy()
    for _ in range(4):  # the cut follows the threads instead of the grid
        w = v.copy()
        for i in touched:
            if len(near[i]) == 2:
                w[i] = .4 * v[i] + .3 * v[near[i][0]] + .3 * v[near[i][1]]
        v = w
    q = Piece(p.name, v, f, p.mat, p.follow, uv, p.keep); q.__dict__.update({k: x for k, x in p.__dict__.items() if k not in q.__dict__}); return q


def _edge(f):
    seen = {}
    for q in f:
        for a, b in zip(q, list(q[1:]) + [q[0]]):
            k = (min(a, b), max(a, b)); seen[k] = seen.get(k, 0) + 1
    return {k for k, n in seen.items() if n == 1}


def egg(t, mat, radii=(.108, .086, .142), shift=(.016, 0, -.012), taper=.14, name="egg"):
    """A smooth full mask over the face."""
    rd, c, top = skull(t); o = c + np.asarray(shift); v, f = t.ball(o, (1, 1, 1), 40, 28); q = v - o; k = 1 - taper * np.clip(-q[:, 2], 0, 1) ** 1.6; q = q * radii; q[:, 0] *= np.where(q[:, 0] < 0, .9, 1); q[:, :2] *= k[:, None]
    p = Piece(name, o + q, f, mat, "Head"); p.o, p.r = o, radii; return p


def mark(t, on, line, wide, mat, thick=.0025, lift=.0006, follow="Head"):
    """A painted or inlaid line on a mask, through (left, up) points seen from the front."""
    o = on.o; pts = dress.project([[0, o[1] + y, o[2] + z] for y, z in line], (-1, 0, 0), [on], 0.0); return lay("mark", pts, surface([on]), wide, mat, follow, thick, lift, away=o, ease=1)


def combed(t, mat, to, count=170, radius=.0058, lift=.005, hairline=0.0, sides=5, wander=.10, seed=4):
    """Hair drawn over the skull to one point: a topknot, bun or tail."""
    P, N, c = t.roots(count, hairline); to = np.asarray(to, float); body = surface([Piece("b", t.h.v, t.body_f, "x")]); rng = np.random.default_rng(seed); parts = []
    for p in P:
        d0, d1 = p - c, to - c; r0, r1 = np.linalg.norm(d0), np.linalg.norm(d1); d0, d1 = d0 / r0, d1 / r1; w = math.acos(np.clip(d0 @ d1, -1, 1)); n = max(4, int(4 + w * 3.2)); side = norm(np.cross(d0, d1)) * rng.normal(0, wander); line = []
        for i in range(n):
            u = i / (n - 1); d = (math.sin((1 - u) * w) * d0 + math.sin(u * w) * d1) / max(math.sin(w), 1e-3) if w > .05 else d0 * (1 - u) + d1 * u; d = norm(d + side * math.sin(u * math.pi) * .6); x = c + d * .1; h = body.find_nearest(Vector(x)); x = np.array(h[0]); x = x + norm(x - c) * (lift * (.2 + .8 * math.sin(min(1, u * 2.4 + .12) * 1.57)) + rng.uniform(0, .003)); line.append(x * (1 - smooth(u, .85, 1)) + to * smooth(u, .85, 1))
        parts.append(t.tube(line, radius * rng.uniform(.8, 1.2) * np.interp(np.linspace(0, 1, n), [0, .15, .8, 1], [.5, 1, 1, .7]), sides))
    return join("hair", parts, mat, "Head", 1.0)


def bun(t, mat, at, size=.030, axis=(0, 0, 1), pin=None):
    at = np.asarray(at, float); z = norm(np.asarray(axis, float)); x = norm(np.cross(z, [.3, 1, .2])); y = np.cross(z, x); rng = np.random.default_rng(1); parts = [t.ball(at + z * size * .5, (size * .8, size * .8, size * .75), 14, 9)]
    for k in range(7):
        line = [at + (x * math.cos(a + k) + y * math.sin(a + k)) * size * (.78 + .10 * math.sin(k * 3 + a)) * (1 - .35 * (k / 6)) + z * size * (.05 + .20 * k + .10 * math.sin(a * 2 + k)) for a in np.linspace(0, TAU * 1.02, 16)]; parts.append(t.tube(line, size * .24 * rng.uniform(.8, 1.1), 6))
    out = [join("bun", parts, mat, "Head")]
    if pin:
        out.append(outward(Piece("pin", *t.tube([at + z * size * .5 - y * size * 2.1, at + z * size * .5 + y * size * 2.1], .0028, 6), pin, "Head")))
    return out


def cropped(t, mat, count=300, length=(.018, .034), radius=.0046, way=(-.5, 0, -.7), hairline=0.0, seed=6, lie=1.0, sides=4):
    """Short hair that lies along the skull."""
    P, N, c = t.roots(count, hairline); rng = np.random.default_rng(seed); parts = []; way = np.asarray(way, float)
    for p, n in zip(P, N):
        w = way * [1, 1, 1] + [0, np.sign(p[1] - c[1]) * .25, 0]; d = norm(w - n * (w @ n) + rng.normal(0, .22, 3)); L = rng.uniform(*length); line = [p - n * .002]
        for i in range(4):
            q = line[-1] + (d + n * (.42 - .22 * i) * (2 - lie)) * L / 4; m = norm(q - c); line.append(q); d = norm(d - m * (d @ m) * .7 + rng.normal(0, .10, 3))
        parts.append(t.tube(line, radius * rng.uniform(.8, 1.2) * np.array([.9, 1.1, 1.0, .8, .3]), sides))
    return join("hair", parts, mat, "Head", 1.0)


def loose(t, mat, count=230, length=(.26, .40), radius=.0055, hairline=0.0, seed=8, part=0.0, spread=1.0, front=.5, follow="Head"):
    """Long hair falling from a parting, down past the shoulders."""
    P, N, c = t.roots(count, hairline); rng = np.random.default_rng(seed); parts = []; body = surface([Piece("b", t.h.v, t.body_f, "x")]); neck = t.h.head["neck01"][2]
    for p, n in zip(P, N):
        s = np.sign(p[1] - part) or 1; L = rng.uniform(*length); q = p + n * .003; line = [q]; d = norm(np.array([-.35 - .25 * (p[0] < c[0]), s * .75, .05])); face = p[0] - c[0] > .035
        for i in range(12):
            g = np.array([0, 0, -1.0]); k = min(1, i / 5); d = norm(d * (1 - .38) + g * (.30 + .5 * k) + rng.normal(0, .05, 3) + (np.array([-.10, s * .06, 0]) if face and q[2] > neck else np.zeros(3))); q = q + d * L / 12 * (1.35 if i < 5 else .85)
            hit = body.find_nearest(Vector(q)); y, m = np.array(hit[0]), np.array(hit[1]); gap = (q - y) @ m; need = .006 + .006 * rng.random() + .012 * spread * k
            if gap < need:
                q = q + m * (need - gap)
            line.append(q)
        parts.append(t.tube(line, radius * rng.uniform(.75, 1.25) * np.interp(np.linspace(0, 1, 13), [0, .1, .7, 1], [.6, 1, .95, .25]), 4))
    return join("hair", parts, mat, follow, 1.0)


def beard(t, mat, length=.05, count=90, more=2, seed=5, width=1.0):
    """A chin beard and moustache of thin strands."""
    e = .5 * (t.h.head["eye.L"] + t.h.head["eye.R"]); body = surface([Piece("b", t.h.v, t.body_f, "x")]); rng = np.random.default_rng(seed); parts = []; m = t.h.tail["oris01"] * .8 + t.h.tail["oris05"] * .2
    for i in range(count * more):
        if i % 3 == 0:
            s = 1 if i % 2 else -1; a = np.array([m[0] + .03, s * rng.uniform(.004, .026), m[2] + .012 - .3 * 0]); d = np.array([.15, s * .8, -.75]); L = .5 * length + .018
        else:
            y = rng.normal(0, .017 * width); a = np.array([m[0] + .03 - abs(y) * .5, y, m[2] - .024 - rng.uniform(0, .022)]); d = np.array([.35, y * 6, -.9]); L = length * rng.uniform(.6, 1.1) * (1 - min(.7, abs(y) * 16))
        h = body.find_nearest(Vector(a)); p, n = np.array(h[0]), np.array(h[1]); q = p - n * .001; line = [q]; d = norm(d)
        for k in range(5):
            d = norm(d + n * .02 + rng.normal(0, .05, 3) + [0, 0, -.16]); q = q + d * L / 5; line.append(q)
        parts.append(t.tube(line, .0019 * np.array([.8, 1.1, 1, .9, .7, .2]), 4))
    return join("beard", parts, mat, "Head", 1.0)
