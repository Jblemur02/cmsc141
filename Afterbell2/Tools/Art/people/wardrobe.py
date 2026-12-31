"""Who wears what. Each function returns a Tailor, its pieces, and the pictures the look needs."""
import math
import numpy as np
import dress, human, person, skin
from dress import Piece, norm, smooth, project, grid, join, outward

class Shelf(dict):
    """Surfaces by name. Every module adds its own, and none may change what another one already uses."""

    def update(self, new):
        for k, v in new.items():
            if self.setdefault(k, v) != v:
                raise ValueError(f"two different surfaces are called {k}")


# name: texture set, tint, roughness factor, metal, how much rain it takes up. Plain and Cloth are mid grey sets.
FABRIC = Shelf({
    "ivory": ("Cloth", (0.98, 0.87, 0.68), 1.0, 0, 1.0), "rib": ("Cloth", (0.78, 0.68, 0.52), 1.0, 0, 1.0), "ink": ("Cloth", (0.050, 0.047, 0.050), 1.0, 0, .7), "hakama": ("Cloth", (0.085, 0.077, 0.080), 1.0, 0, .8),
    "inkmark": ("Plain", (0.05, 0.048, 0.05), 1.3, 0, .5), "teal": ("Cloth", (0.030, 0.38, 0.36), 1.0, 0, 1.0), "brown": ("Cloth", (0.20, 0.125, 0.085), 1.0, 0, 1.0),
    "leather": ("Plain", (0.135, 0.075, 0.045), .85, 0, .5), "blackleather": ("Plain", (0.055, 0.048, 0.045), .8, 0, .4), "rubber": ("Plain", (0.045, 0.042, 0.042), 1.1, 0, .3), "steel": ("Plain", (0.95, 0.95, 1.0), .55, 1, 0), "bronze": ("Bronze", (1, 1, 1), 1, 1, 0),
    "hide": ("Hide", (0.040, 0.034, 0.033), 1.30, 0, .5), "mane": ("Hair", (0.024, 0.021, 0.021), 1.2, 0, .5), "hoofhorn": ("Plain", (0.080, 0.068, 0.060), .75, 0, .4), "muzzle": ("Plain", (0.040, 0.034, 0.034), 1.0, 0, .3), "saddle": ("Plain", (0.215, 0.105, 0.052), .80, 0, .5), "tack": ("Plain", (0.120, 0.062, 0.036), .80, 0, .5), "blanket": ("Blanket", (1, 1, 1), 1.0, 0, 1.0), "horseeye": ("Plain", (0.022, 0.012, 0.008), .12, 0, 0),
    "hair": ("Bark", (0.20, 0.155, 0.14), .8, 0, .4),
    # The five other mounts. A coat has a picture of its own; locks, horn, eyes and noses are tinted.
    "stagcoat": ("Stag", (1, 1, 1), 1.0, 0, .5), "wolfcoat": ("Wolf", (1, 1, 1), 1.0, 0, .5), "duncoat": ("Dun", (1, 1, 1), 1.0, 0, .5), "ramcoat": ("Ram", (1, 1, 1), 1.05, 0, .5), "lynxcoat": ("Lynx", (1, 1, 1), 1.0, 0, .5),
    "silverfur": ("Hair", (0.78, 0.79, 0.80), 1.25, 0, .4), "greyfur": ("Hair", (0.23, 0.235, 0.25), 1.25, 0, .4), "rufffur": ("Hair", (0.20, 0.125, 0.075), 1.25, 0, .4), "whitefur": ("Hair", (1.0, 0.95, 0.86), 1.25, 0, .4),
    "wool": ("Hair", (0.86, 0.78, 0.64), 1.3, 0, .5), "greywool": ("Hair", (0.40, 0.36, 0.30), 1.3, 0, .5), "blackfur": ("Hair", (0.030, 0.026, 0.024), 1.2, 0, .4), "lynxfur": ("Hair", (0.50, 0.37, 0.24), 1.25, 0, .4), "duskfur": ("Hair", (0.30, 0.262, 0.235), 1.25, 0, .4),
    "antler": ("Bark", (1.9, 1.5, 1.12), .85, 0, .3), "ramhorn": ("Bark", (1.05, 0.80, 0.56), .75, 0, .3), "wetnose": ("Plain", (0.028, 0.024, 0.026), .55, 0, 0), "pinknose": ("Plain", (0.27, 0.12, 0.10), .7, 0, 0), "pad": ("Plain", (0.07, 0.055, 0.052), 1.2, 0, .3),
    "wolfeye": ("Plain", (0.95, 0.58, 0.12), .14, 0, 0), "lynxeye": ("Plain", (0.85, 0.72, 0.20), .14, 0, 0), "rameye": ("Plain", (0.80, 0.52, 0.16), .16, 0, 0),
    "stripes": ("Stripes", (1, 1, 1), 1.0, 0, 1.0), "canvas": ("Cloth", (0.46, 0.39, 0.27), 1.1, 0, .9), "mosscloth": ("Blanket", (0.55, 1.15, 0.62), 1.0, 0, 1.0), "tidecloth": ("Blanket", (0.28, 0.95, 1.15), 1.0, 0, 1.0), "duskcloth": ("Blanket", (0.75, 0.55, 1.05), 1.0, 0, 1.0), "ropework": ("Rope", (1.0, 0.86, 0.62), 1.0, 0, .8),
})


