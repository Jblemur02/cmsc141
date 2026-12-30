"""The Lensmaker: a lighthouse that went walking. The lamp room is his head, two shutters are his eyelids, and the legs of his tripod stand behind him like the rays of the sunrise he sold."""
import math
import numpy as np
from cast import FABRIC
from clay import *
from colossus import *
from person import finer
from fittings import Round, lay, surface, tear as rip, torso_only
from mathutils import Vector
from wardrobe import scarf

LOOK, SHARES = "Lensmaker", GIANT
FABRIC.update({
    "lensmaker_oilskin": ("Plain", (.082, .098, .094), .84, 0, .4), "lensmaker_lining": ("Cloth", (.36, .155, .070), 1, 0, 1), "lensmaker_brass": ("Plain", (.98, .66, .29), .62, 1, .1), "lensmaker_verdigris": ("Bronze", (.60, .98, .86), 1.15, .55, .3), "lensmaker_iron": ("Plain", (.185, .195, .205), .95, 1, .3),
    "lensmaker_glass": ("Plain", (.50, .72, .66), .17, .30, 0), "lensmaker_amber": ("Plain", (.95, .40, .08), .20, .15, 0), "lensmaker_sea": ("Plain", (.10, .42, .38), .18, .20, 0), "lensmaker_smoke": ("Plain", (.10, .10, .11), .16, .30, 0), "lensmaker_mirror": ("Plain", (1.12, 1.18, 1.22), .16, 1, 0),
    "lensmaker_wick": ("Glow", (1.0, .60, .24), 2.6, 0, 0), "lensmaker_pane": ("Glow", (1.0, .50, .16), .55, 0, 0), "lensmaker_salt": ("Plain", (1.30, 1.36, 1.38), .55, 0, .3), "lensmaker_crust": ("Plain", (.80, .84, .85), .95, 0, .6), "lensmaker_driftwood": ("Timber", (3.3, 2.95, 2.5), 1.05, 0, 1), "lensmaker_glove": ("Plain", (.150, .092, .060), .85, 0, .5),
    "lensmaker_scarf": ("Cloth", (.66, .245, .085), 1, 0, 1), "lensmaker_trousers": ("Cloth", (.135, .140, .150), 1, 0, 1), "lensmaker_soot": ("Plain", (.045, .042, .040), 1.2, 0, .2),
})
COAT, BRASS, COPPER, IRON, WOOD = "lensmaker_oilskin", "lensmaker_brass", "lensmaker_verdigris", "lensmaker_iron", "lensmaker_driftwood"
UP_, R_ = 6.0, 14.6  # how far the lamp room stands over the head joint, and the radius of the glass, centimetres
LENS = UP_ + 8.5


def crystals(points, out, size, seed, follow="body", keep=1.0):
    """Salt grows in cubes that stand crooked in each other."""
    rng = np.random.default_rng(seed); V, F, T, b = [], [], [], 0; box = np.array([[x, y, z] for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)], float); q = [[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]]
    for p, o in zip(points, out):
        z = norm(o + rng.normal(0, .5, 3)); x = norm(np.cross(z, rng.normal(0, 1, 3))); A = np.stack([x, np.cross(z, x), z]); s = rng.uniform(*size)
        for k in range(rng.integers(1, 5)):
            r = s * (1 if k == 0 else rng.uniform(.35, .75)); c = p + (rng.uniform(-1, 1, 3) * s * (k > 0)) @ A + o * r * .3; V.append(c + box * r * rng.uniform(.8, 1.1, 3) @ A); F += [[b + i for i in f] for f in q]; T.append(np.clip(.80 + .16 * box[:, 2] + rng.normal(0, .05, 8), 0, 1)); b += 8
    p = outside_all(Piece("salt", np.concatenate(V), F, "lensmaker_salt", follow, None, keep)); p.tone = np.concatenate(T); p.grain = 9.0; p.light = .5; return p


def outside_all(p):
    """Turns every cube so that it looks outward."""
    v = p.v; f = []
    for i in range(0, len(p.f), 6):
        c = v[np.unique(np.concatenate(p.f[i:i + 6]))].mean(0); f += [q if np.dot(np.cross(v[q[1]] - v[q[0]], v[q[2]] - v[q[0]]), v[q].mean(0) - c) > 0 else q[::-1] for q in p.f[i:i + 6]]
    p.f = f; return p


def salted(o, piece, count, size, seed, where, follow=None, crust=None):
    """A white crust with crystals on it."""
    rng = np.random.default_rng(seed); q, n = scatter(piece, count, rng, where); s = crystals(q, n, size, seed, follow or piece.follow); o.add(s)
    if crust:
        c = Piece(piece.name, piece.v, piece.f, piece.mat, follow or piece.follow, piece.uv); c.tone = getattr(piece, "tone", np.ones(len(c.v))); c.uv = None; low = np.array([c.v[q].mean(0) for q in c.f])[:, 2]; c.f = [q for q, z in zip(c.f, low) if z < low.min() + .30]; c = grown_over(finer(tidy(c), .0075), crust, "lensmaker_crust", .0012, "crust", .2); c.keep = .5; o.add(c)


def lens(at, axis, r, mat, follow, frame=BRASS, n=22):
    """A ground glass in a turned ring."""
    a = norm(np.asarray(axis, float)); return [lathe(at, a, [(r * .96, -.10 * r), (r * 1.14, -.08 * r), (r * 1.18, .02 * r), (r * 1.14, .13 * r), (r * 1.02, .16 * r), (r * .96, .08 * r)], frame, follow, n, "ring"), lathe(at, a, [(r * 1.0, -.02 * r), (r * .96, .06 * r), (r * .72, .17 * r), (r * .36, .24 * r), (0, .26 * r)], mat, follow, n, "glass")]


