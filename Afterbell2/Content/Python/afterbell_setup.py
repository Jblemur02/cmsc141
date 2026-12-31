"""Builds every Unreal asset and the World Partition map from the project's own source.

Run through Scripts/Setup.ps1, or in the editor's Python console:
    import afterbell_setup; afterbell_setup.main()
    afterbell_setup.main(True)      places every world square again, hand-placed actors stay
"""
import json
import os
import traceback

import unreal

ROOT = "/Game/Afterbell"
BAKED = ROOT + "/Baked"
MATERIALS = ROOT + "/Materials"
TEXTURES = BAKED + "/Textures"
SOUNDS = BAKED + "/Sounds"
LAYERS = ROOT + "/Data/Layers"
MAP = ROOT + "/Maps/Afterbell"
SETS = ["Bark", "Blanket", "Blocks", "BlocksDark", "BlocksMoss", "Bronze", "Cloth", "Dun", "Earth", "Grass", "Hair", "Hide", "Lynx", "Paper", "Plain", "Plaster", "Ram", "Rock", "Rope", "Sand", "Slabs", "Snow", "Stag", "Stripes", "Tile", "Timber", "TimberRed", "Wolf"]
CARDS = ["Leaves", "Needles", "Weeds"]
WEATHER = MATERIALS + "/MPC_Weather"

lib = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
bake = unreal.AbBakeLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def say(text):
    unreal.log("Afterbell setup: " + text)


def content(*parts):
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), *parts)


def load(path):
    return unreal.load_asset(path) if assets.does_asset_exist(path) else None


def make(path, cls, factory):
    """Finds or creates an asset. Returns the asset and whether it is new."""
    old = load(path)
    if old:
        return old, False
    folder, name = path.rsplit("/", 1)
    new = tools.create_asset(name, folder, cls, factory)
    if not new:
        raise RuntimeError("Could not create " + path)
    return new, True


def fetch(files, folder):
    """Imports loose files without any dialog. `files` maps asset names to paths."""
    tasks = []
    for name, path in files.items():
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    missing = [name for name in files if not assets.does_asset_exist(folder + "/" + name)]
    if missing:
        raise RuntimeError("Import failed for " + ", ".join(missing[:8]))


# ---- Textures and materials ----

def textures():
    files = {"T_%s_%s" % (name, kind): name + "_" + kind + ".jpg" for name in SETS for kind in "CNM"}
    files.update({"T_%s_C" % name: name + "_C.png" for name in CARDS})
    files.update({"T_Water_N": "Water_N.png", "T_Swirl_D": "Swirl_D.png", "T_Noise_D": "Noise_D.png"})
    fetch({name: content("Afterbell", "Import", "T_" + end) for name, end in files.items()}, TEXTURES)
    for name in files:
        texture = load(TEXTURES + "/" + name)
        kind = name[-1]
        card = name[2:-2] in CARDS
        texture.set_editor_property("srgb", kind == "C")
        texture.set_editor_property("compression_settings", {"C": unreal.TextureCompressionSettings.TC_DEFAULT, "N": unreal.TextureCompressionSettings.TC_NORMALMAP}.get(kind, unreal.TextureCompressionSettings.TC_MASKS))
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if kind == "N" else unreal.TextureGroup.TEXTUREGROUP_WORLD)
        if card:
            # Keeps thin leaves from vanishing with distance.
            texture.set_editor_property("do_scale_mips_for_alpha_coverage", True)
            texture.set_editor_property("alpha_coverage_thresholds", unreal.Vector4(0.0, 0.0, 0.0, 0.5))


def weather():
    """Values that the stage changes while playing and every surface reads: rain, wetness, wind and the sky's colours."""
    book, _ = make(WEATHER, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    scalars, vectors = [], []
    for name, value in (("Wet", 0.9), ("Puddle", 0.7), ("Rain", 1.0), ("Wind", 0.5)):
        row = unreal.CollectionScalarParameter()
        row.set_editor_property("parameter_name", name)
        row.set_editor_property("default_value", value)
        scalars.append(row)
    for name, value in (("SkyTop", (0.44, 0.50, 0.53)), ("SkyLow", (0.62, 0.68, 0.70)), ("SkyGlow", (0.10, 0.10, 0.09)), ("SunWay", (0.5, 0.5, 0.7))):
        row = unreal.CollectionVectorParameter()
        row.set_editor_property("parameter_name", name)
        row.set_editor_property("default_value", unreal.LinearColor(value[0], value[1], value[2], 1.0))
        vectors.append(row)
    if not book.get_scalar_parameter_names():
        book.set_editor_property("scalar_parameters", scalars)
        book.set_editor_property("vector_parameters", vectors)
    return book


class Graph:
    """A small helper that keeps material code readable."""

    def __init__(self, name, blend=unreal.BlendMode.BLEND_OPAQUE, lit=True, two_sided=False):
        self.material, _ = make(MATERIALS + "/" + name, unreal.Material, unreal.MaterialFactoryNew())
        lib.delete_all_material_expressions(self.material)
        self.material.set_editor_property("blend_mode", blend)
        self.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT if lit else unreal.MaterialShadingModel.MSM_UNLIT)
        self.material.set_editor_property("two_sided", two_sided)
        self.x = -200
        self.y = 0

    def node(self, cls, **values):
        self.y += 140
        if self.y > 1400:
            self.y, self.x = 0, self.x - 260
        made = lib.create_material_expression(self.material, cls, self.x, self.y)
        for key, value in values.items():
            made.set_editor_property(key, value)
        return made

    def join(self, source, target, pin):
        node, output = source if isinstance(source, tuple) else (source, "")
        if not lib.connect_material_expressions(node, output, target, pin):
            raise RuntimeError("%s: cannot connect pin '%s' to '%s'" % (self.material.get_name(), output, pin))

    def scalar(self, name, value, slot=None):
        node = self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)
        if slot is not None:
            node.set_editor_property("use_custom_primitive_data", True)
            node.set_editor_property("primitive_data_index", slot)
        return node

    def colour(self, name, value):
        return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*value))

    def kind(self, asset):
        kinds = {"N": unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL, "C": unreal.MaterialSamplerType.SAMPLERTYPE_COLOR}
        return kinds.get(asset[-1], unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    def texture(self, name, asset, uv=None):
        node = self.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=name, texture=load(TEXTURES + "/" + asset), sampler_type=self.kind(asset),
                         sampler_source=unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
        if uv is not None:
            self.join(uv, node, "")  # texture coordinates are the first input
        return node

    def picture(self, asset):
        """A whole texture for a code node, which samples it itself."""
        return self.node(unreal.MaterialExpressionTextureObjectParameter, parameter_name=asset, texture=load(TEXTURES + "/" + asset), sampler_type=self.kind(asset))

    def weather(self, name):
        return self.node(unreal.MaterialExpressionCollectionParameter, collection=load(WEATHER), parameter_name=name)

    def place(self):
        """The point's place in the world as plain floats."""
        where = self.node(unreal.MaterialExpressionTruncateLWC)
        self.join(self.node(unreal.MaterialExpressionWorldPosition), where, "")
        return where

    def code(self, text, inputs, width=1, more=None):
        """A named HLSL node. `inputs` maps names to source nodes, `more` maps extra outputs to their widths."""
        kinds = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 2: unreal.CustomMaterialOutputType.CMOT_FLOAT2, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3}
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        extra = []
        for name, wide in (more or {}).items():
            pin = unreal.CustomOutput()
            pin.set_editor_property("output_name", name)
            pin.set_editor_property("output_type", kinds[wide])
            extra.append(pin)
        node = self.node(unreal.MaterialExpressionCustom, code=text, output_type=kinds[width], inputs=pins, additional_outputs=extra)
        for name, source in inputs.items():
            self.join(source, node, name)
        return node

    def out(self, source, prop):
        node, output = source if isinstance(source, tuple) else (source, "")
        if not lib.connect_material_property(node, output, prop):
            raise RuntimeError("%s: cannot connect an output" % self.material.get_name())

    def done(self, *usages):
        for usage in usages:
            lib.set_material_usage(self.material, usage)
        lib.recompile_material(self.material)
        return self.material