def bare(t, hide_below=None, covered=()):
    """The skin left in sight: head, neck, hands, and whatever `covered` does not hide."""
    h = t.h; names, w = h.matrix({"arm": [b for s in "LR" for b in h.children(f"upperarm01.{s}") if b not in h.children(f"wrist.{s}")], "leg": [b for s in "LR" for b in h.children(f"upperleg01.{s}")], "hand": [b for s in "LR" for b in h.children(f"wrist.{s}")], "head": h.children("neck01")})
    hidden = np.zeros(len(h.v), bool)
    for c in covered:
        hidden |= c
    faces, uv = [], []
    for q in h.groups["body"]:
        i = [c[0] for c in q]
        if not all(hidden[i]):
            faces.append(i); uv.append([h.vt[c[1]] for c in q])
    used = np.unique([i for q in faces for i in q]); back = {int(a): k for k, a in enumerate(used)}
    return Piece("skin", h.v[used], [[back[i] for i in q] for q in faces], "skin", "body", uv)


def limb(t, name):
    """How far each body vertex lies along the arms or legs: 0 shoulder or hip, 1 elbow or knee, 2 wrist or ankle. -9 elsewhere."""
    h = t.h; a, b, c = {"arm": ("upperarm01", "lowerarm01", "wrist"), "leg": ("upperleg01", "lowerleg01", "foot")}[name]; out = np.full(len(h.v), -9.0)
    for s in "LR":
        own = lambda x, stop: [y for y in h.children(x) if not any(y in h.children(z) for z in stop)]
        n, w = h.matrix({"u": own(f"{a}.{s}", [f"{b}.{s}"]), "f": own(f"{b}.{s}", [f"{c}.{s}"]), "e": h.children(f"{c}.{s}"), "r": [y for y in h.rig if y not in h.children(f"{a}.{s}")]}); k = w.argmax(1)
        for i, (p, q) in enumerate(((a, b), (b, c))):
            P, Q = h.head[f"{p}.{s}"], h.head[f"{q}.{s}"]; m = k == i; out[m] = i + ((h.v[m] - P) @ (Q - P)) / ((Q - P) @ (Q - P))
        out[k == 2] = 9
    return out


def straps(t, pieces, kind, at, wide, thick, mat, buckle=None, pad=.002):
    """A strap round both wrists or ankles at `at` along the fore limb."""
    a, b = {"arm": ("lowerarm01", "wrist"), "leg": ("lowerleg01", "foot")}[kind]; out = []
    for s in "LR":
        p, q = t.h.head[f"{a}.{s}"], t.h.head[f"{b}.{s}"]; c = p + (q - p) * at; sg = 1 if s == "L" else -1
        near = [x[np.linalg.norm(x - c, axis=1) < .16] for x in pieces]
        o = outward(t.band("strap" + s, near, c, q - p, wide, thick, mat, pad=pad, count=32, near=.012, reach=.058 if kind == "arm" else .082)); out.append(o)
        if buckle:
            z = norm(q - p); x = norm(np.array([.55, sg * .83, 0]) - z * (np.array([.55, sg * .83, 0]) @ z)); y = np.cross(z, x); r = np.max(((o.v - c) @ x)[np.abs((o.v - c) @ y) < .012])
            out.append(t.box("buckle" + s, c + x * (r + .0005), np.array([.0028, wide * .55, wide * .48]), [x, y, z], buckle, "body", .3))
    return out


