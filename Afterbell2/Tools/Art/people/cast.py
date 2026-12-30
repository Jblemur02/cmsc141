"""Everyone but Ren: guards, townsfolk, spirits and the guardians that have a human shape."""
import math
import numpy as np
import dress, human, wardrobe
from dress import Piece, join, norm, outward, smooth
from fittings import *
from wardrobe import FABRIC, bare, limb, ren, straps

FABRIC.update({
    "indigo": ("Cloth", (.10, .145, .225), 1, 0, 1), "maroon": ("Cloth", (.215, .042, .038), 1, 0, 1), "olive": ("Cloth", (.165, .150, .100), 1, 0, 1), "grey": ("Cloth", (.24, .235, .23), 1, 0, 1), "clay": ("Cloth", (.33, .19, .12), 1, 0, 1),
    "cream": ("Cloth", (.80, .70, .54), 1, 0, 1), "plum": ("Cloth", (.17, .085, .135), 1, 0, 1), "moss": ("Cloth", (.115, .165, .100), 1, 0, 1), "slate": ("Cloth", (.17, .22, .26), 1, 0, 1), "robe": ("Cloth", (.40, .030, .030), 1, 0, .9), "white": ("Cloth", (1.05, 1.04, 1.02), 1, 0, 1),
    "lacquer": ("Plain", (.080, .064, .058), .72, 0, .3), "iron": ("Plain", (.33, .33, .35), .85, 1, .1), "lace": ("Cloth", (.30, .055, .045), 1, 0, .6), "tan": ("Cloth", (.46, .35, .22), 1, 0, .8), "straw": ("Cloth", (.80, .62, .34), 1.05, 0, .8), "gold": ("Plain", (1.70, 1.10, .42), .62, 1, 0),
    "porcelain": ("Plain", (1.75, 1.70, 1.62), .42, 0, 0), "blackhair": ("Bark", (.105, .088, .080), .75, 0, .4), "greyhair": ("Bark", (1.25, 1.2, 1.15), .85, 0, .4), "brownhair": ("Bark", (.34, .22, .15), .8, 0, .4), "cord": ("Cloth", (.52, .050, .040), 1, 0, .6), "wood": ("Bark", (.55, .42, .32), .9, 0, .5),
    "rags": ("Cloth", (.15, .165, .135), 1, 0, 1), "ember": ("Glow", (1.0, .18, .03), 5, 0, 0), "violet": ("Glow", (.42, .16, 1.0), 6, 0, 0), "cyan": ("Glow", (.16, .85, 1.0), 4, 0, 0), "goldlight": ("Glow", (1.0, .55, .14), 4, 0, 0),
    "ghost": ("Cloth", (.42, .62, .64), 1, 0, 0), "glass": ("Plain", (1.0, 1.25, 1.4), .22, .35, 0), "ice": ("Plain", (.9, 1.3, 1.55), .30, .1, 0), "fur": ("Cloth", (.36, .31, .27), 1.1, 0, .9), "snowfur": ("Cloth", (1.0, 1.0, 1.04), 1.1, 0, .9), "navy": ("Cloth", (.055, .085, .16), 1, 0, 1),
})
EAST, SOUTH, WEST = (.10, .84, .06), (.45, .45, .10), (.15, .35, .50)


