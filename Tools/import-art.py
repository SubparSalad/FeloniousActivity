"""Brings the art from Tools/get-art.py into Unreal, under /Game/FeloniousActivity/Art.

Runs inside the editor without a window (it needs a renderer to build the material, so not
-nullrhi), in any project with the Python plugin on (a small
empty one is quickest, and its Content/FeloniousActivity/Art folder is then copied here):

  ART_ORIGINALS=<folder> nice -n 19 UnrealEditor-Cmd <uproject> \
      -ExecutePythonScript=<this file> -RenderOffscreen -unattended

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

# Surface: asset name, tiling, how much color to take out, tint (linear). Numbers from
# docs/research/free-assets.md: walls pale and washed out, floor and street a little darker.
SURFACES = {
    'PaintedPlaster017': ('Wall_Plaster', 1.0, 0.8, (0.62, 0.56, 0.45)),
    'weathered_brown_planks': ('Floor_Planks', 1.0, 0.0, (0.52, 0.52, 0.52)),
    'Asphalt031': ('Street_Asphalt', 1.0, 0.0, (0.30, 0.30, 0.30)),
    'Concrete034': ('Street_Concrete', 1.0, 0.0, (0.30, 0.30, 0.30)),
}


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


def surface_material(defaults):
    """One material for every surface; each surface is an instance of it."""
    path = f'{ART}/Surfaces/M_Surface'
    if ASSETS.does_asset_exist(path):
        return unreal.load_asset(path)
    material = TOOLS.create_asset('M_Surface', f'{ART}/Surfaces', unreal.Material, unreal.MaterialFactoryNew())
    coords = node(material, unreal.MaterialExpressionTextureCoordinate, -1100, 0)
    tiling = node(material, unreal.MaterialExpressionScalarParameter, -1100, 150,
                  parameter_name='Tiling', default_value=1.0)
    scaled = node(material, unreal.MaterialExpressionMultiply, -900, 0)
    EDIT.connect_material_expressions(coords, '', scaled, 'A')
    EDIT.connect_material_expressions(tiling, '', scaled, 'B')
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


def surfaces(failed):
    master = None
    for source_name, (name, tiling, desaturate, tint) in SURFACES.items():
        folder = f'{ART}/Surfaces/{name}'
        source = ORIGINALS / 'surfaces' / source_name
        try:
            rough = source / ('arm.jpg' if (source / 'arm.jpg').exists() else 'roughness.jpg')
            maps = {'Color': texture(source / 'color.jpg', folder, f'T_{name}_Color', 'color'),
                    'Normal': texture(source / 'normal.jpg', folder, f'T_{name}_Normal', 'normal'),
                    'Rough': texture(rough, folder, f'T_{name}_Rough', 'masks')}
            master = master or surface_material(maps)
            instance = TOOLS.create_asset(f'MI_{name}', folder, unreal.MaterialInstanceConstant,
                                          unreal.MaterialInstanceConstantFactoryNew())
            EDIT.set_material_instance_parent(instance, master)
            for key, value in maps.items():
                EDIT.set_material_instance_texture_parameter_value(instance, key, value)
            EDIT.set_material_instance_scalar_parameter_value(instance, 'Tiling', tiling)
            EDIT.set_material_instance_scalar_parameter_value(instance, 'Desaturate', desaturate)
            EDIT.set_material_instance_vector_parameter_value(instance, 'Tint', unreal.LinearColor(*tint, 1.0))
            ASSETS.save_loaded_asset(instance)
            unreal.log(f'IMPORT-ART surface {name}')
        except Exception as error:  # report every failure, not only the first
            failed.append(f'{source_name}: {error}')


def models(failed):
    for source in sorted((ORIGINALS / 'models').glob('*/*.gltf')):
        name = source.stem
        folder = f'{ART}/Models/{name}'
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
