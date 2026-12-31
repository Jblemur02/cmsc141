"""Tools for the great guardians: curved plates with rolled rims, painting on them, sculpted bodies grown from the human one, and more bones than a person has.

Pieces are in metres like everywhere else, X forward, Y to the left, Z up. Clay is in centimetres."""
import math
import bpy
import numpy as np
from scipy.spatial import cKDTree
import dress, person, sculpt
from cast import Outfit
from dress import Piece, join, norm, normals, outward, smooth
from fittings import TAU, Round

UP = np.array([0, 0, 1.0])


def turn(axis, degrees):
    """A rotation as a matrix that works on rows: p @ turn(...)."""
    a = norm(np.asarray(axis, float)); t = math.radians(degrees); K = np.array([[0, -a[2], a[1]], [a[2], 0, -a[0]], [-a[1], a[0], 0]]); return (np.eye(3) + math.sin(t) * K + (1 - math.cos(t)) * K @ K).T


def moved(p, R, at, to, follow=None):
    """A copy of a piece turned about `at` and carried to `to`."""
    q = Piece(p.name, (p.v - at) @ R + to, [list(f) for f in p.f], p.mat, follow or p.follow, p.uv, p.keep); q.__dict__.update({k: x for k, x in p.__dict__.items() if k not in q.__dict__}); return q


SIDES = str.maketrans("LR", "RL")
GIANT, RICH = (1.0, .25, .085), (.93, .215, .075)  # shares of the triangles near, further off and far away
BACK = (-26, 0, 46)  # kBackAt in Figure.h: where the joint Back sits on the chest


def num(x):
    """A number the way C++ writes it."""
    s = "%.2f" % x; s = s.rstrip("0"); return s + ("0f" if s.endswith(".") else "f")


def cpp(v):
    return "{%s}" % ", ".join(num(x) for x in v)


def other(name):
    """The bone on the other side."""
    for a, b in (("L", "R"), ("R", "L")):
        for tail in ("", "2", "3"):
            if name.endswith(a + tail) and name[:-len(a + tail)] in ("Arm", "Fore", "Hand", "Leg", "Shin", "Foot", "Shoulder", "Elbow", "Wrist", "Hip", "Knee", "Ankle", "Lid"):
                return name[:-len(a + tail)] + b + tail
    return name


def mirror(pieces):
    """The same parts on the other side of the body."""
    out = []
    for p in pieces:
        q = Piece(p.name, p.v * [1, -1, 1], [f[::-1] for f in p.f], p.mat, other(p.follow), [u[::-1] for u in p.uv] if p.uv is not None else None, p.keep); q.__dict__.update({k: x for k, x in p.__dict__.items() if k not in q.__dict__})
        if hasattr(p, "bones"):
            q.bones = p.bones[:, [person.B[other(n)] for n in person.ALL[:p.bones.shape[1]]]]
        out.append(q)
    return out