class Outfit:
    """A body, its measurements, and the growing list of what it wears."""

    def __init__(self, size, left=.35, right=1.0, arms=16, limbs=None, **kw):
        self.h = h = human.Human(size, **kw)
        for s in "LR":
            h.bend(f"upperarm01.{s}", (1, 0, 0), -arms if s == "L" else arms)
        if limbs:  # upper arm, fore arm, half the width between the shoulders
            h.arms(*limbs)
        h.hands(left, right); self.t = t = dress.Tailor(h); self.H = H = h.head; self.out = []; self.hidden = []
        self.waist = H["spine04"][2] + .015; self.skin = h.v[np.unique([i for q in t.body_f for i in q])]; self.k = size / 1.83
        self.arm, self.leg = limb(t, "arm"), limb(t, "leg"); self.torso = (h.v[:, 2] < H["neck01"][2] - .02) & (self.arm < -5) & (self.leg < -5)
        self.neck = H["neck01"] * .62 + H["neck02"] * .38

    def add(self, *p):
        for x in p:
            self.out += x if isinstance(x, list) else [x]
        return p[0]

    def trousers(self, mat, end=1.58, wide=.045, pleats=0, **kw):
        self.legs = self.add(self.t.trousers(mat, self.waist + .02, end, wide, pleats, **{"expand": .08, "keep": .45, **kw})); self.hidden.append(self.leg > -5); return self.legs

    def top(self, mat, sleeve=1.90, loose=.014, arm=.018, **kw):
        self.shirt = self.add(self.t.top(mat, self.waist + .006, sleeve, loose=loose, arm=arm, **{"expand": .045, "keep": .5, "neck": -.004, **kw})); v = self.h.v; self.hidden += [self.torso, (self.arm > -5) & (self.arm < sleeve - .12)]; return self.shirt

    def cross(self, mat, wide=.036, thick=.005, deep=.12, end=.085):
        """Opens the shirt at the throat and lays the crossed collar over the edges."""
        n = self.H["neck01"]; low = n[2] + .012 - deep; self.shirt.v; k = lambda z: .052 * np.clip((z - low) / deep, 0, 1) ** .8 - .004 * (z < low); s = opened(self.shirt, lambda z: np.where(z > low, k(z), 0), n[0]); v = self.h.v; self.torso &= ~((v[:, 0] > n[0]) & (v[:, 2] > low - .03) & (np.abs(v[:, 1]) < .085)); self.hidden = [self.torso if h is self.torso else h for h in self.hidden]
        c = collar(self.t, [self.shirt], mat, self.waist + .02, wide, thick, deep=deep, end=end); r = lambda q: np.hypot(q[:, 0] - n[0], q[:, 1]); q = np.array([s.v[f].mean(0) for f in s.f]); s = kept(s, ~((r(q) < .080) & (q[:, 2] > n[2] - .035) & (q[:, 0] > n[0] - .030)))
        self.shirt.v, self.shirt.f, self.shirt.uv = s.v, s.f, s.uv; return self.add(c)

    def sleeves(self, mat, end=1.92, wide=.11, drop=.18, hem=None, thick=.0055, **kw):
        """Wide hanging sleeves. The shirt under them ends at mid upper arm."""
        out = []
        for s in "LR":
            p = self.add(sleeve(self.t, s, mat, .16, end, wide, drop, **kw)); tuck(self.shirt, p, .05, only=on_arm(self.t, self.shirt.v, s)); out.append(p)
            if hem:
                self.add(outward(Piece("hem", *self.t.tube(p.v.reshape(30, 44, 3)[-1][list(range(44)) + [0]], thick, 6, cap=False), hem, "body")))
        self.hidden.append((self.arm > -5) & (self.arm < end - .45)); return out

    def suit(self, mat, off=.005, arms=1.98, legs=1.9):
        """A close undersuit, cut straight from the body."""
        t, p = self.t, self.t.part; s = np.where(np.char.startswith(p, "arm") | np.char.startswith(p, "leg"), t.t, np.where(np.char.startswith(p, "fore") | np.char.startswith(p, "shin"), 1 + t.t, np.where(np.char.startswith(p, "hand") | np.char.startswith(p, "foot"), 9, -1.0)))
        up = np.char.startswith(p, "arm") | np.char.startswith(p, "fore") | np.char.startswith(p, "hand"); top = self.H["neck02"][2] + .01
        v, f = t.cut((t.v[:, 2] < top) & (s <= np.where(up, arms, legs)), np.full(len(t.v), off), 1, 2); self.hidden += [self.torso, (self.arm > -5) & (self.arm < arms - .1), (self.leg > -5) & (self.leg < legs - .1), (self.h.v[:, 2] < top - .02) & (self.arm < -5)]; return self.add(Piece("suit", v, f, mat, keep=.8))

    def coat(self, mat, hem, flare=1.25, gap=12, pleats=8, depth=.05, **kw):
        """The hanging lower half of a tunic or robe."""
        c = [torso_only(self.t, self.shirt.v) if hasattr(self, "shirt") else self.t.v]; c += [self.legs.v] if hasattr(self, "legs") else [self.t.v]
        self.skirt = self.add(self.t.skirt(mat, self.waist + .012, hem, flare, gap, pleats, depth, **{"expand": .02, "clouds": c, "keep": .5, "frames": 36, **kw})); self.cinch(); return self.skirt

    def cinch(self, by=None):
        """Draws the cloth in where the sash will sit."""
        by = by if by is not None else .13 if self.h.size < 1.7 else .09
        for p in (self.shirt if hasattr(self, "shirt") else None, self.skirt, getattr(self, "legs", None)):
            if p is not None:
                d = np.abs(p.v[:, 2] - (self.waist - .012)); near = np.hypot(p.v[:, 0], p.v[:, 1]) < .24; p.v[:, :2] *= (1 - by * (1 - smooth(d, .035, .13)) * near)[:, None]
        if hasattr(self, "legs"):
            long = self.skirt.v[:, 2].min() < .22 * self.k
            if long:  # nothing but the feet shows under a robe
                slim(self.legs, self.H, .34, self.waist - .10, self.waist - .32)
            under_hem(self.legs, self.skirt); tuck(self.legs, self.skirt, .20 if long else .045, .075); crumbs(self.legs)

    def around(self):
        return [x.v for x in (getattr(self, "skirt", None), getattr(self, "legs", None)) if x is not None] + [torso_only(self.t, self.shirt.v) if hasattr(self, "shirt") else self.skin]

    def sash(self, mat, belt=None, wide=.085, tails=None, tail_len=.36, buckle=None):
        w = self.waist; s = self.add(outward(self.t.band("sash", self.around(), [0, 0, w - .012], (0, 0, 1), wide, .007, mat, pad=.003, count=72, wave=.003, reach=.24 * self.k + .03))); x = np.max(s.v[:, 0]); self.girdle = s
        if belt:
            b = self.add(outward(self.t.band("belt", [s.v], [0, 0, w - .018], (.03, .02, 1), .028, .005, belt, pad=.001, count=72))); x = np.max(b.v[:, 0])
            if buckle:
                self.add(self.t.box("buckle", [x + .001, 0, w - .018], np.array([.004, .020, .017]), np.eye(3), buckle, "Pelvis", .3))
        if tails:
            self.add(self.t.box("knot", [x + .001, .034, w - .020], np.array([.012, .022, .016]), np.eye(3), tails, "Pelvis", .45))
            for y, L in ((.022, tail_len), (.048, tail_len * .8)):
                line = [[x + .006 + .035 * math.sin(min(1, u * 1.3) * 1.4) + .008 * math.sin(u * 7 + y * 90), y + .02 * u, w - .026 - L * u] for u in np.linspace(0, 1, 14)]; self.add(Piece("tail", *(lambda p: (p.v, p.f))(self.t.strip("tail", line, (0, 1, 0), .034, tails, thick=.004, curl=.05)), tails, "skirt"))
        return s

    def wraps(self, mat, low=.42, high=.88):
        s = np.where(np.char.startswith(self.t.part, "shin"), self.t.t, -1.0); v, f = self.t.cut((s > low) & (s < high), np.full(len(self.t.v), .007), 1, 2); self.add(Piece("wraps", v, f, mat, keep=.6))
        for at in np.linspace(low + .08, high - .04, 4):
            self.add(straps(self.t, [v], "leg", at, .012, .0025, mat, pad=.0005))

    def boots(self, mat="blackleather", top=.62, pad=.005, wide=.004):
        b = self.t.boots(mat, "rubber", top, pad, wide); self.add(b); self.hidden.append(self.leg > (1 + top + .08)); return b[0]

    def bracers(self, mat, trim=None, low=.30, high=.86, plated=None):
        for s in "LR":
            p, q = self.H[f"lowerarm01.{s}"], self.H[f"wrist.{s}"]; c = p + (q - p) * (low + high) / 2; L = np.linalg.norm(q - p); near = [self.skin[np.linalg.norm(self.skin - c, axis=1) < .16]]; v = []; n = 9
            for i in range(n):  # follows the forearm down to the wrist
                _, R, x, y, z = self.t.outline(near, p + (q - p) * (low + (high - low) * i / (n - 1)), q - p, np.array([1.0, 0, 0]), .02, 36, .0095 + .004 * (1 - i / (n - 1)), .075); a = TAU * np.arange(36) / 36; v.append(p + (q - p) * (low + (high - low) * i / (n - 1)) + np.outer(R * np.cos(a), x) + np.outer(R * np.sin(a), y))
            v = [(v[0] - p) * .97 + p] + v + [q + (v[-1] - q) * .84]; b = self.add(outward(Piece("bracer" + s, np.concatenate(v), [[i * 36 + j, i * 36 + (j + 1) % 36, (i + 1) * 36 + (j + 1) % 36, (i + 1) * 36 + j] for i in range(n + 1) for j in range(36)], mat, keep=.8), c)); [tuck(o, b, .035, .004) for o in self.out if o.name in ("top", "suit")]
            if trim:
                for e in (low, high):
                    self.add(outward(self.t.band("trim" + s, [b.v], p + (q - p) * e, q - p, .012, .004, trim, pad=0, count=36, near=.012, reach=.09)))

    def gloves(self, mat, off=.0028):
        h = self.h; m = self.arm > 1.86; f = [q for q in self.t.body_f if all(m[i] for i in q)]; n = dress.normals(h.v, self.t.body_f); used = np.unique([i for q in f for i in q]); back = {int(a): k for k, a in enumerate(used)}
        self.hidden.append(m); return self.add(Piece("gloves", h.v[used] + n[used] * off, [[back[i] for i in q] for q in f], mat, keep=.8))

    def headskin(self, mat, off=.003):
        """Dark cloth over the whole head and neck."""
        h = self.h; m = h.v[:, 2] > self.H["neck01"][2] - .03; m &= self.arm < -5; f = [q for q in self.t.body_f if all(m[i] for i in q)]; n = dress.normals(h.v, self.t.body_f); used = np.unique([i for q in f for i in q]); back = {int(a): k for k, a in enumerate(used)}
        self.hidden.append(m); self.hood = Piece("headcloth", h.v[used] + n[used] * off, [[back[i] for i in q] for q in f], mat, keep=.8); return self.add(self.hood)

    def mask(self, mat, radii, shift):
        """A closed mask over the face. The dark cloth behind it stops where it begins."""
        k = self.add(egg(self.t, mat, radii, shift)); h = self.hood; k_ = (((h.v - k.o) / (np.asarray(radii) * 1.02)) ** 2).sum(1) < 1.25; k_ &= h.v[:, 0] > k.o[0] - .055; f = [q for q in h.f if not all(k_[i] for i in q)]; used = np.unique([i for q in f for i in q]); back = {int(a): i for i, a in enumerate(used)}; h.v, h.f = h.v[used], [[back[i] for i in q] for q in f]; return k

    # ---- armour ----

    def vest(self, mat, lace, wide=.034, row=.044, trim=None, high=None, low=0.0, straps_=True, sides=True):
        t, H, w = self.t, self.H, self.waist; base = [torso_only(t, self.shirt.v)] if hasattr(self, "shirt") else [torso_only(t, t.v)]; top = H["upperarm01.L"][2] - w; pit = top - .085; rd = Round(t, base, [0, 0, w], (0, 0, 1), np.linspace(-.03, top, 14), pad=.004, ease=4); self.trunk = rd
        rows, spans, z = [], [], low; full, half = [], []
        while z < (high or top - .025):
            (full if z + row < pit and sides else half).append((z + row * 1.28, z)); z += row
        self.add(plates("vest", rd, full[::-1], [(-180, 180)], wide, mat, "body", .002, .010, lace=lace)) if full else 0
        self.add(plates("breast", rd, half[::-1], [(-52, 52), (128, 232)], wide, mat, "body", .002, .010, lace=lace)) if half else 0
        if straps_:
            tr = surface([self.shirt] if hasattr(self, "shirt") else [Piece("b", t.v, t.f, "x")]); mid = np.array([0, 0, w + top * .5])
            for s in (1, -1):
                y = s * .088 * self.k; self.add(lay("strap", [[.12, y, w + top - .055], [.075, y, w + top + .02], [0, y, w + top + .06], [-.09, y, w + top + .02], [-.13, y, w + top - .06]], tr, .046, trim or mat, thick=.007, lift=.004, away=mid))
        if trim:
            z = low + .004; self.add(outward(t.band("edge", [rd.point(np.linspace(0, TAU, 73)[:-1], np.full(72, z), .010)], [0, 0, w + z], (0, 0, 1), .018, .004, trim, pad=.0, count=72, near=.01)))

    def pauldrons(self, mat, lace, rows=4, row=.040, wide=.036, start=-.035, spread=72, trim=None, grow=.10, big=.012):
        for s, sg in (("L", 1), ("R", -1)):
            a, b = self.H[f"upperarm01.{s}"], self.H[f"lowerarm01.{s}"]; d = norm(b - a); src = [x.v for x in self.out if x.name in ("top", "suit")] or [self.skin]; near = [x[np.linalg.norm(x - a, axis=1) < .24] for x in src]
            rd = Round(self.t, near, a, d, np.linspace(-.04, start + rows * row + .04, 9), (0, sg, .25), .004, .115 * self.k + .01, .022, 4); fl = lambda h: big + grow * np.clip(np.asarray(h) - start, 0, 1)
            self.add(plates("shoulder" + s, rd, [(start + i * row, start + (i + 1.28) * row) for i in range(rows)], [(-spread, spread)], wide, mat, "body", .002, .009, flare=fl, lace=lace))
            if trim:
                e = start + (rows + .28) * row; g = np.radians(np.linspace(-spread, spread, 22)); self.add(outward(Piece("rim", *self.t.tube(rd.point(g, np.full(22, e), .009 + fl(e)), .0045, 6), trim, "Shoulder" + s)))

    def tassets(self, mat, lace, length=.30, row=.052, wide=.038, spans=((-34, 34), (46, 134), (146, 214), (226, 314)), grow=.22, trim=None, start=-.045):
        rd = Round(self.t, self.around(), [0, 0, self.waist], (0, 0, 1), np.linspace(-length - .02, -.02, 9), pad=.004, reach=.26 * self.k, near=.03, ease=6); n = int(round(length / row)); fl = lambda h: .010 + grow * np.clip(start - np.asarray(h), 0, 1)
        self.add(plates("skirtplates", rd, [(start - i * row, start - (i + 1.28) * row) for i in range(n)], list(spans), wide, mat, "skirt", .002, .010, flare=fl, lace=lace))
        if trim:
            for a0, a1 in spans:
                e = start - (n + .28) * row; g = np.radians(np.linspace(a0 + 1, a1 - 1, 16)); self.add(outward(Piece("rim", *self.t.tube(rd.point(g, np.full(16, e), .008 + fl(e)), .004, 5), trim, "skirt")))

    def legplates(self, mat, trim=None, thigh=(.18, .94), shin=(.10, .86), rows=(7, 7), wide=.075):
        if hasattr(self, "legs") and rows[1]:  # loose cloth would bulge through the greaves
            from scipy.spatial import cKDTree
            knee = self.H["lowerleg01.L"][2]; slim(self.legs, self.H, .45, knee + .10, knee - .02); _, i = cKDTree(self.t.v).query(self.legs.v); m = np.char.startswith(self.t.part[i], "shin") & (self.t.t[i] > shin[0] + .06); f = [k for k, y in enumerate(self.legs.f) if not all(m[j] for j in y)]; self.legs.uv = [self.legs.uv[k] for k in f] if self.legs.uv else None; self.legs.f = [self.legs.f[k] for k in f]; crumbs(self.legs)
        for s in "LR":
            for (a, b), (lo, hi), n, name in ((("upperleg01", "lowerleg01"), thigh, rows[0], "thigh"), (("lowerleg01", "foot"), shin, rows[1], "shin")):
                if not n:
                    continue
                p, q = self.H[f"{a}.{s}"], self.H[f"{b}.{s}"]; L = np.linalg.norm(q - p); cl = [x.v for x in self.out if x.name == "suit"] or ([self.legs.v] if name == "thigh" and hasattr(self, "legs") else [self.skin]); r = L * (hi - lo) / n
                rd = Round(self.t, cl, p, q - p, np.linspace(lo * L - .01, hi * L + .01, 9), pad=.002 if hasattr(self, "shirt") is False or name == "thigh" else .012, reach=(.125 if name == "thigh" else .095) * self.k, near=.02, ease=3); self.add(plates(name + s, rd, [(lo * L + i * r, lo * L + (i + 1.22) * r) for i in range(n)], [(-180, 180)], wide, mat, "body", .001, .009, bulge=.0015, point=.94, thick=.003))
                if trim:
                    self.add(outward(Piece("trim", *self.t.tube(np.vstack([rd.point(np.linspace(0, TAU, 25), np.full(25, lo * L), .006)]), .004, 5, cap=False), trim)))

    def cords(self, mat, loops=((20, 100, .10), (260, 340, .10)), drop=.05, radius=.0055, tassel=()):
        """Ropes that hang in loops from the belt, and tassels."""
        rd = Round(self.t, self.around(), [0, 0, self.waist], (0, 0, 1), np.linspace(-.24, -.0, 7), pad=.016, reach=.26 * self.k, near=.03)
        for a0, a1, sag in loops:
            u = np.linspace(0, 1, 26); a, h = np.radians(a0 + (a1 - a0) * u), -drop - sag * 4 * u * (1 - u); self.add(outward(Piece("cord", *self.t.tube(rd.point(a, h), radius, 7, .7, .16), mat, "skirt")))
        for a, h, L in tassel:
            p = rd.point(np.radians(a), np.array(-h)); self.tassel(p, mat, L, "skirt")

    def tassel(self, p, mat, L=.16, follow="skirt", trim="gold"):
        p = np.asarray(p, float); rng = np.random.default_rng(1); self.add(Piece("bead", *self.t.ball(p - [0, 0, .004], (.011, .011, .012), 10, 7), trim, follow)); parts = []
        for i in range(18):
            a = TAU * i / 18; r = .006 + .006 * (i % 2); parts.append(self.t.tube([p + [math.cos(a) * r * k, math.sin(a) * r * k, -.012 - L * u] for u, k in ((0, .5), (.12, 1.1), (.5, 1.4), (1, 1.7 + .3 * rng.random()))], np.array([.003, .0036, .0032, .0018]), 4))
        self.add(join("tassel", parts, mat, follow))

    def done(self, face, eye, skin=True):
        if skin:
            self.out.insert(0, bare(self.t, covered=self.hidden))
        self.out += self.t.eyes("eye") if eye else []
        return self.t, self.out, face, eye