def make(_):
    o = Colossus(1.88, .8, 1.0, 20, (29, 27, 19), gender=1, age=.65, muscle=.45, weight=.25, height=.7, ideal=.5)
    coat(o); lantern(o); belongings(o); tripod(o); return o.done()


def creased(p, high, size, seed):
    """Sharp folds in heavy cloth, lying across the way it hangs."""
    n = normals(p.v, p.f); q = p.v * 100 * [1, 1, 1.9] + 2.5 * np.stack([noise(p.v * 100, 11, seed + k) for k in range(3)], 1); r = (1 - np.abs(noise(q, size, seed + 5)) * 2.4) * .65 + (1 - np.abs(noise(q, size * .45, seed + 6)) * 2.4) * .35; p.v = p.v + n * (high * r)[:, None]; return shade(p, lambda v: .80 + .20 * smooth(r, -.4, .7))


def coat(o):
    """An oilskin with a storm collar, stiff with salt, over thin legs in tall boots."""
    H, t = o.H, o.t; add = o.add; W = o.waist; S = H["upperarm01.L"]; rng = np.random.default_rng(5); K = H["lowerleg01.L"][2]
    legs = o.trousers("lensmaker_trousers", 1.26, .020); shirt = creased(o.top(COAT, 1.93, .018, .026, keep=.62), .0075, 8, 21); shirt.light = .25
    trunk = [torso_only(t, shirt.v), legs.v]; low = K - .10; skirt = t.skirt(COAT, W + .010, low, 1.45, 46, 9, .055, expand=.03, frames=40, clouds=trunk, keep=.6, bend=2.2, rows=44, cols=132)
    rip(skirt, .55, low - .02, low + .16, 6); shade(skirt, lambda v: .62 + .38 * smooth(v[:, 2], low, low + .30)); creased(skirt, .004, 9, 41); c = np.array([skirt.v[q].mean(0) for q in skirt.f]); a = np.abs(np.degrees(np.arctan2(c[:, 1], c[:, 0]))); f = [q for q, k in zip(skirt.f, (a < 158) | (c[:, 2] > W - .03)) if k]; skirt.uv = [u for u, k in zip(skirt.uv, (a < 158) | (c[:, 2] > W - .03)) if k]; skirt.f = f; add(skirt)
    hem = lambda c, n: c[:, 2] < low + .02 + .11 * noise(c * 100, 7, 3) + .10 * noise(c * 100, 1.6, 4); salted(o, skirt, 150, (.0022, .0068), 7, lambda c, n: c[:, 2] < low + .13, "skirt", hem)
    tree = surface([shirt]); o.cloth = tree; o.trunk = Round(t, [torso_only(t, shirt.v)], [0, 0, 0], UP, np.linspace(W - .02, S[2] - .02, 14), ease=3)
    # Buttoned to the side, the way keepers wore it, with a flap over the seam.
    g = [[.30, -.050, S[2] - .05], [.30, -.058, S[2] - .16], [.30, -.050, W + .04]]; mid = np.array([0, 0, W + .2]); edge = lay("flap", front(tree, g), tree, .010, COAT, "Chest", .008, .001, away=mid); add(edge)
    for z in np.linspace(S[2] - .075, W + .055, 5):
        for y in (-.078, .072):
            h = tree.ray_cast(Vector((1, y, z)), Vector((-1, 0, 0)))
            if h[0] is not None:
                n = norm(np.array(h[1]) * (1 if h[1][0] > 0 else -1)); add(lathe(np.array(h[0]) + n * .001, n, [(.0125, -.003), (.0130, .002), (.0105, .0045), (.0095, .0035), (.0060, .0050), (0, .0060)], BRASS, "Chest", 12, "button"))
    # Lapels that no longer button over the scarf.
    for s in (1, -1):
        g = np.array([[-.095, s * .030, S[2] + .050], [-.060, s * .085, S[2] + .050], [.010, s * .108, S[2] + .035], [.085, s * .092, S[2] - .015], [.125, s * .058, S[2] - .085], [.140, s * .012, S[2] - .150]]); add(lay("lapel", g, tree, [.050, .062, .070, .074, .062, .016], COAT, "Chest", .007, .003, away=mid)); add(lay("lapeledge", g + [[0, 0, 0], [0, s * .030, 0], [.004, s * .034, -.004], [.0, s * .034, -.012], [0, s * .030, -.010], [0, s * .004, -.004]], tree, .007, "lensmaker_lining", "Chest", .009, .003, away=mid))
    # Turned cuffs with a brass button each, over burnt gloves.
    for p in hands(o, "lensmaker_glove", .0055, 1.86, .7):
        add(p)
    for sd, s in (("L", 1), ("R", -1)):
        e, w = H[f"lowerarm01.{sd}"], H[f"wrist.{sd}"]; L = np.linalg.norm(w - e); near = np.isin(o.part_of(shirt.v), ["fore" + sd, "arm" + sd]); rd = o.limb(f"lowerarm01.{sd}", f"wrist.{sd}", np.linspace(.0, 1.08, 13), [shirt.v[near], o.skin], reach=.11, ease=4)
        u = plate(rd, -180, 180, .66 * L, 1.0 * L, lambda a, v: .007 + .012 * v ** 1.5, 36, 9); add(u.shell("cuff", COAT, .006, "Fore" + sd, .7, 9)); add(u.rim("cuffrim", "lensmaker_lining", .0040, "Fore" + sd, "b", 5))
        for z in (.72, .82):
            p = rd.point(np.array(s * 1.7), np.array(z * L), .015); out = norm(p - rd.at - rd.z * z * L); add(lathe(p, out, [(.0085, -.003), (.0090, .002), (.0060, .004), (0, .0045)], BRASS, "Fore" + sd, 10, "button"))
    for p in o.t.boots("blackleather", "rubber", .22, .011, .012):
        p.light = .3; add(p)
        if p.name == "boots":
            salted(o, p, 60, (.0028, .0070), 9, lambda c, n: (c[:, 2] < .16) & (n[:, 2] > -.2), "body", lambda c, n: c[:, 2] < .040 + .035 * noise(c * 100, 5, 5) + .045 * noise(c * 100, 1.3, 6))
    for sd in "LR":  # the turned tops of the boots
        k, f = H[f"lowerleg01.{sd}"], H[f"foot.{sd}"]; L = np.linalg.norm(f - k); rd = o.limb(f"lowerleg01.{sd}", f"foot.{sd}", np.linspace(-.02, .6, 9), [legs.v, o.skin], reach=.12, ease=4); u = plate(rd, -180, 180, .15 * L, .32 * L, lambda a, v: .010 + .014 * np.sin(math.pi * np.clip(v, 0, 1) * .55), 34, 7); add(u.shell("boottop", "blackleather", .006, "Shin" + sd, .7, 7)); add(u.rim("boottop", "blackleather", .005, "Shin" + sd, "tb", 5))
    o.belt = np.concatenate([skirt.v[skirt.v[:, 2] > W - .12], torso_only(t, shirt.v)[torso_only(t, shirt.v)[:, 2] < W + .06]])


