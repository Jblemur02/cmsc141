"""Bodies grown in clay from the human one, and what grows on them: fur, leaves, moss, teeth. Clay is in centimetres, finished pieces in metres."""
import math
import numpy as np
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree
import dress, person, sculpt
from colossus import Bar, Block, Flesh, Ring, UP, cells, cut_under, lathe, noise, outside, pinned, rod, thin, tidy
from dress import Piece, join, norm, normals, smooth
from fittings import TAU
from sculpt import Ball, Line, Loft


def grown(o, step, low, high, wide=100, grow=0.0, deep=(-46, 46), k=0.0):
    """A block of clay already filled with the body between two heights."""
    return Block((deep[0], -wide, low), (deep[1], wide, high), step).body(Flesh(o.h.v, o.t.body_f), grow, k=k)


def limbless(p, o, arm=1.93, leg=1.88):
    """Takes hands and feet off a grown body, because fingers need finer work than clay gives."""
    tree = cKDTree(o.h.v); c = np.array([p.v[q].mean(0) for q in p.f]); i = tree.query(c)[1]; keep = (o.arm[i] < arm) & (o.leg[i] < leg); p.f = [q for q, k in zip(p.f, keep) if k]; p.span = .042; return p


def hands(o, mat, off=.004, start=1.88, keep=.5, claws=None, claw=.030):
    """Both hands with every finger, a little swollen, and claws on them."""
    out = []; n = normals(o.h.v, o.t.body_f)
    for s, sg in (("L", 1), ("R", -1)):
        m = (o.arm > start) & (o.h.v[:, 1] * sg > 0); f = [q for q in o.t.body_f if all(m[i] for i in q)]; used = np.unique([i for q in f for i in q]); back = {int(i): k for k, i in enumerate(used)}; out.append(Piece("hand", o.h.v[used] + n[used] * off, [[back[i] for i in q] for q in f], mat, "Hand" + s, None, keep))
        if claws:
            palm = o.h.head[f"wrist.{s}"]
            for i in range(1, 6):
                a, b = o.h.head[f"finger{i}-3.{s}"], o.h.tail[f"finger{i}-3.{s}"]; d = norm(b - a); r = .0072 if i > 1 else .0085; c = norm(np.cross(d, np.cross(palm - b, d))); out.append(rod("claw", [b - d * .010 - c * .003, b + d * claw * .35 - c * .003, b + d * claw * .75, b + d * claw + c * .006], [r, r * .9, r * .5, .0008], 7, claws, "Hand" + s, True, .8))
    return out


def set_down(p, at, R=None):
    """Carries a piece modelled round its own origin to `at`. `R` holds its axes as rows."""
    p.v = np.asarray(at, float) + (p.v if R is None else p.v @ np.asarray(R, float)); return p


def pitched(deg, yaw=0.0):
    """Axes (as rows) of something that looks forward and down by `deg`, turned to the left by `yaw`."""
    a, b = math.radians(deg), math.radians(yaw); x = np.array([math.cos(a) * math.cos(b), math.cos(a) * math.sin(b), -math.sin(a)]); y = np.array([-math.sin(b), math.cos(b), 0]); return np.stack([x, y, np.cross(x, y)])


def shade(p, fn):
    p.tone = np.clip(fn(p.v) * getattr(p, "tone", 1.0), 0, 1); return p


def worn(p, size=.012, dark=.45, gain=1.0):
    """Darkens hollows and brightens edges, from how the surface bends over about `size` metres."""
    n = normals(p.v, p.f); t = cKDTree(p.v); d, i = t.query(p.v, k=10); e = p.v[i[:, 1:]] - p.v[:, None]; bend = (e * n[:, None]).sum(2).mean(1) / np.maximum(d[:, 1:].mean(1), 1e-6); bend = bend[i].mean(1); p.tone = np.clip(getattr(p, "tone", 1.0) * np.clip(.86 - bend * 2.2 * gain, dark, 1.0), 0, 1); return p