P = unreal.MaterialProperty
U = unreal.MaterialUsage
# Rain darkens what it can soak into, and gloss follows. `Up` is the upward part of the surface's own direction.
SOAK = """float Up = saturate(N.z * 1.2 + 0.35);
float W = saturate(Wet * Up * Soak);
float Pool = Puddle * saturate((N.z - 0.93) * 30.0) * saturate((Patch.r * 1.9 - 0.70 - M.b) * 9.0) * Soak;
float3 Base = C * Tint.rgb * lerp(0.88, 1.12, Luck) * lerp(0.55, 1.0, M.r) * lerp(0.30, 1.0, Shade);
Rough = saturate(lerp(M.g * RoughBy, M.g * RoughBy * 0.42, W));
Rough = lerp(Rough, 0.04, Pool);
Bump = normalize(lerp(T, float3(0, 0, 1), Pool * 0.97));
return saturate(Base * lerp(1.0, 0.46, max(W, Pool)));"""
# Fades a figure in and out with a fine dot pattern. It works with Nanite, shadows and every quality level.
DITHER = """float2 Spot = Parameters.SvPosition.xy + 5.588238 * View.StateFrameIndexMod8;
float Noise = frac(52.9829189 * frac(dot(Spot, float2(0.06711056, 0.00583715))));
return (Fade > 0.995 || Fade > Noise) ? 1.0 : 0.0;"""


def master(name, two_sided, body):
    g = Graph(name, unreal.BlendMode.BLEND_MASKED if body else unreal.BlendMode.BLEND_OPAQUE, True, two_sided)
    place = g.place()
    patch = g.texture("Patches", "T_Noise_D", g.code("return Here.xy / 2600.0;", {"Here": place}, 2))
    luck = g.scalar("Luck", 0.5) if body else g.node(unreal.MaterialExpressionPerInstanceRandom)
    out = g.code(SOAK, {
        "C": g.texture("Colour", "T_Plain_C"), "T": g.texture("Normal", "T_Plain_N"), "M": g.texture("Masks", "T_Plain_M"), "Tint": g.colour("Tint", (1.0, 1.0, 1.0, 1.0)),
        "RoughBy": g.scalar("Roughness", 1.0), "Soak": g.scalar("Soak", 0.6 if body else 1.0), "N": g.node(unreal.MaterialExpressionVertexNormalWS), "Patch": patch, "Luck": luck,
        "Shade": (g.node(unreal.MaterialExpressionVertexColor), "R") if body else g.node(unreal.MaterialExpressionConstant, r=1.0),
        "Wet": g.weather("Wet"), "Puddle": g.weather("Puddle")}, 3, {"Rough": 1, "Bump": 3})
    g.out(out, P.MP_BASE_COLOR)
    g.out((out, "Rough"), P.MP_ROUGHNESS)
    g.out((out, "Bump"), P.MP_NORMAL)
    g.out(g.scalar("Metal", 0.0), P.MP_METALLIC)
    if body:
        g.out(g.code(DITHER, {"Fade": g.scalar("Fade", 1.0, 0)}), P.MP_OPACITY_MASK)
        g.material.set_editor_property("opacity_mask_clip_value", 0.5)
        return g.done(U.MATUSAGE_STATIC_MESH, U.MATUSAGE_SKELETAL_MESH)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_NANITE, U.MATUSAGE_STATIC_MESH)


def glowing(name, body):
    """Lit paper, embers and spirit light. Paper is brightest where you look straight through it at the flame."""
    g = Graph(name, unreal.BlendMode.BLEND_MASKED if body else unreal.BlendMode.BLEND_OPAQUE, True, False)
    picture, tint, glow = g.texture("Colour", "T_Plain_C"), g.colour("Tint", (1.0, 0.2, 0.1, 1.0)), g.scalar("Glow", 3.0)
    rim = g.node(unreal.MaterialExpressionFresnel, exponent=1.6, base_reflect_fraction=0.0)
    g.out(g.code("return saturate(C * Tint.rgb * 0.5);", {"C": picture, "Tint": tint}, 3), P.MP_BASE_COLOR)
    g.out(g.scalar("Roughness", 0.6), P.MP_ROUGHNESS)
    g.out(g.code("return C * C * Tint.rgb * Glow * lerp(1.5, 0.35, saturate(Rim));", {"C": picture, "Tint": tint, "Glow": glow, "Rim": rim}, 3), P.MP_EMISSIVE_COLOR)
    if body:
        g.out(g.code(DITHER, {"Fade": g.scalar("Fade", 1.0, 0)}), P.MP_OPACITY_MASK)
        g.material.set_editor_property("opacity_mask_clip_value", 0.5)
        return g.done(U.MATUSAGE_STATIC_MESH, U.MATUSAGE_SKELETAL_MESH)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_NANITE, U.MATUSAGE_STATIC_MESH)


def cards():
    """Leaves, needles and weeds: cut-out pictures that let light through and move in the wind."""
    g = Graph("M_KitCard", unreal.BlendMode.BLEND_MASKED, True, True)
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    g.material.set_editor_property("opacity_mask_clip_value", 0.4)
    picture, tint = g.texture("Colour", "T_Leaves_C"), g.colour("Tint", (1.0, 1.0, 1.0, 1.0))
    wet, luck = g.weather("Wet"), g.node(unreal.MaterialExpressionPerInstanceRandom)
    # Cards that stand on the ground are dark at the root, where little light reaches.
    base = g.code("return C * Tint.rgb * lerp(0.72, 1.12, Luck) * lerp(1.0, 0.62, Wet) * lerp(1.0, lerp(1.0, 0.38, saturate(UV.y * UV.y * 1.15)), Root);", {"C": picture, "Tint": tint, "Wet": wet, "Luck": luck, "Root": g.scalar("Root", 0.0), "UV": g.node(unreal.MaterialExpressionTextureCoordinate)}, 3)
    g.out(base, P.MP_BASE_COLOR)
    g.out(g.code("return Base * 0.30;", {"Base": base}, 3), P.MP_SUBSURFACE_COLOR)
    g.out((picture, "A"), P.MP_OPACITY_MASK)
    # The engine turns a card's shading round when it is seen from behind. Turn it back, so that both sides sit in the same light.
    g.out(g.code("return float3(0, 0, Side);", {"Side": g.node(unreal.MaterialExpressionTwoSidedSign)}, 3), P.MP_NORMAL)
    g.out(g.code("return lerp(0.75, 0.36, Wet);", {"Wet": wet}), P.MP_ROUGHNESS)
    g.out(g.code("float S = Time * 1.7 + Here.x * 0.011 + Here.y * 0.007; float K = Sway * Wind * saturate(1.0 - UV.y); return float3(sin(S) + 0.5 * sin(S * 2.3 + 1.0), cos(S * 0.8), -0.25) * K;",
                 {"Time": g.node(unreal.MaterialExpressionTime), "Here": g.place(), "Sway": g.scalar("Sway", 4.0), "Wind": g.weather("Wind"), "UV": g.node(unreal.MaterialExpressionTextureCoordinate)}, 3), P.MP_WORLD_POSITION_OFFSET)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_NANITE, U.MATUSAGE_STATIC_MESH)


