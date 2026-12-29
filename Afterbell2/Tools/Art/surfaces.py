"""Draws every surface texture of the game from code. Run: python surfaces.py <output folder> [names...]

Colours are linear and dry. The material darkens and glosses them where it rains.
"""
import sys
import time
import numpy as np
from texlib import *

OUT = {}


def surface(f):
    OUT[f.__name__] = f
    return f


def courses(seed, rows, wide, vary=0.35, warp=5.0, stagger=True):
    """Rows of rectangular stones with uneven widths. Returns distance to the nearest joint (pixels), id, and offsets from the centre."""
    rng = np.random.default_rng(seed)
    x = XX + noise(seed + 1, 2, 40, 1.4) * warp
    y = (YY + noise(seed + 2, 2, 40, 1.4) * warp) % N
    h = 1.0 + rng.uniform(-vary, vary, rows)
    ends = np.concatenate([[0.0], np.cumsum(h / h.sum() * N)])
    ends[-1] = N
    row = np.clip(np.searchsorted(ends, y, side="right") - 1, 0, rows - 1)
    dist, ident = np.zeros((N, N), np.float32), np.zeros((N, N), np.int32)
    cu, cv = np.zeros((N, N), np.float32), np.zeros((N, N), np.float32)
    base = 0
    for r in range(rows):
        m = row == r
        n = max(2, int(round(N / wide + rng.uniform(-0.8, 0.8))))
        w = 1.0 + rng.uniform(-vary, vary, n)
        cuts = np.cumsum(w / w.sum() * N)
        first = rng.uniform(0, N)
        xs = (x[m] - first) % N
        i = np.clip(np.searchsorted(cuts, xs, side="right"), 0, n - 1)
        a, b = np.concatenate([[0.0], cuts[:-1]])[i], cuts[i]
        ys = y[m]
        dist[m] = np.minimum(np.minimum(xs - a, b - xs), np.minimum(ys - ends[r], ends[r + 1] - ys))
        ident[m] = base + i
        cu[m] = (xs - (a + b) / 2) / (b - a)
        cv[m] = (ys - (ends[r] + ends[r + 1]) / 2) / (ends[r + 1] - ends[r])
        base += n
    return dist, ident, cu, cv


def grit(seed):
    """Loose gravel and dirt: height in pixels and a colour."""
    h, c = np.zeros((N, N), np.float32), np.zeros((N, N, 3), np.float32)
    c[:] = np.array([0.052, 0.046, 0.038]) * 0.9
    c *= (1.0 + 0.22 * noise(seed, 3, 60, 1.2))[..., None]
    h += noise(seed + 1, 2, 30, 1.6) * 5 + noise(seed + 2, 60, 700, 0.9) * 0.9
    for k, big, share in ((150, 5.5, 0.62), (74, 11.0, 0.32), (34, 20.0, 0.12)):
        w = (noise(seed + k, 20, 200, 1.0) * 3, noise(seed + k + 1, 20, 200, 1.0) * 3)
        d, e, i = voronoi(seed + k + 2, k, 1.0, w)
        on = pick(i, seed + k + 3) < share
        r = pick(i, seed + k + 4, 0.45, 0.95) * N / k * 0.42
        dome = np.clip(1.0 - (d / r) ** 2, 0.0, 1.0) * on * np.clip(e / 2.0, 0, 1)
        lift = np.sqrt(dome) * big
        tone = pick(i, seed + k + 5, 0.06, 0.19)
        warm = pick(i, seed + k + 6, -0.02, 0.02)
        stone = np.stack([tone + warm, tone, tone - warm * 0.8], -1) * (1 + 0.12 * noise(seed + k + 7, 100, 900, 0.6))[..., None]
        c = mix(c, stone, step(0.05, 0.3, dome))
        h = np.maximum(h, h * 0.4 + lift)
    return h, c