def grown_over(p, where, mat, lift=.0022, name="moss", light=.2):
    """A thin skin of something else on the faces for which `where(centres, normals)` holds, thinning out to its edge."""
    c = np.array([p.v[q].mean(0) for q in p.f]); n = normals(p.v, p.f); fn = norm(np.array([n[q].sum(0) for q in p.f])); m = where(c, fn); f = [q for q, k in zip(p.f, m) if k]; u = np.unique([i for q in f for i in q]); back = np.zeros(len(p.v), int); back[u] = np.arange(len(u)); edge = np.zeros(len(p.v), bool); edge[np.unique([i for q, k in zip(p.f, m) if not k for i in q])] = True
    q = Piece(name, p.v[u] + n[u] * np.where(edge[u], -.0012, lift)[:, None], [back[y].tolist() for y in f], mat, p.follow, None, p.keep); q.light = light
    if hasattr(p, "tone"):
        q.tone = np.clip(p.tone[u] * 1.15 + .1, 0, 1)
    for k in ("bones", "part"):
        if hasattr(p, k):
            setattr(q, k, getattr(p, k)[u])
    for k in ("grain", "span"):
        if hasattr(p, k):
            setattr(q, k, getattr(p, k))
    return q


def split(p, where, mat, name):
    """Cuts a piece in two along a line: the faces for which `where(centres, normals)` holds get another surface. The edge opens a little when simplified, so something should lie behind it."""
    c = np.array([p.v[q].mean(0) for q in p.f]); fn = norm(np.array([np.cross(p.v[q[1]] - p.v[q[0]], p.v[q[2]] - p.v[q[0]]) for q in p.f])); m = where(c, fn); out = []
    for k, (mt, nm) in ((True, (mat, name)), (False, (p.mat, p.name))):
        f = [q for q, z in zip(p.f, m) if bool(z) == k]
        if not f:
            continue
        u = np.unique([i for q in f for i in q]); back = np.zeros(len(p.v), int); back[u] = np.arange(len(u)); q = Piece(nm, p.v[u], [back[y].tolist() for y in f], mt, p.follow, None, p.keep)
        for a in ("tone", "bones", "part"):
            if hasattr(p, a):
                setattr(q, a, getattr(p, a)[u])
        for a in ("grain", "light", "span"):
            if hasattr(p, a):
                setattr(q, a, getattr(p, a))
        out.append(q)
    return out


def limbs_of(p, o, seed=0):
    """For every point of a crust the bone it hangs from. Borders wander a little, the way stone breaks, and no part is a crumb."""
    W = person.body_weights(o.t, o.h.frames()); ids = np.unique([i for q in o.t.body_f for i in q]); d, i = cKDTree(o.h.v[ids]).query(p.v, k=10); k = 1 / (d + .004) ** 2; w = np.einsum("ij,ijk->ik", k / k.sum(1, keepdims=True), W[ids[i]]); one = np.ones(len(p.v))
    w = dress.iron(w, p.f, one, 6); used = np.flatnonzero(w.max(0) > .3); w = w[:, used]; w = w + .14 * np.stack([noise(p.v * 100, 8, 60 + seed + j) for j in range(w.shape[1])], 1) * (w > .08)
    for _ in range(3):
        w = dress.iron(np.eye(w.shape[1])[np.argmax(w, 1)], p.f, one, 6)
    at = np.argmax(w, 1); a = np.array([(q[k], q[(k + 1) % len(q)]) for q in p.f for k in range(len(q))])
    for _ in range(3):
        same = a[at[a[:, 0]] == at[a[:, 1]]]; n, part = connected_components(coo_matrix((np.ones(len(same)), (same[:, 0], same[:, 1])), (len(at),) * 2), False); size = np.bincount(part); e = a[(part[a[:, 0]] != part[a[:, 1]])]; e = np.concatenate([e, e[:, ::-1]])
        for c in np.flatnonzero(size < 160):
            m = at[e[part[e[:, 0]] == c, 1]]
            if len(m):
                at[part == c] = np.bincount(m).argmax()
    return np.array(person.ALL)[used][at]


