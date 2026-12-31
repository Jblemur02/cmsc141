"""Preview of one look with its real textures. show.py LOOK OUT.png TEXTURES"""
import bpy, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import cast, dress, guardians, look, person, skin, wardrobe

name, out, tex = sys.argv[1:4]; quick = "quick" in sys.argv; T = time.time()
sc = look.scene(); t, pieces, face, eye = cast.LOOKS[name][0](None); print("made", round(time.time() - T, 1), "s", flush=True)
room = os.path.dirname(out); face and skin.paint(t.h, f"{room}/{name}", **face, size=1024 if quick else 2048); eye and skin.eye_picture(f"{room}/{name}_eye.jpg", **eye)


def material(m):
    b = look.plain(m, (1, 1, 1)); n = b.node_tree; L = n.links.new; p = n.nodes["Principled BSDF"]
    def picture(path, colour):
        i = n.nodes.new("ShaderNodeTexImage"); i.image = bpy.data.images.load(path); i.image.colorspace_settings.name = "sRGB" if colour else "Non-Color"; return i
    if m in ("skin", "eye"):
        c = picture(f"{room}/{name}_C.jpg" if m == "skin" else f"{room}/{name}_eye.jpg", True); L(c.outputs[0], p.inputs["Base Color"]); p.inputs["Roughness"].default_value = .47 if m == "skin" else .08
        if m == "skin":
            k = picture(f"{room}/{name}_N.jpg", False); q = n.nodes.new("ShaderNodeNormalMap"); q.inputs[0].default_value = .5; L(k.outputs[0], q.inputs[1]); L(q.outputs[0], p.inputs["Normal"]); p.inputs["Subsurface Weight"].default_value = .12; p.inputs["Subsurface Radius"].default_value = (.01, .004, .002)
        return b
    s, tint, rough, metal, _ = wardrobe.FABRIC[m]
    if s == "Glow":
        p.inputs["Emission Color"].default_value = (*tint, 1); p.inputs["Emission Strength"].default_value = rough; return b
    c, k, r = (picture(f"{tex}/T_{s}_{x}.jpg", x == "C") for x in "CNM"); x = n.nodes.new("ShaderNodeMix"); x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1; x.clamp_result = False
    L(c.outputs[0], x.inputs[6]); x.inputs[7].default_value = (*tint, 1); L(x.outputs[2], p.inputs["Base Color"]); q = n.nodes.new("ShaderNodeNormalMap"); q.inputs[0].default_value = .6; L(k.outputs[0], q.inputs[1]); L(q.outputs[0], p.inputs["Normal"])
    p.inputs["Metallic"].default_value = metal; p.inputs["Roughness"].default_value = min(1, (.8 if s == "Cloth" else .5) * rough); return b


mats = {}; pieces = [p for p in pieces if not getattr(p, "after", 0)]
for p in pieces:
    m = mats.setdefault(p.mat, None) or look.shaded(material(p.mat)); mats[p.mat] = m
    uv = p.uv if p.uv is not None else person.box_uv(p, getattr(p, "grain", 5.0)); look.mesh(p.name, p.v, p.f, m, np.concatenate([np.asarray(q) for q in uv]), shade=getattr(p, "tone", None))
for o in t.colliders:
    o.hide_render = True
print("triangles", sum(len(q) - 2 for p in pieces for q in p.f), flush=True); top = t.h.size
big = getattr(t, "more", None); top = max(p.v[:, 2].max() for p in pieces) * .92 if big else top; at = (0, 0, top * (.54 if big else .515)); views = [(25, 1.0), (180, 1.0), (285, 1.0)]
if "back" in sys.argv:
    views = [(205, 1.0), (90, 1.0), (330, 1.15)]
if "head" not in sys.argv:
    look.shoot(out, views=views, at=at, dist=top * (3.3 if big else 2.65), size=(760, 1000) if big else (620, 1080))
look.shoot(out.replace(".png", "_head.png"), views=((18, 1.0), (75, 1.0)), at=(.03, 0, t.h.head["head"][2] + .055), dist=2.2 if big else 1.5, lens=100, size=(760, 760))
print("done", round(time.time() - T, 1), "s")