def flames():
    """Fire drawn on crossed cards: tongues of noise that rise, thin out and break off."""
    g = Graph("M_KitFlame", unreal.BlendMode.BLEND_MASKED, False, True)
    g.material.set_editor_property("opacity_mask_clip_value", 0.5)
    out = g.code("""float2 Q = Here.xy / 53.0;
float Seed = frac(sin(dot(floor(Origin.xy), float2(12.9898, 78.233))) * 43758.5453) * 17.0;
float Up = 1.0 - UV.y;
float A = Texture2DSampleLevel(Noise, NoiseSampler, float2(UV.x * 0.20 + Seed + Q.x * 0.02, UV.y * 0.16 + Time * 0.42), 2).g;
float B = Texture2DSampleLevel(Noise, NoiseSampler, float2(UV.x * 0.42 - Seed, UV.y * 0.34 + Time * 0.83), 1.5).b;
float X = (UV.x - 0.5) * 2.0 + (A - 0.5) * 1.5 * Up;
float Wide = 0.66 * sqrt(saturate(Up * 7.0)) * pow(saturate(1.0 - Up), 0.75);
float Body = Wide - abs(X) - (B - 0.25) * 0.75 * Up;
Cut = saturate(0.5 + Body * 7.0);
float Heat = saturate(Body * 2.6);
return lerp(Tint.rgb * float3(1.0, 0.75, 0.6), Tint.rgb + 0.45, Heat * Heat) * Glow * lerp(0.35, 1.0, Heat);""",
                 {"UV": g.node(unreal.MaterialExpressionTextureCoordinate), "Here": g.place(), "Origin": g.node(unreal.MaterialExpressionObjectPositionWS), "Noise": g.picture("T_Noise_D"),
                  "Time": g.node(unreal.MaterialExpressionTime), "Tint": g.colour("Tint", (1.0, 0.26, 0.03, 1.0)), "Glow": g.scalar("Glow", 9.0)}, 3, {"Cut": 1})
    g.out(out, P.MP_EMISSIVE_COLOR)
    g.out((out, "Cut"), P.MP_OPACITY_MASK)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_NANITE, U.MATUSAGE_STATIC_MESH)


# Rings that spread where drops land. Metres in, a small slope out.
RIPPLE = """struct FRipple { float2 At(float2 P, float T)
{
  float2 Sum = 0;
  for (int I = 0; I < 3; ++I)
  {
    float2 Q = P * (2.1 + I * 1.1) + I * 17.31, Cell = floor(Q), F = frac(Q) - 0.5;
    float3 H = frac(sin(float3(dot(Cell, float2(127.1, 311.7)), dot(Cell, float2(269.5, 183.3)), dot(Cell, float2(419.2, 371.9)))) * 43758.5453);
    float Age = frac(T * 1.1 + H.x);
    float2 O = F - (H.yz - 0.5) * 0.5;
    float D = max(length(O), 0.001), Far = D - Age * 0.42;
    Sum += O / D * sin(Far * 62.0) * smoothstep(0.07, 0.0, abs(Far)) * (1.0 - Age);
  }
  return Sum;
} }; FRipple Ripples;
"""


def water():
    g = Graph("M_Water")
    base = g.colour("Colour", (0.02, 0.06, 0.07, 1.0))
    uv = g.node(unreal.MaterialExpressionTextureCoordinate)
    clock = g.node(unreal.MaterialExpressionTime)
    one = g.code("return UV + Time * float2(0.021, 0.013);", {"UV": uv, "Time": clock}, 2)
    two = g.code("return UV * 0.63 + Time * float2(-0.014, 0.019);", {"UV": uv, "Time": clock}, 2)
    a, b = g.texture("Normal", "T_Water_N", one), g.texture("NormalSlow", "T_Water_N", two)
    g.out(g.code(RIPPLE + "float Near = saturate(1.0 - Depth / 4000.0); float2 R = Near > 0.0 ? Ripples.At(UV * 9.0, Time) * Rain * Near * 0.35 : 0.0; return normalize(float3((A.xy + B.xy) * 0.5 + R, A.z + B.z));",
                 {"A": a, "B": b, "UV": uv, "Time": clock, "Rain": g.weather("Rain"), "Depth": g.node(unreal.MaterialExpressionPixelDepth)}, 3), P.MP_NORMAL)
    g.out(g.code("return Base.rgb;", {"Base": base}, 3), P.MP_BASE_COLOR)
    g.out(g.scalar("Roughness", 0.06), P.MP_ROUGHNESS)
    g.out(g.scalar("Specular", 0.6), P.MP_SPECULAR)
    # The tide. Keep this in step with World::TideShare: the harbor south of x = -1000 m, the salt pans east of y = 5000 m and north of x = 850 m.
    where = g.node(unreal.MaterialExpressionTruncateLWC)
    g.join(g.node(unreal.MaterialExpressionWorldPosition), where, "")
    g.out(g.code("return float3(0, 0, Tide * max(saturate((-100000.0 - Here.x) / 10000.0), saturate((Here.y - 500000.0) / 10000.0) * saturate((Here.x - 85000.0) / 10000.0)));",
                 {"Tide": g.scalar("Tide", 0.0, 0), "Here": where}, 3), P.MP_WORLD_POSITION_OFFSET)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_STATIC_MESH)


def lava():
    g = Graph("M_Lava", two_sided=True)
    base = g.colour("Colour", (1.0, 0.18, 0.02, 1.0))
    uv = g.node(unreal.MaterialExpressionTextureCoordinate)
    clock = g.node(unreal.MaterialExpressionTime)
    detail = g.texture("Detail", "T_Swirl_D", g.code("return UV + Time * float2(0.012, 0.03);", {"UV": uv, "Time": clock}, 2))
    g.out(g.code("return Base * D.b * 0.2;", {"Base": base, "D": detail}, 3), P.MP_BASE_COLOR)
    g.out(g.scalar("Roughness", 0.7), P.MP_ROUGHNESS)
    g.out(g.code("return Base * Glow * pow(saturate(D.r * 1.3), 2.2);", {"Base": base, "Glow": g.scalar("Glow", 12.0), "D": detail}, 3), P.MP_EMISSIVE_COLOR)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_STATIC_MESH)


