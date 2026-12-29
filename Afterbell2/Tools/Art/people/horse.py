"""Sable: a horse sculpted around the skeleton of the rules (horse_rest.txt, written by `tool_horse horse_rest.txt rest`).

Sculpted in centimetres, X forward, Y to her left, Z up. The numbers are where a real warmblood of 1.65 m has its bones and muscles."""
import math
import os
import numpy as np
from sculpt import Ball, Clay, Line, Loft, relax

HERE = os.path.dirname(os.path.abspath(__file__)); TAU = 2 * math.pi


def rest():
    """Standing frames: name -> (position, three axes as rows), Y to the left."""
    out = {}
    for l in open(os.path.join(HERE, "horse_rest.txt")):
        n, *q = l.split(); q = np.array(q, float).reshape(4, 3); out[n] = (q[0] * [1, -1, 1], q[1:] * [1, -1, 1])
    return out


# The head's own axes: along it from the poll to the muzzle, and out of the forehead.
POLL, ALONG = np.array([90.0, 0, 199.0]), np.array([.690, 0, -.724]); OUT = np.array([.724, 0, .690])


def face(s, up, y=0.0):
    return POLL + ALONG * s + OUT * up + np.array([0, y, 0])


def trunk(c):
    c.add(Loft([(-95, 0, 131, 9, 11, 14), (-88, 0, 130, 15, 18, 22), (-76, 0, 130, 20, 26, 26), (-60, 0, 130, 23.5, 33, 28), (-44, 0, 128, 25, 35, 28), (-26, 0, 126, 26, 33, 32), (-6, 0, 123, 27.5, 32.5, 35.5), (14, 0, 122, 26, 35.5, 36.5, 1.8, 2.1), (30, 0, 123, 21.5, 42, 36, 1.55, 2.1),
                (45, 0, 122, 18.5, 38, 31, 1.7, 2), (57, 0, 118, 14.5, 24, 22), (64, 0, 115, 9, 14, 14)]), 1)
    c.add(Loft([(38, 0, 134, 14.5, 30, 28), (50, 0, 143, 12.6, 29, 25, 1.7, 2), (62, 0, 157, 10.6, 31, 19.5, 1.7, 2), (73, 0, 172, 9.2, 29.5, 15.5, 1.7, 2), (82, 0, 186, 8.0, 23.5, 12.5, 1.8, 2), (89, 0, 197, 7.0, 14.5, 10, 2, 2)], (-.8, 0, .6)), 9)
    c.add(Line([(-84, 0, 149), (-92, 0, 146), (-98, 0, 137), (-99.5, 0, 127)], [5.2, 4.4, 3.4, 2.4]), 5)
    c.add(Ball((82, 0, 203), (9, 6.2, 7), (.8, 0, .3)), 7)
    # croup and loin muscles either side of the spine
    c.add(Ball((-60, 10, 147), (27, 13, 15), (1, .08, .06)), 9).add(Ball((-20, 8, 148), (34, 9, 9), (1, 0, -.06)), 10).add(Ball((-46, 20.5, 146), (8, 5.5, 7)), 8)
    # neck: splenius above, brachiocephalicus along the side, and the windpipe below
    c.add(Loft([(44, 9, 150, 5, 9, 9), (58, 7.5, 166, 4, 8, 8), (72, 5.8, 184, 3, 6, 6), (82, 5.0, 196, 2.8, 5, 5)], (-.8, 0, .6)), 7)
    c.add(Loft([(62, 13, 120, 5.5, 8, 8), (68, 9.5, 137, 4.2, 6.5, 6), (77, 7.4, 155, 3.4, 5, 5), (86, 6.2, 172, 3, 4.2, 4), (92, 5.8, 184, 2.4, 3.4, 3.4)], (-.8, 0, .6)), 5)
    c.groove(Line([(93, 6.6, 178), (85, 7.2, 163), (76, 8.2, 146), (69, 9.5, 130)], .6), 1.0, 1.5)
    # breast
    c.add(Ball((57, 8, 108), (9.5, 8.5, 17), (1, .25, .1)), 9).groove(Line([(71, 0, 120), (69, 0, 98), (58, 0, 86)], .4), 1.0, 2.4)


def fore(c):
    c.add(Ball((41, 13.5, 131), (28, 7, 11), (36, 8, -41)), 8).add(Ball((29, 15.5, 126), (22, 6.5, 10), (22, 6, -34)), 7)
    c.add(Ball((32, 18.5, 106), (17, 7, 11), (20, 3, -26)), 6).add(Ball((41, 20, 97), (6, 4.5, 11), (0, 0, 1), (1, 0, 0)), 5)
    c.add(Ball((61, 16.5, 112), (6.5, 6.5, 8.5)), 5).add(Ball((53, 18.5, 102), (10, 6, 7), (20, 0, 20)), 5)
    c.add(Loft([(43, 16, 108, 7.5, 12, 11), (42, 17, 97, 7.6, 11.5, 10), (42, 16.9, 85, 7.0, 9, 8.6), (43, 16.5, 74, 5.8, 7.0, 6.8), (43.8, 16.1, 64, 4.7, 5.2, 5.2), (44, 15.9, 57.5, 4.5, 4.7, 4.9), (44.2, 15.6, 51, 4.9, 4.9, 5.4, 2.4, 2.2), (43.8, 15.4, 45.5, 4.2, 4.0, 4.6, 2.3, 2), (43.2, 15.1, 40, 3.0, 2.8, 4.5, 2, 2.2), (43, 14.7, 31, 2.75, 2.5, 4.5, 2, 2.4),
                (43, 14.3, 25.5, 3.2, 3.0, 5.0, 2, 2.2), (43.4, 14.0, 21.5, 3.7, 3.6, 5.2), (45.6, 14, 17.2, 3.1, 3.1, 3.8), (48.4, 14, 13, 3.3, 3.3, 3.7), (51, 14, 9.5, 4.4, 4.2, 4.6), (52, 14, 7, 4.6, 4.4, 4.6)], (1, 0, 0)), 4)
    c.add(Ball((48.5, 18.6, 86), (15, 3.6, 4.4), (0.05, 0, 1), (1, 0, 0)), 3).add(Ball((38, 20, 87), (12, 3.2, 4), (0.0, 0, 1), (1, 0, 0)), 3)
    c.add(Ball((39.3, 15.6, 53.5), (2.6, 2.6, 4)), 2.5).add(Line([(38.6, 15.4, 47), (38.6, 14.8, 28)], [1.7, 1.8]), 1.6)
    for y in (19.4, 12.0):
        c.groove(Line([(41, y, 44), (40.8, y - .7, 28)], .3), .6, 1.0)
    c.groove(Line([(43.5, 21.7, 94), (43.5, 20.5, 70)], .3), .7, 1.2).groove(Line([(24, 21, 132), (17, 25, 116), (20, 25, 100)], .4), 1.1, 2.4)


