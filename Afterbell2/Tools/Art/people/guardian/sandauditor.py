"""The Sand Auditor: a thin column of cream cloth with an abacus lying on his head like the board of an emperor's crown. Ruled paper hangs where a face
should be, covered with tallies of what is gone. Only his gloves are clean: large and white, because he speaks with his hands."""
import math
import numpy as np
import person
from cast import FABRIC
from clay import *
from colossus import *
from fittings import Round, dome, lay, skull, surface, tear as rip
from guardian.copperherdsman import bar, crust

LOOK, SHARES = "SandAuditor", (.95, .235, .080)
FABRIC.update({
    "sandauditor_robe": ("Cloth", (.50, .44, .335), 1.05, 0, 1), "sandauditor_mantle": ("Cloth", (.335, .275, .185), 1.05, 0, 1), "sandauditor_glove": ("Cloth", (.86, .85, .80), .85, 0, 0), "sandauditor_paper": ("Paper", (.70, .60, .42), 1.0, 0, .5), "sandauditor_veil": ("Paper", (.80, .72, .56), 1.0, 0, .5), "sandauditor_ink": ("Plain", (.018, .017, .020), .9, 0, .5),
    "sandauditor_red": ("Plain", (.36, .030, .018), .9, 0, .5), "sandauditor_black": ("Cloth", (.020, .020, .024), .95, 0, 1), "sandauditor_frame": ("Timber", (1.10, .72, .50), .60, 0, 1), "sandauditor_bead": ("Plain", (.62, .54, .40), .42, 0, 1), "sandauditor_darkbead": ("Plain", (.085, .030, .020), .35, 0, 1), "sandauditor_sand": ("Sand", (1.15, 1.0, .78), 1.0, 0, 0), "sandauditor_salt": ("Plain", (.62, .61, .57), .55, 0, 0),
    "sandauditor_feather": ("Hair", (.44, .40, .33), .9, 0, 1), "sandauditor_dip": ("Hair", (.050, .046, .046), .7, 0, 1), "sandauditor_indigo": ("Cloth", (.045, .065, .120), 1, 0, 1), "sandauditor_lacquer": ("Plain", (.030, .022, .022), .38, 0, 1), "sandauditor_ochre": ("Cloth", (.40, .20, .055), 1, 0, 1), "sandauditor_rust": ("Cloth", (.26, .055, .032), 1, 0, 1),
})
ROBE, MANTLE, INK, RED_, PAPER = "sandauditor_robe", "sandauditor_mantle", "sandauditor_ink", "sandauditor_red", "sandauditor_paper"


def make(_):
    o = Colossus(1.83, .7, 1.0, 20, (29, 27, 18), gender=1, age=.7, muscle=.30, weight=.15, height=.6, ideal=.4)
    robe(o); gloves(o); head(o); quills(o); ledger(o); return o.done()


def column(o, p):
    """Weights of the robe: the trunk carries it, below the hips it goes with the legs, its hem lies on the feet, and no arm ever pulls at it."""
    F = o.F; top, knee, ankle = F["Pelvis"][0][2] + .06, F["ShinL"][0][2], F["FootL"][0][2]; z, y = p.v[:, 2], p.v[:, 1]; w = np.zeros((len(z), len(person.ALL))); up = smooth(z, F["Chest"][0][2] - .06, F["Chest"][0][2] + .11)
    go = smooth(top - z, .02, top - knee) * .97 * (1 - .38 * smooth(p.v[:, 0], .02, .10) * (1 - smooth(np.abs(y), .06, .20)) * smooth(z, .10, .50)); left = np.clip(y / .36 + .5, 0, 1); shin = smooth(knee + .04 - z, 0, .34) * .86; foot = smooth(ankle + .18 - z, 0, ankle + .12) * .7
    w[:, person.B["Chest"]] = up * (1 - go); w[:, person.B["Pelvis"]] = (1 - up) * (1 - go)
    for a, m in (("L", left), ("R", 1 - left)):
        w[:, person.B["Leg" + a]] = go * m * (1 - shin) * (1 - foot); w[:, person.B["Shin" + a]] = go * m * shin * (1 - foot); w[:, person.B["Foot" + a]] = go * m * foot
    p.bones = w; return p


