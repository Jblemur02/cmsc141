"""Sculpting with distance fields: soft bodies joined like clay, then turned into a mesh. Centimetres, X forward, Y to the left, Z up.

Every shape is a function of points that gives a distance: below zero is inside. Shapes only touch the part of the grid around them."""
import numpy as np
from scipy.interpolate import PchipInterpolator, CubicSpline
from scipy.spatial import cKDTree


def smin(a, b, k):
    h = np.maximum(k - np.abs(a - b), 0) / k
    return np.minimum(a, b) - h * h * k * .25


def smax(a, b, k):
    return -smin(-a, -b, k)


class Loft:
    """A tube with changing egg-shaped sections along a curve. Each row: x, y, z, half width, depth above, depth below, roundness above, roundness below.

    "Above" is the side the normal `up` points to: up for a trunk or a neck, forward for a leg."""

    def __init__(self, rows, up=(0, 0, 1), dense=240, straight=False):
        r = np.array([(*q, *(2.0,) * (8 - len(q))) for q in rows], float)
        s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(r[:, :3], axis=0), axis=1))]; u = np.linspace(0, s[-1], dense)
        self.c = (PchipInterpolator if straight else CubicSpline)(s, r[:, :3])(u); self.r = PchipInterpolator(s, r[:, 3:])(u)
        t = np.gradient(self.c, axis=0); self.t = t / np.linalg.norm(t, axis=1, keepdims=True); up = np.asarray(up, float); n = up - self.t * (self.t @ up)[:, None]; self.n = n / np.linalg.norm(n, axis=1, keepdims=True); self.b = np.cross(self.n, self.t)
        self.tree = cKDTree(self.c); m = self.r[:, :3].max() + 9; self.lo, self.hi = self.c.min(0) - m, self.c.max(0) + m

    def __call__(self, p):
        _, i = self.tree.query(p, workers=-1); o = p - self.c[i]; a = (o * self.t[i]).sum(1); o = o - self.t[i] * a[:, None]; w, up, dn, pu, pd = self.r[i].T
        y, z = np.abs((o * self.b[i]).sum(1)), (o * self.n[i]).sum(1); k = np.where(z > 0, pu, pd); d = np.where(z > 0, up, dn)
        q = np.power(np.power(y / w, k) + np.power(np.abs(z) / d, k), 1 / k); l = np.hypot(y, z); near = np.where(q > 1e-3, l * (1 - 1 / np.maximum(q, 1e-3)), -np.minimum(w, d)); near = np.maximum(near, -np.minimum(w, d))
        ends = np.where((i == 0) | (i == len(self.c) - 1), np.abs(a), 0); return np.where(ends > 0, np.hypot(np.maximum(near, 0), ends) + np.minimum(near, 0) * (ends < .5), near)


class Ball:
    """An ellipsoid. `turn` gives its own X and Z axes when it does not stand straight."""

    def __init__(self, at, radii, x=(1, 0, 0), z=(0, 0, 1)):
        self.at, self.r = np.asarray(at, float), np.asarray(radii, float) * np.ones(3); x = np.asarray(x, float); x = x / np.linalg.norm(x); z = np.asarray(z, float); z = z - x * (z @ x); z = z / np.linalg.norm(z); self.R = np.stack([x, np.cross(z, x), z]); m = self.r.max() + 9; self.lo, self.hi = self.at - m, self.at + m

    def __call__(self, p):
        q = (p - self.at) @ self.R.T; k = np.linalg.norm(q / self.r, axis=1); g = np.linalg.norm(q / self.r ** 2, axis=1); return np.where(g > 1e-6, k * (k - 1) / np.maximum(g, 1e-6), -self.r.min())


class Line:
    """A rod whose radius changes from end to end."""

    def __init__(self, pts, radii):
        self.p = np.asarray(pts, float); self.r = np.asarray(radii, float) * np.ones(len(self.p)); m = self.r.max() + 9; self.lo, self.hi = self.p.min(0) - m, self.p.max(0) + m

    def __call__(self, p):
        best = np.full(len(p), 1e9)
        for a, b, r, s in zip(self.p, self.p[1:], self.r, self.r[1:]):
            d = b - a; t = np.clip((p - a) @ d / max(d @ d, 1e-9), 0, 1); best = np.minimum(best, np.linalg.norm(p - a - t[:, None] * d, axis=1) - (r + (s - r) * t))
        return best


