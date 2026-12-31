"""Turns pieces into one skinned figure: lighter meshes, texture coordinates, shade, weights, and the file the editor reads."""
import bpy, json, struct
import numpy as np
import dress
from dress import Piece, norm, normals, smooth

MAIN = ["Pelvis", "Chest", "Head", "ArmL", "ForeL", "HandL", "ArmR", "ForeR", "HandR", "LegL", "ShinL", "FootL", "LegR", "ShinR", "FootR"]
HALF = ["Waist", "Neck", "ShoulderL", "ShoulderR", "ElbowL", "ElbowR", "WristL", "WristR", "HipL", "HipR", "KneeL", "KneeR", "AnkleL", "AnkleR"]
BONES = MAIN + HALF
# Guardians have more: two further pairs of arms, a jaw, two lids on the chest and a tail, then the half bones of those arms.
MORE = [f"{n}{s}{k}" for k in (2, 3) for s in "LR" for n in ("Arm", "Fore", "Hand")] + ["Jaw", "LidL", "LidR", "Tail1", "Tail2", "Tail3"]
# Last of all eight that swing: bells, pans, strips of cloth. A figure that uses none of them has no Hang1 in `more`, and its file ends before them.
HANG = [f"Hang{i + 1}" for i in range(8)]
ALL = BONES + MORE + [f"{n}{s}{k}" for k in (2, 3) for n in ("Shoulder", "Elbow", "Wrist") for s in "LR"] + HANG
B = {n: i for i, n in enumerate(ALL)}


def bones_of(t):
    """The bones the skin of `t` may hang from."""
    more = getattr(t, "more", None); return ALL if more and "Hang1" in more else ALL[:-len(HANG)] if more else BONES


def body_weights(t, frames):
    """Weights of every body and suit vertex for the game's bones."""
    h = t.h; own = lambda b, stop: [x for x in h.children(b) if not any(x in h.children(s) for s in stop)]
    g = {}
    for s in "LR":
        g["Arm" + s] = own(f"upperarm01.{s}", [f"lowerarm01.{s}"]); g["Fore" + s] = own(f"lowerarm01.{s}", [f"wrist.{s}"]); g["Hand" + s] = h.children(f"wrist.{s}")
        g["Leg" + s] = own(f"upperleg01.{s}", [f"lowerleg01.{s}"]); g["Shin" + s] = own(f"lowerleg01.{s}", [f"foot.{s}"]); g["Foot" + s] = h.children(f"foot.{s}"); g["Blade" + s] = [f"shoulder01.{s}"]
    g["Head"] = h.children("neck03"); g["Neck"] = ["neck01", "neck02"]
    used = [b for v in g.values() for b in v]; g["Torso"] = [b for b in h.rig if b not in used]
    names, w = h.matrix(g); w = {n: w[:, i] for i, n in enumerate(names)}; out = np.zeros((len(h.v), len(bones_of(t)))); v = h.v
    H = h.head; chest = frames["Chest"][0][2]; z = v[:, 2]
    up, low = smooth(z, chest + .0, chest + .11), 1 - smooth(z, chest - .11, chest - .0); mid = np.clip(1 - up - low, 0, 1)
    body = w["Torso"]
    out[:, B["Chest"]] += body * up; out[:, B["Pelvis"]] += body * low; out[:, B["Waist"]] += body * mid
    out[:, B["Neck"]] += w["Neck"]; out[:, B["Head"]] += w["Head"]
    def along(a, b):
        p, q = H[a], H[b]; return ((v - p) @ (q - p)) / ((q - p) @ (q - p))
    for s in "LR":
        out[:, B["Chest"]] += w["Blade" + s] * .55; out[:, B["Shoulder" + s]] += w["Blade" + s] * .45
        a, f = along(f"upperarm01.{s}", f"lowerarm01.{s}"), along(f"lowerarm01.{s}", f"wrist.{s}")
        k = 1 - smooth(a, .0, .34); e = smooth(a, .84, 1.0); x = w["Arm" + s]
        out[:, B["Shoulder" + s]] += x * k; out[:, B["Elbow" + s]] += x * e * (1 - k); out[:, B["Arm" + s]] += x * (1 - k) * (1 - e)
        e = 1 - smooth(f, .0, .17); r = smooth(f, .25, .95); x = w["Fore" + s]
        out[:, B["Elbow" + s]] += x * e; out[:, B["Wrist" + s]] += x * (1 - e) * r; out[:, B["Fore" + s]] += x * (1 - e) * (1 - r)
        out[:, B["Hand" + s]] += w["Hand" + s]
        a, f = along(f"upperleg01.{s}", f"lowerleg01.{s}"), along(f"lowerleg01.{s}", f"foot.{s}")
        k = 1 - smooth(a, .0, .28); e = smooth(a, .86, 1.0); x = w["Leg" + s]
        out[:, B["Hip" + s]] += x * k; out[:, B["Knee" + s]] += x * e * (1 - k); out[:, B["Leg" + s]] += x * (1 - k) * (1 - e)
        e = 1 - smooth(f, .0, .14); r = smooth(f, .9, 1.05); x = w["Shin" + s]
        out[:, B["Knee" + s]] += x * e; out[:, B["Ankle" + s]] += x * (1 - e) * r; out[:, B["Shin" + s]] += x * (1 - e) * (1 - r)
        out[:, B["Foot" + s]] += w["Foot" + s]
    return out / np.maximum(out.sum(1, keepdims=True), 1e-9)