# The ground. Weights come with the vertices: red paving, green grass, blue rock, alpha snow, and what is left is earth.
LAND = RIPPLE + """float2 Metres = UV * 5.0;
float3 V = normalize(Toward);
float4 Far = Texture2DSample(Noise, SHARED, Metres / 61.0);
float4 Mid = Texture2DSample(Noise, SHARED, Metres / 13.0 + 0.37);
// Taken from above, this noise would run down a rock wall in stripes. There it is taken from the side.
float3 G = normalize(Normal);
float Wall = saturate((0.86 - G.z) * 5.0);
float4 Fold = 0.5;
BRANCH if (Wall > 0.0)
{
  float2 Qx = float2(Here.y, -Here.z) / 100.0, Qy = float2(Here.x, -Here.z) / 100.0;
  float Turned = saturate((abs(G.x) - abs(G.y)) * 4.0 + 0.5);
  Far = lerp(Far, lerp(Texture2DSample(Noise, SHARED, Qy / 61.0), Texture2DSample(Noise, SHARED, Qx / 61.0), Turned), Wall);
  Mid = lerp(Mid, lerp(Texture2DSample(Noise, SHARED, Qy / 13.0), Texture2DSample(Noise, SHARED, Qx / 13.0), Turned), Wall);
  // Slow bends for the layers of the rock.
  Fold = lerp(Texture2DSampleLevel(Noise, SHARED, Qy / 370.0, 4.0), Texture2DSampleLevel(Noise, SHARED, Qx / 370.0, 4.0), Turned);
}
float3 Weights = pow(max(Colour.rgb, 0.0), 2.2);
// The vertices stand two metres apart. Noise frays the borders between them.
float Fray = Mid.r * 0.45 + Mid.g * 0.25 + Far.b * 0.30 - 0.5;
float Paved = Weights.r, Grass = saturate((Colour.g - 0.5 + Fray * 0.9) * 2.6 + 0.5), Rock = saturate((Colour.b - 0.5 - Fray * 0.9) * 3.0 + 0.5), Snow = saturate((Share - 0.5 + Fray * 0.9) * 4.0 + 0.5);
Grass *= 1.0 - Paved;
float Coast = saturate((170.0 - Here.z) / 60.0) * (1.0 - Paved);
float Crater = length(Here.xy / 100.0 - float2(380.0, -1260.0)), Ash = saturate((520.0 - Crater) / 130.0);
// The same ash falls thinner on the hills around. Bare green there would turn yellow in the orange light of the Ash Steps.
float Dust = saturate((1120.0 - Crater) / 420.0) * 0.8;
// Beyond the strait the same pictures carry other ground, by place: red desert, black quarry, mud under the reeds, and salt where there would be snow.
// The shapes follow FarLand.cpp, which also gives the vertices their weights.
float2 Spot = Here.xy / 100.0;
float Beyond = saturate((Spot.y - 2255.0) / 20.0), South = Beyond * saturate((-545.0 - Spot.x) / 70.0 + Far.r - 0.5), March = saturate((Spot.y - 4068.0) / 60.0 + Far.g - 0.5);
float Red = South * (1.0 - March), Black = South * March;
float Reed = Beyond * saturate((Spot.x + 560.0) / 40.0) * saturate((740.0 - Spot.x) / 60.0) * saturate((3230.0 - Spot.y) / 60.0) * saturate((900.0 - Here.z) / 400.0);
float Dune = Red * saturate((470.0 - length((Spot - float2(-1600.0, 2780.0)) * float2(0.9, 0.8))) / 60.0), Strand = Beyond * saturate((560.0 - length(Spot - float2(150.0, 5450.0))) / 40.0) * saturate((3060.0 - Here.z) / 40.0);
float3 One = 1.0, Soil = lerp(lerp(lerp(One, float3(2.1, 1.30, 0.85), Red), float3(0.55, 0.52, 0.52), Black), float3(0.60, 0.64, 0.66), Reed), Cliff = lerp(lerp(One, float3(1.60, 0.82, 0.50), Red), float3(0.40, 0.38, 0.38), Black), Beach = lerp(One, float3(0.34, 0.33, 0.33), Black);
// Whatever the vertices say, a wall is bare rock: earth and grass would smear on it.
float Sheer = saturate((0.62 - G.z) * 6.0) * (1.0 - Paved);
Rock = max(Rock, Sheer); Grass *= 1.0 - Sheer; Snow *= 1.0 - Sheer;
// Rock lies in beds: a face, a ledge on top of it, and the shadow where the next bed rises. Broad beds show from afar, thin ones from near.
float Climb = (Here.z + Here.x * 0.07 - Here.y * 0.05) / 100.0 + (Fold.r - 0.5) * 13.0 + (Far.r - 0.5) * 3.4 + (Mid.g - 0.5) * 0.9, Fine = saturate(1.5 - Depth / 24000.0);
float2 Bed = float2(Climb / 17.0 + 0.42 * sin(Climb * 0.13), Climb / 3.1 + Fold.g * 2.0), Lies = frac(Bed), Part = float2(1.0, Fine) * Wall * Rock * (1.0 - 0.7 * Black);
float2 Shelf = smoothstep(float2(0.70, 0.66), float2(0.82, 0.86), Lies) * Part, Foot = (1.0 - smoothstep(float2(0.0, 0.0), float2(0.16, 0.22), Lies)) * Part;
float2 Tone = frac(sin(floor(Bed) * float2(12.9898, 78.233)) * 43758.5453);
float Beds = lerp(1.0, lerp(0.80, 1.20, Tone.x) * lerp(1.0, lerp(0.88, 1.12, Tone.y), Fine), Part.x) * (1.0 - 0.42 * Foot.x) * (1.0 - 0.30 * Foot.y) * (1.0 + 0.22 * Shelf.x);
// Snow stays on the ledges of the high mountains, and grass on those of the low ones.
float Cold = saturate((Here.z / 100.0 - 240.0 - (Far.b - 0.5) * 60.0) / 14.0) * (1.0 - Beyond) * (1.0 - Ash);
float Held = max(Shelf.x, Shelf.y * 0.45) * saturate(Fold.b * 1.8 + Tone.x * 1.1 - 1.0 + (Far.g - 0.5) * 1.6 + (Mid.r - 0.5) * 0.8) * saturate((G.z - 0.08) * 6.0);
float White = Cold * saturate(Held * 1.7 - 0.25), Green = (1.0 - Cold) * (1.0 - Red) * (1.0 - Black) * (1.0 - Ash) * saturate(Held * 1.5 - 0.3) * saturate(Far.g * 3.0 - 0.9);
Snow = max(Snow, White); Grass = max(Grass, Green); Rock *= 1.0 - max(White, Green);
Coast = max(Coast * (1.0 - Reed) * (1.0 - Beyond * Snow), max(Dune, Strand) * (1.0 - Grass) * (1.0 - Paved));
float2 A = Metres / 6.0;
float Close = saturate(1.0 - Depth / 2600.0);
BRANCH if (Paved > 0.3 && Close > 0.0)
{
  // Sinks the joints and broken edges between the stones.
  float2 Step = V.xy / max(V.z, 0.22) * (0.011 * Close / 12.0);
  float Level = 1.0;
  float2 Dx = ddx(A), Dy = ddy(A);
  [loop] for (int I = 0; I < 12; ++I)
  {
    if (Level <= SlabsM.SampleGrad(SHARED, A, Dx, Dy).b) { break; }
    Level -= 1.0 / 12.0; A -= Step;
  }
}
float3 C1 = Texture2DSample(SlabsC, SHARED, A).rgb, M1 = Texture2DSample(SlabsM, SHARED, A).rgb; float2 N1 = UnpackNormalMap(Texture2DSample(SlabsN, SHARED, A)).xy;
float2 E = Metres / 4.0;
float3 C2 = Texture2DSample(EarthC, SHARED, E).rgb, M2 = Texture2DSample(EarthM, SHARED, E).rgb; float2 N2 = UnpackNormalMap(Texture2DSample(EarthN, SHARED, E)).xy;
C2 *= Soil;
float3 C3 = Texture2DSample(GrassC, SHARED, E * 1.03).rgb * float3(1.18, 1.30, 1.05), M3 = Texture2DSample(GrassM, SHARED, E * 1.03).rgb; float2 N3 = UnpackNormalMap(Texture2DSample(GrassN, SHARED, E * 1.03)).xy;
float3 C5 = Texture2DSample(SnowC, SHARED, E).rgb, M5 = Texture2DSample(SnowM, SHARED, E).rgb; float2 N5 = UnpackNormalMap(Texture2DSample(SnowN, SHARED, E)).xy;
C5 *= lerp(One, float3(0.94, 0.88, 0.80), Beyond);
float3 C6 = Texture2DSample(SandC, SHARED, E).rgb, M6 = Texture2DSample(SandM, SHARED, E).rgb; float2 N6 = UnpackNormalMap(Texture2DSample(SandN, SHARED, E)).xy;
C6 *= Beach;
// Rock faces are painted from the side as well, so cliffs do not smear.
float3 Face = pow(abs(G), 4.0); Face /= Face.x + Face.y + Face.z;
float2 Px = float2(Here.y, -Here.z) / 800.0, Py = float2(Here.x, -Here.z) / 800.0, Pz = Metres / 8.0;
float3 C4 = Texture2DSample(RockC, SHARED, Px).rgb * Face.x + Texture2DSample(RockC, SHARED, Py).rgb * Face.y + Texture2DSample(RockC, SHARED, Pz).rgb * Face.z;
C4 *= Cliff;
float3 M4 = Texture2DSample(RockM, SHARED, Px).rgb * Face.x + Texture2DSample(RockM, SHARED, Py).rgb * Face.y + Texture2DSample(RockM, SHARED, Pz).rgb * Face.z;
float2 Nx = UnpackNormalMap(Texture2DSample(RockN, SHARED, Px)).xy, Ny = UnpackNormalMap(Texture2DSample(RockN, SHARED, Py)).xy, Nz = UnpackNormalMap(Texture2DSample(RockN, SHARED, Pz)).xy;
float3 Turn4 = float3(0, Nx.x, -Nx.y) * Face.x + float3(Ny.x, 0, -Ny.y) * Face.y + float3(Nz, 0) * Face.z;
// A ledge looks up, and the face below it out.
C4 *= Beds;
Turn4 += float3(0, 0, 1.2) * max(Shelf.x, Shelf.y * 0.8) + float3(G.xy, 0) * (0.45 * Part.x);
// Worn streets lose their stones to mud in places, and grass gives way to earth.
float Lost = saturate((Far.g * 0.6 + Mid.r * 0.55 - 0.66) * 7.0);
float W1 = Paved * (1.0 - Lost * 0.92), W3 = Grass * saturate(1.25 - Lost * 0.7), W4 = Rock, W5 = Snow, W6 = Coast * 1.4, W2 = max(0.0, 1.0 - Paved - Grass - Rock - Snow) + Paved * Lost + Grass * Lost * 0.5;
float H1 = W1 * (0.35 + M1.b), H2 = W2 * (0.30 + M2.b), H3 = W3 * (0.35 + M3.b), H4 = W4 * (0.4 + M4.b), H5 = W5 * (0.5 + M5.b), H6 = W6 * (0.4 + M6.b);
float Top = max(max(max(H1, H2), max(H3, H4)), max(H5, H6)) - 0.13;
W1 = max(H1 - Top, 0.0); W2 = max(H2 - Top, 0.0); W3 = max(H3 - Top, 0.0); W4 = max(H4 - Top, 0.0); W5 = max(H5 - Top, 0.0); W6 = max(H6 - Top, 0.0);
float Total = 1.0 / max(W1 + W2 + W3 + W4 + W5 + W6, 0.0001);
W1 *= Total; W2 *= Total; W3 *= Total; W4 *= Total; W5 *= Total; W6 *= Total;
float3 C = C1 * W1 + C2 * W2 + C3 * W3 + C4 * W4 + C5 * W5 + C6 * W6, M = M1 * W1 + M2 * W2 + M3 * W3 + M4 * W4 + M5 * W5 + M6 * W6;
float3 Turn = float3(N1 * W1 + N2 * W2 + N3 * W3 + N5 * W5 + N6 * W6, 0) + Turn4 * W4;
// From afar the repeats would show, so a second, much larger scale takes over.
float Off = saturate((Depth - 2500.0) / 9000.0);
BRANCH if (Off > 0.0)
{
  float3 Big = Texture2DSample(RockC, SHARED, Px * 0.23).rgb * Face.x + Texture2DSample(RockC, SHARED, Py * 0.23).rgb * Face.y + Texture2DSample(RockC, SHARED, Pz * 0.23).rgb * Face.z;
  Big *= Cliff * Beds;
  float3 Turf = Texture2DSample(GrassC, SHARED, E * 0.19).rgb * float3(0.90, 1.12, 0.72);
  C = lerp(C, C1 * W1 + C2 * W2 + Turf * W3 + (Big * 0.7 + C4 * 0.3) * W4 + C5 * W5 + C6 * W6, Off * 0.85);
}
C *= lerp(0.72, 1.22, Far.r) * lerp(0.86, 1.12, Mid.g);
C = lerp(C, dot(C, float3(0.3, 0.6, 0.1)) * float3(0.86, 0.84, 0.86), Dust * (1.0 - W5));
C = lerp(C, dot(C, float3(0.3, 0.6, 0.1)) * lerp(0.42, 0.50, Dust) * float3(1.0, 0.88, 0.86), Ash * (1.0 - W5));
float Soaked = max(Wet, Reed * W2 * 0.8) * (1.0 - W5) * (1.0 - W3 * 0.55) * saturate(G.z * 1.3);
float Pool = Puddle * saturate((G.z - 0.955) * 40.0) * (W1 + W2) * saturate((Mid.b * 0.75 + Far.b * 0.85 - 0.60 - M.b * 0.8) * 8.0);
float2 Rings = 0;
float Look = saturate(1.0 - Depth / 1400.0);
BRANCH if (Rain * Pool * Look > 0.01) { Rings = Ripples.At(Metres, Time) * Rain * Look; }
Turn = lerp(Turn, float3(Rings * 0.09, 0), Pool * 0.98);
Bump = normalize(G + Turn * 1.15);
Rough = lerp(lerp(M.g, M.g * 0.40, Soaked), 0.03, Pool);
return saturate(C * lerp(0.6, 1.0, M.r) * lerp(1.0, 0.45, max(Soaked, Pool)));""".replace("SHARED", "View.MaterialTextureBilinearWrapedSampler")  # nineteen pictures, more than there are sampler slots


