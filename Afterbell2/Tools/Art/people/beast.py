"""The five mounts that are not Sable: what they share. Each has a file of its own (bracken, rill, flint, slate, veil) with the sculpture, the coat and the harness.

Sculpted in centimetres round the skeleton of the rules, X forward, Y to the left, Z up: <id>_rest.txt, written by `tool_horse <id>_rest.txt rest <id>`.

  beast.py ID OUT.png STEP TEXTURES [POSES.txt NAME ...]   renders it
  beast.py ID FOLDER STEP TEXTURES                         writes the .abm, and its coat into TEXTURES"""
import importlib
import math
import os
import numpy as np
import horse
from horse import V, frame, lock, ring, sheet
from sculpt import Clay, relax

HERE = os.path.dirname(os.path.abspath(__file__)); TAU = 2 * math.pi


class Rest:
    """Standing frames, name -> (position, three axes as rows), and the places a rider needs."""

    def __init__(self, id):
        self.bones, self.at = {}, {}
        for l in open(os.path.join(HERE, id + "_rest.txt")):
            n, *q = l.split(); q = np.array(q, float)
            if len(q) == 3:
                self.at[n] = q * [1, -1, 1]
            else:
                q = q.reshape(4, 3); self.bones[n] = (q[0] * [1, -1, 1], q[1:] * [1, -1, 1])

    def __getitem__(self, n):
        return self.bones[n][0]


class Head:
    """The head's own axes: along it from the poll to the nose, and out of the forehead."""

    def __init__(self, poll, along):
        self.poll = np.array(poll, float); a = np.array(along, float); self.along = a / np.linalg.norm(a); self.out = np.array([-self.along[2], 0, self.along[0]])

    def __call__(self, s, up=0.0, y=0.0):
        return self.poll + self.along * s + self.out * up + np.array([0, y, 0])

    def rows(self, rows):
        """Loft rows given as (s, up, half width, above, below, roundness above, below)."""
        return [(*self(r[0], r[1]), *r[2:]) for r in rows]

    def split(self, p):
        d = p - self.poll; return d @ self.along, d @ self.out


def ear(o, up, fwd, wide, tall, n=16, m=16, open_=1.10, flat=.80, thick=.13, tip=3.2, outline=None):
    """A cup that stands on `o` along `up` and opens towards `fwd`. Returns points and quads, inside included."""
    o, up, fwd = (np.asarray(x, float) for x in (o, up, fwd)); up = up / np.linalg.norm(up); fwd = fwd - up * (fwd @ up); fwd /= np.linalg.norm(fwd); out = np.cross(up, fwd); rows = []
    for shell in (0, 1):
        for i in range(n) if not shell else range(n - 1, -1, -1):
            u = i / (n - 1); w = (wide * (.62 + .75 * math.sin(math.pi * min(1, u * 1.02) ** .82)) * (1 - u ** tip) if outline is None else wide * np.interp(u, *outline)) + .10; gap = np.interp(u, [0, .12, .3, 1], [.12, .45, open_, open_ * .9]); r = w * (1 - thick * shell); lean = up * tall * u + fwd * (.12 * tall * math.sin(u * 2.6) - .08 * tall * u)
            for j in range(m):
                a = gap + (TAU - 2 * gap) * j / (m - 1); rows.append(o + lean + fwd * (math.cos(a) * r * flat) + out * (math.sin(a) * r) - up * (.4 * shell))
    v = np.array(rows); k = 2 * n; f = [[i * m + j, i * m + j + 1, (i + 1) * m + j + 1, (i + 1) * m + j] for i in range(k - 1) for j in range(m - 1)]
    for j in (0, m - 1):
        f += [q if j else q[::-1] for q in ([i * m + j, (i + 1) * m + j, (k - 2 - i) * m + j, (k - 1 - i) * m + j] for i in range(n - 1))]
    f = np.array(f); c = v[f].mean(1); nrm = np.cross(v[f[:, 2]] - v[f[:, 0]], v[f[:, 3]] - v[f[:, 1]]); half = (n - 1) * (m - 1); back = (nrm[:half] * (c[:half] - (o + up * tall * .45))).sum() < 0; return v, [list(q) for q in (f[:, ::-1] if back else f)]


def hoof(at, long, wide, high, cloven=True, n=30, splay=.10):
    """Horn round a coffin joint that stands at `at`: two toes for deer and sheep, one for a horse."""
    parts = []
    for t in ((1, -1) if cloven else (0,)):
        prof = [(1.0, .93, .0), (.94, 1.0, .02), (.80, 1.03, .10), (.50, 1.09, .30), (.22, 1.14, .46), (.07, 1.16, .55), (0, 1.13, .56)]; v = []; w = wide * (.50 if cloven else 1.0)
        for z, k, fwd in prof:
            a = TAU * np.arange(n) / n; c, s = np.cos(a), np.sin(a); point = np.where(c > 0, 1 - .42 * np.clip(c, 0, 1) ** 2.2, 1.0) if cloven else 1.0; x = at[0] + fwd * high * .55 * (.55 + .45 * c) + c * long * k; y = s * w * k * point + t * w * 1.03; q = x - at[0]
            v.append(np.stack([x, at[1] + y + t * np.clip(q, 0, 99) * splay, np.full(n, z * high)], 1))
        v = np.concatenate(v + [[[at[0] + long * .2, at[1] + t * w * 1.1, .35]]]); f = [[i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n] for i in range(len(prof) - 1) for j in range(n)]; e = len(v) - 1; f += [[(len(prof) - 1) * n + j, e, (len(prof) - 1) * n + (j + 1) % n] for j in range(n)]; parts.append((v / 100, f))
    return parts


