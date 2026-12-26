"""Builds L_TallowStreet, the gray-box city block around the demo room, and hangs it on L_Studio.

The block is a level of its own, so this job and the room's job never save the same file.
Run it with the editor closed and no window. One line, from the repository, works in fish too:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-city-block.py -nullrhi -unattended

Positions live in two tables: docs/level/street-layout.csv (Tallow Street, made by
Tools/make-street-kit.py) and docs/level/city-block.csv (the streets round the back, the walls of
buildings, the lamps and the ways through). Running this again replaces every actor it made before,
so a change made in the editor is lost: change the table instead. To put a real model in place of a
gray one, change the row's Asset.

The real street art (Content/FeloniousActivity/Art) is laid over the gray pieces: the gray piece stays
where it is and is still what you bump into, and the art on top has nothing to bump into. Which gray
piece wears what is in dress() below; loose things with no gray piece are in docs/level/city-dressing.csv.
"""

import csv
import pathlib
import re
import zlib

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
    """An orange pool under a street lamp: a cone down to the ground, and a little glow in the head of
    the lamp you see."""
    head = unreal.Vector(0, 0, 387 * 1.6 - 50)
    for suffix, kind, lumens in (("_Light", unreal.PointLight, 500), ("_Pool", unreal.SpotLight, 3500)):
        light = actors.spawn_actor_from_class(kind, lamp.get_actor_location() + head,
                                              unreal.Rotator(roll=0, pitch=-90, yaw=0))
        light.set_actor_label(row["Name"] + suffix)
        light.set_folder_path("City/Lamps")
        light.tags = [TAG, "StreetLamp"]  # DayLight.cpp puts these out by day
        component = light.get_component_by_class(unreal.LightComponent)
        component.set_mobility(unreal.ComponentMobility.MOVABLE)
        component.set_editor_properties({"use_temperature": True, "temperature": 2200,
                                         "intensity_units": unreal.LightUnits.LUMENS, "intensity": lumens,
                                         "attenuation_radius": 1300})
        if kind == unreal.SpotLight:
            component.set_editor_properties({"inner_cone_angle": 40, "outer_cone_angle": 68})


ART = "/Game/FeloniousActivity/Art"
# Upper floors pick from these: a wall with a hole, and the frame and glass that fill it.
WINDOWS = ["centered_small_01", "centered_small_02", "centered_large_01", "offset_small_01", "offset_small_03"]
art_meshes = {}
# A few windows have someone up behind them. The materials come from Tools/build-daylight.py.
LIGHTS_ON = ["M_Window_Warm", "M_Window_Warm", "M_Window_Pale"]


def art(folder):
    """Every mesh of one downloaded model, by name."""
    if folder not in art_meshes:
        found = {}
        for path in assets.list_assets(f"{ART}/Models/{folder}", True):
            mesh = assets.load_asset(path.split(".")[0])
            if isinstance(mesh, unreal.StaticMesh):
                found[mesh.get_name()] = mesh
        assert found, "no meshes for " + folder
        art_meshes[folder] = found
    return art_meshes[folder]


def put(mesh, origin, yaw, offset=(0, 0, 0), scale=(1, 1, 1), material=None, shadow=True):
    """A piece of art at `offset` in the frame of (origin, yaw). Only for looking at."""
    turn = unreal.Rotator(roll=0, pitch=0, yaw=yaw)
    where = origin + unreal.MathLibrary.greater_greater_vector_rotator(unreal.Vector(*offset), turn)
    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor, where, turn)
    actor.set_folder_path("City/Art")
    actor.tags = [TAG]
    component = actor.static_mesh_component
    component.set_static_mesh(mesh)
    component.set_collision_profile_name("NoCollision")
    component.set_editor_property("cast_shadow", shadow)
    if material:
        component.set_material(0, material)
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def light_up(pane, glow):
    """Someone is up behind this window: its glass glows. DayLight.cpp gives it its glass back by day."""
    material = assets.load_asset(f"/Game/FeloniousActivity/Environment/DayLight/{glow}")
    assert material, "run Tools/build-daylight.py first"
    component = pane.static_mesh_component
    glass = [i for i, slot in enumerate(component.static_mesh.static_materials)
             if "glass" in slot.material_interface.get_name()]
    assert glass, "no glass on " + component.static_mesh.get_name()
    for i in glass:
        component.set_material(i, material)
    pane.tags = [TAG, "NightWindow"]


