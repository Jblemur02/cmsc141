"""Draws the leaf cards: pictures with a see-through background that trees and weeds are built from.
   python cards.py <folder>"""
import math, os, random, sys
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

SIZE, OVER = 1024, 2
FULL = SIZE * OVER


def canvas():
    img = Image.new('RGBA', (FULL, FULL), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def curve(a, b, bend, n=14):
    """Points from a to b, bowed sideways by bend."""
    dx, dy = b[0] - a[0], b[1] - a[1]
    return [(a[0] + dx * t - dy * bend * 4 * t * (1 - t), a[1] + dy * t + dx * bend * 4 * t * (1 - t)) for t in (i / n for i in range(n + 1))]


def blade(d, pts, wide, colour, tip=0.0):
    left, right = [], []
    for i, p in enumerate(pts):
        q, r = pts[min(i + 1, len(pts) - 1)], pts[max(i - 1, 0)]
        dx, dy = q[0] - r[0], q[1] - r[1]
        n = math.hypot(dx, dy) or 1
        w = wide * (1 - (i / (len(pts) - 1)) ** 1.6 * (1 - tip))
        left.append((p[0] - dy / n * w, p[1] + dx / n * w))
        right.append((p[0] + dy / n * w, p[1] - dx / n * w))
    d.polygon(left + right[::-1], fill=colour)


def tone(rgb, k, jitter=10):
    return tuple(max(0, min(255, int(c * k + random.uniform(-jitter, jitter)))) for c in rgb) + (255,)


def maple(d, x, y, size, turn, colour, dark):
    lobes = [(0, 1.0), (48, 0.86), (-48, 0.86), (100, 0.56), (-100, 0.56), (145, 0.3), (-145, 0.3)]
    pts = []
    for a, r in sorted(lobes):
        for off, k in ((-24, 0.34), (-10, 0.66), (0, 1.0), (10, 0.66)):
            t = math.radians(a + off + turn)
            pts.append((x + math.sin(t) * size * r * k, y - math.cos(t) * size * r * k))
    d.polygon(pts, fill=colour)
    for a, r in lobes:
        t = math.radians(a + turn)
        d.line([(x, y), (x + math.sin(t) * size * r * 0.85, y - math.cos(t) * size * r * 0.85)], fill=dark, width=max(2, int(size * 0.03)))
    t = math.radians(180 + turn)
    d.line([(x, y), (x + math.sin(t) * size * 0.6, y - math.cos(t) * size * 0.6)], fill=dark, width=max(3, int(size * 0.04)))


def leaves():
    img, d = canvas()
    c = FULL / 2
    for _ in range(9):
        a = random.uniform(0, math.tau)
        d.line(curve((c, c), (c + math.cos(a) * c * 0.8, c + math.sin(a) * c * 0.8), random.uniform(-0.1, 0.1)), fill=(70, 52, 40, 255), width=9)
    for i in range(95):
        a, r = random.uniform(0, math.tau), math.sqrt(random.random()) * c * 0.80
        k = 0.5 + 0.6 * i / 95
        maple(d, c + math.cos(a) * r, c + math.sin(a) * r, random.uniform(105, 185), random.uniform(0, 360), tone((205, 200, 196), k * random.uniform(0.8, 1.15), 5), tone((150, 144, 140), k, 4))
    return img


def needles():
    img, d = canvas()
    c = FULL / 2
    stem = curve((c, FULL * 0.99), (c + 30, FULL * 0.05), 0.03, 30)
    twigs = []
    for i in range(3, 30):
        for s in (-1, 1):
            p = stem[i]
            reach = FULL * 0.44 * (1 - i / 31) ** 0.55 * random.uniform(0.75, 1.05) * min(1, 0.45 + i / 9)
            twigs.append(curve(p, (p[0] + s * reach, p[1] - reach * random.uniform(0.35, 0.65)), 0.05 * s, 16))
    random.shuffle(twigs)
    twigs.append(stem)
    for k, path in enumerate(twigs):
        shade = 0.55 + 0.6 * k / len(twigs)
        d.line(path, fill=(66, 50, 36, 255), width=9 if path is not stem else 18)
        for i in range(len(path) - 1):
            a, b = path[i], path[i + 1]
            dx, dy = b[0] - a[0], b[1] - a[1]
            n = math.hypot(dx, dy) or 1
            for step in range(max(2, int(n / 8))):
                t = step / max(2, int(n / 8))
                p = (a[0] + dx * t, a[1] + dy * t)
                for s in (-1, 1):
                    long = random.uniform(48, 82)
                    ux, uy = dx / n * 0.75 - dy / n * 0.66 * s, dy / n * 0.75 + dx / n * 0.66 * s
                    blade(d, [p, (p[0] + ux * long * 0.5, p[1] + uy * long * 0.5), (p[0] + ux * long, p[1] + uy * long)], 4.6, tone((74, 96, 58), shade * random.uniform(0.75, 1.25), 7))
    return img


def weeds():
    img, d = canvas()
    for i in range(150):
        x = FULL * (0.5 + random.gauss(0, 0.13))
        lean = random.gauss(0, 0.17) + (x / FULL - 0.5) * 0.9
        tall = FULL * random.uniform(0.35, 0.95) * (1 - abs(x / FULL - 0.5) * 0.8)
        dry = random.random() < 0.3
        k = 0.5 + 0.6 * i / 150
        blade(d, curve((x, FULL), (min(max(x + lean * tall, 30), FULL - 30), FULL - tall), random.uniform(-0.14, 0.14)), random.uniform(7, 15), tone((150, 134, 86) if dry else (94, 116, 58), k, 9))
    for i in range(16):
        x = FULL * (0.5 + random.gauss(0, 0.1))
        end = (min(max(x + random.gauss(0, 0.26) * FULL, 160), FULL - 160), FULL * random.uniform(0.45, 0.88))
        path = curve((x, FULL), end, random.uniform(-0.15, 0.15))
        d.line(path, fill=(88, 92, 50, 255), width=8)
        for s in (-0.8, 0.0, 0.8):
            a = math.atan2(path[-1][1] - path[-3][1], path[-1][0] - path[-3][0]) + s
            long = random.uniform(100, 170)
            blade(d, [(end[0] + math.cos(a) * long * t, end[1] + math.sin(a) * long * t) for t in (0, 0.25, 0.5, 0.75, 1)], 0, (0, 0, 0, 0))
            pts = [(end[0] + math.cos(a + side * 0.42 * math.sin(math.pi * t)) * long * t, end[1] + math.sin(a + side * 0.42 * math.sin(math.pi * t)) * long * t) for side, ts in ((1, (0, .2, .4, .6, .8, 1)), (-1, (.8, .6, .4, .2))) for t in ts]
            d.polygon(pts, fill=tone((84, 118, 52), random.uniform(0.75, 1.15), 8))
    return img


def finish(img, folder, name):
    img = img.resize((SIZE, SIZE), Image.LANCZOS)
    rgba = np.asarray(img).astype(np.float32)
    # Bleed colour outwards so edges do not go dark when the picture is shrunk.
    rgb, a = rgba[..., :3], rgba[..., 3:] / 255
    fill, weight = rgb * a, a
    for r in (2, 6, 18, 60):
        f, w = gaussian_filter(fill, (r, r, 0)), gaussian_filter(weight, (r, r, 0))
        weight = np.where(weight > 0.02, weight, w)
        fill = np.where(a > 0.02, fill, np.where(fill.sum(-1, keepdims=True) > 1, fill, f))
    out = fill / np.maximum(weight, 1e-3)
    Image.fromarray(np.dstack([np.clip(out, 0, 255), rgba[..., 3]]).astype(np.uint8), 'RGBA').save(os.path.join(folder, f'T_{name}_C.png'), optimize=True)


if __name__ == '__main__':
    for i, (name, draw) in enumerate({'Leaves': leaves, 'Needles': needles, 'Weeds': weeds}.items()):
        random.seed(40 + i)
        finish(draw(), sys.argv[1], name)