def hind(c):
    c.add(Loft([(-63, 11, 142, 12, 16, 22), (-62, 14, 124, 12.5, 21, 29), (-59, 16, 108, 11.8, 19, 28), (-56.5, 17.5, 96, 9.8, 16, 20.5), (-57, 18.2, 85, 7.8, 13, 13), (-61.5, 18, 75, 6.3, 8.6, 8.6), (-66.5, 17.4, 67, 4.9, 6.2, 6.2), (-70.8, 16.9, 60, 4.5, 5.4, 6.2, 2.2, 2.2), (-72, 16.6, 53, 4.3, 4.8, 5.4, 2.2, 2.2),
                (-72, 16.0, 45, 3.3, 3.2, 5.0, 2, 2.4), (-71.2, 15.2, 34, 3.0, 2.8, 4.8, 2, 2.4), (-70.4, 14.5, 26.5, 3.4, 3.2, 5.2, 2, 2.2), (-69.6, 14, 22.5, 3.9, 3.8, 5.2), (-67.2, 14, 17.8, 3.2, 3.2, 3.9), (-64, 14, 13.2, 3.4, 3.4, 3.8), (-61, 14, 9.5, 4.5, 4.3, 4.6), (-60, 14, 7, 4.7, 4.5, 4.6)], (1, 0, 0)), 5)
    c.add(Ball((-81, 12.5, 121), (8, 8.5, 27), (1, 0, .16)), 7).add(Ball((-66, 19.5, 116), (13, 6.5, 24), (1, 0, .3)), 8).add(Ball((-45, 19, 104), (8, 7, 18), (1, 0, -.35)), 7).add(Ball((-42.5, 19.5, 91), (5.2, 5.4, 6)), 5)
    c.add(Ball((-58, 22.2, 80), (13, 3.4, 5), (.34, 0, 1), (1, 0, 0)), 4)
    # the hamstring and the point of the hock stand clear of the shin
    c.add(Line([(-73, 17, 88), (-78, 17, 74), (-80.6, 16.8, 65.5), (-79, 16.6, 60)], [3.2, 2.2, 2.5, 2.8]), 2.2).add(Loft([(-68, 17.2, 86, 3.0, 6, 5), (-71, 17, 76, 2.0, 7, 5), (-74, 16.8, 66, 1.9, 5, 4), (-75, 16.6, 60, 2.6, 4, 3)], (1, 0, 0)), 3).add(Line([(-78.5, 16.6, 60), (-76.3, 16.1, 46), (-75.4, 15, 28)], [2.0, 1.8, 1.9]), 1.8)
    for y in (22, 12.5):
        c.groove(Line([(-70, y, 80), (-74.6, y - .8, 69), (-75.6, y - 1.2, 63)], .5), 1.7, 2.0)
    for y in (19.8, 12.3):
        c.groove(Line([(-74, y, 46), (-73, y - .8, 28)], .3), .6, 1.0)
    c.groove(Line([(-72, 25, 138), (-75, 25, 112), (-69, 23.5, 92)], .5), 1.3, 2.4).groove(Line([(-89, 5, 128), (-84, 7, 96)], .6), 1.6, 3).groove(Line([(-38, 23, 118), (-36, 23, 106), (-35, 20, 96)], .8), .9, 3.4)
    c.groove(Line([(-104, 0, 112), (-96, 0, 100), (-84, 0, 88)], .8), 2.6, 3.2)


def head(c):
    q = lambda s, y, up, w, a, b, pu=2.0, pd=2.0: (*face(s, up, y), w, a, b, pu, pd)
    c.add(Loft([q(-2, 0, 0, 5.2, 5, 7), q(5, 0, 0, 7.2, 7.2, 11), q(13, 0, 0, 8.7, 8.0, 14.5, 2.4, 2), q(20, 0, 0, 8.6, 7.8, 15, 2.6, 2), q(28, 0, 0, 7.0, 7.0, 12, 2.6, 2), q(36, 0, 0, 5.4, 6.2, 9, 2.5, 2), q(45, 0, 0, 4.7, 5.6, 7.0, 2.3, 2), q(53, 0, 0, 5.0, 5.2, 6.4, 2.2, 2.1), q(59, 0, 0, 4.6, 3.8, 5.4), q(62, 0, -.6, 3.0, 2.2, 3.4)], OUT), 5)
    c.add(Ball(face(15, -6.5, 5.2), (10.5, 3.6, 9), ALONG, OUT), 3.5)  # cheek
    c.add(Ball(face(13.5, 4.8, 7.2), (5.5, 2.6, 2.4), ALONG, OUT), 2.6)  # brow
    c.add(Line([face(19.5, .2, 8.6), face(27, -1.2, 7.4), face(34, -1.8, 5.6)], [1.5, 1.2, .8]), 2.0)  # the ridge below the eye
    c.add(Ball(face(53.5, 2.2, 3.7), (5.2, 2.5, 3.0), ALONG, OUT), 2.5).add(Ball(face(54, -6.6), (4.6, 3.3, 2.4), ALONG, OUT), 2.2)
    c.groove(Line([face(22, 3.6, 7.8), face(33, 2.2, 5.9), face(44, 1.6, 4.9)], .4), .9, 1.7).groove(Ball(face(8.5, 5.4, 6.2), (2.2, 1.6, 1.6)), 1.2, 1.6)
    c.groove(Line([face(-1, -8.5, 6), face(5, -13, 7), face(13, -17.5, 5)], .5), 1.0, 2.4)
    # socket, lids, nostril, mouth
    c.cut(Ball(face(16.6, 2.0, 8.5), (3.3, 2.2, 2.4), ALONG, OUT), 1.2)
    c.add(Line([face(13.4, 2.0, 8.7), face(15, 3.9, 8.5), face(17.4, 4.1, 8.5), face(19.8, 2.5, 8.5)], [.5, .75, .75, .45]), .9).add(Line([face(13.4, 1.8, 8.7), face(15.4, .1, 8.9), face(18, .1, 8.9), face(19.8, 2.2, 8.5)], [.45, .6, .6, .4]), .9)
    c.cut(Ball(face(55.5, 2.5, 5.4), (3.0, 2.4, 1.6), ALONG + OUT * .45, OUT), .8).cut(Ball(face(53.6, 3.6, 4.8), (2.2, 1.6, 1.0), ALONG + OUT * .9, OUT), .7)
    c.add(Line([face(52, 2.4, 5.8), face(53.4, .7, 6.0), face(56, .5, 5.7), face(58, 2.2, 4.8)], [.5, .6, .6, .5]), 1.0)
    c.cut(Line([face(62.5, -2.8, 0), face(60.5, -2.9, 2.6), face(56, -3.2, 4.8), face(50.5, -3.3, 5.3)], [.35, .35, .3, .2]), .7)


def eyes():
    """Eyeballs, a little proud of the lids."""
    return [(face(16.8, 2.0, s * 6.0), (3.25, 3.0, 2.9)) for s in (1, -1)]