def land():
    g = Graph("M_Land")
    g.material.set_editor_property("tangent_space_normal", False)
    tint = g.node(unreal.MaterialExpressionVertexColor)
    inputs = {"UV": g.node(unreal.MaterialExpressionTextureCoordinate), "Toward": g.node(unreal.MaterialExpressionCameraVectorWS), "Here": g.place(), "Depth": g.node(unreal.MaterialExpressionPixelDepth),
              "Colour": tint, "Share": (tint, "A"), "Normal": g.node(unreal.MaterialExpressionVertexNormalWS), "Time": g.node(unreal.MaterialExpressionTime)}
    for name in ("Wet", "Puddle", "Rain"):
        inputs[name] = g.weather(name)
    inputs["Noise"] = g.picture("T_Noise_D")
    for name in ("Slabs", "Earth", "Grass", "Rock", "Snow", "Sand"):
        for kind in "CNM":
            inputs[name + kind] = g.picture("T_%s_%s" % (name, kind))
    out = g.code(LAND, inputs, 3, {"Rough": 1, "Bump": 3})
    g.out(out, P.MP_BASE_COLOR)
    g.out((out, "Rough"), P.MP_ROUGHNESS)
    g.out((out, "Bump"), P.MP_NORMAL)
    # The distant stand-ins draw the same squares as instances.
    return g.done(U.MATUSAGE_STATIC_MESH, U.MATUSAGE_INSTANCED_STATIC_MESHES)