def opened(piece, width, front=0.0):
    """Takes away the front of a closed garment where |y| is under width(z)."""
    c = np.array([piece.v[q].mean(0) for q in piece.f]); return kept(piece, ~((c[:, 0] > front) & (np.abs(c[:, 1]) < width(c[:, 2]))))


def kept(piece, keep):
    """The same piece with only the chosen faces."""
    f = [q for q, k in zip(piece.f, keep) if k]; used = np.unique([i for q in f for i in q]); back = {int(a): i for i, a in enumerate(used)}
    p = Piece(piece.name, piece.v[used], [[back[i] for i in q] for q in f], piece.mat, piece.follow, [u for u, k in zip(piece.uv, keep) if k] if piece.uv is not None else None, piece.keep); return p


# ---- the watch ----

def watchman(_):
    o = Outfit(1.77, gender=1, age=.52, muscle=.55, weight=.48, height=.5, ideal=.5, race=EAST, details={"head/head-square": .4, "nose/nose-scale-vert-incr": .2, "chin/chin-width-incr": .3})
    o.trousers("hakama", 1.56, .050); o.top("indigo", 1.86, .016, .022); o.coat("indigo", o.H["lowerleg01.L"][2] + .10, 1.22, 16, 8); o.wraps("grey"); o.boots(); o.cross("cream", .030, .004)
    o.vest("lacquer", "tan", trim="leather", high=.27); o.pauldrons("lacquer", "tan", 3, .038); o.sash("maroon", "leather", tails="maroon"); o.tassets("lacquer", "tan", .16, .052, .040, ((-30, 30), (50, 130), (230, 310)), start=-.050)
    o.bracers("leather", "blackleather"); o.add(straw(o.t, "straw", .235, .10, cord="ink", tilt=4)); o.add(cropped(o.t, "blackhair", 240), o.t.cap("blackhair", .003))
    return o.done(dict(tone=(.72, .53, .40), brow=(.05, .04, .035), beard=.45, goatee=.9, blush=.35, seed=11, age=.35), dict(iris=(.13, .075, .04)))


def halberdier(_):
    o = Outfit(1.84, .85, gender=1, age=.5, muscle=.72, weight=.55, height=.6, ideal=.5, race=EAST, details={"head/head-square": .55, "chin/chin-width-incr": .5, "cheek/*-cheek-bones-incr": .4, "nose/nose-hump-incr": .3})
    o.trousers("ink", 1.56, .046); o.top("maroon", 1.88, .014, .020); o.coat("maroon", o.H["lowerleg01.L"][2] + .03, 1.30, 18, 9); o.wraps("ink"); o.boots(); o.cross("ink", .030, .004)
    o.vest("lacquer", "lace", .032, .040, "iron"); o.pauldrons("lacquer", "lace", 5, .040, .036, trim="iron", grow=.14, big=.014); o.sash("ink", "leather", .07, buckle="iron"); o.tassets("lacquer", "lace", .33, .050, .036, trim="iron", start=-.040); o.legplates("lacquer", "iron", rows=(0, 5), shin=(.14, .80), wide=.05)
    o.bracers("iron", "lacquer"); o.add(helmet(o.t, "iron", "lacquer", "cord", "lacquer", "lace"))
    return o.done(dict(tone=(.66, .47, .35), brow=(.05, .04, .035), beard=.6, goatee=1.0, blush=.35, seed=12, age=.4, scar=True, brow_thick=1.3), dict(iris=(.12, .07, .04)))