def leaves(seed, h, c, count, colours, size=(16, 34)):
    """Scatters fallen leaves on top of a height and a colour map."""
    rng = np.random.default_rng(seed)
    veins = noise(seed + 5, 150, 900, 0.5)
    for _ in range(count):
        s = rng.uniform(*size)
        x0, y0, a = rng.uniform(0, N), rng.uniform(0, N), rng.uniform(0, 2 * np.pi)
        q = int(s * 1.5)
        yy, xx = np.mgrid[-q:q + 1, -q:q + 1]
        u, v = (xx * np.cos(a) + yy * np.sin(a)) / s, (-xx * np.sin(a) + yy * np.cos(a)) / s
        th = np.arctan2(v, u)
        rad = np.sqrt(u * u + v * v)
        lobes = 0.42 + 0.5 * np.abs(np.cos(th * 2.5)) ** 0.7 * (0.75 + 0.25 * np.cos(th))
        inside = np.clip((lobes - rad) * s * 0.5, 0, 1)
        ix, iy = (int(x0) + xx) % N, (int(y0) + yy) % N
        tone = np.array(colours[rng.integers(len(colours))]) * rng.uniform(0.35, 0.85)
        shade = 1 + 0.15 * veins[iy, ix] - 0.35 * np.exp(-(v / 0.05) ** 2) * (u > -0.8)
        c[iy, ix] = c[iy, ix] * (1 - inside[..., None]) + tone * shade[..., None] * inside[..., None]
        curl = 2.0 + 3.0 * np.abs(u) * rng.uniform(0.2, 1.2)
        h[iy, ix] = h[iy, ix] * (1 - inside) + (h[iy, ix] + curl) * inside
    return h, c


DRY = [(0.16, 0.055, 0.02), (0.11, 0.045, 0.02), (0.20, 0.09, 0.025), (0.075, 0.035, 0.018), (0.14, 0.02, 0.012)]


@surface
def Slabs(out):
    """Broken street paving, 6 m across. Uneven, chipped, cracked, with dirt and moss in the joints."""
    d, i, u, v = courses(11, 11, 330, 0.34, 5.5)
    crackle = noise(31, 6, 90, 1.3) * 11, noise(32, 6, 90, 1.3) * 11
    _, ce, ci = voronoi(33, 13, 1.0, crackle)
    broken = pick(i, 34) < 0.42
    fine = noise(35, 90, 900, 0.7)
    chip = np.maximum(noise(36, 14, 160, 0.9), 0) * 5.5
    edge = d - 3.0 - chip
    edge = np.where(broken, np.minimum(edge, ce * 1.4 - 0.8 - np.maximum(fine, 0) * 0.6), edge)
    top = step(0.0, 9.0, edge)
    lost = (pick(i, 37) < 0.075) | (broken & (pick(ci, 38) < 0.13))
    top = top * (1 - lost)
    tilt = u * pick(i, 39, -11, 11) + v * pick(i, 40, -9, 9) + np.where(broken, pick(ci, 41, -4, 4), 0.0)
    worn = noise(42, 4, 60, 1.5) * 1.5 + noise(43, 40, 500, 1.0) * 0.55
    layered = np.maximum(noise(44, 3, 50, 1.2, 1.0, 1.6), 0.4) * 2.2
    pits = -np.clip(noise(45, 60, 500, 0.6) - 1.9, 0, 2) * 2.4
    slab = 24 + pick(i, 46, -6, 6) + tilt + worn - layered + pits + fine * 0.3
    gh, gc = grit(50)
    h = mix(gh * 0.75, slab, top)
    tone = pick(i, 47, 0.105, 0.20) * (1 + 0.13 * noise(48, 3, 40, 1.2)) * (1 + 0.10 * noise(49, 60, 900, 0.7))
    cool = pick(i, 51, -0.012, 0.012)
    c = np.stack([tone - cool * 0.8, tone, tone * 0.965 + cool], -1)
    c *= (1 - 0.35 * step(0.3, 2.0, noise(52, 5, 60, 1.3)))[..., None]
    c = mix(c, c * 1.35 + 0.012, step(7, 1, edge) * top * 0.55)
    c = mix(gc, c, top)
    grown = step(0.1, 1.5, noise(53, 3, 30, 1.3) + 0.5 * noise(54, 80, 600, 0.6)) * step(16, 0, np.abs(edge + 1.0))
    c = mix(c, np.array([0.034, 0.048, 0.018]) * (1 + 0.3 * noise(55, 200, 1000, 0.3))[..., None], grown * 0.85)
    h = h + grown * (1.5 + 0.7 * noise(56, 200, 900, 0.3))
    h, c = leaves(57, h, c, 60, DRY, (12, 26))
    r = mix(np.full((N, N), 0.93, np.float32), 0.66 + 0.07 * noise(58, 8, 200, 1.0), top)
    save(out, "Slabs", c, h, r, 0.85)


