"""Gives the plant its real materials: veined, two-sided leaves that the lamp shines through, and frosted buds.

Runs inside the editor without a window (it needs a renderer to build materials, so not -nullrhi):

  nice -n 19 UnrealEditor-Cmd <uproject> -ExecutePythonScript=<this file> -RenderOffscreen -unattended

Run Tools/make-demo-plant.py and Tools/make-leaf-textures.py first. It brings the plant models in
again from SourceArt/Growing, then puts an instance of one of two materials in every slot. Each
instance takes its color from the model file, so the colors stay in the Python that makes the plant.
It changes no level. It ends with "PLANT-LOOK done".
"""
import json
import pathlib
import struct

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SOURCE = ROOT / "SourceArt" / "Growing"
GROWING = "/Game/FeloniousActivity/Growing"
LOOK = GROWING + "/Look"
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary

# Slot names the frost speckle is strongest on, and how strong (0 is smooth).
SPECKLE = {"Graybox_Bud_Frost": 0.3, "Graybox_Bud": 0.1, "Graybox_Bud_Deep": 0.05, "Graybox_Stem": 0.08,
           "Graybox_Bud_Old": 0.15, "Graybox_Bud_Scorched": 0.3, "Graybox_Bud_Dead": 0.2, "Graybox_Stem_Dead": 0.2}


def flat_import():
    """Import straight into the folder, not two folders deeper."""
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_properties({"asset_type_sub_folders": False, "scene_name_sub_folder": False})
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline)
    return stack


def bring_in(source, folder, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_properties({"filename": str(source), "destination_path": folder,
                                "automated": True, "save": True, "replace_existing": True})
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])


def texture(name, is_normal):
    bring_in(SOURCE / f"{name}.png", LOOK)
    asset = unreal.load_asset(f"{LOOK}/{name}")
    assert asset, f"{name} did not import"
    asset.set_editor_property("srgb", False)
    asset.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if is_normal
                              else unreal.TextureCompressionSettings.TC_BC7)
    asset.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
    asset.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
    ASSETS.save_loaded_asset(asset)
    return asset


def node(material, kind, x, y, **settings):
    made = EDIT.create_material_expression(material, kind, x, y)
    for key, value in settings.items():
        made.set_editor_property(key, value)
    return made


def times(material, a, b, x, y, a_out="", b_out=""):
    product = node(material, unreal.MaterialExpressionMultiply, x, y)
    assert EDIT.connect_material_expressions(a, a_out, product, "A")
    assert EDIT.connect_material_expressions(b, b_out, product, "B")
    return product


def master(name):
    path = f"{LOOK}/{name}"
    if ASSETS.does_asset_exist(path):
        material = unreal.load_asset(path)
        EDIT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset(name, LOOK, unreal.Material, unreal.MaterialFactoryNew())
    material.set_editor_property("two_sided", True)
    EDIT.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_NANITE)
    # the trim tray lays its buds out as instances
    EDIT.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    return material


