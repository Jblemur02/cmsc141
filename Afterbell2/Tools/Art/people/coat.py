"""Fur as pictures: unwraps a body, then paints every point of it in space, with hairs that lie the way the animal's coat does.

Writes T_<set>_C, _N and _M like the other surfaces: colour, normal, and occlusion / roughness / height."""
import bpy
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt, map_coordinates


def unwrap(piece, margin=.004, angle=70):
    """Gives a piece its own place on a picture, nothing twice. Fills piece.uv."""
    import math
    me = bpy.data.meshes.new("u"); me.from_pydata([tuple(p) for p in piece.v], [], [list(map(int, q)) for q in piece.f]); me.update(); o = bpy.data.objects.new("u", me); bpy.context.scene.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o; o.select_set(True); bpy.ops.object.mode_set(mode="EDIT"); bpy.ops.mesh.select_all(action="SELECT"); bpy.ops.uv.smart_project(angle_limit=math.radians(angle), island_margin=margin, area_weight=.3); bpy.ops.object.mode_set(mode="OBJECT")
    a = np.zeros(len(me.loops) * 2, np.float32); me.uv_layers[0].data.foreach_get("uv", a); a = a.reshape(-1, 2); piece.uv = [a[p.loop_start:p.loop_start + p.loop_total].astype(float) for p in me.polygons]; bpy.data.objects.remove(o); return piece


def spread(piece, values, size):
    """Carries numbers from the corners of a piece onto its picture. Returns the picture and which texels are covered."""
    values = np.asarray(values, np.float32); out = np.zeros((size, size, values.shape[1]), np.float32); hit = np.zeros((size, size), bool)
    for q, c in zip(piece.f, piece.uv):
        for k in range(1, len(q) - 1):
            i = [q[0], q[k], q[k + 1]]; t = np.array([c[0], c[k], c[k + 1]]) * size - .5; t[:, 1] = size - 1 - t[:, 1]; lo = np.maximum(np.floor(t.min(0)).astype(int) - 1, 0); hi = np.minimum(np.ceil(t.max(0)).astype(int) + 2, size); d = (t[1, 0] - t[0, 0]) * (t[2, 1] - t[0, 1]) - (t[2, 0] - t[0, 0]) * (t[1, 1] - t[0, 1])
            if abs(d) < 1e-9:
                continue
            x, y = np.meshgrid(np.arange(lo[0], hi[0]), np.arange(lo[1], hi[1])); u = ((x - t[0, 0]) * (t[2, 1] - t[0, 1]) - (t[2, 0] - t[0, 0]) * (y - t[0, 1])) / d; w = ((t[1, 0] - t[0, 0]) * (y - t[0, 1]) - (x - t[0, 0]) * (t[1, 1] - t[0, 1])) / d; m = (u >= -.02) & (w >= -.02) & (u + w <= 1.02)
            if m.any():
                u, w = u[m][:, None], w[m][:, None]; out[y[m], x[m]] = values[i[0]] * (1 - u - w) + values[i[1]] * u + values[i[2]] * w; hit[y[m], x[m]] = True
    return out, hit


NOISE = np.random.default_rng(77).random((96, 96, 96)).astype(np.float32)


def noise(p, cell):
    """Soft noise at points in centimetres, 0 to 1. `cell` is the size of its grain."""
    return map_coordinates(NOISE, (np.asarray(p) / cell).T, order=1, mode="grid-wrap")


def streaks(p, way, cell, length, steps=11):
    """Noise drawn out along `way`: strands about `cell` wide and `length` long."""
    s = np.zeros(len(p), np.float32)
    for k in np.linspace(-.5, .5, steps):
        s += noise(p + way * (k * length), cell)
    s /= steps; m, d = s.mean(), s.std(); return np.clip(.5 + (s - m) / (d * 4.5), 0, 1)