def slinger(_):
    o = Outfit(1.70, gender=1, age=.36, muscle=.45, weight=.28, height=.45, ideal=.6, race=SOUTH)
    o.trousers("olive", 1.50, .050); o.top("grey", 1.12, .020, .026); o.coat("grey", o.H["upperleg01.L"][2] - .14, 1.18, 14, 7); o.wraps("tan", .34); o.boots("leather", .78); o.cross("ink", .030, .004); o.sash("tan", "leather", .07, tails="tan")
    tr = surface([o.shirt]); m = np.array([0, 0, o.waist + .2]); L = [[-.10, -.13, o.waist + .02], [.11, -.10, o.waist + .10], [.12, .0, o.waist + .24], [.06, .09, o.waist + .40], [-.02, .10, o.waist + .43], [-.11, .06, o.waist + .34], [-.13, -.05, o.waist + .18], [-.10, -.13, o.waist + .04]]; o.add(lay("bandolier", L, tr, .036, "leather", thick=.006, lift=.003, away=m))
    for y, x in ((-.15, .03), (.155, -.02)):
        o.add(o.t.box("pouch", [x, y, o.waist - .085], np.array([.045, .026, .042]), np.eye(3), "leather", "Pelvis", .35)); o.add(o.t.box("flap", [x, y * 1.02, o.waist - .062], np.array([.047, .029, .020]), np.eye(3), "blackleather", "Pelvis", .35))
    o.add(outward(o.t.band("cuffL", [o.skin], o.H["lowerarm01.L"] * .25 + o.H["wrist.L"] * .75, o.H["wrist.L"] - o.H["lowerarm01.L"], .09, .004, "tan", count=36, reach=.07, near=.02)), outward(o.t.band("cuffR", [o.skin], o.H["lowerarm01.R"] * .25 + o.H["wrist.R"] * .75, o.H["wrist.R"] - o.H["lowerarm01.R"], .09, .004, "tan", count=36, reach=.07, near=.02)))
    o.add(facecloth(o.t, "olive")); o.add(straw(o.t, "straw", .285, .13, cord="ink", tilt=3)); o.add(cropped(o.t, "blackhair", 260, (.03, .05)), o.t.cap("blackhair", .003))
    return o.done(dict(tone=(.56, .38, .27), brow=(.05, .04, .035), beard=.0, blush=.35, seed=13), dict(iris=(.14, .08, .04)))


def chanter(_):
    o = Outfit(1.80, .85, gender=1, age=.7, muscle=.35, weight=.25, height=.6, ideal=.3, race=EAST)
    o.trousers("ink", 1.7, .02); o.top("hakama", 1.05, .020, .030); o.coat("hakama", .12, 1.75, 6, 10, .08, expand=.03); o.boots("blackleather", .6)
    o.sleeves("hakama", 1.95, .115, .20, "clay"); o.cross("clay", .050, .006); o.sash("ink", "clay", .10, tails="clay", tail_len=.55)
    o.add(hood(o.t, "hakama", 54, .030, .17, trim="clay", peak=.035)); o.headskin("ink"); m = o.mask("lacquer", (.094, .076, .122), (.022, 0, -.022)); o.gloves("ink")
    for s in (1, -1):
        o.add(mark(o.t, m, [(s * .018, .020), (s * .036, .026), (s * .052, .020)], .009, "ember")); o.add(mark(o.t, m, [(s * .012, -.05), (s * .022, -.02), (s * .030, .010)], .0028, "ember"))
    o.add(mark(o.t, m, [(0, .095), (0, .03)], .004, "ember")); beads = []
    for i in range(34):
        a = TAU * i / 34; p = np.array([.02 + .115 * math.cos(a), .105 * math.sin(a), 0]); z = o.H["neck01"][2] - .02 - .16 * max(0, math.cos(a)) ** 1.2 - .02; q = surface([o.shirt]).find_nearest(Vector((p[0], p[1], z))); q = np.array(q[0]) + np.array(q[1]) * .012; beads.append(o.t.ball(q, (.0095,) * 3, 8, 6))
    o.add(join("beads", beads, "wood", "Chest"))
    return o.done(None, None, False)


def bulwark(_):
    o = Outfit(1.86, .9, gender=1, age=.55, muscle=.95, weight=.85, height=.6, ideal=.3, race=WEST, details={"torso/torso-scale-horiz-incr": .4, "neck/neck-scale-horiz-incr": .6})
    o.trousers("ink", 1.62, .05); o.top("ink", 1.92, .012, .016); o.coat("hakama", o.H["lowerleg01.L"][2] - .04, 1.3, 20, 8); o.boots("blackleather", .80)
    o.vest("bronze", "lace", .046, .052, "lacquer"); o.pauldrons("bronze", "lace", 5, .046, .046, -.05, 82, "lacquer", .22, .024); o.sash("maroon", "leather", .09, buckle="bronze"); o.tassets("bronze", "lace", .36, .056, .048, trim="lacquer", start=-.045, grow=.26); o.legplates("bronze", "lacquer", rows=(0, 5), shin=(.06, .84), wide=.09)
    o.bracers("bronze", "lacquer", .16, .92); o.gloves("blackleather"); o.headskin("ink"); o.add(helmet(o.t, "bronze", "lacquer", None, "bronze", "lace", crest="gold")); m = o.mask("lacquer", (.098, .080, .118), (.020, 0, -.034))
    for s in (1, -1):
        o.add(mark(o.t, m, [(s * .012, .030), (s * .030, .038), (s * .054, .046)], .010, "ember")); o.add(mark(o.t, m, [(s * .006, .045), (s * .028, .058), (s * .060, .070)], .013, "bronze", .006)); o.add(mark(o.t, m, [(s * .006, -.045), (s * .024, -.050), (s * .040, -.066)], .010, "bronze", .005))
    o.add(mark(o.t, m, [(0, .04), (0, .01), (0, -.012)], .016, "lacquer", .012))
    return o.done(None, None, False)


def veiled(_):
    o = Outfit(1.72, .9, gender=.15, age=.42, muscle=.55, weight=.22, height=.5, ideal=.8, race=EAST)
    o.trousers("ink", 1.52, .040); o.top("ink", 1.90, .012, .018); o.coat("ink", o.H["upperleg01.L"][2] - .20, 1.25, 40, 7, .05); o.wraps("ink", .30, .90); o.boots("blackleather", .82); o.cross("hakama", .040, .004); o.sash("cord", "ink", .075, tails="cord", tail_len=.50)
    for s in "LR":
        p, q = o.H[f"lowerarm01.{s}"], o.H[f"wrist.{s}"]
        for u in np.linspace(.30, .92, 6):
            c = p + (q - p) * u; near = [x[np.linalg.norm(x - c, axis=1) < .1] for x in (o.shirt.v, o.skin)]; o.add(outward(o.t.band("wrap", near, c, q - p, .024, .003, "hakama", pad=.001, count=30, near=.014, reach=.07, tilt=.004)))
    o.gloves("ink", .002); o.add(facecloth(o.t, "ink", -.12, -.010)); o.add(hood(o.t, "ink", 48, .014, .13, .014, peak=.014)); o.headskin("ink", .001).f  # the hood hides the hair
    o.hidden.pop(); o.out.pop(); o.pauldrons("lacquer", None, 3, .036, .05, spread=60)
    return o.done(dict(tone=(.74, .56, .44), brow=(.04, .03, .03), blush=.3, seed=14, liner=.9), dict(iris=(.32, .12, .60)))