def shank(c, r, k=1.0, bone=1.0, flesh=1.0):
    """The four legs of a hoofed animal, laid along its own joints. `bone`: how thick the cannons are, `flesh`: the forearm and the thigh."""
    from sculpt import Ball, Line, Loft
    E, K, F, H, P = (r[n] for n in ("RadiusL", "CannonL", "PasternL", "HoofL", "HumerusL")); up = (1, 0, 0); g, b = k * flesh, k * bone
    at = lambda a, z, u, w, f, d, m, *e: (*(a * (1 - u) + z * u), w * m, f * m, d * m, *e)
    sole = lambda a, z: (z[0] + 1.0, z[1], min(z[2], 3.0), 3.9 * b, 4.0 * b, 4.3 * b)  # ends inside the horn, never above it
    top = E + (P - E) * .35 + np.array([0, 0, 12 * k]); c.add(Loft([at(top, E, 0, 7.2, 11, 11, g), at(E, K, 0, 7.0, 10, 9.6, g), at(E, K, .22, 6.4, 8.2, 8.4, g), at(E, K, .48, 5.0, 6.2, 6.2, g), at(E, K, .74, 3.9, 4.4, 4.6, b), at(E, K, .90, 4.0, 4.3, 4.6, b), at(K, F, 0, 4.4, 4.5, 4.8, b), at(K, F, .14, 3.5, 3.2, 4.4, b), at(K, F, .48, 2.7, 2.5, 3.6, b, 2, 2.2), at(K, F, .84, 2.8, 2.7, 4.0, b), at(F, H, 0, 3.6, 3.4, 4.9, b), at(F, H, .45, 3.0, 2.9, 3.6, b), at(F, H, .95, 4.0, 4.1, 4.5, b), sole(F, H)], up), 4)
    c.add(Ball(K + np.array([-4.2 * k, 0, -.5]), np.array([2.4, 2.4, 3.6]) * b), 2.2).add(Line([K + np.array([-3.6 * b, 0, -6 * k]), F + np.array([-3.0 * b, 0, 6 * k])], [1.5 * b, 1.6 * b]), 1.5)
    M, T, S, A, L = (r[n] for n in ("FemurL", "TibiaL", "ShankL", "AnkleL", "HindL"))
    c.add(Loft([at(M, T, -.12, 11.0, 15, 17, g), at(M, T, .30, 12.0, 17, 23, g), at(M, T, .70, 10.5, 14, 19, g), at(T, S, .05, 8.4, 11, 13, g), at(T, S, .32, 6.6, 8.4, 9.4, g), at(T, S, .58, 4.9, 6.0, 7.0, g), at(T, S, .82, 3.9, 4.4, 6.2, b), at(S, A, 0, 4.0, 4.0, 6.0, b), at(S, A, .18, 3.4, 3.2, 5.2, b), at(S, A, .52, 2.8, 2.6, 4.0, b, 2, 2.2), at(S, A, .85, 2.9, 2.8, 4.2, b), at(A, L, 0, 3.6, 3.4, 5.0, b), at(A, L, .45, 3.0, 2.9, 3.7, b), at(A, L, .95, 4.0, 4.1, 4.5, b), sole(A, L)], up), 5)
    h = S + np.array([-8.5 * b, 0, 7 * k]); c.add(Line([(T * .45 + S * .55) + np.array([-9 * g, 0, 6 * k]), h, S + np.array([-5.5 * b, 0, 0])], [2.2 * b, 2.3 * b, 2.4 * b]), 2.4)
    a = (T * .45 + S * .55) + np.array([-9 * g, 0, 6 * k]); w = (a + h) * .3 + (T * .55 + S * .45) * .1 + (T * .15 + S * .85) * .3  # the hollow between that tendon and the bone is skin, not air
    c.add(Ball(w, (np.linalg.norm(T - S) * .36, 1.6 * b, 6.5 * k), T - S, (1, 0, 0)), 2.2)
    for a, z in ((K, F), (S, A)):
        for y in (3.4, -3.2):
            c.groove(Line([a + np.array([-1.4 * b, y * b, -9 * k]), z + np.array([-1.2 * b, y * .9 * b, 7 * k])], .35), .6, 1.1)


# ---- hair ----

def push(clay, p, need):
    """Moves points out of the body until they are `need` centimetres above the skin."""
    e = .5; g = np.stack([clay.value(p + np.eye(3)[k] * e) - clay.value(p - np.eye(3)[k] * e) for k in range(3)], 1); g /= np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-6); return p + g * np.maximum(need - clay.value(p), 0)[:, None]


def grow(clay, start, way, length, n, drop, rng, stay=.6, wave=.4, to=None):
    """Many locks at once: each leaves the skin along `way`, then falls and slides along the body. Centimetres. Returns (locks, n, 3)."""
    p = np.array(start, float); k = len(p); d = np.asarray(way, float); d = d / np.linalg.norm(d, axis=1, keepdims=True); L = np.broadcast_to(length, k)[:, None] / (n - 1); D = np.broadcast_to(drop, k)[:, None]; need = np.broadcast_to(stay, k); ph = rng.uniform(0, TAU, (k, 2)); side = np.cross(d, [0, 0, 1.0]) + 1e-6; side /= np.linalg.norm(side, axis=1, keepdims=True); out = [p.copy()]
    for i in range(1, n):
        u = i / (n - 1); d = d + np.array([0, 0, -1.0]) * D * (.5 + u) + side * (wave * .22 * np.sin(ph[:, :1] + u * 7)) + np.array([1.0, 0, 0]) * (wave * .16 * np.sin(ph[:, 1:] + u * 9))
        if to is not None:
            d = d + to * .3
        d /= np.linalg.norm(d, axis=1, keepdims=True); p = p + d * L
        for _ in range(2):
            p = push(clay, p, need * (.35 + .65 * min(1, u * 3)))
        q = p - out[-1]; q /= np.maximum(np.linalg.norm(q, axis=1, keepdims=True), 1e-6); d = .6 * d + .4 * q; d /= np.linalg.norm(d, axis=1, keepdims=True); out.append(p.copy())
    return np.stack(out, 1)