class Colossus(Outfit):
    """An outfit for a body with more bones than a person: further arms, a jaw, two lids, a tail, and up to eight things that swing."""

    def __init__(self, size, left=1.0, right=1.0, arms=16, limbs=None, **kw):
        super().__init__(size, left, right, arms, limbs, **kw); self.F = f = self.h.frames(); self.t.more = m = {}; self.notes, self.ends = [], []
        # Bones a body does not use rest where they do no harm.
        for n in person.MORE:
            m[n] = f["Head"] if n == "Jaw" else f["Chest"] if n.startswith("Lid") else f["Pelvis"] if n.startswith("Tail") else f[n[:-1]]

    # Hinges and hooks. The rules measure in centimetres from a joint, X forward, Y to the RIGHT, Z up. These take the rules' numbers and
    # give back points of the sculpture. `rules` prints what Guardians/NAME.inc must say, and test_bodies checks that it does.

    def joint(self, name):
        """Where a joint is and its axes as rows. Back and Tail are places on the chest and the pelvis."""
        p, r = self.F[{"Back": "Chest", "Tail": "Pelvis"}.get(name, name)]; return (p + np.array(BACK) * [.01, -.01, .01] @ r if name == "Back" else p), r

    def place(self, name, at):
        """The rules' point `at` on a joint, as a point of the sculpture in metres."""
        p, r = self.joint(name); return p + (np.asarray(at, float) * [.01, -.01, .01]) @ r

    def local(self, name, point):
        """The other way round: a point of the sculpture as the rules want it."""
        p, r = self.joint(name); return np.round((np.asarray(point, float) - p) @ r.T * [100, -100, 100], 2).tolist()

    def jaw(self, at):
        """Hinge of the lower jaw on the head. Pieces that follow "Jaw" open with it. Returns the hinge."""
        p = self.place("Head", at); self.t.more["Jaw"] = (p, self.F["Head"][1]); self.notes.append("d.jaw = %s;" % cpp(at)); return p

    def lids(self, at, left="Chest", right=None, axis=(0, 0, 1), turn=118, rattle=0, shut=0):
        """Two things that open: doors, ears, shutters, fingers. `at` is the hinge of the RIGHT one on its joint, the left one is its mirror image. Pieces
        follow "LidL" and "LidR". `axis` and the angles are only for the rules: `turn` from the way it is modelled to open, `shut` to closed. Returns the hinges, left and right."""
        right = right or left; m = self.t.more; l = np.array(at, float) * [1, -1, 1]; m["LidL"] = (self.place(left, l), self.joint(left)[1]); m["LidR"] = (self.place(right, at), self.joint(right)[1])
        self.notes.append("d.lidOn[0] = Joint::%s; d.lidOn[1] = Joint::%s; d.lid = %s; d.lidAxis = %s; d.lidTurn = %s; d.lidShut = %s; d.lidRattle = %s;" % (left, right, cpp(at), cpp(axis), num(turn), num(shut), num(rattle))); return m["LidL"][0], m["LidR"][0]

    def hang(self, on, at, length, air=1, out=(0, 0, 0), clear=0):
        """Something that swings from a hook at `at` on the joint `on` and is `length` centimetres long. Returns its bone, Hang1 to Hang8, the hook and the
        end, which hangs straight under it. Model it hanging down, and let the piece follow that bone."""
        top = self.place(on, at); return self._hook("Hang(d, Joint::%s, %s, %s, %s, %s, %s);" % (on, cpp(at), num(length), num(air), cpp(out), num(clear)), top, self.joint(on)[1], length)

    def below(self, above, length, air=1, clear=0):
        """The next link under `above`, which is a bone given by hang or below: the lower half of a long cloth, or of a chain."""
        i = person.HANG.index(above); return self._hook("Below(d, %d, %s, %s, %s);" % (i, num(length), num(air), num(clear)), self.ends[i], self.t.more[above][1], length)

    def _hook(self, note, top, axes, length):
        if len(self.ends) == len(person.HANG):
            raise ValueError("no more than eight things can swing")
        name = person.HANG[len(self.ends)]; self.t.more[name] = (top, aim((0, 0, -1), axes[0])); self.ends.append(top - [0, 0, length * .01]); self.notes.append(note); return name, top, self.ends[-1]

    def fingers(self, piece, side, soft=1):
        """Weights for a hand whose four fingers are a lid: they follow it from the knuckles on, the palm and the thumb follow the hand. Model the hand half open: these fingers do not bend."""
        h = self.h; own = [b for i in range(2, 6) for b in h.children(f"finger{i}-1.{side}")]; names, w = h.matrix({"on": own, "off": [b for b in h.rig if b not in own]}); near = cKDTree(h.v).query(piece.v)[1]; k = w[near, names.index("on")] / np.maximum(w[near].sum(1), 1e-9)
        k = dress.iron(np.stack([k, 1 - k], 1), piece.f, np.ones(len(k)), soft)[:, 0] if soft else k; piece.bones = np.zeros((len(k), len(person.ALL))); piece.bones[:, person.B["Lid" + side]] = k; piece.bones[:, person.B["Hand" + side]] = 1 - k; return piece

    def only(self, piece, *parts):
        """Weights taken from these parts of the body alone: torso, armL, foreL, handL, legL, shinL, footL and the same with R. Without it a belly, a
        wide coat or a load on the back hangs from the arm that happens to be beside it, and flies up like a wing when the arm is raised."""
        t = self.t; ids = t.ids[np.isin(t.part, parts)]; W = person.body_weights(t, self.F)[ids]; d, i = cKDTree(t.h.v[ids]).query(piece.v, k=10); k = 1 / (d + .004) ** 2; w = np.einsum("ij,ijk->ik", k / k.sum(1, keepdims=True), W[i])
        w = np.pad(w, ((0, 0), (0, len(person.ALL) - w.shape[1]))); piece.bones = dress.iron(w, piece.f, np.ones(len(w)), 24); return piece

    def done(self):
        """What a look returns, after telling what the rules have to say about it."""
        self.rules(); return self.t, merge(self.out), None, None

    def rules(self):
        print("Guardians/NAME.inc, inside Shape:", *self.notes, sep="\n\t\t", flush=True)

    def limb(self, a, b, heights, clouds=None, fwd=(1, 0, 0), pad=0.0, reach=.14, near=.02, ease=3):
        """The outside of a limb between two joints, for plates."""
        p, q = self.H[a], self.H[b]; return Round(self.t, clouds or [self.skin], p, q - p, np.asarray(heights) * np.linalg.norm(q - p), fwd, pad, reach, near, ease)

    def trunk_(self, low, high, clouds=None, pad=0.0, ease=4, n=16, reach=None):
        c = clouds or [self.skin[np.isin(self.part_of(self.skin), ["torso", "legL", "legR"])]]; return Round(self.t, c, [0, 0, 0], UP, np.linspace(low, high, n), pad=pad, ease=ease, reach=reach)

    def part_of(self, v):
        return self.t.part[cKDTree(self.t.v).query(v)[1]]


def pinned(p, uv, scale=5.0):
    """Texture coordinates by point instead of by face, so that no point is needed twice. `uv` in metres."""
    q = np.asarray(uv, float) * scale; p.uv = [q[list(f)] for f in p.f]; return p


def rod(name, line, radius, sides, mat, follow, cap=True, keep=1.0, ridge=0.0):
    """A tube with coordinates that run along it and there and back round it, without a seam."""
    line = np.asarray(line, float); v, f = dress.Tailor.tube(None, line, radius, sides, ridge=ridge, cap=cap); n = len(line); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; r = float(np.mean(radius)); j = np.arange(sides); w = np.abs((j / sides * 2 + 1) % 2 - 1) * math.pi * r
    uv = np.stack([np.repeat(s, sides), np.tile(w, n)], 1); uv = np.vstack([uv, [[s[-1], 0], [0, 0]]]) if cap else uv; return outside(pinned(Piece(name, v, f, mat, follow, None, keep), uv))