def front(tree, line):
    """Drops a line onto the front of the coat."""
    out = []
    for p in np.asarray(line, float):
        h = tree.ray_cast(Vector((1, p[1], p[2])), Vector((-1, 0, 0))); out.append(np.array(h[0]) if h[0] is not None else p * [.3, 1, 1])
    return np.array(out)


def opened_(p, at):
    """Cuts a round window for the lens in the front of the drum."""
    q = finer(p, .017); c = np.array([q.v[f].mean(0) for f in q.f]) - at; q.f = [f for f, k in zip(q.f, (c[:, 0] > 0) & (np.hypot(c[:, 1], c[:, 2]) < (R_ + .35) * .01)) if not k]; return tidy(q)


def lantern(o):
    """The lamp room: gallery, drum with leaded panes, the great stepped lens, shutters and a copper roof."""
    H, t = o.H, o.t; add = o.add; J = o.F["Head"][0]; P = lambda x, y, z: J + np.array([x, y, z + UP_]) * .01; c = lambda q: [(r * .01, h * .01) for r, h in q]; X = np.array([1.0, 0, 0]); rng = np.random.default_rng(3)
    # Font of the lamp for a neck, with the wheel that turns the wick.
    n = H["neck01"]; f = P(0, 0, -9.5); base = np.array([n[0] - .004, 0, n[2] - .030]); d = f - base; L = np.linalg.norm(d); font = lathe(base, d, [(.070, -.03), (.082, .0), (.080, .012), (.060, .020), (.052, .030), (.066, .046), (.086, L - .034), (.084, L - .022), (.060, L - .010), (.060, L + .005)], BRASS, "Neck", 30, "font"); worn(font, dark=.5); add(font)
    w = base + d * .62; add(rod("spindle", [w, w + [.035, .105, .0]], .0055, 7, BRASS, "Neck")); add(lathe(w + [.035, .105, 0], [.32, .95, 0], [(.0, -.004), (.022, -.004), (.026, .0), (.022, .004), (0, .005)], BRASS, "Neck", 14, "wheel", ridge=.07, ridges=7))
    floor = lathe(P(0, 0, -8.2), UP, c([(5, -2.6), (10, -2.4), (13, -1.2), (22.6, -.6), (23.6, 0), (23.6, 1.0), (22.6, 1.4), (17.0, 1.4), (16.8, 2.6)]), IRON, "Head", 40, "gallery"); add(worn(floor, dark=.45)); 
    for a in range(0, 360, 30):  # brackets under the gallery
        x = np.array([math.cos(math.radians(a + 15)), math.sin(math.radians(a + 15)), 0]); add(beam("bracket", [P(0, 0, -11.2) + x * .095, P(0, 0, -10.6) + x * .16, P(0, 0, -9.0) + x * .222], .010, .010, np.cross(UP, x), IRON, "Head", .2, per=2))
    # Railing, broken away in front.
    ring = lambda r, z, a0, a1, m=30: np.array([P(r * math.cos(a), r * math.sin(a), z) for a in np.radians(np.linspace(a0, a1, m))])
    for a in np.linspace(66, 286, 12):
        x = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]); bent = x * rng.uniform(-.004, .010) + (np.array([.012, 0, 0]) if a < 80 or a > 270 else 0); p = P(0, 0, -7.4) + x * .226; add(rod("post", [p, p + UP * .045 + bent * .4, p + UP * .092 + bent], .0042, 6, IRON, "Head")); add(Piece("knob", *t.ball(p + UP * .096 + bent, (.0075, .0075, .0075), 8, 6), IRON, "Head"))
    add(rod("rail", np.vstack([ring(22.8, 1.4, 66, 270), [P(5, -25, -.5), P(10, -25.5, -4.5)]]), .0042, 6, IRON, "Head"), rod("rail", ring(22.6, -2.9, 72, 286), .0030, 5, IRON, "Head"))
    # The drum: a wainscot of iron plates, leaded panes with a dim light behind them, and an iron ring under the roof.
    lo, hi = -6.8, 24.0; add(opened_(lathe(P(0, 0, lo), UP, c([(17.4, 0), (17.8, .8), (17.4, 1.6), (17.4, 6.6), (18.0, 7.2), (18.0, 8.4), (17.0, 8.8), (16.6, 8.8)]), IRON, "Head", 40, "wainscot"), P(0, 0, 8.5))); add(opened_(lathe(P(0, 0, hi), UP, c([(16.6, -3.4), (17.6, -3.2), (18.0, -2.4), (17.6, -1.2), (18.6, -.4), (18.6, 1.0)]), IRON, "Head", 40, "ringbeam"), P(0, 0, 8.5)))
    a = np.radians(np.linspace(50, 310, 53)); add(Piece("pane", np.concatenate([[P(16.5 * math.cos(x), 16.5 * math.sin(x), z) for x in a] for z in (1.6, 21.0)]), [[i, i + 1, i + 54, i + 53] for i in range(52)], "lensmaker_pane", "Head"))
    for h in (1, -1):  # lead lattice
        for k in range(17):
            a0 = 50 + 260 * k / 16; line = [(a0 + h * 40 * u, 1.6 + 19.4 * u) for u in np.linspace(0, 1, 7)]; line = np.array([P(16.9 * math.cos(math.radians(x)), 16.9 * math.sin(math.radians(x)), z) for x, z in line if 50 <= x <= 310])
            if len(line) > 1:
                add(rod("lead", line, .0034, 5, IRON, "Head"))
    for x in (50, 102, 154, 206, 258, 310):
        q = np.array([math.cos(math.radians(x)), math.sin(math.radians(x)), 0]); add(beam("mullion", [P(0, 0, 1) + q * .174, P(0, 0, 21.4) + q * .174], .016, .012, q, BRASS, "Head", .25)); add(studs([P(0, 0, z) + q * .180 for z in (3, 11.3, 19.6)], [q] * 3, .0042, IRON, "Head"))
    a = np.radians(np.linspace(0, 360, 31)[:-1]); add(studs([P(17.4 * math.cos(x), 17.4 * math.sin(x), -2.6) for x in a if abs(math.sin(x)) > .72 or math.cos(x) < 0], [[math.cos(x), math.sin(x), 0] for x in a if abs(math.sin(x)) > .72 or math.cos(x) < 0], .0048, IRON, "Head"))
    # Barrel and bezel of the lens.
    C = P(0, 0, 8.5); add(worn(lathe(C, X, c([(R_ + 1.0, 2), (R_ + 1.0, 14.2), (R_ + 2.0, 14.6), (R_ + 2.3, 15.6), (R_ + 2.0, 16.8), (R_ + .9, 17.4), (R_ + .1, 17.0), (R_ - .2, 15.6), (R_ - .2, 12)]), BRASS, "Head", 48, "bezel"), dark=.5)); a = np.radians(np.arange(0, 360, 24) + 12); add(studs([P(17.0, (R_ + 1.45) * math.cos(x), 8.5 + (R_ + 1.45) * math.sin(x)) for x in a], [X] * len(a), .0058, IRON, "Head"))
    add(lathe(C, X, c([(R_, 12.2), (0, 12.4)]), "lensmaker_wick", "Head", 40, "light")); steps = np.linspace(5.4, R_ - .3, 7)
    for k, (a0, a1) in enumerate(zip(steps, steps[1:])):  # every ring a prism, with light in the steps between them
        q = lathe(C, X, c([(a0 + .26, 12.3), (a0 + .20, 14.9 - .14 * k), (a0 + .42, 15.4 - .16 * k), (a1 - .30, 14.0 - .12 * k), (a1 - .05, 13.4 - .10 * k), (a1 - .04, 12.3)]), "lensmaker_glass", "Head", 56, "prism"); q.light = .75
        if k in (2, 4):  # chipped out
            m = np.array([q.v[f].mean(0) - C for f in q.f]); an = np.degrees(np.arctan2(m[:, 2], m[:, 1])); gone = np.abs(an - (-52 if k == 4 else 128)) < (15 if k == 4 else 11); q.f, q.uv = [f for f, z in zip(q.f, gone) if not z], [u for u, z in zip(q.uv, gone) if not z]
        add(q)
    add(lathe(C, X, c([(5.3, 12.3), (5.2, 14.8), (4.7, 15.9), (3.6, 16.7), (3.0, 16.9)]), "lensmaker_glass", "Head", 40, "bullseye"), lathe(C, X, c([(3.05, 16.6), (2.4, 17.2), (1.2, 17.6), (0, 17.7)]), "lensmaker_wick", "Head", 24, "pupil"))
    # Shutters: half moons with slats, hinged at the outer edge.
    hy, hx = 18.6, 18.4; hl, hr = o.lids((hx, hy, LENS), "Head", turn=112); R0 = R_ + 2.0
    for s, name, hinge in ((1, "LidL", hl), (-1, "LidR", hr)):
        b = Block((-2, -1, -20), (4, 20, 20), .42); disc = Both(Ball((0, 0, 0), (60, R0, R0)), Bar((1.1, 10, 0), (1.1, 9.75, 30), None, .3)); b.add(disc, 0)
        b.cut(Both(Ball((0, 0, 0), (60, R0 - 2.0, R0 - 2.0)), Bar((1.1, 11.2, 0), (8, 9.3, 30), None, .3)), .2)
        for z in np.arange(-12.6, 13, 3.6):
            b.add(Both(Ball((0, 0, 0), (60, R0 - 1.2, R0 - 1.2)), Bar((1.2, 10, z), (2.1, 9.4, .38), pitched(38), .3)), .25)
        b.add(Bar((1.4, 9.6, 0), (1.5, .75, R0 - 1.4), None, .4), .3); q = b.piece("shutter", COPPER, 4600, name, 1); worn(q, dark=.45); q.v[:, 1] *= s; q.f = [f if s > 0 else f[::-1] for f in q.f]; q.light = .5; add(set_down(q, P(18.0, 0, 8.5)))
        for z in (-7.5, 7.5):
            p = hinge + [0, 0, z * .01]; add(lathe(p - [0, 0, .016], UP, c([(0, 0), (.95, 0), (1.05, .3), (1.05, 2.9), (.95, 3.2), (0, 3.2)]), BRASS, name, 10, "hinge")); add(beam("strap", [p + [.004, 0, 0], p + [.018, -s * .025, 0], p + [.020, -s * .085, 0]], [.018] * 4 + [.016] * 4 + [.008], .005, X, BRASS, name, .2)); add(beam("lug", [p + [-.004, 0, 0], p + [-.020, -s * .008, 0]], .024, .012, UP, BRASS, "Head", .2)); add(studs([p + [.0225, -s * y, 0] for y in (.040, .068)], [X] * 2, .0040, IRON, name))
        add(rod("knob", [P(21, s * 1.0, 7.5), P(22.6, s * 1.3, 7.5)], [.004, .004], 6, BRASS, name), Piece("knob", *t.ball(P(23.0, s * 1.4, 7.5), (.0085,) * 3, 9, 7), BRASS, name))
    # Copper roof with a vent, a chimney and a small worn sun for a vane.
    top = P(0, 0, hi); q = lathe(top, UP, c([(17.5, .4), (20.4, .2), (21.0, .9), (20.6, 1.8), (18.4, 3.0), (15.6, 5.8), (11.6, 8.4), (7.4, 10.0), (5.6, 10.6), (5.4, 12.6), (6.6, 13.2), (6.6, 14.2), (5.0, 14.8)]), COPPER, "Head", 48, "roof"); add(worn(q, dark=.5))
    for a in range(0, 360, 36):
        x = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]); add(rod("rib", [top + x * r * .01 + UP * h * .01 for r, h in ((20.7, 1.8), (18.5, 3.1), (15.7, 5.9), (11.7, 8.5), (7.4, 10.1))], .0050, 5, COPPER, "Head")); add(Piece("acorn", *t.ball(top + x * .208 + UP * .010, (.010, .010, .012), 8, 6), BRASS, "Head"))
    add(lathe(top, UP, c([(4.2, 14.0), (4.2, 17.6)]), "lensmaker_soot", "Head", 16, "vent")); [add(beam("bar", [top + np.array([math.cos(a), math.sin(a), 0]) * .048 + UP * z for z in (.140, .180)], .008, .006, [math.cos(a), math.sin(a), 0], COPPER, "Head", .2)) for a in np.linspace(0, TAU_, 9)[:-1]]
    add(worn(lathe(top, UP, c([(5.0, 17.2), (6.8, 17.0), (7.2, 17.8), (6.2, 19.2), (3.4, 21.0), (1.6, 21.8), (1.3, 23.4), (1.9, 24.0), (1.9, 25.2), (.8, 26.0), (.5, 27.0), (.42, 35.0), (0, 35.6)]), COPPER, "Head", 26, "cowl"), dark=.5))
    v = top + UP * .305; y = np.array([.55, .835, 0]); g = np.linspace(0, math.pi, 15); add(beam("sun", [v + y * .034 * math.cos(x) + UP * .034 * math.sin(x) for x in g], .008, .004, np.cross(y, UP), BRASS, "Head", .2, per=1), beam("sun", [v - y * .062, v + y * .062], .006, .004, np.cross(y, UP), BRASS, "Head", .2))
    for i, x in enumerate(np.linspace(.12, math.pi - .12, 7)):
        if i != 5:  # one ray is lost
            d = y * math.cos(x) + UP * math.sin(x); add(beam("ray", [v + d * .036, v + d * .070], [.008, .001], [.004, .002], np.cross(y, UP), BRASS, "Head", .2))
    rs, rn = scatter(floor, 40, rng, lambda c, n: (n[:, 2] > .5) & (c[:, 0] < .06)); add(crystals(rs, rn, (.0035, .0090), 4, "Head")); rs, rn = scatter(q, 34, rng, lambda c, n: (n[:, 2] > .2) & (noise(c * 100, 9, 3) > .0) & (c[:, 1] > -.05)); add(crystals(rs, rn, (.0030, .0080), 5, "Head")); add(grown_over(finer(q, .010), lambda c, n: (n[:, 2] > .2) & (noise(c * 100, 9, 3) + .7 * noise(c * 100, 2.0, 6) > .22) & (c[:, 1] > -.10), "lensmaker_crust", .0012, "crust", .1))


