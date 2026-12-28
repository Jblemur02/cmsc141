"""Draws the surface patterns used by every material. Needs numpy and Pillow.

    python Tools/Textures/make_textures.py [output folder]

Each pattern gives two tiling images:
  T_<Name>_D.png  red = colour value, green = roughness, blue = occlusion
  T_<Name>_N.png  normal map, DirectX convention (green points down)
"""
import os
import sys
import numpy as np
from PIL import Image

N = 512
rng = np.random.default_rng(41)
Y, X = np.mgrid[0:N, 0:N] / N


def noise(cells, octaves=4, seed=0):
    """Tiling value noise, 0..1."""
    out, amp, total = np.zeros((N, N)), 1.0, 0.0
    for o in range(octaves):
        c = cells * 2 ** o
        if c > N // 2:
            break
        g = np.random.default_rng(seed * 97 + o).random((c, c))
        fx, fy = X * c, Y * c
        ix, iy = fx.astype(int), fy.astype(int)
        tx, ty = fx - ix, fy - iy
        tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        a = g[iy % c, ix % c] * (1 - tx) + g[iy % c, (ix + 1) % c] * tx
        b = g[(iy + 1) % c, ix % c] * (1 - tx) + g[(iy + 1) % c, (ix + 1) % c] * tx
        out += amp * (a * (1 - ty) + b * ty)
        total += amp
        amp *= 0.5
    return out / total


def blur(h, r):
    k = np.exp(-0.5 * (np.fft.fftfreq(N) * N / r) ** 2)
    k /= k.sum()
    f = np.fft.fft(k)
    return np.real(np.fft.ifft2(np.fft.fft2(h) * np.outer(f, f)))


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def blocks(rows, cols, gap, seed, wobble=0.004):
    """Stone courses with uneven joints. Returns height and a per-stone random value."""
    wx, wy = X + wobble * (noise(6, 3, seed) - 0.5) * 4, Y + wobble * (noise(6, 3, seed + 1) - 0.5) * 4
    r = np.floor(wy * rows).astype(int) % rows
    shift = np.where(r % 2 == 0, 0.0, 0.5) + np.random.default_rng(seed).random(rows)[r] * 0.25
    fx, fy = (wx * cols + shift) % cols, (wy * rows) % 1.0
    c = np.floor(fx).astype(int) % cols
    dx, dy = np.minimum(fx % 1, 1 - fx % 1) / cols, np.minimum(fy, 1 - fy) / rows
    edge = smooth(gap * 0.4, gap * 1.8, np.minimum(dx, dy))
    return edge, np.random.default_rng(seed + 5).random((rows, cols))[r, c]


