"""Lets the game's materials draw on Nanite meshes, so a packaged game shows them.

The editor's Play button sets this flag on the fly; a packaged game can't, and draws Unreal's
gray checks instead. Safe to run again. Run with the editor closed:

  UnrealEditor-Cmd "$PWD/FeloniousActivity.uproject" -run=pythonscript -script="$PWD/Tools/flag-nanite-materials.py" -nullrhi -unattended
"""
import unreal

ROOT = '/Game/FeloniousActivity'
# Nanite draws nothing see-through.
SOLID = (unreal.BlendMode.BLEND_OPAQUE, unreal.BlendMode.BLEND_MASKED)

assets = unreal.EditorAssetLibrary


# Run as a commandlet, which opens no level: a loaded level would have the same effect as below.
def load(kind):
    """Loads every asset of one class. Materials go first: loading a Nanite mesh sets the flag on
    its materials in memory only, and they would then look done without being saved."""
    return [assets.load_asset(path) for path in assets.list_assets(ROOT, recursive=True)
            if assets.find_asset_data(path).asset_class_path.asset_name == kind]


flagged = 0
for material in load('Material'):
    if material.get_blend_mode() not in SOLID:
        continue
    if material.get_editor_property('material_domain') != unreal.MaterialDomain.MD_SURFACE:
        continue
    if material.get_editor_property('used_with_nanite'):
        continue
    unreal.MaterialEditingLibrary.set_base_material_usage(material, unreal.MaterialUsage.MATUSAGE_NANITE)
    if material.get_editor_property('used_with_nanite'):
        assets.save_loaded_asset(material, only_if_is_dirty=False)
        flagged += 1
    else:
        unreal.log_error(f'Could not set the Nanite flag on {material.get_path_name()}')

def cannot(material):
    """See-through, or an imported instance of an engine material, which this can't save the flag to."""
    if material.get_blend_mode() not in SOLID:
        return True
    return (isinstance(material, unreal.MaterialInstance)
            and not material.get_base_material().get_path_name().startswith('/Game/'))


registry = unreal.AssetRegistryHelpers.get_asset_registry()


def used(mesh):
    """Placed or referred to by something. Models nothing uses yet are left alone, to keep the change small."""
    package = mesh.get_outermost().get_name()
    return bool(registry.get_referencers(package, unreal.AssetRegistryDependencyOptions()))


# Those meshes go without Nanite.
plain = 0
for mesh in load('StaticMesh'):
    nanite = mesh.get_editor_property('nanite_settings')
    slots = [slot.material_interface for slot in mesh.static_materials]
    if nanite.enabled and used(mesh) and any(m and cannot(m) for m in slots):
        nanite.enabled = False
        mesh.set_editor_property('nanite_settings', nanite)
        assets.save_loaded_asset(mesh, only_if_is_dirty=False)
        unreal.log(f'Nanite off: {mesh.get_path_name()}')
        plain += 1

unreal.log(f'flag-nanite-materials: {flagged} materials flagged, {plain} meshes off Nanite')