def ear(side, n=22, m=22):
    """A pointed cup, pricked forward and a little outward. Returns points and quads, inside included."""
    o = np.array([85.5, side * 4.3, 204.5]); up = np.array([.16, side * .20, .97]); up /= np.linalg.norm(up); fwd = np.array([.80, side * .60, 0]); fwd -= up * (fwd @ up); fwd /= np.linalg.norm(fwd); out = np.cross(up, fwd); rows = []
    for shell in (0, 1):
        for i in range(n) if not shell else range(n - 1, -1, -1):
            u = i / (n - 1); w = 3.5 * (.62 + .75 * math.sin(math.pi * min(1, u * 1.02) ** .82)) * (1 - u ** 3.2) + .12; gap = np.interp(u, [0, .12, .3, 1], [.12, .45, 1.10, 1.0]); r = w * (1 - .13 * shell); lean = up * 15.5 * u + fwd * (1.6 * math.sin(u * 2.6) - 1.2 * u) - out * 0
            for j in range(m):
                a = gap + (TAU - 2 * gap) * j / (m - 1); rows.append(o + lean + fwd * (math.cos(a) * r * .80) + out * (math.sin(a) * r) - up * (.5 * shell))
    v = np.array(rows); k = 2 * n; f = [[i * m + j, i * m + j + 1, (i + 1) * m + j + 1, (i + 1) * m + j] for i in range(k - 1) for j in range(m - 1)]
    for j in (0, m - 1):  # the rims
        f += [q if j else q[::-1] for q in ([i * m + j, (i + 1) * m + j, (k - 2 - i) * m + j, (k - 1 - i) * m + j] for i in range(n - 1))]
    f = np.array(f); c = v[f].mean(1); nrm = np.cross(v[f[:, 2]] - v[f[:, 0]], v[f[:, 3]] - v[f[:, 1]]); half = (n - 1) * (m - 1); back = (nrm[:half] * (c[:half] - (o + up * 7))).sum() < 0; return v, f[:, ::-1] if back else f


def hoof(x, side, n=40):
    """The horn: steep at the heel, longer in front, with a flat sole. x is where the coffin bone stands."""
    prof = [(8.9, .93, .0), (8.4, 1.0, .1), (7.2, 1.035, .9), (4.5, 1.10, 2.6), (2.0, 1.17, 4.0), (.6, 1.20, 4.9), (.0, 1.17, 4.95)]; v = []
    for z, k, fwd in prof:
        a = TAU * np.arange(n) / n; c, s = np.cos(a), np.sin(a); L = np.where(c > 0, 5.0, 4.9 - 1.0 * (np.abs(s) < .35)); sink = np.where(c < 0, -c, 0) * np.clip(z - 6, 0, 3) * .8
        v.append(np.stack([x - .6 + fwd * (.55 + .45 * np.clip(c, -1, 1)) + c * L * k, side * 14 + s * 5.0 * k, z - sink], 1))
    v = np.concatenate(v + [[[x + 1.5, side * 14, .35]]]); f = [[i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n] for i in range(len(prof) - 1) for j in range(n)]; e = len(v) - 1; return v, f, [[(len(prof) - 1) * n + j, e, (len(prof) - 1) * n + (j + 1) % n] for j in range(n)]


def body(step=.6, who=None):
    c = Clay((-108, 0, 4), (142, 36, 214), step); trunk(c); fore(c); hind(c); c.soften(1.1); head(c); return c.soften(.45)


# ---- what she wears ----

class Shape:
    """The finished body as a thing to lay tack and hair on. Metres."""

    def __init__(self, clay, v, f):
        from mathutils.bvhtree import BVHTree
        self.clay, self.v, self.f = clay, v, f; self.tree = BVHTree.FromPolygons([tuple(p) for p in v], [tuple(map(int, q)) for q in f])

    def ray(self, o, d):
        """The outermost surface along `d` from `o`."""
        from mathutils import Vector
        d = np.asarray(d, float); d = d / np.linalg.norm(d); o = np.asarray(o, float); h = self.tree.ray_cast(Vector(o + d * .9), Vector(-d), .9); return (np.array(h[0]), np.array(h[1])) if h[0] is not None else (o, d)

    def section(self, x, side, lift, n=90, z=1.24):
        """From the spine down one side at `x`: points a little above the coat, with the length walked."""
        p = []
        for a in np.linspace(0, math.radians(150), n):
            q, m = self.ray((x, 0, z), (0, side * math.sin(a), math.cos(a))); p.append(q + np.array([0, side * math.sin(a), math.cos(a)]) * lift)
        p = np.array(p); from scipy.ndimage import gaussian_filter1d; p = gaussian_filter1d(p, 1.5, axis=0, mode="nearest"); return p, np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]


