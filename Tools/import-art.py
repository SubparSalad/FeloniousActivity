"""Brings the art from Tools/get-art.py into Unreal, under /Game/FeloniousActivity/Art.

Runs inside the editor without a window (it needs a renderer to build the material, so not
-nullrhi), in any project with the Python plugin on (a small
empty one is quickest, and its Content/FeloniousActivity/Art folder is then copied here):

  ART_ORIGINALS=<folder> nice -n 19 UnrealEditor-Cmd <uproject> \
      -ExecutePythonScript=<this file> -RenderOffscreen -unattended

What is already in Art is left alone, so a second run only rebuilds the shared material.
It ends with "IMPORT-ART done" and one line for each thing that failed.
"""
import os
import pathlib

import unreal

ORIGINALS = pathlib.Path(os.environ['ART_ORIGINALS'])
ART = '/Game/FeloniousActivity/Art'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary

# Surface: asset name, how much color to take out, tint (linear). The room's tints are the paint
# colors in docs/look/visual-style.md divided by the picture's average color. Numbers from
# docs/research/free-assets.md: walls pale and washed out, floor and street a little darker.
SURFACES = {
    'PaintedPlaster017': ('Wall_Plaster', 0.8, (0.97, 0.89, 0.78)),
    'weathered_brown_planks': ('Floor_Planks', 0.0, (1.81, 1.99, 2.21)),
    'Asphalt031': ('Street_Asphalt', 0.0, (0.30, 0.30, 0.30)),
    'Concrete034': ('Street_Concrete', 0.0, (0.30, 0.30, 0.30)),
}
# A second paint on the same pictures: asset name, the surface it takes them from, color to take out, tint.
REPAINTS = {'Ceiling_Plaster': ('Wall_Plaster', 0.8, (1.16, 1.12, 1.06))}


def run_import(source, folder):
    task = unreal.AssetImportTask()
    task.set_editor_property('filename', str(source))
    task.set_editor_property('destination_path', folder)
    task.set_editor_property('automated', True)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('save', True)
    TOOLS.import_asset_tasks([task])
    return list(task.get_editor_property('imported_object_paths'))


def texture(source, folder, name, kind):
    staged = ORIGINALS / 'named' / f'{name}{source.suffix}'
    staged.parent.mkdir(exist_ok=True)
    staged.write_bytes(source.read_bytes())
    run_import(staged, folder)
    asset = unreal.load_asset(f'{folder}/{name}')
    if kind == 'normal':
        asset.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
        asset.set_editor_property('srgb', False)
    elif kind == 'masks':
        asset.set_editor_property('srgb', False)
        asset.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS)
    ASSETS.save_loaded_asset(asset)
    return asset


def node(material, kind, x, y, **settings):
    made = EDIT.create_material_expression(material, kind, x, y)
    for key, value in settings.items():
        made.set_editor_property(key, value)
    return made


def world_uv(material):
    """Lays the picture out by where the surface is in the room, one tile every TileCm, so a wall
    made of a stretched cube doesn't stretch its picture."""
    place = node(material, unreal.MaterialExpressionWorldPosition, -1200, -100)
    facing = node(material, unreal.MaterialExpressionVertexNormalWS, -1200, 50)
    tile = node(material, unreal.MaterialExpressionScalarParameter, -1200, 200,
                parameter_name='TileCm', default_value=200.0)
    inputs = []
    for name in ('P', 'N', 'Tile'):
        entry = unreal.CustomInput()
        entry.set_editor_property('input_name', name)
        inputs.append(entry)
    custom = node(material, unreal.MaterialExpressionCustom, -950, 0)
    custom.set_editor_property('inputs', inputs)
    custom.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    custom.set_editor_property('code', 'float3 a = abs(N);\n'
                               'float2 uv = a.z > 0.5 ? P.xy : (a.x > 0.5 ? float2(P.y, -P.z) : float2(P.x, -P.z));\n'
                               'return uv / Tile;')
    for source, name in ((place, 'P'), (facing, 'N'), (tile, 'Tile')):
        EDIT.connect_material_expressions(source, '', custom, name)
    return custom


