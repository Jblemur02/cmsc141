"""Renders an exported figure in the game's own poses, to see how it bends. pose.py NAME.abm BONES.txt OUT.png TEXTURES [detail]

BONES.txt comes from the offline tool: tool_figures BONES.txt bones Ren"""
import bpy, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import look, person, wardrobe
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
    at = lambda n: m[person.B[n]]; out = list(m); add = lambda a, n: out.append((at(n)[0], half(a, at(n)[1])))
    add(at("Pelvis")[1], "Chest"); add(at("Chest")[1], "Head")
    for s in "LR": add(at("Chest")[1], "Arm" + s)
    for s in "LR": add(at("Arm" + s)[1], "Fore" + s)
    for s in "LR":
        f = at("Fore" + s)[1]; y = f[:, 0] * (-1 if s == "R" else 1); add(np.stack([np.cross(y, f[:, 2]), y, f[:, 2]], 1), "Hand" + s)
    for s in "LR": add(at("Pelvis")[1], "Leg" + s)
    for s in "LR": add(at("Leg" + s)[1], "Shin" + s)
    for s in "LR": add(at("Shin" + s)[1], "Foot" + s)
    return out


if __name__ == "__main__":
    abm, bones, out, tex = sys.argv[1:5]; detail = int(sys.argv[5]) if len(sys.argv) > 5 else 0; room = os.path.dirname(abm); look.scene(); frames, lods = read(abm)
    bind = halves([(f[0], f[1:].T) for f in frames]); mats = {}
    for name, *_ in lods[detail]:
        b = look.plain(name, (1, 1, 1)); n = b.node_tree; p = n.nodes["Principled BSDF"]; i = n.nodes.new("ShaderNodeTexImage")
        own = name.startswith(("Skin_", "Eye_")); i.image = bpy.data.images.load(f"{room}/T_{name}_C.jpg" if own else f"{tex}/T_{wardrobe.FABRIC[name][0]}_C.jpg")
        x = n.nodes.new("ShaderNodeMix"); x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1; x.inputs[7].default_value = (*((1, 1, 1) if own else wardrobe.FABRIC[name][1]), 1)
        n.links.new(i.outputs[0], x.inputs[6]); n.links.new(x.outputs[2], p.inputs["Base Color"]); p.inputs["Roughness"].default_value = .6; mats[name] = b
    shots = []
    for line in open(bones):
        word = line.split(); f = np.array(word[1:], float).reshape(-1, 4, 3); made = []
        move = [(q[1:].T @ np.linalg.inv(b[1]), q[0] - q[1:].T @ np.linalg.inv(b[1]) @ b[0]) for q, b in zip(f[:29], bind)]; M = np.array([a for a, _ in move]); T = np.array([b for _, b in move])
        for name, v, nr, uv, sh, bi, bw, idx in lods[detail]:
            w = bw / 255.0; p = np.einsum("ij,ijk->ik", w, np.einsum("ijkl,il->ijk", M[bi], v) + T[bi]) * [.01, -.01, .01]
            made.append(look.mesh(name, p, idx.tolist(), mats[name], np.stack([uv[idx].reshape(-1, 2)[:, 0], 1 - uv[idx].reshape(-1, 2)[:, 1]], 1)))
        g = f[29]; a, b = g[0] - g[1] * 12, g[0] + g[1] * 95; q = np.array([a + (g[2] * y + g[3] * z) for a in (a, b) for y, z in ((-1.3, -.4), (1.3, -.4), (1.3, .4), (-1.3, .4))]) * [.01, -.01, .01]
        made.append(look.mesh("blade", q, [[0, 1, 2, 3], [7, 6, 5, 4], [0, 4, 5, 1], [1, 5, 6, 2], [2, 6, 7, 3], [3, 7, 4, 0]], mats[lods[detail][0][0]]))
        path = f"{out[:-4]}_{word[0]}.png"; look.shoot(path, views=((35, 1.0), (215, 1.0)), at=(0, 0, .92), dist=4.4, size=(480, 640)); shots.append((path, made))
        for o in made: bpy.data.objects.remove(o)
    pics = [Image.open(p) for p, _ in shots]; per = 3; w, h = pics[0].size; sheet = Image.new("RGB", (w * per, h * ((len(pics) + per - 1) // per)))
    for k, (p, (path, _)) in enumerate(zip(pics, shots)): sheet.paste(p.convert("RGB"), (k % per * w, k // per * h)); os.remove(path)
    sheet.save(out); print("saved", out, sheet.size)