class Patch:
    """A curved plate: a function from the unit square to points. u runs across, v runs down. `inside` tells in from out."""

    def __init__(self, at, inside, nu=30, nv=22, soft=0):
        u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(0, 1, nv)); g = np.asarray(at(u.ravel(), v.ravel()), float).reshape(nv, nu, 3)
        for _ in range(soft):
            g[1:-1, 1:-1] = .5 * g[1:-1, 1:-1] + .125 * (g[:-2, 1:-1] + g[2:, 1:-1] + g[1:-1, :-2] + g[1:-1, 2:])
        self.g, self.nu, self.nv = g, nu, nv; self.gu, self.gv = np.gradient(g, axis=1) * (nu - 1), np.gradient(g, axis=0) * (nv - 1); n = norm(np.cross(self.gu, self.gv)); o = np.asarray(inside, float); d = g - (o if o.ndim == 1 else o)
        self.side = 1 if (n * d).sum() > 0 else -1; self.n = n * self.side

    def _at(self, A, u, v):
        x, y = np.clip(np.asarray(u, float), 0, 1) * (self.nu - 1), np.clip(np.asarray(v, float), 0, 1) * (self.nv - 1); j, i = np.minimum(np.floor(x).astype(int), self.nu - 2), np.minimum(np.floor(y).astype(int), self.nv - 2); a, b = (x - j)[..., None], (y - i)[..., None]
        return (A[i, j] * (1 - a) + A[i, j + 1] * a) * (1 - b) + (A[i + 1, j] * (1 - a) + A[i + 1, j + 1] * a) * b

    def on(self, u, v, lift=0.0):
        n = norm(self._at(self.n, u, v)); return self._at(self.g, u, v) + n * lift

    def shell(self, name, mat, thick=.006, follow="body", keep=1.0, back=4):
        """The plate itself. Its back is only made near the edge, `back` faces deep, where it can be seen."""
        a, b = self.nv, self.nu; g, n = self.g, self.n; k = np.arange(a * b).reshape(a, b); q = np.stack([k[:-1, :-1], k[:-1, 1:], k[1:, 1:], k[1:, :-1]], -1); i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij"); e = np.minimum(np.minimum(i, a - 2 - i), np.minimum(j, b - 2 - j)) < back
        front = q.reshape(-1, 4); back = q[e].reshape(-1, 4) + a * b; front, back = (front, back[:, ::-1]) if self.side > 0 else (front[:, ::-1], back)
        loop = np.r_[k[0, :], k[1:, -1], k[-1, -2::-1], k[-2:0, 0]]; w = np.stack([loop, np.roll(loop, -1), np.roll(loop, -1) + a * b, loop + a * b], 1); w = w[:, ::-1] if self.side > 0 else w
        p = Piece(name, np.concatenate([g.reshape(-1, 3), (g - n * thick).reshape(-1, 3)]), np.concatenate([front, back, w]).tolist(), mat, follow, None, keep); L = np.stack(np.meshgrid(np.linspace(0, np.linalg.norm(self.gu, axis=-1).mean(), b), np.linspace(0, np.linalg.norm(self.gv, axis=-1).mean(), a)), -1).reshape(-1, 2); return tidy(pinned(p, np.tile(L, (2, 1)) + [0, .13]))

    def loop(self, inset=0.0, lift=0.0, edges="tblr", n=None):
        """Points along the border, or `inset` metres in from it. `edges` picks top, bottom, left and right."""
        su, sv = np.linalg.norm(self.gu, axis=-1).mean(), np.linalg.norm(self.gv, axis=-1).mean(); a, b = min(.45, inset / su), min(.45, inset / sv); count = lambda L: n or int(np.clip(L / .027, 4, 22)); r, q = np.linspace(0, 1, count(su)), np.linspace(0, 1, count(sv)); X, Y = a + (1 - 2 * a) * r, b + (1 - 2 * b) * q
        side = dict(t=(X, 0 * r + b), r=(0 * q + 1 - a, Y), b=(X[::-1], 0 * r + 1 - b), l=(0 * q + a, Y[::-1])); return [side[k] for k in ("rbl" if edges == "blr" else "trbl") if k in edges]

    def rim(self, name, mat, r=.006, follow="body", edges="tblr", sides=4, inset=0.0, lift=0.0, keep=1.0):
        """A rolled edge."""
        out = []; s = self.loop(inset, edges=edges); closed = len(s) == 4; uv = [np.concatenate([x[k][:-1] if closed else x[k] for x in s]) for k in (0, 1)] if closed or edges in ("tr", "blr", "rb", "trb") else None
        for u, v in ([uv] if uv is not None else s):
            p = self.on(u, v, lift); out.append(rod(name, np.vstack([p, p[:1]]) if closed else p, r, sides, mat, follow, not closed, keep))
        return out

    def ribbon(self, name, u, v, wide, mat, follow="body", lift=.0012, tone=None, taper=True, keep=1.0):
        """A painted or inlaid line through (u, v)."""
        u, v = np.asarray(u, float), np.asarray(v, float); p, n = self.on(u, v, lift), norm(self._at(self.n, u, v)); d = norm(np.gradient(p, axis=0)); x = norm(np.cross(n, d)); L = len(p); w = np.broadcast_to(wide, L) * (np.sin(np.linspace(.10, .97, L) * math.pi) ** .6 if taper else 1.0)
        V = np.concatenate([p + x * w[:, None] * .5, p + n * lift * .4, p - x * w[:, None] * .5]); f = [[i, i + L, i + L + 1, i + 1] for i in range(L - 1)] + [[i + L, i + 2 * L, i + 2 * L + 1, i + L + 1] for i in range(L - 1)]; o = Piece(name, V, f, mat, follow, None, keep); k = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; pinned(o, np.stack([np.tile(k, 3), np.repeat([0, .5, 1], L) * np.mean(w)], 1)); m = normals(o.v, o.f)
        if (m[L:2 * L] * n).sum() < 0:
            o.f = [q[::-1] for q in o.f]; o.uv = [q[::-1] for q in o.uv]
        if tone is not None:
            o.tone = np.tile(np.broadcast_to(tone, L), 3)
        return o

    def line(self, name, mat, inset, wide, follow="body", edges="tblr", lift=.0012, tone=None):
        return [self.ribbon(name, u, v, wide, mat, follow, lift, tone, False) for u, v in self.loop(inset, edges=edges)]

    def flat(self, name, x, y, faces, at, mat, follow="body", lift=.0012, tone=None, size=1.0, spin=0.0, margin=.02):
        """Lays a drawing onto the plate. x runs to the right and y up as seen from outside, in metres from the point `at`."""
        c, s = math.cos(math.radians(spin)), math.sin(math.radians(spin)); x, y = (x * c - y * s) * size, (x * s + y * c) * size; u0, v0 = at; gu, gv, n = (self._at(A, np.array(u0), np.array(v0)) for A in (self.gu, self.gv, self.n)); n = norm(n)
        up = -gv if abs(norm(gv)[2]) > .3 else UP; up = norm(up - n * (up @ n)); right = np.cross(up, n); J = np.stack([gu, gv], 1); K = np.linalg.pinv(J); d = np.outer(x, right) + np.outer(y, up); uv = d @ K.T; u, v = u0 + uv[:, 0], v0 + uv[:, 1]; ok = (u > margin) & (u < 1 - margin) & (v > margin) & (v < 1 - margin); F = [f for f in faces if all(ok[i] for i in f)]
        if not F:
            return None
        o = pinned(Piece(name, self.on(u, v, lift), F, mat, follow), np.stack([x, y], 1)); m = normals(o.v, o.f); w = norm(self._at(self.n, u, v))
        if (m * w).sum() < 0:
            o.f = [q[::-1] for q in o.f]; o.uv = [q[::-1] for q in o.uv]
        if tone is not None:
            o.tone = np.asarray(tone, float)
        return o


