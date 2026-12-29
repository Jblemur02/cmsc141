"""Clothes for human.Human: shells cut from the body's offset suit, draped with Blender's cloth solver, plus belts, boots and hair."""
import bpy, bmesh, math
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def norm(a):
    return a / np.maximum(np.linalg.norm(a, axis=-1, keepdims=True), 1e-9)


def normals(v, faces):
    n = np.zeros_like(v)
    for k in (3, 4):
        f = np.array([q for q in faces if len(q) == k], int).reshape(-1, k)
        if len(f):
            c = np.cross(v[f[:, 2]] - v[f[:, 0]], v[f[:, -1]] - v[f[:, 1]])
            for i in range(k):
                np.add.at(n, f[:, i], c)
    return norm(n)


def smooth(x, a, b):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


class Piece:
    """One finished part: vertices, faces, material name, and how it follows the body ("skin" or a bone name)."""

    def __init__(self, name, v, f, mat, follow="body", uv=None, keep=1.0):
        self.name, self.v, self.f, self.mat, self.follow, self.uv, self.keep = name, np.asarray(v, float), [list(map(int, q)) for q in f], mat, follow, uv, keep


class Tailor:
    def __init__(self, human):
        self.h = h = human
        self.rng = np.random.default_rng(7)
        f = [[c[0] for c in q] for q in h.groups["helper-tights"]]
        self.body_f = [[c[0] for c in q] for q in h.groups["body"]]
        used = np.unique([i for q in f for i in q])
        back = -np.ones(len(h.v), int); back[used] = np.arange(len(used))
        self.v, self.f, self.ids = h.v[used], [[int(back[i]) for i in q] for q in f], used
        self.n = normals(self.v, self.f)
        limbs = {"arm": ("upperarm01", "lowerarm01"), "fore": ("lowerarm01", "wrist"), "leg": ("upperleg01", "lowerleg01"), "shin": ("lowerleg01", "foot")}
        groups = {"torso": h.children("root")}
        own = lambda b, stop: [x for x in h.children(b) if not any(x in h.children(s) for s in stop)]
        for s in "LR":
            groups["arm" + s] = own(f"upperarm01.{s}", [f"lowerarm01.{s}"]); groups["fore" + s] = own(f"lowerarm01.{s}", [f"wrist.{s}"]); groups["hand" + s] = h.children(f"wrist.{s}")
            groups["leg" + s] = own(f"upperleg01.{s}", [f"lowerleg01.{s}"]); groups["shin" + s] = own(f"lowerleg01.{s}", [f"foot.{s}"]); groups["foot" + s] = h.children(f"foot.{s}")
        taken = [b for k, g in groups.items() if k != "torso" for b in g]
        groups["torso"] = [b for b in groups["torso"] if b not in taken]
        self.names, w = h.matrix(groups)
        self.w = w[used]
        self.part = np.array(self.names)[self.w.argmax(1)]
        self.t = np.zeros(len(used))
        for k, (a, b) in limbs.items():
            for s in "LR":
                p, q = h.head[f"{a}.{s}"], h.head[f"{b}.{s}"]
                m = self.part == k + s
                self.t[m] = ((self.v[m] - p) @ (q - p)) / ((q - p) @ (q - p))
        self.colliders = [self.object("skin", h.v, self.body_f)]

    def object(self, name, v, f):
        me = bpy.data.meshes.new(name); me.from_pydata([tuple(p) for p in v], [], [list(map(int, q)) for q in f]); me.update()
        o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
        return o

    def cut(self, keep, offset, levels=2, relax=6, even=0):
        """Cuts a shell from the suit where `keep` holds, pushed out by `offset` metres per vertex, then refines it."""
        f = [q for q in self.f if all(keep[i] for i in q)]
        # Offsets follow smoothed normals so that wide cloth does not fold into itself.
        n, nb = self.n.copy(), [set() for _ in self.v]
        for q in self.f:
            for a, b in zip(q, q[1:] + q[:1]):
                nb[a].add(b); nb[b].add(a)
        for _ in range(relax):
            n = norm(np.array([n[i] + sum(n[j] for j in nb[i]) for i in range(len(n))]))
        v = self.v + n * np.asarray(offset)[:, None]
        for s, part in ((1, "L"), (-1, "R")):
            m = np.isin(self.part, ["leg" + part, "shin" + part])
            v[m, 1] = s * np.maximum(s * v[m, 1], 0.008)
        used = np.unique([i for q in f for i in q]); back = {int(a): k for k, a in enumerate(used)}
        o = self.object("cut", v[used], [[back[i] for i in q] for q in f])
        m = o.modifiers.new("s", "SUBSURF"); m.levels = levels
        if even:
            # Evens out the rows of the suit, which are packed tightly under the chest and would buckle there.
            cnt = {}
            for q in o.data.polygons:
                for e in q.edge_keys:
                    cnt[e] = cnt.get(e, 0) + 1
            rim = {i for e, c in cnt.items() if c == 1 for i in e}; k = o.vertex_groups.new(name="k"); k.add([i for i in range(len(o.data.vertices)) if i not in rim], 1.0, "REPLACE")
            m = o.modifiers.new("e", "SMOOTH"); m.iterations = even; m.factor = .5; m.vertex_group = "k"; o.modifiers.move(1, 0)
        g = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        out = np.array([p.co for p in g.vertices]), [list(p.vertices) for p in g.polygons]
        bpy.data.objects.remove(o)
        return out

    def drape(self, v, f, pin, frames=40, expand=0.12, bend=0.6, stiff=12.0, gravity=1.0, extra=(), thick=0.004, mass=0.3, own=True):
        """Lets the cloth settle on the body. `pin` is 0 free to 1 held, `expand` adds slack that turns into folds."""
        import hashlib, os
        room = os.environ.get("CLOTH_CACHE")
        if room:
            key = hashlib.md5(); [key.update(np.round(np.asarray(x, float), 6).tobytes()) for x in (v, pin, self.h.v, [frames, expand, bend, stiff, gravity, thick, mass, 1])]; [key.update(np.round(a, 5).tobytes()) for a, _ in extra]
            if not own:
                key.update(b"single")
            kept = f"{room}/{key.hexdigest()}.npy"
            if os.path.exists(kept):
                return np.load(kept)
        sc = bpy.context.scene
        cols = []
        for o in self.colliders + [self.object("c", a, b) for a, b in extra]:
            if not any(m.type == "COLLISION" for m in o.modifiers):
                o.modifiers.new("c", "COLLISION"); o.collision.thickness_outer = thick; o.collision.cloth_friction = 1
            cols.append(o)
        o = self.object("cloth", v, f)
        g = o.vertex_groups.new(name="pin")
        for i, x in enumerate(pin):
            if x > 0.01:
                g.add([i], float(x), "REPLACE")
        m = o.modifiers.new("cloth", "CLOTH"); c = m.settings
        c.vertex_group_mass = "pin"; c.quality = 7; c.mass = mass; c.air_damping = 4
        c.tension_stiffness = c.compression_stiffness = stiff; c.shear_stiffness = stiff * 0.5; c.bending_stiffness = bend; c.tension_damping = c.compression_damping = 12; c.bending_damping = 1.5
        c.shrink_min = -expand; c.effector_weights.gravity = gravity
        m.collision_settings.use_collision = True; m.collision_settings.distance_min = thick; m.collision_settings.collision_quality = 3
        m.collision_settings.use_self_collision = own; m.collision_settings.self_distance_min = 0.003
        m.point_cache.frame_start, m.point_cache.frame_end = 1, frames
        sc.frame_start, sc.frame_end = 1, frames
        for k in range(1, frames + 1):
            sc.frame_set(k)
        e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        out = np.array([p.co for p in e.vertices])
        bpy.data.objects.remove(o)
        for q in cols[len(self.colliders):]:
            bpy.data.objects.remove(q)
        sc.frame_set(1)
        # A cloth that has blown up is worse than one that never settled.
        worst = float(np.max(np.linalg.norm(out - np.asarray(v, float), axis=1))) if np.all(np.isfinite(out)) else 9.0
        if worst > 0.75:
            print("cloth failed, moved %.2f m%s" % (worst, "" if own else ", kept as cut"), flush=True)
            out = self.drape(v, f, pin, frames, expand, bend, stiff, gravity, extra, thick, mass, False) if own else np.asarray(v, float)
        if room:
            np.save(kept, out)
        return out

    def outline(self, clouds, at, axis, fwd, near=0.02, count=48, pad=0.0, reach=None):
        """Outer edge of points near a plane, as radii around `at`."""
        z = norm(np.asarray(axis, float)); x = norm(fwd - z * (np.asarray(fwd) @ z)); y = np.cross(z, x)
        p = np.concatenate([np.asarray(c) for c in clouds]) - at
        p = p[np.abs(p @ z) < near]
        if reach:
            p = p[np.hypot(p @ x, p @ y) < reach]
        a, r = np.arctan2(p @ y, p @ x), np.hypot(p @ x, p @ y)
        th = np.arange(count) * 2 * np.pi / count
        R = np.array([np.max(np.where(np.abs((a - t + np.pi) % (2 * np.pi) - np.pi) < 0.16, r, 0), initial=0) for t in th])
        R[R == 0] = np.median(R[R > 0])
        for _ in range(3):
            R = np.maximum(R, 0.5 * R + 0.25 * (np.roll(R, 1) + np.roll(R, -1)))
            R = 0.6 * R + 0.2 * (np.roll(R, 1) + np.roll(R, -1))
        return th, R + pad, x, y, z

    def band(self, name, clouds, at, axis, wide, thick, mat, fwd=(1, 0, 0), pad=0.002, follow="body", bulge=0.25, wave=0.0, count=48, near=None, tilt=None, reach=None):
        """A belt, cuff or strap that hugs whatever is under it."""
        at = np.asarray(at, float)
        rings = []
        prof = [(-0.5, -0.004), (-0.5, thick * 0.7), (-0.42, thick), (-0.2, thick * (1 + bulge * .6)), (0, thick * (1 + bulge)), (0.2, thick * (1 + bulge * .6)), (0.42, thick), (0.5, thick * 0.7), (0.5, -0.004)]
        for h, r in prof:
            th, R, x, y, z = self.outline(clouds, at + norm(np.asarray(axis, float)) * h * wide, axis, np.asarray(fwd, float), near or max(wide * 0.4, 0.012), count, pad, reach)
            k = h * wide + (wave * np.sin(th * 3 + 1) if wave else 0) + (tilt * np.cos(th) if tilt else 0)
            rings.append(at + np.outer((R + r) * np.cos(th), x) + np.outer((R + r) * np.sin(th), y) + np.outer(np.ones(count) * k, z))
        v = np.concatenate(rings); f = []
        for a in range(len(prof) - 1):
            for i in range(count):
                j = (i + 1) % count
                f.append([a * count + i, a * count + j, (a + 1) * count + j, (a + 1) * count + i])
        # The weave keeps its real size and meets itself where the band closes.
        turn = max(1, round(5 * float(np.linalg.norm(np.diff(np.vstack([rings[4], rings[4][:1]]), axis=0), axis=1).sum()))); up = 5 * np.r_[0, np.cumsum(np.hypot(np.diff([a * wide for a, _ in prof]), np.diff([b for _, b in prof])))]
        uv = lambda q: [((i % count if not (i % count == 0 and max(k % count for k in q) == count - 1) else count) * turn / count, up[i // count]) for i in q]
        return Piece(name, v, f, mat, follow, [uv(q) for q in f])

    def strip(self, name, line, side, wide, mat, follow="body", thick=0.003, taper=1.0, curl=0.0):
        """A hanging ribbon with some thickness along a list of points."""
        line = np.asarray(line, float); side = norm(np.asarray(side, float)); n = len(line)
        d = norm(np.gradient(line, axis=0)); up = norm(np.cross(d, side)); v, f = [], []
        cross = [(-.5, 0), (-.25, curl), (0, curl * 1.3), (.25, curl), (.5, 0)]
        for i in range(n):
            w = wide * (1 + (taper - 1) * i / (n - 1))
            for sgn in (1, -1):
                for a, c in cross:
                    v.append(line[i] + side * a * w + up[i] * (c * w + sgn * thick * .5))
        k = len(cross)
        for i in range(n - 1):
            a, b = i * 2 * k, (i + 1) * 2 * k
            for j in range(k - 1):
                f += [[a + j, a + j + 1, b + j + 1, b + j], [a + k + j + 1, a + k + j, b + k + j, b + k + j + 1]]
            f += [[a + k, a, b, b + k], [a + k - 1, a + 2 * k - 1, b + 2 * k - 1, b + k - 1]]
        f += [[(n - 1) * 2 * k + j, (n - 1) * 2 * k + j + 1, (n - 1) * 2 * k + k + j + 1, (n - 1) * 2 * k + k + j] for j in range(k - 1)]
        return Piece(name, v, f, mat, follow)

    def box(self, name, at, half, axes, mat, follow="body", bevel=0.25):
        b = bmesh.new(); bmesh.ops.create_cube(b, size=2.0)
        bmesh.ops.bevel(b, geom=b.edges[:], offset=bevel, segments=2, affect="EDGES", profile=.6)
        v = np.array([p.co for p in b.verts]); f = [[q.index for q in x.verts] for x in b.faces]; b.free()
        return Piece(name, np.asarray(at) + (v * half) @ np.asarray(axes, float), f, mat, follow)

    def tube(self, line, radius, sides=8, twist=0.0, ridge=0.0, cap=True):
        line = np.asarray(line, float); n = len(line); r = np.broadcast_to(radius, n)
        d = norm(np.gradient(line, axis=0)); ref = np.array([0.3, 0.5, 0.81]); v, f = [], []
        x = norm(np.cross(d[0], ref))
        for i in range(n):
            x = norm(x - d[i] * (x @ d[i])); y = np.cross(d[i], x)
            for s in range(sides):
                a = 2 * np.pi * s / sides + twist * i; q = r[i] * (1 + ridge * math.cos(3 * (2 * np.pi * s / sides)))
                v.append(line[i] + (x * math.cos(a) + y * math.sin(a)) * q)
        for i in range(n - 1):
            for s in range(sides):
                t = (s + 1) % sides
                f.append([i * sides + s, i * sides + t, (i + 1) * sides + t, (i + 1) * sides + s])
        if cap:
            v += [line[-1] + d[-1] * r[-1] * .5, line[0]]; e = len(v)
            f += [[(n - 1) * sides + s, (n - 1) * sides + (s + 1) % sides, e - 2] for s in range(sides)] + [[(s + 1) % sides, s, e - 1] for s in range(sides)]
        return np.array(v), f

    def ball(self, at, radii, seg=16, rings=10, axes=None):
        b = bmesh.new(); bmesh.ops.create_uvsphere(b, u_segments=seg, v_segments=rings, radius=1.0)
        v = np.array([p.co for p in b.verts]) * radii; f = [[q.index for q in x.verts] for x in b.faces]; b.free()
        return np.asarray(at) + (v @ np.asarray(axes, float) if axes is not None else v), f

    # ---- garments ----

    def top(self, mat, hem, sleeve=1.25, loose=0.022, arm=0.030, expand=0.14, neck=0.02, frames=36, levels=2, keep=0.5, press=45):
        """A jacket or tunic body. `hem` is a height, `sleeve` runs 0 shoulder, 1 elbow, 2 wrist."""
        z, part, t = self.v[:, 2], self.part, self.t
        s = np.where(np.char.startswith(part, "arm"), t, np.where(np.char.startswith(part, "fore"), 1 + t, np.where(np.char.startswith(part, "hand"), 9, -1.0)))
        torso = np.isin(part, ["torso", "legL", "legR"])
        neck_z = self.h.head["neck01"][2] + neck
        ok = (torso & (z > hem - .012) & (z < neck_z + 0.03)) | ((s >= -.5) & (s <= sleeve + .04) & ~torso)
        low = smooth(z, hem, hem + .10); hi = 1 - smooth(z, neck_z - .10, neck_z)
        off = np.where(torso, .008 + loose * (0.25 + .75 * low) * hi, .009 + arm * smooth(s, .05, .75) * (1 - .55 * smooth(s, sleeve - .18, sleeve)))
        v, f = self.cut(ok, off, levels, even=14)
        edge = np.zeros(len(v)); cnt = {}
        for q in f:
            for a, b in zip(q, q[1:] + q[:1]):
                cnt[(min(a, b), max(a, b))] = cnt.get((min(a, b), max(a, b)), 0) + 1
        for (a, b), c in cnt.items():
            if c == 1:
                edge[a] = edge[b] = 1
        rim = v[edge > 0]
        d = np.min(np.linalg.norm(v[:, None, :] - rim[None], axis=2), axis=1) if len(v) * len(rim) < 6e7 else np.array([np.min(np.linalg.norm(rim - p, axis=1)) for p in v])
        pin = 1 - smooth(d, .004, .022)
        yoke = smooth(v[:, 2], neck_z - .075, neck_z - .02) * .6
        out = self.drape(v, f, np.maximum(pin, yoke), frames, expand)
        # Slack slides down the chest and catches there in tight ridges. Press those out, and leave the folds at the hem and elbows.
        arm = self.h.head["upperarm01.L"]; inside = 1 - smooth(np.abs(out[:, 1]), arm[1] - .02, arm[1] + .10)
        out = iron(out, f, smooth(out[:, 2], hem + .05, hem + .14) * inside * smooth(d, .01, .05), press)
        return Piece("top", out, f, mat, keep=keep)

    def trousers(self, mat, waist, end=1.55, wide=0.075, pleats=0, expand=0.12, frames=40, levels=2, keep=0.45, bend=0.8, gather=True):
        """From a waist height down to 0 hip, 1 knee, 2 ankle."""
        z, part, t = self.v[:, 2], self.part, self.t
        s = np.where(np.char.startswith(part, "leg"), t, np.where(np.char.startswith(part, "shin"), 1 + t, np.where(np.char.startswith(part, "foot"), 9, -1.0)))
        ok = ((part == "torso") & (z < waist + .012)) | ((s > -.9) & (s <= end + .05) & (z < waist + .012))
        prof = np.where(s < 0, .012 + .25 * wide * smooth(waist - z, 0, .14), .012 + wide * (.25 + .75 * smooth(s, 0, end * .72)) * (1 - (.93 * smooth(s, end - .22, end)) if gather else 1.0))
        v, f = self.cut(ok, prof, levels, 10)
        if pleats:
            for sg in (1, -1):
                m = np.sign(v[:, 1]) == sg
                c = np.array([0.0, sg * self.h.head["upperleg01.L"][1]]) if True else 0
                k = smooth(waist - v[m, 2], .0, .12) * (1 - smooth(waist - v[m, 2], .55, .85))
                a = np.arctan2(v[m, 1] - c[1], v[m, 0] - c[0]); r = np.stack([np.cos(a), np.sin(a)], 1)
                v[m, :2] += r * ((np.abs(np.sin(a * pleats / 2)) ** .6 - .5) * .018 * k)[:, None]
            for s_, part_ in ((1, 1), (-1, -1)):
                m = np.sign(v[:, 1]) == s_; v[m, 1] = s_ * np.maximum(s_ * v[m, 1], .004)
        cnt = {}
        for q in f:
            for a, b in zip(q, q[1:] + q[:1]):
                cnt[(min(a, b), max(a, b))] = cnt.get((min(a, b), max(a, b)), 0) + 1
        rim = v[sorted({i for e, c in cnt.items() if c == 1 for i in e})]
        d = np.array([np.min(np.linalg.norm(rim - p, axis=1)) for p in v])
        pin = 1 - smooth(d, .004, .02)
        if not gather:
            pin *= smooth(v[:, 2], waist - .1, waist - .03)
        return Piece("trousers", self.drape(v, f, pin, frames, expand, bend=bend), f, mat, keep=keep)

    def skirt(self, mat, waist, hem, flare=1.6, gap=0.0, pleats=9, depth=0.10, expand=0.04, frames=45, clouds=None, keep=0.5, bend=1.2, rows=44, cols=150, gravity=1.0, name="skirt"):
        """The long lower half of a robe, open at the front by `gap` degrees."""
        clouds = clouds if clouds is not None else [self.v]
        at = np.array([0.0, 0, waist]); _, R, *_ = self.outline(clouds, at, (0, 0, 1), np.array([1.0, 0, 0]), .02, 72, .006)
        _, H, *_ = self.outline(clouds, np.array([0.0, 0, waist - .16]), (0, 0, 1), np.array([1.0, 0, 0]), .03, 72, .012)
        closed = gap <= 0; a = np.linspace(gap / 2, 360 - gap / 2, cols, endpoint=not closed) * math.pi / 180
        v = []
        for i in range(rows):
            u = i / (rows - 1); z = waist + (hem - waist) * u
            r0, r1 = np.interp(a, np.arange(73) * 2 * math.pi / 72, np.append(R, R[0])), np.interp(a, np.arange(73) * 2 * math.pi / 72, np.append(H, H[0]))
            k = min(1.0, (waist - z) / .16); r = r0 * (1 - k) + np.maximum(r0, r1) * k
            r = r * (1 + (flare - 1) * max(0, u - .1) ** 1.1) * (1 + depth * min(1, u * 2.2) * np.sin(a * pleats) * (.7 + .3 * np.sin(a * 5 + 1)))
            v.append(np.stack([r * np.cos(a), r * np.sin(a) * .98, np.full(cols, z)], 1))
        v = np.concatenate(v); f = []
        for i in range(rows - 1):
            for j in range(cols if closed else cols - 1):
                k = (j + 1) % cols; f.append([(i + 1) * cols + j, (i + 1) * cols + k, i * cols + k, i * cols + j])
        pin = np.repeat(1 - smooth(np.linspace(0, 1, rows), .01, .05), cols)
        turn = max(1, round(5 * float(np.linalg.norm(np.diff(v[cols * (rows // 2):cols * (rows // 2 + 1)], axis=0), axis=1).sum())))
        uv = [[((j if not (j == 0 and max(q_ % cols for q_ in q) == cols - 1 and closed) else cols) * turn / cols, i / rows * (waist - hem) * 5) for i, j in ((x // cols, x % cols) for x in q)] for q in f]
        p = Piece(name, self.drape(v, f, pin, frames, expand, bend=bend, gravity=gravity), f, mat, "skirt", uv, keep); p.grid = (rows, cols, closed); return p

    def boots(self, mat, sole, top=0.55, pad=0.009, wide=0.006):
        """Boot shafts and shoes with a real sole. `top` is how far down the shin they start."""
        part, t = self.part, self.t; out = []
        s = np.where(np.char.startswith(part, "shin"), t, np.where(np.char.startswith(part, "foot"), 9, -1.0))
        off = np.where(s >= 9, pad, pad + wide * (1 - smooth(s, top, 1.0)))
        v, f = self.cut(s >= top - .03, off, 2, 2)
        # Toes vanish inside a rounded cap, and nothing dips below the sole.
        for side in "LR":
            a, b = self.h.head[f"foot.{side}"], self.h.tail[f"foot.{side}"]; x = np.array([b[0] - a[0], b[1] - a[1], 0]); L = np.linalg.norm(x); x /= L
            m = (np.sign(v[:, 1]) == np.sign(a[1])) & (v[:, 2] < a[2]); u = ((v[m] - a) @ x) / L; y = np.array([-x[1], x[0], 0]); w = (v[m] - a) @ y
            q = v[m] + np.outer(w * .10 * smooth(u, -.2, .8), y); k = smooth(u, .55, 1.0) * smooth(v[m][:, 2], .015, .04); q[:, 2] += .012 * k; v[m] = q
        v[:, 2] = np.maximum(v[:, 2], .018)
        low = v[:, 2] < .075
        o = self.object("b", v, f); m = o.modifiers.new("s", "SMOOTH"); m.iterations = 14; g = o.vertex_groups.new(name="g")
        g.add([int(i) for i in np.nonzero(low)[0]], 1.0, "REPLACE"); m.vertex_group = "g"
        e = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); v = np.array([p.co for p in e.vertices]); bpy.data.objects.remove(o)
        out.append(Piece("boots", v, f, mat, keep=.35))
        for sg, side in ((1, "L"), (-1, "R")):
            p = v[(np.sign(v[:, 1]) == sg) & (v[:, 2] < .05)]
            c = p.mean(0); toe = self.h.tail[f"foot.{side}"] - self.h.head[f"foot.{side}"]; x = norm(np.array([toe[0], toe[1], 0.0])); y = np.array([-x[1], x[0], 0])
            q = p - c; a = np.arctan2(q @ y * 1.8, q @ x); n = 40; th = np.arange(n) * 2 * np.pi / n
            edge = []
            for h_ in th:
                k = np.abs((a - h_ + np.pi) % (2 * np.pi) - np.pi) < .22
                edge.append(np.max(np.hypot(q[k] @ x, q[k] @ y), initial=.03))
            edge = np.array(edge); edge = .5 * edge + .25 * (np.roll(edge, 1) + np.roll(edge, -1))
            rings = [(.0, .000, .0), (.0, .000, 1.0), (.003, .003, 1.0), (.021, .003, 1.0), (.025, .000, 1.0), (.026, -.012, 1.0)]
            vv, ff = [], []
            for z_, pad_, k_ in rings:
                r = (edge + pad_) * (k_ if k_ else .02); ang = np.arctan2(np.sin(th), np.cos(th) * 1.8); dirs = np.outer(np.cos(ang), x) + np.outer(np.sin(ang), y)
                vv.append(np.array([c[0], c[1], z_]) + dirs * r[:, None])
            for i in range(len(rings) - 1):
                for j in range(n):
                    k = (j + 1) % n; ff.append([i * n + j, i * n + k, (i + 1) * n + k, (i + 1) * n + j])
            out.append(Piece("sole" + side, np.concatenate(vv), ff, sole, "Foot" + side))
        return out

    def scalp(self, hairline=0.0):
        """Vertices of the head that grow hair, as a mask over all body vertices, and the skull's centre."""
        h = self.h; c = h.head["head"] + np.array([0.012, 0, .085])
        eye = 0.5 * (h.head["eye.L"] + h.head["eye.R"]); ear = eye[2] - .012
        d = h.v - c; r = np.linalg.norm(d, axis=1)
        front = smooth(d[:, 0], -.03, .07)
        line = ear + .004 + front * (.062 + hairline) - (1 - smooth(d[:, 0], -.09, -.02)) * .055
        line += .020 * smooth(np.abs(d[:, 1]), .045, .07) * front
        m = (h.v[:, 2] > line) & (r < .2)
        body = np.zeros(len(h.v), bool); body[np.unique([i for q in self.body_f for i in q])] = True
        ears = (np.abs(d[:, 1]) > .078) & (h.v[:, 2] < eye[2] + .035)
        return m & body & ~ears, c

    def cap(self, mat, lift=0.004, hairline=0.0):
        m, c = self.scalp(hairline); f = [q for q in self.body_f if all(m[i] for i in q)]
        n = normals(self.h.v, self.body_f); used = np.unique([i for q in f for i in q]); back = {int(a): k for k, a in enumerate(used)}
        return Piece("cap", self.h.v[used] + n[used] * lift, [[back[i] for i in q] for q in f], mat, "Head")

    def roots(self, count, hairline=0.0):
        """Evenly spread points on the scalp with their normals."""
        m, c = self.scalp(hairline); f = [q for q in self.body_f if all(m[i] for i in q)]; n = normals(self.h.v, self.body_f)
        tri = np.array([t for q in f for t in ([q[0], q[1], q[2]], [q[0], q[2], q[-1]])]); V = self.h.v
        ar = np.linalg.norm(np.cross(V[tri[:, 1]] - V[tri[:, 0]], V[tri[:, 2]] - V[tri[:, 0]]), axis=1); k = self.rng.choice(len(tri), count * 12, p=ar / ar.sum())
        b = self.rng.random((count * 12, 2)); s = b.sum(1) > 1; b[s] = 1 - b[s]; b = np.column_stack([1 - b.sum(1), b])
        p = np.einsum("ij,ijk->ik", b, V[tri[k]]); q = norm(np.einsum("ij,ijk->ik", b, n[tri[k]]))
        pick = [0]; d = np.linalg.norm(p - p[0], axis=1)
        for _ in range(count - 1):
            i = int(d.argmax()); pick.append(i); d = np.minimum(d, np.linalg.norm(p - p[i], axis=1))
        return p[pick], q[pick], c

    def locs(self, mat, count=150, length=(.045, .085), radius=.0068, fall=0.0):
        """`fall` lets long ones hang from their own weight, parted off the face."""
        P, N, c = self.roots(count); vs, fs, base = [], [], 0
        for p, n in zip(P, N):
            L = self.rng.uniform(*length) * (1.1 if n[2] > .5 else .85); d = norm(n + self.rng.normal(0, .28, 3) + np.array([.10, 0, .15])); q = p - n * .004; line = [q]
            if fall > 0:
                front = smooth(p[0] - c[0], .0, .07); s = 1.0 if p[1] + self.rng.normal(0, .006) > 0 else -1.0
                d = norm(n * .55 + self.rng.normal(0, .12, 3) + np.array([-.55 * front, s * .75 * front, -.15 * (1 - front)]))
            for i in range(7):
                away = q - c; d = norm(d + np.array([0, 0, -.30 - .25 * (1 - n[2]) - fall]) + self.rng.normal(0, .16 if fall <= 0 else .07, 3) + norm(away) * .10); q = q + d * L / 7
                if fall > 0 and q[2] < c[2] + .055 and q[0] > c[0] + .02 and abs(q[1]) < .074:
                    q = np.array([q[0], s * .074, q[2]])
                out = q - c; r = np.linalg.norm(out); lim = np.linalg.norm(p - c) + .004
                if r < lim:
                    q = c + out / r * lim
                line.append(q)
            r = radius * self.rng.uniform(.85, 1.15) * np.array([1.0, 1.12, 1.05, 1.1, 1.0, 1.02, .9, .55])
            v, f = self.tube(line, r, 7, .5, .10); vs.append(v); fs += [[i + base for i in x] for x in f]; base += len(v)
        return Piece("locs", np.concatenate(vs), fs, mat, "Head", keep=1.0)

    def eyes(self, mat):
        out = []
        for s, g in (("L", "helper-l-eye"), ("R", "helper-r-eye")):
            f = [[c[0] for c in q] for q in self.h.groups[g]]; used = np.unique([i for q in f for i in q]); back = {int(a): k for k, a in enumerate(used)}
            v = self.h.v[used]; c = 0.5 * (v.min(0) + v.max(0)); d = norm(v - c); uv = [[(0.5 + d[back[i], 1] * .5, 0.5 + d[back[i], 2] * .5) if d[back[i], 0] > 0 else (.02, .02) for i in q] for q in f]
            out.append(Piece("eye" + s, v, [[back[i] for i in q] for q in f], mat, "Head", uv))
        return out


def occlusion(pieces, rays=20, reach=0.22):
    """How open each vertex is to the sky around it, 0 to 1, per piece."""
    v, f, base = [], [], 0
    for p in pieces:
        v += [tuple(x) for x in p.v]; f += [[i + base for i in q] for q in p.f]; base += len(p.v)
    tree = BVHTree.FromPolygons(v, f); rng = np.random.default_rng(3)
    d = norm(rng.normal(size=(rays, 3))); out = []
    for p in pieces:
        n = normals(p.v, p.f); a = np.zeros(len(p.v))
        for i, (x, m) in enumerate(zip(p.v, n)):
            o = Vector(x + m * .003); k = 0
            for r in d:
                w = r if r @ m > 0 else -r
                w = w + m * .3
                k += tree.ray_cast(o, Vector(w), reach)[0] is None
            a[i] = k / rays
        out.append(a)
    return out


def project(points, way, pieces, lift=0.0015):
    """Drops points onto the first surface met along `way`."""
    v, f, base = [], [], 0
    for p in pieces:
        v += [tuple(x) for x in p.v]; f += [[i + base for i in q] for q in p.f]; base += len(p.v)
    tree = BVHTree.FromPolygons(v, f); way = norm(np.asarray(way, float)); out = []
    for p in points:
        hit = tree.ray_cast(Vector(np.asarray(p) - way * 1.0), Vector(way), 2.0)
        out.append(np.array(hit[0]) - way * lift if hit[0] is not None else np.asarray(p))
    return np.array(out)


def iron(v, f, weight, times=30):
    """Laplacian smoothing, as strong as `weight` says at each point."""
    from scipy.sparse import coo_matrix
    a = np.array([x for q in f for x in q]); b = np.array([x for q in f for x in q[1:] + q[:1]]); n = len(v)
    m = coo_matrix((np.ones(len(a) * 2), (np.r_[a, b], np.r_[b, a])), (n, n)).tocsr(); m.data[:] = 1; d = np.maximum(np.asarray(m.sum(1)).ravel(), 1)[:, None]; w = np.clip(weight, 0, 1)[:, None] * .6; v = v.copy()
    for _ in range(times):
        v += (m @ v / d - v) * w
    return v


def grid(a, b, rows, cols, flip=False):
    """Faces of a rows by cols sheet."""
    f = [[i * cols + j, i * cols + j + 1, (i + 1) * cols + j + 1, (i + 1) * cols + j] for i in range(rows - 1) for j in range(cols - 1)]
    return [q[::-1] for q in f] if flip else f


def join(name, parts, mat, follow="body", keep=1.0):
    v, f, base = [], [], 0
    for a, b in parts:
        v.append(np.asarray(a)); f += [[i + base for i in q] for q in b]; base += len(a)
    return Piece(name, np.concatenate(v), f, mat, follow, None, keep)


def outward(piece, centre=None):
    """Turns the faces of a closed or tube-like piece so that they look away from its middle."""
    n = normals(piece.v, piece.f); c = piece.v.mean(0) if centre is None else centre
    if np.sum((piece.v - c) * n) < 0:
        piece.f = [q[::-1] for q in piece.f]
        if piece.uv is not None:
            piece.uv = [q[::-1] for q in piece.uv]
    return piece