def husk(_):
    o = Outfit(1.75, .1, .45, gender=1, age=.8, muscle=.25, weight=.05, height=.5, ideal=.05, race=EAST)
    o.trousers("rags", 1.35, .030, gather=False, expand=.05); o.top("rags", 1.35, .010, .014); o.coat("rags", o.H["lowerleg01.L"][2] + .02, 1.15, 26, 6, .07); o.cross("ink", .030, .004); o.sash("wood", None, .035)
    for k, p in enumerate((o.skirt, o.legs)):  # torn hems
        hem = p.v[np.unique([i for q in p.f for i in q])][:, 2].min(); q = tear(p, .62, hem, hem + .30, 3 + k, 30); p.v, p.f, p.uv = q.v, q.f, q.uv
    o.hidden[0] = (o.leg > -5) & (o.leg < 1.0); o.add(loose(o.t, "blackhair", 200, (.22, .36), .0052), o.t.cap("blackhair", .003))
    return o.done(dict(tone=(.40, .44, .42), brow=(.10, .11, .10), blush=-.8, seed=15, age=1.0, liner=1.2, lips=(.26, .29, .30)), dict(iris=(.55, .80, .82)))


def singer(_):
    o = Outfit(1.84, .15, .15, gender=0, age=.45, muscle=.3, weight=.15, height=.7, ideal=.7, race=EAST, details={"neck/neck-scale-vert-incr": .5})
    o.trousers("white", 1.7, .02); o.top("white", .55, .012, .020); o.coat("white", .035, 2.05, 0, 12, .10, expand=.03); o.boots("cream", .8)
    o.sleeves("white", 1.98, .15, .34, "gold", frames=42); o.cross("slate", .042, .005); o.sash("slate", "gold", .13, tails="slate", tail_len=.75); o.cords("cord", ((25, 95, .12), (265, 335, .12)), tassel=((25, .06, .20), (335, .06, .20)))
    o.headskin("white"); m = o.mask("porcelain", (.098, .078, .128), (.018, 0, -.020)); mouth = o.t.ball(dress.project([[0, 0, m.o[2] - .062]], (-1, 0, 0), [m])[0] - [.004, 0, 0], (.007, .014, .023), 16, 12); o.add(Piece("mouth", *mouth, "ink", "Head"))
    for s in (1, -1):
        o.add(mark(o.t, m, [(s * .016, .018), (s * .034, .012), (s * .052, .018)], .005, "ink")); o.add(mark(o.t, m, [(s * .034, .008), (s * .035, -.03), (s * .033, -.075)], .0032, "cord"))
    o.add(hood(o.t, "white", 58, .012, .30, .018, peak=.03, trim="gold")); r = o.t.tube([m.o + [-.05 + .0 * a, .16 * math.cos(a), .06 + .16 * math.sin(a)] for a in np.linspace(0, TAU, 41)], .0045, 6, cap=False); o.add(outward(Piece("ring", *r, "gold", "Head")))
    return o.done(None, None, False)


# ---- the town ----

def townsfolk(size, gender, age, race, tone, top, low, trim, sash, seed, robe=False, hat=None, hair="topknot", colour="blackhair", weight=.45, extra=None, old=0.0, stubble=0.0, sleeves=True):
    def make(_):
        rng = np.random.default_rng(seed); o = Outfit(size, .25, .30, gender=gender, age=age, muscle=.4 if gender > .5 else .3, weight=weight, height=.5, ideal=.55 if gender > .5 else .75, race=race, details={"nose/nose-width2-incr" if seed % 2 else "nose/nose-width2-decr": .3 * rng.random(), "chin/chin-width-incr" if seed % 3 else "chin/chin-width-decr": .5 * rng.random(), "head/head-scale-horiz-incr" if seed % 4 < 2 else "head/head-scale-horiz-decr": .3 * rng.random(), "eyes/*-eye-scale-incr": .2 * rng.random()})
        knee = o.H["lowerleg01.L"][2]; o.trousers(low, 1.60, .045 if not robe else .025); o.top(top, .55 if sleeves == "wide" else (1.88 if sleeves else 1.15), .018, .024)
        if robe:
            o.coat(top, .11, 1.42, 7, 9, .06); o.boots("blackleather", .86)
        else:
            o.coat(top, knee + .12, 1.24, 15, 8); o.wraps("grey" if low != "grey" else "ink", .40); o.boots("leather", .85)
        if sleeves == "wide":
            o.sleeves(top, 1.90, .095, .16)
        o.cross(trim, .036, .005); o.sash(sash, None if robe else "leather", .11 if robe and gender < .5 else .07, tails=sash if not robe else None)
        if hair == "topknot":
            e = .5 * (o.H["eye.L"] + o.H["eye.R"]); at = np.array([o.H["head"][0] - .035, 0, o.skin[:, 2].max() + .004]); o.add(o.t.cap(colour, .003), combed(o.t, colour, at, 170)); o.add(bun(o.t, colour, at - [0, 0, .006], .021, (-.3, 0, 1), "wood"))
        elif hair == "bun":
            at = np.array([o.skin[o.skin[:, 2] > o.skin[:, 2].max() - .12][:, 0].min() - .004, 0, o.skin[:, 2].max() - .070]); o.add(o.t.cap(colour, .004), combed(o.t, colour, at + [.012, 0, 0], 190, .0062, .009)); o.add(bun(o.t, colour, at, .036, (-1, 0, .25), "gold"))
        elif hair == "short":
            o.add(o.t.cap(colour, .003), cropped(o.t, colour, 330, (.024, .042)))
        elif hair == "long":
            o.add(o.t.cap(colour, .004), loose(o.t, colour, 230, (.24, .34)))
        elif hair == "thin":
            o.add(o.t.cap(colour, .0015, .02), cropped(o.t, colour, 150, (.014, .024), .0034, hairline=.02))
        if hat == "straw":
            o.add(straw(o.t, "straw", .28, .125, cord="ink", tilt=3))
        if extra:
            extra(o)
        return o.done(dict(tone=tone, brow=(.05, .04, .035) if colour != "greyhair" else (.55, .53, .50), beard=stubble, goatee=getattr(o, "goatee", 0.0), blush=.35, seed=seed, age=old, brow_thick=1.1 if gender > .5 else .85, liner=0 if gender > .5 else .35, lips=(.52, .27, .23) if gender > .5 else (.60, .24, .22)), dict(iris=(.13 + .1 * rng.random(), .075, .04)))
    return make


def cape(mat):
    """A farmer's rain cape of straw, tied at the neck."""
    def put(o):
        rng = np.random.default_rng(9); rd = Round(o.t, [torso_only(o.t, o.shirt.v), o.shirt.v[np.linalg.norm(o.shirt.v - (o.H["upperarm01.L"]), axis=1) < .12], o.shirt.v[np.linalg.norm(o.shirt.v - (o.H["upperarm01.R"]), axis=1) < .12]], [0, 0, o.waist], (0, 0, 1), np.linspace(.04, o.H["neck01"][2] - o.waist - .02, 12), pad=.012, near=.03, ease=4); top = o.H["neck01"][2] - o.waist - .03; parts = []
        for layer, (z, L) in enumerate(((top - .14, .26), (top - .07, .24), (top, .22))):
            for a in np.linspace(38, 322, 120):
                a = math.radians(a + rng.normal(0, 1)); l = L * rng.uniform(.8, 1.1); line = [rd.point(np.array(a), np.array(z - l * u), .006 + .010 * layer + .035 * u + rng.normal(0, .002)) for u in np.linspace(0, 1, 5)]; parts.append(o.t.tube(line, np.array([.0045, .006, .006, .005, .0015]), 4))
        o.add(join("cape", parts, mat, "body", .8))
    return put


def aged(o):
    o.goatee = .95       # painted by the skin, which looks better this short than strands do


def apron(mat):
    def put(o):
        z = np.linspace(0, 1, 16); x = np.max(o.girdle.v[:, 0]); n, m = 22, 26; rd = Round(o.t, o.around(), [0, 0, o.waist], (0, 0, 1), np.linspace(-.52, -.02, 12), pad=.008, reach=.36, near=.03, ease=4); a = np.radians(np.linspace(-46, 46, m)); v = np.concatenate([rd.point(a, np.full(m, -.03 - .46 * i / (n - 1)), .004 + .003 * np.sin(a * 14) * i / n) for i in range(n)]); p = Piece("apron", v, dress.grid(None, None, n, m), mat, "skirt", keep=.8); o.add(outward(p, np.array([0, 0, o.waist - .25])))
    return put


def shawl(mat):
    def put(o):
        from wardrobe import scarf
        o.add(scarf(o.t, mat, [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .12]], 1.4, 1.0, 5))
    return put


