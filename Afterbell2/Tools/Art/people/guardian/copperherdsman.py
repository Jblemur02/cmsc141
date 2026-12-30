"""The Copper Herdsman: he counted them every evening, and one was missing. He wears its face, beaten out of copper, and its hide, and among the bells
at his belt hangs the one that belonged to it, tied up in cloth so that it stays silent."""
import math
import numpy as np
import person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, lay, surface

LOOK, SHARES = "CopperHerdsman", (.93, .225, .075)
FABRIC.update({
    "copperherdsman_copper": ("Bronze", (1.15, .64, .44), .74, 1, 1), "copperherdsman_dull": ("Bronze", (.74, .45, .33), .95, 1, 1), "copperherdsman_green": ("Bronze", (.42, .68, .57), 1.15, .6, 1), "copperherdsman_mane": ("Hair", (.060, .036, .024), .75, 0, 1), "copperherdsman_hide": ("Hide", (.35, .295, .22), 1.0, 0, 1), "copperherdsman_patch": ("Hide", (.10, .055, .034), 1.0, 0, 1),
    "copperherdsman_lock": ("Hair", (.37, .31, .235), .85, 0, 1), "copperherdsman_brown": ("Hair", (.115, .062, .038), .85, 0, 1), "copperherdsman_maroon": ("Cloth", (.115, .020, .020), 1.0, 0, 1), "copperherdsman_horn": ("Bark", (6.5, 5.7, 4.5), .50, 0, 1), "copperherdsman_tip": ("Plain", (.030, .024, .020), .40, 0, 1), "copperherdsman_ember": ("Glow", (1.0, .30, .05), 4.5, 0, 0), "copperherdsman_deep": ("Plain", (.010, .008, .007), 1.0, 0, 0),
    "copperherdsman_raw": ("Plain", (.088, .058, .040), .95, 0, 1), "copperherdsman_scorch": ("Plain", (.018, .011, .008), .9, 0, 1), "copperherdsman_brass": ("Bronze", (1.7, 1.45, .85), .60, 1, 1),
})
COPPER, DULL, GREEN, MAROON, MANE = "copperherdsman_copper", "copperherdsman_dull", "copperherdsman_green", "copperherdsman_maroon", "copperherdsman_mane"
POLL, TILT = (.100, 0, 1.868), 60       # where the mask begins above his forehead, and how steeply its face hangs


def bar(name, line, wide, thick, out, mat, follow="body", chamfer=.22, keep=1.0, per=4, rough=0.0, seed=0):
    """A beam whose width, thickness and broad side may change from point to point of a smoothed line."""
    n = len(line); line = smooth_line(line, per) if n > 2 else np.asarray(line, float); u, w = np.linspace(0, 1, len(line)), np.linspace(0, 1, n)
    fit = lambda a, k: a if np.ndim(a) < k else np.interp(u, w, a) if k == 1 else np.stack([np.interp(u, w, c) for c in np.transpose(a)], 1)
    return beam(name, line, fit(wide, 1), fit(thick, 1), fit(out, 2), mat, follow, chamfer, keep, 1, rough, seed) if per > 1 else beam(name, line, wide, thick, out, mat, follow, chamfer, keep, 1, rough, seed)


def crust(p, field, mat, lift=.0022, name="patch", light=.3, soft=.35):
    """A thin skin of something else where `field(points)` is above zero. It is cut along the zero line itself, so its edge does not show the grid below it."""
    s = np.asarray(field(p.v), float); s = np.where(np.abs(s) < 1e-3, 1e-3, s); n = normals(p.v, p.f); V, S, W, seen, made, F, U = [], [], [], {}, {}, [], []; bones = getattr(p, "bones", None); tone = getattr(p, "tone", np.ones(len(p.v)))
    def point(i, j=None):
        key = i if j is None else (min(i, j), max(i, j)); at = seen if j is None else made
        if key not in at:
            at[key] = len(V); k = 0.0 if j is None else s[i] / (s[i] - s[j]); j = i if j is None else j; V.append((p.v[i] * (1 - k) + p.v[j] * k, n[i] * (1 - k) + n[j] * k, tone[i] * (1 - k) + tone[j] * k)); S.append(s[i] if i == j else 0.0); W.append(None if bones is None else bones[i] * (1 - k) + bones[j] * k)
        return at[key]
    for f, uv in zip(p.f, p.uv if p.uv is not None else [np.zeros((len(f), 2)) for f in p.f]):
        if not any(s[i] > 0 for i in f):
            continue
        q, u, uv = [], [], np.asarray(uv, float)
        for a in range(len(f)):
            i, j = f[a], f[(a + 1) % len(f)]
            if s[i] > 0:
                q.append(point(i)); u.append(uv[a])
            if s[i] * s[j] < 0:
                k = s[i] / (s[i] - s[j]); q.append(point(i, j)); u.append(uv[a] * (1 - k) + uv[(a + 1) % len(f)] * k)
        F.append(q); U.append(np.array(u))
    v, m, t = (np.array(x) for x in zip(*V)); q = Piece(name, v + norm(m) * (-.0008 + (lift + .0008) * smooth(np.array(S), 0, soft))[:, None], F, mat, p.follow, U if p.uv is not None else None, p.keep); q.tone = t; q.light = light
    if bones is not None:
        q.bones = np.array(W)
    return q


def make(_):
    o = Colossus(1.78, .9, 1.0, 24, (29, 27, 24), gender=1, age=.6, muscle=.85, weight=.55, height=.5, ideal=.4, details={"torso/torso-scale-horiz-incr": .5})
    clothes(o); leaves_(o); mask(o); mane(o); hide(o); bells(o); return o.done()


