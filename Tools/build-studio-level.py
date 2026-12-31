"""Builds L_Studio, the one-room demo's gray-box room, from the measured floor plan.

The room is split into levels so that two jobs don't save the same file: L_Studio itself has the walls,
the lights and the kitchen, and each file in Tools/studio names what goes in a level of its own
(L_Studio_Grow, L_Studio_Table and so on). Say which to build, by file name, or "room" for L_Studio
itself, or "all". Build only the ones you changed: saving a level again changes its file even when
nothing in it moved.

Run it with the editor closed and no window (importing models in a window on screen has frozen the
whole desktop). One line, from the repository, works in fish too:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript="$PWD/Tools/build-studio-level.py grow" -nullrhi -unattended

docs/level/studio-layout.csv is the one place positions live. Building a level again replaces every
actor this script made in it (they carry the tag FromStudioLayout), so a change you made to one of
those in the editor is lost: change its row in the CSV instead. Actors you added yourself are left alone.
It imports any model the level needs that isn't in Content yet, then saves the level.

Where there's real art for a gray box (Content/FeloniousActivity/Art), DRESSED and COVERED, here and
in Tools/studio, put it on. The CSV still says where each thing is and how much room it takes.
"""

import csv
import pathlib
import re
import runpy
import sys
import types

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
LAYOUT = ROOT / "docs/level/studio-layout.csv"
FOLDER = "/Game/FeloniousActivity/Maps"
LEVEL = FOLDER + "/L_Studio"
TAG = "FromStudioLayout"
# Samples of things that only exist once the plant and the watering are in the game.
# The plant is drawn by the pot itself.
NOT_YET = {"Plant", "Puddle", "WaterStream"}
# The street's own level (Tools/build-city-block.py) has the real buildings across the road.
NOT_YET |= {"Building_Across"}
# Rows of L_Studio itself that do something when the player uses them, and the C++ class that does it.
# A level of its own lists its rows' classes in its file in Tools/studio.
USABLE = {"LightSwitch": "LightToggle"}

ART = "/Game/FeloniousActivity/Art"
# Row: the real model that takes its place, its turn, and how it's sized.
#   "real" keeps the model's own size, "stretch" fills the gray box exactly (turn 0 only),
#   "inside" shrinks or grows it evenly until it fits in the space of what it replaces.
# The last number is a nudge in x, in cm: the bed is narrower than the mattress was, so it
# moves to the wall.
DRESSED = {
    "Radio": ("boombox", 0, "inside", 0),
}
# Rows that keep their shape and get a real surface.
COVERED = {"Floor": "Floor_Planks/MI_Floor_Planks", "Ceiling": "Wall_Plaster/MI_Ceiling_Plaster"}
COVERED.update({name: "Wall_Plaster/MI_Wall_Plaster" for name in (
    "Wall_East", "Wall_West", "Wall_South_Left", "Wall_South_Right", "Wall_South_OverDoor",
    "Wall_North_Left", "Wall_North_Right", "Wall_North_UnderWindow", "Wall_North_OverWindow",
    "Closet_Wall_Side", "Closet_Wall_Front_A", "Closet_Wall_Front_B", "Closet_Header")})

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assets = unreal.EditorAssetLibrary


# Rows the plan draws as size checks, which the game draws itself: the trim tray lays out its own.
DRAWN_BY_THE_GAME = {"Bud", "TrimPile", "Baggie_Filled", "StashJar_Fill", "CashJar_Fill"}


def open_level():
    """Opens L_Studio, with every level already hung on it. True if it had to be made, empty."""
    if assets.does_asset_exist(LEVEL):
        assert levels.load_level(LEVEL), "could not open " + LEVEL
        return False
    assert levels.new_level_from_template(LEVEL, "/Engine/Maps/Templates/Template_Default"), "could not make " + LEVEL
    # Unreal's Basic level brings a floor and a player start of its own. The plan has both.
    for actor in actors.get_all_level_actors():
        if isinstance(actor, (unreal.StaticMeshActor, unreal.PlayerStart)):
            actors.destroy_actor(actor)
    return True