def follow(piece, t, frames, W, tree, ids):
    n = len(piece.v)
    if getattr(piece, "bones", None) is not None:
        return piece.bones  # the maker has set them itself
    if piece.follow in B:
        w = np.zeros((n, W.shape[1])); w[:, B[piece.follow]] = 1; return w
    d, i = tree.query(piece.v, k=10)
    k = 1 / (d + .004) ** 2; k /= k.sum(1, keepdims=True)
    w = np.einsum("ij,ijk->ik", k, W[ids[i]])
    if piece.follow == "skirt":
        hip = frames["LegL"][0][2]; top = frames["Pelvis"][0][2] + .06; knee = frames["ShinL"][0][2]; v = piece.v
        go = smooth(top - v[:, 2], .02, top - knee) * .82; left = smooth(v[:, 1], -.11, .11); s = np.zeros_like(w); shin = smooth(knee + .04 - v[:, 2], 0, .34) * .40
        s[:, B["Pelvis"]] = 1 - go
        for a, m in (("L", left), ("R", 1 - left)):
            s[:, B["Leg" + a]] = go * m * (1 - shin); s[:, B["Shin" + a]] = go * m * shin
        k = smooth(top + .02 - v[:, 2], 0, .08)[:, None]; w = w * (1 - k) + s * k
    if getattr(piece, "group", None) is not None and len(piece.group) == n:
        # Every plate moves as one.
        g = piece.group; m = np.zeros((g.max() + 1, w.shape[1])); np.add.at(m, g, w); return (m / np.bincount(g)[:, None])[g]
    # Cloth between two limbs would tear apart along the line where the nearest limb changes.
    return dress.iron(w, piece.f, np.ones(n), getattr(piece, "calm", 24)) if piece.mat != "skin" and not piece.mat.startswith("Skin_") and n > 400 else w


def lighter(piece, ratio):
    if ratio >= .999:
        return piece
    me = bpy.data.meshes.new("d"); me.from_pydata([tuple(p) for p in piece.v], [], piece.f); o = bpy.data.objects.new("d", me); bpy.context.scene.collection.objects.link(o)
    if piece.uv is not None:
        me.uv_layers.new(name="uv").data.foreach_set("uv", np.concatenate([np.asarray(q, np.float32) for q in piece.uv]).reshape(-1))
    m = o.modifiers.new("d", "DECIMATE"); m.ratio = ratio
    e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); v = np.array([p.co for p in e.vertices]); f = [list(p.vertices) for p in e.polygons]; uv = None
    if piece.uv is not None:
        a = np.zeros(len(e.loops) * 2, np.float32); e.uv_layers[0].data.foreach_get("uv", a); a = a.reshape(-1, 2); uv = [a[p.loop_start:p.loop_start + p.loop_total] for p in e.polygons]
    bpy.data.objects.remove(o); p = Piece(piece.name, v, f, piece.mat, piece.follow, uv, 1.0); return carry(piece, p)


def carry(piece, p):
    """Shade, weights and grain of a lighter copy come from the nearest points of the piece it was made from."""
    from scipy.spatial import cKDTree
    if hasattr(piece, "grain"):
        p.grain = piece.grain
    if hasattr(piece, "tone") or hasattr(piece, "bones"):
        i = cKDTree(piece.v).query(p.v)[1]
        for k in ("tone", "bones"):
            if hasattr(piece, k):
                setattr(p, k, getattr(piece, k)[i])
    return p