TAU_ = 2 * math.pi


def belongings(o):
    """Belt, scarf, the bandolier of spare glasses, a case, the plumb line and the lens at his belt, and two tails that swing."""
    H, t = o.H, o.t; add = o.add; W = o.waist; S = H["upperarm01.L"]; tree = o.cloth; mid = lambda z: np.array([0, 0, z]); J = o.F["Pelvis"][0]
    hip = Round(t, [o.belt], [0, 0, 0], UP, np.linspace(W - .10, W + .03, 6), ease=2); g = np.linspace(0, TAU_, 61); z = W - .006; tilt = z + .012 * np.sin(g); p = hip.point(g, tilt, .010); out = (p - mid(z)) * [1, 1, 0]; add(beam("belt", p, .052, .010, out, "blackleather", "Pelvis", .2, per=1)); q = hip.point(np.array(0.0), np.array(z), .017)
    add(beam("buckle", [q + [0, y, k] for y, k in ((-.034, -.026), (.034, -.026), (.034, .026), (-.034, .026), (-.034, -.026))], .009, .008, (1, 0, 0), BRASS, "Pelvis", .3, per=1), beam("buckle", [q + [.004, -.034, 0], q + [.004, .034, 0]], .006, .006, (1, 0, 0), BRASS, "Pelvis", .3))
    n = H["neck01"]; w = scarf(t, "lensmaker_scarf", [np.array([[n[0] + .095 * math.cos(a), .095 * math.sin(a), n[2] - .01 + k] for a in np.linspace(0, TAU_, 40) for k in (-.02, 0, .02)])], 1.3, .92, 4); w.v = w.v + [0, 0, -.022]; w.light = .3; add(w)
    # The bandolier: every lens he ever kept back, one of them cracked.
    line = front(tree, [[0, .125, S[2] - .015], [0, .085, S[2] - .075], [0, .03, S[2] - .16], [0, -.03, S[2] - .245], [0, -.085, S[2] - .320], [0, -.115, W + .02]]); line = np.vstack([[S[0] - .06, .118, S[2] + .035], line]); add(lay("bandolier", line, tree, .060, "blackleather", "Chest", .006, .005, away=mid(W + .2))); backline = [[-.05, .118, S[2] + .035], [-.13, .08, S[2] - .08], [-.13, 0, S[2] - .20], [-.12, -.08, W + .07], [-.06, -.13, W + .02], [.04, -.12, W + .015]]; add(lay("bandolier", backline, tree, .060, "blackleather", "Chest", .006, .005, away=mid(W + .2)))
    dl = smooth_line(line, 12); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(dl, axis=0), axis=1))]
    for at, r, m in ((.075, .030, "lensmaker_glass"), (.150, .037, "lensmaker_amber"), (.238, .043, "lensmaker_glass"), (.326, .036, "lensmaker_smoke"), (.400, .031, "lensmaker_sea"), (.462, .025, "lensmaker_glass")):
        q = np.array([np.interp(at, s, dl[:, i]) for i in range(3)]); h = tree.find_nearest(Vector(q)); x = np.array(h[1]); x = x if x @ (np.array(h[0]) - mid(q[2])) > 0 else -x; x = norm(x + [.35, 0, .10]); at_ = np.array(h[0]) + x * .019; add(lens(at_, x, r, m, "Chest")); d = norm(np.cross(x, UP)); u = np.cross(d, x)
        for k in (1, -1):  # claws that hold the ring on the strap
            e = norm(u * k + d * .35 * k); add(beam("claw", [at_ + e * r * 1.32 - x * .012, at_ + e * r * 1.20 + x * .005, at_ + e * r * .98 + x * .0055], .010, .004, x, BRASS, "Chest", .2, per=2))
        if r == .043:
            on = lambda a, b: at_ + (d * a + u * b) * r * .97 + x * r * (.262 - .20 * (a * a + b * b))
            for g in (((-.94, .26), (-.62, .12), (-.40, .21), (-.12, .03), (.16, -.11), (.30, -.31), (.60, -.54), (.68, -.70)), ((-.40, .21), (-.28, .50), (-.36, .84)), ((.16, -.11), (.47, .02), (.66, -.02), (.95, .13)), ((-.12, .03), (-.18, -.30), (-.05, -.62), (-.16, -.92))):
                add(rod("crack", [on(*k) for k in g], np.linspace(.0011, .0006, len(g)), 4, "lensmaker_soot", "Chest"))
    # Leather case for the longest lens, slung at the back of the belt, and a folded cloth.
    q = hip.point(np.array(math.radians(-118)), np.array(z), .052); y = norm(np.cross(UP, (q - mid(z)) * [1, 1, 0])); add(lathe(q - y * .10 - UP * .055, y, [(0, 0), (.040, 0), (.044, .004), (.044, .032), (.041, .034), (.041, .166), (.044, .168), (.044, .196), (.040, .20), (0, .20)], "lensmaker_glove", "HipR", 18, "case"))
    for k in (-.055, .055):
        x = norm((q - mid(z)) * [1, 1, 0]); add(beam("strap", [q + y * k + UP * .020 - x * .04, q + y * k - UP * .004 + x * .012, q + y * k - UP * .055 + x * .050, q + y * k - UP * .104 + x * .010], .018, .004, x, "blackleather", "HipR", .2)); add(lathe(q + y * k - UP * .055 + x * .050, x, [(.009, -.002), (.009, .003), (0, .004)], BRASS, "HipR", 8))
    # Plumb line. Spare lens on a cord.
    b, a, e = o.hang("Pelvis", (HANG_X, -15, 4), 26, .7, (1, 0, 0), 10); add(rod("eye", [a + [-.03, 0, .004], a + [0, 0, .006]], .005, 6, BRASS, "Pelvis"), rod("cord", [a, a * [1, 1, 0] + e * [0, 0, 1] + [0, 0, .085]], .0026, 5, "lensmaker_salt", b)); add(lathe(e, UP, [(0, 0), (.004, .010), (.017, .046), (.019, .058), (.017, .066), (.008, .071), (.0065, .078), (.009, .083), (.009, .089), (0, .092)], BRASS, b, 16, "plumb")); add(lathe(a - [0, 0, .062], UP, [(.007, 0), (.013, .004), (.008, .008), (.008, .022), (.013, .026), (.007, .030)], "lensmaker_driftwood", b, 10, "reel"))
    b, a, e = o.hang("Pelvis", (HANG_X, 17, 4), 20, 1, (1, 0, 0), 10); add(rod("eye", [a + [-.03, 0, .004], a + [0, 0, .006]], .005, 6, BRASS, "Pelvis")); c = e + [0, 0, .050]; add(lens(c, [1, -.25, 0], .044, "lensmaker_amber", b)); add(rod("loop", [c + UP * .050 + [0, .010, 0], c + UP * .066, c + UP * .050 - [0, .010, 0]], .0035, 5, BRASS, b), rod("cord", [a, c + UP * .064], .0040, 6, "blackleather", b))
    # The tails: cut from the coat, lined in rust red, white with salt at the ends.
    for s in (-1, 1):
        L = 56; b, a, e = o.hang("Pelvis", (-14, 8 * s, 2), L, 3.5, (-1, 0, 0), 11); nu, nv = 25, 40; u, v = np.meshgrid(np.linspace(-1, 1, nu), np.linspace(-.02, 1, nv)); wide = 9.0 + 4.0 * np.clip(v, 0, 1); y = -s * 7.6 + u * wide * (1 if s < 0 else -1); r = np.hypot(14.0 + 5.0 * v, 0); fold = np.clip(v * 1.6, 0, 1) * (1.0 * np.sin(u * 7.5 + s + v * 1.4) + .5 * np.sin(u * 13 - s * 2 + v * 2.6)) + .5 * np.sin(v * 9 + u * 3) * v; x = -r + .034 * y ** 2 * (1 - .35 * v) - fold; low = L * (1.0 + .05 * np.sin(u * 3 + s)); zz = -v * low; G = np.stack([x, y, zz], -1) * .01 + [J[0], 0, a[2]]
        pt = Patch(lambda uu, vv, G=G: grid_at(G, uu, vv), [0.0, 0, W - .3], nu, nv); q = pt.shell("tail", COAT, .0045, b, .85, 30); along_chain(q, [a + [0, 0, .0], e], [b], .10, "Pelvis"); inner = np.arange(len(q.v)) >= nu * nv; rip(q, .30, e[2] - .02, e[2] + .10, 9 + s); shade(q, lambda v_: np.where(inner[:len(v_)], .7, 1.0) * (.62 + .38 * smooth(v_[:, 2], e[2], e[2] + .3)))
        add(q); c = finer(q, .0085); c.keep = .45; add(grown_over(c, lambda c, n: (n[:, 0] < -.1) & (c[:, 2] < e[2] + .04 + .10 * noise(c * 100, 7, 3) + .10 * noise(c * 100, 1.6, 4)), "lensmaker_crust", .0012, "crust", .2)); r_, n_ = scatter(q, 60, np.random.default_rng(14 + s), lambda c, n: (n[:, 0] < -.1) & (c[:, 2] < e[2] + .12)); k = crystals(r_, n_, (.0022, .0066), 14 + s, b); along_chain(k, [a, e], [b], .10, "Pelvis"); add(k)