def tidy(p):
    """Forgets points no face uses."""
    used = np.unique([i for q in p.f for i in q]); back = np.zeros(len(p.v), int); back[used] = np.arange(len(used)); p.f = [[int(back[i]) for i in q] for q in p.f]; p.v = p.v[used]
    if hasattr(p, "tone"):
        p.tone = p.tone[used]
    return p


def outside(p):
    """Turns a tube so that its faces look out, by the sign of its volume."""
    vol = 0.0; v = p.v - p.v.mean(0)  # measured from its own middle, because many tubes are open at an end
    for q in p.f:
        for k in range(1, len(q) - 1):
            vol += np.dot(v[q[0]], np.cross(v[q[k]], v[q[k + 1]]))
    if vol < 0:
        p.f = [q[::-1] for q in p.f]
        if p.uv is not None:
            p.uv = [q[::-1] for q in p.uv]
    return p


# ---- painting ----

def petal(r0, r1, wide, angle, notch=.12, n=5, blunt=.75, fold=True):
    """One brush stroke of a flower: points, faces, and how dark each point is."""
    s = np.linspace(0, 1, n); w = wide * (np.interp(s, [0, .2, .45, .72, .9, 1], [.22, .48, .84, 1, .80, .34]) if blunt < .9 else np.sin(np.pi * (.06 + .88 * s) ** blunt) ** .75); x, y, t = [], [], []
    for k in ((-1, 0, 1) if fold else (-1, 1)):
        r = r0 + (r1 - r0) * s * (1 - notch * (1 - abs(k)) ** 2 * s ** 6); x.append(k * w); y.append(r); t.append((.30 + .70 * s ** 1.1) * (1 - .32 * (k == 0) * (1 - s)))
    x, y, t = map(np.concatenate, (x, y, t)); a = math.radians(angle); f = [[k * n + i, k * n + i + 1, (k + 1) * n + i + 1, (k + 1) * n + i] for k in range(2 if fold else 1) for i in range(n - 1)]; return x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), f, t


def gather(parts):
    X, Y, F, T, b = [], [], [], [], 0
    for x, y, f, t in parts:
        X.append(x); Y.append(y); T.append(t); F += [[i + b for i in q] for q in f]; b += len(x)
    return np.concatenate(X), np.concatenate(Y), F, np.concatenate(T)


def bloom(petals=8, seed=0, layers=2):
    """A painted peony about one unit wide on each side, with leaves around it."""
    r = np.random.default_rng(seed); parts = []; n = 5 if petals > 7 else 4 if layers > 1 else 3
    for a in np.linspace(0, 360, 6 if layers > 1 else 4, endpoint=False) + r.uniform(0, 60):  # leaves behind
        if r.random() < .75:
            x, y, f, t = petal(.62, 1.0 + r.uniform(0, .22), .11, a + r.uniform(-14, 14), 0, 4 if layers > 1 else 3, 1.0, False); parts.append((x, y, f, t * .62))
    for l in range(layers):
        k = petals - 2 * l; R = .74 - .30 * l
        for i in range(k):
            x, y, f, t = petal(.10 - .04 * l, R * r.uniform(.93, 1.06), R * 2.05 / k * 1.22, 360 * (i + .5 * l) / k + r.uniform(-4, 4), .14, n, .62, petals > 7 and l == 0); parts.append((x, y, f, t * (1.0 - .16 * l)))
    a = np.linspace(0, TAU, 7)[:-1]; parts.append((np.r_[0, np.cos(a) * .11], np.r_[0, np.sin(a) * .11], [[0, i + 1, (i + 1) % 6 + 1] for i in range(6)], np.full(7, .30))); return gather(parts)


