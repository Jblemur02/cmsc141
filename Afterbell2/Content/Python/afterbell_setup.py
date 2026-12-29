"""Builds every Unreal asset and the World Partition map from the project's own source.

Run through Scripts/Setup.ps1, or in the editor's Python console:
    import afterbell_setup; afterbell_setup.main()
    afterbell_setup.main(True)      places every world square again, hand-placed actors stay
"""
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
PATTERNS = ["Plain", "Tiles", "Planks", "Blocks", "Weave", "Ground", "Foliage", "Bark", "Swirl", "Water", "Paper"]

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
    files = {}
    for pattern in PATTERNS:
        for kind in "DN":
            name = "T_%s_%s" % (pattern, kind)
            files[name] = content("Afterbell", "Import", name + ".png")
    fetch(files, TEXTURES)
    for name in files:
        texture = load(TEXTURES + "/" + name)
        normal = name.endswith("_N")
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if normal else unreal.TextureCompressionSettings.TC_MASKS)
        texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_WORLD)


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

    def texture(self, name, asset, uv=None):
        normal = asset.endswith("_N")
        node = self.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=name, texture=load(TEXTURES + "/" + asset),
                         sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        if uv is not None:
            self.join(uv, node, "")  # texture coordinates are the first input
        return node

    def code(self, text, inputs, width=1):
        """A named HLSL node. `inputs` maps names to source nodes."""
        kinds = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 2: unreal.CustomMaterialOutputType.CMOT_FLOAT2, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3}
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        node = self.node(unreal.MaterialExpressionCustom, code=text, output_type=kinds[width], inputs=pins)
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
# The same formulas as the offline preview, so both show the same surfaces.
ALBEDO = "return saturate(Base * (0.35 + D.r * 1.5) * lerp(0.5, 1.0, D.b));"
ROUGH = "return saturate(Rough * (0.6 + D.g * 0.8));"
EMIT = "return Base * Glow * (0.4 + D.r);"
# Fades a figure in and out with a fine dot pattern. It works with Nanite, shadows and every quality level.
DITHER = """float2 Spot = Parameters.SvPosition.xy + 5.588238 * View.StateFrameIndexMod8;
float Noise = frac(52.9829189 * frac(dot(Spot, float2(0.06711056, 0.00583715))));
return (Fade > 0.995 || Fade > Noise) ? 1.0 : 0.0;"""


def master(name, two_sided, body):
    g = Graph(name, unreal.BlendMode.BLEND_MASKED if body else unreal.BlendMode.BLEND_OPAQUE, True, two_sided)
    base = g.colour("Colour", (0.5, 0.5, 0.5, 1.0))
    detail = g.texture("Detail", "T_Plain_D")
    normal = g.texture("Normal", "T_Plain_N")
    g.out(g.code(ALBEDO, {"Base": base, "D": detail}, 3), P.MP_BASE_COLOR)
    g.out(g.code(ROUGH, {"Rough": g.scalar("Roughness", 0.7), "D": detail}), P.MP_ROUGHNESS)
    g.out(g.scalar("Metal", 0.0), P.MP_METALLIC)
    g.out(g.code(EMIT, {"Base": base, "Glow": g.scalar("Glow", 0.0), "D": detail}, 3), P.MP_EMISSIVE_COLOR)
    g.out(normal, P.MP_NORMAL)
    if body:
        g.out(g.code(DITHER, {"Fade": g.scalar("Fade", 1.0, 0)}), P.MP_OPACITY_MASK)
        g.material.set_editor_property("opacity_mask_clip_value", 0.5)
        return g.done(U.MATUSAGE_STATIC_MESH)
    return g.done(U.MATUSAGE_INSTANCED_STATIC_MESHES, U.MATUSAGE_NANITE, U.MATUSAGE_STATIC_MESH)


