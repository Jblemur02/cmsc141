"""Quick picture of meshes: look.png with a front, side and back view."""
import bpy, math, numpy as np


def scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"; sc.cycles.samples = 20; sc.cycles.use_denoising = True; sc.cycles.device = "CPU"
    w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (.55, .6, .65, 1); w.node_tree.nodes["Background"].inputs[1].default_value = .7
    sc.view_settings.view_transform = "AgX"
    for loc, e, s in (((2.6, 1.8, 3.2), 160, 1.5), ((-2.5, -2.2, 3.0), 90, 1.5)):
        l = bpy.data.lights.new("a", "AREA"); l.energy = e; l.size = s; o = bpy.data.objects.new("a", l); sc.collection.objects.link(o)
        o.location = loc; d = np.array((0, 0, 1.0)) - np.array(loc); o.rotation_euler = __import__("mathutils").Vector(d).to_track_quat("-Z", "Y").to_euler()
    return sc


def plain(name, colour, rough=0.6, metal=0.0, two=True):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colour, 1); b.inputs["Roughness"].default_value = rough; b.inputs["Metallic"].default_value = metal
    return m


def mesh(name, v, faces, mat=None, uv=None, smooth=True, shade=None):
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(p) for p in v], [], [list(map(int, f)) for f in faces]); me.update()
    if smooth:
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o)
    if mat:
        me.materials.append(mat)
    if uv is not None:
        l = me.uv_layers.new(name="uv"); l.data.foreach_set("uv", np.asarray(uv, np.float32).reshape(-1))
    s = np.ones(len(me.vertices)) if shade is None else np.asarray(shade, float)
    me.color_attributes.new("shade", "FLOAT_COLOR", "POINT").data.foreach_set("color", np.stack([s, s, s, np.ones(len(s))], 1).astype(np.float32).ravel())
    return o


def shaded(material):
    """Multiplies the base colour by the shade stored in the points."""
    n = material.node_tree; p = n.nodes["Principled BSDF"]; a = n.nodes.new("ShaderNodeVertexColor"); a.layer_name = "shade"; x = n.nodes.new("ShaderNodeMix"); x.data_type = "RGBA"; x.blend_type = "MULTIPLY"; x.inputs[0].default_value = 1; x.clamp_result = False
    if p.inputs["Base Color"].links:
        n.links.new(p.inputs["Base Color"].links[0].from_socket, x.inputs[6])
    else:
        x.inputs[6].default_value = p.inputs["Base Color"].default_value
    n.links.new(a.outputs[0], x.inputs[7]); n.links.new(x.outputs[2], p.inputs["Base Color"]); return material


def shoot(path, views=((0, 1.0), (90, 1.0), (180, 1.0)), at=(0, 0, .93), dist=5.2, lens=80, size=(620, 1080)):
    from mathutils import Vector
    sc = bpy.context.scene; files = []
    cam = bpy.data.objects.new("c", bpy.data.cameras.new("c")); sc.collection.objects.link(cam); sc.camera = cam; cam.data.lens = lens
    sc.render.resolution_x, sc.render.resolution_y = size
    for i, (yaw, up) in enumerate(views):
        a = math.radians(yaw); p = Vector(at) + Vector((math.cos(a) * dist, math.sin(a) * dist, (up - 1.0) * dist))
        cam.location = p; cam.rotation_euler = (Vector(at) - p).to_track_quat("-Z", "Y").to_euler()
        sc.render.filepath = f"{path}.{i}.png"; bpy.ops.render.render(write_still=True); files.append(sc.render.filepath)
    from PIL import Image
    im = [Image.open(f).convert("RGB") for f in files]; out = Image.new("RGB", (sum(i.width for i in im), im[0].height)); x = 0
    for i in im:
        out.paste(i, (x, 0)); x += i.width
    out.save(path); [__import__("os").remove(f) for f in files]
