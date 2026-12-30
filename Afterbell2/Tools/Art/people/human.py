"""Human bodies from the MakeHuman base mesh (CC0, as shipped in the PyPI package "anny" under data/mpfb2).

Everything here works in metres with X forward, Y to the body's left and Z up.
"""
import gzip, json, os
import numpy as np

DATA = os.environ.get("MPFB2", "")
_cache = {}


def _base():
    if "base" in _cache:
        return _cache["base"]
    v, vt, groups, g = [], [], {}, None
    with open(f"{DATA}/3dobjs/base.obj") as f:
        for line in f:
            p = line.split()
            if not p:
                continue
            if p[0] == "v":
                v.append([float(x) for x in p[1:4]])
            elif p[0] == "vt":
                vt.append([float(x) for x in p[1:3]])
            elif p[0] == "g":
                g = groups.setdefault(" ".join(p[1:]), [])
            elif p[0] == "f":
                g.append([[int(a) - 1 for a in q.split("/")[:2]] for q in p[1:]])
    _cache["base"] = (np.array(v), np.array(vt), groups)
    return _cache["base"]


def target(path):
    """Offsets of one shape, as a dense array."""
    if path not in _cache:
        d = np.zeros_like(_base()[0])
        with gzip.open(f"{DATA}/targets/{path}.target.gz", "rt") as f:
            for line in f:
                p = line.split()
                if len(p) == 4 and p[0][0] != "#":
                    d[int(p[0])] = [float(x) for x in p[1:]]
        _cache[path] = d
    return _cache[path]


def _two(x, low, mid, high):
    return {low: max(0.0, 1 - 2 * x), mid: 1 - abs(2 * x - 1), high: max(0.0, 2 * x - 1)}


def shape(gender=1.0, age=0.5, muscle=0.6, weight=0.45, height=0.5, ideal=0.6, race=(1.0, 0.0, 0.0), details=None):
    """gender 0 female to 1 male, age 0.19 child, 0.5 young, 1 old, race as african, asian, caucasian."""
    v = _base()[0].copy()
    G = {"female": 1 - gender, "male": gender}
    A = {"child": max(0.0, (0.5 - age) / 0.3125), "young": 1 - max(0.0, (0.5 - age) / 0.3125) if age < 0.5 else 2 - 2 * age, "old": max(0.0, 2 * age - 1)}
    M = _two(muscle, "minmuscle", "averagemuscle", "maxmuscle")
    W = _two(weight, "minweight", "averageweight", "maxweight")
    H = {"minheight": max(0.0, 1 - 2 * height), "maxheight": max(0.0, 2 * height - 1)}
    P = {"idealproportions": max(0.0, 2 * ideal - 1), "uncommonproportions": max(0.0, 1 - 2 * ideal)}

    def add(name, w):
        nonlocal v
        if w > 1e-4 and os.path.exists(f"{DATA}/targets/{name}.target.gz"):
            v = v + target(name) * w
    for g, gw in G.items():
        for a, aw in A.items():
            for r, rw in zip(("african", "asian", "caucasian"), race):
                add(f"macrodetails/{r}-{g}-{a}", gw * aw * rw)
            for m, mw in M.items():
                for w, ww in W.items():
                    k = gw * aw * mw * ww
                    add(f"macrodetails/universal-{g}-{a}-{m}-{w}", k)
                    for h, hw in H.items():
                        add(f"macrodetails/height/{g}-{a}-{m}-{w}-{h}", k * hw)
                    for p, pw in P.items():
                        add(f"macrodetails/proportions/{g}-{a}-{m}-{w}-{p}", k * pw)
    for name, w in (details or {}).items():
        d, n = name.split("/")
        add(name, w) if not n.startswith("*") else [add(f"{d}/{s}{n[1:]}", w) for s in ("l", "r")]
    return v