def shouldered(o, p):
    """Weights of the mantle: the breast carries it and the arms lift its corners."""
    w = np.zeros((len(p.v), len(person.ALL))); y = np.abs(p.v[:, 1]); lift = 0
    for a, sg in (("L", 1), ("R", -1)):
        A, E = o.H["upperarm01." + a], o.H["lowerarm01." + a]; on = p.v[:, 1] * sg > 0; along = ((p.v - A) @ (E - A)) / ((E - A) @ (E - A)); arm = on * smooth(along, -.10, .70) * smooth(y, .05, .24) * .90; joint = on * smooth(y, .02, .20) * .80 * (1 - arm); w[:, person.B["Arm" + a]] = arm; w[:, person.B["Shoulder" + a]] = joint; lift = lift + arm + joint
    w[:, person.B["Chest"]] = 1 - lift; p.bones = w; return p


def like(p, q):
    """`p` lies on `q` and moves with it."""
    p.bones = q.bones[cKDTree(q.v).query(p.v)[1]]; return p


def pressed(v, by=.050):
    """Where the ledger hangs it presses the folds flat."""
    x, y, z = v.T; at = (x > 0) & (np.abs(y) < .13); rows = np.round(z / .02); out = v.copy(); mean = {}
    for k in np.unique(rows[at]):
        mean[k] = x[at & (rows == k)].mean()
    flat = np.array([mean.get(k, 0) for k in rows]); k = smooth(x, 0, .06) * (1 - smooth(np.abs(y), .115, .215)) * smooth(1.08 - z, 0, .30); out[:, 0] = x * (1 - .8 * k) + flat * .8 * k - by * k; return out


