"""Builds the night sky's Unreal assets: textures, three materials and three data tables.

First make the sources (Tools/sky/fetch.py, then Tools/sky/build.py) and build the C++
(Tools/build-editor.sh). Then, with the editor closed and no window:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-sky.py -RenderOffscreen -unattended

It needs -RenderOffscreen, not -nullrhi: materials can't be made without a renderer.

Running it again replaces what it made. The Milky Way is left as it is when its source file isn't
on this computer, so the tables and materials can be rebuilt from the repository alone.
"""

import os
import pathlib

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
SHADERS = ROOT / "Tools/sky/shaders"
# SKY_OUT and SKY_SOURCES point at stand-in files for testing, as in Tools/sky/build.py.
OUT = pathlib.Path(os.environ["SKY_OUT"]) if "SKY_OUT" in os.environ else None
ART = OUT / "art" if OUT else ROOT / "SourceArt/Environment/Sky"
DATA = OUT / "data" if OUT else ROOT / "Data/World/Sky"
BUILT = pathlib.Path(os.environ.get("SKY_SOURCES", pathlib.Path.home() / "Dev/sky-sources")) / "built"
HOME = "/Game/FeloniousActivity/Environment/Sky"

assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
nodes = unreal.MaterialEditingLibrary


def texture(name, folder, srgb, compression, mips):
    path = f"{HOME}/{name.split('.')[0]}"
    source = folder / name
    if source.exists():
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(source), "destination_path": HOME, "automated": True,
                                    "replace_existing": True, "save": False})
        tools.import_asset_tasks([task])
        tex = assets.load_asset(path)
        tex.set_editor_property("srgb", srgb)
        tex.set_editor_property("compression_settings", compression)
        if not mips:
            tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        assets.save_loaded_asset(tex)
    tex = assets.load_asset(path)
    assert tex, f"no {path}, and no {source} to import it from"
    return tex


def table(name, struct):
    path = f"{HOME}/{name}"
    if not assets.does_asset_exist(path):
        factory = unreal.DataTableFactory()
        factory.set_editor_property("struct", struct.static_struct())
        tools.create_asset(name, HOME, unreal.DataTable, factory)
    made = assets.load_asset(path)
    assert unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(made, str(DATA / (name + ".csv"))), name
    assets.save_loaded_asset(made)
    print(f"sky: {name} has {len(unreal.DataTableFunctionLibrary.get_data_table_row_names(made))} rows")


