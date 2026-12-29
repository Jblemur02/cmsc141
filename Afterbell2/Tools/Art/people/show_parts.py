"""Preview materials made from the same texture sets the game uses."""
import bpy
import cast, look, wardrobe


def material(m, tex):
    b = look.plain(m, (1, 1, 1)); n = b.node_tree; L = n.links.new; p = n.nodes["Principled BSDF"]; s, tint, rough, metal, _ = wardrobe.FABRIC[m]
    if s == "Glow":
        p.inputs["Emission Color"].default_value = (*tint, 1); p.inputs["Emission Strength"].default_value = rough; return b
    def picture(k):
        i = n.nodes.new("ShaderNodeTexImage"); i.image = bpy.data.images.load(f"{tex}/T_{s}_{k}.jpg"); i.image.colorspace_settings.name = "sRGB" if k == "C" else "Non-Color"; return i
    c, k, r = map(picture, "CNM"); x = n.nodes.new("ShaderNodeMix"); x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1; x.clamp_result = False; x.inputs[7].default_value = (*tint, 1)
    L(c.outputs[0], x.inputs[6]); L(x.outputs[2], p.inputs["Base Color"]); q = n.nodes.new("ShaderNodeNormalMap"); q.inputs[0].default_value = .7; L(k.outputs[0], q.inputs[1]); L(q.outputs[0], p.inputs["Normal"]); g = n.nodes.new("ShaderNodeSeparateColor"); L(r.outputs[0], g.inputs[0])
    h = n.nodes.new("ShaderNodeMath"); h.operation = "MULTIPLY"; h.inputs[1].default_value = rough; h.use_clamp = True; L(g.outputs[1], h.inputs[0]); L(h.outputs[0], p.inputs["Roughness"]); p.inputs["Metallic"].default_value = metal; return b