@surface
def Earth(out):
    """Packed mud and gravel with dead leaves, 4 m across."""
    h, c = grit(110)
    ruts = noise(111, 2, 14, 1.5)
    h = h * 0.9 + ruts * 5
    c = mix(c, np.array([0.030, 0.034, 0.016]) * (1 + 0.3 * noise(112, 150, 1000, 0.4))[..., None], step(0.3, 1.6, noise(113, 3, 60, 1.3)) * 0.55)
    h, c = leaves(114, h, c, 620, DRY, (18, 40))
    save(out, "Earth", c, h, 0.92 + 0.03 * noise(115, 20, 300, 1.0), 0.9)


@surface
def Grass(out):
    """Low wet grass and moss over soil, 4 m across."""
    h, c = grit(120)
    blades = np.zeros((N, N), np.float32)
    rng = np.random.default_rng(121)
    hue = np.zeros((N, N), np.float32)
    for k in range(5):
        a = rng.uniform(0, np.pi)
        n = noise(122 + k, 30, 900, 0.45, 1.0, 1.0)
        dx, dy = np.cos(a), np.sin(a)
        streak = sum(shift(n, dx * t * 3.2, dy * t * 3.2) for t in range(-4, 5)) / 9
        streak = streak / streak.std()
        on = streak > blades
        blades, hue = np.where(on, streak, blades), np.where(on, k / 4.0, hue)
    cover = step(-1.2, 0.2, noise(130, 3, 40, 1.4) + 0.4 * noise(131, 60, 300, 0.8))
    green = mix(np.array([0.030, 0.052, 0.014]), np.array([0.075, 0.082, 0.026]), hue) * (0.45 + 0.42 * np.clip(blades, 0, 2.4))[..., None]
    c = mix(c, green, cover)
    h = h * 0.6 + cover * np.clip(blades, 0, 3) * 5.0
    h, c = leaves(132, h, c, 240, DRY, (18, 36))
    save(out, "Grass", c, h, 0.88 + 0.05 * noise(133, 20, 400, 1.0), 0.8)


def ashlar(name, seed, out, tone, tint, moss, stain, rows=8, wide=430, rough=0.8):
    d, i, u, v = courses(seed, rows, wide, 0.22, 4.0)
    chip = np.maximum(noise(seed + 3, 12, 160, 0.9), 0) * 5.0
    fine = noise(seed + 4, 90, 900, 0.7)
    edge = d - 2.5 - chip
    top = step(0, 13, edge)
    chisel = noise(seed + 5, 20, 500, 0.8, 1.0, 3.0)
    face = 30 + pick(i, seed + 6, -7, 7) + u * pick(i, seed + 7, -5, 5) + v * pick(i, seed + 8, -5, 5)
    face = face + noise(seed + 9, 4, 80, 1.4) * 2.0 + chisel * 0.8 + fine * 0.35 - np.clip(noise(seed + 10, 40, 400, 0.6) - 1.8, 0, 2) * 3.5
    h = mix(8 + noise(seed + 11, 40, 600, 0.8) * 1.2, face, top)
    t = pick(i, seed + 12, 0.72, 1.28) * (1 + 0.16 * noise(seed + 13, 3, 60, 1.2)) * (1 + 0.10 * noise(seed + 14, 60, 900, 0.7)) * tone
    c = t[..., None] * np.asarray(tint, np.float32)
    c = mix(np.array(tint) * tone * 0.42, c, top)
    streaks = step(0.0, 2.0, noise(seed + 15, 4, 300, 1.1, 1.0, 9.0))
    c *= (1 - stain * streaks)[..., None]
    c = mix(c, c * 1.5 + 0.02, step(1.2, 2.6, noise(seed + 16, 30, 400, 0.9)) * 0.35 * top)
    if moss > 0:
        g = step(1.2 - moss * 1.8, 2.3 - moss * 1.6, noise(seed + 17, 3, 60, 1.3) + 0.5 * noise(seed + 18, 60, 700, 0.6) + (1 - top) * 1.1)
        c = mix(c, np.array([0.030, 0.044, 0.016]) * (1 + 0.35 * noise(seed + 19, 200, 1000, 0.3))[..., None], g * 0.9)
        h = h + g * (3.0 + 1.2 * noise(seed + 20, 150, 900, 0.4))
    save(out, name, c, h, rough + 0.06 * noise(seed + 21, 8, 300, 1.0), 0.8)