def tile(origin, yaw, along, up, width, height, out, window, backing=None):
    """One facade panel, `width` by `height`, its left foot `along` the wall and `up` it. The kit is
    300 cm square and each piece sits somewhere of its own, so it is moved by its own corner."""
    kit = art("modular_urban_apartments_facade")
    wall = kit["wall_window_" + window if window else "wall_standard_standard_01"]
    low = wall.get_bounding_box().min
    size = (width / 300, 1, height / 300)
    offset = (along - low.x * size[0], out, up - low.z * size[2])
    put(wall, origin, yaw, offset, size)
    if window:
        pane = put(kit["window_" + window], origin, yaw, offset, size)
        n = pick("lit", round(origin.x), round(origin.y), round(origin.z), round(along), round(up))
        if n % 6 == 0:
            light_up(pane, LIGHTS_ON[n // 6 % len(LIGHTS_ON)])
        if backing:  # dark behind the glass, where the hidden gray piece was
            put(assets.load_asset("/Engine/BasicShapes/Cube"), origin, yaw, (along + width / 2, -26, up + height / 2),
                (width / 100, 0.02, height / 100), backing)


def pick(*key):
    return zlib.crc32(repr(key).encode())


def dress(actor, row, dark):
    """Lays the real art over one gray piece."""
    name, asset = row["Name"], row["Asset"]
    component = actor.static_mesh_component
    origin, yaw = actor.get_actor_location(), float(row["Yaw"])
    scale = [float(row["Scale" + a]) for a in "XYZ"]
    if name.startswith("Building_"):
        # A dark box with a front hung 26 cm out from it, so the window frames have room to sit back.
        component.set_material(0, dark)
        half = [s * 50 for s in scale]
        side = name.split("_")[1]
        corner, face, length = {
            "West": ((half[0], half[1]), -90, half[1] * 2), "East": ((-half[0], -half[1]), 90, half[1] * 2),
            "South": ((-half[0], half[1]), 0, half[0] * 2), "North": ((half[0], -half[1]), 180, half[0] * 2)}[side]
        foot = origin + unreal.Vector(corner[0], corner[1], -half[2])
        across, floors = max(1, round(length / 300)), max(1, round(half[2] * 2 / 300))
        for i in range(across):
            for j in range(floors):
                n = pick(name, i, j)
                window = WINDOWS[n % len(WINDOWS)] if j and n % 7 else None
                tile(foot, face, i * length / across, j * half[2] * 2 / floors, length / across,
                     half[2] * 2 / floors, 26, window)
    elif row["Kind"] == "Model" and asset in ("SM_Walk_Wall", "SM_Walk_Window"):
        box = component.static_mesh.get_bounding_box()
        window = WINDOWS[pick(name) % len(WINDOWS)] if asset == "SM_Walk_Window" else None
        actor.set_actor_hidden_in_game(True)
        tile(origin, yaw, box.min.x * scale[0], box.min.z * scale[2], (box.max.x - box.min.x) * scale[0],
             (box.max.z - box.min.z) * scale[2], 1, window, dark)
    elif asset == "SM_Car":
        actor.set_actor_hidden_in_game(True)
        for mesh in art("covered_car").values():
            put(mesh, origin, yaw)
    elif asset == "SM_Streetlight":
        actor.set_actor_hidden_in_game(True)
        put(art("street_lamp_01")["street_lamp_01"], origin, yaw, scale=(1.6, 1.6, 1.6), shadow=False)
    elif asset == "SM_Street_Fence":
        actor.set_actor_hidden_in_game(True)
        kit = art("modular_chainlink_fence")
        for i in range(2):  # two panels of 150 cm fill one gray run of 300
            put(kit["modular_chainlink_fence_double"], origin, yaw, (i * 150 + 195 * 0.785, -4, -5), (0.785, 1, 0.844))
            put(kit["modular_chainlink_fence_post"], origin, yaw, (i * 150 + 100, 96, 0), (1, 1, 0.8))
    else:
        for i in range(component.get_num_materials()):
            worn = component.get_material(i)
            for gray, real in (("Asphalt", "Street_Asphalt"), ("Concrete", "Street_Concrete")):
                if worn and worn.get_name().endswith(gray):
                    component.set_material(i, assets.load_asset(f"{ART}/Surfaces/{real}/MI_{real}"))


def loose(row):
    """A row of city-dressing.csv: every mesh of the model whose name starts with Part, together."""
    origin = unreal.Vector(*(float(row[a]) for a in "XYZ"))
    found = [m for name, m in art(row["Model"]).items() if re.fullmatch(row["Part"], name)]
    assert found, "nothing matches " + row["Part"]
    for mesh in found:
        put(mesh, origin, float(row["Yaw"]))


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
    dark = model("SM_Car").get_material(1)  # the gray kit's darkest paint
    for row in rows:
        actor = spawn(row)
        if row["Kind"] != "Way":
            dress(actor, row, dark)
        if row["Asset"] == "SM_Streetlight":
            lamp_light(actor, row)
    for row in read("city-dressing.csv"):
        loose(row)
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