def flat_import():
    """Import straight into the folder. Unreal's default buries each mesh two folders deeper."""
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.set_editor_properties({"asset_type_sub_folders": False, "scene_name_sub_folder": False})
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline)
    return stack


def model(name):
    """The mesh asset for a model in SourceArt, imported the first time."""
    sources = sorted((ROOT / "SourceArt").rglob(name + ".glb"))
    assert len(sources) == 1, f"{name}: expected one .glb in SourceArt, found {len(sources)}"
    folder = "/Game/FeloniousActivity/" + sources[0].parent.relative_to(ROOT / "SourceArt").as_posix()
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(sources[0]), "destination_path": folder,
                                    "automated": True, "save": True, "replace_existing": True,
                                    "options": flat_import()})
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = assets.load_asset(path)
    assert isinstance(mesh, unreal.StaticMesh), f"{name}: no static mesh at {path} after import"
    return mesh


def sound(name):
    """The asset for a .wav in SourceArt, imported the first time."""
    sources = sorted((ROOT / "SourceArt").rglob(name + ".wav"))
    assert len(sources) == 1, f"{name}: expected one .wav in SourceArt, found {len(sources)}"
    folder = "/Game/FeloniousActivity/" + sources[0].parent.relative_to(ROOT / "SourceArt").as_posix()
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(sources[0]), "destination_path": folder,
                                    "automated": True, "save": True})
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = assets.load_asset(path)
    assert isinstance(wave, unreal.SoundWave), f"{name}: no sound at {path} after import"
    return wave


def table(csv_path, row_type, row_name):
    """A row of a data table made from a CSV in Data/. The table is remade on every run, so it matches the CSV."""
    source = ROOT / csv_path
    folder, name = "/Game/FeloniousActivity/Data", source.stem
    factory = unreal.CSVImportFactory()
    settings = factory.get_editor_property("automated_import_settings")
    settings.set_editor_property("import_row_struct", row_type.static_struct())
    factory.set_editor_property("automated_import_settings", settings)
    task = unreal.AssetImportTask()
    task.set_editor_properties({"filename": str(source), "destination_path": folder, "factory": factory,
                                "automated": True, "save": True, "replace_existing": True})
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    loaded = assets.load_asset(f"{folder}/{name}")
    assert isinstance(loaded, unreal.DataTable), f"{name}: the CSV did not import"
    handle = unreal.DataTableRowHandle()
    handle.set_editor_property("data_table", loaded)
    handle.set_editor_property("row_name", row_name)
    return handle


def curve(name):
    """The float curve for a .csv of times and values in SourceArt, imported the first time."""
    sources = sorted((ROOT / "SourceArt").rglob(name + ".csv"))
    assert len(sources) == 1, f"{name}: expected one .csv in SourceArt, found {len(sources)}"
    folder = "/Game/FeloniousActivity/" + sources[0].parent.relative_to(ROOT / "SourceArt").as_posix()
    path = f"{folder}/{name}"
    if not assets.does_asset_exist(path):
        factory = unreal.CSVImportFactory()
        settings = factory.get_editor_property("automated_import_settings")
        settings.set_editor_property("import_type", unreal.CSVImportType.ECSV_CURVE_FLOAT)
        factory.set_editor_property("automated_import_settings", settings)
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(sources[0]), "destination_path": folder, "factory": factory,
                                    "automated": True, "save": True})
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    loaded = assets.load_asset(path)
    assert isinstance(loaded, unreal.CurveFloat), f"{name}: no curve at {path} after import"
    return loaded


def note_number(row, label):
    found = re.search(label + r" (-?\d+(?:\.\d+)?)", row["Note"])
    return float(found.group(1)) if found else None


def light_number(row, label):
    """The number Unreal uses: "PC <label>" where the note has one, or the plan's own."""
    pc = note_number(row, "PC " + label)
    return note_number(row, label) if pc is None else pc