def sheet(name, v, n, m, thick, mat, follow, centre, uv=None):
    """A cloth or a piece of leather with some thickness from a grid of n by m points."""
    from dress import Piece, normals
    v = np.asarray(v, float).reshape(-1, 3); f = [[i * m + j, i * m + j + 1, (i + 1) * m + j + 1, (i + 1) * m + j] for i in range(n - 1) for j in range(m - 1)]; q = normals(v, f)
    if (q * (v - centre)).sum() < 0:
        f = [x[::-1] for x in f]; q = -q
    k = len(v); b = [[i + k for i in x[::-1]] for x in f]; edge = [i * m for i in range(n)] + [(n - 1) * m + j for j in range(1, m)] + [i * m + m - 1 for i in range(n - 2, -1, -1)] + [j for j in range(m - 2, 0, -1)]
    rim = [[a, c, c + k, a + k] for a, c in zip(edge, edge[1:] + edge[:1])]; p = Piece(name, np.vstack([v + q * thick * .5, v - q * thick * .5]), f + b + rim, mat, follow); t = normals(p.v[edge], [list(range(len(edge)))]) if False else None
    r = rim[len(rim) // 3]; c = p.v[r].mean(0); nn = np.cross(p.v[r[2]] - p.v[r[0]], p.v[r[3]] - p.v[r[1]]); mid = p.v[:k].mean(0)
    if nn @ (c - mid) < 0:
        p.f = f + b + [x[::-1] for x in rim]
    if uv is not None:
        u = np.asarray(uv, float).reshape(-1, 2); u = np.vstack([u, u]); p.uv = [u[x] for x in p.f]
    return p


def ring(t, name, at, r, wire, axis, mat, follow, n=28, squash=1.0):
    from dress import Piece, outward
    z = np.asarray(axis, float); z = z / np.linalg.norm(z); x = np.cross(z, [0.1, .3, 1]); x /= np.linalg.norm(x); y = np.cross(z, x); a = TAU * np.arange(n) / n; v, f = [], []
    for i in range(n):
        o = x * math.cos(a[i]) + y * math.sin(a[i]) * squash
        for j in range(8):
            b = TAU * j / 8; v.append(np.asarray(at) + o * (r + wire * math.cos(b)) + z * wire * math.sin(b))
    f = [[i * 8 + j, ((i + 1) % n) * 8 + j, ((i + 1) % n) * 8 + (j + 1) % 8, i * 8 + (j + 1) % 8] for i in range(n) for j in range(8)]; p = Piece(name, v, f, mat, follow); c = p.v[f[0]].mean(0); q = np.cross(p.v[f[0][2]] - p.v[f[0][0]], p.v[f[0][3]] - p.v[f[0][1]]); core = np.asarray(at) + (x * math.cos(a[0]) + (y * math.sin(a[0])) * squash) * r * .98
    if q @ (c - core) < 0:
        p.f = [k[::-1] for k in p.f]
    return p


def tack(S):
    """Saddle, cloth, girth, breast strap, stirrups and bridle."""
    import dress
    from dress import Piece, join, outward
    from fittings import lay
    t = object.__new__(dress.Tailor); out = []; mid = np.array([0, 0, 1.24]); rng = np.random.default_rng(4); add = out.append
    # the cloth: longer behind, with round corners
    xs = np.linspace(-.40, .335, 44); m = 34; hem = lambda x: .70 - .20 * max(0, (-.27 - x) / .13) ** 2.2 - .16 * max(0, (x - .24) / .095) ** 2.2 + .012 * math.sin(x * 31)
    for side in (1, -1):
        v, uv, low = [], [], []
        for x in xs:
            p, s = S.section(x, side, .012); L = hem(x); at = np.linspace(0, L, m); q = np.stack([np.interp(at, s, p[:, k]) for k in range(3)], 1); flap = np.clip((at - .42) / .3, 0, 1) ** 2; q[:, 1] += side * flap * (.006 + .006 * math.sin(x * 40)); v.append(q); uv.append(np.stack([np.full(m, x * 2.5), (L - at) * 2.5], 1)); low.append(q[-1])
        add(sheet("cloth", v, len(xs), m, .007, "blanket", "coat", mid, uv)); low = np.array(low); parts = []
        for i in range(118):  # fringe
            u = (i + .5) / 118 * (len(xs) - 1); k = int(u); p = low[k] * (1 - u + k) + low[min(k + 1, len(xs) - 1)] * (u - k); L = .050 + .012 * rng.random(); parts.append(t.tube([p + [0, 0, .004], p + [rng.normal(0, .002), side * .003, -L * .5], p + [rng.normal(0, .004), side * .004, -L]], np.array([.0030, .0034, .0016]), 4))
        add(join("fringe", parts, "tan", "coat")); e = [q[0 if i else 0] for i, q in enumerate([low])]
        p, s = S.section(-.27, side, .020); c = np.array([np.interp(.44, s, p[:, k]) for k in range(3)]); d = S.ray((-.27, 0, 1.24), c - [-.27, 0, 1.24])[1]; add(ring(t, "disc", c + d * .006, .040, .0055, d, "bronze", "coat")); add(outward(Piece("disc", *t.ball(c + d * .002, (.036, .036, .008), 24, 8, [*frame(d)]), "bronze", "coat")))
        add(outward(Piece("disc", *t.ball(c + d * .010, (.012, .012, .010), 14, 8, [*frame(d)]), "bronze", "coat")))
    # the tree of the saddle: pommel in front, a deep seat, a higher cantle behind
    zc = lambda x: np.interp(x, [-.255, -.235, -.19, -.12, -.02, .07, .15, .205, .245, .262], [1.690, 1.735, 1.722, 1.664, 1.628, 1.634, 1.672, 1.722, 1.728, 1.690]); wide = lambda x: np.interp(x, [-.255, -.19, -.08, .03, .14, .22, .262], [.150, .185, .165, .140, .135, .128, .100]); xs = np.linspace(-.255, .262, 40); m = 33; v = []
    from scipy.ndimage import gaussian_filter1d
    top, w = gaussian_filter1d(np.array([zc(x) for x in xs]), 1.0, mode="nearest"), gaussian_filter1d(np.array([wide(x) for x in xs]), 2.0, mode="nearest")
    for x, z, y in zip(xs, top, w):
        base = S.section(x, 1, .018)[0]; a = np.linspace(-1, 1, m) * math.pi / 2; b = np.interp(y, base[:40, 1], base[:40, 2]) - .004; v.append(np.stack([np.full(m, x), np.sign(a) * np.abs(np.sin(a)) ** .82 * y, b + (z - b) * np.maximum(np.cos(a), 0) ** .62], 1))
    add(sheet("seat", v, len(xs), m, .012, "saddle", "Loin", np.array([0, 0, 1.45]))); v = np.array(v)
    for i, r in ((0, .0095), (-1, .0095)):
        add(outward(Piece("roll", *t.tube(v[i], r, 10), "tack", "Loin")))
    for i in (1, -2):
        for j in range(3, m - 3, 2):
            q = v[i][j]; add(Piece("nail", *t.ball(q + (q - [q[0], 0, 1.52]) / np.linalg.norm(q - [q[0], 0, 1.52]) * .008, (.0045, .0045, .0045), 8, 6), "bronze", "Loin"))
    add(outward(Piece("horn", *t.ball((.262, 0, 1.742), (.020, .024, .022), 18, 12), "bronze", "Loin")))
    for side in (1, -1):
        xs2 = np.linspace(-.115, .235, 24); m2 = 22; v2 = []; drop = lambda x: .615 - 1.5 * max(0, abs(x - .07) - .09) ** 1.5 * 3.2
        for x in xs2:
            p, s = S.section(x, side, .026); a0 = np.interp(wide(x) * .93, np.abs(p[:40, 1]), s[:40]); at = np.linspace(a0, max(a0 + .05, drop(x)), m2); v2.append(np.stack([np.interp(at, s, p[:, k]) for k in range(3)], 1))
        v2 = np.array(v2); add(sheet("flap", v2, 24, m2, .007, "saddle", "coat", mid)); edge = np.vstack([v2[0, 2:], v2[1:-1, -1], v2[-1, ::-1][:-2]]); add(outward(Piece("welt", *t.tube(edge, .0045, 6), "tack", "coat"))); add(outward(Piece("stitch", *t.tube(np.vstack([v2[2, 4:-2], v2[3:-3, -3], v2[-3, ::-1][2:-4]]) + [0, side * .0045, 0], .0014, 4), "tan", "coat")))
    # girth, breast strap, crupper
    a = np.linspace(math.radians(96), math.radians(264), 60); g = [S.ray((.13, 0, 1.24), (0, math.sin(q), math.cos(q)))[0] for q in a]; add(lay("girth", g, S.tree, .085, "tack", "coat", .006, .003, away=mid)); add(lay("girth", g, S.tree, .030, "tan", "coat", .003, .009, away=mid))
    side = lambda x, y, z: np.array([x, y, z]); front = [side(.24, .24, 1.36), side(.36, .23, 1.30), side(.50, .22, 1.235), side(.62, .17, 1.20), side(.70, .07, 1.185)]; line = front + [side(.705, 0, 1.18)] + [p * [1, -1, 1] for p in front[::-1]]; line = [np.array(S.tree.find_nearest(V(p))[0]) for p in line]
    add(lay("breast", line, S.tree, .036, "tack", "coat", .006, .004, away=np.array([.4, 0, 1.25])));
    for p in (*front[1:4], *(q * [1, -1, 1] for q in front[1:4])):
        h = S.tree.find_nearest(V(p)); n = np.array(h[1]); n = n if n @ (p - [.4, 0, 1.25]) > 0 else -n; add(outward(Piece("boss", *t.ball(np.array(h[0]) + n * .011, (.014, .014, .006), 14, 8, [*frame(n)]), "bronze", "coat")))
    h = S.tree.find_nearest(V((.72, 0, 1.18))); p = np.array(h[0]) + [.014, 0, -.010]; add(ring(t, "ring", p, .020, .0040, (1, 0, .2), "bronze", "coat")); parts = []
    for i in range(26):
        b = TAU * i / 26; r = .006 + .007 * (i % 2); L = .15 + .02 * rng.random(); parts.append(t.tube([p + [math.cos(b) * r * k, math.sin(b) * r * k, -.022 - L * u] for u, k in ((0, .4), (.15, 1.2), (.55, 1.6), (1, 2.0))], np.array([.0035, .0045, .0040, .0018]), 4))
    add(join("tassel", parts, "maroon", "coat")); add(outward(Piece("bead", *t.ball(p - [0, 0, .026], (.013, .013, .014), 14, 10), "bronze", "coat")))
    for y in (1, -1):
        l = [side(-.25, y * .10, 1.63), side(-.45, y * .07, 1.65), side(-.65, y * .05, 1.63), side(-.83, y * .045, 1.52), side(-.925, y * .046, 1.43)]; add(lay("crupper", [np.array(S.tree.find_nearest(V(q))[0]) for q in l], S.tree, .022, "tack", "coat", .005, .004, away=mid))
    # stirrups hang from straps under the rider's legs
    for y in (1, -1):
        foot = np.array([.14, y * .34, .905]); hang = foot + [0, 0, .150]; p, s = S.section(.09, y, .036); walk = [np.array([np.interp(q, s, p[:, k]) for k in range(3)]) + [.012 * q, 0, 0] for q in np.linspace(.10, .40, 9)]; knee = walk[-1]
        q = t.strip("leather", walk + [knee * .6 + hang * .4 + [0, y * .008, 0], knee * .25 + hang * .75 + [0, y * .004, 0], hang], (1, 0, 0), .028, "tack", thick=.005); q.follow = "Loin"; add(q)
        b = np.linspace(-.12, math.pi + .12, 26); arch = np.stack([np.full(26, foot[0]), foot[1] + .066 * np.cos(b), foot[2] + .010 + .125 * np.maximum(np.sin(b), -.08) ** 1.0 if False else foot[2] + .010 + .125 * np.sin(b).clip(-.05)], 1); add(outward(Piece("iron", *t.tube(arch, .0058, 8), "bronze", "Loin"))); add(outward(t.box("tread", foot + [0, 0, .003], np.array([.030, .068, .0055]), np.eye(3), "bronze", "Loin", .4))); add(ring(t, "eye", hang + [0, 0, -.008], .015, .0045, (0, 1, 0), "bronze", "Loin"))
    # bridle
    H = lambda s, up, y: np.array(S.tree.find_nearest(V(face(s, up, y) / 100))[0]); core = face(24, -4) / 100
    def loop(name, pts, wide, mat="tack"):
        add(lay(name, [H(*p) for p in pts], S.tree, wide, mat, "Head", .005, .003, away=core))
    for y in (1, -1):
        loop("cheek", [(1.5, 6, 0), (2.5, 6, y * 4), (6, 3, y * 8), (12, -1.5, y * 9), (22, -3, y * 9.5), (34, -3.5, y * 8), (45, -3.6, y * 6), (52, -3.6, y * 6)], .020)
        bit = face(56, -3.6, y * 6.4) / 100; add(ring(t, "bit", bit, .030, .0040, (0, 1, 0), "bronze", "Head")); q = H(8.8, 2.2, y * 9); n = np.array([0, y, 0.1]); add(outward(Piece("rosette", *t.ball(q + n * .008, (.017, .017, .007), 16, 8, [*frame(n)]), "bronze", "Head")))
    loop("brow", [(7.5, 1.5, 9), (7.5, 5, 7.5), (8, 8, 4), (8.3, 8.8, 0), (8, 8, -4), (7.5, 5, -7.5), (7.5, 1.5, -9)], .020); loop("nose", [(37.5, -9, 0), (37.5, -7, 5), (37, -3.4, 7), (37, 1, 6.5), (37, 5, 4), (37, 6.4, 0), (37, 5, -4), (37, 1, -6.5), (37, -3.4, -7), (37.5, -7, -5), (37.5, -9, 0)], .022)
    loop("forehead", [(9, 8.8, 0), (16, 8.4, 0), (24, 7.6, 0), (31, 6.8, 0), (37, 6.4, 0)], .013); q = H(15, 8.6, 0); add(outward(Piece("star", *t.ball(q + OUT * .006, (.022, .022, .008), 18, 8, [*frame(OUT)]), "bronze", "Head")))
    return [p for p in out if len(p.v)]


def V(p):
    from mathutils import Vector
    return Vector(tuple(float(x) for x in p))


def frame(n):
    """Two directions across `n`, then `n`."""
    n = np.asarray(n, float); n = n / np.linalg.norm(n); x = np.cross(n, [.2, .3, 1.0]); x /= np.linalg.norm(x); return x, np.cross(n, x), n


# ---- mane and tail ----

def lock(line, wide, thick, out, taper=(.55, 1.0, .85, .10)):
    """A flat tapering strand of many hairs. Returns points, faces and texture coordinates that run along it."""
    line = np.asarray(line, float); n = len(line); d = np.gradient(line, axis=0); d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9); o = np.broadcast_to(np.asarray(out, float), (n, 3)); o = o - d * (o * d).sum(1, keepdims=True); o /= np.maximum(np.linalg.norm(o, axis=1, keepdims=True), 1e-9); s = np.cross(d, o); w = np.interp(np.linspace(0, 1, n), [0, .3, .7, 1], taper) * wide * .5
    prof = [(-1, 0), (-.35, .8), (.35, 1.0), (1, 0), (0, -.6)]; k = len(prof); v = np.concatenate([line[i] + np.array([s[i] * a * w[i] + o[i] * b * thick * (.35 + .65 * w[i] / w.max()) for a, b in prof]) for i in range(n)]); f = [[i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j] for i in range(n - 1) for j in range(k)]; L = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; uv = [[(((j + b) * .13), L[i + a]) for a, b in ((0, 0), (0, 1), (1, 1), (1, 0))] for i in range(n - 1) for j in range(k)]
    return v, f, uv