def shells(p, bone, thick=.022):
    """Stone does not bend. Every part of a crust that hangs from one bone becomes a stiff shell with a rim that goes inward, so that joints open into cracks instead of stretching. `bone` names one for every point."""
    names, at = np.unique(bone, return_inverse=True); lab = np.array([np.bincount(at[q]).argmax() for q in p.f]); v = p.v.copy(); n = normals(v, p.f); out = []; owner = {}
    for q, b in zip(p.f, lab):
        for k in range(len(q)):
            owner.setdefault((min(q[k], q[(k + 1) % len(q)]), max(q[k], q[(k + 1) % len(q)])), []).append(b)
    # The border runs in a zigzag from face to face. Pull it straight.
    e = np.array([k for k, b in owner.items() if len(set(b)) > 1])
    if len(e):
        m = coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (len(v),) * 2).tocsr(); deg = np.asarray(m.sum(1)).ravel(); on = deg > 0
        for _ in range(7):
            v[on] = .5 * v[on] + .5 * (m @ v)[on] / deg[on, None]
    for k_, name in enumerate(names):
        f = [q for q, b in zip(p.f, lab) if b == k_]
        if not f:
            continue
        u = np.unique([i for q in f for i in q]); back = np.zeros(len(v), int); back[u] = np.arange(len(u)); f = [back[q].tolist() for q in f]; w, tone = v[u], p.tone[u] if hasattr(p, "tone") else np.ones(len(u))
        e = {(q[k], q[(k + 1) % len(q)]) for q in f for k in range(len(q))}; e = [x for x in e if (x[1], x[0]) not in e]
        if thick and e:
            r = np.unique(e); to = {int(i): len(w) + k for k, i in enumerate(r)}; m = len(r)
            f += [[to[b], to[a], to[a] + m, to[b] + m] for a, b in e]; w = np.concatenate([w, w[r], w[r] - n[u[r]] * thick]); tone = np.concatenate([tone, tone[r] * .85, tone[r] * .5])
        q = Piece(p.name, w, f, p.mat, str(name), None, p.keep); q.tone = tone
        for a in ("grain", "light"):
            if hasattr(p, a):
                setattr(q, a, getattr(p, a))
        if name in person.HALF or name.startswith("Leg"):  # joints and thighs lie hidden at rest and come into the light when he moves
            q.light = max(getattr(q, "light", 0), .7)
        out.append(q)
    return out


def scatter(p, count, rng, where=None):
    """Random points on a piece with their normals."""
    t = np.array([q[:3] for q in p.f] + [[q[0], q[2], q[3]] for q in p.f if len(q) == 4]); a, b, c = (p.v[t[:, i]] for i in range(3)); n = np.cross(b - a, c - a); area = np.linalg.norm(n, axis=1); m = (a + b + c) / 3; w = area * (1.0 if where is None else where(m, norm(n)).astype(float)); i = rng.choice(len(t), count, p=w / w.sum()); r = np.sort(rng.random((count, 2)), axis=1); return a[i] * r[:, :1] + b[i] * (r[:, 1:] - r[:, :1]) + c[i] * (1 - r[:, 1:]), norm(n[i])


