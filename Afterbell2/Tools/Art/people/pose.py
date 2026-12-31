"""Renders an exported figure in the game's own poses, to see how it bends. pose.py NAME.abm BONES.txt OUT.png TEXTURES [detail] [POSE,POSE...] [ANGLE,ANGLE...]

BONES.txt comes from the offline tool: tool_figures BONES.txt bones Ren"""
import bpy, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import cast, guardians, look, person, wardrobe
from PIL import Image


def read(path):
    d = open(path, "rb").read(); at = 4
    def take(kind, n):
        nonlocal at
        a = np.frombuffer(d, kind, n, at); at += a.nbytes; return a
    bones, lods = take("<u4", 2); frames = take("<f4", int(bones) * 12).reshape(-1, 4, 3); out = []
    for _ in range(lods):
        parts = []
        for _ in range(int(take("<u4", 1)[0])):
            n = int(take("<u4", 1)[0]); name = d[at:at + n].decode(); at += n; nv, ni = (int(x) for x in take("<u4", 2))
            parts.append((name, take("<f4", nv * 3).reshape(-1, 3), take("<f4", nv * 3).reshape(-1, 3), take("<f4", nv * 2).reshape(-1, 2), take("u1", nv), take("u1", nv * 4).reshape(-1, 4), take("u1", nv * 4).reshape(-1, 4), take("<u4", ni).reshape(-1, 3)))
        out.append(parts)
    return frames, out


def half(a, b):
    r = a.T @ b if False else np.linalg.inv(a) @ b
    from scipy.spatial.transform import Rotation as R
    return a @ R.from_rotvec(R.from_matrix(r).as_rotvec() * .5).as_matrix()


def halves(m):
    """The rules' HalfBones, for the pose the body was modelled in. Matrices hold x, y, z as columns."""
    at = lambda n: m[person.B[n]]; out = list(m[:15]); add = lambda a, n: out.append((at(n)[0], half(a, at(n)[1])))
    add(at("Pelvis")[1], "Chest"); add(at("Chest")[1], "Head")
    for s in "LR": add(at("Chest")[1], "Arm" + s)
    for s in "LR": add(at("Arm" + s)[1], "Fore" + s)
    for s in "LR":
        f = at("Fore" + s)[1]; y = f[:, 0] * (-1 if s == "R" else 1); add(np.stack([np.cross(y, f[:, 2]), y, f[:, 2]], 1), "Hand" + s)
    for s in "LR": add(at("Pelvis")[1], "Leg" + s)
    for s in "LR": add(at("Leg" + s)[1], "Shin" + s)
    for s in "LR": add(at("Shin" + s)[1], "Foot" + s)
    if len(m) > 15:
        few = 15 + len(person.MORE); out += m[15:few]; at = lambda n: out[person.B[n]]
        for k in "23":
            for s in "LR": add(at("Chest")[1], f"Arm{s}{k}")
            for s in "LR": add(at(f"Arm{s}{k}")[1], f"Fore{s}{k}")
            for s in "LR":
                f = at(f"Fore{s}{k}")[1]; y = f[:, 0] * (-1 if s == "R" else 1); add(np.stack([np.cross(y, f[:, 2]), y, f[:, 2]], 1), f"Hand{s}{k}")
        out += m[few:] + [m[1]] * (len(person.ALL) - len(out) - len(m[few:]))  # those that swing. Where the file has none of them, the chest stands in
    return out


def held(path):
    """What the figure holds: (frame it hangs from, colour, points, faces), written next to the bones."""
    out = []
    if os.path.exists(path):
        for line in open(path):
            w = line.split(); n, k = int(w[4]), int(w[5]); a = np.array(w[6:], float); out.append((int(w[0]), tuple(float(x) for x in w[1:4]), a[:n * 3].reshape(-1, 3), a[n * 3:].astype(int).reshape(k, 3)))
    return out