def paint(piece, way, extra, colour, folder, name, size=2048, hair=(.32, 5.0), tuft=(1.5, 9.0), depth=1.0, rough=(.62, .22), quality=84):
    """`way`: how the hair lies at every vertex. `extra`: more numbers per vertex, handed to `colour(P, N, extra, tuft, strand)` in linear light."""
    from dress import normals
    n = normals(piece.v, piece.f); pic, hit = spread(piece, np.hstack([piece.v * 100, n, way, extra]), size); at = np.argwhere(hit); v = pic[hit]; P, N, W, X = v[:, :3], v[:, 3:6], v[:, 6:9], v[:, 9:]
    N = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-6); W = W - N * (W * N).sum(1, keepdims=True); W /= np.maximum(np.linalg.norm(W, axis=1, keepdims=True), 1e-6)
    lean = np.stack([noise(P + 40 * k, 6.0) for k in range(1, 4)], 1) - .5; W = W + (lean - N * (lean * N).sum(1, keepdims=True)) * .55; W /= np.linalg.norm(W, axis=1, keepdims=True)  # no coat is combed that well
    big, fine, thin = streaks(P, W, *tuft), streaks(P + 13.7, W, *hair), streaks(P + 31.1, W, hair[0] * .55, hair[1] * .6, 7); h = .46 * big + .36 * fine + .18 * thin
    c = np.clip(np.asarray(colour(P, N, X, big, fine * .65 + thin * .35)), 0, 1) * np.interp(h, [.12, .5, .85], [.50, 1.0, 1.30])[:, None]
    C, H = np.zeros((size, size, 3), np.float32), np.zeros((size, size), np.float32); C[hit] = c; H[hit] = h
    fill = distance_transform_edt(~hit, return_distances=False, return_indices=True); C, H = C[tuple(fill)], H[tuple(fill)]
    dx, dy = np.gradient(H, axis=1), np.gradient(H, axis=0); s = 2.4 * depth * size / 2048; nx, ny, nz = -dx * s, -dy * s, np.ones_like(H); l = np.sqrt(nx * nx + ny * ny + nz * nz)
    save = lambda k, a, q: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(f"{folder}/T_{name}_{k}.jpg", quality=q)
    srgb = np.where(C <= .0031308, C * 12.92, 1.055 * np.maximum(C, 1e-6) ** (1 / 2.4) - .055); save("C", srgb, quality); save("N", np.stack([nx / l, ny / l, nz / l], 2) * .5 + .5, quality)
    half = lambda a: a.reshape(size // 2, 2, size // 2, 2).mean((1, 3)); save("M", np.stack([.55 + .45 * half(H), rough[0] + rough[1] * (1 - half(H)), half(H)], 2), quality); return hit.mean()


def stripes(folder, name="Stripes", size=512, seed=9):
    """A caravan blanket: broad bands in five colours, woven, with a stepped line in two of them."""
    srgb = lambda c: np.where(c <= .0031308, c * 12.92, 1.055 * np.maximum(c, 1e-6) ** (1 / 2.4) - .055)

    def normal(h, k):
        a, b = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .5 * k, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .5 * k; q = 1 / np.sqrt(a * a + b * b + 1); return np.stack([-a * q, -b * q, q], -1)

    rng = np.random.default_rng(seed); x, y = np.meshgrid(np.arange(size) / size, np.arange(size) / size); ink = {"r": (.36, .055, .030), "o": (.60, .235, .050), "c": (.66, .55, .37), "b": (.035, .075, .115), "k": (.030, .024, .022)}
    plan = [("r", .15), ("k", .02), ("c", .06), ("b", .09), ("c", .02), ("o", .12), ("k", .02), ("r", .06), ("c", .10), ("k", .02), ("b", .13), ("o", .05), ("c", .03), ("k", .02), ("r", .11)]; e = np.r_[0, np.cumsum([w for _, w in plan])]; e /= e[-1]; edge = y + .0015 * np.sin(x * 2 * np.pi * 9); i = np.clip(np.searchsorted(e, edge % 1, side="right") - 1, 0, len(plan) - 1); c = np.array([ink[k] for k, _ in plan])[i]
    for band, tone in ((8, "k"), (5, "c")):  # stepped diamonds on the pale and the orange band
        a, b = e[band], e[band + 1]; v = (y - a) / (b - a); step = np.floor(np.abs(((x * 12) % 1) - .5) * 8) / 8; m = (v > 0) & (v < 1) & (np.abs(np.abs(v - .5) - (.42 - step * .8)) < .10); c[m] = ink[tone]
    t = 64; warp, weft = np.sin(x * 2 * np.pi * t), np.sin(y * 2 * np.pi * t * 1.5); over = np.sign(np.sin(x * np.pi * t) * np.sin(y * np.pi * t * 1.5)); h = .5 + .25 * np.where(over > 0, np.abs(warp), np.abs(weft)) + .1 * rng.random((size, size)); from scipy.ndimage import gaussian_filter; h = gaussian_filter(h, .8, mode="wrap"); c = c * (.62 + .55 * h)[..., None] * (1 + .10 * gaussian_filter(rng.normal(0, 1, (size, size)), (1, 14), mode="wrap") * 5)[..., None]
    save = lambda k, a: Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)).save(f"{folder}/T_{name}_{k}.jpg", quality=90); save("C", srgb(np.clip(c, 0, 1))); save("N", normal(h, 3.0) * .5 + .5); save("M", np.stack([.6 + .4 * h, np.full_like(h, .86), h], 2))