def pelt(name, mat, points, out, way, length, wide=.022, thick=.006, seed=0, follow="body", rise=.35, drop=.6, n=4, wild=.25, keep=1.0, tone=(.50, 1.0)):
    """Fur in locks with three edges and a sharp tip. Each leaves the skin along `way` (a vector or a function of points and normals) and then hangs. Darker at the root."""
    rng = np.random.default_rng(seed); m = len(points); W = way(points, out) if callable(way) else np.tile(np.asarray(way, float), (m, 1)); row = lambda a: np.linalg.norm(a, axis=1, keepdims=True); unit = lambda a: a / np.maximum(row(a), 1e-9); down = np.array([0, 0, -1.0])
    L = rng.uniform(*length, (m, 1)); d = unit(unit(W - out * (W * out).sum(1, keepdims=True)) + out * rise + rng.normal(0, wild, (m, 3))); line = [points - out * .006]; ways = [d]
    for i in range(1, n):
        line.append(line[-1] + d * L / (n - 1)); d = unit(d + down * drop * .5 + rng.normal(0, wild * .35, (m, 3))); ways.append(d)
    w = np.interp(np.linspace(0, 1, n), [0, .35, .7, 1], [.70, 1.0, .74, 0]); size = wide * .5 * rng.uniform(.7, 1.35, (m, 1)); V, T, U = [], [], []; k = 3 * (n - 1) + 1; dark = rng.uniform(.70, 1.0, (m, 1)); shift = rng.random((m, 1))
    for i in range(n - 1):
        o = unit(out - ways[i] * (out * ways[i]).sum(1, keepdims=True)); s = np.cross(ways[i], o); h = o * thick * (.4 + .6 * w[i]); V += [line[i] - s * size * w[i], line[i] + h, line[i] + s * size * w[i]]; g = np.interp(i / (n - 1), [0, .5, 1], [tone[0], .5 * (tone[0] + tone[1]), tone[1]]); T += [dark * g] * 3; U += [np.hstack([shift + e * .06, L * i / (n - 1)]) for e in (0, 1, 2)]
    V.append(line[-1]); T.append(dark * tone[1]); U.append(np.hstack([shift + .06, L])); v = np.stack(V, 1).reshape(-1, 3); f = []
    for i in range(n - 2):
        f += [[3 * i + e, 3 * i + (e + 1) % 3, 3 * i + 3 + (e + 1) % 3, 3 * i + 3 + e] for e in range(3)]
    e = 3 * (n - 2); f += [[e, e + 1, k - 1], [e + 1, e + 2, k - 1], [e + 2, e, k - 1]]; q = pinned(Piece(name, v, [[i + b for i in x] for b in range(0, k * m, k) for x in f], mat, follow, None, keep), np.stack(U, 1).reshape(-1, 2), 4.0); q.tone = np.stack(T, 1).ravel(); q.light = .40; c = v.reshape(m, k, 3); c = np.concatenate([c[:, 3 * i:3 * i + 3].mean(1)[:, None].repeat(3, 1) for i in range(n - 1)] + [c[:, -1:]], 1).reshape(-1, 3)
    if ((v - c) * normals(q.v, q.f)).sum() < 0:
        q.f = [x[::-1] for x in q.f]; q.uv = [u[::-1] for u in q.uv]
    return q


def leaves(name, mat, points, out, size, seed=0, follow="body", kind="maple", keep=1.0):
    """Leaves lying on something. Both sides are drawn."""
    rng = np.random.default_rng(seed); star = np.array([(0, -.45), (.10, -.10), (.46, -.26), (.30, .02), (.50, .30), (.18, .22), (0, .62), (-.18, .22), (-.50, .30), (-.30, .02), (-.46, -.26), (-.10, -.10)]) if kind == "maple" else np.array([(0, -.5), (.20, -.2), (.24, .10), (0, .58), (-.24, .10), (-.20, -.2)]); V, F, T, b = [], [], [], 0
    for p, o in zip(points, out):
        z = norm(o + rng.normal(0, .45, 3)); x = norm(np.cross(z, rng.normal(0, 1, 3))); y = np.cross(z, x); s = rng.uniform(*size); bend = .22 * (star[:, 0] ** 2 + star[:, 1] ** 2) * rng.uniform(-1.2, .6); q = p + o * .005 + (star[:, :1] * x + star[:, 1:] * y + bend[:, None] * z) * s; k = len(star); c = p + o * .005 + z * .06 * s; V += [q, [c]]; T += [np.full(k, rng.uniform(.7, 1.0)), [.55]]
        F += [[b + i, b + (i + 1) % k, b + k] for i in range(k)]; F += [[b + (i + 1) % k, b + i, b + k] for i in range(k)]; b += k + 1
    q = Piece(name, np.concatenate(V), F, mat, follow, None, keep); q.tone = np.concatenate(T); q.grain = 9.0; q.light = .7; return q


