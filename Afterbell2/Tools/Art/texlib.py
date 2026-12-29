"""Shared helpers for the surface textures. Every map wraps, so it can repeat without a seam."""
import os
import numpy as np
import scipy.ndimage as nd
from PIL import Image

N = 2048
_f = np.fft.fftfreq(N) * N
_R = np.sqrt(_f[None, : N // 2 + 1] ** 2 + _f[:, None] ** 2)
_R[0, 0] = 1.0
YY, XX = np.mgrid[0:N, 0:N].astype(np.float32)


def noise(seed, lo=1, hi=1024, beta=1.0, sx=1.0, sy=1.0):
    """Wrapping noise with a chosen band and slope. sx, sy > 1 stretch it along that axis. Mean 0, deviation 1."""
    rng = np.random.default_rng(seed)
    if sx == 1.0 and sy == 1.0:
        r = _R
    else:
        r = np.sqrt((_f[None, : N // 2 + 1] * sx) ** 2 + (_f[:, None] * sy) ** 2)
        r[0, 0] = 1.0
    spec = np.fft.rfft2(rng.standard_normal((N, N)).astype(np.float32))
    gain = np.where((r >= lo) & (r <= hi), r ** (-beta), 0.0)
    gain[0, 0] = 0.0
    a = np.fft.irfft2(spec * gain, s=(N, N)).astype(np.float32)
    return (a - a.mean()) / (a.std() + 1e-9)


def step(lo, hi, v):
    t = np.clip((v - lo) / (hi - lo), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def mix(a, b, t):
    if np.ndim(a) == 1:
        a = np.asarray(a, np.float32)[None, None, :]
    if np.ndim(b) == 1:
        b = np.asarray(b, np.float32)[None, None, :]
    if np.ndim(t) == 2 and (np.ndim(a) == 3 or np.ndim(b) == 3):
        t = t[..., None]
    return a * (1.0 - t) + b * t


def blur(a, s):
    return nd.gaussian_filter(a, s, mode="wrap")


def shift(a, dx, dy):
    return nd.map_coordinates(a, [YY + dy, XX + dx], order=1, mode="grid-wrap")


def voronoi(seed, k, jitter=0.9, warp=None, stretch=1.0):
    """Cells on a k by k grid. Returns distance to the nearest point, to the nearest edge (pixels), and a cell id."""
    rng = np.random.default_rng(seed)
    ky = max(1, int(round(k / stretch)))
    jx, jy = rng.random((ky, k)) * jitter + (1 - jitter) / 2, rng.random((ky, k)) * jitter + (1 - jitter) / 2
    x, y = XX, YY
    if warp is not None:
        x, y = XX + warp[0], YY + warp[1]
    cw, ch = N / k, N / ky
    gx, gy = np.floor(x / cw).astype(int), np.floor(y / ch).astype(int)
    best = np.full((N, N), 1e9, np.float32)
    second = best.copy()
    ident = np.zeros((N, N), np.int32)
    px, py = np.zeros((N, N), np.float32), np.zeros((N, N), np.float32)
    sx, sy = px.copy(), py.copy()
    for oy in (-1, 0, 1):
        for ox in (-1, 0, 1):
            cx, cy = gx + ox, gy + oy
            wx, wy = cx % k, cy % ky
            qx, qy = (cx + jx[wy, wx]) * cw, (cy + jy[wy, wx]) * ch
            d = ((qx - x) ** 2 + ((qy - y) * (cw / ch)) ** 2).astype(np.float32)
            near = d < best
            mid = ~near & (d < second)
            second = np.where(near, best, np.where(mid, d, second))
            sx, sy = np.where(near, px, np.where(mid, qx, sx)), np.where(near, py, np.where(mid, qy, sy))
            best = np.where(near, d, best)
            ident = np.where(near, wy * k + wx, ident)
            px, py = np.where(near, qx, px), np.where(near, qy, py)
    gap = np.sqrt((sx - px) ** 2 + (sy - py) ** 2) + 1e-6
    edge = (second - best) / (2.0 * gap)
    return np.sqrt(best), edge.astype(np.float32), ident


def pick(ident, seed, lo=0.0, hi=1.0):
    """One random number per cell."""
    rng = np.random.default_rng(seed)
    t = rng.random(int(ident.max()) + 1).astype(np.float32) * (hi - lo) + lo
    return t[ident]


def occlusion(h):
    out = np.ones_like(h)
    for s, k in ((3, 0.10), (9, 0.05), (28, 0.022)):
        out *= 1.0 - np.clip((blur(h, s) - h) * k, 0.0, 0.55)
    return np.clip(out, 0.15, 1.0)


def normal(h, strength=1.0):
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5 * strength
    gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5 * strength
    z = 1.0 / np.sqrt(gx * gx + gy * gy + 1.0)
    return np.stack([-gx * z, -gy * z, z], -1)


def srgb(a):
    a = np.clip(a, 0.0, 1.0)
    return np.where(a <= 0.0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - 0.055)


def unit(h):
    lo, hi = np.percentile(h, 0.3), np.percentile(h, 99.7)
    return np.clip((h - lo) / (hi - lo + 1e-9), 0.0, 1.0)


def save(folder, name, colour, height, rough, strength=1.0, size=N, ao=None):
    """Writes colour, normal, and a packed map: red occlusion, green roughness, blue height."""
    os.makedirs(folder, exist_ok=True)
    ao = occlusion(height) if ao is None else ao
    nrm = normal(height, strength)
    sets = {
        "C": srgb(colour),
        "N": nrm * 0.5 + 0.5,
        "M": np.stack([ao, np.clip(rough, 0.02, 1.0), unit(height)], -1),
    }
    for kind, a in sets.items():
        im = Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8))
        if size != N:
            im = im.resize((size, size), Image.LANCZOS)
        im.save(os.path.join(folder, "T_%s_%s.jpg" % (name, kind)), quality={"C": 90, "N": 94, "M": 88}[kind], subsampling=0)
