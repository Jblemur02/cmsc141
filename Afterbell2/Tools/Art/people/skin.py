"""Paints skin: one 2048 colour picture (alpha carries roughness) and one relief picture in the body's own texture layout."""
import numpy as np
from PIL import Image
from scipy import ndimage


def noise(rng, n, scale):
    a = rng.random((max(2, n // scale) + 3,) * 2).astype(np.float32)
    return ndimage.zoom(a, n / (a.shape[0] - 3), order=1)[:n, :n]


def atlas(h, size=2048):
    """Rest position and normal of the skin at every pixel."""
    key = {}
    pos, nrm, hit = np.zeros((size, size, 3), np.float32), np.zeros((size, size, 3), np.float32), np.zeros((size, size), bool)
    import dress
    faces = [[c[0] for c in q] for q in h.groups["body"]]; n = dress.normals(h.v, faces)
    for q in h.groups["body"]:
        for t in ((0, 1, 2), (0, 2, 3)) if len(q) == 4 else ((0, 1, 2),):
            uv = np.array([h.vt[q[i][1]] for i in t]) * [size, -size] + [0, size]; v = [q[i][0] for i in t]
            lo, hi = np.floor(uv.min(0)).astype(int) - 1, np.ceil(uv.max(0)).astype(int) + 2
            lo, hi = np.maximum(lo, 0), np.minimum(hi, size)
            if (hi <= lo).any():
                continue
            X, Y = np.meshgrid(np.arange(lo[0], hi[0]) + .5, np.arange(lo[1], hi[1]) + .5)
            a, b, c = uv; d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
            if abs(d) < 1e-9:
                continue
            w1 = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / d; w2 = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / d; w0 = 1 - w1 - w2
            m = (w0 > -.02) & (w1 > -.02) & (w2 > -.02)
            y, x = np.nonzero(m); y += lo[1]; x += lo[0]
            W = np.stack([w0[m], w1[m], w2[m]], 1)
            pos[y, x] = W @ h.v[v]; nrm[y, x] = W @ n[v]; hit[y, x] = True
    i = ndimage.distance_transform_edt(~hit, return_distances=False, return_indices=True)
    return pos[i[0], i[1]], nrm[i[0], i[1]], hit


def paint(h, path, tone=(0.47, 0.30, 0.21), brow=(0.05, 0.035, 0.03), beard=0.0, age=0.0, blush=0.6, seed=1, size=2048, lips=(0.52, 0.26, 0.22), scar=False, brow_thick=1.0, liner=0.0, goatee=0.0):
    """`tone` and the rest are screen colours, as picked from a photo."""
    rng = np.random.default_rng(seed); P, N, hit = atlas(h, size); x, y, z = P[..., 0], P[..., 1], P[..., 2]
    S = lambda v, a, b: np.clip((v - a) / (b - a), 0, 1) ** 2 * (3 - 2 * np.clip((v - a) / (b - a), 0, 1))
    eye = {s: h.cube("joint-l-eye" if s > 0 else "joint-r-eye") for s in (1, -1)}
    mouth = h.tail["oris01"] * .8 + h.tail["oris05"] * .2; mouth = np.array([mouth[0], 0, mouth[2]]); k = h.size / 1.83
    fine = noise(rng, size, 3); mid = noise(rng, size, 14); wide = noise(rng, size, 90)
    c = np.ones((size, size, 3), np.float32) * np.array(tone, np.float32)
    c *= (1 + (wide - .5) * .16 + (mid - .5) * .10 + (fine - .5) * .07)[..., None]
    head = S(z, h.head["neck01"][2] - .02, h.head["neck01"][2] + .03)
    red = np.array([1.12, .86, .82], np.float32)
    def tint(mask, by):
        nonlocal c
        c = c * (1 + mask[..., None] * (np.array(by, np.float32) - 1))
    front = S(N[..., 0], .1, .5)
    for s in (1, -1):
        e = eye[s]; d = np.sqrt((y - e[1] * 1.25) ** 2 + (z - e[2] + .032) ** 2)
        tint((1 - S(d, .004, .03)) * front * head * blush, red)
        ex, ez = np.abs(y - e[1]) / .021, (z - e[2]) / .0135; socket = np.clip(1.5 - np.hypot(ex, ez), 0, 1) * front * head
        tint(socket, (.78, .72, .72))
        lid = np.clip(1.0 - np.abs(np.hypot(ex * 1.32, ez * 1.55) - 1.0) * 6.5, 0, 1) * front * head
        tint(lid * (.40 + .55 * liner), (.35, .30, .30))
        # Brow: an arc of short strokes above the eye.
        u = ((y * s) - e[1] * s + .021) / .046; arch = e[2] + .0175 + .0065 * np.sin(np.clip(u, 0, 1) * 2.3) - .0035 * np.clip(u - .72, 0, 1) * 4
        t = np.clip(1 - np.abs(z - arch) / (.0052 * brow_thick * (1.05 - .65 * np.clip(u, 0, 1))), 0, 1) * S(u, -.10, .08) * (1 - S(u, .92, 1.08)) * front * head
        hair = S(t + (noise(rng, size, 2) - .5) * .45, .18, .75)
        c = c * (1 - hair[..., None] * .92) + np.array(brow, np.float32) * hair[..., None] * .92
    nose = np.exp(-(((y) / .016) ** 2 + ((z - (mouth[2] + .032)) / .014) ** 2)) * front * head; tint(nose * blush * .35, red)
    ears = head * S(np.abs(y), .070, .078); tint(ears * .6, red)
    # Lips follow the crease of the mouth.
    my = np.abs(y - mouth[1]) / (.0255 * k); lipz = (z - mouth[2]) / k
    up, down = .0118 * np.sqrt(np.clip(1 - my ** 2, 0, 1)) * (1 - .22 * np.exp(-(y / .004) ** 2)), .0135 * np.sqrt(np.clip(1 - my ** 1.8, 0, 1))
    lip = np.where(lipz > 0, S(up - lipz, -.0012, .0014), S(down + lipz, -.0012, .0018)) * (my < 1) * front * head
    c = c * (1 - lip[..., None] * .8) + (np.array(lips, np.float32) * (.9 + .2 * mid)[..., None]) * lip[..., None] * .8
    tint(np.exp(-(lipz / .0013) ** 2) * (my < 1.02) * front * head, (.42, .36, .36))
    if beard:
        jaw = head * S(mouth[2] + .022 - z + .35 * np.clip(np.abs(y) - .035, 0, 1) , -.012, .012) * S(x, h.head["head"][0] - .01, h.head["head"][0] + .03) * (1 - lip)
        grain = rng.random((size, size)).astype(np.float32); stub = jaw * (.35 + .65 * grain) * (.55 + .45 * S(wide, .3, .7)) * .55 * beard; c = c * (1 - stub[..., None]) + np.array(brow, np.float32) * 1.6 * stub[..., None]
    if goatee:  # a trimmed moustache that turns down at the corners, and a patch on the chin
        ay = np.abs(y) / k; q = lipz; line = .0145 - .32 * np.clip(ay - .012, 0, 1) - .9 * np.clip(ay - .024, 0, 1); lache = np.clip(1.25 - np.abs(q - line) / (.0052 + .05 * np.clip(ay - .02, 0, 1)), 0, 1) * (1 - S(ay, .030, .036)) * S(ay, .0008, .004)
        chin = S(-q, .0165, .021) * (1 - S(ay, .010 + .20 * np.clip(-q - .018, 0, .05), .017 + .20 * np.clip(-q - .018, 0, .05))) * (1 - S(-q, .050, .062))
        grow = np.clip(np.maximum(lache, chin), 0, 1) * front * head * (1 - lip); strand = ndimage.gaussian_filter(rng.random((size, size)).astype(np.float32), (2.2, .6)); strand = (strand - strand.mean()) / strand.std()
        hair = S(grow + strand * .16 - .12, .15, .62) * goatee; c = c * (1 - hair[..., None] * .93) + np.array(brow, np.float32) * hair[..., None] * .93
    if age:
        lines = np.clip(np.sin(z * 900 + wide * 5) - .55, 0, 1) * S(z, eye[1][2] + .03, eye[1][2] + .045) * front * age; tint(lines, (.72, .68, .68))
        tint(S(mid, .72, .9) * age * .35, (.78, .74, .72))
    hand = [h.head["finger3-2.L"], h.head["finger3-2.R"]]
    for g in ("finger1-3", "finger2-3", "finger3-3", "finger4-3", "finger5-3"):
        for sd in "LR":
            tip = h.tail[f"{g}.{sd}"]; d = np.linalg.norm(P - tip, axis=-1); tint((1 - S(d, .008, .02)) * .5, (1.08, .92, .90))
    if scar:
        d = np.abs((y + .036) - (z - eye[-1][2]) * .35); m = np.clip(1 - d / .0018, 0, 1) * S(z, eye[-1][2] - .035, eye[-1][2] - .028) * (1 - S(z, eye[-1][2] + .038, eye[-1][2] + .046)) * front * head; tint(m, (1.35, 1.25, 1.2))
    palm = np.zeros((size, size), np.float32)
    rough = .50 + .10 * (mid - .5) + .10 * (fine - .5) - .10 * lip - .06 * nose - .05 * front * head * S(z, eye[1][2] + .02, eye[1][2] + .05)
    Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).save(path + "_C.jpg", quality=92)
    relief = ndimage.gaussian_filter(rng.random((size, size)).astype(np.float32), 1.1); relief = (relief - relief.mean()) / relief.std() * .5 + ndimage.gaussian_filter(mid, 2) * .8
    relief -= lip * np.sin(y * 5200) * .5
    if age:
        relief -= lines * 2.2
    gy, gx = np.gradient(relief); nz = np.stack([-gx * .55, -gy * .55, np.ones_like(gx)], -1); nz /= np.linalg.norm(nz, axis=-1, keepdims=True)
    Image.fromarray(((nz * .5 + .5) * 255).astype(np.uint8)).resize((1024, 1024)).save(path + "_N.jpg", quality=90)
    m = np.stack([np.ones_like(rough), np.clip(rough, 0, 1), np.full_like(rough, .5)], -1); Image.fromarray((m * 255).astype(np.uint8)).resize((1024, 1024)).save(path + "_M.jpg", quality=88)


def eye_picture(path, iris=(0.20, 0.11, 0.05), glow=False, size=512):
    y, x = np.mgrid[0:size, 0:size].astype(np.float32); u, v = (x + .5) / size * 2 - 1, 1 - (y + .5) / size * 2; r = np.hypot(u, v); a = np.arctan2(v, u); rng = np.random.default_rng(5)
    S = lambda q, lo, hi: np.clip((q - lo) / (hi - lo), 0, 1)
    c = np.ones((size, size, 3), np.float32) * np.array([.80, .76, .72]); c *= (1 - .35 * S(r, .55, 1.0))[..., None]
    veins = S(noise(rng, size, 9), .75, .95) * S(r, .5, .9); c[..., 1:] *= (1 - .25 * veins)[..., None]
    ray = .75 + .5 * ndimage.gaussian_filter1d(rng.random(720), 1.5, mode="wrap")[((a + np.pi) / (2 * np.pi) * 719).astype(int)]
    R = .43; ir = np.array(iris) * (ray * (.75 + .9 * S(R - r, .02, .2) * (1 - S(R - r, .2, .3))))[..., None]
    k = (1 - S(r, R - .015, R + .02))[..., None]; c = c * (1 - k) + ir * k
    ring = np.exp(-((r - R) / .028) ** 2)[..., None]; c *= 1 - .75 * ring
    p = (1 - S(r, .165, .19))[..., None]; c = c * (1 - p) + .008 * p
    c *= (1 - .45 * S(v, .12, .55))[..., None]
    Image.fromarray((np.clip(c, 0, 1) * 255).astype(np.uint8)).save(path, quality=93)