def set_light(component, row):
    component.set_mobility(unreal.ComponentMobility.MOVABLE)
    temperature = light_number(row, "Temperature")
    lumens = light_number(row, "Lumens") or light_number(row, "Intensity")
    assert temperature and lumens, row["Name"] + ": the Note needs a Temperature and Lumens"
    component.set_editor_properties({"use_temperature": True, "temperature": temperature,
                                     "intensity_units": unreal.LightUnits.LUMENS, "intensity": lumens})
    radius = note_number(row, "Attenuation Radius")
    if radius:
        component.set_editor_property("attenuation_radius", radius)
    if isinstance(component, unreal.RectLightComponent):
        component.set_editor_properties({"source_width": float(row["SizeX"]), "source_height": float(row["SizeY"])})
        for label, prop in (("Barn Door Angle", "barn_door_angle"), ("Length", "barn_door_length")):
            value = light_number(row, label)
            if value is not None:
                component.set_editor_property(prop, value)
    elif note_number(row, "Source Radius"):
        component.set_editor_property("source_radius", note_number(row, "Source Radius"))


def spawn(row, usable=None):
    kind, name = row["Kind"], row["Name"]
    where = unreal.Vector(*(float(row[a]) for a in "XYZ"))
    turn = unreal.Rotator(roll=0, pitch=float(row["Pitch"]), yaw=float(row["Yaw"]))
    scale = unreal.Vector(*(float(row["Scale" + a]) for a in "XYZ"))

    if kind == "DirectionalLight":
        # The Basic level's own sun. Only its turn matters.
        sun = next(a for a in actors.get_all_level_actors() if isinstance(a, unreal.DirectionalLight))
        sun.set_actor_rotation(turn, False)
        sun.set_actor_label(name)
        sun.set_folder_path(row["Folder"])
        return sun

    cls = {"Cube": unreal.StaticMeshActor, "Model": unreal.StaticMeshActor,
           "BlockingVolume": unreal.BlockingVolume, "PointLight": unreal.PointLight,
           "RectLight": unreal.RectLight, "PostProcessVolume": unreal.PostProcessVolume,
           "PlayerStart": unreal.PlayerStart, "TargetPoint": unreal.TargetPoint}[kind]
    if usable:
        cls = getattr(unreal, usable)
    actor = actors.spawn_actor_from_class(cls, where, turn)
    assert actor, "could not place " + name
    actor.set_actor_label(name)
    actor.set_folder_path(row["Folder"])
    actor.tags = [TAG, name]  # the name is how code and tests find it

    if kind in ("Cube", "Model"):
        mesh = assets.load_asset("/Engine/BasicShapes/Cube") if kind == "Cube" else model(row["Asset"])
        component = actor.static_mesh_component
        component.set_static_mesh(mesh)
        actor.set_actor_scale3d(scale)
        if name == "Bulb":
            component.set_editor_property("cast_shadow", False)
    elif kind == "BlockingVolume":
        # A new volume's brush is a 200 cm cube, so the wanted size is a scale of it.
        actor.set_actor_scale3d(unreal.Vector(*(float(row["Size" + a]) / 200.0 for a in "XYZ")))
    elif kind in ("PointLight", "RectLight"):
        set_light(actor.get_component_by_class(unreal.LightComponent), row)
    elif kind == "PostProcessVolume":
        actor.set_editor_property("unbound", True)
        settings = actor.get_editor_property("settings")
        for limit in ("min", "max"):
            settings.set_editor_property(f"override_auto_exposure_{limit}_brightness", True)
            settings.set_editor_property(f"auto_exposure_{limit}_brightness", note_number(row, "EV100 both"))
        # docs/level/room-lighting.md: compensation 0. Left alone, the project's own number brightens everything.
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", 0.0)
        actor.set_editor_property("settings", settings)
    elif kind == "PlayerStart":
        actor.set_editor_property("player_start_tag", re.search(r"Player Start Tag: (\w+)", row["Note"]).group(1))
    return actor