def robe(o):
    """Cloth in flutes from the breast to the ground, salt and sand in its hem, and a square mantle over the shoulders."""
    H, t = o.H, o.t; rng = np.random.default_rng(3); o.top(ROBE, 1.80, .012, .016, keep=.45); o.hidden.append(o.leg > -5); high, low = 1.262, .035
    c = np.array([o.shirt.v[list(f)].mean(0) for f in o.shirt.f]); k = (c[:, 2] > 1.21) | (np.abs(c[:, 1]) > .19); o.shirt.f = [f for f, x in zip(o.shirt.f, k) if x]; o.shirt.uv = [u for u, x in zip(o.shirt.uv, k) if x] if o.shirt.uv is not None else None
    trunk = t.v[(np.abs(t.v[:, 1]) < .19) & (t.v[:, 2] < 1.40) & (t.v[:, 2] > .4) & (t.v[:, 0] < .17) & (t.v[:, 0] > -.17)]; calves = t.v[(t.v[:, 2] < .62) & (t.v[:, 2] > .16)]; s = t.skirt(ROBE, high, low, 1.62, 0, 21, .085, .02, 30, [trunk, calves], .55, 2.0, 62, 176, name="robe"); s.v[:, 0] -= .040 * smooth(.95 - s.v[:, 2], 0, .60) * smooth(-s.v[:, 0], -.04, .06); s.v[:, 1] *= 1 + .07 * smooth(.95 - s.v[:, 2], 0, .60); s.v = pressed(s.v); s = rip(s, .25, low - .03, low + .10, 7); o.add(column(o, s)); o.robe = s; worn(s, .02, .20, .6); shade(s, lambda v: (.62 + .38 * smooth(v[:, 2], .05, .75)) * (1 - .16 * smooth(noise(v * [100, 100, 22], 9, 5), 0, .6)))
    for size, mat, seed, high_, lift in ((5, "sandauditor_sand", 21, .44, .0032), (2.6, "sandauditor_salt", 25, .16, .0046)):
        o.add(crust(s, lambda c: noise(c * [100, 100, 40], size, seed) + .5 * noise(c * 100, size / 2.4, seed + 1) + .2 * noise(c * 100, .9, seed + 2) + .75 - (1.9 if seed == 21 else 1.7) * smooth(c[:, 2], .03, high_) - (.55 if seed == 25 else 0), mat, lift, "sand", .3))
    m = o.add(shouldered(o, mantle(o))); shade(m, lambda v: .74 + .26 * smooth(v[:, 2], 1.28, 1.50)); o.mantle = m
    hem = m.v.reshape(24, 84, 3)
    for r, mat, th in ((-1, INK, .0036), (-4, INK, .0022), (-5, RED_, .0018)):  # ruled like a page
        line = hem[r]; n = normals(m.v, m.f).reshape(24, 84, 3)[r]; o.add(like(outside(Piece("rule", *t.tube(np.vstack([line + n * .0010, (line + n * .0010)[:1]]), th, 4, cap=False), mat)), m))
    q = crust(m, lambda c: noise(c * 100, 4.5, 31) + .5 * noise(c * 100, 1.7, 32) - .10 - 1.6 * smooth(-c[:, 2], -1.50, -1.40), "sandauditor_sand", .0026, "sand", .3); o.add(like(q, m))
    n = H["neck01"]; g = np.linspace(0, TAU, 41); P = np.array([np.stack([n[0] - .004 + (.074 - .006 * u) * np.cos(g), (.070 - .006 * u) * np.sin(g), np.full(41, n[2] - .010 + .088 * u)], 1) for u in np.linspace(1, 0, 5)]); wall = Patch(lambda u, v: P.reshape(-1, 3), [n[0], 0, n[2] + .03], 41, 5); o.add(wall.shell("collar", "sandauditor_black", .005, "Neck", 1, 5))
    # A cord under the breast, and on it knotted strings: another way of counting, older than ink.
    rd = Round(t, [s.v[s.v[:, 2] > 1.10]], [0, 0, 0], UP, np.linspace(1.14, 1.25, 5), pad=.004, reach=.30, near=.015, ease=2); a = np.linspace(0, TAU, 49)
    for z, r in ((1.232, .0085), (1.215, .0085), (1.198, .0085)):
        o.add(column(o, rod("girdle", rd.point(a, np.full(49, z), .006 + .0015 * np.cos(a * 9)), r, 7, "sandauditor_black", "body", False)))
    tree = Round(t, [s.v], [0, 0, 0], UP, np.linspace(.40, 1.24, 22), pad=.003, reach=.45, near=.03, ease=2)
    for i, a0 in enumerate([.62, .72, .84, .95, 1.08, 1.20, 1.33, -.70, -.80, -.93, -1.04, -1.18, -1.32]):
        L = rng.uniform(.28, .62); u = np.linspace(0, 1, 11); a = a0 + .05 * np.sin(u * 3 + i) * u; z = 1.205 - L * u; p = tree.point(a, z, .008); mat = ("sandauditor_rust", "sandauditor_indigo", "sandauditor_ochre", "ropestraw")[(i * 7) % 4]; o.add(column(o, rod("string", p, .0034, 5, mat, "body")))
        for k in range(int(rng.integers(3, 7))):
            j = .22 + .72 * rng.random(); c = np.array([np.interp(j, u, p[:, x]) for x in range(3)]); o.add(column(o, lathe(c + UP * .009, -UP, [(.0030, 0), (.0072, .004), (.0078, .009), (.0070, .014), (.0030, .018)], mat, "body", 6, "knot")))
    o.boots("sandauditor_black", .55, .003, .0); r = np.random.default_rng(8)
    m_ = 90; a = r.uniform(0, TAU, m_); z = .040 + .16 * r.random(m_) ** 2.8; p = Round(t, [s.v[s.v[:, 2] < .45]], [0, 0, 0], UP, np.linspace(.06, .38, 9), pad=.0, reach=.5, near=.02, ease=2).point(a, z, .002)
    for i in range(m_):  # salt has grown on him like barnacles on a pier
        w = r.uniform(.0035, .0085); x = norm(r.normal(0, 1, 3)); o.add(column(o, bar("salt", [p[i] - x * w * .5, p[i] + x * w * .5], w * r.uniform(.6, 1), w * r.uniform(.3, .8), r.normal(0, 1, 3), "sandauditor_salt", "body", .30)))


def mantle(o, low=.215):
    H, t = o.H, o.t; n = H["neck01"]; rows, cols = 24, 84; heights = np.linspace(-low, .0, 13); rd = Round(t, [o.shirt.v[np.abs(o.shirt.v[:, 1]) < .30]], [n[0] - .012, 0, n[2] - .005], UP, heights, pad=.014, reach=.34, near=.018, ease=2); a = np.linspace(0, TAU, cols, endpoint=False); v = []
    R = np.array([rd.radius(a, np.full(cols, h)) for h in heights[::-1]]); R = np.maximum.accumulate(R, 0); R[0] = np.minimum(R[0], .080); square = (np.abs(np.cos(a)) ** 5 + np.abs(np.sin(a)) ** 5) ** (-1 / 5)
    for u in np.linspace(0, 1, rows):
        k = u * 12; i = min(11, int(k)); r = R[i] * (1 - k + i) + R[i + 1] * (k - i); r = (r + .018 * u) * (1 + (square - 1) * .55 * u); v.append(np.stack([rd.at[0] + r * np.cos(a), r * np.sin(a), np.full(cols, rd.at[2] - low * u)], 1))
    v = np.concatenate(v); f = [[(i + 1) * cols + j, (i + 1) * cols + (j + 1) % cols, i * cols + (j + 1) % cols, i * cols + j] for i in range(rows - 1) for j in range(cols)]; pin = np.repeat(1 - smooth(np.linspace(0, 1, rows), .02, .16), cols); return Piece("mantle", t.drape(v, f, pin, 26, .02, bend=4, extra=[(o.shirt.v, o.shirt.f)]), f, MANTLE, "body", None, .8)