def strands(name, mat, parts):
    """Joins locks. parts: (points, faces, uv, weights)."""
    from dress import Piece, normals
    v, f, uv, w, b = [], [], [], [], 0
    for p, q, u, m in parts:
        n = normals(p, q); c = p.reshape(-1, 5, 3).mean(1).repeat(5, 0)
        if ((p - c) * n).sum() < 0:
            q = [x[::-1] for x in q]; u = [x[::-1] for x in u]
        v.append(p); w.append(m); f += [[i + b for i in x] for x in q]; uv += [np.asarray(x) for x in u]; b += len(p)
    p = Piece(name, np.concatenate(v), f, mat, "own", uv); p.uv = [u * [1.0, 1.0] * 8 for u in uv]; p.w = np.concatenate(w); return p


def fall(S, start, way, length, n, drop, rng, stay=.8, wave=.4):
    """Grows a lock from the skin: it leaves along `way`, then hangs, and slides along the body instead of into it. Centimetres."""
    p = np.array(start, float); d = np.asarray(way, float) / np.linalg.norm(way); h = length / (n - 1); out = [p.copy()]; ph = rng.uniform(0, TAU, 2); side = np.cross(d, [0, 0, 1.0]) + 1e-6
    for i in range(1, n):
        u = i / (n - 1); d = d + np.array([0, 0, -1.0]) * drop * (.5 + u) + side * wave * .22 * math.sin(ph[0] + u * 7) + np.array([1.0, 0, 0]) * wave * .16 * math.sin(ph[1] + u * 9); d /= np.linalg.norm(d); p = p + d * h
        for _ in range(3):
            e = .5; g = np.array([S.clay.value(np.array([p + np.eye(3)[k] * e]))[0] - S.clay.value(np.array([p - np.eye(3)[k] * e]))[0] for k in range(3)]); g /= max(np.linalg.norm(g), 1e-6); g[1] *= 1 if p[1] >= 0 or True else -1; q = S.clay.value(np.array([p]))[0]; need = stay + .7 * math.sin(ph[0] * 3) * .5 + .6
            if q < need:
                p = p + g * (need - q)
        d2 = p - out[-1]; d = .6 * d + .4 * d2 / max(np.linalg.norm(d2), 1e-6); d /= np.linalg.norm(d); out.append(p.copy())
    return np.array(out)