def carried(o, v):
    """Weights for what lies on the trunk and hangs over the legs: no arm ever pulls at it."""
    F = o.F; hip, top, knee = F["LegL"][0][2], F["Pelvis"][0][2] + .06, F["ShinL"][0][2]; z, y = v[:, 2], v[:, 1]; go = smooth(top - z, .02, top - knee) * .82; left = smooth(y, -.12, .12); shin = smooth(knee + .04 - z, 0, .34) * .40; up = smooth(z, F["Chest"][0][2] - .06, F["Chest"][0][2] + .11); w = np.zeros((len(z), len(person.ALL)))
    w[:, person.B["Chest"]] = up * (1 - go); w[:, person.B["Pelvis"]] = (1 - up) * (1 - go)
    for a, m in (("L", left), ("R", 1 - left)):
        w[:, person.B["Leg" + a]] = go * m * (1 - shin); w[:, person.B["Shin" + a]] = go * m * shin
    return w


def clothes(o):
    H = o.H; K = H["lowerleg01.L"][2]; o.trousers("copperherdsman_raw", 1.55, .045); o.top(MAROON, 1.45, .016, .026, keep=.4); o.coat(MAROON, K - .02, 1.42, 26, 9, .06, rows=30, cols=120); shoe = o.boots("copperherdsman_patch", .62, .007, .008); o.gloves("leather"); rng = np.random.default_rng(6); shade(o.skirt, lambda v: .55 + .45 * smooth(v[:, 2], K - .02, K + .30))
    for s, sg in (("L", 1), ("R", -1)):
        # Fur round his forearms and shins, tied on with thongs.
        for a, b, lo, hi, m, L, r, f, wide in ((H["lowerarm01." + s], H["wrist." + s], .22, .92, 190, (.045, .085), (.054, .040), "Fore" + s, .013), (H["lowerleg01." + s], H["foot." + s], .16, .88, 280, (.060, .115), (.074, .062), "Shin" + s, .016)):
            d = norm(b - a); x = norm(np.cross(d, [0, 1.0, 0])); y = np.cross(d, x); g, u = rng.uniform(0, TAU, m), np.sort(rng.uniform(lo, hi, m)); n = np.outer(np.cos(g), x) + np.outer(np.sin(g), y); R = np.interp(u, [lo, hi], r); p = a + np.outer(u, b - a) + n * R[:, None]; o.add(pelt("fur", MANE, p, n, d + [0, 0, -.35], L, wide, .005, 11 + sg, f, .22, .5, 4, .22, tone=(.5, 1.0)))
            q = lathe(a + (b - a) * lo, d, [(r[0] - .004, 0), (r[0] + .004, .01), (r[1] + .004, np.linalg.norm(b - a) * (hi - lo) - .01), (r[1] - .004, np.linalg.norm(b - a) * (hi - lo))], "copperherdsman_patch", f, 18, "under"); o.add(q)
            for k in np.linspace(lo + .10, hi - .08, 4):
                g = np.linspace(0, TAU, 21); c = a + (b - a) * k; rr = np.interp(k, [lo, hi], r) + .017; o.add(rod("thong", c + np.outer(np.cos(g) * rr, x) + np.outer(np.sin(g) * rr, y) + np.outer(np.cos(g + k * 9) * .014, d), .0042, 5, "leather", f, False))
        # Copper on the toes, like hooves.
        foot = shoe.v[(shoe.v[:, 2] < .085) & (shoe.v[:, 1] * sg > 0)]; c0 = foot.mean(0) * [1, 1, 0]; x = np.linalg.svd((foot - foot.mean(0))[:, :2], full_matrices=False)[2][0]; x = np.r_[x * np.sign(x[0]), 0]; y = np.array([-x[1], x[0], 0]); end = float(((foot - c0) @ x).max()); toes = ((foot - c0) @ y)[(foot - c0) @ x > end - .10]; mid = float(toes.max() + toes.min()) / 2; big = float(np.ptp(toes)) / 2 + .015
        m_, k_ = 16, 11; u = np.linspace(0, 1, k_); g = np.linspace(0, TAU, m_, endpoint=False); wide = np.interp(u, [0, .12, .45, .75, .92, 1], [.74, .96, 1.0, .90, .60, .18]) * big * .5; tall = np.interp(u, [0, .10, .30, .60, .88, 1], [.084, .102, .096, .076, .050, .022]); along = -.135 + .168 * u
        for e in (1, -1):
            c, d_ = np.cos(g), np.sin(g); rows = [c0 + x * (end + along[i] - .012 * max(d_[j], 0) * (u[i] > .5)) + y * (mid + e * (wide[i] + .0015) + wide[i] * np.sign(c[j]) * abs(c[j]) ** .75) + UP * (-.003 + tall[i] * max(d_[j], 0) ** .7 * (1 + .035 * math.sin(i * 2.2))) for i in range(k_) for j in range(m_)]; f = [[i * m_ + j, i * m_ + (j + 1) % m_, (i + 1) * m_ + (j + 1) % m_, (i + 1) * m_ + j] for i in range(k_ - 1) for j in range(m_)] + [list(range(m_))[::-1], [(k_ - 1) * m_ + j for j in range(m_)]]
            b_ = outside(Piece("hoof", np.array(rows), f, COPPER, "Foot" + s)); o.add(worn(b_, .010, .35, 1.0))
        q = 70; i = rng.uniform(0, 1, q); j = rng.uniform(-1, 1, q); p = c0 + np.outer(end - .185 + .070 * i, x) + np.outer(mid + j * .056, y) + np.outer(.138 - .038 * i - .050 * np.abs(j) ** 2.5, UP); n = norm(np.outer(.35 + 0 * i, x) + np.outer(j * .9, y) + np.outer(.75 + 0 * i, UP)); o.add(pelt("fur", MANE, p, n, x + [0, 0, -.55], (.045, .080), .015, .005, 31 + sg, "Foot" + s, .20, .7, 4, .18, tone=(.5, 1.0)))
    o.sash("leather", None, .080)
    # The rope he led it with, and the halter that is empty.
    hip = Round(o.t, [o.girdle.v, o.skirt.v], [0, 0, 0], UP, np.linspace(.62, o.waist + .02, 11), pad=.02, reach=.32, near=.03, ease=2)
    for k in range(4):
        g = np.linspace(0, TAU, 33); L = .125 + .014 * k; a = 1.02 + .035 * k + np.sin(g) * (.19 + .02 * k); z = o.waist - .03 - L + np.cos(g) * L; q = rod("lead", hip.point(a, z, .012 + .010 * (k % 2) + .012 * np.maximum(0, np.cos(g)) ** 3), .0085, 7, "ropestraw", "body", False); q.bones = carried(o, q.v); o.add(q)
    a = 1.05 + np.linspace(-.10, .10, 5); q = bar("tie", hip.point(a, np.full(5, o.waist - .055), .034), .030, .008, hip.point(a, np.full(5, o.waist), 1) * [1, 1, 0], "leather", "body", .3); q.bones = carried(o, q.v); o.add(q)