def scroll(turns=1.25, hand=1, n=10, wide=.085):
    """A curling tendril as a drawing."""
    a = np.linspace(0, turns * TAU, n); r = .16 + .84 * (1 - np.linspace(0, 1, n)) ** 1.1; p = np.stack([np.cos(a) * r * hand - hand, np.sin(a) * r], 1); d = norm(np.gradient(p, axis=0)); x = np.stack([-d[:, 1], d[:, 0]], 1); w = (wide * np.sin(np.linspace(.12, .98, n) * math.pi) ** .5 + .008)[:, None]
    q = np.concatenate([p + x * w, p - x * w]); return q[:, 0], q[:, 1], [[i, i + 1, i + n + 1, i + n] for i in range(n - 1)], np.tile(np.linspace(.55, .95, n), 2)


def painted(patch, spots, follow, mat="blueglaze", seed=0, lift=.0012):
    """Flowers with tendrils. `spots`: (u, v, radius in metres). Small ones are simpler, and from afar all of them are."""
    out = []
    for k, (u, v, r) in enumerate(spots):
        size = 2 if r > .040 else 1 if r > .025 else 0; spin = 40 * k + 23 * seed; x, y, f, t = bloom((5, 6, 8)[size], seed * 17 + k, (1, 2, 2)[size]); out.append(patch.flat("bloom", x, y, f, (u, v), mat, follow, lift, t, r, spin))
        q = patch.flat("farbloom", *spray(5 + size), (u, v), mat, follow, lift, None, r, spin)
        if q:
            q.after = 1; q.paint = 2 if size == 2 else 1; out.append(q)
        for h, sp in ((1, 20), (-1, -25), (1, 200), (-1, 165))[(k % 2 if size == 1 else 0)::(2 if size == 1 else 1)] if size else ():
            x, y, f, t = scroll(1.2, h); c, s = math.cos(math.radians(sp)), math.sin(math.radians(sp)); q = (x * .36 + h * .30) * 1.0, y * .36 + 1.28; X, Y = q[0] * c - q[1] * s, q[0] * s + q[1] * c; out.append(patch.flat("tendril", X, Y, f, (u, v), mat, follow, lift, t, r))
    return [p for p in out if p]


def spray(n):
    """The same flower from afar: a star with rounded tips."""
    a = np.linspace(0, TAU, 2 * n + 1)[:-1]; r = np.where(np.arange(2 * n) % 2, .34, .80); return np.r_[0, np.cos(a) * r], np.r_[0, np.sin(a) * r], [[0, i + 1, (i + 1) % (2 * n) + 1] for i in range(2 * n)]


def crack(patch, start, end, wide, follow, seed=0, mat="crackglow", forks=3, jag=.05, lift=.0010, steps=13):
    """A glowing break that wanders over a plate and forks."""
    r = np.random.default_rng(seed); s = np.linspace(0, 1, steps); a, b = np.asarray(start, float), np.asarray(end, float); p = a + (b - a) * s[:, None]; n = norm(np.array([-(b - a)[1], (b - a)[0]])); p += n * (r.normal(0, jag, steps) * np.sin(np.pi * s) ** .3)[:, None]; ok = lambda q: q[(q > .012).all(1) & (q < .988).all(1)]
    out = []; q = ok(p); out += [patch.ribbon("crack", q[:, 0], q[:, 1], wide * (1 - .55 * np.linspace(0, 1, len(q))) * r.uniform(.8, 1.25, len(q)), mat, follow, lift)] if len(q) > 2 else []
    for k in range(forks):
        i = int(r.integers(2, steps - 3)); d = norm((b - a) + n * np.linalg.norm(b - a) * r.choice([-1, 1]) * r.uniform(.6, 1.3)) * np.linalg.norm(b - a) * r.uniform(.16, .40); m = 7; w = np.linspace(0, 1, m); f = ok(p[i] + d * w[:, None] + n * (r.normal(0, jag * .7, m) * np.sin(np.pi * w))[:, None])
        if len(f) > 2:
            out.append(patch.ribbon("crack", f[:, 0], f[:, 1], wide * .6 * (1 - .7 * np.linspace(0, 1, len(f))), mat, follow, lift))
    return out


# ---- clay grown from a body ----

class Flesh:
    """The skin of a body as a distance field in centimetres, a little rounded."""

    def __init__(self, v, f, near=6):
        v = np.asarray(v) * 100; self.k = near; q = [np.asarray(x) for x in f]; c = np.array([v[x].mean(0) for x in q]); n = normals(v, f); fn = norm(np.array([n[x].sum(0) for x in q])); self.p, self.n = np.concatenate([v[np.unique(np.concatenate(q))], c]), np.concatenate([n[np.unique(np.concatenate(q))], fn]); self.tree = cKDTree(self.p)

    def __call__(self, p):
        d, i = self.tree.query(p, k=self.k, workers=-1); s = ((p[:, None] - self.p[i]) * self.n[i]).sum(2); w = 1 / (d + .15) ** 3; w /= w.sum(1, keepdims=True); m = (s * w).sum(1); far = d[:, 0]; return np.where(far < 2.5, m, np.where(m > 0, 1, -1) * np.maximum(np.abs(m), far * .92))