@surface
def Blocks(out):
    """Dressed wall stone, 3 m across."""
    ashlar("Blocks", 200, out, 0.17, (1.0, 0.985, 0.95), 0.25, 0.4)


@surface
def BlocksMoss(out):
    ashlar("BlocksMoss", 230, out, 0.13, (1.0, 1.0, 0.92), 0.8, 0.5, 7, 480)


@surface
def BlocksDark(out):
    ashlar("BlocksDark", 260, out, 0.062, (1.0, 0.98, 0.99), 0.0, 0.35, 9, 380, 0.7)


def timber(name, seed, out, dark, light, paint=None, rough=0.7):
    """Old weathered wood, grain along V, 2 m across."""
    bend = noise(seed, 2, 24, 1.6) * 16
    grain = noise(seed + 1, 24, 900, 0.75, 1.0, 26.0)
    rings = np.sin((XX + bend + noise(seed + 2, 3, 200, 1.2, 1.0, 14.0) * 9) * 2 * np.pi * 34 / N) * 0.5 + 0.5
    checks = step(1.75, 2.5, noise(seed + 3, 40, 420, 0.5, 1.0, 34.0))
    fibre = noise(seed + 4, 200, 1000, 0.3, 1.0, 40.0)
    knots = np.zeros((N, N), np.float32)
    rng = np.random.default_rng(seed + 5)
    for _ in range(9):
        x0, y0, s = rng.uniform(0, N), rng.uniform(0, N), rng.uniform(13, 28)
        dx, dy = (XX - x0 + N / 2) % N - N / 2, (YY - y0 + N / 2) % N - N / 2
        knots = np.maximum(knots, np.exp(-((dx / s) ** 2 + (dy / (s * 1.7)) ** 2)))
    h = 12 + grain * 1.3 + rings * 1.8 + fibre * 0.5 - checks * 9 - knots * 3 + noise(seed + 6, 3, 30, 1.4) * 1.3
    t = np.clip(0.45 + 0.17 * grain + 0.20 * rings + 0.10 * fibre + 0.12 * noise(seed + 7, 2, 40, 1.3), 0, 1.3)
    c = mix(np.array(dark), np.array(light), t)
    c = mix(c, np.array(dark) * 0.35, np.maximum(checks, knots * 0.8))
    r = rough + 0.08 * noise(seed + 8, 10, 300, 1.0) + 0.1 * checks
    if paint is not None:
        worn = noise(seed + 9, 3, 90, 1.2, 1.0, 2.5) + 0.65 * noise(seed + 10, 60, 700, 0.6, 1.0, 5.0) - rings * 0.3 + checks * 2.5
        coat = step(1.75, 0.85, worn)
        tone = np.array(paint) * (1 + 0.16 * noise(seed + 11, 3, 200, 1.1) - 0.3 * step(0.2, 2.0, noise(seed + 12, 4, 300, 1.1, 1.0, 9.0)))[..., None]
        c = mix(c, tone, coat)
        h = h * mix(1.0, 0.45, coat) + coat * 9
        r = mix(r, 0.42 + 0.07 * noise(seed + 13, 20, 400, 1.0), coat)
    save(out, name, c, h, r, 0.75)


@surface
def Timber(out):
    timber("Timber", 300, out, (0.012, 0.010, 0.009), (0.062, 0.050, 0.040))


@surface
def TimberRed(out):
    timber("TimberRed", 330, out, (0.016, 0.012, 0.010), (0.070, 0.052, 0.040), (0.145, 0.020, 0.012))