def switch(switch_actor, light, what):
    switch_actor.set_editor_properties({
        "lights": [light], "turn_on_prompt": "Turn on " + what, "turn_off_prompt": "Turn off " + what,
        "on_sound": sound("SW_LightSwitch_On"), "off_sound": sound("SW_LightSwitch_Off")})


def art(name):
    """The biggest mesh in a model's folder, given a box to bump into if it has none."""
    meshes = [assets.load_asset(path.split(".")[0]) for path in assets.list_assets(f"{ART}/Models/{name}", recursive=True)]
    meshes = [mesh for mesh in meshes if isinstance(mesh, unreal.StaticMesh)]
    assert meshes, name + ": not in Content/FeloniousActivity/Art. Pull with Git LFS."

    def volume(mesh):
        box = mesh.get_bounding_box()
        return (box.max.x - box.min.x) * (box.max.y - box.min.y) * (box.max.z - box.min.z)

    mesh = max(meshes, key=volume)
    shapes = mesh.get_editor_property("body_setup").get_editor_property("agg_geom")
    if not any(shapes.get_editor_property(kind) for kind in ("box_elems", "sphere_elems", "sphyl_elems", "convex_elems")):
        # Only the editor with a window has this; run without one, the models already carry their boxes.
        editor = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        assert editor, name + ": needs a box to bump into. Run this script in the editor."
        editor.add_simple_collisions(mesh, unreal.ScriptCollisionShapeType.BOX)
        assets.save_loaded_asset(mesh)
    return mesh


def dress(actor, how):
    """Puts the real model where the gray one stands: same middle, same floor or shelf under it."""
    model_name, yaw, sizing, nudge = how
    middle, half = actor.get_actor_bounds(False)
    component = actor.static_mesh_component
    component.set_static_mesh(art(model_name))
    actor.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=yaw), False)
    actor.set_actor_scale3d(unreal.Vector(1, 1, 1))
    _, own = actor.get_actor_bounds(False)
    if sizing == "stretch":
        actor.set_actor_scale3d(unreal.Vector(half.x / own.x, half.y / own.y, half.z / own.z))
    elif sizing == "inside":
        fit = min(half.x / own.x, half.y / own.y, half.z / own.z)
        actor.set_actor_scale3d(unreal.Vector(fit, fit, fit))
    now, size = actor.get_actor_bounds(False)
    at = actor.get_actor_location()
    actor.set_actor_location(unreal.Vector(at.x + middle.x - now.x + nudge, at.y + middle.y - now.y,
                                           at.z + (middle.z - half.z) - (now.z - size.z)), False, False)


def parts():
    """What each file in Tools/studio puts in a level of its own, by the level's name."""
    found = {}
    for path in sorted((ROOT / "Tools/studio").glob("*.py")):
        part = runpy.run_path(str(path))
        found["L_Studio_" + path.stem.capitalize()] = types.SimpleNamespace(
            rows=part["ROWS"], folders=tuple(part.get("FOLDERS", ())), dressed=part.get("DRESSED", {}),
            usable=part.get("USABLE", {}), wire=part.get("wire"))
    return found


def wanted(levels_of_their_own):
    """The levels named after the script, by file name in Tools/studio, "room" or "all"."""
    names = {name.rsplit("_", 1)[1].lower(): name for name in levels_of_their_own}
    names["room"] = "L_Studio"
    asked = sys.argv[1:]
    assert asked and all(a == "all" or a in names for a in asked), \
        f"say which level to build: all, {', '.join(sorted(names))}. Got {asked}"
    return set(names.values()) if "all" in asked else {names[a] for a in asked}


def level_of(actor):
    """The name of the level an actor is saved in."""
    return actor.get_outer().get_outer().get_name()