class Block:
    """A box of space that shapes are added to and cut from. Everything in centimetres."""

    def __init__(self, lo, hi, step):
        self.step = step; self.ax = [np.arange(a, b + step, step) for a, b in zip(lo, hi)]; self.d = np.full([len(a) for a in self.ax], 60.0, np.float32)

    def box(self, lo, hi):
        return tuple(slice(max(0, np.searchsorted(a, l) - 1), min(len(a), np.searchsorted(a, h) + 1)) for a, l, h in zip(self.ax, lo, hi))

    def at(self, b=None):
        b = b or (slice(None),) * 3; g = np.meshgrid(*[a[i] for a, i in zip(self.ax, b)], indexing="ij"); return np.stack([x.ravel() for x in g], 1), g[0].shape

    def body(self, flesh, grow=0.0, band=8.0, k=0.0):
        """Fills in a body. Only the neighbourhood of its skin is worked out closely."""
        n = 4; c = tuple(slice(None, None, n) for _ in range(3)); g = np.meshgrid(*[a[i] for a, i in zip(self.ax, c)], indexing="ij"); p = np.stack([x.ravel() for x in g], 1); d = flesh(p).reshape(g[0].shape)
        from scipy.ndimage import map_coordinates
        q = np.meshgrid(*[np.arange(len(a)) / n for a in self.ax], indexing="ij"); full = map_coordinates(d, [np.minimum(x, m - 1) for x, m in zip(q, d.shape)], order=1, mode="nearest").astype(np.float32); near = np.abs(full) < band; ix = np.argwhere(near)
        if len(ix):
            full[near] = flesh(np.stack([self.ax[i][ix[:, i]] for i in range(3)], 1))
        self.d = np.minimum(self.d, full - grow) if k <= 0 else sculpt.smin(self.d, full - grow, k); return self

    def add(self, s, k=3.0):
        b = self.box(s.lo, s.hi); p, n = self.at(b)
        if min(n) > 0:
            self.d[b] = sculpt.smin(self.d[b], s(p).reshape(n), max(k, 1e-3))
        return self

    def cut(self, s, k=1.5):
        b = self.box(s.lo, s.hi); p, n = self.at(b)
        if min(n) > 0:
            self.d[b] = sculpt.smax(self.d[b], -s(p).reshape(n), max(k, 1e-3))
        return self

    def soften(self, cm):
        from scipy.ndimage import gaussian_filter
        self.d = gaussian_filter(np.clip(self.d, -20, 20), cm / self.step, mode="nearest"); return self

    def ripple(self, fn, band=3.0):
        """Moves the surface out by fn(points)."""
        m = np.abs(self.d) < band; ix = np.argwhere(m); p = np.stack([self.ax[i][ix[:, i]] for i in range(3)], 1); self.d[m] -= fn(p).astype(np.float32); return self

    def facet(self, size, seed=0, where=None, jitter=.3, band=3.5):
        """Hewn flats: the shape is only known at scattered points and runs straight between them, so its skin becomes planes that meet in edges."""
        from scipy.interpolate import LinearNDInterpolator
        from scipy.ndimage import map_coordinates
        r = np.random.default_rng(seed); lo = np.array([a[0] for a in self.ax]); hi = np.array([a[-1] for a in self.ax]); g = np.stack(np.meshgrid(*[np.arange(a, b + size, size) for a, b in zip(lo, hi)], indexing="ij"), -1).reshape(-1, 3); g = np.clip(g + r.uniform(-.42, .42, g.shape) * size, lo, hi); d = map_coordinates(self.d, ((g - lo) / self.step).T, order=1, mode="nearest"); k = np.abs(d) < size * 3.2; g, d = g[k], d[k] + r.normal(0, jitter, k.sum())
        m = np.abs(self.d) < band; ix = np.argwhere(m); p = np.stack([self.ax[i][ix[:, i]] for i in range(3)], 1); w = where(p) if where else np.ones(len(p)); on = w > .01; z = self.d[m].copy(); q = LinearNDInterpolator(g, d)(p[on]); q = np.where(np.isnan(q), z[on], q); z[on] = z[on] * (1 - w[on]) + q * w[on]; self.d[m] = z.astype(np.float32); return self

    def piece(self, name, mat, tris, follow="body", even=2):
        v, f = sculpt.nets(self.d, np.array([a[0] for a in self.ax]), self.step); v = sculpt.relax(v, f, even) if even else v; return thin(name, v / 100, f, tris, mat, follow)


def thin(name, v, f, tris, mat, follow="body"):
    """Fewer triangles, quickly, for meshes that come as arrays."""
    f = np.asarray(f); me = bpy.data.meshes.new("d"); n, k = f.shape; me.vertices.add(len(v)); me.vertices.foreach_set("co", np.asarray(v, np.float32).ravel()); me.loops.add(n * k); me.loops.foreach_set("vertex_index", f.ravel().astype(np.int32)); me.polygons.add(n); me.polygons.foreach_set("loop_start", np.arange(0, n * k, k, dtype=np.int32)); me.update(calc_edges=True)
    o = bpy.data.objects.new("d", me); bpy.context.scene.collection.objects.link(o); now = n * (k - 2)
    if tris < now:
        m = o.modifiers.new("d", "DECIMATE"); m.ratio = tris / now
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); V = np.zeros(len(e.vertices) * 3, np.float32); e.vertices.foreach_get("co", V); T = np.zeros(len(e.loop_triangles) * 3, np.int32); e.loop_triangles.foreach_get("vertices", T); bpy.data.objects.remove(o); return Piece(name, V.reshape(-1, 3), T.reshape(-1, 3), mat, follow)