def sister(_):
    o = Outfit(1.62, .2, .2, gender=0, age=.36, muscle=.4, weight=.22, height=.45, ideal=.9, race=(.62, .18, .20), details={"head/head-scale-horiz-decr": .2, "nose/nose-width2-decr": .3, "eyes/*-eye-scale-incr": .35, "cheek/*-cheek-bones-incr": .3})
    o.trousers("cream", 1.7, .02); o.top("ivory", .55, .014, .022); o.coat("ivory", .07, 1.55, 6, 10, .07); o.boots("cream", .86)
    o.sleeves("ivory", 1.92, .100, .20); o.cross("teal", .036, .005); o.sash("teal", "cream", .12, tails="teal", tail_len=.5)
    o.add(o.t.cap("hair", .003), o.t.locs("hair", 190, (.13, .20), .0058, fall=.55))
    return o.done(dict(tone=(.52, .34, .24), brow=(.06, .045, .04), blush=.35, seed=21, brow_thick=.8, liner=.4, lips=(.50, .24, .21)), dict(iris=(.20, .115, .05)))


def shade(_):
    o = Outfit(1.74, .15, .15, gender=.5, age=.5, muscle=.3, weight=.2, height=.5, ideal=.5, race=EAST)
    o.trousers("ghost", 1.7, .02); o.top("ghost", .55, .014, .022); o.coat("ghost", .06, 1.7, 0, 10, .08)
    o.sleeves("ghost", 1.95, .11, .22); o.cross("ghost", .036, .005); o.sash("ghost", None, .09); o.headskin("ghost"); o.add(hood(o.t, "ghost", 56, .02, .20, peak=.03)); m = o.mask("porcelain", (.092, .074, .118), (.018, 0, -.022))
    for s in (1, -1):
        o.add(mark(o.t, m, [(s * .020, .012), (s * .034, .008), (s * .048, .012)], .006, "cyan"))
    return o.done(dict(tone=(.50, .66, .68), brow=(.4, .5, .5), blush=0, seed=22), None)


# ---- guardians ----

def bellkeeper(_):
    o = Outfit(1.86, .80, gender=1, age=.5, muscle=.62, weight=.30, height=.7, ideal=.7, race=EAST, details={"neck/neck-scale-vert-incr": .5, "torso/torso-vshape-incr": .5, "head/head-scale-vert-decr": .1})
    H, w = o.H, o.waist; o.suit("ink", .005); o.legplates("lacquer", "bronze", (.10, .96), (.06, .88), (8, 8), .080); b = o.boots("lacquer", .60); o.add(straps(o.t, [b.v], "leg", .72, .020, .005, "bronze"), straps(o.t, [b.v], "leg", .97, .020, .005, "bronze"))
    o.vest("lacquer", None, .050, .046, high=.34, low=-.01, straps_=False)
    under = o.trunk; o.shirt = o.t.top("robe", w + .006, .55, loose=.034, arm=.030, expand=.05, keep=.55, neck=.0); neck = H["neck01"][2]; g = lambda z: .026 + .080 * smooth(np.asarray(z, float), w + .02, neck - .05) * (1 - .35 * smooth(np.asarray(z, float), neck - .05, neck + .03)); V = opened(o.shirt, g, .0); o.add(V); tr = surface([o.shirt]); mid = np.array([0, 0, w + .2])
    for s in (1, -1):  # the wide red lapels
        line = [[H["neck01"][0] - .062, 0, neck + .012], [H["neck01"][0] - .048, s * .046, neck + .010], [H["neck01"][0] - .010, s * .080, neck - .004]] + [[.12, s * (float(g(z)) + .016), z] for z in np.linspace(neck - .045, w + .02, 9)]
        o.add(lay("lapel", line, tr, [.060, .064, .066, .062, .056, .050], "robe", thick=.007, lift=.003, away=mid, curl=.15)); o.add(lay("lapeledge", [np.array(p) + [0, -s * .024, 0] for p in line], tr, .008, "gold", thick=.009, lift=.004, away=mid))
        o.add(lay("cross", [[.10, s * .085, neck - .07], [.13, s * .02, w + .24], [.13, -s * .045, w + .13]], surface([Piece("u", under.point(*[x.ravel() for x in np.meshgrid(np.linspace(0, TAU, 73)[:-1], np.linspace(0, .36, 14))], .013), [[i * 72 + j, i * 72 + (j + 1) % 72, (i + 1) * 72 + (j + 1) % 72, (i + 1) * 72 + j] for i in range(13) for j in range(72)], "x")]), .034, "blackleather", thick=.005, lift=.001 + .003 * (s > 0), away=mid))
    for p in o.out:
        if p.name in ("vest", "breast", "suit"):
            tuck(p, V, .035, .020)
    del o.shirt; body = o.t.v[np.isin(o.t.part, ["torso", "legL", "legR"])]; o.skirt = o.t.skirt("robe", w + .012, .085, 2.6, 46, 11, .115, expand=.03, frames=34, clouds=[torso_only(o.t, V.v), body * [1.12, 1.10, 1]], keep=.7, rows=52, cols=190, gravity=.35, bend=3); o.add(o.skirt)
    for p in o.out:
        if p.name in ("thighL", "thighR", "shinL", "shinR", "suit", "trim"):
            tuck(p, o.skirt, .05, .015)
    n, m, _ = o.skirt.grid; per_c, per_r = m / 2.9, n / (w - .085); st = []; rng = np.random.default_rng(6)
    for i in range(13):
        x, y, s = .13 + 2.64 * i / 12, .105 + .035 * (i % 2) + rng.uniform(-.01, .01), .135 + .035 * (i % 2); st += [np.stack([q[:, 0] * per_c, n - 1 - q[:, 1] * per_r], 1) for q in cloud(x, y, s, 1 if i % 2 else -1)]
    o.add(stitch("hemclouds", o.skirt, st, .0085, "cream"))
    for s in "LR":
        p = o.add(sleeve(o.t, s, "robe", .10, 1.66, .150, .24, .024, frames=42, keep=.8)); tuck(V, p, .05, only=on_arm(o.t, V.v, s)); [tuck(q, p, .03, only=on_arm(o.t, q.v, s)) for q in o.out if q.name == "suit"]; st = []
        for i in range(4):
            st += [np.stack([(4 + 9 * i) + q[:, 0] / .016, 24.5 - q[:, 1] / .020], 1) for q in cloud(.0, .0, .085, 1 if i % 2 else -1)]
        o.add(stitch("cuffclouds", p, st, .005, "cream", follow="body")); o.add(outward(Piece("hem", *o.t.tube(p.v.reshape(30, 44, 3)[-1][list(range(44)) + [0]], .005, 6, cap=False), "robe", "body")))
        # Shoulder cap: red, edged and scrolled with gold.
        sg = 1 if s == "L" else -1; a, b_ = H[f"upperarm01.{s}"], H[f"lowerarm01.{s}"]; rd = Round(o.t, [V.v[np.linalg.norm(V.v - a, axis=1) < .22]], a, b_ - a, np.linspace(-.07, .15, 9), (0, sg, .5), .006, .14, .022, 4); R, C = 14, 34; g = np.radians(np.linspace(-92, 92, C)); hs = [(-.055 + (.165 - .055 * np.abs(g / 1.6) ** 2) * i / (R - 1)) for i in range(R)]; c = Piece("cap" + s, np.concatenate([rd.point(g, h, .016 + .040 * (i / (R - 1)) ** 2) for i, h in enumerate(hs)]), dress.grid(None, None, R, C), "robe", "Shoulder" + s); c = outward(c, a); c.grid = (R, C, False); o.add(c); rim = c.v.reshape(R, C, 3)
        o.add(outward(Piece("capedge", *o.t.tube(np.vstack([rim[::-1, 0], rim[0, 1:-1], rim[:, -1], rim[-1, 1:-1][::-1], rim[-1:, 0]]), .0065, 7, cap=False), "gold", "Shoulder" + s))); o.add(stitch("scroll", c, [np.stack([17 + sx * (4 + q[:, 0] * 90), 7.5 + sy + q[:, 1] * 60], 1) for sx, sy in ((1, 0), (-1, 0)) for q in (spiral(.02, 0, .055, 1.4, 0, 1), spiral(.10, .02, .035, 1.2, math.pi, -1), np.stack([np.linspace(-.03, .13, 14), .055 + .012 * np.sin(np.linspace(0, 5, 14))], 1))], .010, "gold", .004, "Shoulder" + s))
    o.bracers("lacquer", "bronze", .22, .95); o.gloves("blackleather"); o.sash("ink", None, .10); x = np.max(o.girdle.v[:, 0]); r = lambda a: np.array([[1, 0, 0], [0, math.cos(a), math.sin(a)], [0, -math.sin(a), math.cos(a)]])
    for k, (e, m_) in enumerate(((.030, "gold"), (.019, "lacquer"))):
        o.add(o.t.box("diamond", [x + .002 + .004 * k, 0, w - .012], np.array([.006, e, e]), r(math.pi / 4), m_, "Pelvis", .12))
    back = np.min(o.girdle.v[:, 0]); o.add(Piece("boss", *o.t.ball([back - .002, 0, w - .012], (.012, .036, .036), 20, 12), "gold", "Pelvis"))
    o.cords("cord", ((14, 92, .075), (14, 100, .125), (268, 346, .075), (260, 346, .125), (100, 178, .10), (182, 260, .10)), tassel=((14, .05, .17), (346, .05, .17), (180, .08, .20)))
    o.headskin("ink"); o.add(outward(o.t.band("throat", [o.skin[np.linalg.norm(o.skin - o.neck, axis=1) < .11]], o.neck + [.002, 0, .010], (.16, 0, 1), .070, .006, "blackleather", pad=.008)))
    k = o.mask("porcelain", (.108, .086, .158), (.016, 0, -.010)); o.add(mark(o.t, k, [(0, .118), (0, .06), (0, .0), (0, -.05), (0, -.092)], [.003, .007, .008, .006, .002], "goldlight"))
    for s in (1, -1):
        o.add(mark(o.t, k, [(s * .020, .014), (s * .036, .021), (s * .052, .030)], [.003, .006, .002], "ink"))
    return o.done(None, None, False)