@surface
def Plaster(out):
    """Old lime plaster, rain-streaked, with patches fallen off to the brick, 3 m across."""
    s = 360
    lumps = noise(s, 3, 60, 1.5) * 1.5 + noise(s + 1, 60, 700, 0.9) * 0.7
    gone = noise(s + 2, 2, 90, 1.25) + 0.35 * noise(s + 3, 50, 400, 0.8)
    hole = step(1.62, 1.72, gone)
    d, i, _, _ = courses(s + 4, 26, 190, 0.08, 2.0)
    brick = step(2, 6, d)
    warp = noise(s + 5, 6, 90, 1.3) * 12, noise(s + 6, 6, 90, 1.3) * 12
    _, e, ci = voronoi(s + 7, 7, 1.0, warp)
    crack = step(2.2, 0.4, e) * (noise(s + 8, 2, 14, 1.2) > 0.25)
    h = mix(16 + lumps - crack * 5, 6 + brick * 3.5 + noise(s + 9, 60, 700, 0.7), hole)
    t = 0.27 * (1 + 0.09 * noise(s + 10, 2, 40, 1.4) + 0.05 * noise(s + 11, 40, 700, 0.8))
    c = t[..., None] * np.array([1.0, 0.965, 0.89])
    run = step(-0.4, 2.4, noise(s + 12, 5, 260, 1.15, 1.0, 11.0) + 0.5 * noise(s + 13, 2, 12, 1.3))
    c *= (1 - 0.62 * run)[..., None]
    c = mix(c, np.array([0.055, 0.060, 0.040]), step(0.8, 2.6, noise(s + 14, 3, 80, 1.3) + 0.4 * noise(s + 15, 80, 700, 0.6)) * 0.6)
    c = mix(c, np.array([0.05, 0.046, 0.04]), crack * 0.8)
    b = np.stack([pick(i, s + 16, 0.06, 0.10)] * 3, -1) * np.array([1.0, 0.86, 0.76])
    c = mix(c, mix(np.array([0.07, 0.066, 0.058]), b, brick), hole)
    save(out, "Plaster", c, h, 0.88 + 0.04 * noise(s + 17, 10, 300, 1.0), 0.75)


@surface
def Tile(out):
    """Fired clay for the roof tiles themselves, 1.5 m across. The tile shapes are modelled."""
    s = 400
    h = 10 + noise(s, 4, 80, 1.4) * 1.4 + noise(s + 1, 80, 900, 0.7) * 0.9 - np.clip(noise(s + 2, 60, 500, 0.6) - 2.0, 0, 2) * 4
    t = 0.050 * (1 + 0.20 * noise(s + 3, 3, 60, 1.2) + 0.12 * noise(s + 4, 80, 900, 0.6))
    c = np.stack([t * 0.97, t, t * 1.07], -1)
    lichen = step(1.15, 1.9, noise(s + 5, 8, 300, 0.95))
    c = mix(c, np.array([0.13, 0.135, 0.115]) * (1 + 0.2 * noise(s + 6, 100, 900, 0.5))[..., None], lichen * 0.7)
    moss = step(1.0, 2.2, noise(s + 7, 3, 60, 1.3) + 0.4 * noise(s + 8, 100, 700, 0.5))
    c = mix(c, np.array([0.030, 0.042, 0.016]) * (1 + 0.35 * noise(s + 9, 200, 1000, 0.3))[..., None], moss * 0.85)
    h = h + lichen * 0.8 + moss * (3 + noise(s + 10, 150, 900, 0.4))
    r = 0.55 + 0.06 * noise(s + 11, 10, 300, 1.0) + 0.3 * moss + 0.2 * lichen
    save(out, "Tile", c, h, r, 0.7)


@surface
def Bark(out):
    s = 430
    w = noise(s, 3, 60, 1.4) * 26, noise(s + 1, 3, 60, 1.4) * 40
    d, e, i = voronoi(s + 2, 26, 1.0, w, stretch=3.4)
    plate = step(0, 20, e)
    h = plate * (24 + pick(i, s + 3, -5, 5)) + noise(s + 4, 20, 700, 0.9, 1.0, 5.0) * 2.2
    t = 0.030 + 0.045 * plate * pick(i, s + 5, 0.6, 1.3)
    c = (t * (1 + 0.2 * noise(s + 6, 40, 900, 0.6, 1.0, 4.0)))[..., None] * np.array([1.0, 0.86, 0.72])
    c = mix(c, np.array([0.034, 0.048, 0.020]), step(0.8, 2.2, noise(s + 7, 2, 60, 1.3) + 0.4 * noise(s + 8, 100, 700, 0.5)) * 0.7)
    save(out, "Bark", c, h, 0.92 + 0.03 * noise(s + 9, 20, 300, 1.0), 0.6)