def noise(p, size, seed=0):
    """Smooth random bumps from -1 to 1, about `size` apart."""
    r = np.random.default_rng(seed); g = r.uniform(-1, 1, (32, 32, 32)); q = p / size + r.uniform(0, 32, 3); i = np.floor(q).astype(int); t = q - i; t = t * t * (3 - 2 * t); out = np.zeros(len(p))
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                w = (t[:, 0] if a else 1 - t[:, 0]) * (t[:, 1] if b else 1 - t[:, 1]) * (t[:, 2] if c else 1 - t[:, 2]); out += w * g[(i[:, 0] + a) % 32, (i[:, 1] + b) % 32, (i[:, 2] + c) % 32]
    return out


def cells(p, size, seed=0, far=2):
    """Distance to the nearest and the second nearest of scattered points, in units of `size`."""
    r = np.random.default_rng(seed); lo, hi = p.min(0) - size * 2, p.max(0) + size * 2; n = np.ceil((hi - lo) / size).astype(int); g = np.stack(np.meshgrid(*[np.arange(k) for k in n], indexing="ij"), -1).reshape(-1, 3); c = lo + (g + r.uniform(.08, .92, g.shape)) * size; d, i = cKDTree(c).query(p, k=far, workers=-1); return d / size, i


class Bar:
    """A box with rounded edges. `axes` are its own X, Y and Z as rows."""

    def __init__(self, at, half, axes=None, round_=.6):
        self.c, self.h, self.R, self.r = np.asarray(at, float), np.asarray(half, float), np.eye(3) if axes is None else np.asarray(axes, float), round_; m = np.linalg.norm(self.h) + 7; self.lo, self.hi = self.c - m, self.c + m

    def __call__(self, p):
        q = np.abs((p - self.c) @ self.R.T) - self.h + self.r; return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(1), 0) - self.r


class Ring:
    """A torus."""

    def __init__(self, at, axis, big, small):
        self.c, self.a, self.R, self.r = np.asarray(at, float), norm(np.asarray(axis, float)), big, small; m = big + small + 6; self.lo, self.hi = self.c - m, self.c + m

    def __call__(self, p):
        q = p - self.c; h = q @ self.a; r = np.linalg.norm(q - np.outer(h, self.a), axis=1); return np.hypot(r - self.R, h) - self.r


def chain(line, link=.040, thick=.0075, mat="iron", follow="body", name="chain", start=0.0):
    """Real links along a curve, every other one turned."""
    line = np.asarray(line, float); d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))]; step = link * 1.34; n = max(1, int((d[-1] - start) / step)); out = []; ref = np.array([.31, .52, .80]); last = None
    a = np.linspace(0, TAU, 17)[:-1]; shape = np.stack([np.cos(a) * link * .62 + np.sign(np.cos(a)) * link * .36, np.sin(a) * link * .52], 1)
    for k in range(n):
        s = start + (k + .5) * step; p = np.array([np.interp(s, d, line[:, i]) for i in range(3)]); q = np.array([np.interp(min(d[-1], s + link * .5), d, line[:, i]) for i in range(3)]) - np.array([np.interp(max(0, s - link * .5), d, line[:, i]) for i in range(3)]); x = norm(q); side = ref if last is None else last; y = norm(side - x * (side @ x)); last = y; z = np.cross(x, y); y_, z_ = (y, z) if k % 2 else (z, y)
        out.append(dress.Tailor.tube(None, np.vstack([p + x * c + y_ * e for c, e in np.vstack([shape, shape[:1]])]), thick, 6, cap=False))
    return join(name, out, mat, follow)


def horn(line, radius, mat, follow="Head", sides=10, ridges=0.0, rings=0, name="horn"):
    """A tapering horn or tine. `ridges` gives it lengthwise grooves, `rings` growth rings."""
    line = smooth_line(line, 6); n = len(line); s = np.linspace(0, 1, n); r = np.interp(s, np.linspace(0, 1, len(radius)), radius); r = r * (1 + (.06 * np.sin(s * rings * TAU) if rings else 0)); return rod(name, line, r, sides, mat, follow, ridge=ridges)


def smooth_line(p, per=6):
    from scipy.interpolate import CubicSpline, PchipInterpolator
    p = np.asarray(p, float); s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; return (CubicSpline if len(p) > 2 else PchipInterpolator)(s, p)(np.linspace(0, s[-1], (len(p) - 1) * per + 1))