def strand(points, seed, length, mat, follow="body", name="moss", radius=.005, wild=.12, n=6, sides=4, keep=1.0):
    """Hanging strings of moss, weed or roots."""
    rng = np.random.default_rng(seed); parts = []; uv = []
    for p in points:
        L = rng.uniform(*length); d = np.array([0, 0, -1.0]); line = [np.asarray(p, float)]
        for i in range(n - 1):
            d = norm(d + rng.normal(0, wild, 3) + [0, 0, -.25]); line.append(line[-1] + d * L / (n - 1))
        r = rod(name, line, np.interp(np.linspace(0, 1, n), [0, .3, 1], [.7, 1.0, .25]) * radius * rng.uniform(.7, 1.3), sides, mat, follow); parts.append((r.v, r.f)); uv += r.uv
    q = join(name, parts, mat, follow, keep); q.uv = uv; return q


def teeth(points, down, length, wide, mat, follow, out=None, seed=0, curve=.12, name="teeth", sides=6):
    """A row of pointed teeth. `down` and `length` may differ for each."""
    rng = np.random.default_rng(seed); P = np.asarray(points, float); D = np.broadcast_to(np.asarray(down, float), P.shape); L = np.broadcast_to(length, len(P)); W = np.broadcast_to(wide, len(P)); parts, uv = [], []
    for i, (p, d, l, w) in enumerate(zip(P, D, L, W)):
        d = norm(d + rng.normal(0, .07, 3)); l = l * rng.uniform(.85, 1.15); c = norm(out[i]) * l * curve if out is not None else 0; r = rod(name, [p - d * l * .15, p + d * l * .3 + c * .5, p + d * l * .7 + c * .7, p + d * l], [w, w * .92, w * .5, w * .05], sides, mat, follow); parts.append((r.v, r.f)); uv += r.uv
    q = join(name, parts, mat, follow); q.uv = uv; return q


def chips(p, size, seed=0, tilt=.35):
    """What a chisel leaves: flat facets that meet in small steps. Offsets in the units of `p`."""
    from colossus import cells
    r = np.random.default_rng(seed + 100); i = cells(p + .25 * size * np.stack([noise(p, size, seed + k) for k in (1, 2, 3)], 1), size, seed)[1][:, 0]; g = r.normal(0, tilt, (int(i.max()) + 1, 3)); n = np.bincount(i, minlength=len(g)); c = np.stack([np.bincount(i, p[:, k], len(g)) for k in range(3)], 1) / np.maximum(n, 1)[:, None]; return ((p - c[i]) * g[i]).sum(1) + r.uniform(-.12, .12, len(g))[i] * size