def farther(piece, L, ratio):
    """A piece as it is drawn at the L-th distance. Paint is not thinned, only lifted, because the plate under it loses its exact shape, and it is left out where nobody could see it."""
    paint = getattr(piece, "paint", 0)
    if L < getattr(piece, "after", 0):  # a simple stand-in for something finer that is only drawn near by
        return None
    if paint and L:
        if L > paint:
            return None
        return carry(piece, Piece(piece.name, piece.v + normals(piece.v, piece.f) * .003 * L, piece.f, piece.mat, piece.follow, piece.uv))
    p = lighter(piece, min(1.0, piece.keep * ratio) if L == 0 or len(piece.f) < 60 else max(.04, piece.keep * ratio)); span = getattr(piece, "span", 0)
    return finer(p, span * (1.0, 2.0, 4.0)[min(L, 2)]) if span else p


def finer(p, longest):
    """Cuts every edge that is longer than `longest`. Thinning turns a smooth shin into a few long triangles from knee to ankle, and those neither bend nor take shade."""
    T = [q for f in p.f for q in ([list(f)] if len(f) == 3 else [[f[0], f[k], f[k + 1]] for k in range(1, len(f) - 1)])]; v = p.v; keep = {k: getattr(p, k) for k in ("tone", "bones") if hasattr(p, k)}
    for _ in range(6):
        T = np.asarray(T); e = np.sort(np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]]), 1); u, back = np.unique(e, axis=0, return_inverse=True); back = back.reshape(-1); far = np.linalg.norm(v[u[:, 0]] - v[u[:, 1]], axis=1) > longest
        if not far.any():
            break
        new = np.full(len(u), -1); new[far] = len(v) + np.arange(far.sum()); c = u[far]; v = np.concatenate([v, .5 * (v[c[:, 0]] + v[c[:, 1]])]); keep = {k: np.concatenate([x, .5 * (x[c[:, 0]] + x[c[:, 1]])]) for k, x in keep.items()}; M = new[back].reshape(3, -1).T; out = []
        for (a, b, c), (x, y, z) in zip(T.tolist(), M.tolist()):
            for _ in range(2):  # turn it until the cut edges come first
                if (x < 0 and (y >= 0 or z >= 0)) or (x >= 0 and y < 0 and z >= 0):
                    a, b, c, x, y, z = b, c, a, y, z, x
            out += [[a, b, c]] if x < 0 else [[a, x, c], [x, b, c]] if y < 0 else [[x, b, y], [a, x, y], [a, y, c]] if z < 0 else [[a, x, z], [x, b, y], [z, y, c], [x, y, z]]
        T = out
    q = Piece(p.name, v, [list(map(int, f)) for f in T], p.mat, p.follow, None, p.keep)
    for k, x in keep.items():
        setattr(q, k, x)
    if hasattr(p, "grain"):
        q.grain = p.grain
    return q


def box_uv(piece, scale=1.0):
    """Cube projection in metres. Neighbouring faces that look the same way share corners."""
    v = piece.v; n = normals(v, piece.f); out = []
    for q in piece.f:
        m = np.abs(n[q].sum(0) * [1, 1, .75]); a = int(m.argmax()); i, j = ((1, 2), (0, 2), (0, 1))[a]
        out.append(np.stack([v[q][:, i], v[q][:, j]], 1) * scale + a * .37)
    return out


class Sheet:
    """Corners of one material, welded where position, normal and texture coordinates agree."""

    def __init__(self):
        self.at, self.rows, self.idx = {}, [], []

    def add(self, key, row):
        i = self.at.get(key)
        if i is None:
            i = self.at[key] = len(self.rows); self.rows.append(row)
        return i