def gloves(o):
    """The only clean things on him, a size too large, with stiff cuffs."""
    H = o.H; o.add(hands(o, "sandauditor_glove", .0072, 1.88, .95))
    for s in "LR":
        A, C = H["lowerarm01." + s], H["wrist." + s]; d = norm(A - C); o.add(lathe(C - d * .006, d, [(.036, -.004), (.0385, .010), (.044, .040), (.055, .085), (.067, .122), (.0695, .124), (.068, .118), (.052, .080), (.041, .040)], "sandauditor_glove", "Fore" + s, 28, "cuff")); x = norm(np.cross(d, UP)); y = np.cross(d, x); g = np.linspace(0, TAU, 29)
        for h, r, mat in ((.106, .0625, INK), (.096, .0592, RED_)):
            o.add(rod("rule", C + d * h + np.outer(np.cos(g) * r, x) + np.outer(np.sin(g) * r, y), .0016, 4, mat, "Fore" + s, False))
        k = [H[f"finger{i}-1.{s}"] for i in (2, 3, 4)]; n = norm(np.cross(H["finger3-1." + s] - C, H["finger5-1." + s] - H["finger2-1." + s])); n = n if (n @ (o.h.tail["finger3-3." + s] - H["finger3-1." + s])) < 0 else -n; tree = cKDTree(o.skin)
        for q in k:  # the three seams on the back of the hand
            u = np.linspace(.12, .72, 6)[:, None]; p = q * (1 - u) + C * u; p = p + n * .024; i = tree.query(p)[1]; p = p + n * (((o.skin[i] - p) @ n)[:, None] + .0088); o.add(rod("seam", p, [.0012, .0021, .0023, .0023, .0021, .0010], 5, INK, "Hand" + s))


def tallies(patch, rows, seed, follow, u0=.14, u1=.86, v0=.10, v1=.92, red=.18, tall=.55):
    """Marks in fives, four strokes and one across. Some rows are crossed out in red."""
    r = np.random.default_rng(seed); out = []; dv = (v1 - v0) / rows; wide = np.linalg.norm(patch.gu, axis=-1).mean(); high = np.linalg.norm(patch.gv, axis=-1).mean(); du = dv * high / wide * .40
    for i in range(rows):
        v = v0 + dv * (i + .5); u = u0 + r.uniform(0, du); end = u1 - r.uniform(0, .30) * (r.random() < .4)
        while u + du * 4.4 < end:
            n = 5 if r.random() < .8 else int(r.integers(1, 5))
            for k in range(min(n, 4)):
                x = u + du * (k + r.normal(0, .10)); h = dv * tall * .5 * r.uniform(.85, 1.1); out.append(patch.ribbon("tally", [x, x + du * r.normal(0, .10), x + du * r.normal(-.06, .1)], [v - h, v, v + h], du * wide * .30, INK, follow, .0010))
            if n == 5:
                out.append(patch.ribbon("tally", [u - du * .5, u + du * 1.6, u + du * 3.6], [v + dv * tall * .28, v, v - dv * tall * .30], du * wide * .30, INK, follow, .0015))
            u += du * 5.6
        if r.random() < red:
            x = np.linspace(u0 - .04, end + .02, 6); out.append(patch.ribbon("struck", x, v + dv * .10 * np.sin(x * 9 + i), .0030, RED_, follow, .0021))
    return [p for p in out if p]


