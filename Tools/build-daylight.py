"""Puts Data/World/DayLight/DT_DayLight.csv into the game: how bright the Sun, Moon, window and street
lamps are at each height of the Sun. It also makes the glow of the lit windows across the street.
Run it after changing a number, and before Tools/build-city-block.py:
UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -run=pythonscript -script=$PWD/Tools/build-daylight.py -AllowCommandletRendering
"""

import pathlib

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
NAME = "DT_DayLight"
HOME = "/Game/FeloniousActivity/Environment/DayLight"
assets = unreal.EditorAssetLibrary

if not assets.does_asset_exist(f"{HOME}/{NAME}"):
    factory = unreal.DataTableFactory()
    factory.set_editor_property("struct", unreal.DayLightRow.static_struct())
    unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, HOME, unreal.DataTable, factory)
table = assets.load_asset(f"{HOME}/{NAME}")
assert unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, str(ROOT / f"Data/World/DayLight/{NAME}.csv"))
assert assets.save_loaded_asset(table)


def window_glow(name, red, green, blue):
    """A flat glow, in candela per square metre: someone's lamp behind a curtain."""
    path = f"{HOME}/{name}"
    if not assets.does_asset_exist(path):
        unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, HOME, unreal.Material, unreal.MaterialFactoryNew())
    material = assets.load_asset(path)
    nodes = unreal.MaterialEditingLibrary
    nodes.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    colour = nodes.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -300, 0)
    colour.set_editor_property("constant", unreal.LinearColor(red, green, blue, 1))
    nodes.connect_material_property(colour, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    nodes.recompile_material(material)
    assert assets.save_loaded_asset(material)


window_glow("M_Window_Warm", 1.8, 0.95, 0.34)
window_glow("M_Window_Pale", 0.45, 0.65, 0.9)
unreal.log(f"daylight: {len(unreal.DataTableFunctionLibrary.get_data_table_row_names(table))} rows")