def finish(material):
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def leaf_material(detail, normal):
    material = master("M_PlantLeaf")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    picture = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -900, -200,
                   parameter_name="Detail", texture=detail,
                   sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    two = node(material, unreal.MaterialExpressionConstant, -900, 50, r=2.0)
    shade = times(material, picture, two, -600, -150, a_out="RGB")
    tint = node(material, unreal.MaterialExpressionVectorParameter, -600, -350,
                parameter_name="Tint", default_value=unreal.LinearColor(0.055, 0.15, 0.03, 1))
    color = times(material, shade, tint, -350, -200)
    EDIT.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # light coming through from behind is yellower than light bouncing off the front
    through = node(material, unreal.MaterialExpressionVectorParameter, -600, 100,
                   parameter_name="Through", default_value=unreal.LinearColor(1.1, 1.3, 0.25, 1))
    EDIT.connect_material_property(times(material, color, through, -150, 0), "",
                                   unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    bumps = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -900, 300,
                 parameter_name="Normal", texture=normal,
                 sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    EDIT.connect_material_property(bumps, "RGB", unreal.MaterialProperty.MP_NORMAL)
    rough = node(material, unreal.MaterialExpressionScalarParameter, -350, 250,
                 parameter_name="Roughness", default_value=0.55)
    EDIT.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    shine = node(material, unreal.MaterialExpressionConstant, -350, 350, r=0.3)
    EDIT.connect_material_property(shine, "", unreal.MaterialProperty.MP_SPECULAR)
    return finish(material)


def solid_material():
    """Stems, buds and hairs: one color, with a fine speckle where the slot asks for frost."""
    material = master("M_PlantSolid")
    tint = node(material, unreal.MaterialExpressionVectorParameter, -600, -250,
                parameter_name="Tint", default_value=unreal.LinearColor(0.13, 0.25, 0.1, 1))
    place = node(material, unreal.MaterialExpressionWorldPosition, -1100, 100)
    grain = node(material, unreal.MaterialExpressionNoise, -850, 100, scale=3.0, levels=2, quality=1,
                 output_min=0.0, output_max=1.0, turbulence=False)
    EDIT.connect_material_expressions(place, "", grain, "Position")
    amount = node(material, unreal.MaterialExpressionScalarParameter, -850, 300,
                  parameter_name="Speckle", default_value=0.0)
    pale = node(material, unreal.MaterialExpressionVectorParameter, -600, -50,
                parameter_name="FrostColor", default_value=unreal.LinearColor(0.42, 0.52, 0.34, 1))
    # only the top of the noise turns into grains
    peak = node(material, unreal.MaterialExpressionPower, -600, 120, const_exponent=3.0)
    EDIT.connect_material_expressions(grain, "", peak, "Base")
    share = node(material, unreal.MaterialExpressionSaturate, -200, 150)
    EDIT.connect_material_expressions(times(material, times(material, peak, amount, -450, 150), node(
        material, unreal.MaterialExpressionConstant, -450, 300, r=4.0), -330, 150), "", share, "")
    mix = node(material, unreal.MaterialExpressionLinearInterpolate, -100, -150)
    EDIT.connect_material_expressions(tint, "", mix, "A")
    EDIT.connect_material_expressions(pale, "", mix, "B")
    EDIT.connect_material_expressions(share, "", mix, "Alpha")
    EDIT.connect_material_property(mix, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = node(material, unreal.MaterialExpressionScalarParameter, -350, 350,
                 parameter_name="Roughness", default_value=0.7)
    EDIT.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    return finish(material)


def instance(slot, spec, parents):
    name = "MI_" + slot.removeprefix("Graybox_")
    path = f"{LOOK}/{name}"
    made = (unreal.load_asset(path) if ASSETS.does_asset_exist(path) else
            TOOLS.create_asset(name, LOOK, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()))
    leaf = slot.startswith("Graybox_Leaf")
    EDIT.set_material_instance_parent(made, parents["leaf" if leaf else "solid"])
    color = spec["pbrMetallicRoughness"]["baseColorFactor"]
    EDIT.set_material_instance_vector_parameter_value(made, "Tint", unreal.LinearColor(*color[:3], 1.0))
    EDIT.set_material_instance_scalar_parameter_value(made, "Roughness", spec["pbrMetallicRoughness"]["roughnessFactor"])
    if leaf and slot == "Graybox_Leaf_Dead":
        EDIT.set_material_instance_vector_parameter_value(made, "Through", unreal.LinearColor(0.15, 0.1, 0.03, 1))
    if not leaf:
        EDIT.set_material_instance_scalar_parameter_value(made, "Speckle", SPECKLE.get(slot, 0.0))
    ASSETS.save_loaded_asset(made)
    return made


def soil_and_water(solid, models):
    """The pot's soil gets a material the pot can darken as it takes water. Water is see-through, so no Nanite."""
    soil = models["Graybox_Soil"]
    made = instance("Graybox_Soil", soil, {"solid": solid})
    EDIT.set_material_instance_vector_parameter_value(made, "Tint", unreal.LinearColor(0.27, 0.195, 0.13, 1.0))
    EDIT.set_material_instance_vector_parameter_value(made, "FrostColor", unreal.LinearColor(0.45, 0.4, 0.3, 1.0))
    EDIT.set_material_instance_scalar_parameter_value(made, "Speckle", 0.07)
    ASSETS.save_loaded_asset(made)
    pot = unreal.load_asset(f"{GROWING}/SM_Pot_Fabric11L")
    slots = [str(slot.material_slot_name) for slot in pot.static_materials]
    pot.set_material(slots.index("Graybox_Soil"), made)
    ASSETS.save_loaded_asset(pot)
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for name in ("SM_WaterStream", "SM_Puddle"):
        if not ASSETS.does_asset_exist(f"{GROWING}/{name}"):
            continue
        mesh = unreal.load_asset(f"{GROWING}/{name}")
        nanite = editor.get_nanite_settings(mesh)
        nanite.enabled = False
        editor.set_nanite_settings(mesh, nanite, apply_changes=True)
        ASSETS.save_loaded_asset(mesh)


def model_materials(path):
    """The materials written in a .glb, by name."""
    data = path.read_bytes()
    length = struct.unpack_from("<I", data, 12)[0]
    return {m["name"]: m for m in json.loads(data[20:20 + length])["materials"]}


def main():
    parents = {"leaf": leaf_material(texture("T_Leaf_Detail", False), texture("T_Leaf_Normal", True)),
               "solid": solid_material()}
    made = {}
    editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    for source in [*sorted(SOURCE.glob("SM_Plant_*.glb")), SOURCE / "SM_Bud.glb"]:
        path = f"{GROWING}/{source.stem}"
        if not ASSETS.does_asset_exist(path):
            continue    # a look the game doesn't draw yet
        bring_in(source, GROWING, flat_import())
        mesh = unreal.load_asset(path)
        wanted = model_materials(source)
        for index, slot in enumerate(mesh.static_materials):
            name = str(slot.material_slot_name)
            assert name in wanted, f"{source.stem}: a slot called {name} isn't in the model file"
            if name not in made:
                made[name] = instance(name, wanted[name], parents)
            mesh.set_material(index, made[name])
        # thin leaves and hairs keep their size from across the room
        nanite = editor.get_nanite_settings(mesh)
        nanite.enabled = True
        nanite.shape_preservation = unreal.NaniteShapePreservation.PRESERVE_AREA
        editor.set_nanite_settings(mesh, nanite, apply_changes=True)
        ASSETS.save_loaded_asset(mesh)
        unreal.log(f"PLANT-LOOK {source.stem}: {len(mesh.static_materials)} slots")
    soil_and_water(parents["solid"], model_materials(SOURCE / "SM_Pot_Fabric11L.glb"))
    unreal.log(f"PLANT-LOOK done: {len(made)} materials")


main()