def head(o):
    """No face: black crape, a cap, the abacus on it, bead strings before and behind, and the sheet."""
    H, t = o.H, o.t; add = o.add; B_ = "Head"; o.headskin("sandauditor_black", .005); rd, c, top = skull(t); add(dome("cap", rd, .034, top + .030, "sandauditor_black", .012, 3.0, 9, 40, brim=[(.004, .010)])); a = np.linspace(0, TAU, 45)
    for z, r, mat in ((.036, .0060, "tarnish"), (.066, .0034, "tarnish")):
        add(rod("band", rd.point(a, np.full(45, z), .0165), r, 6, mat, B_, False))
    t0, roll = math.radians(15), math.radians(5); X = np.array([math.cos(t0), 0, -math.sin(t0)]); Z = np.array([math.sin(t0), 0, math.cos(t0)]); Y = np.array([0, 1.0, 0]); Y, Z = Y * math.cos(roll) + Z * math.sin(roll), Z * math.cos(roll) - Y * math.sin(roll); R = np.stack([X, Y, Z]); at = np.array([.040, 0, c[2] + top + .052]); P = lambda x, y, z=0.0: at + np.array([x, y, z]) @ R; o.board = P; hx, hy = .165, .365
    # Frame: four rails with bronze corners, the beam, and thirteen rods.
    for x in (-hx, hx):
        add(worn(bar("frame", [P(x, -hy), P(x, 0), P(x, hy)], .040, .026, Z, "sandauditor_frame", B_, .25, rough=.0008, seed=3), .01, .4, 1))
    for y in (-hy, hy):
        add(worn(bar("frame", [P(-hx - .012, y), P(hx + .012, y)], .026, .042, Z, "sandauditor_frame", B_, .25, rough=.0008, seed=4), .01, .4, 1))
        for x in (-hx, hx):
            add(bar("corner", [P(x - .030, y), P(x + .030, y)], .032, .050, Z, "tarnish", B_, .2)); add(lathe(P(x, y, .022), Z, [(.009, -.002), (.010, .004), (.005, .007), (0, .008)], "bronze", B_, 8, "boss"))
    add(bar("frame", [P(-.055, -hy), P(-.055, 0), P(-.055, hy)], .014, .022, Z, "sandauditor_frame", B_, .25)); add(bar("strut", [P(-.02, 0, -.075), P(-.004, 0, -.010)], .07, .05, X, "tarnish", B_, .3)); rng = np.random.default_rng(5); n = 13; lost = 9
    for i in range(n):
        y = -hy + (i + 1) * 2 * hy / (n + 1); add(rod("wire", [P(-hx, y), P(hx, y)], .0032, 5, "bronze", B_))
        for lo, hi, m in ((-hx + .018, -.064, 2), (-.046, hx - .018, 5)):
            if i == lost:
                m = 0 if m == 2 else 1
            w = .0262; up = int(rng.integers(0, m + 1)); s = [lo + w * (k + .5) for k in range(up)] + [hi - w * (k + .5) for k in range(m - up)]
            for x in s:
                add(bead(P(x, y), X, .0205, .0122, "sandauditor_darkbead" if (i % 4 == 0) else "sandauditor_bead", B_, rng.uniform(.65, 1.0)))
                q = lathe(P(x, y), X, [(.004, -.0122), (.0195, 0), (.004, .0122)], "sandauditor_darkbead" if (i % 4 == 0) else "sandauditor_bead", B_, 5, "far"); q.after = q.paint = 2; add(q)  # from far away the crown must not look empty
    # Sand lies on the rails and in the corners.
    for k in range(9):
        y = rng.uniform(-hy, hy); x = rng.choice([-hx, hx]); L = rng.uniform(.02, .06); q = Piece("sand", *t.ball([0, 0, 0], (1, 1, 1), 10, 6), "sandauditor_sand", B_); q.v = P(x, y, .010) + (q.v * [.018, L, .010]) @ R; add(outside(q))
    # Strings of beads along the front and the back edge.
    for x, m, L0 in ((hx + .012, 11, .13), (-hx - .012, 11, .19)):
        for i in range(m):
            y = -hy + (i + .5) * 2 * hy / m; p = P(x, y, -.012); mid = abs(y) < .13 and x > 0; L = (.060 if mid else L0) * rng.uniform(.85, 1.12); add(rod("thread", [p, p - UP * L], .0012, 4, INK, B_)); k = int(L / .021)
            for j in range(k):
                add(bead(p - UP * (.012 + .021 * j), UP, .0080, .0062, "sandauditor_darkbead" if j % 3 == 2 else "sandauditor_bead", B_, rng.uniform(.7, 1), 7))
            add(lathe(p - UP * (L - .004), -UP, [(.002, 0), (.006, .006), (.0065, .016), (0, .024)], "tarnish", B_, 7, "drop"))
    # The tassels at the ends: heavier beads on a cord, and silk.
    for s in (-1, 1):
        f, hook, end = o.hang("Head", (12, 38 * s, 20), 25, 1.5); side = P(.10, s * hy, -.018); add(rod("cord", [side, .5 * (side + hook) + [0, s * .008, .004], hook], .0040, 6, "sandauditor_rust", B_)); add(rod("cord", [hook + [0, 0, .004], hook - [0, 0, .13]], .0026, 5, "sandauditor_rust", f))
        for j, (r, h) in enumerate(((.013, .010), (.017, .013), (.021, .016), (.017, .013))):
            add(bead(hook - UP * (.022 + .029 * j), UP, r, h, ("sandauditor_bead", "sandauditor_darkbead", "bronze", "sandauditor_darkbead")[j], f, .9, 12))
        k = hook - UP * .134; g = np.linspace(0, TAU, 25)[:-1]; add(lathe(k + UP * .006, -UP, [(.004, 0), (.013, .006), (.014, .018), (.010, .024)], "sandauditor_rust", f, 12, "tassel")); p = k - UP * .014 + np.stack([np.cos(g) * .009, np.sin(g) * .009, 0 * g], 1); q = pelt("tassel", "sandauditor_rust", p, np.stack([np.cos(g), np.sin(g), 0 * g], 1), [0, 0, -1], (.085, .105), .0075, .003, 3, f, .10, 1.3, 5, .05); add(q)
    # The sheet over his face. It hangs from the front rail by itself, so that it lifts when he runs.
    f, hook, end = o.hang("Head", (17.5, 0, 17), 35, 3, (1, 0, 0)); w = lambda u, v: np.stack([hook[0] - .020 * (2 * u - 1) ** 2 + .010 * np.sin(v * 5.5) * v + .030 * np.clip((v - .86) / .14, 0, 1) ** 2, (u - .5) * (.205 + .018 * v) + .004 * np.sin(v * 7), hook[2] - .345 * v + .012 * np.clip((v - .90) / .10, 0, 1) ** 2], 1); sheet = Patch(w, [hook[0] - .4, 0, hook[2] - .17], 16, 30); q = sheet.shell("veil", "sandauditor_veil", .0014, f, 1, 40); shade(q, lambda v: .72 + .28 * smooth(v[:, 2], end[2] + .02, end[2] + .22)); add(q); add(tallies(sheet, 11, 4, f, .10, .92, .19, .90, .16)); add(bar("slat", [hook + [-.018, -.112, .004], hook + [.002, 0, .006], hook + [-.018, .112, .004]], .012, .016, X, "sandauditor_frame", f, .3)); add(seal(sheet, (.5, .085), .030, f))
    for s in (-1, 1):
        add(rod("cord", [P(hx, s * .085, -.012), hook + [-.012, s * .085, .008]], .0024, 5, "sandauditor_rust", B_))