def hair(S, W, bones, names, near):
    """Mane, forelock and tail. Every lock carries its own weights."""
    rng = np.random.default_rng(12); at = {n: i for i, n in enumerate(names)}; k = len(names); mane, tail = [], []
    def base(p):
        return W[near.query(np.asarray(p) / 100)[1]]
    crest = []
    for x in np.linspace(24, 85, 70):  # highest skin along the neck
        z = np.arange(214, 150, -.3); d = S.clay.value(np.stack([np.full(len(z), x), np.zeros(len(z)), z], 1)); i = np.argmax(d < 0); crest.append((x, z[i]))
    crest = np.array(crest); s = np.r_[0, np.cumsum(np.hypot(*np.diff(crest, axis=0).T))]; manes = np.array([36, 50, 64, 78.0])
    for i in range(430):
        u = (i + rng.random()) / 430; q = u * s[-1]; x, z = np.interp(q, s, crest[:, 0]), np.interp(q, s, crest[:, 1]); side = -1 if rng.random() < .72 else 1; y = side * abs(rng.normal(0, 1.3)); L = np.interp(u, [0, .1, .5, 1], [13, 24, 31, 24]) * rng.uniform(.75, 1.15); n = 11
        line = fall(S, (x, y, z - .5), (-.35 + rng.normal(0, .22), side * rng.uniform(.6, 1.3), rng.uniform(.25, .8)), L, n, .55, rng, .1 + 1.5 * rng.random() ** 2); p, f, uv = lock(line / 100, rng.uniform(.012, .026), .0032, (0, side, .35)); w = base((x, 0, z)); own = np.zeros(k); m = np.interp(x, manes, range(4)); a = int(min(m, 2)); own[at[f"Mane{a + 1}"]] = 1 - (m - a); own[at[f"Mane{a + 2}"]] = m - a
        g = np.repeat(np.clip(np.linspace(-.1, 1, n), 0, 1) ** 1.2 * .85, 5)[:, None]; mane.append((p, f, uv, w * (1 - g) + own * g))
    for i in range(64):  # forelock
        y = rng.normal(0, 1.7); st = np.array([88 + rng.uniform(-3, 2.5), y, 206.5]); line = fall(S, st, np.array([1.0, rng.normal(0, .28) + y * .1, .25]), rng.uniform(18, 34), 11, .50, rng, .1 + 1.2 * rng.random()); p, f, uv = lock(line / 100, rng.uniform(.010, .020), .003, OUT); w = np.zeros((len(p), k)); w[:, at["Head"]] = 1; mane.append((p, f, uv, w))
    dock = np.array([(-83, 0, 151), (-90, 0, 149), (-97, 0, 142), (-101, 0, 132), (-101.5, 0, 123)]); chain = np.array([bones[f"Tail{i}"][0] for i in range(1, 6)] + [bones["Tail5"][0] + (bones["Tail5"][0] - bones["Tail4"][0])]); cs = np.r_[0, np.cumsum(np.linalg.norm(np.diff(chain, axis=0), axis=1))]; dl = np.r_[0, np.cumsum(np.linalg.norm(np.diff(dock, axis=0), axis=1))]
    for i in range(400):
        r = rng.random(); q = r * dl[-1]; o = np.array([np.interp(q, dl, dock[:, j]) for j in range(3)]); a = rng.uniform(-1.9, 1.9); out = np.array([-math.cos(a), math.sin(a), .15]); full = np.interp(r, [0, 1], [1.0, .55]); L = rng.uniform(.72, 1.0) * (112 - r * 14); n = 16; line = []; ph = rng.uniform(0, TAU, 3); rad = rng.uniform(.25, 1.0) ** .6
        for j in range(n):
            t = j / (n - 1); c = np.array([np.interp(max(0, 143 - o[2]) + L * t, cs, chain[:, m]) for m in range(3)]); body = np.interp(t, [0, .12, .45, .8, 1], [0, 3.6, 8.2, 6.5, 2.6]) * rad; c = c + np.array([-math.cos(a) * body * .8 - 1.0 * math.sin(t * 3), math.sin(a) * body, 0]) + np.array([math.sin(ph[0] + t * 6), math.sin(ph[1] + t * 5), 0]) * (1.6 * t); g = min(1, t / .16); q = (o + out * [2.6, 2.6, 1.5]) * (1 - g) + c * g
            for _ in range(4 if t < .4 else 0):
                e = np.eye(3) * .5; z = S.clay.value(q[None])[0]; gr = S.clay.value(q + e) - S.clay.value(q - e); q = q + gr / max(np.linalg.norm(gr), 1e-6) * max(0, .5 + rad * 1.4 - z)
            line.append(q)
        p, f, uv = lock(np.array(line) / 100, rng.uniform(.013, .028), .004, out, (.5, 1.0, .85, .06)); d = np.interp(p[:, 2] * -100, -chain[:, 2], cs); pos = np.clip(d / 24 - .5, 0, 3.999); w = np.zeros((len(p), k)); b = pos.astype(int); fr = pos - b; w[np.arange(len(p)), [at[f"Tail{x + 1}"] for x in b]] = 1 - fr; w[np.arange(len(p)), [at[f"Tail{x + 2}"] for x in b]] += fr; tail.append((p, f, uv, w))
    return {"mane": mane, "tail": tail}