def scarf(t, mat, over, turns=1.75, size=1.0, seed=2):
    """Wound cloth: a spiral roll whose surface is all twisted folds, resting on the shoulders."""
    h = t.h; rng = np.random.default_rng(seed); c = h.head["neck01"] * .45 + h.head["neck02"] * .55; c = c + [.004, 0, -.002]; n, m = int(150 * turns), 26
    ph = rng.uniform(0, 6.28, 6); v = []
    _, R, *_ = t.outline(over, c, (0, 0, 1), (1.0, 0, 0), .035, 72, 0)
    for i in range(n):
        u = i / (n - 1); a = 2 * math.pi * (turns * u) + 2.4; ca, sa = math.cos(a), math.sin(a); r0 = np.interp(a % (2 * math.pi), np.arange(73) * 2 * math.pi / 72, np.append(R, R[0]))
        r = max(r0, .058) + .016 * size + .020 * u * size; drop = -.020 * u + .010 * math.sin(a + .6) - .026 * max(0, ca) * (.6 + .8 * u) + .016 * max(0, -ca)
        o = c + np.array([ca * r, sa * r, .020 + drop]); d = np.array([ca, sa, 0]); w, k = .0195 * size * (1 + .12 * math.sin(a * 3 + ph[0])), .034 * size * (1 + .16 * math.sin(a * 2 + ph[1])); end = min(1, u / .03, (1 - u) / .03) ** .5
        for j in range(m):
            b = 2 * math.pi * j / m; q = 1 + .17 * math.sin(4 * b + 2.2 * a + ph[2]) + .10 * math.sin(7 * b - 3.1 * a + ph[3]) + .06 * math.sin(11 * b + 5 * a + ph[4])
            tilt = .55 + .25 * u; x, z = math.cos(b) * w * q * end, math.sin(b) * k * q * end; v.append(o + d * (x * math.cos(tilt) + z * math.sin(tilt) * .8) + np.array([0, 0, 1]) * (z * math.cos(tilt) - x * math.sin(tilt)))
    f = [[i * m + j, i * m + (j + 1) % m, (i + 1) * m + (j + 1) % m, (i + 1) * m + j] for i in range(n - 1) for j in range(m)]
    p = outward(Piece("scarf", np.array(v), f, mat, "Chest", None, .55)); return p