def bead(at, axis, r, h, mat, follow, tone=1.0, sides=9):
    """One bead: two cones with a soft edge."""
    q = lathe(at, axis, [(r * .30, -h), (r * .80, -h * .45), (r, 0), (r * .80, h * .45), (r * .30, h)], mat, follow, sides, "bead"); q.tone = np.full(len(q.v), float(tone)); q.light = .25; return q


def seal(patch, at, size, follow):
    """His stamp: a red square with an empty field in it."""
    x, y, F = [], [], []; c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; pts = c + [(a * .72, b * .72) for a, b in c]; x, y = np.array(pts).T * size * .5; F = [[i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i] for i in range(4)]; bars = [(-.42, .10, .84, .14), (-.42, -.38, .84, .14), (-.10, -.38, .16, .80)]
    for a, b, w, h in bars:
        k = len(x); x = np.r_[x, np.array([a, a + w, a + w, a]) * size * .5]; y = np.r_[y, np.array([b, b, b + h, b + h]) * size * .5]; F.append([k, k + 1, k + 2, k + 3])
    return patch.flat("seal", x, y, F, at, RED_, follow, .0022, None, 1.0, 4)


def feather(root, way, face, L, wide, seed, follow="Chest", bend=.10):
    """A quill: shaft, two vanes of separate barbs, ink where it was dipped, and a bronze nib."""
    r = np.random.default_rng(seed); way = norm(np.asarray(way, float)); face = norm(np.asarray(face, float) - way * (way @ np.asarray(face, float))); side = np.cross(face, way); u = np.linspace(0, 1, 13); line = lambda k: np.asarray(root) + way * (L * k)[:, None] + side * (bend * L * k ** 2 * np.sign(way[1] or 1))[:, None] - face * (.10 * L * k ** 2)[:, None]; out = [rod("shaft", line(u * 1.12 - .12), np.interp(u, [0, .2, 1], [.0052, .0050, .0010]), 6, "deadbone", follow)]
    n = 34; V, F, T, dip = [], [], [], []
    for s in (1, -1):
        k0 = np.linspace(.16, .985, n); w = wide * np.interp(k0, [.16, .28, .55, .85, 1], [.25, .80, 1.0, .72, .20]) * (1.0 if s > 0 else .72); gap = r.random(n) < .10; e = np.linspace(0, 1, 4)
        for i in range(n):
            d = .0085 + L * (.985 - .16) / n * (.86 if not gap[i] else .45); p = line(np.array([k0[i]]))[0]; g = norm(way * .92 + side * s * .75); a = p + np.outer(e * w[i] * 1.35, g) + np.outer(-(e ** 2) * w[i] * .20, way) + np.outer(-.22 * e ** 2 * w[i] + .0012 * (i % 2), face); b = a + way * d * np.interp(e, [0, .7, 1], [1, 1.0, .55])[:, None]; m = len(V) * 8; V.append(np.concatenate([a, b])); T.append(np.full(8, r.uniform(.78, 1.0)) * np.r_[.72, .9, 1, 1, .72, .9, 1, 1]); q = [[m + j, m + j + 1, m + j + 5, m + j + 4] for j in range(3)]; F += [(k0[i], x) for x in q] + [(k0[i], x[::-1]) for x in q]
    v, tone = np.concatenate(V), np.concatenate(T)
    for mat, pick in (("sandauditor_feather", lambda k: k < .70), ("sandauditor_dip", lambda k: k >= .70)):
        f = [x for k, x in F if pick(k)]; q = Piece("vane", v, f, mat, follow); q.tone = tone.copy(); q.light = .5; q = pinned(q, np.stack([(v - root) @ way, (v - root) @ side], 1)[:, ::-1]); out.append(tidy_uv(q))
    tip = line(np.array([-.12, -.20])); out.append(lathe(tip[0], tip[1] - tip[0], [(.0060, -.010), (.0066, .004), (.0052, .020), (.0012, .052), (0, .054)], "bronze", follow, 7, "nib")); return out