@surface
def Rock(out):
    """Weathered cliff stone in tilted beds, 8 m across."""
    s = 460
    bed = noise(s, 2, 40, 1.4) * 34
    layers = np.zeros((N, N), np.float32)
    for k, a in ((9, 15.0), (23, 7.0), (61, 2.8)):
        p = ((YY + bed + noise(s + k, 3, 90, 1.2) * 11) * k / N) % 1.0
        layers += a * (step(0.0, 0.18, p) - p * 0.7)
    _, e, i = voronoi(s + 1, 9, 1.0, (noise(s + 2, 3, 120, 1.2) * 34, noise(s + 3, 3, 120, 1.2) * 34), stretch=0.7)
    joint = step(0, 9, e)
    h = layers + pick(i, s + 4, -14, 14) * joint + joint * 11 + noise(s + 5, 6, 200, 1.35) * 5 + noise(s + 6, 120, 1000, 0.7) * 1.1
    t = 0.115 * pick(i, s + 7, 0.75, 1.25) * (1 + 0.2 * noise(s + 8, 3, 90, 1.2) + 0.09 * noise(s + 9, 90, 900, 0.6))
    c = t[..., None] * np.array([0.98, 1.0, 1.0])
    c = mix(c, c * 0.45, step(-0.3, 2.2, noise(s + 10, 4, 260, 1.1, 1.0, 8.0)) * 0.7)
    c = mix(c, np.array([0.032, 0.046, 0.018]), step(0.7, 2.0, noise(s + 11, 3, 70, 1.3) + 0.4 * noise(s + 12, 90, 700, 0.6)) * 0.75)
    save(out, "Rock", c, h, 0.86 + 0.05 * noise(s + 13, 10, 300, 1.0), 0.8)


@surface
def Snow(out):
    s = 490
    h = noise(s, 2, 60, 1.8) * 9 + noise(s + 1, 60, 1000, 0.8) * 0.9 + np.abs(noise(s + 2, 5, 60, 1.5, 1.0, 3.0)) * 2
    c = (0.74 + 0.03 * noise(s + 3, 3, 200, 1.1))[..., None] * np.array([0.95, 0.98, 1.0])
    save(out, "Snow", c, h, 0.62 + 0.08 * noise(s + 4, 100, 1000, 0.4), 0.5, 1024)


@surface
def Sand(out):
    s = 510
    p = (YY + noise(s, 2, 20, 1.6) * 40) * 2 * np.pi * 21 / N
    h = np.sin(p + 0.5 * np.sin(p)) * 4 * (0.6 + 0.4 * step(-1, 1, noise(s + 1, 2, 12, 1.4))) + noise(s + 2, 90, 1000, 0.6) * 0.8
    c = (0.22 * (1 + 0.09 * noise(s + 3, 3, 90, 1.2) + 0.09 * noise(s + 4, 200, 1000, 0.3)))[..., None] * np.array([1.0, 0.85, 0.64])
    save(out, "Sand", c, h, 0.9 + 0.03 * noise(s + 5, 50, 500, 0.8), 0.5, 1024)


@surface
def Cloth(out):
    """Coarse handwoven cloth, neutral so it can be tinted. 40 cm across."""
    s = 530
    k = 84
    x, y = (XX + noise(s, 3, 60, 1.4) * 4) * k / N, (YY + noise(s + 1, 3, 60, 1.4) * 4) * k / N
    over = (np.floor(x) + np.floor(y)) % 2
    a, b = np.sin(np.pi * (x % 1)), np.sin(np.pi * (y % 1))
    warp_, weft = a ** 0.7 * (0.55 + 0.45 * b), b ** 0.7 * (0.55 + 0.45 * a)
    fray = noise(s + 2, 200, 1000, 0.4)
    h = np.where(over > 0.5, warp_, weft) * 9 + fray * 0.9 + noise(s + 3, 2, 20, 1.6) * 4
    slub = 0.10 * noise(s + 4, 10, 600, 0.6, 1.0, 20.0) + 0.10 * noise(s + 5, 10, 600, 0.6, 20.0, 1.0)
    t = 0.5 * (0.62 + 0.38 * np.where(over > 0.5, warp_, weft)) * (1 + slub + 0.12 * noise(s + 6, 2, 30, 1.3))
    save(out, "Cloth", np.repeat(t[..., None], 3, -1), h, 0.88 + 0.04 * fray, 0.55, 1024)