# ---- weights ----

SEGMENT = {"Pelvis": ((-42, 0, 140), (-92, 0, 141)), "Loin": ((-42, 0, 140), (4, 0, 138)), "Chest": ((4, 0, 138), (50, 0, 133)), "Neck1": "Neck2", "Neck2": "Neck3", "Neck3": "Head", "Head": ((92, 0, 196), (131, 0, 155)), "Tail1": ((-93, 0, 143), (-101, 0, 121)), "ScapulaL": "HumerusL", "HumerusL": "RadiusL", "RadiusL": "CannonL", "CannonL": "PasternL", "PasternL": "HoofL", "HoofL": ((52, 14, 8.5), (60, 14, 2)),
           "FemurL": "TibiaL", "TibiaL": "ShankL", "ShankL": "AnkleL", "AnkleL": "HindL", "HindL": ((-60, 14, 8.5), (-52, 14, 2))}


def heat(v, f, bones, names):
    """Lets every bone warm the skin nearest to it, and gives each point the share of warmth that came from each bone."""
    from scipy.sparse import coo_matrix, diags
    from scipy.sparse.linalg import splu
    seg = []
    for n in list(SEGMENT):
        a, b = (bones[n][0], bones[SEGMENT[n]][0]) if isinstance(SEGMENT[n], str) else map(np.array, SEGMENT[n]); seg.append((n, a, b))
        if n[-1] == "L" and n != "L":
            seg.append((n[:-1] + "R", a * [1, -1, 1], b * [1, -1, 1]))
    D = np.stack([np.linalg.norm(v - (a + np.clip((v - a) @ (b - a) / ((b - a) @ (b - a)), 0, 1)[:, None] * (b - a)), axis=1) for _, a, b in seg], 1)
    for j, (n, a, b) in enumerate(seg):  # a leg never warms the other side of the body
        if n[-1] in "LR" and n not in ("L", "R"):
            D[:, j] += 60 * (v[:, 1] * (1 if a[1] > 0 else -1) < -.5)
        if n.startswith(("Scapula", "Femur")):  # the shoulder blade and the thigh lie flat on the trunk
            D[:, j] -= 5.0
        if n == "Head":
            D[:, j] -= 1.0
    near = D.argmin(1); d = np.maximum(D.min(1), 1.2); n = len(v); f = np.asarray(f); t = np.concatenate([f[:, [0, 1, 2]], f[:, [0, 2, 3]]]) if f.shape[1] == 4 else f; I, J, C = [], [], []; area = np.zeros(n)
    for i in range(3):
        a, b, c = t[:, i], t[:, (i + 1) % 3], t[:, (i + 2) % 3]; x, y = v[a] - v[c], v[b] - v[c]; cr = np.linalg.norm(np.cross(x, y), axis=1); I += [a, b]; J += [b, a]; q = np.clip((x * y).sum(1) / np.maximum(cr, 1e-6), 0, 8) * .5; C += [q, q]; np.add.at(area, c, cr / 6)
    I, J, C = map(np.concatenate, (I, J, C)); L = coo_matrix((C, (I, J)), (n, n)).tocsr(); K = diags(np.asarray(L.sum(1)).ravel()) - L; H = area / d ** 2 * 1.1; M = splu((K + diags(H)).tocsc()); P = np.zeros((n, len(seg))); P[np.arange(n), near] = 1; w = M.solve(P * H[:, None]); out = np.zeros((n, len(names)))
    for j, (m, *_) in enumerate(seg):
        out[:, names.index(m)] = w[:, j]
    out[out < .01] = 0; return out / out.sum(1, keepdims=True)


# ---- the whole animal ----

def coat_uv(p, legs):
    """Cube projection with the hair lying back along the trunk and down the legs."""
    from dress import normals
    v = p.v; n = normals(v, p.f); out = []
    for q in p.f:
        m = np.abs(n[q].sum(0) * [1, 1, .8]); a = int(m.argmax()); c = v[q]; low = legs[q].mean() > .5
        if a == 1:
            u = np.stack([c[:, 0], c[:, 2]], 1) if low else np.stack([c[:, 2] + .25 * c[:, 0], c[:, 0] - .25 * c[:, 2]], 1)
        else:
            u = np.stack([c[:, 1], c[:, 2] if a == 0 else c[:, 0]], 1)
        out.append(u * 2.5 + a * .37)
    return out