def tidy_uv(p):
    uv = p.uv; q = tidy(p); q.uv = uv; return q


def quills(o):
    """The pens he shoots with, in a case of black lacquer on his back."""
    x0 = float(o.mantle.v[(np.abs(o.mantle.v[:, 1]) < .08) & (o.mantle.v[:, 2] > 1.38) & (o.mantle.v[:, 2] < 1.48), 0].min()) - .034; z0 = 1.375; k = 0; rough = np.random.default_rng(6)
    for s in (1, -1):
        for a, L in ((5, .56), (14, .61), (23, .60), (33, .55), (44, .47)):
            r = math.radians(a + 3 * s + rough.normal(0, 2.0)); d = np.array([-.20, s * math.sin(r), math.cos(r)]); o.add(feather(np.array([x0 - .008 - .006 * (k % 2), s * (.008 + .034 * math.sin(r)), z0 + .02]) + d * .06, d, [1.0, 0, .1], L * rough.uniform(.86, 1.06), .042, 20 + k, bend=.07)); k += 1
    at = np.array([x0, 0, z0]); up = norm(np.array([-.10, 0, 1.0])); flat = lambda q: (setattr(q, "v", at + (q.v - at) * [.72, 1.18, 1]), q)[1]; body = [(0, -.262), (.026, -.260), (.040, -.250), (.047, -.232), (.050, -.200), (.054, -.080), (.060, .020), (.068, .078), (.072, .090), (.067, .094), (.061, .084), (.052, .030), (0, .020)]
    o.add(worn(flat(lathe(at, up, body, "sandauditor_lacquer", "Chest", 32, "case")), .012, .5, 1.2)); g = np.linspace(0, TAU, 37)
    for h, rr, w, mat in ((.090, .0710, .0052, "tarnish"), (.040, .0630, .0022, "sandauditor_red"), (.030, .0618, .0022, "sandauditor_red"), (-.200, .0515, .0040, "tarnish"), (-.242, .0445, .0046, "tarnish")):
        x = norm(np.cross([0, 1.0, 0], up)); q = rod("hoop", at + up * h + np.outer(np.cos(g) * rr, x) + np.outer(np.sin(g) * rr, [0, 1.0, 0]), w, 6, mat, "Chest", False); o.add(flat(q))
    for h in (-.010, -.150):  # held by two bands of hide
        x = norm(np.cross([0, 1.0, 0], up)); rr = float(np.interp(h, [-.20, -.08, .02], [.050, .054, .060])) + .0035; p = at + up * h + np.outer(np.cos(g) * rr, x) + np.outer(np.sin(g) * rr, [0, 1.0, 0]); o.add(flat(bar("strap", p, .024, .005, p - at - up * h, "leather", "Chest", .3, per=1))); o.add(studs((at + up * h + [-.0485 if h > -.1 else -.0445, 0, 0])[None], np.array([[-1.0, 0, 0]]), .0085, "bronze", "Chest", .7, 9))
    tree = surface([o.mantle])  # two straps go over his shoulders and end in rings on the edge of the mantle
    for s in (1, -1):
        line = [[x0 + .020, s * .070, z0 + .075], [x0 + .040, s * .095, z0 + .130], [-.050, s * .110, 1.545], [.010, s * .118, 1.560], [.070, s * .112, 1.500], [.120, s * .104, 1.400], [.135, s * .100, 1.335]]; o.add(lay("strap", line, tree, .034, "leather", "body", .0045, .0040, away=[0, 0, 1.40]))