HANG_X = 18


def grid_at(G, u, v):
    """Reads a grid of points between its lines."""
    nv, nu = G.shape[:2]; x, y = u * (nu - 1), v * (nv - 1); j, i = np.minimum(x.astype(int), nu - 2), np.minimum(y.astype(int), nv - 2); a, b = (x - j)[:, None], (y - i)[:, None]; return (G[i, j] * (1 - a) + G[i, j + 1] * a) * (1 - b) + (G[i + 1, j] * (1 - a) + G[i + 1, j + 1] * a) * b


def tripod(o):
    """His tripod, worn upside down: three driftwood legs behind the lamp like rays, with shards of mirror strung between them."""
    H, t = o.H, o.t; add = o.add; W = o.waist; S = H["upperarm01.L"]; tree = o.cloth; lean = norm(np.array([-.235, 0, 1.0])); P0 = np.array([-.205, 0, W + .10]); y = np.array([0, 1.0, 0]); back = np.cross(lean, y); back = back if back[0] < 0 else -back; tips, legs = [], []
    add(worn(lathe(P0 - lean * .055, lean, [(0, 0), (.075, 0), (.086, .006), (.086, .018), (.070, .024), (.052, .030), (.052, .052), (.062, .058), (.062, .072), (.030, .078), (0, .078)], BRASS, "Chest", 30, "plate"), dark=.5)); add(lathe(P0 - lean * .055, -lean, [(.030, -.004), (.030, .014), (.018, .018), (.018, .034), (.028, .038), (.028, .050), (0, .052)], BRASS, "Chest", 14, "screw", ridge=.05, ridges=9))
    for k, (deg, L, tw) in enumerate(((31, 1.10, 5), (-1, 1.24, -4), (-33, 1.05, -7))):
        d = norm(lean * math.cos(math.radians(deg)) + y * math.sin(math.radians(deg))); side = norm(np.cross(back, d)); a = P0 + d * .035; b = P0 + d * L; tips.append(b); legs.append((a, d, L)); f = "Chest"
        for s in (1, -1):  # two rails, then one foot sliding between them
            g = np.linspace(0, 1, 6); r = np.random.default_rng(20 + k * 2 + s); v = np.array([a + d * (L * .60 * x) + side * s * (.030 - .012 * x) + back * r.normal(0, .0015) + side * r.normal(0, .0012) for x in g]); q = beam("rail", v, .021, .019, back, WOOD, f, .25, 1.0, 3, .0009, 30 + k * 2 + s); worn(q, dark=.5); q.grain = 5; add(q)
        v = [a + d * L * .34, a + d * L * .62, a + d * L * .92]; q = beam("foot", v, [.024] * 4 + [.021] * 4 + [.017], [.018] * 4 + [.016] * 5, back, WOOD, f, .25, 1.0, 4, .0010, 50 + k); worn(q, dark=.5); add(q); add(lathe(a + d * L * .90, d, [(.0, -.002), (.0165, 0), (.0170, .024), (.0140, .034), (.0120, .060), (.0050, .110), (0, .125)], BRASS, f, 12, "shoe"))
        for x, w in ((.05, .086), (.36, .076), (.595, .066)):
            c = a + d * L * x; add(beam("clamp", [c - side * w * .5, c + side * w * .5], .026, .032, back, BRASS, f, .25)); add(studs([c + side * w * .38 * e + back * .0165 for e in (1, -1)], [back] * 2, .0050, IRON, f))
        c = a + d * L * .595 + back * .016; add(lathe(c, back, [(.008, -.004), (.008, .012), (.012, .013), (.012, .019), (0, .021)], BRASS, f, 9)); add(beam("wing", [c + back * .018 - d * .020, c + back * .014, c + back * .018 + d * .020], .010, .004, side, BRASS, f, .3))
    # The straps that hold it, and cord round the legs.
    for s in (1, -1):
        g = [[-.13, s * .075, W + .12], [-.12, s * .085, S[2] - .06], [S[0] - .05, s * .095, S[2] + .04], [.09, s * .095, S[2] - .02], [.13, s * .105, S[2] - .12], [.12, s * .125, W + .16], [.04, s * .140, W + .09], [-.06, s * .130, W + .085], [-.125, s * .06, W + .10]]; add(lay("harness", g, tree, .034, "lensmaker_glove", "Chest", .005, .0035, away=np.array([0, 0, W + .2]))); h = tree.ray_cast(Vector((1, s * .100, S[2] - .075)), Vector((-1, 0, 0)))[0]; add(beam("buckle", [np.array(h) + [.013, a, c] for a, c in ((-.022, -.015), (.022, -.015), (.022, .015), (-.022, .015), (-.022, -.015))], .006, .005, (1, 0, 0), BRASS, "Chest", .2, per=1))
    add(beam("pad", [P0 + [.030, 0, -.10], P0 + [.045, 0, .06], P0 + [.030, 0, .24]], [.22] * 4 + [.25] * 4 + [.20], .040, (1, 0, 0), "lensmaker_glove", "Chest", .35)); add(rod("lashing", [P0 + d_ * .20 + back * .025 for d_ in (legs[0][1], legs[1][1], legs[2][1])], .006, 6, "ropestraw" if "ropestraw" in FABRIC else "straw", "Chest"))
    rng = np.random.default_rng(12)
    for (a, d, L), (b, e, M) in zip(legs, legs[1:]):  # shards of the great mirror on two cords
        for x, sag, n in ((.93, .10, 5), (.60, .07, 3)):
            p, q = a + d * L * x, b + e * M * x; g = np.linspace(0, 1, 13); line = p + (q - p) * g[:, None] - UP * (sag * 4 * g * (1 - g))[:, None] + back * .004; add(rod("cord", line, .0022, 4, "lensmaker_salt", "Chest"))
            for i in range(n):
                u = (i + 1) / (n + 1); c = np.array([np.interp(u, g, line[:, j]) for j in range(3)]); r = rng.uniform(.018, .036); x_ = norm(back + rng.normal(0, .35, 3)); z_ = norm(-UP - x_ * (-UP @ x_)); y_ = np.cross(z_, x_); k = rng.integers(4, 7); w = np.sort(rng.uniform(0, TAU_, k) * .25 + np.linspace(0, TAU_, k + 1)[:-1] * .75 + .2); ring = np.stack([np.cos(w) * r * rng.uniform(.7, 1.5), np.sin(w) * r * .62], 1); m = c + z_ * (r * 1.0 + .022); front_ = m + ring[:, :1] * z_ + ring[:, 1:] * y_; v = np.vstack([front_ + x_ * .0022, front_ - x_ * .0022]); f = [list(range(k)), list(range(2 * k - 1, k - 1, -1))] + [[(j + 1) % k, j, j + k, (j + 1) % k + k] for j in range(k)]; o.add(outside(Piece("shard", v, f, "lensmaker_mirror", "Chest"))); top = front_[np.argmax(front_[:, 2])]; add(rod("thread", [c, top], .0014, 4, "lensmaker_salt", "Chest"))