def build(name, t, pieces, folder, ratios=(1.0,), uv_scale=5.0, extra=None):
    """Writes folder/name.abm. `pieces` includes the skin, whose faces under cloth the caller has removed."""
    from scipy.spatial import cKDTree
    frames = t.h.frames(); W = body_weights(t, frames)
    ids = np.unique(np.concatenate([np.unique([i for q in t.body_f for i in q]), t.ids])); tree = cKDTree(t.h.v[ids]); lods = []
    for L, ratio in enumerate(ratios):
        ps = [q for q in (farther(p, L, ratio) for p in pieces) if q is not None and q.f]
        shade = dress.occlusion(ps) if L == 0 else [np.ones(len(p.v)) for p in ps]
        if L == 0:  # fur and leaves let light through
            shade = [a + (1 - a) * getattr(p, "light", 0) for p, a in zip(ps, shade)]
        if L == 0:
            first = (np.concatenate([p.v for p in ps]), np.concatenate(shade)); near = cKDTree(first[0])
        else:
            shade = [first[1][near.query(p.v)[1]] for p in ps]
        sheets = {}
        for p, ao in zip(ps, shade):
            pack(sheets, p, ao * getattr(p, "tone", 1.0), follow(p, t, frames, W, tree, ids), p.uv if p.uv is not None else box_uv(p, getattr(p, "grain", uv_scale)))
        lods.append(sheets)
    bind = []
    more = getattr(t, "more", None) or {}
    for m in MAIN + (MORE if more else []) + (HANG if "Hang1" in more else []):
        p, r = frames[m] if m in frames else more.get(m, frames["Chest"]); x, z = r[0] * [1, -1, 1], r[2] * [1, -1, 1]; bind.append((p * [100, -100, 100], x, np.cross(z, x), z))
    write(name, folder, bind, lods); return frames


def pack(sheets, piece, shade, weights, uv):
    """Adds a piece to the sheet of its material. `weights` holds one column per bone."""
    few = len(ALL) - len(HANG); weights = weights[:, :few] if weights.shape[1] > few and not weights[:, few:].any() else weights
    n = normals(piece.v, piece.f); s = sheets.setdefault(piece.mat, Sheet()); top = np.argsort(-weights, 1)[:, :4]; tw = np.take_along_axis(weights, top, 1); tw = tw / tw.sum(1, keepdims=True); bw = np.floor(tw * 255 + .5).astype(int); bw[:, 0] += 255 - bw.sum(1); top = np.where(bw > 0, top, top[:, :1])
    for q, c in zip(piece.f, uv):
        r = [s.add((id(piece), i, round(float(c[k][0]), 4), round(float(c[k][1]), 4)), (piece.v[i], n[i], c[k], shade[i], top[i], bw[i])) for k, i in enumerate(q)]
        for k in range(1, len(r) - 1):
            s.idx += [r[0], r[k], r[k + 1]]


def write(name, folder, bind, lods):
    """The file the editor reads. `bind`: position in centimetres and three axes for every main bone, in the game's space."""
    with open(f"{folder}/{name}.abm", "wb") as f:
        put = lambda k, *a: f.write(struct.pack("<" + k, *a))
        f.write(b"ABM1"); put("II", len(bind), len(lods))
        for p, x, y, z in bind:
            put("12f", *p, *x, *y, *z)
        for sheets in lods:
            put("I", len(sheets))
            for mat, s in sheets.items():
                b = mat.encode(); put("I", len(b)); f.write(b); put("II", len(s.rows), len(s.idx))
                r = s.rows; f.write((np.array([a[0] for a in r]) * [100, -100, 100]).astype("<f4").tobytes()); f.write((np.array([a[1] for a in r]) * [1, -1, 1]).astype("<f4").tobytes())
                f.write(np.array([[a[2][0], 1 - a[2][1]] for a in r], "<f4").tobytes()); f.write((np.clip([a[3] for a in r], 0, 1) * np.ones(len(r)) * 255).astype("u1").tobytes())
                f.write(np.array([a[4] for a in r], "u1").tobytes()); f.write(np.array([a[5] for a in r], "u1").tobytes()); f.write(np.array(s.idx, "<u4").tobytes())
    print(name, "vertices", [sum(len(s.rows) for s in l.values()) for l in lods], "triangles", [sum(len(s.idx) for s in l.values()) // 3 for l in lods], flush=True)


def proportions(frames):
    """The rules' measurements, in centimetres."""
    p = {k: v[0] * 100 for k, v in frames.items()}; L = lambda a, b: float(np.linalg.norm(p[a] - p[b]))
    return dict(hip=p["Pelvis"][2] - 2.0, hipW=abs(p["LegL"][1]), waist=p["Chest"][2] - p["Pelvis"][2], shoulderZ=p["ArmL"][2] - p["Chest"][2], shoulderW=abs(p["ArmL"][1]), neck=p["Head"][2] - p["Chest"][2],
                upper=L("ArmL", "ForeL"), fore=L("ForeL", "HandL"), thigh=L("LegL", "ShinL"), shin=L("ShinL", "FootL"), ankle=p["FootL"][2], lean=p["Chest"][0] - p["Pelvis"][0])