def beam(name, line, wide, thick, out, mat, follow="body", chamfer=.22, keep=1.0, per=4, rough=0.0, seed=0):
    """A squared timber or bar along a curve. `out` is the way its broad side looks, `wide` lies across it. `rough` splinters it, in metres."""
    from colossus import smooth_line
    line = smooth_line(line, per) if len(line) > 2 else np.asarray(line, float); n = len(line); d = norm(np.gradient(line, axis=0)); o = np.broadcast_to(np.asarray(out, float), (n, 3)); o = norm(o - d * (o * d).sum(1, keepdims=True)); s = np.cross(d, o); w, h = np.broadcast_to(wide, n) * .5, np.broadcast_to(thick, n) * .5; c = np.minimum(w, h) * chamfer * 2; rng = np.random.default_rng(seed)
    corner = lambda i: np.array([(w[i], h[i] - c[i]), (w[i] - c[i], h[i]), (-w[i] + c[i], h[i]), (-w[i], h[i] - c[i]), (-w[i], -h[i] + c[i]), (-w[i] + c[i], -h[i]), (w[i] - c[i], -h[i]), (w[i], -h[i] + c[i])]); V = []; L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]
    for i in range(n):
        q = corner(i); V.append(line[i] + q[:, :1] * s[i] + q[:, 1:] * o[i] + (rng.normal(0, rough, (8, 3)) + (d[i] * rng.uniform(-1, 1, (8, 1)) * rough * 7 if i in (0, n - 1) else 0) if rough else 0))
    around = np.r_[0, np.cumsum(np.linalg.norm(np.diff(corner(0), axis=0), axis=1))]; uv = np.stack([np.tile(around, n), np.repeat(L, 8)], 1); v = np.vstack(V + [[line[0], line[-1]]]); uv = np.vstack([uv, [[around[-1] / 2, -.01], [around[-1] / 2, L[-1] + .01]]]); e = 8 * n
    f = [[i * 8 + j, i * 8 + (j + 1) % 8, i * 8 + 8 + (j + 1) % 8, i * 8 + 8 + j] for i in range(n - 1) for j in range(8)] + [[(j + 1) % 8, j, e] for j in range(8)] + [[e - 8 + j, e - 8 + (j + 1) % 8, e + 1] for j in range(8)]; return outside(pinned(Piece(name, v, f, mat, follow, None, keep), uv))


def barnacles(points, out, size, seed=0, mat="barnacle", follow="body", keep=1.0):
    """Little stone cups with a hole."""
    rng = np.random.default_rng(seed); V, F, T, b = [], [], [], 0; k = 7; a = np.arange(k) / k * TAU
    for p, o in zip(points, out):
        z = norm(o + rng.normal(0, .18, 3)); x = norm(np.cross(z, rng.normal(0, 1, 3))); y = np.cross(z, x); s = rng.uniform(*size) * rng.choice([1, 1, .6]); h = s * rng.uniform(.7, 1.1); ring = np.outer(np.cos(a), x) + np.outer(np.sin(a), y)
        for r, q, t in ((1.0, -.25, .35), (.86, .35, .8), (.52, 1.0, 1.0), (.34, .92, .55), (.22, .35, .08)):
            V.append(p + ring * s * r * (1 + .10 * np.cos(a * 3 + r)[:, None]) + z * h * q); T.append(np.full(k, t * rng.uniform(.85, 1.0)))
        F += [[b + i * k + j, b + i * k + (j + 1) % k, b + i * k + k + (j + 1) % k, b + i * k + k + j] for i in range(4) for j in range(k)] + [[b + 4 * k + j for j in range(k)]]; b += 5 * k
    q = Piece("barnacle", np.concatenate(V), F, mat, follow, None, keep); q.tone = np.concatenate(T); q.grain = 8.0; return q


def fan(root, rays, mat, follow, thick=.0014, sag=.18, name="fin", rib=None, seed=0, frill=.12):
    """A fin: skin between spread rays, both sides, with torn scallops along its edge. `root`: where each ray starts, `rays`: where it ends."""
    rng = np.random.default_rng(seed); A, B = np.asarray(root, float), np.asarray(rays, float); n, m, k = len(A), 7, 4; P = []; T = []
    for i in range((n - 1) * k + 1):
        u = i / k; j = min(n - 2, int(u)); g = u - j; a, b = A[j] * (1 - g) + A[j + 1] * g, B[j] * (1 - g) + B[j + 1] * g; dip = 4 * g * (1 - g); b = a + (b - a) * (1 - sag * dip - frill * dip * rng.random()); P.append(a + (b - a) * np.linspace(0, 1, m)[:, None]); T.append(np.linspace(.45, 1.0, m) * (1 - .25 * dip))
    P, T = np.array(P), np.array(T); h, w = P.shape[:2]; flat = P.reshape(-1, 3); f = [[i * w + j, i * w + j + 1, i * w + w + j + 1, i * w + w + j] for i in range(h - 1) for j in range(w - 1)]; nrm = normals(flat, f); e = len(flat); q = Piece(name, np.vstack([flat + nrm * thick, flat - nrm * thick]), f + [[e + i for i in x[::-1]] for x in f], mat, follow); q.tone = np.r_[T.ravel(), T.ravel()]; q.light = .3; out = [q]
    for a, b in zip(A, B):
        L = np.linalg.norm(b - a); r = rod("ray", [a, a + (b - a) * .5, a + (b - a) * 1.04], [L * .030, L * .020, .0012], 5, rib or mat, follow); r.tone = np.full(len(r.v), .72); out.append(r)
    return out