class Material:
    """An unlit material that is one block of HLSL with its inputs wired up."""

    def __init__(self, name, additive):
        path = f"{HOME}/{name}"
        if assets.does_asset_exist(path):
            self.mat = assets.load_asset(path)
            nodes.delete_all_material_expressions(self.mat)
        else:
            self.mat = tools.create_asset(name, HOME, unreal.Material, unreal.MaterialFactoryNew())
        self.mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        self.mat.set_editor_property("two_sided", True)
        if additive:
            self.mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
            self.mat.set_editor_property("used_with_instanced_static_meshes", True)
            self.mat.set_editor_property("use_translucency_vertex_fog", False)  # "Apply Fogging"
        else:
            self.mat.set_editor_property("is_sky", True)
        self.inputs = []
        self.y = 0

    def node(self, kind, **properties):
        self.y += 90
        made = nodes.create_material_expression(self.mat, kind, -600, self.y)
        if properties:
            made.set_editor_properties(properties)
        return made

    def input(self, name, source):
        self.inputs.append((name, source))

    def scalar(self, name, default):
        self.input(name, self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=default))

    def vector(self, name, x, y, z):
        self.input(name, self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name,
                                   default_value=unreal.LinearColor(x, y, z, 0)))

    def map(self, name, tex, sampler):
        self.input(name, self.node(unreal.MaterialExpressionTextureObjectParameter, parameter_name=name,
                                   texture=tex, sampler_type=sampler))

    def finish(self, code):
        custom = self.node(unreal.MaterialExpressionCustom)
        wired = []
        for name, _ in self.inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            wired.append(pin)
        custom.set_editor_properties({"inputs": wired, "code": code,
                                      "output_type": unreal.CustomMaterialOutputType.CMOT_FLOAT3})
        for name, source in self.inputs:
            assert nodes.connect_material_expressions(source, "", custom, name), name
        # A level sets its camera's exposure for its own lamps; undo it, so the sky looks the same
        # from a bright room and a dark one. EngineBrightness alone then says how bright it is.
        fixed = self.node(unreal.MaterialExpressionEyeAdaptationInverse)
        assert nodes.connect_material_expressions(custom, "", fixed, "")  # its first input, the light value
        assert nodes.connect_material_property(fixed, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        nodes.recompile_material(self.mat)
        assets.save_loaded_asset(self.mat)


def text_material():
    """The names under the constellations, lit by nothing and unmoved by the room's exposure."""
    path = f"{HOME}/M_SkyText"
    if assets.does_asset_exist(path):
        mat = assets.load_asset(path)
        nodes.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_SkyText", HOME, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("use_translucency_vertex_fog", False)
    # The text component puts its own font into a parameter like this one, a page at a time.
    letters = nodes.create_material_expression(mat, unreal.MaterialExpressionFontSampleParameter, -600, 200)
    letters.set_editor_properties({"parameter_name": "Font", "font": unreal.load_asset("/Engine/EngineFonts/RobotoDistanceField"),
                                   "font_texture_page": 0})
    colour = nodes.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -600, 0)
    fixed = nodes.create_material_expression(mat, unreal.MaterialExpressionEyeAdaptationInverse, -300, 0)
    assert nodes.connect_material_expressions(colour, "", fixed, "")
    assert nodes.connect_material_property(fixed, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # A distance field: half is the letter's edge.
    edge = nodes.create_material_expression(mat, unreal.MaterialExpressionCustom, -300, 200)
    pin = unreal.CustomInput()
    pin.set_editor_property("input_name", "A")
    edge.set_editor_properties({"inputs": [pin], "code": "return saturate((A - 0.5) * 8.0 + 0.5);",
                                "output_type": unreal.CustomMaterialOutputType.CMOT_FLOAT1})
    assert nodes.connect_material_expressions(letters, "A", edge, "A")
    assert nodes.connect_material_property(edge, "", unreal.MaterialProperty.MP_OPACITY)
    nodes.recompile_material(mat)
    assets.save_loaded_asset(mat)


def shader(name):
    clouds = (SHADERS / "clouds.ush").read_text()
    return (SHADERS / name).read_text().replace("//CLOUDS", clouds)


def main():
    linear = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    color = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    milky = texture("T_MilkyWay.exr", BUILT, False, unreal.TextureCompressionSettings.TC_HDR_COMPRESSED, mips=False)
    clouds = texture("T_Clouds.png", ART, False, unreal.TextureCompressionSettings.TC_BC7, mips=True)
    moon = texture("T_Moon_Color.png", ART, True, unreal.TextureCompressionSettings.TC_BC7, mips=True)
    bumps = texture("T_Moon_Normal.png", ART, False, unreal.TextureCompressionSettings.TC_BC7, mips=True)

    dome = Material("M_SkyDome", additive=False)
    view = dome.node(unreal.MaterialExpressionCameraVectorWS)
    local = dome.node(unreal.MaterialExpressionTransform,
                      transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                      transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    nodes.connect_material_expressions(view, "", local, "")
    dome.input("V", view)
    dome.input("LocalV", local)
    dome.input("Time", dome.node(unreal.MaterialExpressionTime))
    dome.vector("MoonDir", 0.0, 1.0, 0.2)
    dome.vector("SunDir", 1.0, 0.0, -0.2)
    dome.vector("CometDir", 0.0, 0.9, 0.4)
    dome.vector("NorthDir", 0.0, -1.0, 0.0)
    dome.vector("SatelliteDir", 0.0, 0.0, -1.0)
    for name, default in (("MoonDiameter", 1.9), ("MoonLit", 0.24), ("MoonBrightness", 1.0), ("CityGlow", 0.35),
                          ("StarFade", 1.0), ("Flash", 0.0), ("Rain", 0.0), ("Fog", 0.0), ("Wind", 0.3), ("Aurora", 0.0), ("Comet", 0.0), ("Rainbow", 0.0), ("CloudCover", 0.32), ("CloudSpeed", 0.006),
                          ("MilkyWayBrightness", 1.0), ("EngineBrightness", 1.0)):
        dome.scalar(name, default)
    dome.map("MilkyWay", milky, linear)
    dome.map("Clouds", clouds, linear)
    dome.map("MoonColor", moon, color)
    dome.map("MoonNormal", bumps, linear)
    dome.finish("float3 D = normalize(-V);\nfloat3 Q = normalize(-LocalV);\n" + shader("dome.hlsl"))

    star = Material("M_SkyStar", additive=True)
    star.input("V", star.node(unreal.MaterialExpressionCameraVectorWS))
    star.input("Time", star.node(unreal.MaterialExpressionTime))
    star.input("UV", star.node(unreal.MaterialExpressionTextureCoordinate))
    star.input("Color", star.node(unreal.MaterialExpressionPerInstanceCustomData3Vector, data_index=0))
    star.input("Brightness", star.node(unreal.MaterialExpressionPerInstanceCustomData, data_index=3))
    star.input("Phase", star.node(unreal.MaterialExpressionPerInstanceCustomData, data_index=4))
    star.vector("MoonDir", 0.0, 1.0, 0.2)
    for name, default in (("MoonDiameter", 1.9), ("StarFade", 1.0), ("CloudCover", 0.32), ("CloudSpeed", 0.006), ("Twinkle", 0.22),
                          ("EngineBrightness", 1.0)):
        star.scalar(name, default)
    star.map("Clouds", clouds, linear)
    star.finish("float3 D = normalize(-V);\n" + shader("star.hlsl"))

    line = Material("M_SkyLine", additive=True)
    line.input("UV", line.node(unreal.MaterialExpressionTextureCoordinate))
    for name, default in (("Opacity", 0.0), ("Streak", 0.0), ("EngineBrightness", 1.0)):
        line.scalar(name, default)
    line.finish(shader("line.hlsl"))

    text_material()

    table("DT_SkySettings", unreal.SkySettingsRow)
    table("DT_SkyStars", unreal.SkyStarRow)
    table("DT_SkyFigures", unreal.SkyFigureRow)
    print("sky: built")


main()