@surface
def Plain(out):
    """Fine scuffs and dents for metal, leather, bone and porcelain. Neutral."""
    s = 560
    h = noise(s, 4, 60, 1.6) * 1.6 + noise(s + 1, 100, 1000, 0.6) * 0.35
    scratch = np.zeros((N, N), np.float32)
    for k, (a, b) in enumerate(((1.0, 60.0), (60.0, 1.0))):
        scratch += np.clip(noise(s + 2 + k, 30, 900, 0.3, a, b) - 2.1, 0, 1)
    h = h - scratch * 1.6
    t = 0.5 * (1 + 0.10 * noise(s + 5, 3, 120, 1.2) + 0.06 * noise(s + 6, 100, 900, 0.6)) + scratch * 0.12
    save(out, "Plain", np.repeat(t[..., None], 3, -1), h, 0.5 + 0.10 * noise(s + 7, 5, 300, 1.1) + 0.2 * scratch, 0.5, 1024)


@surface
def Bronze(out):
    s = 580
    h = noise(s, 4, 90, 1.4) * 2.0 + noise(s + 1, 100, 1000, 0.7) * 0.7
    green = step(0.35, 1.7, noise(s + 2, 3, 200, 1.15) + 0.4 * noise(s + 3, 100, 800, 0.5))
    base = 0.16 * (1 + 0.2 * noise(s + 4, 5, 300, 1.0))
    c = mix(base[..., None] * np.array([1.0, 0.62, 0.30]), np.array([0.050, 0.105, 0.085]) * (1 + 0.25 * noise(s + 5, 80, 900, 0.5))[..., None], green)
    save(out, "Bronze", c, h + green * 1.6, 0.36 + 0.42 * green + 0.05 * noise(s + 6, 10, 300, 1.0), 0.6, 1024)


@surface
def Paper(out):
    """Oiled lantern and window paper, ribs across. Neutral, 40 cm across."""
    s = 600
    k = 9
    p = (YY * k / N) % 1.0
    rib = np.exp(-((p - 0.5) / 0.045) ** 2)
    fibre = noise(s, 30, 900, 0.5, 6.0, 1.0) * 0.5 + noise(s + 1, 30, 900, 0.5, 1.0, 5.0) * 0.5
    h = 8 + np.sin(np.pi * p) * -5 + rib * 5 + fibre * 0.7
    t = 0.62 * (1 + 0.08 * fibre + 0.10 * noise(s + 2, 2, 30, 1.4)) * (1 - 0.55 * rib)
    save(out, "Paper", np.repeat(t[..., None], 3, -1), h, 0.75 + 0.05 * fibre, 0.6, 1024)


@surface
def Rope(out):
    """Twisted straw rope. The twist repeats twice, 24 cm across."""
    s = 620
    p = ((XX + YY) * 6 / N) % 1.0
    strand = np.sin(np.pi * p) ** 0.6
    f = noise(s, 60, 900, 0.5)
    h = strand * 34 + f * 2.2
    c = (0.16 * (0.35 + 0.75 * strand) * (1 + 0.2 * f))[..., None] * np.array([1.0, 0.80, 0.52])
    save(out, "Rope", c, h, 0.93 + 0.02 * f, 0.6, 1024)


@surface
def Hide(out):
    """A horse's summer coat, hair lying along V, neutral. 40 cm across."""
    s = 610
    bend = noise(s, 2, 30, 1.6) * 14
    a = shift(noise(s + 1, 60, 1000, 0.45, 1.0, 14.0), bend, 0) + 0.6 * shift(noise(s + 2, 30, 700, 0.6, 1.0, 9.0), -bend, 0)
    tuft = noise(s + 3, 10, 120, 1.1, 1.0, 3.0)
    h = a * 1.1 + tuft * 1.6 + noise(s + 4, 3, 24, 1.6) * 2.0
    t = 0.5 * (1 + 0.16 * a + 0.12 * tuft + 0.10 * noise(s + 5, 2, 16, 1.5))
    save(out, "Hide", np.repeat(np.clip(t, 0.05, 1)[..., None], 3, -1), h, 0.44 + 0.05 * a - 0.03 * tuft, 0.42, 1024)