def lathe(at, axis, profile, mat, follow, sides=24, name="lathe", fwd=(1, .01, .02), ridge=0.0, ridges=8):
    """A turned shape: (radius, height) pairs round an axis."""
    z = norm(np.asarray(axis, float)); x = norm(np.asarray(fwd, float) - z * (np.asarray(fwd, float) @ z)); y = np.cross(z, x); a = np.linspace(0, TAU, sides, endpoint=False); w = 1 + ridge * np.cos(a * ridges); v = np.concatenate([np.asarray(at) + (x[None] * np.cos(a)[:, None] + y[None] * np.sin(a)[:, None]) * (r * w)[:, None] + z * h for r, h in profile]); n = len(profile); f = [[i * sides + j, i * sides + (j + 1) % sides, (i + 1) * sides + (j + 1) % sides, (i + 1) * sides + j] for i in range(n - 1) for j in range(sides)]; P = np.asarray(profile, float); h = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]; g = np.abs((np.arange(sides) / sides * 2 + 1) % 2 - 1) * math.pi * P[:, 0].max(); return outside(pinned(Piece(name, v, f, mat, follow), np.stack([np.tile(g, n), np.repeat(h, sides)], 1)))


def plate(rd, a0, a1, top, low, lift, nu=30, nv=22, soft=0):
    """A plate that stands off a Round between two angles in degrees. `top` and `low` are heights and may bend along x = -1..1, `lift` may take (angle, v)."""
    f = lambda k, x: k(x) if callable(k) else np.full_like(x, float(k))
    def at(u, v):
        x, a = 2 * u - 1, a0 + (a1 - a0) * u; h = f(top, x) * (1 - v) + f(low, x) * v; return rd.point(np.radians(a), h, lift(a, v) if callable(lift) else lift)
    mid = .5 * (float(np.mean(f(top, np.zeros(1)))) + float(np.mean(f(low, np.zeros(1))))); return Patch(at, rd.at + rd.z * mid, nu, nv, soft)


def bell(at, out, up, profile, a0, a1, squash=1.0, nu=40, nv=22, wave=None, inside=None):
    """A flared shell round an axis: `profile` runs from the crown to the edge as (radius, height). Angle 0 looks along `out`."""
    from scipy.interpolate import PchipInterpolator
    at, z = np.asarray(at, float), norm(np.asarray(up, float)); x = norm(np.asarray(out, float) - z * (np.asarray(out, float) @ z)); y = np.cross(z, x); P = np.asarray(profile, float); s = np.linspace(0, 1, len(P)); R, Hh = PchipInterpolator(s, P[:, 0]), PchipInterpolator(s, P[:, 1])
    def f(u, v):
        a = np.radians(a0 + (a1 - a0) * u); r, h = R(v), Hh(v)
        if wave is not None:
            r, h = wave(a, v, r, h)
        return at + (r * np.cos(a))[:, None] * x + (r * np.sin(a) * squash)[:, None] * y + h[:, None] * z
    return Patch(f, at + z * (P[:, 1].min() - .02) if inside is None else inside, nu, nv)


def aim(down, fwd=(1.0, 0, 0)):
    """The axes of a limb that points along `down`, as rows."""
    z = -norm(np.asarray(down, float)); y = norm(np.cross(z, np.asarray(fwd, float))); return np.stack([np.cross(y, z), y, z])


def rehang(pieces, old, new, names):
    """Copies of rigid parts on other bones. `old` and `new`: bone name -> (position, axes as rows), `names`: bone name -> new bone name."""
    out = []
    for p in pieces:
        n = names[p.follow]; (a, A), (b, C) = old[p.follow], new[n]; out.append(moved(p, A.T @ C, a, b, n))
    return out


def paint(pieces, far=1):
    """Marks pieces as painted on: never thinned, and left out beyond the `far`-th distance. Tendrils are too fine for any but the nearest."""
    for p in pieces:
        p.paint = .5 if p.name in ("tendril", "bloom") else p.paint if p.name == "farbloom" else far
    return pieces


def merge(pieces):
    """One piece per material, bone and kind, which makes the file and the work after it smaller."""
    groups = {}
    for p in pieces:
        groups.setdefault((p.mat, p.follow, getattr(p, "paint", 0), hasattr(p, "tone"), hasattr(p, "bones"), p.uv is not None, round(p.keep, 3), getattr(p, "grain", 0), getattr(p, "after", 0), getattr(p, "light", 0), p.follow in person.B or hasattr(p, "bones")), []).append(p)
    out = []
    for key, g in groups.items():
        if len(g) == 1 or not key[-1]:
            out += g; continue
        q = join(g[0].name, [(p.v, p.f) for p in g], g[0].mat, g[0].follow, g[0].keep)
        if key[5]:
            q.uv = [u for p in g for u in p.uv]
        for k in ("tone", "bones"):
            if hasattr(g[0], k):
                setattr(q, k, np.concatenate([getattr(p, k) for p in g]))
        for k in ("paint", "grain", "after", "light"):
            if hasattr(g[0], k):
                setattr(q, k, getattr(g[0], k))
        out.append(q)
    return out


def cut_under(piece, a, b, lo, hi, reach=.14):
    """Removes the faces of `piece` that a plate round the limb from `a` to `b` hides, so that they cannot come through it when the joint bends. Both sides."""
    a, b = np.asarray(a, float), np.asarray(b, float); d = b - a; L2 = d @ d; c = np.array([piece.v[q].mean(0) for q in piece.f]) * [1, 1, 1]; c[:, 1] = np.abs(c[:, 1]) * np.sign(a[1] or 1); s = (c - a) @ d / L2; r = np.linalg.norm(c - a - np.outer(s, d), axis=1); keep = ~((s > lo) & (s < hi) & (r < reach))
    if piece.uv is not None:
        piece.uv = [q for q, k in zip(piece.uv, keep) if k]
    piece.f = [q for q, k in zip(piece.f, keep) if k]; return piece