class Human:
    """One body in its rest pose. `v` keeps the helper vertices, `body` lists the faces that are skin."""

    def __init__(self, size=1.80, **kw):
        raw, vt, groups = shape(**kw), _base()[1], _base()[2]
        v = np.stack([raw[:, 2], raw[:, 0], raw[:, 1]], 1) * 0.1
        used = np.unique([c[0] for f in groups["body"] for c in f])
        lo, hi = v[used, 2].min(), v[used, 2].max()
        v = (v - [0, 0, lo]) * (size / (hi - lo))
        self.v, self.vt, self.groups = v, vt, groups
        self.scale, self.size = size / (hi - lo), size
        rig = json.load(open(f"{DATA}/rigs/standard/rig.default.json"))
        self.rig = rig.get("bones", rig)
        self.w = json.load(open(f"{DATA}/rigs/standard/weights.default.json"))["weights"]
        self.joints()
        mid = 0.5 * (self.head["upperleg01.L"] + self.head["upperleg01.R"])
        self.v[:, :2] -= mid[:2]
        self.joints()

    def cube(self, name):
        i = np.unique([c[0] for f in self.groups[name] for c in f])
        return self.v[i].mean(0)

    def joints(self):
        self.head, self.tail = {}, {}
        for n, b in self.rig.items():
            for end, out in (("head", self.head), ("tail", self.tail)):
                e = b[end]
                s = e["strategy"]
                out[n] = self.cube(e["cube_name"]) if s == "CUBE" else self.v[e["vertex_index"]] if s == "VERTEX" else self.v[e["vertex_indices"]].mean(0)

    def children(self, bone):
        out = [bone]
        for n, b in self.rig.items():
            if b["parent"] == bone:
                out += self.children(n)
        return out

    def matrix(self, bones):
        """Weights of all vertices for groups of bones, normalised. `bones` maps a new name to old names."""
        names = list(bones)
        w = np.zeros((len(self.v), len(names)))
        for k, n in enumerate(names):
            for b in bones[n]:
                for i, x in self.w.get(b, []):
                    w[i, k] += x
        s = w.sum(1, keepdims=True)
        return names, np.where(s > 0, w / np.maximum(s, 1e-9), 0)

    def bend(self, bone, axis, degrees):
        """Turns a bone and all it carries about its head."""
        w = np.zeros(len(self.v))
        for b in self.children(bone):
            for i, x in self.w.get(b, []):
                w[i] += x
        w = np.clip(w, 0, 1)[:, None]
        a, t = np.asarray(axis) / np.linalg.norm(axis), np.radians(degrees)
        c, s, o = np.cos(t), np.sin(t), self.head[bone]
        turn = lambda p: o + (p - o) * c + np.cross(a, p - o) * s + a * ((p - o) @ a)[..., None] * (1 - c)
        self.v = self.v * (1 - w) + turn(self.v) * w
        for b in self.children(bone):
            if b != bone:
                self.head[b] = turn(self.head[b][None])[0]
            self.tail[b] = turn(self.tail[b][None])[0]

    def arms(self, upper=None, fore=None, shoulder=None):
        """Makes the arms exactly this long, in centimetres from joint to joint, and puts the shoulders this far from the middle. The rules' fights were made for certain arms."""
        unit = lambda x: x / np.linalg.norm(x); soft = lambda x, a, b: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
        for s, sg in (("L", 1), ("R", -1)):
            def chain(bone):
                w = np.zeros(len(self.v))
                for b in self.children(bone):
                    for i, x in self.w.get(b, []):
                        w[i] += x
                return np.clip(w, 0, 1)
            if shoulder:
                y, z = self.head[f"upperarm01.{s}"][1] * sg, self.head[f"upperarm01.{s}"][2]; go = np.array([0, sg * (shoulder * .01 - y), 0]); w = chain(f"upperarm01.{s}")
                # The chest widens with them, most at the shoulders and not at all in the middle.
                near = np.clip(self.v[:, 1] * sg / y, 0, 1) * soft(self.v[:, 2], z - .32, z - .06); self.v = self.v + (w + (1 - w) * near)[:, None] * go; mine = self.children(f"upperarm01.{s}")
                for b in mine:
                    self.head[b] = self.head[b] + go; self.tail[b] = self.tail[b] + go
            for a, b, length in (("upperarm01", "lowerarm01", upper), ("lowerarm01", "wrist", fore)):
                if length:
                    p, q = self.head[f"{a}.{s}"], self.head[f"{b}.{s}"]; n, now = unit(q - p), np.linalg.norm(q - p); go = lambda x: np.clip((x - p) @ n / now, 0, 1)[..., None] * n * (length * .01 - now); self.v = self.v + go(self.v) * chain(f"{a}.{s}")[:, None]
                    for c in self.children(f"{a}.{s}"):
                        self.head[c] = self.head[c] + (go(self.head[c]) if c != f"{a}.{s}" else 0); self.tail[c] = self.tail[c] + go(self.tail[c])

    def hands(self, left=0.55, right=1.0):
        """Closes the fingers: 0 flat, 1 a firm grip."""
        for s, amount in (("L", left), ("R", right)):
            across = self.head[f"finger2-1.{s}"] - self.head[f"finger5-1.{s}"]
            for f in range(2, 6):
                for k, deg in ((1, 62), (2, 78), (3, 48)):
                    self.bend(f"finger{f}-{k}.{s}", across, deg * amount * (-1 if s == "L" else 1) * (0.9 + 0.05 * f))
            # The thumb closes from the other side: off the palm, over the handle, and its tip onto the fingers.
            unit = lambda x: x / np.linalg.norm(x)
            down = unit(self.head[f"finger3-1.{s}"] - self.head[f"wrist.{s}"]); side = unit(across - down * (across @ down)); palm = np.cross(side, down) * (-1 if s == "L" else 1)
            for k, (i, j, n) in ((1, (.30, .72, .62)), (2, (-.22, .86, .46)), (3, (-.55, .72, -.42))):
                now = unit(self.tail[f"finger1-{k}.{s}"] - self.head[f"finger1-{k}.{s}"]); goal = unit(side * i + down * j + palm * n); turn = np.cross(now, goal)
                if np.linalg.norm(turn) > 1e-4:
                    self.bend(f"finger1-{k}.{s}", unit(turn), np.degrees(np.arctan2(np.linalg.norm(turn), now @ goal)) * min(amount, 1.0))

    def frames(self):
        """Rest frames of the game's fifteen main joints: X forward, limbs along -Z. Also the lengths between them."""
        H, T = self.head, self.tail
        n = lambda a: a / np.linalg.norm(a)

        def aim(at, down, fwd):
            z = -n(down)
            y = n(np.cross(z, fwd))
            return at, np.stack([np.cross(y, z), y, z])
        fwd = np.array([1.0, 0, 0])
        hips = 0.5 * (H["upperleg01.L"] + H["upperleg01.R"])
        sh = 0.5 * (H["upperarm01.L"] + H["upperarm01.R"])
        I = np.eye(3)
        f = {"Pelvis": (hips + [0, 0, 0.03], I)}
        # The chest turns about a point a fixed way under the shoulders, as the poses expect.
        chest = np.array([sh[0], 0, sh[2] - .33 * self.size / 1.83])
        f["Chest"] = (chest, I)
        f["Head"] = (np.array([chest[0], 0, H["head"][2]]), I)
        for s, k in (("L", "L"), ("R", "R")):
            f["Arm" + k] = aim(H[f"upperarm01.{s}"], H[f"lowerarm01.{s}"] - H[f"upperarm01.{s}"], fwd)
            f["Fore" + k] = aim(H[f"lowerarm01.{s}"], H[f"wrist.{s}"] - H[f"lowerarm01.{s}"], fwd)
            down = n(0.5 * (H[f"finger3-1.{s}"] + H[f"finger4-1.{s}"]) - H[f"wrist.{s}"])
            thumb = H[f"finger2-1.{s}"] - H[f"finger5-1.{s}"]
            z = -down
            # The thumb lies along the game's -Y on the right hand and +Y on the left. This frame's Y is mirrored.
            y = n(thumb - z * (thumb @ z)) * (1 if s == "R" else -1)
            f["Hand" + k] = (H[f"wrist.{s}"], np.stack([np.cross(y, z), y, z]))
            f["Leg" + k] = aim(H[f"upperleg01.{s}"], H[f"lowerleg01.{s}"] - H[f"upperleg01.{s}"], fwd)
            f["Shin" + k] = aim(H[f"lowerleg01.{s}"], H[f"foot.{s}"] - H[f"lowerleg01.{s}"], fwd)
            toe = T[f"foot.{s}"] - H[f"foot.{s}"]
            x = n(np.array([toe[0], toe[1], 0]))
            f["Foot" + k] = (H[f"foot.{s}"], np.stack([x, np.cross([0, 0, 1.0], x), [0, 0, 1.0]]))
        return f