@surface
def Hair(out):
    """Long coarse hair along V, neutral. 10 cm across."""
    s = 620
    wave = noise(s, 1, 6, 1.5, 1.0, 1.0) * 10
    strand = shift(noise(s + 1, 24, 900, 0.5, 1.0, 60.0), wave, 0)
    clump = shift(noise(s + 2, 6, 40, 1.0, 1.0, 14.0), wave, 0)
    h = strand * 2.6 + clump * 6
    t = 0.5 * (1 + 0.30 * strand + 0.22 * clump)
    save(out, "Hair", np.repeat(np.clip(t, 0.04, 1.2)[..., None], 3, -1), h, 0.46 + 0.07 * strand, 0.6, 1024)


@surface
def Blanket(out):
    """A dark saddle cloth with a woven border. V runs from the hem up, the pattern repeats four times across. 40 cm across."""
    s = 630
    k = 100
    x, y = (XX + noise(s, 3, 60, 1.4) * 3) / N, (YY + noise(s + 1, 3, 60, 1.4) * 3) / N
    px, py = x * k, y * k
    over = (np.floor(px) + np.floor(py)) % 2
    a, b = np.sin(np.pi * (px % 1)) ** 0.7, np.sin(np.pi * (py % 1)) ** 0.7
    weave = np.where(over > 0.5, a * (0.55 + 0.45 * b), b * (0.55 + 0.45 * a))
    # pictures are stored top down: v counts from the hem
    v = 1 - y
    cx, cy = np.floor(px) / k, 1 - (np.floor(py) + 0.5) / k
    u = (cx * 4) % 1
    band = lambda lo, hi: (cy > lo) & (cy < hi)
    gold = band(0.03, 0.05) | band(0.27, 0.29) | band(0.33, 0.34)
    m = np.abs(u - 0.5) * 0.25 + np.abs(cy - 0.16)
    gold |= band(0.055, 0.265) & (np.abs(m - 0.09) < 0.011)
    gold |= m < 0.028
    red = band(0.055, 0.265) & (m > 0.036) & (m < 0.070)
    q = np.abs(((cx * 8) % 1) - 0.5) * 0.125 + np.abs(((cy - 0.45) * 8) % 1 - 0.5) * 0.125
    gold |= (cy > 0.40) & (q < 0.012)
    base = np.array([0.030, 0.025, 0.027])
    c = np.broadcast_to(base, (N, N, 3)).copy()
    c[red] = np.array([0.130, 0.016, 0.014])
    c[gold] = np.array([0.215, 0.150, 0.072])
    worn = 0.62 + 0.38 * weave + 0.12 * noise(s + 2, 3, 60, 1.2)
    c = c * np.clip(worn, 0.2, 1.4)[..., None]
    save(out, "Blanket", c, weave * 9 + noise(s + 3, 200, 1000, 0.4) + (gold | red) * 3.0, 0.88 + 0.03 * noise(s + 4, 20, 300, 1.0), 0.55, 1024)


@surface
def Noise(out):
    """Three soft wrapping noises for clouds, puddles and wear. Even spread from 0 to 1."""
    from PIL import Image
    import os
    rows = [noise(700, 2, 200, 1.25), noise(701, 3, 300, 1.05), noise(702, 5, 420, 0.95)]
    flat = [np.argsort(np.argsort(r[::2, ::2].ravel())).reshape(N // 2, N // 2) / (N * N / 4) for r in rows]
    Image.fromarray((np.dstack(flat) * 255).astype(np.uint8), "RGB").save(os.path.join(out, "T_Noise_D.png"), optimize=True)


if __name__ == "__main__":
    folder, names = sys.argv[1], sys.argv[2:] or list(OUT)
    for name in names:
        t = time.time()
        OUT[name](folder)
        print("%s %.1f s" % (name, time.time() - t), flush=True)