def ledger(o):
    """The book of losses, unfolded down his front: three boards of paper on rings, one under the other. The last one has not been filled yet."""
    a = o.hang("Pelvis", (21, 0, 10), 28, 4, (1, 0, 0), 22); b = o.below(a[0], 27, 4, 25); c = o.below(b[0], 24, 4.5, 25); front = o.robe.v; W = .125
    x = float(front[(np.abs(front[:, 1]) < .06) & (front[:, 2] > 1.17) & (front[:, 2] < 1.22), 0].max()); up = np.array([x + .012, 0, 1.215]); hook = a[1]
    for s in (-1, 1):
        o.add(column(o, rod("cord", [up + [0, s * .03, 0], .5 * (up + hook) + [.006, s * .06, .004], hook + [0, s * .085, .004]], .0042, 6, "sandauditor_rust", "body")))
    for i, (f, top, end) in enumerate((a, b, c)):
        L = (top - end)[2]; sh = lambda u, v, i=i, top=top, L=L: np.stack([top[0] - .014 * (2 * u - 1) ** 2 + .012 * np.sin(v * math.pi) * (1 if i % 2 else .6) + (.05 * np.clip((v - .75) / .25, 0, 1) ** 2 if i == 2 else 0), (u - .5) * 2 * W * (1 - .04 * v * (i == 2)) + .003 * np.sin(v * 9 + i), top[2] - .012 - (L - .024) * v], 1); page = Patch(sh, [top[0] - .5, 0, top[2] - L / 2], 14, 18); q = page.shell("page", PAPER, .0022, f, 1, 30)
        if i == 2:
            q = rip(q, .7, end[2] - .02, end[2] + .09, 3)
        shade(q, lambda v, i=i: (1.0, .90, .80)[i] * (1 - .22 * smooth(noise(v * 100, 7, 40 + i), .05, .5))); o.add(q); o.add(tallies(page, (9, 9, 5)[i], 10 + i, f, .10, .92, .08, (.93, .93, .55)[i], (.35, .5, .2)[i])); o.add(page.line("margin", RED_, .012, .0022, f, "lr", .0016))
        for z, k in ((-.006, 1.06), (-L + .010, 1.03)):
            if i == 2 and k < 1.05:
                continue
            o.add(bar("slat", [top + [-.016, -W * k, z], top + [.002, 0, z], top + [-.016, W * k, z]], .016, .012, (1, 0, 0), "sandauditor_frame", f, .3))
        for s in (-1, 1):
            g = np.linspace(0, TAU, 15); o.add(rod("ring", top + [0, s * .085, .002] + np.stack([np.cos(g) * .012, 0 * g, np.sin(g) * .014], 1), .0026, 5, "bronze", f, False))
        if i < 2:
            o.add(seal(page, (.80, .86), .040, f))