def save(folder, name, value, rough, height, strength):
    height = height.astype(float)
    gx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    gy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    n = np.dstack([-gx, -gy, np.ones_like(gx)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    ao = np.clip(0.5 + (height - blur(height, 14)) * 1.6 + 0.4, 0, 1)
    d = np.dstack([np.clip(value, 0, 1), np.clip(rough, 0, 1), ao])
    Image.fromarray((d * 255).astype(np.uint8)).save(os.path.join(folder, f"T_{name}_D.png"), optimize=True)
    Image.fromarray(((n * 0.5 + 0.5) * 255).astype(np.uint8)).save(os.path.join(folder, f"T_{name}_N.png"), optimize=True)


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "Content", "Afterbell", "Import")
    os.makedirs(folder, exist_ok=True)
    fine, broad = noise(32, 4, 3), noise(4, 5, 9)

    save(folder, "Plain", 0.42 + 0.22 * broad + 0.08 * fine, 0.45 + 0.3 * broad, 0.4 * broad + 0.2 * fine, 3)

    # Roof tiles: half-round rows with overlapping courses.
    cols, rows = 4, 5
    u, v = (X * cols) % 1, (Y * rows) % 1
    arch = np.sqrt(np.clip(1 - (2 * u - 1) ** 2, 0, 1))
    lip = smooth(0.0, 0.10, v) * (0.72 + 0.28 * v)
    h = arch * 0.7 * lip + 0.25 * v
    tone = np.random.default_rng(8).random((rows, cols))[np.floor(Y * rows).astype(int), np.floor(X * cols).astype(int)]
    moss = smooth(0.60, 0.78, broad) * (1 - arch)
    save(folder, "Tiles", 0.28 + 0.26 * tone + 0.16 * fine + 0.18 * arch + 0.2 * moss, 0.28 + 0.35 * fine + 0.4 * moss, h + 0.05 * fine, 9)

    # Planks run along V.
    n = 5
    u = (X * n) % 1
    idx = np.floor(X * n).astype(int)
    off = np.random.default_rng(2).random(n)[idx]
    gx = np.random.default_rng(6).random((8, 96))
    gu, gv = ((X * 96).astype(int)) % 96, (((Y + off) % 1) * 8)
    g0, g1 = gx[gv.astype(int) % 8, gu], gx[(gv.astype(int) + 1) % 8, gu]
    grain = blur(g0 * (1 - gv % 1) + g1 * (gv % 1), 0.8)
    seam = smooth(0.0, 0.045, np.minimum(u, 1 - u))
    save(folder, "Planks", 0.22 + 0.34 * grain + 0.2 * off + 0.12 * fine, 0.4 + 0.35 * grain, seam * 0.7 + 0.25 * grain, 6)

    e, t = blocks(4, 3, 0.010, 20)
    save(folder, "Blocks", 0.16 + e * (0.26 + 0.26 * t + 0.22 * fine) + 0.10 * broad, 0.42 + 0.3 * fine + 0.2 * (1 - e), e * (0.7 + 0.12 * t) + 0.18 * fine, 8)

    w = 32
    over = ((np.floor(X * w) + np.floor(Y * w)) % 2) == 0
    a, b = np.sin(np.pi * ((X * w) % 1)), np.sin(np.pi * ((Y * w) % 1))
    thread = np.where(over, a * (0.6 + 0.4 * b), b * (0.6 + 0.4 * a))
    save(folder, "Weave", 0.30 + 0.24 * thread + 0.2 * broad + 0.1 * fine, 0.7 + 0.2 * fine, thread, 3)

    pebble = smooth(0.52, 0.72, noise(24, 3, 14))
    save(folder, "Ground", 0.24 + 0.34 * broad + 0.18 * fine + 0.12 * pebble, 0.68 + 0.25 * fine, 0.5 * broad + 0.35 * pebble + 0.25 * fine, 6)

    leafy = noise(14, 4, 31)
    save(folder, "Foliage", 0.18 + 0.62 * leafy, 0.55 + 0.3 * fine, leafy, 5)

    ridge = 1 - np.abs(2 * noise(1, 1, 5) - 1)
    s = blur(np.random.default_rng(12).random((N, 1)) @ np.ones((1, N)), 0.6)
    bark = 1 - np.abs(np.sin((X * 9 + 0.35 * noise(4, 4, 6)) * np.pi * 2))
    save(folder, "Bark", 0.2 + 0.42 * bark + 0.18 * fine, 0.75 + 0.15 * fine, bark + 0.3 * fine + 0 * ridge + 0 * s, 6)

    p, q = X * 2 * np.pi, Y * 2 * np.pi
    field = np.sin(p * 2 + 2.2 * np.sin(q + 1.3 * np.sin(p))) + np.cos(q * 2 + 2.0 * np.sin(p * 1 + 0.9))
    swirl = smooth(0.0, 0.35, np.abs(field))
    save(folder, "Swirl", 0.95 - 0.8 * swirl + 0.06 * fine, 0.4 + 0.3 * fine, 1 - swirl, 4)

    wave = sum(np.sin(2 * np.pi * (kx * X + ky * Y) + ph) * am for kx, ky, ph, am in ((3, 1, 0.2, 1), (-2, 4, 1.7, 0.8), (5, -3, 2.6, 0.5), (7, 6, 0.9, 0.35), (-9, 5, 3.3, 0.25), (12, -8, 5.1, 0.15)))
    wave = (wave - wave.min()) / (wave.max() - wave.min())
    save(folder, "Water", 0.35 + 0.3 * wave, 0.2 + 0.1 * fine, wave, 10)

    fibre = noise(3, 6, 44)
    glow = 1 - 0.35 * ((X - 0.5) ** 2 + (Y - 0.5) ** 2) * 4
    save(folder, "Paper", np.clip((0.55 + 0.3 * fibre) * glow, 0, 1), 0.8 + 0.1 * fine, fibre, 1.5)
    print("wrote", len(os.listdir(folder)), "files to", os.path.abspath(folder))


if __name__ == "__main__":
    main()