def water():
    g = Graph("M_Water")
    base = g.colour("Colour", (0.02, 0.06, 0.07, 1.0))
    uv = g.node(unreal.MaterialExpressionTextureCoordinate)
    clock = g.node(unreal.MaterialExpressionTime)
    one = g.code("return UV + Time * float2(0.021, 0.013);", {"UV": uv, "Time": clock}, 2)
    two = g.code("return UV * 0.63 + Time * float2(-0.014, 0.019);", {"UV": uv, "Time": clock}, 2)
    a, b = g.texture("Normal", "T_Water_N", one), g.texture("NormalSlow", "T_Water_N", two)
    detail = g.texture("Detail", "T_Water_D", two)
    g.out(g.code("return normalize(float3((A.xy + B.xy) * 0.5, A.z + B.z));", {"A": a, "B": b}, 3), P.MP_NORMAL)
    g.out(g.code("return saturate(Base * (0.6 + D.r * 0.9));", {"Base": base, "D": detail}, 3), P.MP_BASE_COLOR)
    g.out(g.scalar("Roughness", 0.06), P.MP_ROUGHNESS)
    g.out(g.scalar("Specular", 0.6), P.MP_SPECULAR)
    # The harbor tide. Keep this in step with World::TideShare: full height 100 m south of x = -1000 m.
    where = g.node(unreal.MaterialExpressionTruncateLWC)
    g.join(g.node(unreal.MaterialExpressionWorldPosition), where, "")
    g.out(g.code("return float3(0, 0, Tide * saturate((-100000.0 - Here.x) / 10000.0));",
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


def land():
    g = Graph("M_Land")
    tint = g.node(unreal.MaterialExpressionVertexColor)
    soil, paved = g.texture("Soil", "T_Ground_D"), g.texture("Paving", "T_Blocks_D")
    soil_n, paved_n = g.texture("SoilNormal", "T_Ground_N"), g.texture("PavingNormal", "T_Blocks_N")
    share = (tint, "A")
    g.out(g.code("float3 D = lerp(Soil, Paved, Share); float3 Base = pow(max(Tint, 0.0001), 2.2); return saturate(Base * (0.35 + D.r * 1.5) * lerp(0.5, 1.0, D.b));",
                 {"Tint": tint, "Soil": soil, "Paved": paved, "Share": share}, 3), P.MP_BASE_COLOR)
    g.out(g.code("return lerp(0.92, 0.5, Share) * (0.6 + lerp(Soil.g, Paved.g, Share) * 0.8);", {"Soil": soil, "Paved": paved, "Share": share}), P.MP_ROUGHNESS)
    g.out(g.code("return normalize(lerp(Soil, Paved, Share));", {"Soil": soil_n, "Paved": paved_n, "Share": share}, 3), P.MP_NORMAL)
    # The distant stand-ins draw the same squares as instances.
    return g.done(U.MATUSAGE_STATIC_MESH, U.MATUSAGE_INSTANCED_STATIC_MESHES)


def veil():
    g = Graph("M_Veil", unreal.BlendMode.BLEND_TRANSLUCENT, False)
    rim = g.node(unreal.MaterialExpressionFresnel, exponent=2.2, base_reflect_fraction=0.08)
    tint = g.colour("Colour", (0.16, 0.9, 1.0, 1.0))
    g.out(g.code("return Tint * Glow * (0.18 + Rim * 1.4);", {"Tint": tint, "Glow": g.scalar("Glow", 2.0), "Rim": rim}, 3), P.MP_EMISSIVE_COLOR)
    g.out(g.code("return saturate(Fade) * saturate(0.22 + Rim * 0.75);", {"Fade": g.scalar("Fade", 1.0, 0), "Rim": rim}), P.MP_OPACITY)
    return g.done(U.MATUSAGE_STATIC_MESH)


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
    kit = {side: master("M_Kit" + ("Thin" if side else ""), side, False) for side in (False, True)}
    body = {side: master("M_Body" + ("Thin" if side else ""), side, True) for side in (False, True)}
    special = {"Water": water(), "Lava": lava()}
    lists = {"Kit": [], "Body": []}
    for row in bake.material_rows():
        name, r, g, b, rough, metal, glow, pattern, thin = row.split("|")
        for family, masters in (("Kit", kit), ("Body", body)):
            parent = special.get(name) if family == "Kit" else None
            made = instance("%s/%s/MI_%s_%s" % (MATERIALS, family, family, name), parent or masters[thin == "1"])
            lib.set_material_instance_vector_parameter_value(made, "Colour", unreal.LinearColor(float(r), float(g), float(b), 1.0))
            lib.set_material_instance_scalar_parameter_value(made, "Roughness", float(rough))
            if not parent:
                lib.set_material_instance_scalar_parameter_value(made, "Metal", float(metal))
                lib.set_material_instance_texture_parameter_value(made, "Detail", load("%s/T_%s_D" % (TEXTURES, pattern)))
                lib.set_material_instance_texture_parameter_value(made, "Normal", load("%s/T_%s_N" % (TEXTURES, pattern)))
            if not parent or name == "Lava":
                lib.set_material_instance_scalar_parameter_value(made, "Glow", float(glow))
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


# ---- Sound ----

def sounds(book):
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_intermediate_dir()), "AfterbellSounds")
    rows = [row.split("|") for row in bake.write_sounds(folder)]
    if not rows:
        raise RuntimeError("The sounds could not be written to " + folder)
    fetch({name: os.path.join(folder, name + ".wav") for name, _ in rows}, SOUNDS)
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


def main(rebuild_map=False):
    say("engine " + unreal.SystemLibrary.get_engine_version())
    # Right after the start the editor may still be listing its files, and would call existing assets missing.
    unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
    book = bake.catalogue()
    if not book:
        raise RuntimeError("The AfterbellEditor module did not load")
    refused = bake.bake_skills(content("Afterbell", "Data", "Afterbell-Skills.json"))
    if refused:
        raise RuntimeError("The skill map was refused: " + str(refused))
    say("%d data assets created" % bake.bake_tables())
    textures()
    materials(book)
    say("materials ready")
    save()
    say("%d kit meshes" % bake.bake_kit())
    say("%d figure and gear meshes" % bake.bake_figures())
    save()
    for first in range(0, 32, 4):
        say("land rows %d to %d: %d squares" % (first, first + 3, bake.bake_land(first, first + 3)))
        save()
        unreal.SystemLibrary.collect_garbage()
    book = bake.catalogue()
    if not bake.bake_far_land() or not bake.bake_map_picture(1024):
        raise RuntimeError("The distant land or the map picture failed")
    sounds(book)
    layers(book)
    save()
    missing = bake.check()
    if missing:
        raise RuntimeError("Still missing: " + ", ".join(str(m) for m in missing))
    world(book, rebuild_map)
    save()
    say("finished, nothing missing")


if __name__ == "__main__":
    # Set by Setup.ps1. An environment variable survives project folders with spaces in their names.
    WANTED = os.environ.get("AFTERBELL_SETUP", "").split()
    code = 0
    try:
        main("rebuild-map" in WANTED)
    except Exception:
        code = 1
        unreal.log_error("Afterbell setup failed\n" + traceback.format_exc())
    # Setup.ps1 reads this file, because the editor's own exit code does not report script errors.
    with open(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "AfterbellSetup.txt"), "w") as note:
        note.write("ok" if code == 0 else "failed")
    if "quit" in WANTED:
        unreal.SystemLibrary.quit_editor()