def ink_ring(t, on, mat, centre, radius=.098, wide=.020, way=(1.0, 0, 0)):
    """One brush stroke, almost closed, thinning and splitting toward its tail."""
    n, m = 110, 7; rng = np.random.default_rng(4); pts = []
    for i in range(n):
        u = i / (n - 1); a = math.radians(66 + 318 * u); r = radius * (1 + .03 * math.sin(a * 2 + 1)); w = wide * (min(1, .55 + u * 6) * (1 - .62 * u ** 2.2)) * (1 + .10 * math.sin(u * 50) * u)
        for j in range(m):
            q = r + (j / (m - 1) - .5) * w + rng.normal(0, .0004); pts.append([0, math.cos(a) * q, centre + math.sin(a) * q])
    v = project(pts, way, on, .0035); f = grid(None, None, n, m)
    dry = [q for k, q in enumerate(f) if not (k // (m - 1) > n * .72 and (k % (m - 1)) in (1, 4) and rng.random() < .75)]
    p = Piece("ring", v, dry, mat); nrm = dress.normals(p.v, p.f)
    if nrm[:, 0].mean() * way[0] > 0:
        p.f = [q[::-1] for q in p.f]
    return p


def finish(t, name, folder, pieces, ratios=(1.0,)):
    return person.build(name, t, pieces, folder, ratios)


def ren(folder):
    h = human.Human(1.83, gender=1, age=.42, muscle=.52, weight=.30, height=.55, ideal=.9, race=(.62, .18, .20), details={
        "head/head-scale-horiz-decr": .25, "chin/chin-width-decr": .55, "chin/chin-prominent-incr": .2, "torso/torso-vshape-incr": .25, "neck/neck-scale-horiz-decr": .25, "nose/nose-width2-decr": .35, "nose/nose-width3-decr": .3, "nose/nose-volume-decr": .2,
        "eyes/*-eye-scale-incr": .30, "mouth/mouth-scale-horiz-decr": .15, "cheek/*-cheek-bones-incr": .35, "eyes/*-eye-corner2-up": .25, "head/head-age-decr": .2, "measure": 0} if False else {
        "head/head-scale-horiz-decr": .25, "chin/chin-width-decr": .55, "chin/chin-prominent-incr": .2, "torso/torso-vshape-incr": .25, "neck/neck-scale-horiz-decr": .25, "nose/nose-width2-decr": .35, "nose/nose-width3-decr": .3, "nose/nose-volume-decr": .2,
        "eyes/*-eye-scale-incr": .30, "mouth/mouth-scale-horiz-decr": .15, "cheek/*-cheek-bones-incr": .35, "eyes/*-eye-corner2-up": .25, "head/head-age-decr": .2})
    for s in "LR":
        h.bend(f"upperarm01.{s}", (1, 0, 0), -16 if s == "L" else 16)
    h.hands(.80, 1.0)  # both closed: the left hand holds reins, a scabbard, or the other end of a long weapon far more often than nothing
    t = dress.Tailor(h); H = h.head; waist = H["spine04"][2] + .015; skinv = h.v[np.unique([i for q in t.body_f for i in q])]
    legs = t.trousers("hakama", waist + .02, 1.60, .070, 12, expand=.09, keep=.55)
    top = t.top("ivory", waist + .012, 1.20, loose=.020, arm=.025, expand=.05, keep=.55)
    out = [legs, top]
    # Fittings on the jacket.
    neck = H["neck01"] * .62 + H["neck02"] * .38
    out.append(outward(t.band("collar", [skinv[np.linalg.norm(skinv - neck, axis=1) < .11]], neck + [.004, 0, .002], (.16, 0, 1), .052, .0045, "ink", pad=.010, bulge=.1)))
    z = np.linspace(H["neck01"][2] + .005, waist + .02, 34); line = project([[0, .012, q] for q in z], (-1, 0, 0), [top], .0035)
    out.append(t.strip("placket", line, (0, 1, 0), .034, "ink", thick=.004))
    for i in (5, 13, 21):
        p = line[i]; v, f = t.tube([p + [.004, -.040, .001], p + [.007, -.014, .0], p + [.008, .014, 0], p + [.004, .040, -.001]], np.array([.0045, .0062, .0062, .0045]), 8); out.append(outward(Piece("toggle", v, f, "blackleather")))
        out.append(t.box("stud", p + [.012, 0, 0], np.array([.0045, .0055, .0055]), np.eye(3), "steel", "body", .4))
    out.append(outward(t.band("hem", [top.v, legs.v], [0, 0, waist + .022], (0, 0, 1), .040, .006, "rib", pad=.001, count=72, reach=.235)))
    for s in "LR":
        p, q = H[f"lowerarm01.{s}"], H[f"wrist.{s}"]; c = p + (q - p) * .20; near = lambda x, r=.12: x[np.linalg.norm(x - c, axis=1) < r]
        out.append(outward(t.band("cuff" + s, [near(skinv)], c, q - p, .044, .012, "rib", pad=.012, count=40, near=.018)))
        c = p + (q - p) * .295; out.append(outward(t.band("under" + s, [near(skinv)], c, q - p, .024, .005, "ink", pad=.004, count=40, near=.012)))
    out += straps(t, [skinv], "arm", .90, .024, .0035, "blackleather", "steel", .001)
    # Sash, belt and its loose ends.
    around = [legs.v]
    sash = outward(t.band("sash", around, [0, 0, waist - .040], (0, 0, 1), .092, .007, "ink", pad=.003, count=80, wave=.004)); belt = outward(t.band("belt", [sash.v], [0, 0, waist - .052], (.05, .03, 1), .030, .005, "brown", pad=.001, count=80))
    out += [sash, belt]; x0 = np.max(belt.v[:, 0]) + .004
    out.append(t.box("knot", [x0 - .001, .035, waist - .055], np.array([.013, .024, .017]), np.eye(3), "brown", "Pelvis", .45))
    for y, L, w in ((.026, .40, .036), (.052, .33, .036)):
        v = [[x0 + .006 + .045 * math.sin(min(1, u * 1.3) * 1.4) + .010 * math.sin(u * 7 + y * 90), y + .02 * u + .006 * math.sin(u * 5), waist - .062 - L * u] for u in np.linspace(0, 1, 16)]; out.append(Piece("tail", *(lambda p: (p.v, p.f))(t.strip("tail", v, (0, 1, 0), w, "brown", thick=.004, curl=.05)), "brown", "skirt"))
    # Wrapped shins, boots, straps.
    s_ = np.where(np.char.startswith(t.part, "shin"), t.t, -1.0); v, f = t.cut((s_ > .42) & (s_ < .86), np.full(len(t.v), .006), 1, 2); out.append(Piece("wraps", v, f, "ink", keep=.6))
    boots = t.boots("blackleather", "rubber", .66, .011, .006); out += boots; b = boots[0].v
    out += straps(t, [b], "leg", .80, .030, .005, "leather", "steel"); out += straps(t, [b], "leg", .955, .028, .005, "leather", "steel")
    out.append(ink_ring(t, [top], "inkmark", H["spine01"][2] - .045))
    out.append(scarf(t, "teal", size=.88, over=[skinv[np.linalg.norm(skinv - neck, axis=1) < .12], out[2].v]))
    out += [t.cap("hair"), t.locs("hair", 165, (.040, .078), .0066)] + t.eyes("eye")
    arm, leg = limb(t, "arm"), limb(t, "leg"); torso = (h.v[:, 2] < H["neck01"][2] - .02) & (arm < -5) & (leg < -5)
    out.insert(0, bare(t, covered=[torso, (arm > -5) & (arm < 1.05), (leg > -5)]))
    return t, out, dict(tone=(.50, .325, .225), brow=(.06, .045, .04), blush=.45, seed=3, brow_thick=1.15), dict(iris=(.20, .115, .05))