def heavens():
    """The painted sky: slow cloud over two colours, with a soft light where the sun hides."""
    g = Graph("M_Sky", unreal.BlendMode.BLEND_OPAQUE, False, True)
    g.material.set_editor_property("is_sky", True)
    g.out(g.code("""float3 D = -normalize(Toward);
float Up = saturate(D.z);
float2 P = D.xy / (D.z + 0.22);
float4 A = Texture2DSampleLevel(Noise, NoiseSampler, P * 0.085 + Time * float2(0.0011, 0.0006), 2.6), B = Texture2DSampleLevel(Noise, NoiseSampler, P * 0.21 + A.rg * 0.035 - Time * float2(0.0007, 0.0016), 2.2);
float Cloud = saturate(A.r * 0.62 + B.g * 0.38);
float Shape = smoothstep(0.20, 0.80, Cloud);
float3 Base = lerp(Low.rgb, Top.rgb, pow(Up, 0.55)) * lerp(0.60, 1.22, lerp(0.62, Shape, saturate(D.z * 4.0)));
float Sun = saturate(dot(D, normalize(Way.rgb)));
return Base + Glow.rgb * (pow(Sun, 5.0) * 0.8 + pow(Sun, 60.0) * 2.0) * lerp(1.2, 0.5, Shape);""",
                 {"Toward": g.node(unreal.MaterialExpressionCameraVectorWS), "Noise": g.picture("T_Noise_D"), "Time": g.node(unreal.MaterialExpressionTime), "Low": g.weather("SkyLow"),
                  "Top": g.weather("SkyTop"), "Glow": g.weather("SkyGlow"), "Way": g.weather("SunWay")}, 3), P.MP_EMISSIVE_COLOR)
    return g.done(U.MATUSAGE_STATIC_MESH)


def falling(name, size, fall, wide, long, power, wobble):
    """Rain or snow: a box of cards that wraps round the camera. Each card's colour holds its own place in the box."""
    g = Graph(name, unreal.BlendMode.BLEND_TRANSLUCENT, False, True)
    tint = g.node(unreal.MaterialExpressionVertexColor)
    uv, clock, wind = g.node(unreal.MaterialExpressionTextureCoordinate), g.node(unreal.MaterialExpressionTime), g.weather("Wind")
    eye = g.node(unreal.MaterialExpressionTruncateLWC)
    g.join(g.node(unreal.MaterialExpressionCameraPositionWS), eye, "")
    g.out(g.code("""float Pace = lerp(0.8, 1.25, Seed);
float3 Fall = float3(190.0 * Wind, 120.0 * Wind, -%.1f) * Pace;
float3 Box = %.1f;
float3 Way = normalize(Fall);
float3 At = Eye + (frac(Own + (Fall * Time - Eye) / Box) - 0.5) * Box + float3(sin(Time * 1.9 + Seed * 40.0), cos(Time * 1.6 + Seed * 23.0), 0) * %.1f;
float3 Side = normalize(cross(Way, normalize(At - Eye)));
return At + Side * (UV.x - 0.5) * %.2f + Way * (UV.y - 0.5) * %.1f - Here;""" % (fall, size, wobble, wide, long),
                 {"Own": tint, "Seed": (tint, "A"), "Eye": eye, "Time": clock, "Wind": wind, "UV": uv, "Here": g.place()}, 3), P.MP_WORLD_POSITION_OFFSET)
    g.out(g.code("return Low.rgb * %.2f;" % power, {"Low": g.weather("SkyLow")}, 3), P.MP_EMISSIVE_COLOR)
    g.out(g.code("float X = 1.0 - abs(UV.x * 2.0 - 1.0), Y = sin(UV.y * 3.1416); return saturate(X * Y * Fade * saturate((Depth - 60.0) / 160.0));",
                 {"UV": uv, "Fade": g.scalar("Fade", 0.0, 0), "Depth": g.node(unreal.MaterialExpressionPixelDepth)}), P.MP_OPACITY)
    return g.done(U.MATUSAGE_STATIC_MESH)


def veil():
    g = Graph("M_Veil", unreal.BlendMode.BLEND_TRANSLUCENT, False)
    rim = g.node(unreal.MaterialExpressionFresnel, exponent=2.2, base_reflect_fraction=0.08)
    tint = g.colour("Colour", (0.16, 0.9, 1.0, 1.0))
    g.out(g.code("return Tint * Glow * (0.18 + Rim * 1.4);", {"Tint": tint, "Glow": g.scalar("Glow", 2.0), "Rim": rim}, 3), P.MP_EMISSIVE_COLOR)
    g.out(g.code("return saturate(Fade) * saturate(0.22 + Rim * 0.75);", {"Fade": g.scalar("Fade", 1.0, 0), "Rim": rim}), P.MP_OPACITY)
    return g.done(U.MATUSAGE_STATIC_MESH, U.MATUSAGE_SKELETAL_MESH)


def flesh():
    """Skin: light passes through it a little, most of all where it curves. Rain makes it glossy, not dark."""
    g = Graph("M_Skin", unreal.BlendMode.BLEND_MASKED, True, False)
    g.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_PREINTEGRATED_SKIN)
    g.material.set_editor_property("opacity_mask_clip_value", 0.5)
    picture, masks = g.texture("Colour", "T_Plain_C"), g.texture("Masks", "T_Plain_M")
    base = g.code("return saturate(C * Tint.rgb * lerp(0.35, 1.0, Shade) * lerp(1.0, 0.86, Wet));", {"C": picture, "Tint": g.colour("Tint", (1.0, 1.0, 1.0, 1.0)), "Shade": (g.node(unreal.MaterialExpressionVertexColor), "R"), "Wet": g.weather("Wet")}, 3)
    g.out(base, P.MP_BASE_COLOR)
    g.out(g.code("return Base * float3(1.0, 0.52, 0.38) * 0.35;", {"Base": base}, 3), P.MP_SUBSURFACE_COLOR)
    g.out(g.scalar("Thin", 0.55), P.MP_OPACITY)
    g.out(g.code("return saturate(M.g * RoughBy * lerp(1.0, 0.72, Wet));", {"M": masks, "RoughBy": g.scalar("Roughness", 1.0), "Wet": g.weather("Wet")}), P.MP_ROUGHNESS)
    g.out(g.scalar("Specular", 0.42), P.MP_SPECULAR)
    g.out(g.texture("Normal", "T_Plain_N"), P.MP_NORMAL)
    g.out(g.code(DITHER, {"Fade": g.scalar("Fade", 1.0, 0)}), P.MP_OPACITY_MASK)
    return g.done(U.MATUSAGE_SKELETAL_MESH)


def people():
    """Skin pictures and the surfaces of every modelled body, as listed in Import/People/people.json. A guardian of the far shore has a row of its own beside it, with the surfaces that only he wears."""
    with open(content("Afterbell", "Import", "People", "people.json")) as note:
        book = json.load(note)
    rows = content("Afterbell", "Import", "People", "rows")
    for name in sorted(os.listdir(rows)):
        with open(os.path.join(rows, name)) as note:
            row = json.load(note)
        if "fabric" in row:
            book["looks"][name[:-len(".json")]] = row
            book["fabric"].update(row["fabric"])
    files = {}
    for name, row in book["looks"].items():
        files.update({"T_Skin_%s_%s" % (name, kind): "" for kind in "CNM"} if row["skin"] else {})
        files.update({"T_Eye_%s_C" % name: ""} if row["eye"] else {})
    folder = TEXTURES + "/People"
    fetch({name: content("Afterbell", "Import", "People", name + ".jpg") for name in files}, folder)
    for name in files:
        texture, kind = load(folder + "/" + name), name[-1]
        texture.set_editor_property("srgb", kind == "C")
        texture.set_editor_property("compression_settings", {"C": unreal.TextureCompressionSettings.TC_DEFAULT, "N": unreal.TextureCompressionSettings.TC_NORMALMAP}.get(kind, unreal.TextureCompressionSettings.TC_MASKS))
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if kind == "N" else unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
    skin = flesh()
    cloth, thin = load(MATERIALS + "/M_Body"), load(MATERIALS + "/M_BodyThin")

    def surface(name, parent, pictures, scalars, tint=(1.0, 1.0, 1.0)):
        made = instance("%s/People/MI_%s" % (MATERIALS, name), parent)
        for key, path in pictures.items():
            lib.set_material_instance_texture_parameter_value(made, key, load(path))
        for key, value in scalars.items():
            lib.set_material_instance_scalar_parameter_value(made, key, float(value))
        lib.set_material_instance_vector_parameter_value(made, "Tint", unreal.LinearColor(tint[0], tint[1], tint[2], 1.0))
        lib.update_material_instance(made)

    for name, (kind, tint, rough, metal, soak) in book["fabric"].items():
        if kind == "Glow":
            surface(name, load(MATERIALS + "/M_BodyGlow"), {}, {"Glow": rough}, tint)
            continue
        surface(name, thin, {"Colour": "%s/T_%s_C" % (TEXTURES, kind), "Normal": "%s/T_%s_N" % (TEXTURES, kind), "Masks": "%s/T_%s_M" % (TEXTURES, kind)}, {"Roughness": rough, "Metal": metal, "Soak": soak, "Luck": 0.5}, tint)
    for name, row in book["looks"].items():
        if row["skin"]:
            surface("Skin_" + name, skin, {"Colour": "%s/T_Skin_%s_C" % (folder, name), "Normal": "%s/T_Skin_%s_N" % (folder, name), "Masks": "%s/T_Skin_%s_M" % (folder, name)}, {"Roughness": 1.0})
        if row["eye"]:
            surface("Eye_" + name, cloth, {"Colour": "%s/T_Eye_%s_C" % (folder, name)}, {"Roughness": 0.16, "Soak": 0.0})