def surface_material(defaults):
    """One material for every surface; each surface is an instance of it."""
    path = f'{ART}/Surfaces/M_Surface'
    if ASSETS.does_asset_exist(path):
        material = unreal.load_asset(path)
        EDIT.delete_all_material_expressions(material)
    else:
        material = TOOLS.create_asset('M_Surface', f'{ART}/Surfaces', unreal.Material, unreal.MaterialFactoryNew())
    scaled = world_uv(material)
    samplers = {'Color': unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,
                'Normal': unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,
                'Rough': unreal.MaterialSamplerType.SAMPLERTYPE_MASKS}
    sample = {}
    for row, (name, sampler) in enumerate(samplers.items()):
        sample[name] = node(material, unreal.MaterialExpressionTextureSampleParameter2D, -700, row * 300 - 200,
                            parameter_name=name, texture=defaults[name], sampler_type=sampler)
        EDIT.connect_material_expressions(scaled, '', sample[name], 'UVs')
    washed = node(material, unreal.MaterialExpressionDesaturation, -400, -250)
    amount = node(material, unreal.MaterialExpressionScalarParameter, -600, -350,
                  parameter_name='Desaturate', default_value=0.0)
    EDIT.connect_material_expressions(sample['Color'], 'RGB', washed, '')
    EDIT.connect_material_expressions(amount, '', washed, 'Fraction')
    tint = node(material, unreal.MaterialExpressionVectorParameter, -400, -450,
                parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = node(material, unreal.MaterialExpressionMultiply, -200, -300)
    EDIT.connect_material_expressions(washed, '', tinted, 'A')
    EDIT.connect_material_expressions(tint, '', tinted, 'B')
    EDIT.connect_material_property(tinted, '', unreal.MaterialProperty.MP_BASE_COLOR)
    EDIT.connect_material_property(sample['Normal'], 'RGB', unreal.MaterialProperty.MP_NORMAL)
    # Green is roughness both in an ambient/rough/metal map and in a plain gray roughness map.
    EDIT.connect_material_property(sample['Rough'], 'G', unreal.MaterialProperty.MP_ROUGHNESS)
    EDIT.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def paint_instance(name, folder, master, maps, desaturate, tint):
    instance = unreal.load_asset(f'{folder}/{name}') if ASSETS.does_asset_exist(f'{folder}/{name}') else \
        TOOLS.create_asset(name, folder, unreal.MaterialInstanceConstant,
                           unreal.MaterialInstanceConstantFactoryNew())
    EDIT.set_material_instance_parent(instance, master)
    for key, value in maps.items():
        EDIT.set_material_instance_texture_parameter_value(instance, key, value)
    EDIT.set_material_instance_scalar_parameter_value(instance, 'Desaturate', desaturate)
    EDIT.set_material_instance_vector_parameter_value(instance, 'Tint', unreal.LinearColor(*tint, 1.0))
    ASSETS.save_loaded_asset(instance)
    unreal.log(f'IMPORT-ART surface {name}')


def surfaces(failed):
    master = None
    for source_name, (name, desaturate, tint) in SURFACES.items():
        folder = f'{ART}/Surfaces/{name}'
        source = ORIGINALS / 'surfaces' / source_name
        try:
            if ASSETS.does_asset_exist(f'{folder}/MI_{name}'):
                maps = {key: unreal.load_asset(f'{folder}/T_{name}_{key}') for key in ('Color', 'Normal', 'Rough')}
            else:
                rough = source / ('arm.jpg' if (source / 'arm.jpg').exists() else 'roughness.jpg')
                maps = {'Color': texture(source / 'color.jpg', folder, f'T_{name}_Color', 'color'),
                        'Normal': texture(source / 'normal.jpg', folder, f'T_{name}_Normal', 'normal'),
                        'Rough': texture(rough, folder, f'T_{name}_Rough', 'masks')}
            master = master or surface_material(maps)
            paints = [(name, desaturate, tint)] + [(other, d, t) for other, (of, d, t) in REPAINTS.items() if of == name]
            for paint, color_out, color in paints:
                paint_instance(f'MI_{paint}', folder, master, maps, color_out, color)
        except Exception as error:  # report every failure, not only the first
            failed.append(f'{source_name}: {error}')


def models(failed):
    for source in sorted((ORIGINALS / 'models').glob('*/*.gltf')):
        name = source.stem
        folder = f'{ART}/Models/{name}'
        if ASSETS.does_directory_exist(folder) and ASSETS.list_assets(folder, recursive=True):
            continue
        run_import(source, folder)
        meshes = 0
        editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        for path in ASSETS.list_assets(folder, recursive=True):
            asset = unreal.load_asset(path.split('.')[0])
            if isinstance(asset, unreal.StaticMesh):
                box = asset.get_bounding_box()
                size = box.max - box.min
                unreal.log(f'IMPORT-ART mesh {name} {asset.get_name()} '
                           f'{size.x:.0f} x {size.y:.0f} x {size.z:.0f} cm')
                meshes += 1
                # Nanite draws no see-through material, so glass and fence wire need it off.
                slots = [slot.material_interface for slot in asset.static_materials]
                if any(m and m.get_blend_mode() == unreal.BlendMode.BLEND_TRANSLUCENT for m in slots):
                    nanite = editor.get_nanite_settings(asset)
                    nanite.enabled = False
                    editor.set_nanite_settings(asset, nanite, apply_changes=True)
                    ASSETS.save_loaded_asset(asset)
                    unreal.log(f'IMPORT-ART plain mesh {asset.get_name()}')
        if not meshes:
            failed.append(f'{name}: no mesh came in')
    ASSETS.save_directory(ART, only_if_is_dirty=True, recursive=True)


failed = []
surfaces(failed)
models(failed)
for line in failed:
    unreal.log_error(f'IMPORT-ART failed {line}')
unreal.log(f'IMPORT-ART done, {len(failed)} failed')