def hang(name):
    """Makes the level's file if it isn't there yet and hangs it on L_Studio, then loads it for good."""
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if unreal.GameplayStatics.get_streaming_level(world, name):
        return False
    path = f"{FOLDER}/{name}"
    utils, always = unreal.EditorLevelUtils, unreal.LevelStreamingAlwaysLoaded
    if assets.does_asset_exist(path):
        assert utils.add_level_to_world(world, path, always), "could not hang " + name
    else:
        assert utils.create_new_streaming_level(always, path, False), "could not make " + name
    return True


def make_current(name):
    assert levels.set_current_level_by_name(name), "could not switch to " + name


def read_rows():
    with open(LAYOUT, newline="", encoding="utf-8") as file:
        rows = [r for r in csv.DictReader(file) if r["Version"] == "1" and r["Name"] not in NOT_YET and r["Name"] not in DRAWN_BY_THE_GAME]
    previous = None
    for row in rows:
        # A light whose note says "Same settings" takes them from the light above it.
        if "Same settings" in row["Note"]:
            row["Note"] = previous["Note"]
        previous = row
    return rows


def build():
    others = parts()
    building = wanted(others)
    rows = read_rows()
    home = {}  # which level each row goes in
    for row in rows:
        claims = [name for name, part in others.items()
                  if row["Name"] in part.rows or row["Folder"].startswith(part.folders or ("\0",))]
        assert len(claims) <= 1, f"{row['Name']}: claimed by {claims}"
        home[row["Name"]] = claims[0] if claims else "L_Studio"
    for name, part in others.items():
        missing = [r for r in part.rows if r not in home]
        assert not missing, f"{name}: no row in studio-layout.csv for {missing}"

    changed = set()
    if open_level():
        # A new L_Studio is empty, so all of it is built, and the street goes back on it.
        building = {"L_Studio", *others}
        if assets.does_asset_exist(f"{FOLDER}/L_TallowStreet") and hang("L_TallowStreet"):
            changed.add("L_Studio")

    def hang_parts():
        """Hangs each level that has a file or is about to be built. Its own file is saved only if it's built."""
        for name in sorted(others):
            if (name in building or assets.does_asset_exist(f"{FOLDER}/{name}")) and hang(name):
                changed.add("L_Studio")

    hang_parts()
    made = [actor for actor in actors.get_all_level_actors() if actor.actor_has_tag(TAG)]
    # One saved where its row no longer belongs (the row moved, or this L_Studio is from before the
    # split): both levels are built, or it would end up twice or nowhere.
    for actor in made:
        belongs, where = home.get(str(actor.tags[1])), level_of(actor)
        if belongs and belongs != where and not {belongs, where} <= building:
            print(f"also building {belongs} and {where}: {actor.tags[1]} has moved")
            building |= {belongs, where}
    hang_parts()
    for actor in made:
        if level_of(actor) in building:
            changed.add(level_of(actor))
            actors.destroy_actor(actor)

    count = 0
    for level in sorted(building):
        part = others.get(level)  # None for L_Studio, and for a level whose file in Tools/studio is gone
        here = level == "L_Studio"
        usable = part.usable if part else USABLE if here else {}
        dressed = part.dressed if part else DRESSED if here else {}
        make_current(level)
        placed = {}
        for row in rows:
            name = row["Name"]
            if home[name] != level:
                continue
            placed[name] = spawn(row, usable.get(name))
            if name in dressed:
                dress(placed[name], dressed[name])
            if name in COVERED:
                surface = COVERED[name]
                material = assets.load_asset(f"{ART}/Surfaces/{surface}")
                assert material, surface + ": not in Content/FeloniousActivity/Art"
                placed[name].static_mesh_component.set_material(0, material)
        kit = types.SimpleNamespace(model=model, sound=sound, curve=curve, table=table, switch=switch)
        if here:
            switch(placed["LightSwitch"], placed["Bulb_Light"], "the ceiling light")
        elif part and part.wire:
            part.wire(placed, kit)
        count += len(placed)
        changed.add(level)

    for level in sorted(changed):
        make_current(level)
        assert levels.save_current_level(), "could not save " + level
    return f"placed {count} rows and saved {', '.join(sorted(changed))}"


result = build()
print(result)
result