def leaf_row(at, h, n, L, W, seed, shift=0.0, skip=None, curl=.012, lift=.004):
    """One row of beaten leaves, each with a rib and its own bend. `at(a, h)` gives the points of the form they lie on; h counts downward."""
    r = np.random.default_rng(seed); a = (np.arange(n) + shift) * TAU / n + r.normal(0, .06 * TAU / n, n); h_ = h + r.normal(0, .004, n); keep = np.ones(n, bool) if skip is None else ~skip(a, h_); a, h_ = a[keep], h_[keep]; m = len(a); e = .006
    p = at(a, h_); d = at(a, h_ + e) - at(a, h_ - e); u = at(a + .02, h_) - at(a - .02, h_); row = lambda x: x / np.maximum(np.linalg.norm(x, axis=1, keepdims=True), 1e-9); d, u = row(d), row(u); N = row(np.cross(d, u)); N *= np.sign((N * (p - p.mean(0))).sum(1, keepdims=True)); yaw = r.normal(0, .09, m)[:, None]; d = row(d + u * yaw); u = row(np.cross(N, d)); s = r.uniform(.9, 1.12, m)[:, None]
    V, ks, ws, up, rib = [], [0, .22, .48, .74, .91, 1.0], [.50, .90, 1.0, .76, .40, .03], [.0, .25, .5, .76, .92, 1.0], [0, .7, 1, 1, .8, 0]; bend = r.uniform(.3, 1.7, m)[:, None]
    for k, w, z, h0 in zip(ks, ws, up, rib):
        for x in (-1, 0, 1):
            V.append(p + d * (L * k * s) + u * (x * W * .5 * w * s) + N * (lift - .004 + .017 * k + .0055 * (x == 0) * h0 + curl * bend * z ** 2.5 + .003 * r.normal(0, 1, (m, 1)) * z * x))
    V = np.stack(V, 1); B_ = V - N[:, None] * .0022; v = np.concatenate([V, B_], 1).reshape(-1, 3); f = []
    for i in range(5):
        for j in range(2):
            q = [3 * i + j, 3 * i + j + 1, 3 * i + 4 + j, 3 * i + 3 + j]; f += [q, [x + 18 for x in q[::-1]]]
    f += [[3 * i + a_, 3 * i + 3 + a_, 3 * i + 21 + a_, 3 * i + 18 + a_][::(-1 if a_ else 1)] for i in range(5) for a_ in (0, 2)]
    return v, f, m, np.repeat(p + d * L * .4, 36, 0), N, d, u