def effects():
    out = []
    shapes = {
        "M_Glow": (unreal.BlendMode.BLEND_ADDITIVE, "float R = saturate(1.0 - length(UV * 2.0 - 1.0)); return R * R;"),
        "M_Streak": (unreal.BlendMode.BLEND_ADDITIVE, "float E = 1.0 - abs(UV.y * 2.0 - 1.0); return E * E * (3.0 - 2.0 * E);"),
        "M_Smoke": (unreal.BlendMode.BLEND_TRANSLUCENT, "float R = saturate(1.0 - length(UV * 2.0 - 1.0)); return R * R * (3.0 - 2.0 * R);"),
    }
    for name, (blend, shape) in shapes.items():
        g = Graph(name, blend, False, True)
        tint = g.node(unreal.MaterialExpressionVertexColor)
        power = g.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=1)
        mask = g.code(shape, {"UV": g.node(unreal.MaterialExpressionTextureCoordinate)})
        if blend == unreal.BlendMode.BLEND_ADDITIVE:
            g.out(g.code("return Tint * Power.x * Alpha * Mask;", {"Tint": tint, "Power": power, "Alpha": (tint, "A"), "Mask": mask}, 3), P.MP_EMISSIVE_COLOR)
        else:
            g.out(g.code("return Tint * Power.x;", {"Tint": tint, "Power": power}, 3), P.MP_EMISSIVE_COLOR)
            g.out(g.code("return saturate(Alpha * Mask);", {"Alpha": (tint, "A"), "Mask": mask}), P.MP_OPACITY)
        out.append(g.done(U.MATUSAGE_STATIC_MESH))
    return out


def instance(path, parent):
    made, _ = make(path, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(made, parent)
    return made


def materials(book):
    book.set_editor_property("weather", weather())
    kit = {side: master("M_Kit" + ("Thin" if side else ""), side, False) for side in (False, True)}
    body = {side: master("M_Body" + ("Thin" if side else ""), side, True) for side in (False, True)}
    glow = {"Kit": glowing("M_KitGlow", False), "Body": glowing("M_BodyGlow", True)}
    leaf = cards()
    special = {"Water": water(), "Lava": lava()}
    fire = flames()
    lists = {"Kit": [], "Body": []}
    for row in bake.material_rows():
        name, r, g, b, rough, metal, shine, paint, tr, tg, tb, thin = row.split("|")
        plain = paint == "Plain"
        for family, masters in (("Kit", kit), ("Body", body)):
            parent = special.get(name) if family == "Kit" else None
            card = paint in CARDS and family == "Kit"
            lit = float(shine) > 0.0 and not parent
            made = instance("%s/%s/MI_%s_%s" % (MATERIALS, family, family, name), parent or (fire if name in ("Flame", "SoulFlame") and family == "Kit" else glow[family] if lit else leaf if card else masters[thin == "1"]))
            scalar = lambda key, value: lib.set_material_instance_scalar_parameter_value(made, key, float(value))
            if parent:
                lib.set_material_instance_vector_parameter_value(made, "Colour", unreal.LinearColor(float(r), float(g), float(b), 1.0))
                scalar("Roughness", rough)
                if name == "Lava":
                    scalar("Glow", shine)
            else:
                if paint in CARDS and family == "Body":
                    paint = "Cloth"
                lib.set_material_instance_vector_parameter_value(made, "Tint", unreal.LinearColor(float(tr), float(tg), float(tb), 1.0))
                if not (name in ("Flame", "SoulFlame") and family == "Kit"):
                    lib.set_material_instance_texture_parameter_value(made, "Colour", load("%s/T_%s_C" % (TEXTURES, paint)))
                if card:
                    scalar("Sway", 9.0 if paint == "Weeds" else 3.0)
                    scalar("Root", 1.0 if paint == "Weeds" else 0.0)
                elif lit:
                    scalar("Glow", shine)
                else:
                    lib.set_material_instance_texture_parameter_value(made, "Normal", load("%s/T_%s_N" % (TEXTURES, paint)))
                    lib.set_material_instance_texture_parameter_value(made, "Masks", load("%s/T_%s_M" % (TEXTURES, paint)))
                    # The plain set is mid grey in every way, so its own table value decides the gloss.
                    scalar("Roughness", float(rough) * 2.0 if plain else 1.0)
                    scalar("Metal", metal)
                    if plain and name != "Snow":
                        scalar("Soak", 0.35)
            lib.update_material_instance(made)
            lists[family].append(made)
    veils = []
    ghost = veil()
    for name, colour, glow in (("Echo", (0.16, 0.90, 1.0), 2.4), ("Gold", (1.0, 0.70, 0.23), 2.4), ("Violet", (0.56, 0.26, 1.0), 2.4), ("Pale", (0.75, 0.88, 1.0), 1.2)):
        made = instance("%s/MI_Veil_%s" % (MATERIALS, name), ghost)
        lib.set_material_instance_vector_parameter_value(made, "Colour", unreal.LinearColor(colour[0], colour[1], colour[2], 1.0))
        lib.set_material_instance_scalar_parameter_value(made, "Glow", glow)
        lib.update_material_instance(made)
        veils.append(made)
    book.set_editor_property("kit_materials", lists["Kit"])
    book.set_editor_property("body_materials", lists["Body"])
    book.set_editor_property("veil_materials", veils)
    book.set_editor_property("effect_materials", effects())
    book.set_editor_property("land_material", land())
    book.set_editor_property("sky_materials", [heavens(), falling("M_Rain", 1500.0, 1150.0, 0.55, 58.0, 1.15, 0.0), falling("M_Snow", 1500.0, 130.0, 1.6, 1.6, 1.5, 26.0)])


# ---- Sound ----

def sounds(book):
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_intermediate_dir()), "AfterbellSounds")
    rows = [row.split("|") for row in bake.write_sounds(folder)]
    if not rows:
        raise RuntimeError("The sounds could not be written to " + folder)
    # Built from recordings by Tools/Sound/build.py. What it has no recipe for is synthesized by the rules.
    made = content("Afterbell", "Import", "Sounds")
    recorded = {"S_" + os.path.splitext(f)[0]: os.path.join(made, f) for f in os.listdir(made) if f.endswith((".flac", ".ogg"))}
    if not any(name in recorded for name, _ in rows):
        raise RuntimeError("None of the recordings in " + made + " belongs to a sound of the game")
    fetch({name: recorded.get(name) or os.path.join(folder, name + ".wav") for name, _ in rows}, SOUNDS)
    say("sounds: %d from recordings, %d synthesized" % (sum(name in recorded for name, _ in rows), sum(name not in recorded for name, _ in rows)))
    waves = []
    for name, loop in rows:
        wave = load(SOUNDS + "/" + name)
        wave.set_editor_property("looping", loop == "1")
        waves.append(wave)
    book.set_editor_property("sounds", waves)