class Clay:
    """The left half of a body (y from 0 up) on a grid. The right half is its mirror image."""

    def __init__(self, lo, hi, step):
        self.step = step; self.ax = [np.arange(a, b + step, step) for a, b in zip(lo, hi)]; self.ax[1] = np.arange(-2, int(hi[1] / step) + 1) * step + step * .5; self.d = np.full([len(a) for a in self.ax], 60.0, np.float32)

    def box(self, s):
        return tuple(slice(max(0, np.searchsorted(a, l) - 1), min(len(a), np.searchsorted(a, h) + 1)) for a, l, h in zip(self.ax, s.lo, s.hi))

    def at(self, b):
        g = np.meshgrid(*[a[i] for a, i in zip(self.ax, b)], indexing="ij"); return np.stack([x.ravel() for x in g], 1), g[0].shape

    def add(self, s, k=4.0):
        b = self.box(s); p, n = self.at(b); self.d[b] = smin(self.d[b], s(p).reshape(n), k); return self

    def cut(self, s, k=2.0):
        b = self.box(s); p, n = self.at(b); self.d[b] = smax(self.d[b], -s(p).reshape(n), k); return self

    def groove(self, s, depth, wide):
        """Presses the surface in near a shape without cutting it open."""
        b = self.box(s); p, n = self.at(b); self.d[b] += depth * np.exp(-(np.maximum(s(p), 0) / wide) ** 2).reshape(n); return self

    def soften(self, cm):
        """Rounds everything off by about `cm`."""
        from scipy.ndimage import gaussian_filter
        self.d[:, 1] = self.d[:, 2]; self.d[:, 0] = self.d[:, 3]; self.d = gaussian_filter(self.d, cm / self.step, mode="nearest"); return self

    def value(self, p):
        from scipy.ndimage import map_coordinates
        q = np.array(p, float); q[:, 1] = np.abs(q[:, 1]); return map_coordinates(self.d, [(q[:, i] - self.ax[i][0]) / self.step for i in range(3)], order=1, mode="nearest")

    def mesh(self):
        """Surface nets: one point in every cell the surface passes through, in the middle of its crossings. Returns points and outward quads."""
        half = self.d[:, 2:]; return nets(np.concatenate([half[:, ::-1], half], 1), np.array([self.ax[0][0], -(half.shape[1] - .5) * self.step, self.ax[2][0]]), self.step)


def nets(d, o, step):
    """The surface of a grid of distances whose first point is `o`. Returns points and outward quads."""
    s = d < 0
    c = np.zeros([n - 1 for n in d.shape], np.int8)
    for i in (0, 1):
        for j in (0, 1):
            for k in (0, 1):
                c += s[i:d.shape[0] - 1 + i, j:d.shape[1] - 1 + j, k:d.shape[2] - 1 + k]
    cell = np.argwhere((c > 0) & (c < 8)); ids = np.full(c.shape, -1); ids[tuple(cell.T)] = np.arange(len(cell)); total, n = np.zeros((len(cell), 3)), np.zeros(len(cell)); corner = np.array([(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)])
    for a in range(8):
        for x in range(3):
            b = corner[a].copy()
            if b[x]:
                continue
            b[x] = 1; p, q = cell + corner[a], cell + b; dp, dq = d[tuple(p.T)], d[tuple(q.T)]; m = (dp < 0) != (dq < 0); t = np.where(m, dp / np.where(m, dp - dq, 1), 0); e = corner[a] + 0.0; pos = np.repeat(e[None], len(cell), 0); pos[:, x] = t; total[m] += pos[m]; n[m] += 1
    v = o + (cell + total / n[:, None]) * step; faces = []
    for x in range(3):
        y, z = (x + 1) % 3, (x + 2) % 3; i = [slice(None)] * 3; j = [slice(None)] * 3; i[x], j[x] = slice(0, -1), slice(1, None); m = s[tuple(i)] != s[tuple(j)]; e = np.argwhere(m); e = e[(e[:, y] > 0) & (e[:, z] > 0) & (e[:, y] < d.shape[y] - 1) & (e[:, z] < d.shape[z] - 1)]
        q = []
        for dy, dz in ((1, 1), (0, 1), (0, 0), (1, 0)):
            w = e.copy(); w[:, y] -= dy; w[:, z] -= dz; q.append(ids[tuple(w.T)])
        q = np.stack(q, 1); inside = s[tuple(e.T)]; q[~inside] = q[~inside][:, ::-1]; faces.append(q)
    return v, np.concatenate(faces)


def relax(v, f, times=2, k=.5, pin=None):
    """Evens out a mesh without shrinking it much."""
    n = len(v); e = np.concatenate([f[:, [i, (i + 1) % f.shape[1]]] for i in range(f.shape[1])]); a, b = np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]]; c = np.bincount(a, minlength=n)[:, None]; v = v.copy()
    for _ in range(times):
        for s in (k, -k * 1.04):
            m = np.stack([np.bincount(a, v[b, i], n) for i in range(3)], 1) / np.maximum(c, 1); v += (m - v) * s
    return v