if __name__ == "__main__":
    abm, bones, out, tex = sys.argv[1:5]; detail = int(sys.argv[5]) if len(sys.argv) > 5 else 0; room = os.path.dirname(abm); look.scene(); frames, lods = read(abm)
    bind = halves([(f[0], f[1:].T) for f in frames]); mats = {}
    for name, *_ in lods[detail]:
        b = look.plain(name, (1, 1, 1)); n = b.node_tree; p = n.nodes["Principled BSDF"]; i = n.nodes.new("ShaderNodeTexImage")
        own = name.startswith(("Skin_", "Eye_"))
        if not own and wardrobe.FABRIC[name][0] == "Glow":
            p.inputs["Emission Color"].default_value = (*wardrobe.FABRIC[name][1], 1); p.inputs["Emission Strength"].default_value = wardrobe.FABRIC[name][2]; mats[name] = look.shaded(b); continue
        if not own:
            p.inputs["Metallic"].default_value = wardrobe.FABRIC[name][3]
        i.image = bpy.data.images.load(f"{room}/T_{name}_C.jpg" if own else f"{tex}/T_{wardrobe.FABRIC[name][0]}_C.jpg")
        x = n.nodes.new("ShaderNodeMix"); x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1; x.inputs[7].default_value = (*((1, 1, 1) if own else wardrobe.FABRIC[name][1]), 1)
        n.links.new(i.outputs[0], x.inputs[6]); n.links.new(x.outputs[2], p.inputs["Base Color"]); p.inputs["Roughness"].default_value = .6 if own else min(1, .5 * wardrobe.FABRIC[name][2]); mats[name] = look.shaded(b)
    shots, gear, only = [], held(bones + ".gear"), sys.argv[6].split(",") if len(sys.argv) > 6 and sys.argv[6] else None; big = len(bind) > 29; tones = {}; high = max(f[:, 2].max() for _, f, *_ in lods[detail]) / 100; views = ((35, 1.0), (215, 1.0)) if len(sys.argv) < 8 else tuple((float(a), 1.0) for a in sys.argv[7].split(","))
    for line in open(bones):
        word = line.split(); f = np.array(word[1:], float).reshape(-1, 4, 3); made = []; count = len(bind)
        if only and word[0] not in only:
            continue
        move = [(q[1:].T @ np.linalg.inv(b[1]), q[0] - q[1:].T @ np.linalg.inv(b[1]) @ b[0]) for q, b in zip(f[:count], bind)]; M = np.array([a for a, _ in move]); T = np.array([b for _, b in move])
        for name, v, nr, uv, sh, bi, bw, idx in lods[detail]:
            w = bw / 255.0; p = np.einsum("ij,ijk->ik", w, np.einsum("ijkl,il->ijk", M[bi], v) + T[bi]) * [.01, -.01, .01]
            made.append(look.mesh(name, p, idx.tolist(), mats[name], np.stack([uv[idx].reshape(-1, 2)[:, 0], 1 - uv[idx].reshape(-1, 2)[:, 1]], 1), shade=sh / 255))
        g = f[count]; a, b = g[0] - g[1] * 12, g[0] + g[1] * 95
        for at, colour, v, k in gear:
            q = f[at]; made.append(look.mesh("held", (q[0] + v @ q[1:]) * [.01, -.01, .01], k.tolist(), tones.setdefault(colour, look.plain(f"held{len(tones)}", colour, .45, .3)), smooth=False))
        if not os.path.exists(bones + ".gear"):  # nobody said what is held. An empty file means empty hands
            q = np.array([a + (g[2] * y + g[3] * z) for a in (a, b) for y, z in ((-1.3, -.4), (1.3, -.4), (1.3, .4), (-1.3, .4))]) * [.01, -.01, .01]
            made.append(look.mesh("blade", q, [[0, 1, 2, 3], [7, 6, 5, 4], [0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0]], mats[lods[detail][0][0]]))
        path = f"{out[:-4]}_{word[0]}.png"; near = [float(x) for x in os.environ.get("NEAR", "").split(",") if x]; look.shoot(path, views=views, at=tuple(near[:3]) if near else (0, 0, 1.05 if big else .92), dist=near[3] if near else 6.6 if big else 4.4, size=(1000, 1100) if only and len(only) == 1 else (560, 640) if big else (480, 640)); shots.append((path, made))
        for o in made: bpy.data.objects.remove(o)
    pics = [Image.open(p) for p, _ in shots]; per = min(len(shots), 2 if big else 3); w, h = pics[0].size; sheet = Image.new("RGB", (w * per, h * ((len(pics) + per - 1) // per)))
    for k, (p, (path, _)) in enumerate(zip(pics, shots)): sheet.paste(p.convert("RGB"), (k % per * w, k // per * h)); os.remove(path)
    sheet.save(out); print("saved", out, sheet.size)
