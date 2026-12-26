"""Builds L_TallowStreet, the gray-box city block around the demo room, and hangs it on L_Studio.

The block is a level of its own, so this job and the room's job never save the same file.
Run it with the editor closed and no window. One line, from the repository, works in fish too:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-city-block.py -nullrhi -unattended

Positions live in two tables: docs/level/street-layout.csv (Tallow Street, made by
Tools/make-street-kit.py) and docs/level/city-block.csv (the streets round the back, the walls of
buildings, the lamps and the ways through). Running this again replaces every actor it made before,
so a change made in the editor is lost: change the table instead. To put a real model in place of a
gray one, change the row's Asset.
"""

import csv
import pathlib
import re

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
ROOM = "/Game/FeloniousActivity/Maps/L_Studio"
LEVEL = "/Game/FeloniousActivity/Maps/L_TallowStreet"
TAG = "FromCityBlock"
# Street rows the room itself stands in for.
ROOM_DOES_IT = "The demo room's own wall does this"

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assets = unreal.EditorAssetLibrary
meshes = {}


def model(name):
    """The mesh for a model in SourceArt, imported the first time, solid exactly where it's drawn."""
    if name in meshes:
        return meshes[name]
    sources = sorted((ROOT / "SourceArt").rglob(name + ".glb"))
    assert len(sources) == 1, f"{name}: expected one .glb in SourceArt, found {len(sources)}"
    folder = "/Game/FeloniousActivity/" + sources[0].parent.relative_to(ROOT / "SourceArt").as_posix()
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        pipeline = unreal.InterchangeGenericAssetsPipeline()
        pipeline.set_editor_properties({"asset_type_sub_folders": False, "scene_name_sub_folder": False})
        # Without Nanite, the game run from the command line shows the materials, not gray checks.
        pipeline.get_editor_property("mesh_pipeline").set_editor_property("build_nanite", False)
        override = unreal.InterchangePipelineStackOverride()
        override.add_pipeline(pipeline)
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(sources[0]), "destination_path": folder,
                                    "automated": True, "save": True, "replace_existing": True,
                                    "options": override})
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        mesh = assets.load_asset(path)
        assert isinstance(mesh, unreal.StaticMesh), f"{name}: no static mesh at {path} after import"
    mesh = assets.load_asset(path)
    # A guessed simple shape would fill in doorways and the bus shelter. Checked on every run, so a
    # run that stopped half way can't leave a mesh with the guessed shape.
    body = mesh.get_editor_property("body_setup")
    exact = unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    if body.get_editor_property("collision_trace_flag") != exact:
        body.set_editor_property("collision_trace_flag", exact)
        assets.save_loaded_asset(mesh, only_if_is_dirty=False)
    meshes[name] = mesh
    return mesh


def spawn(row):
    kind, name = row["Kind"], row["Name"]
    where = unreal.Vector(*(float(row[a]) for a in "XYZ"))
    turn = unreal.Rotator(roll=0, pitch=float(row["Pitch"]), yaw=float(row["Yaw"]))
    cls = unreal.WayThrough if kind == "Way" else unreal.StaticMeshActor
    actor = actors.spawn_actor_from_class(cls, where, turn)
    assert actor, "could not place " + name
    actor.set_actor_label(name)
    actor.set_folder_path(row["Folder"])
    actor.tags = [TAG, name]  # the name is how tests find it
    component = actor.static_mesh_component
    if kind == "Model" or (kind == "Way" and row["Asset"]):
        component.set_static_mesh(model(row["Asset"]))
    else:
        component.set_static_mesh(assets.load_asset("/Engine/BasicShapes/Cube"))
        if row["Asset"]:  # a box wears the material of the model it names
            component.set_material(0, model(row["Asset"]).get_material(0))
    actor.set_actor_scale3d(unreal.Vector(*(float(row["Scale" + a]) for a in "XYZ")))
    if kind == "Way":
        prompt, to = row["Note"].split(" | To ")
        x, y, z, yaw = (float(n) for n in to.split())
        actor.set_editor_properties({"prompt": prompt, "destination": unreal.Vector(x, y, z), "destination_yaw": yaw})
    return actor


def lamp_light(lamp, row):
    """An orange pool under a street lamp. The head is at the top of the mesh, out along its arm."""
    top = lamp.static_mesh_component.static_mesh.get_bounding_box().max
    head = unreal.MathLibrary.greater_greater_vector_rotator(
        unreal.Vector(0, top.y - 25, top.z - 35), lamp.get_actor_rotation())
    light = actors.spawn_actor_from_class(unreal.PointLight, lamp.get_actor_location() + head)
    light.set_actor_label(row["Name"] + "_Light")
    light.set_folder_path("City/Lamps")
    light.tags = [TAG]
    component = light.get_component_by_class(unreal.PointLightComponent)
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    component.set_editor_properties({"use_temperature": True, "temperature": 2100,
                                     "intensity_units": unreal.LightUnits.LUMENS, "intensity": 4000,
                                     "attenuation_radius": 1200})


def read(name):
    with open(ROOT / "docs/level" / name, newline="", encoding="utf-8") as file:
        return list(csv.DictReader(file))


def build():
    rows = read("street-layout.csv") + read("city-block.csv")
    rows = [r for r in rows if ROOM_DOES_IT not in r["Note"]]
    # A way through that wears a street piece takes that piece's place.
    ways = {(r["Asset"], r["X"], r["Y"], r["Z"]) for r in rows if r["Kind"] == "Way" and r["Asset"]}
    rows = [r for r in rows if r["Kind"] == "Way" or (r["Asset"], r["X"], r["Y"], r["Z"]) not in ways]

    if assets.does_asset_exist(LEVEL):
        assert levels.load_level(LEVEL), "could not open " + LEVEL
        for actor in actors.get_all_level_actors():
            if actor.actor_has_tag(TAG):
                actors.destroy_actor(actor)
    else:
        assert levels.new_level(LEVEL), "could not make " + LEVEL
    for row in rows:
        actor = spawn(row)
        if row["Asset"] == "SM_Streetlight":
            lamp_light(actor, row)
    assert levels.save_current_level(), "could not save " + LEVEL

    assert levels.load_level(ROOM), "could not open " + ROOM
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    # Two things in the room's level are in the street's way: the floor left from Unreal's Basic level
    # (80 m wide and 4 m thick, a lid over the street) and the box that stood in for the buildings
    # across the road.
    changed = False
    for actor in actors.get_all_level_actors():
        if not isinstance(actor, unreal.StaticMeshActor) or actor.actor_has_tag(TAG):
            continue
        mesh = actor.static_mesh_component.static_mesh
        if actor.actor_has_tag("Building_Across") or (mesh and mesh.get_name() == "SM_Template_Map_Floor"):
            actors.destroy_actor(actor)
            changed = True
    if not unreal.GameplayStatics.get_streaming_level(world, "L_TallowStreet"):
        assert unreal.EditorLevelUtils.add_level_to_world(world, LEVEL, unreal.LevelStreamingAlwaysLoaded), \
            "could not hang the street on the room's level"
        changed = True
    if changed:
        levels.set_current_level_by_name("L_Studio")
        assert levels.save_current_level(), "could not save " + ROOM
    return f"L_TallowStreet: placed {len(rows)} rows and saved"


result = build()
print(result)
result