# ---- World ----

def layers(book):
    made = []
    for name in bake.layer_rows():
        layer, new = make(LAYERS + "/DL_" + name, unreal.DataLayerAsset, unreal.DataLayerFactory())
        if new:
            layer.set_editor_property("data_layer_type", unreal.DataLayerType.RUNTIME)
        made.append(layer)
    book.set_editor_property("layers", made)
    return made


def world(book, rebuild):
    """One World Partition map: a square per 128 m and layer, Data Layers for quest changes, distant stand-ins, one stage."""
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    # The asset library cannot see maps, so look for the file. The note says that an earlier run got to the end.
    fresh = not os.path.exists(content("Afterbell", "Maps", "Afterbell.umap"))
    note = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "AfterbellMap.txt")
    labels = set()
    if not fresh and not rebuild and os.path.exists(note):
        say("the map exists, so it stays as it is (use -RebuildMap to place every square again)")
        return
    if fresh:
        if not editor.new_level(MAP, True):
            raise RuntimeError("Could not create the map")
    else:
        if not editor.load_level(MAP):
            raise RuntimeError("Could not open the map")
        partition = unreal.WorldPartitionBlueprintLibrary
        placed = list(partition.get_actor_descs() or [])
        labels = {str(d.get_editor_property("label")) for d in placed}
        squares = [d for d in placed if str(d.get_editor_property("label")).split("_")[0] in set(bake.layer_rows())]
        partition.load_actors([d.get_editor_property("guid") for d in squares])
        say("removed %d old squares" % bake.clear_squares())
    # Unreal loads its layer tools with the first map of this kind, so they can only be asked for from here on.
    unreal.load_module("DataLayerEditor")
    data = unreal.get_editor_subsystem(unreal.DataLayerEditorSubsystem)
    if not data:
        raise RuntimeError("Unreal's Data Layer tools did not load")

    settings = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_world_settings()
    partition = settings.get_editor_property("world_partition")
    # A new map brings a layer that its streaming already knows. Our own is only for maps without one.
    far = partition.get_editor_property("default_hlod_layer") if partition else None
    if not far:
        far, _ = make(ROOT + "/Data/HLOD_Far", unreal.HLODLayer, unreal.HLODLayerFactory())
        far.set_editor_property("layer_type", unreal.HLODLayerType.INSTANCING)
        far.set_editor_property("loading_range", 180000.0)
        if partition:
            partition.set_editor_property("default_hlod_layer", far)

    if "Stage" not in labels:
        actors.spawn_actor_from_class(unreal.AbStage, unreal.Vector(0.0, 0.0, 0.0)).set_actor_label("Stage")
    if "PlayerStart" not in labels:
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(2000.0, -11900.0, 4000.0))
        start.set_actor_label("PlayerStart")
        start.set_editor_property("is_spatially_loaded", False)

    assets_by_layer = list(book.get_editor_property("layers"))
    with unreal.ScopedSlowTask(len(assets_by_layer), "Placing the world") as task:
        for index, name in enumerate(bake.layer_rows()):
            task.enter_progress_frame(1, name)
            squares = bake.place_squares(index)
            if index > 0 and squares:
                asset = assets_by_layer[index]
                layer = data.get_data_layer_instance(asset)
                if not layer:
                    params = unreal.DataLayerCreationParameters()
                    params.set_editor_property("data_layer_asset", asset)
                    layer = data.create_data_layer_instance(params)
                # Loaded but unseen until the rules turn the layer on.
                data.set_data_layer_initial_runtime_state(layer, unreal.DataLayerRuntimeState.LOADED)
                for square in squares:
                    data.add_actor_to_data_layer(square, layer)
            for square in squares:
                square.set_editor_property("hlod_layer", far if index == 0 else None)
            say("%s: %d squares" % (name, len(squares)))
    if not editor.save_current_level():
        raise RuntimeError("The map could not be saved")
    with open(note, "w") as out:
        out.write("ok")


# ---- Everything ----

def save():
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


STEPS = ("tables", "looks", "textures", "materials", "kit", "figures", "people", "sky", "land", "far", "sounds", "map")


def main(rebuild_map=False, only=()):
    """Every step in order, or only the ones named, for quick changes."""
    say("engine " + unreal.SystemLibrary.get_engine_version())
    # Right after the start the editor may still be listing its files, and would call existing assets missing.
    unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    book = bake.catalogue()
    if not book:
        raise RuntimeError("The AfterbellEditor module did not load")
    for name in only:
        if name not in STEPS:
            raise RuntimeError("There is no step called " + name)
    want = lambda name: not only or name in only
    if want("tables"):
        refused = bake.bake_skills(content("Afterbell", "Data", "Afterbell-Skills-v2.json"))
        if refused:
            raise RuntimeError("The skill map was refused: " + str(refused))
        say("%d data assets created" % bake.bake_tables())
    if "looks" in only:
        bake.reset_looks()
    if want("textures"):
        textures()
        say("textures ready")
        save()
    if want("materials"):
        materials(book)
        say("materials ready")
        save()
    if want("kit"):
        for first in range(0, bake.piece_count(), 4):
            say("%d kit meshes from number %d" % (bake.bake_kit(first, first + 3), first))
            save()
    if want("figures"):
        say("%d figure and gear meshes" % bake.bake_figures())
    if want("people"):
        people()
        save()
        made = bake.bake_people()
        if made < 0:
            raise RuntimeError("A modelled body failed, see the lines above")
        say("%d modelled bodies" % made)
    if want("sky") and not bake.bake_sky():
        raise RuntimeError("The sky and rain shapes failed")
    save()
    if want("land"):
        for first in range(0, 32, 4):
            say("land rows %d to %d: %d squares" % (first, first + 3, bake.bake_land(first, first + 3)))
            save()
            unreal.SystemLibrary.collect_garbage()
    book = bake.catalogue()
    if want("far") and (not bake.bake_far_land() or not bake.bake_map_picture(1024)):
        raise RuntimeError("The distant land or the map picture failed")
    if want("sounds"):
        sounds(book)
        layers(book)
    save()
    if want("map"):
        missing = bake.check()
        if missing:
            raise RuntimeError("Still missing: " + ", ".join(str(m) for m in missing))
        world(book, rebuild_map)
        save()
    say("finished " + (" ".join(only) if only else "with nothing missing"))


if __name__ == "__main__":
    # Set by Setup.ps1. An environment variable survives project folders with spaces in their names.
    WANTED = os.environ.get("AFTERBELL_SETUP", "").split()
    code = 0
    try:
        main("rebuild-map" in WANTED, [w for w in WANTED if w not in ("quit", "rebuild-map")])
    except Exception:
        code = 1
        unreal.log_error("Afterbell setup failed\n" + traceback.format_exc())
    # Setup.ps1 reads this file, because the editor's own exit code does not report script errors.
    with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "AfterbellSetup.txt"), "w") as note:
        note.write("ok" if code == 0 else "failed")
    if "quit" in WANTED:
        unreal.SystemLibrary.quit_editor()