def tufts(lines, wide, thick, out, rng, taper=(.80, 1.0, .66, .04), shade=(.62, 1.0), spot=None):
    """Ridged tapering strips, three points across. lines: (locks, n, 3) in centimetres. Returns a list of (points, faces, uv, shade) in metres.
    `spot`: where on the coat's picture each lock grows, so that it has the colour of the hair round it."""
    k, n, _ = lines.shape; L = lines / 100; d = np.gradient(L, axis=1); d /= np.maximum(np.linalg.norm(d, axis=2, keepdims=True), 1e-9); o = np.broadcast_to(np.asarray(out, float)[:, None], (k, n, 3)); o = o - d * (o * d).sum(2, keepdims=True); o /= np.maximum(np.linalg.norm(o, axis=2, keepdims=True), 1e-9); s = np.cross(d, o)
    u = np.linspace(0, 1, n); w = np.interp(u, [0, .35, .72, 1], taper)[None, :, None] * np.broadcast_to(wide, k)[:, None, None] * .5; t = np.broadcast_to(thick, k)[:, None, None] * np.interp(u, [0, .4, 1], [1, 1, .2])[None, :, None]
    v = np.stack([L - s * w, L + o * t, L + s * w], 2).reshape(k, -1, 3); f = [[i * 3 + j, i * 3 + j + 1, i * 3 + j + 4, i * 3 + j + 3] for i in range(n - 1) for j in (0, 1)]; run = np.r_[np.zeros((1, k)), np.cumsum(np.linalg.norm(np.diff(L, axis=1), axis=2), axis=1).T].T; g = np.interp(u, [0, .55, 1], [shade[0], .92 * shade[1], shade[1]]); off = rng.random(k); c = rng.uniform(.86, 1.0, k); parts = []
    for i in range(k):
        U = np.stack([np.tile([0, .09, .18], n) + off[i], np.repeat(run[i], 3) * 2.2 + off[i] * 3], 1)
        if spot is not None:
            U = np.stack([np.tile([-.0012, 0, .0012], n), np.repeat(np.linspace(-.004, .004, n), 3)], 1) + spot[i]
        parts.append((v[i], f, [U[q] for q in f], np.repeat(g, 3) * c[i]))
    return parts


def bundle(name, mat, parts, weights):
    """Joins tufts into one piece that carries its own weights and shades. The faces look away from the body."""
    from dress import Piece
    v, f, uv, w, s, b = [], [], [], [], [], 0
    for (p, q, u, k), m in zip(parts, weights):
        v.append(p); f += [[i + b for i in x] for x in q]; uv += u; s.append(k); w.append(m if m.ndim == 2 else np.repeat(m[None], len(p), 0)); b += len(p)
    p = Piece(name, np.concatenate(v), f, mat, "own", uv); p.w, p.shade = np.concatenate(w), np.concatenate(s); return p


class Fleece:
    """Grows locks on a body: picks roots by area, asks how long and which way, and remembers which bones carry them."""

    def __init__(self, beast):
        self.b = beast; s = beast.skin; self.uv = np.array([[c[0], c[k], c[k + 1]] for c in s.uv for k in range(1, len(c) - 1)]); self.v, self.n = s.v * 100, beast.normals; self.tri = np.array([[q[0], q[k], q[k + 1]] for q in s.f for k in range(1, len(q) - 1)]); a, b, c = (self.v[self.tri[:, k]] for k in range(3)); self.area = np.linalg.norm(np.cross(b - a, c - a), axis=1) * .5; self.mid = (a + b + c) / 3; self.sets = {}

    def roots(self, count, chance, rng):
        """`chance(P, N, W)`: how likely a place is to grow a lock."""
        t = self.tri; p = self.area * np.maximum(chance(self.mid, self.n[t].mean(1), self.b.W[t].mean(1)), 0); i = rng.choice(len(t), count, p=p / p.sum()); r = np.sqrt(rng.random(count))[:, None]; u = rng.random(count)[:, None]; k = np.stack([1 - r, r * (1 - u), r * u], 1); q = t[i]; mix = lambda a: (a[q] * k).sum(1); N = mix(self.n); return mix(self.v), N / np.linalg.norm(N, axis=1, keepdims=True), mix(self.b.W), mix(self.b.way), (self.uv[i] * k).sum(1)

    def add(self, name, mat, count, chance, length, wide, lift, drop=.35, n=6, stay=.4, wave=.35, thick=.0025, seed=1, shade=(.62, 1.0), taper=(.80, 1.0, .66, .04), carry=None, turn=.25, every=3, to=None, bare=2.0):
        """`length`, `wide` (cm), `lift` (0 lies flat, 1 stands up) may be numbers or functions of the roots."""
        rng = np.random.default_rng(seed); P, N, W, F, at = self.roots(count, chance, rng); mat = mat or self.b.art.COAT; get = lambda x: x(P, N) if callable(x) else np.full(count, float(x)); up = get(lift)[:, None]; F = F + rng.normal(0, turn, F.shape); F = F - N * (F * N).sum(1, keepdims=True); F /= np.maximum(np.linalg.norm(F, axis=1, keepdims=True), 1e-6)
        L = get(length) * rng.uniform(.72, 1.15, count); line = grow(self.b.clay, P - N * .5, F * (1 - up) + N * (up + .04), L, n, get(drop), rng, get(stay) * rng.uniform(.4, 1.6, count), wave, to); parts = tufts(line, get(wide) * rng.uniform(.7, 1.3, count) / 100, thick, N, rng, taper, shade, at if mat == self.b.art.COAT else None); w = [carry(q, m) for q, m in zip(line, W)] if carry else list(W)
        if bare and self.b.worn is not None:  # hair does not grow through straps and saddles
            d = self.b.worn.query(line.reshape(-1, 3) / 100, distance_upper_bound=bare / 100)[0].reshape(count, n); ok = np.isfinite(d).sum(1) < 2; parts, w = [x for x, o in zip(parts, ok) if o], [x for x, o in zip(w, ok) if o]
        self.put(name, mat, parts, w, every); return line

    def put(self, name, mat, parts, weights, every=3):
        s = self.sets.setdefault((name, mat), []); s.append((parts, weights, every))

    def pieces(self, far=0):
        """All locks; from far away fewer and broader ones."""
        out = []
        for (name, mat), sets in self.sets.items():
            P, W = [], []
            for parts, w, every in sets:
                step = (1, every, every * 4)[far]; k = (1.0, 1.55, 2.6)[far]
                for (p, f, uv, s), m in list(zip(parts, w))[::step]:
                    n = len(p) // 3; keep = np.unique(np.linspace(0, n - 1, max(3, math.ceil(n * (.68, .5, .4)[far]))).round().astype(int))
                    if k > 1:
                        c = p.reshape(-1, 3, 3).mean(1).repeat(3, 0); p = c + (p - c) * k
                    if len(p) % 3 == 0 and len(f) == 2 * (n - 1) and len(keep) < n:  # a lock bends well enough with fewer rings than it was grown with
                        ix = (keep[:, None] * 3 + np.arange(3)).ravel(); uvv = np.zeros((len(p), 2))
                        for q, c2 in zip(f, uv):
                            uvv[q] = c2
                        p, s, m = p[ix], s[ix], (m[ix] if m.ndim == 2 else m); f = [[i * 3 + j, i * 3 + j + 1, i * 3 + j + 4, i * 3 + j + 3] for i in range(len(keep) - 1) for j in (0, 1)]; uvv = uvv[ix]; uv = [uvv[q] for q in f]
                    P.append((p, f, uv, s)); W.append(m)
            out.append(bundle(name, mat, P, W))
        return out