def silkwidow(_):
    o = Outfit(1.80, .9, gender=0, age=.45, muscle=.4, weight=.2, height=.7, ideal=.9, race=EAST, details={"neck/neck-scale-vert-incr": .3})
    w = o.waist; o.trousers("ink", 1.7, .02); o.top("ink", .55, .010, .018); o.coat("ink", .05, 1.95, 30, 11, .11, expand=.03); o.boots("blackleather", .7); n, m, _ = o.skirt.grid; rng = np.random.default_rng(4)
    web = [np.stack([np.full(12, 6 + 9.2 * i), np.linspace(n - 2, n * (.35 + .2 * (i % 2)), 12)], 1) for i in range(16)] + [np.stack([np.linspace(6 + 9.2 * i, 15.2 + 9.2 * i, 9), n - 3 - 6 * j + 2.6 * np.sin(np.linspace(0, math.pi, 9))], 1) for i in range(15) for j in range(4)]; o.add(stitch("web", o.skirt, web, .005, "cord"))
    o.sleeves("ink", 1.80, .135, .26, "cord", frames=42); o.cross("cord", .045, .006); o.sash("robe", "gold", .15, tails="cord", tail_len=.7); at = np.array([o.H["head"][0] - .045, 0, o.skin[:, 2].max() - .010]); o.add(o.t.cap("blackhair", .005), combed(o.t, "blackhair", at, 220, .0062, .010)); o.add(bun(o.t, "blackhair", at, .042, (-.45, 0, 1)))
    for a in (-58, -30, 30, 58):
        d = np.array([-.25, math.sin(math.radians(a)), math.cos(math.radians(a))]); o.add(outward(Piece("needle", *o.t.tube([at + [0, 0, .02] - d * .02, at + [0, 0, .02] + d * .12], np.array([.0034, .0010]), 6), "gold", "Head"))); o.add(Piece("bead", *o.t.ball(at + [0, 0, .02] + d * .075, (.007,) * 3, 9, 7), "cord", "Head"))
    o.add(facecloth(o.t, "cord", -.12, -.030, .005))
    return o.done(dict(tone=(.90, .84, .80), brow=(.05, .03, .03), blush=.1, seed=31, liner=1.6, brow_thick=.6, lips=(.6, .08, .08)), dict(iris=(.70, .08, .06)))


def mothoracle(_):
    o = Outfit(1.80, .4, .4, gender=0, age=.5, muscle=.3, weight=.2, height=.7, ideal=.7, race=WEST, details={"neck/neck-scale-vert-incr": .4})
    o.trousers("cream", 1.7, .02); o.top("cream", .55, .014, .022); o.coat("cream", .04, 2.0, 0, 13, .10, expand=.03); n, m, _ = o.skirt.grid; st = []
    for i in range(10):
        c = m * (i + .5) / 10; st += [np.stack([c + np.cos(a) * r * 6, n - 9 - np.sin(a) * r * 4.5], 1) for a in [np.linspace(0, TAU, 26)] for r in (1.0, .62)]
    o.add(stitch("eyespots", o.skirt, st, .009, "gold")); o.boots("cream", .8)
    o.sleeves("cream", 1.95, .145, .30, "gold", frames=42); o.cross("gold", .030, .006); o.sash("clay", "gold", .11, tails="cream", tail_len=.7); rng = np.random.default_rng(3); parts = []; tr = surface([o.shirt]); c = o.H["neck01"]
    for i in range(420):  # a moth's ruff
        a = TAU * rng.random(); r = .055 + .085 * rng.random(); h = tr.find_nearest(Vector((c[0] - .01 + math.cos(a) * r, math.sin(a) * r * 1.25, c[2] + .02))); q, z = np.array(h[0]), np.array(h[1]); d = norm(np.array([math.cos(a), math.sin(a), .25]) + z * .8 + rng.normal(0, .2, 3)); L = rng.uniform(.05, .085); parts.append(o.t.tube([q, q + d * L * .5, q + d * L + [0, 0, -.018]], np.array([.0052, .006, .001]), 4))
    o.add(join("ruff", parts, "snowfur", "Chest")); o.headskin("cream"); k = o.mask("porcelain", (.098, .080, .125), (.018, 0, -.018)); o.add(hood(o.t, "cream", 60, .012, .12, .016, peak=.02, trim="gold"))
    for s in (1, -1):
        e = dress.project([[0, s * .036, k.o[2] + .014]], (-1, 0, 0), [k])[0]; o.add(Piece("eye", *o.t.ball(e + [.001, 0, 0], (.010, .020, .024), 18, 12), "ink", "Head")); o.add(mark(o.t, k, [(s * .010, .055), (s * .022, .075), (s * .034, .100)], .004, "gold"))
    o.add(mark(o.t, k, [(0, .10), (0, .062)], .006, "goldlight"))
    return o.done(None, None, False)


def glassdancer(_):
    o = Outfit(1.78, .5, gender=0, age=.38, muscle=.5, weight=.12, height=.7, ideal=1.0, race=EAST)
    o.suit("slate", .003); o.shirt = [x for x in o.out if x.name == "suit"][0]; o.vest("glass", None, .040, .050, straps_=False, high=.32); o.pauldrons("glass", None, 4, .040, .045, spread=66, grow=.35, big=.012); o.legplates("glass", None, (.40, .95), (.06, .88), (4, 6), .07); o.boots("slate", .8); o.bracers("glass", "ice", .2, .92); o.gloves("slate", .002)
    del o.shirt; rd = Round(o.t, [o.skin], [0, 0, o.waist], (0, 0, 1), np.linspace(-.10, 0, 4), pad=.01, reach=.24); rng = np.random.default_rng(8); parts = []
    for ring, (n, L, up) in enumerate(((22, .42, .30), (18, .32, .55), (14, .20, .85))):  # a skirt of shards
        for i in range(n):
            a = TAU * (i + .5 * (ring % 2) + rng.uniform(-.2, .2)) / n; l = L * rng.uniform(.75, 1.2); p = rd.point(np.array(a), np.array(-.03 + .012 * ring), .0); d = norm(np.array([math.cos(a) * up, math.sin(a) * up, -1.0])); s = norm(np.cross(d, [math.cos(a), math.sin(a), 0])); z = np.cross(s, d); wd = .030 * rng.uniform(.8, 1.2); v = np.array([p - s * wd * .5, p + s * wd * .5, p + d * l * .45 + s * wd, p + d * l * .45 - s * wd, p + d * l, p + d * l * .4 + z * .010, p + d * l * .4 - z * .010]); parts.append((v, [[0, 1, 5], [1, 2, 5], [2, 4, 5], [4, 3, 5], [3, 0, 5], [1, 0, 6], [2, 1, 6], [4, 2, 6], [3, 4, 6], [0, 3, 6]]))
    o.add(join("shards", parts, "glass", "skirt")); o.sash("slate", "ice", .06); o.headskin("slate"); k = o.mask("glass", (.098, .078, .128), (.016, 0, -.016)); parts = []; c = k.o + [-.04, 0, .06]
    for i in range(46):
        a, e = rng.uniform(-1.9, 1.9) + math.pi, rng.uniform(.15, 1.45); d = np.array([math.cos(a) * math.cos(e), math.sin(a) * math.cos(e), math.sin(e)]); l = rng.uniform(.06, .17); parts.append(o.t.tube([c + d * .06, c + d * (.09 + l * .4), c + d * (.09 + l)], np.array([.010, .008, .0008]), 5))
    o.add(join("hair", parts, "ice", "Head"))
    for s in (1, -1):
        o.add(mark(o.t, k, [(s * .016, .016), (s * .034, .022), (s * .054, .018)], .006, "cyan"))
    return o.done(None, None, False)