def make(step=.6, keep=1.0):
    """All pieces with their weights: (piece, weights, uv, shade factor)."""
    import dress, person
    from dress import Piece, join, normals, smooth
    from scipy.spatial import cKDTree
    bones = rest(); names = list(bones); clay = body(step); v, f = clay.mesh(); v = relax(v, f, 3); S = Shape(clay, v / 100, f); skin = Piece("hide", v / 100, f, "hide")
    small = person.lighter(skin, 24000 / len(f) / 2); fs = [q if len(q) == 3 else q for q in small.f]; tri = np.array([[q[0], q[i], q[i + 1]] for q in fs for i in range(1, len(q) - 1)]); w = dress.iron(heat(small.v * 100, tri, bones, names), small.f, np.ones(len(small.v)) * .8, 6)
    skin = person.lighter(skin, keep * 78000 / (2 * len(f))); d, i = cKDTree(small.v).query(skin.v, k=6); g = 1 / (d + .003) ** 2; g /= g.sum(1, keepdims=True); W = np.einsum("ij,ijk->ik", g, w[i])
    ix = {n: i for i, n in enumerate(names)}; p = skin.v * 100; s = (p - POLL) @ ALONG; o = (p - POLL) @ OUT; jaw = smooth(s, 10, 30) * smooth(-o, 1.5, 6.0) * (W[:, ix["Head"]]); jaw = np.maximum(jaw, smooth(s, 47, 53) * smooth(-o, 3.0, 4.0) * W[:, ix["Head"]]); W[:, ix["Jaw"]] = jaw * .9; W[:, ix["Head"]] -= jaw * .9
    near = cKDTree(skin.v); out = []; legs = sum(W[:, ix[a + b]] for a in ("Radius", "Cannon", "Pastern", "Hoof", "Tibia", "Shank", "Ankle", "Hind") for b in "LR"); z = p[:, 2]
    pale = .66 + .34 * (1 - smooth(z, 26, 44)) * (p[:, 0] < 0) + .10 * smooth(s, 40, 58) * (W[:, ix["Head"]] + W[:, ix["Jaw"]] > .5); out.append((skin, W, coat_uv(skin, legs), pale)); one = lambda n, k: np.eye(len(names))[np.full(k, ix[n])]
    for side in (1, -1):
        q, e = ear(side); out.append((Piece("ear", q / 100, e, "hide"), one("EarL" if side > 0 else "EarR", len(q)), None, .72))
        for x, b in ((52, "Hoof"), (-60, "Hind")):
            q, e, sole = hoof(x, side); h = dress.outward(Piece("hoof", q / 100, e, "hoofhorn")); u = Piece("sole", q / 100, sole, "hoofhorn"); n = normals(u.v, u.f)[-1]; u.f = [k[::-1] for k in u.f] if n[2] > 0 else u.f; h.f += u.f; out.append((h, one(b + ("L" if side > 0 else "R"), len(q)), None, 1.0))
    for at, r in eyes():
        q = Piece("eye", *(lambda a: (a[0] / 100, a[1]))(dress.Tailor.ball(None, at, np.array(r), 24, 16)), "horseeye"); out.append((q, one("Head", len(q.v)), None, 1.0))
    for q in tack(S):
        out.append((q, W[near.query(q.v)[1]] if q.follow == "coat" else one(q.follow, len(q.v)), q.uv, 1.0))
        if q.follow == "coat" and q.name not in ("cloth", "flap"):  # small things move as one
            m = out[-1][1]; q.small = True
            if q.name in ("disc", "boss", "ring", "bead", "tassel"):
                m = np.repeat(m.mean(0)[None], len(m), 0); out[-1] = (q, m, q.uv, 1.0)
        elif q.follow == "coat":
            out[-1] = (q, dress.iron(out[-1][1], q.f, np.ones(len(q.v)), 40), q.uv, 1.0)
    locks = hair(S, W, bones, names, near); out += thin(locks, 1, 1.0); return bones, names, out, locks


def thin(locks, every, wide):
    """The hair again with fewer, broader locks for looking at from far away."""
    out = []
    for name, parts in locks.items():
        some = []
        for p, f, uv, w in parts[::every]:
            c = p.reshape(-1, 5, 3).mean(1).repeat(5, 0); some.append((c + (p - c) * wide, f, uv, w))
        q = strands(name, "mane", some); out.append((q, q.w, q.uv, 1.0))
    return out


def export(folder, bones, names, parts, locks):
    import dress, person
    from scipy.spatial import cKDTree
    lods = []; first = None; body_ = [x for x in parts if x[0].name not in ("mane", "tail")]
    for ratio, every, wide in ((1.0, 1, 1.0), (.36, 3, 1.7), (.10, 8, 2.8)):
        now = []
        for p, w, uv, k in body_:
            if ratio < 1:
                q = dress.Piece(p.name, p.v, p.f, p.mat, p.follow, uv); q = person.lighter(q, max(.05, ratio * (.8 if p.name == "fringe" else 1))); i = cKDTree(p.v).query(q.v)[1]; now.append((q, w[i], q.uv, k if np.isscalar(k) else k[i]))
            else:
                now.append((p, w, uv, k))
        now += thin(locks, every, wide); ps = [x[0] for x in now]
        if first is None:
            shade = dress.occlusion(ps); first = (np.concatenate(shade), cKDTree(np.concatenate([p.v for p in ps])))
        else:
            shade = [first[0][first[1].query(p.v)[1]] for p in ps]
        sheets = {}
        for (p, w, uv, k), ao in zip(now, shade):
            person.pack(sheets, p, ao * k, w, uv if uv is not None else person.box_uv(p, 5.0))
        lods.append(sheets)
    bind = [(bones[n][0] * [1, -1, 1], *(bones[n][1] * [1, -1, 1])) for n in names]; person.write("Sable", folder, bind, lods)


def pose(v, w, bind, now):
    """Skins points. bind and now: (position, axes as rows)."""
    out = np.zeros_like(v)
    for j, n in enumerate(bind):
        k = w[:, j] > 0
        if k.any():
            (a, A), (b, B) = bind[n], now[n]; out[k] += w[k, j, None] * (((v[k] * 100 - a) @ A.T) @ B + b) / 100
    return out


if __name__ == "__main__":
    # horse.py OUT.png STEP TEXTURES [POSES.txt NAME ...] renders her; horse.py FOLDER writes Sable.abm
    import sys, time
    import look
    T = time.time(); out = sys.argv[1]; step = float(sys.argv[2]) if len(sys.argv) > 2 else .6; look.scene(); bones, names, parts, locks = make(step); print("made", round(time.time() - T, 1), "s", flush=True)
    if out.endswith(".png"):
        import bpy, person, wardrobe, show_parts
        tex = sys.argv[3]; moments = {l.split()[0]: np.array(l.split()[1:], float).reshape(-1, 4, 3) for l in open(sys.argv[4])} if len(sys.argv) > 4 else {}; mats = {}; print("triangles", sum(len(q) - 2 for p, *_ in parts for q in p.f), flush=True)
        for name in sys.argv[5:] or ["rest"]:
            made = []; now = {n: (q[0] * [1, -1, 1], q[1:] * [1, -1, 1]) for n, q in zip(names, moments[name])} if name != "rest" else bones
            for p, w, uv, shade in parts:
                m = mats.get(p.mat) or show_parts.material(p.mat, tex); mats[p.mat] = m; uv = uv if uv is not None else person.box_uv(p, 5.0); made.append(look.mesh(p.name, pose(p.v, w, bones, now), p.f, m, np.concatenate([np.asarray(q) for q in uv])))
            views = [(90, 1.0), (35, 1.08), (215, 1.12)]; look.shoot(out.replace(".png", f"_{name}.png"), views=views, at=(.05, 0, 1.03), dist=7.4, lens=95, size=(900, 860))
            if name == "rest":
                look.shoot(out.replace(".png", "_head.png"), views=[(90, 1.0), (30, 1.05), (-140, 1.25)], at=(.86, 0, 1.78), dist=4.2, lens=110, size=(760, 760)); look.shoot(out.replace(".png", "_tack.png"), views=[(90, 1.05), (150, 1.25), (20, 1.2)], at=(0, 0, 1.35), dist=4.2, lens=95, size=(760, 760))
            for o in made:
                bpy.data.objects.remove(o)
        print(round(time.time() - T, 1), "s")
    else:
        export(out, bones, names, parts, locks); print(round(time.time() - T, 1), "s")