# ---- harness ----

class Harness:
    """What a mount wears, laid on its finished body. Metres."""

    def __init__(self, S, rest, mid):
        import dress
        self.S, self.rest, self.mid, self.out = S, rest, np.array(mid, float), []; self.t = object.__new__(dress.Tailor); self.rng = np.random.default_rng(4)

    def add(self, *p):
        self.out += [q for q in p if len(q.v)]; return p[0]

    def near(self, p, lift=0.0):
        """The skin next to a point, and which way is out."""
        h = self.S.tree.find_nearest(V(p)); q, n = np.array(h[0]), np.array(h[1]); c = np.array([np.clip(q[0], -.45, .30), 0, self.mid[2]]); n = n if n @ (q - c) > 0 else -n; return q + n * lift, n

    def around(self, c, up, n=44, reach=.13):
        """A ring on the skin round `c`, square to a muzzle. It looks no further than `reach`, or it would find the chest below the chin."""
        r = []
        for t in np.linspace(0, TAU, n):
            d = np.asarray(up, float) * math.cos(t) + np.array([0, math.sin(t), 0]); d /= np.linalg.norm(d); h = self.S.tree.ray_cast(V(c + d * reach), V(-d), reach); r.append(np.array(h[0]) if h[0] is not None else c)
        return r

    def cloth(self, x0, x1, hem, mat, uv=2.5, fringe=None, lift=.012, thick=.007, n=40, m=30, curl=.006, fringe_long=.05, tufts=100, name="cloth"):
        """Thrown over the back from x0 to x1; hem(x) is how far it comes down."""
        from dress import join
        xs = np.linspace(x0, x1, n)
        for side in (1, -1):
            v, c, low = [], [], []
            for x in xs:
                p, s = self.S.section(x, side, lift, z=self.mid[2]); L = hem(x); at = np.linspace(0, L, m); q = np.stack([np.interp(at, s, p[:, k]) for k in range(3)], 1); flap = np.clip((at - .42) / .3, 0, 1) ** 2; q[:, 1] += side * flap * curl * (1 + math.sin(x * 40)); v.append(q); c.append(np.stack([np.full(m, x * uv), (L - at) * uv], 1)); low.append(q[-1])
            self.add(sheet(name, v, n, m, thick, mat, "coat", self.mid, c)); low = np.array(low)
            if fringe:
                parts = []
                for i in range(tufts):
                    u = (i + .5) / tufts * (n - 1); k = int(u); p = low[k] * (1 - u + k) + low[min(k + 1, n - 1)] * (u - k); L = fringe_long * (1 + .25 * self.rng.random()); parts.append(self.t.tube([p + [0, 0, .004], p + [self.rng.normal(0, .002), side * .003, -L * .5], p + [self.rng.normal(0, .004), side * .004, -L]], np.array([.0030, .0034, .0016]), 4))
                self.add(join("fringe", parts, fringe, "coat"))

    def seat(self, xs, tops, wides, mat, trim, nails="bronze", thick=.012, base=.018, n=36, m=29, follow="Loin"):
        """A saddle. `tops`: height above the seat of the rules at each x, `wides`: half width."""
        from dress import Piece, outward
        from scipy.ndimage import gaussian_filter1d
        z0 = self.rest.at["seat"][2] / 100; x = np.linspace(xs[0], xs[-1], n); top = gaussian_filter1d(np.interp(x, xs, tops), 1.0, mode="nearest") + z0; w = gaussian_filter1d(np.interp(x, xs, wides), 2.0, mode="nearest"); v = []
        for a, z, y in zip(x, top, w):
            b = self.S.section(a, 1, base, z=self.mid[2])[0]; k = np.argmax(b[:, 1]) + 1; q = np.linspace(-1, 1, m) * math.pi / 2; e = np.interp(y, b[:k, 1], b[:k, 2]) - .004; v.append(np.stack([np.full(m, a), np.sign(q) * np.abs(np.sin(q)) ** .82 * y, e + (z - e) * np.maximum(np.cos(q), 0) ** .62], 1))
        self.add(sheet("seat", v, n, m, thick, mat, follow, np.array([0, 0, z0 - .18]))); v = np.array(v)
        for i, s in ((0, -1), (-1, 1)):
            e = v[i]; c = e.mean(0) + [s * .010, 0, 0]; e = e + (c - e) * .03; k = np.vstack([e, e * .5 + c * .5 + [s * .012, 0, 0], [c + [s * .014, 0, 0]]]); f = [[j, j + 1, m + j + 1, m + j] for j in range(m - 1)] + [[m + j, m + j + 1, 2 * m] for j in range(m - 1)] + [[m - 1, 0, m, 2 * m - 1], [2 * m - 1, m, 2 * m]]; self.add(outward(Piece("end", k, f, mat, follow), c - [s * .2, 0, 0]))
            self.add(outward(Piece("roll", *self.t.tube(v[i], .0095, 8), trim, follow)))
        if nails:
            for i in (1, -2):
                for j in range(3, m - 3, 2):
                    q = v[i][j]; o = q - [q[0], 0, z0 - .11]; self.add(Piece("nail", *self.t.ball(q + o / np.linalg.norm(o) * .008, (.0045,) * 3, 8, 5), nails, follow))
        return v

    def flap(self, x0, x1, start, drop, mat, trim, stitch="tan", lift=.026, n=22, m=18, name="flap"):
        from dress import Piece, outward
        for side in (1, -1):
            v = []
            for x in np.linspace(x0, x1, n):
                p, s = self.S.section(x, side, lift, z=self.mid[2]); a = start; v.append(np.stack([np.interp(np.linspace(a, max(a + .05, drop(x)), m), s, p[:, k]) for k in range(3)], 1))
            v = np.array(v); self.add(sheet(name, v, n, m, .007, mat, "coat", self.mid)); e = np.vstack([v[0, 2:], v[1:-1, -1], v[-1, ::-1][:-2]]); self.add(outward(Piece("welt", *self.t.tube(e, .0045, 6), trim, "coat")))
            if stitch:
                self.add(outward(Piece("stitch", *self.t.tube(np.vstack([v[2, 3:-2], v[3:-3, -3], v[-3, ::-1][2:-3]]) + [0, side * .0045, 0], .0014, 4), stitch, "coat")))

    def strap(self, name, pts, wide, mat, follow="coat", thick=.006, lift=.004, away=None, snap=True, both=False):
        """A band along the skin through rough points. `both`: once on each side."""
        from fittings import lay
        for s in (1, -1) if both else (1,):
            l = [np.array(p) * [1, s, 1] for p in pts]; l = [self.near(p)[0] for p in l] if snap else l; self.add(lay(name, l, self.S.tree, wide, mat, follow, thick, lift, away=self.mid if away is None else np.asarray(away)))

    def girth(self, x, wide, mat, trim=None, lift=.003, lean=0.0):
        a = np.linspace(math.radians(96), math.radians(264), 50); g = [self.S.ray((x + lean * -math.cos(q), 0, self.mid[2]), (0, math.sin(q), math.cos(q)))[0] for q in a]; self.strap("girth", g, wide, mat, thick=.006, lift=lift, snap=False)
        if trim:
            self.strap("girth", g, wide * .35, trim, thick=.003, lift=lift + .006, snap=False)

    def stud(self, p, size=.014, mat="bronze", follow="coat", lift=.010, name="boss", flat=.45):
        from dress import Piece, outward
        q, n = self.near(p, lift); self.add(outward(Piece(name, *self.t.ball(q, (size, size, size * flat), 14, 8, [*frame(n)]), mat, follow))); return q, n

    def ball(self, at, r, mat, follow, name="bead", seg=12):
        from dress import Piece, outward
        self.add(outward(Piece(name, *self.t.ball(np.asarray(at, float), np.ones(3) * r, seg, max(6, seg * 2 // 3)), mat, follow)))

    def tube(self, pts, r, mat, follow, name="cord", sides=7, fine=0):
        from dress import Piece, outward
        pts = np.asarray(pts, float)
        if fine:
            s = np.linspace(0, 1, len(pts)); from scipy.interpolate import PchipInterpolator; pts = PchipInterpolator(s, pts)(np.linspace(0, 1, fine))
            r = PchipInterpolator(np.linspace(0, 1, len(r)), r)(np.linspace(0, 1, fine)) if np.ndim(r) else r
        self.add(outward(Piece(name, *self.t.tube(pts, r, sides), mat, follow)))

    def loop(self, at, r, wire, axis, mat="bronze", follow="coat", name="ring"):
        self.add(ring(self.t, name, at, r, wire, axis, mat, follow))

    def bell(self, at, r, follow="coat", mat="bronze", way=(0, 0, -1)):
        """A small open bell with its tongue."""
        from dress import Piece, outward
        z = np.asarray(way, float); z = z / np.linalg.norm(z); x, y, _ = frame(z); prof = [(0, .25), (.12, .55), (.45, .72), (.85, .86), (1.05, 1.08), (1.12, 1.0), (.9, .74), (.3, .5)]; n = 16; v = [np.asarray(at) + z * a * r * 1.5 + (x * math.cos(TAU * j / n) + y * math.sin(TAU * j / n)) * b * r for a, b in prof for j in range(n)]; f = [[i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j] for i in range(len(prof) - 1) for j in range(n)] + [list(range(n))[::-1]]
        self.add(outward(Piece("bell", np.array(v), f, mat, follow), np.asarray(at) + z * r * .6)); self.ball(np.asarray(at) + z * r * 1.55, r * .28, "iron", follow, "tongue", 8)

    def tassel(self, at, long, mat, follow="coat", count=22, wide=1.0, bead="bronze"):
        from dress import join
        parts = []; p = np.asarray(at, float)
        for i in range(count):
            b = TAU * i / count; r = (.006 + .006 * (i % 2)) * wide; L = long * (.9 + .15 * self.rng.random()); parts.append(self.t.tube([p + [math.cos(b) * r * k, math.sin(b) * r * k, -L * u] for u, k in ((0, .4), (.15, 1.2), (.55, 1.6), (1, 2.0))], np.array([.0035, .0045, .0040, .0018]) * wide, 4))
        self.add(join("tassel", parts, mat, follow))
        if bead:
            self.ball(p, .012 * wide, bead, follow)

    def stirrups(self, mat="tack", metal="bronze", x=.05, width=.028, tall=.125):
        """Irons under the rider's feet, on straps from the saddle."""
        from dress import Piece, outward
        f0 = self.rest.at["stirrup"] / 100
        for y in (1, -1):
            foot = np.array([f0[0], y * abs(f0[1]), f0[2] - .012]); hang = foot + [0, 0, tall + .025]; p, s = self.S.section(x, y, .040, z=self.mid[2]); walk = [np.array([np.interp(q, s, p[:, k]) for k in range(3)]) for q in np.linspace(.08, .30, 7)]; walk = [q for q in walk if q[2] > hang[2] + .03]; last = walk[-1]
            q = self.t.strip("leather", walk + [last * .6 + hang * .4 + [0, y * .008, 0], last * .25 + hang * .75 + [0, y * .004, 0], hang], (1, 0, 0), width, mat, thick=.005); q.follow = "Loin"; self.add(q)
            b = np.linspace(-.12, math.pi + .12, 24); arch = np.stack([np.full(24, foot[0]), foot[1] + .066 * np.cos(b), foot[2] + .010 + tall * np.sin(b).clip(-.05)], 1); self.add(outward(Piece("iron", *self.t.tube(arch, .0058, 7), metal, "Loin"))); self.add(outward(self.t.box("tread", foot + [0, 0, .003], np.array([.030, .068, .0055]), np.eye(3), metal, "Loin", .4))); self.loop(hang + [0, 0, -.008], .015, .0045, (0, 1, 0), metal, "Loin", "eye")

    def roll(self, a, b, r, mat, tie="tack", follow="coat", ties=2, wrap=True, name="bedroll", turns=2.6):
        """A rolled blanket from a to b, with its spiral ends and straps."""
        from dress import Piece, outward
        a, b = np.asarray(a, float), np.asarray(b, float); d = (b - a) / np.linalg.norm(b - a); n = 14; k = 26; x, y, _ = frame(d); v = []
        for i in range(n):
            u = i / (n - 1); q = r * (1 - .10 * abs(math.sin(u * math.pi * (ties + 1))) ** 8 + .02 * math.sin(u * 23)); v += [a + (b - a) * u + (x * math.cos(TAU * j / k) + y * math.sin(TAU * j / k)) * q * (1 + .035 * (j / k)) for j in range(k)]
        f = [[i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j] for i in range(n - 1) for j in range(k)]; base = len(v); v += [a, b]; f += [[(j + 1) % k, j, base] for j in range(k)] + [[(n - 1) * k + j, (n - 1) * k + (j + 1) % k, base + 1] for j in range(k)]; self.add(outward(Piece(name, np.array(v), f, mat, follow)))
        for e, s in ((a, -1), (b, 1)):
            g = np.linspace(.12, 1, 40); self.add(outward(Piece("spiral", *self.t.tube([e + d * s * .002 + (x * math.cos(TAU * turns * u) + y * math.sin(TAU * turns * u)) * r * u * .97 for u in g], .0032, 5), mat, follow)))
        for i in range(ties):
            c = a + (b - a) * (i + 1) / (ties + 1); self.loop(c, r * .985, .0065, d, tie, follow, "tie")


# ---- the whole animal ----


class Beast:
    def __init__(self, id, step):
        import dress, person
        from dress import Piece, normals, smooth
        from scipy.spatial import cKDTree
        self.id = id; self.art = importlib.import_module(id); self.rest = r = Rest(id); self.bones = r.bones; self.names = list(r.bones); self.ix = {n: i for i, n in enumerate(self.names)}; A = self.art
        self.clay = Clay(*A.BOX, step); A.sculpt(self.clay, r); v, f = self.clay.mesh(); v = relax(v, f, 3); self.S = horse.Shape(self.clay, v / 100, f); skin = Piece("hide", v / 100, f, A.COAT)
        seg = dict(horse.SEGMENT); P, L, C, N1 = (r[n] for n in ("Pelvis", "Loin", "Chest", "Neck1")); q, w = (P * .28 + L * .72) * [1, 1, 1], L * .62 + C * .38
        seg.update({"Pelvis": (q, r["Tail1"] * [1, 1, 1] + [2, 0, 0]), "Loin": (q, w), "Chest": (w, N1), "Head": (r["Head"], A.HEAD(A.NOSE, 0)), "Tail1": (r["Tail1"], r["Tail1"] + (r["Tail2"] - r["Tail1"]) * A.DOCK), "HoofL": (r["HoofL"], r["HoofL"] + np.array(A.TOE)), "HindL": (r["HindL"], r["HindL"] + np.array(A.TOE))}); horse.SEGMENT = seg
        small = person.lighter(skin, min(1, 20000 / len(f) / 2)); tri = np.array([[q[0], q[i], q[i + 1]] for q in small.f for i in range(1, len(q) - 1)]); w = dress.iron(horse.heat(small.v * 100, tri, self.bones, self.names), small.f, np.ones(len(small.v)) * .8, 6)
        self.skin = skin = person.lighter(skin, min(1, A.TRIANGLES / (2 * len(f)))); d, i = cKDTree(small.v).query(skin.v, k=6); g = 1 / (d + .003) ** 2; g /= g.sum(1, keepdims=True); W = self.W = np.einsum("ij,ijk->ik", g, w[i]); self.normals = normals(skin.v, skin.f)
        p = skin.v * 100; s, o = A.HEAD.split(p); lo, hi, mouth = A.JAW; jaw = smooth(s, lo, hi) * smooth(-o, *mouth) * W[:, self.ix["Head"]] * .9; W[:, self.ix["Jaw"]] = jaw; W[:, self.ix["Head"]] -= jaw
        self.near = cKDTree(skin.v); self.worn = None; self.way = self.comb(); self.parts = []

    def one(self, bone, k):
        return np.eye(len(self.names))[np.full(k, self.ix[bone])]

    def comb(self):
        """Which way the hair lies: back along the body, down the flanks and the legs."""
        r, A, N = self.rest, self.art, self.normals; n = lambda a: np.asarray(a, float) / np.linalg.norm(a); d = np.zeros((len(self.names), 3)); down = np.zeros(len(self.names))
        for b, i in self.ix.items():
            if b in ("Pelvis", "Loin", "Chest"):
                d[i] = (-1, 0, 0); down[i] = .8
            elif b.startswith("Neck"):
                d[i] = n(r["Neck1"] - r["Head"]) * [1, 1, 1]; down[i] = .5
            elif b in ("Head", "Jaw"):
                d[i] = -A.HEAD.along; down[i] = .25
            elif b.startswith("Tail"):
                d[i] = n(r["Tail2"] - r["Tail1"])
            elif b[-1] in "LR" and not b.startswith("Ear"):
                d[i] = (-.35, 0, -1) if b[:-1] in ("Scapula", "Femur") else (0, 0, -1)
        F = self.W @ d + np.stack([np.zeros(len(N)), np.zeros(len(N)), -(self.W @ down) * np.abs(N[:, 1])], 1); F = F - N * (F * N).sum(1, keepdims=True); import dress; F = dress.iron(F, self.skin.f, np.ones(len(F)), 20); return F / np.maximum(np.linalg.norm(F, axis=1, keepdims=True), 1e-6)

    def region(self, *starts):
        """How much each point belongs to bones whose names begin like this."""
        return sum(self.W[:, i] for b, i in self.ix.items() if b.startswith(starts))

    def build(self, folder=None, size=2048):
        """Everything it is made of: (piece, weights, uv, shade). Paints the coat when `folder` is given."""
        import coat, dress
        from dress import Piece
        A = self.art; coat.unwrap(self.skin); X = np.stack([self.region("Head", "Jaw"), self.region("Neck"), self.region("Radius", "Cannon", "Pastern", "Hoof", "Tibia", "Shank", "Ankle", "Hind"), self.region("Tail")], 1)
        if folder:
            print("covered", round(coat.paint(self.skin, self.way, X, A.colour, folder, A.SET, size, **A.HAIR), 2), flush=True)
        out = self.parts = [(self.skin, self.W, self.skin.uv, 1.0)]
        for p, bone, shade in A.extras(self):
            out.append((p, self.one(bone, len(p.v)) if isinstance(bone, str) else bone, p.uv, shade))
        H = Harness(self.S, self.rest, A.MIDDLE); A.harness(H, self.rest)
        for q in H.out:
            w = self.W[self.near.query(q.v)[1]] if q.follow == "coat" else self.one(q.follow, len(q.v))
            if q.follow == "coat":
                q.small = True; w = np.repeat(w.mean(0)[None], len(w), 0) if q.name in ("disc", "boss", "ring", "bead", "tassel", "bell", "tongue", "bedroll", "spiral", "tie", "pack") else dress.iron(w, q.f, np.ones(len(q.v)), 30)
            out.append((q, w, q.uv, 1.0))
        from scipy.spatial import cKDTree
        self.worn = cKDTree(np.concatenate([q.v for q in H.out if q.name not in ("bell", "tongue", "tassel", "fringe", "iron", "tread", "eye", "cloth")])) if H.out else None; self.fleece = Fleece(self); A.hair(self, self.fleece); return out

    def all(self, far=0):
        return self.parts + [(q, q.w, q.uv, q.shade) for q in self.fleece.pieces(far)]

    def export(self, folder):
        import dress, person
        from scipy.spatial import cKDTree
        lods = []; first = None
        for far, ratio in enumerate(self.art.LEVELS):
            now = []
            for p, w, uv, k in self.parts:
                if ratio < 1:
                    q = dress.Piece(p.name, p.v, p.f, p.mat, p.follow, uv); q = person.lighter(q, max(.05, ratio)) if len(p.f) > 40 else q; i = cKDTree(p.v).query(q.v)[1]; now.append((q, w[i], q.uv, k if np.isscalar(k) else k[i]))
                else:
                    now.append((p, w, uv, k))
            now += [(q, q.w, q.uv, q.shade) for q in self.fleece.pieces(far)]; ps = [x[0] for x in now]
            if first is None:
                shade = dress.occlusion(ps, 14, .16); first = (np.concatenate(shade), cKDTree(np.concatenate([p.v for p in ps])))
            else:
                shade = [first[0][first[1].query(p.v)[1]] for p in ps]
            sheets = {}
            for (p, w, uv, k), ao in zip(now, shade):
                person.pack(sheets, p, ao * k, w, uv if uv is not None else person.box_uv(p, 5.0))
            lods.append(sheets)
        bind = [(self.bones[n][0] * [1, -1, 1], *(self.bones[n][1] * [1, -1, 1])) for n in self.names]; person.write(self.art.NAME, folder, bind, lods)


def lids(at, r, out, up, mat="wetnose", wide=1.12, high=.60, low=.52, tilt=0.0, bone="Head", heavy=.16):
    """The rim of the eye: skin over the ball with an almond opening. `tilt` lifts the outer corner."""
    from dress import Piece, outward
    z = np.asarray(out, float); z = z / np.linalg.norm(z); u = np.asarray(up, float); u = u - z * (u @ z); u /= np.linalg.norm(u); s = np.cross(u, z); c, d = math.cos(tilt), math.sin(tilt); s, u = s * c + u * d, u * c - s * d; n = 32; at = np.asarray(at, float); v = []
    a = TAU * np.arange(n) / n; hole = (np.abs(np.cos(a) / wide) ** 1.5 + np.abs(np.sin(a) / np.where(np.sin(a) > 0, high, low)) ** 1.5) ** (-1 / 1.5)
    for t, k in ((0, .97), (0, 1.05), (.08, 1 + heavy * .8), (.25, 1 + heavy), (.55, 1 + heavy * .9), (1, 1 + heavy * .4)):
        q = hole + (1.75 - hole) * t; v.append(at + (np.cos(q)[:, None] * z + np.sin(q)[:, None] * (np.cos(a)[:, None] * s + np.sin(a)[:, None] * u)) * r * k)
    m = len(v); f = [[i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j] for i in range(m - 1) for j in range(n)]; return [(outward(Piece("lid", np.concatenate(v) / 100, f, mat), at / 100), bone, 1.0)]


def antler(line, radius, n, mat="antler", sides=10, bone="Head", rough=.05, seed=3, tip=1.0):
    """A bone or horn along a curve through a few points, a little uneven, pale at the tip."""
    from dress import Piece, Tailor, outward
    from scipy.interpolate import PchipInterpolator
    line = np.asarray(line, float); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; u = np.linspace(0, 1, n); p = PchipInterpolator(s / s[-1], line)(u); r = np.interp(u, np.linspace(0, 1, len(radius)), radius); rng = np.random.default_rng(seed); v, f = Tailor.tube(None, p / 100, r / 100, sides); q = v[:n * sides].reshape(n, sides, 3); c = p[:, None] / 100; k = 1 + rough * rng.normal(0, 1, (1, sides, 1)) + rough * .6 * rng.normal(0, 1, (n, sides, 1)); q = c + (q - c) * k; v[:n * sides] = q.reshape(-1, 3)
    uv = [np.array([[(j % sides if not (j % sides == 0 and max(x % sides for x in g) == sides - 1) else sides) / sides * .8, j // sides * s[-1] / n / 40] for j in g]) for g in f]; shade = np.r_[np.repeat(np.interp(u, [0, .5, .85, 1], [.62, .74, .9, tip]), sides), np.full(len(v) - n * sides, .7)]; return outward(Piece("horn", v, f, mat, "own", uv)), bone, shade[:len(v)]


def eye(at, r, out, mat, bone="Head", pupil=None, slot=(1.0, 1.0)):
    """An eyeball and, for eyes that are not black, a pupil. `out`: where it looks."""
    from dress import Piece, Tailor
    ball = lambda a, q, m, ax=None: Piece("eye", *(lambda x: (x[0] / 100, x[1]))(Tailor.ball(None, np.asarray(a, float), np.asarray(q, float), 20, 12, ax)), m); o = np.asarray(out, float); o = o / np.linalg.norm(o); made = [(ball(at, np.ones(3) * r, mat), bone, 1.0)]
    if pupil:
        z = o; x = np.array([0, 0, 1.0]); x = x - z * (x @ z); x /= np.linalg.norm(x); y = np.cross(z, x); made.append((ball(np.asarray(at) + o * r * .80, (pupil * r * slot[1], pupil * r * slot[0], r * .245), "horseeye", [x, y, z]), bone, 1.0))
    return made


def material(name, tex):
    """The preview surface with the shade of the points and the occlusion of the picture, as the game has them."""
    import show_parts, wardrobe
    b = show_parts.material(name, tex); n = b.node_tree; p = n.nodes["Principled BSDF"]
    if wardrobe.FABRIC[name][0] == "Glow":
        return b
    L = n.links.new; old = p.inputs["Base Color"].links[0].from_socket; a = n.nodes.new("ShaderNodeAttribute"); a.attribute_name = "shade"; r = n.nodes.new("ShaderNodeMapRange"); r.inputs[3].default_value = .30; L(a.outputs["Fac"], r.inputs[0]); m = n.nodes.new("ShaderNodeMix"); m.data_type = "RGBA"; m.blend_type = "MULTIPLY"; m.inputs[0].default_value = 1; L(old, m.inputs[6]); L(r.outputs[0], m.inputs[7]); L(m.outputs[2], p.inputs["Base Color"]); return b


if __name__ == "__main__":
    import sys, time
    import look, dress, person
    T = time.time(); id, out, step, tex = sys.argv[1], sys.argv[2], float(sys.argv[3]), sys.argv[4]; look.scene(); b = Beast(id, step); print("sculpted", round(time.time() - T, 1), "s", flush=True); A = b.art; b.build(tex, 2048 if step < .8 else 1024); print("dressed", round(time.time() - T, 1), "s", flush=True)
    if out.endswith(".png"):
        import bpy
        parts = b.all(); moments = {l.split()[0]: np.array(l.split()[1:], float).reshape(-1, 4, 3) for l in open(sys.argv[5])} if len(sys.argv) > 5 else {}; mats = {}; print("triangles", {k: sum(len(q) - 2 for p, *_ in parts for q in p.f if p.mat == k) for k in {p.mat for p, *_ in parts}}, flush=True)
        for name in sys.argv[6:] or ["rest"]:
            made = []; now = {n: (q[0] * [1, -1, 1], q[1:] * [1, -1, 1]) for n, q in zip(b.names, moments[name])} if name != "rest" else b.bones
            for p, w, uv, shade in parts:
                m = mats.get(p.mat) or material(p.mat, tex); mats[p.mat] = m; uv = uv if uv is not None else person.box_uv(p, 5.0); o = look.mesh(p.name, horse.pose(p.v, w, b.bones, now), p.f, m, np.concatenate([np.asarray(q) for q in uv])); made.append(o)
                a = o.data.color_attributes.new("shade", "FLOAT_COLOR", "POINT"); a.data.foreach_set("color", np.repeat(np.broadcast_to(np.asarray(shade, np.float32), len(p.v)), 4))
            if name == "rest":
                x, z, d = A.VIEW; look.shoot(out.replace(".png", "_rest.png"), views=[(90, 1.0), (35, 1.08), (215, 1.12), (0, 1.02)], at=(x, 0, z), dist=d, lens=95, size=(820, 820)); h = A.HEAD(A.NOSE * .45, 0) / 100; look.shoot(out.replace(".png", "_head.png"), views=[(90, 1.0), (30, 1.05), (-140, 1.25)], at=tuple(h), dist=A.CLOSE, lens=110, size=(760, 760)); look.shoot(out.replace(".png", "_tack.png"), views=[(90, 1.05), (150, 1.25), (20, 1.2)], at=(0, 0, A.MIDDLE[2] + .12), dist=3.9, lens=95, size=(760, 760))
            else:
                x, z, d = A.VIEW; look.shoot(out.replace(".png", f"_{name}.png"), views=[(90, 1.0), (35, 1.08), (215, 1.12)], at=(x, 0, z), dist=d, lens=95, size=(700, 700))
            for o in made:
                bpy.data.objects.remove(o)
        print(round(time.time() - T, 1), "s")
    else:
        b.export(out); print(round(time.time() - T, 1), "s")