def snowmarshal(_):
    o = Outfit(1.88, .9, gender=1, age=.62, muscle=.85, weight=.65, height=.7, ideal=.3, race=WEST, details={"torso/torso-scale-horiz-incr": .3, "chin/chin-width-incr": .6})
    o.trousers("navy", 1.62, .05); o.top("navy", 1.92, .014, .020); o.coat("navy", o.H["lowerleg01.L"][2] - .16, 1.45, 18, 9); o.boots("blackleather", .40); o.vest("iron", "navy", .040, .046, "gold"); o.pauldrons("iron", "navy", 5, .046, .044, -.05, 80, "gold", .22, .022); o.sash("white", "leather", .09, buckle="gold", tails="white"); o.tassets("iron", "navy", .38, .054, .044, trim="gold", grow=.26); o.legplates("iron", "gold", rows=(0, 5), shin=(.10, .55), wide=.08); o.bracers("iron", "gold", .16, .92); o.gloves("blackleather")
    rng = np.random.default_rng(5); parts = []; tr = surface([o.shirt]); c = o.H["neck01"]
    for i in range(620):  # fur over the shoulders
        a = TAU * rng.random(); r = .06 + .13 * rng.random(); h = tr.find_nearest(Vector((c[0] - .01 + math.cos(a) * r, math.sin(a) * r * 1.5, c[2] + .03))); q, z = np.array(h[0]), np.array(h[1]); d = norm(np.array([math.cos(a), math.sin(a), -.35]) + z * .8 + rng.normal(0, .25, 3)); L = rng.uniform(.05, .10); parts.append(o.t.tube([q, q + d * L * .5 + z * .012, q + d * L + [0, 0, -.025]], np.array([.0065, .0075, .001]), 4))
    o.add(join("fur", parts, "snowfur", "Chest", .8)); n, m = 40, 60; rd = Round(o.t, [torso_only(o.t, o.shirt.v), o.skirt.v], [0, 0, 0], (0, 0, 1), np.linspace(o.H["lowerleg01.L"][2], o.H["upperarm01.L"][2], 14), pad=.05, near=.03, ease=4); a = np.radians(np.linspace(100, 260, m)); z = np.linspace(o.H["upperarm01.L"][2] + .02, .16, n); v = np.concatenate([rd.point(a, np.full(m, x), .010 + .22 * (i / n) ** 1.4 + .018 * np.sin(a * 17) * (i / n)) for i, x in enumerate(z)]); v[:, 2] = np.repeat(z, m); pin = np.repeat(1 - smooth(np.linspace(0, 1, n), .01, .06), m); f = dress.grid(None, None, n, m)
    p = Piece("cloak", o.t.drape(v, f, pin, 34, .02, bend=1.5, extra=[(o.skirt.v, o.skirt.f)]), f, "navy", "skirt", keep=.8); p.grid = (n, m, False); clear_of(p, [x for x in o.out if x.name in ("skirtplates", "vest", "breast", "rim", "sash", "belt")]); o.add(outward(p, np.array([.3, 0, .8]))); o.add(helmet(o.t, "iron", "gold", "white", "iron", "navy", crest="gold")); o.add(cropped(o.t, "greyhair", 120), o.t.cap("greyhair", .002))
    return o.done(dict(tone=(.80, .64, .56), brow=(.75, .74, .73), blush=1.0, seed=33, age=.9, beard=.3, goatee=1.0, brow_thick=1.6), dict(iris=(.45, .62, .75)))


def mutechoir(_):
    o = Outfit(1.86, .15, .15, gender=.5, age=.5, muscle=.3, weight=.2, height=.8, ideal=.6, race=EAST, details={"neck/neck-scale-vert-incr": .6})
    o.trousers("white", 1.7, .02); o.top("white", .55, .016, .026); o.coat("white", .02, 2.2, 0, 14, .11, expand=.03)
    o.sleeves("white", 1.98, .16, .40, frames=44); o.cross("ink", .055, .006); o.sash("ink", None, .14, tails="ink", tail_len=.85); o.gloves("ink"); o.headskin("ink"); o.add(hood(o.t, "white", 56, .02, .28, .020, peak=.05)); k = o.mask("porcelain", (.100, .080, .134), (.018, 0, -.016))
    for s in (1, -1):
        o.add(mark(o.t, k, [(s * .016, .016), (s * .034, .010), (s * .052, .016)], .004, "ink"))
    o.add(mark(o.t, k, [(-.030, -.066), (0, -.062), (.030, -.066)], .003, "ink"))
    for x in np.linspace(-.026, .026, 6):  # the sewn mouth
        o.add(mark(o.t, k, [(x, -.054), (x + .002, -.064), (x, -.074)], .0024, "cord"))
    return o.done(None, None, False)


def lastferryman(_):
    o = Outfit(1.88, .85, gender=1, age=.8, muscle=.45, weight=.2, height=.8, ideal=.2, race=EAST)
    o.trousers("ink", 1.6, .04); o.top("grey", .55, .018, .028); o.coat("grey", .10, 1.65, 14, 10, .09, expand=.03); o.boots("blackleather", .6)
    o.sleeves("grey", 1.85, .12, .22); o.cross("ink", .050, .006); o.sash("tan", None, .06, tails="tan", tail_len=.5); o.cords("tan", ((30, 110, .10), (250, 330, .10))); cape("straw")(o); o.headskin("ink"); k = o.mask("ink", (.090, .072, .115), (.012, 0, -.022))
    for s in (1, -1):
        o.add(mark(o.t, k, [(s * .022, .010), (s * .034, .013), (s * .046, .010)], .007, "violet"))
    o.add(straw(o.t, "straw", .36, .15, cord="ink", tilt=5)); o.gloves("ink")
    return o.done(None, None, False)


CLOSE, CROWD, BOSS = (1.0, .35, .10), (.8, .28, .08), (1.0, .4, .12)
# Every modelled look: its maker, how many triangles to keep at each distance, and the width of its skin picture.
LOOKS = {
    "Ren": (ren, CLOSE, 2048), "Sister": (sister, CLOSE, 2048), "Shade": (shade, CROWD, 1024),
    "Town0": (townsfolk(1.72, 1, .45, EAST, (.70, .50, .37), "slate", "hakama", "cream", "ink", 41, hat="straw", hair="short", stubble=.4, extra=cape("straw")), CROWD, 1024),
    "Town1": (townsfolk(1.62, 0, .42, EAST, (.80, .61, .49), "maroon", "cream", "cream", "olive", 42, True, hair="bun", sleeves="wide"), CROWD, 1024),
    "Town2": (townsfolk(1.68, 1, .82, EAST, (.74, .56, .44), "olive", "grey", "ink", "tan", 43, hair="topknot", colour="greyhair", weight=.35, extra=aged, old=1.0), CROWD, 1024),
    "Town3": (townsfolk(1.65, 0, .5, SOUTH, (.58, .40, .29), "moss", "hakama", "cream", "clay", 44, True, hair="long", sleeves="wide", extra=shawl("clay")), CROWD, 1024),
    "Town4": (townsfolk(1.74, 1, .38, WEST, (.78, .60, .50), "cream", "olive", "maroon", "maroon", 45, True, hair="topknot", colour="brownhair", sleeves="wide"), CROWD, 1024),
    "Town5": (townsfolk(1.66, 1, .55, SOUTH, (.50, .335, .24), "clay", "grey", "cream", "ink", 46, hair="thin", weight=.75, stubble=.6, sleeves=False, extra=apron("ink")), CROWD, 1024),
    "Watchman": (watchman, CROWD, 1024), "Halberdier": (halberdier, CROWD, 1024), "Slinger": (slinger, CROWD, 1024), "Chanter": (chanter, CROWD, 1024), "Bulwark": (bulwark, CROWD, 1024), "Veiled": (veiled, CROWD, 1024), "Husk": (husk, CROWD, 1024), "Singer": (singer, CROWD, 1024),
    "Bellkeeper": (bellkeeper, BOSS, 1024), "SilkWidow": (silkwidow, BOSS, 2048), "MothOracle": (mothoracle, BOSS, 1024), "GlassDancer": (glassdancer, BOSS, 1024), "SnowMarshal": (snowmarshal, BOSS, 2048), "MuteChoir": (mutechoir, BOSS, 1024), "LastFerryman": (lastferryman, BOSS, 1024),
}