def scales(at, rows, name, follow, weights=None, skip=None, seed=0, green=0.0):
    """Leaves in rows, sorted into three metals: bright where hands and weather polish them, green where water stands."""
    out = {}; k0 = np.random.default_rng(seed)
    for i, (h, n, L, W) in enumerate(rows):
        v, f, m, c, N, d, u = leaf_row(at, h, n, L, W, seed + i, .5 * (i % 2), skip); g = noise(c[::36] * 100, 9, seed + 3) + k0.normal(0, .30, m) + green * i / len(rows); x = np.tile(np.array([(-1, 0, 1)[j % 3] for j in range(18)] * 2) * W * .5, m); y = np.tile(np.array([(0, .22, .48, .74, .91, 1)[j // 3] for j in range(18)] * 2) * L, m) + np.repeat(k0.uniform(0, 1, m), 36); uv = np.stack([x + np.repeat(k0.uniform(0, 1, m), 36), y], 1)
        a = v.reshape(m, 36, 3)[0]; n0 = np.cross(a[1] - a[0], a[4] - a[1]); F = [q[::-1] for q in f] if n0 @ N[0] < 0 else f
        for mat, on in ((COPPER, g < .10), (DULL, (g >= .10) & (g < .52)), (GREEN, g >= .52)):
            w = np.flatnonzero(on)
            if len(w):
                b = out.setdefault(mat, [[], [], [], [], [], 0]); ix = (w[:, None] * 36 + np.arange(36)).ravel(); b[0].append(v[ix]); b[1] += [[z + b[5] + 36 * j for z in q] for j in range(len(w)) for q in F]; b[2].append(uv[ix]); b[3].append(np.repeat(k0.uniform(.62, 1.0, len(w)), 36) * np.tile([.55, .6, .55, .72, .85, .72, .86, 1, .86, .92, 1, .92, 1, 1, 1, 1, 1, 1] + [.4] * 18, len(w))); b[4].append(c[ix]); b[5] += len(ix)
    done = []
    for mat, (v, f, uv, tone, c, _) in out.items():
        q = Piece(name, np.concatenate(v), f, mat, follow); uv = np.concatenate(uv); q.uv = [uv[z] * 5.0 for z in f]; q.tone = np.concatenate(tone); q.light = .15
        if weights is not None:
            q.bones = weights(np.concatenate(c))
        done.append(q)
    return done


def leaves_(o):
    """A coat of copper leaves that rings when he walks, and a cape of them on each shoulder."""
    t, H, w = o.t, o.H, o.waist; body = Round(t, [o.shirt.v[(np.abs(o.shirt.v[:, 1]) < .235)], o.skirt.v, o.girdle.v], [0, 0, 0], UP, np.linspace(.50, 1.44, 26), pad=.008, reach=.40, near=.03, ease=3); W = lambda c: carried(o, c); at = lambda a, h: body.point(np.asarray(a), -np.asarray(h) + 0.0, .0)
    chest = [(-z, n, .098, .074) for z, n in zip(np.arange(1.415, w + .03, -.058), (20, 21, 21, 21, 20, 20, 20))]; o.add(scales(at, chest, "leaf", "body", W, lambda a, h: (np.abs(np.sin(a)) * .235 > .175) & (-h > 1.335), 1, .15))
    flare = lambda a, h: body.point(np.asarray(a), -np.asarray(h), .012 + .10 * np.clip((w + np.asarray(h)) / .45, 0, 1) ** 1.7); low = [(-z, 22 + int(1.6 * i), .108, .080) for i, z in enumerate(np.arange(w - .060, .615, -.060))]; o.add(scales(flare, low, "leaf", "body", W, lambda a, h: np.minimum(a % TAU, TAU - a % TAU) < .16 + .10 * np.clip((w + h) / .4, 0, 1), 20, .55))
    for s, sg in (("L", 1), ("R", -1)):
        S, E = H["upperarm01." + s], H["lowerarm01." + s]; d = norm(E - S); d = norm(d + np.array([0, sg * .10, 0])); x = np.array([1.0, 0, 0]); x = norm(x - d * (x @ d)); y = np.cross(d, x); y = y if y[1] * sg > 0 else -y; R = lambda h: np.interp(h, [-.085, -.062, -.030, .02, .09, .17, .24], [.012, .062, .100, .118, .124, .130, .140])
        cape = lambda a, h, S=S, d=d, x=x, y=y: S + np.outer(np.asarray(h), d) + np.outer(np.cos(a) * R(h), x) * 1.02 + np.outer(np.sin(a) * R(h), y); o.add(scales(cape, [(-.066, 8, .070, .062), (-.040, 13, .078, .066), (-.004, 17, .084, .068), (.036, 18, .086, .068), (.076, 18, .088, .070), (.116, 19, .090, .070), (.156, 19, .094, .072)], "cape", "Shoulder" + s, None, lambda a, h: (np.sin(a) < -.30 - .0 * h) & (h > -.02), 40 + sg, .35))
        o.add(lathe(S - d * .078, -d, [(.030, -.012), (.036, -.004), (.030, .006), (.016, .012), (.012, .010), (0, .016)], "copperherdsman_brass", "Shoulder" + s, 16, "boss"))


def mask(o):
    """The face of the lost one. Sheet copper over a wooden form, riveted down the nose, patched on the cheek, and one horn put together again."""
    b = Block((-9, -18, -24), (50, 18, 8), .42); M = [(-5, 0, -9.5, 9.2, 6.5, 9), (2, 0, -9, 11.6, 8.8, 10.5), (9, 0, -9, 12.2, 9.4, 11), (15, 0, -9.2, 11.2, 9.4, 11), (22, 0, -9.4, 8.8, 8.6, 9.5), (30, 0, -9.4, 7.5, 7.5, 8.5), (37, 0, -9.2, 8.3, 7.8, 8.6), (42.5, 0, -9.6, 8.0, 7.0, 7.8), (46, 0, -10.4, 5.6, 4.6, 5.2)]
    b.add(Loft([(*r, 2.5, 2.4) for r in M], (0, 0, 1)), 1)
    for s in (1, -1):
        b.add(Loft([(6, s * 9.4, -3.6, 1.6, 1.5, 1.5), (10.5, s * 10.4, -2.6, 2.3, 2.2, 2.0), (15, s * 10.0, -2.8, 2.1, 1.8, 1.8), (19, s * 8.0, -4.2, 1.2, 1.0, 1.2)]), 2.2).add(Loft([(17, s * 9.8, -10, 1.6, 1.4, 1.6), (24, s * 8.4, -8.6, 1.5, 1.2, 1.4), (31, s * 7.0, -7.6, .9, .7, .9)]), 2.4)  # brow and cheek bone
        b.add(Ball((41, s * 5.0, -4.6), (4.2, 3.0, 2.9)), 2.0).add(Ball((1.5, s * 10.6, -7.5), (5.2, 3.4, 5.2)), 2.4)
        b.cut(Ball((14.6, s * 11.6, -5.4), (3.1, 3.6, 2.0), (1, s * -.18, -.16), (0, 0, 1)), .8).cut(Ball((42.6, s * 4.9, -2.4), (2.1, 1.15, 2.6), (1, s * .55, 0)), .7); b.add(Both(Ball((14.6, s * 11.2, -5.4), (4.3, 4.6, 3.1), (1, s * -.18, -.16)), Ball((14.6, s * 9.6, -5.2), (9, 3.3, 9))), .5).cut(Ball((14.6, s * 12.0, -5.4), (3.0, 4.4, 1.9), (1, s * -.18, -.16)), .5)
        b.cut(Line([(28, s * 9.4, -11.4), (34, s * 9.0, -12.6), (40, s * 9.0, -13.2), (45, s * 6.0, -13.4), (47.5, 0, -13.4)], [.35, .55, .65, .65, .65]), .5)
    b.cut(Ball((3, 0, -24), (16, 11.0, 14)), 1.0); b.ripple(lambda p: .20 * noise(p, 2.2, 3) + .30 * noise(p, 6, 4)); b.facet(4.2, 5, lambda p: .55 * smooth(noise(p, 9, 6), -.2, .5), .14)  # beaten
    b.cut(Line([(7, -4, 1.2), (12, -6.5, .6), (17, -6.0, .2), (22, -7.6, -1.6), (27, -7.0, -3.4)], [.05, .30, .38, .28, .05]), .3)  # a split over the right eye
    q = b.piece("mask", COPPER, 15000, "Head", 1); q.grain = 3.2; worn(q, .010, .45, 1.6); k = math.radians(TILT); X = np.array([math.cos(k), 0, -math.sin(k)]); Z = np.array([math.sin(k), 0, math.cos(k)]); R = np.stack([X, [0, 1.0, 0], Z]); P = lambda *p: np.asarray(POLL) + np.asarray(p, float) @ R * .01; o.P, o.R = P, R
    low = np.array(q.v); shade(q, lambda v: (1 - .35 * smooth(noise(v * 100, 5, 8), .05, .6)) * (1 - .55 * np.exp(-((v[:, 0] * 100 - 14.6) ** 2 + (np.abs(v[:, 1]) * 100 - 11) ** 2) / 9)))
    more = split(q, lambda c, n: noise(c * 100, 4.5, 9) + .5 * noise(c * 100, 1.7, 10) + 1.0 * smooth(-c[:, 2], .09, .16) + .4 * smooth(c[:, 0], .36, .46) > .62, GREEN, "mask")
    for p in more:
        p.v = np.asarray(POLL) + p.v @ R; o.add(p)
    F = surface([p for p in more]); on = lambda x, y, z=20: (lambda h: (np.array(h[0]), np.array(h[1])))(F.ray_cast(Vec(P(x, y, z)), Vec(-Z)))
    # Seams and rivets.
    for y0, n in ((2.4, 15), (-2.4, 15)):
        for x in np.linspace(-1, 36, n):
            h = on(x, y0 * (1 - .012 * x)); o.add(studs(h[0][None], (h[1] if h[1] @ Z > 0 else -h[1])[None], .0062, "copperherdsman_brass", "Head"))
    line = np.array([on(x, 0)[0] for x in np.linspace(-3, 37, 16)]); o.add(bar("ridge", line + Z * .003, .034, .007, Z, DULL, "Head", .35, per=2))
    h, n = zip(*[on(x, 0) for x in (8.5,)]); c = h[0] + Z * .006; o.add(lathe(c, Z, [(.040, -.006), (.042, .002), (.036, .006), (.030, .004), (.026, .008), (.012, .010), (0, .013)], "copperherdsman_brass", "Head", 24, "sun")); g = np.linspace(0, TAU, 13)[:-1]
    for a in g:  # a sun on its forehead, the mark of the herd
        u = X * math.cos(a) + np.array([0, 1.0, 0]) * math.sin(a); e = c + u * .064; e = e + Z * (((on(8.5 + 6.4 * math.cos(a), 6.4 * math.sin(a))[0] - e) @ Z) + .003); o.add(bar("ray", [c + u * .043 + Z * .000, e], [.012, .004], .004, Z, "copperherdsman_brass", "Head", .3))
    pts = [on(x, y)[0] + Z * .002 for x, y in ((24, 5.4), (27, 6.6), (31, 6.2), (31.5, 3.6), (27, 3.0), (24.2, 3.6))]; m = np.mean(pts, 0) + Z * .003; q = Piece("patch", np.array(pts + [m]), [[i, (i + 1) % 6, 6] for i in range(6)], "copperherdsman_brass", "Head"); q.f = q.f if normals(q.v, q.f)[6] @ Z > 0 else [x[::-1] for x in q.f]; o.add(q); o.add(studs(np.array(pts) * .86 + m * .14 + Z * .001, np.tile(Z, (6, 1)), .0046, IRON_, "Head"))
    ember = "copperherdsman_ember"
    for s in (1, -1):
        e = P(14.6, s * 8.7, -5.4); o.add(outside(Piece("dark", *o.t.ball(e, (.026, .020, .026), 12, 8), "copperherdsman_deep", "Head"))); o.add(outside(Piece("ember", *o.t.ball(P(14.9, s * 10.0, -5.5), (.0095, .0085, .0095), 12, 8), ember, "Head"))); ear(o, s)
    # The ring in its nose.
    c = P(46.4, 0, -5.8) + [.012, 0, -.026]; g = np.linspace(.42, TAU - .42, 27); o.add(rod("ring", c + np.stack([.012 * np.cos(g), np.sin(g) * .044, np.cos(g) * .044], 1), .0066, 8, "gold", "Head", False)); horns(o)


IRON_ = "rustiron"


def Vec(p):
    from mathutils import Vector
    return Vector([float(x) for x in p])


def ear(o, s):
    """Leather ears under the horns, hanging, with the herd's tag in the left one."""
    a = o.P(7.0, s * 12.0, -11.0); d = norm(np.array([-.22, s * .92, -.42])); n = norm(np.array([.90, s * .20, .10]) - d * (np.array([.90, s * .20, .10]) @ d)); u = np.cross(n, d); w = lambda v: .046 * np.interp(v, [0, .25, .6, .9, 1], [.42, .95, 1.0, .45, .04]); f = lambda x, v: a + d * (.165 * v)[:, None] + u * ((2 * x - 1) * w(v))[:, None] + n * (.030 * (2 * x - 1) ** 2 * np.interp(v, [0, .5, 1], [1.2, .8, .1]) - .030 * v ** 2)[:, None]
    e = Patch(f, a - n * .2, 11, 14); q = e.shell("ear", "leather", .006, "Head", 1, 30); shade(q, lambda v: 1 - .3 * smooth(noise(v * 100, 3, 5), 0, .5)); o.add(q); o.add(e.rim("hem", "leather", .0042, "Head", "rbl", 5)); m = 46; r = np.random.default_rng(3 + s); v = r.uniform(.06, .80, m); x = r.choice([.06, .94], m) + r.normal(0, .06, m); p = e.on(np.clip(x, 0, 1), v); o.add(pelt("fur", MANE, p, np.tile(n, (m, 1)), d + n * .2 - UP * .3, (.030, .065), .009, .003, 5 + s, "Head", .3, .7, 4, .25))
    if s > 0:
        p = e.on(np.array([.55]), np.array([.80]), .002)[0]; o.add(bar("tag", [p + n * .004, p + n * .004 - UP * .042], .028, .003, n, "copperherdsman_brass", "Head", .25)); o.add([bar("notch", [p + n * .006 - UP * z - u * .008, p + n * .006 - UP * z + u * .008], .003, .001, n, "copperherdsman_scorch", "Head") for z in (.014, .021, .028, .035)])


def horns(o):
    line = lambda s: smooth_line(np.array([(.060, .100, 1.812), (.052, .205, 1.812), (.058, .345, 1.832), (.090, .480, 1.900), (.145, .568, 2.010), (.190, .590, 2.130)]) * [1, s, 1], 10); grow = lambda n: np.interp(np.linspace(0, 1, n), [0, .10, .35, .65, .88, 1], [.0445, .0425, .0370, .0270, .0125, .0015])
    for s in (1, -1):
        l = line(s); n = len(l); r = grow(n) * (1 + .045 * np.sin(np.linspace(0, 1, n) * 74) * np.interp(np.linspace(0, 1, n), [0, .35, .5], [1, .6, 0])); break_ = 31 if s < 0 else n; parts = [(l[:break_], r[:break_], s)]
        if s < 0:  # the right one broke, and he mended it: the tip sits a little crooked in a copper sleeve
            tip = l[break_ - 1:]; c, k = tip[0], turn([1.0, 0, .2], 13); parts.append(((tip - c) @ k.T + c + [.004, 0, -.005], r[break_ - 1:] * .96, s))
        for p, w, _ in parts:
            q = rod("horn", p, w, 14, "copperherdsman_horn", "Head"); q.tone = np.interp(np.r_[np.repeat(w, 14), w[-1], w[0]], [.002, .012, .030, .0445], [.10, .35, .92, .70]); o.add(split(q, lambda c, n_: np.array([np.interp(x, [.0, .0445], [1, 0]) for x in np.sqrt(((c[:, None] - l[None]) ** 2).sum(2)).argmin(1) * -1.0 / n * .0445 + .0445]) > .80 + .05 * noise(c * 100, 1.5, 4), "copperherdsman_tip", "horn"))
        d = norm(l[4] - l[0]); o.add(lathe(l[1], d, [(.050, -.020), (.056, -.010), (.054, .004), (.049, .018), (.051, .026), (.046, .032)], DULL, "Head", 20, "socket"))
        if s < 0:
            c = l[break_ - 1]; d = norm(l[break_ + 2] - l[break_ - 4]); w = r[break_ - 1]; o.add(lathe(c - d * .032, d, [(w * 1.16, 0), (w * 1.24, .006), (w * 1.16, .012), (w * 1.12, .034), (w * 1.14, .052), (w * 1.20, .060), (w * 1.02, .066)], COPPER, "Head", 16, "sleeve")); x = norm(np.cross(d, UP)); y = np.cross(d, x)
            for z in (-.060, -.050, -.041, .046, .054):
                g = np.linspace(0, TAU, 17); o.add(rod("wire", c + d * z + np.outer(np.cos(g) * w * (1.16 - z), x) + np.outer(np.sin(g) * w * (1.16 - z), y), .0024, 5, "copperherdsman_brass", "Head", False))
        else:  # a strip of cloth tied to the other, for luck
            c = l[24]; rr = r[24]; d = norm(l[26] - l[22]); x = norm(np.cross(d, UP)); y = np.cross(d, x); g = np.linspace(0, TAU, 17)
            for z in (0, .012, .022):
                o.add(rod("ribbon", c + d * z + np.outer(np.cos(g) * rr * 1.1, x) + np.outer(np.sin(g) * rr * 1.1, y), .0065, 5, MAROON, "Head", False))
            for k, L in ((-.006, .21), (.014, .15)):
                u = np.linspace(0, 1, 9); p = c + d * (.010 + k) + np.stack([-.02 * u - .012 * np.sin(u * 6 + k * 90), .010 * np.sin(u * 5) + k * u, -rr - L * u], 1); o.add(Piece("ribbon", *(lambda z: (z.v, z.f))(o.t.strip("ribbon", p, (.4, 1, 0), .026, MAROON, thick=.003, curl=.05)), MAROON, "Head"))


def mane(o):
    """Behind the mask there is only hair: from between the horns down over the hump of his shoulders."""
    H = o.H; o.headskin("copperherdsman_deep", .004); hump = Loft([(4, 0, 180, 9.5, 5, 8), (-3, 0, 172, 13, 9, 10), (-7, 0, 160, 17, 13, 12), (-9.5, 0, 149, 21, 12.5, 12), (-9.5, 0, 138, 19, 8.5, 9), (-8, 0, 128, 12, 6, 6)], (-1, 0, 0)); b = Block((-28, -30, 118), (18, 30, 192), 1.0); b.add(hump, 1).ripple(lambda p: .8 * noise(p, 5, 3)); q = b.piece("hump", "copperherdsman_patch", 2600, "body", 2); shade(q, lambda v: np.full(len(v), .5)); q = o.only(q, "torso"); w = q.bones; k = smooth(q.v[:, 2], 1.56, 1.70)[:, None]; w *= 1 - k; w[:, person.B["Head"]] += k[:, 0]; o.add(q); rng = np.random.default_rng(12); o.hump = q
    p, n = scatter(q, 760, rng, lambda c, n_: (c[:, 0] < .09 - .10 * smooth(-c[:, 2], -1.70, -1.52)) | (c[:, 2] > 1.74)); way = lambda x, y: np.stack([-.55 + 0 * x[:, 0], x[:, 1] * 2.4, -.9 + 0 * x[:, 0]], 1)
    for lo, hi, L in ((1.0, 1.42, (.10, .20)), (1.42, 1.62, (.12, .22)), (1.62, 2.0, (.09, .18))):
        m = (p[:, 2] >= lo) & (p[:, 2] < hi); f = pelt("mane", MANE, p[m], n[m], way, L, .0215, .0075, int(lo * 100), "body", .34, 1.1, 5, .20, tone=(.40, 1.0)); c = np.repeat(p[m], 13, 0); z = smooth(c[:, 2], 1.56, 1.70); f.bones = np.zeros((len(c), len(person.ALL))); f.bones[:, person.B["Head"]] = z; f.bones[:, person.B["Chest"]] = 1 - z; o.add(f)
    m = 60; x = rng.uniform(-6.5, 6.5, m); q = np.array([o.P(-3 + rng.uniform(-2, 3), y, -2.6 - .05 * y * y) for y in x]); o.add(pelt("forelock", MANE, q, np.tile(o.R[2], (m, 1)), lambda a, b_: o.R[0] + np.stack([0 * a[:, 0], a[:, 1] * 3, 0 * a[:, 0]], 1), (.06, .135), .016, .005, 9, "Head", .35, .5, 5, .16, tone=(.45, 1.0)))


def hide(o):
    """The hide of the lost one on his back, with its four legs, its tail, and the brand that says whose it was."""
    t = o.t; near = [p.v for p in o.out if p.name == "leaf"] + [o.hump.v]; rd = Round(t, near, [0, 0, 0], UP, np.linspace(.42, 1.46, 18), pad=.010, reach=.50, near=.04, ease=3); r = np.random.default_rng(7); nu, nv = 47, 58; u, v = np.meshgrid(np.linspace(-1, 1, nu), np.linspace(0, 1, nv)); z = 1.455 - 1.02 * v
    half = np.interp(v, [0, .06, .12, .20, .30, .45, .60, .70, .78, .86, .92, 1.0], [.42, .52, 1.0, .98, .66, .60, .66, .98, 1.0, .80, .40, .06]); half = half * (1 + .06 * noise(np.stack([v.ravel() * 9, u.ravel() * 0 + np.sign(u.ravel()), v.ravel() * 0], 1), 1, 3).reshape(v.shape)); a = math.pi + u * 1.42; R = rd.radius(a.ravel(), z.ravel()).reshape(v.shape); R = R + .012 + .014 * v * np.sin(a * 11 + 1.5 * np.sin(v * 5)) + .035 * v ** 2 + .02 * smooth(np.abs(u), .75, 1) * smooth(v, .1, .2); z2 = z - .10 * smooth(np.abs(u), .70, 1.0) * np.where(v < .5, 1, .8) * (np.abs(u) < half)
    g = np.stack([R * np.cos(a), R * np.sin(a), z2], -1); patch = Patch(lambda x, y: g.reshape(-1, 3), [0, 0, 1.0], nu, nv, 2); q = patch.shell("hide", "copperherdsman_hide", .0045, "body", .9, 99); inside_ = (np.abs(u) < half).ravel(); inside_ = np.r_[inside_, inside_]; q0 = [f for f in q.f if all(inside_[i] for i in f)] if len(q.v) == 2 * nu * nv else q.f; uv = [x for x, f in zip(q.uv, q.f) if all(inside_[i] for i in f)] if len(q.v) == 2 * nu * nv else q.uv; q.f, q.uv = q0, uv; back = (np.arange(len(q.v)) >= nu * nv); q.tone = np.where(back, .45, 1.0); q = tidy_uv(q); q.v = q.v + r.normal(0, .0012, q.v.shape); burn = patch.on(.40, .60); mark = lambda c: noise(c * [100, 100, 80], 17, 6) + .35 * noise(c * 100, 5, 7) - .16 - 1.6 * np.exp(-((c[:, 1:] - burn[1:]) ** 2).sum(1) / .012); spot = lambda c: mark(c) > 0
    W = lambda p: setattr(p, "bones", carried(o, p.v)) or p
    o.add(W(q)); o.add(crust(q, lambda c: mark(c), "copperherdsman_patch", .0016, "hide", .2, .15))
    top = np.flatnonzero(inside_[:nu * nv]); ii, jj = np.unravel_index(top, (nv, nu)); edge = np.array([not all(inside_[(np.clip(i + a_, 0, nv - 1)) * nu + np.clip(j + b_, 0, nu - 1)] for a_, b_ in ((1, 0), (-1, 0), (0, 1), (0, -1))) for i, j in zip(ii, jj)]); P, N = patch.g.reshape(-1, 3), patch.n.reshape(-1, 3)
    for sel, m, L in ((top[edge], 460, (.040, .090)), (top[~edge & (np.abs(jj - nu // 2) < 1.5)], 260, (.050, .100))):
        k = r.choice(sel, m); p = P[k] + r.normal(0, .009, (m, 3)); n = N[k]; p = p - n * ((p - P[k]) * n).sum(1, keepdims=True); on = spot(p)
        for mat, w in (("copperherdsman_brown", on), ("copperherdsman_lock", ~on)):
            f = pelt("lock", mat, p[w], n[w], lambda x, y: np.stack([-.1 + 0 * x[:, 0], x[:, 1] * .8, -1.0 + 0 * x[:, 0]], 1), L, .0125, .0035, int(m), "body", .14, .7, 4, .16, tone=(.6, 1.0)); f.bones = carried(o, np.repeat(p[w], 10, 0)); o.add(f)
    # The tail, and the brand: a ring that does not close, with horns.
    base = patch.on(.5, .93); tail = smooth_line(np.array([base, base + [-.022, .006, -.07], base + [-.026, -.004, -.15], base + [-.022, .004, -.215]]), 5); o.add(W(rod("tail", tail, np.linspace(.011, .006, len(tail)), 7, "copperherdsman_hide", "body"))); m = 40; k = np.tile(tail[-3], (m, 1)) + r.normal(0, .004, (m, 3)); n = np.stack([np.cos(np.arange(m)), np.sin(np.arange(m)), 0 * np.arange(m)], 1); f = pelt("tail", "copperherdsman_brown", k, n, [0, 0, -1], (.07, .13), .011, .004, 3, "body", .18, 1.0, 5, .08); f.bones = carried(o, np.repeat(k, 13, 0)); o.add(f)
    w, h = np.linalg.norm(patch.gu, axis=-1).mean(), np.linalg.norm(patch.gv, axis=-1).mean(); g = np.linspace(.35, TAU - .35, 25); c = (.40, .60)
    k = np.linspace(-1, 1, 13)
    for x, y, wide in ((c[0] + np.sin(g) * .052 / w, c[1] + (.030 + np.cos(g) * .052) / h, .015), (c[0] + k * .070 / w, c[1] - (.026 + .052 * np.abs(k) ** 1.7) / h, .015)):
        o.add([W(b) for b in [patch.ribbon("brand", x, y, wide, "copperherdsman_scorch", "body", .0060, None, False)]])


def tidy_uv(p):
    uv = p.uv; q = tidy(p); q.uv = uv; return q


def bells(o):
    """Three bells at his belt. The middle one is bound in cloth."""
    front = o.girdle.v
    for y in (-15, 0, 15):
        f, hook, end = o.hang("Pelvis", (21.5, y, 6), 22, .8, (1, 0, 0), 13); k = hook - UP * .050; a = float(front[np.abs(front[:, 1] - hook[1]) < .02, 0].max()); o.add(rod("hook", [[a - .004, hook[1], hook[2] + .020], [a + .012, hook[1], hook[2] + .022], hook + [.002, 0, .012], hook + [.004, 0, -.004]], [.007, .0065, .006, .004], 6, "copperherdsman_brass", "Pelvis")); g = np.linspace(0, TAU, 15); o.add(rod("loop", hook + np.stack([0 * g, np.sin(g) * .012, np.cos(g) * .016 - .014], 1), .0034, 6, IRON_, f, False)); o.add(rod("loop", hook + np.stack([np.sin(g) * .011, 0 * g, np.cos(g) * .015 - .038], 1), .0034, 6, IRON_, f, False)); big = 1.0 if y else 1.12
        q = lathe(k, -UP, [(.0, -.004), (.012, -.002), (.020, .006), (.030 * big, .020), (.036 * big, .050), (.040 * big, .085), (.050 * big, .112), (.053 * big, .122), (.049 * big, .125), (.044 * big, .112), (.034 * big, .070)], "copperherdsman_brass" if y else DULL, f, 26, "bell"); worn(q, .008, .4, 1); o.add(q)
        for z, r in ((.030, .0345), (.094, .0445)):
            g = np.linspace(0, TAU, 27); o.add(rod("line", k - UP * z + np.stack([np.cos(g), np.sin(g), 0 * g], 1) * r * big, .0021, 5, "copperherdsman_brass" if y else DULL, f, False))
        if y:
            o.add(rod("clapper", [k - UP * .06, k - UP * .128], .0045, 6, IRON_, f)); o.add(outside(Piece("clapper", *o.t.ball(k - UP * .132, (.012, .012, .014), 10, 7), IRON_, f)))
        else:  # muffled: a rag round its mouth, tied with cord
            m = 30; a = np.linspace(0, TAU, m, endpoint=False); rows = []
            for i, (r, z) in enumerate(((.040, .052), (.050, .064), (.053, .090), (.061, .112), (.063, .130), (.048, .146), (.024, .152), (.030, .166), (.041, .186))):
                w = r * (1 + (.05 + .012 * i) * np.sin(a * 9 + i * .4) + .03 * np.sin(a * 4 + i)); rows.append(k - UP * z + np.stack([np.cos(a) * w, np.sin(a) * w, .004 * np.sin(a * 5 + i)], 1))
            v = np.concatenate(rows); F = [[i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j] for i in range(8) for j in range(m)]; q = outside(Piece("rag", v, F, MAROON, f)); o.add(q); back = Piece("rag", v - normals(v, q.f) * .002, [x[::-1] for x in q.f], MAROON, f); o.add(back)
            for z, r in ((.060, .049), (.066, .050), (.150, .028), (.156, .028)):
                o.add(rod("cord", k - UP * z + np.stack([np.cos(g) * r, np.sin(g) * r, .002 * np.sin(g * 2)], 1), .0036, 5, "ropestraw", f, False))