def along_chain(p, joints, names, soft=.09, first=None):
    """Weights for something long that hangs on a chain of bones. `joints`: where each bone starts, plus the end."""
    J = np.asarray(joints, float); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(J, axis=0), axis=1))]; best, at = np.full(len(p.v), 9e9), np.zeros(len(p.v))
    for i in range(len(J) - 1):
        d = J[i + 1] - J[i]; t = np.clip((p.v - J[i]) @ d / (d @ d), 0 if i else -.5, 1); r = np.linalg.norm(p.v - J[i] - t[:, None] * d, axis=1); m = r < best; best[m] = r[m]; at[m] = s[i] + t[m] * (s[i + 1] - s[i])
    w = np.zeros((len(p.v), len(person.ALL))); left = np.ones(len(p.v))
    if first:
        k = smooth(at, -soft, soft); w[:, person.B[first]] = 1 - k; left = k
    for i, n in enumerate(names):
        k = smooth(at, s[i + 1] - soft, s[i + 1] + soft) if i < len(names) - 1 else np.zeros(len(at)); w[:, person.B[n]] += left * (1 - k); left = left * k
    p.bones = w; return p


class Both:
    """What two shapes have in common, the first one grown by `more`."""

    def __init__(self, a, b, more=0.0):
        self.a, self.b, self.m = a, b, more; self.lo, self.hi = np.maximum(a.lo - more, b.lo), np.minimum(a.hi + more, b.hi)

    def __call__(self, p):
        return np.maximum(self.a(p) - self.m, self.b(p))


class Slab(Bar):
    """A flat slice of space."""

    def __init__(self, at, half, axes=None):
        super().__init__(at, half, axes, .3)


def studs(points, out, r, mat, follow, high=.55, sides=7, name="rivet"):
    """Rivet heads."""
    parts = [lathe(p, o, [(r, -.3 * r), (r, high * r * .4), (r * .62, high * r * .9), (0, high * r)], mat, follow, sides, name) for p, o in zip(points, out)]; q = join(name, [(p.v, p.f) for p in parts], mat, follow); q.uv = [u for p in parts for u in p.uv]; q.paint = .5; return q


def forged(patch, name, mat, follow, trim=None, rim=.006, edges="tblr", rivets=0, thick=.009, keep=.5, back=2, stud=None, inset=.016):
    """A plate with a rolled rim and a row of rivets along its edge."""
    out = [patch.shell(name, mat, thick, follow, keep, back)]
    if trim:
        out += patch.rim("rim", trim, rim, follow, edges, 5)
    if rivets:
        su, sv = np.linalg.norm(patch.gu, axis=-1).mean(), np.linalg.norm(patch.gv, axis=-1).mean(); a, b = inset / su, inset / sv; P = []
        for e in edges:
            n = max(2, int((su if e in "tb" else sv) / rivets)); g = np.linspace(a, 1 - a, n) if e in "tb" else np.linspace(b, 1 - b, max(3, n))[1:-1]; P += [(x, b if e == "t" else 1 - b) if e in "tb" else (a if e == "l" else 1 - a, x) for x in g]
        P = np.array(P); q = patch.on(P[:, 0], P[:, 1]); out.append(studs(q, norm(patch._at(patch.n, P[:, 0], P[:, 1])), stud or .0062, trim or mat, follow))
    return out
