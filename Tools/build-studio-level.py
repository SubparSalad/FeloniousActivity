"""Builds L_Studio, the one-room demo's gray-box room, from the measured floor plan.

Run it with the editor closed and no window (importing models in a window on screen has frozen the
whole desktop). One line, from the repository, works in fish too:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-studio-level.py -nullrhi -unattended

docs/level/studio-layout.csv is the one place positions live. Running this again replaces every
actor it made before (they carry the tag FromStudioLayout), so a change you made to one of those
in the editor is lost: change its row in the CSV instead. Actors you added yourself are left alone.
It imports any model the level needs that isn't in Content yet, then saves the level.

Where there's real art for a gray box (Content/FeloniousActivity/Art), DRESSED and COVERED below
put it on. The CSV still says where each thing is and how much room it takes.
"""

import csv
import pathlib
import re

import unreal

ROOT = pathlib.Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
LAYOUT = ROOT / "docs/level/studio-layout.csv"
LEVEL = "/Game/FeloniousActivity/Maps/L_Studio"
TAG = "FromStudioLayout"
CLOCK = (4, 20)  # The time the wall clock shows.
# Samples of things that only exist once the plant and the watering are in the game.
# The plant is drawn by the pot itself.
NOT_YET = {"Plant", "Puddle", "WaterStream"}
# The street's own level (Tools/build-city-block.py) has the real buildings across the road.
NOT_YET |= {"Building_Across"}
# Rows that do something when the player uses them, and the C++ class that does it.
USABLE = {"Closet_Door": "StudioDoor", "FrontDoor": "PeepholeDoor", "LightSwitch": "LightToggle",
          "GrowLamp": "LightToggle", "Pot": "PottedPlant", "TrimTray": "TrimTray",
          "StarterKit_Box": "SeedBox"}

ART = "/Game/FeloniousActivity/Art"
# Row: the real model that takes its place, its turn, and how it's sized.
#   "real" keeps the model's own size, "stretch" fills the gray box exactly (turn 0 only),
#   "inside" shrinks or grows it evenly until it fits in the space of what it replaces.
# The last number is a nudge in x, in cm: the bed is narrower than the mattress was, so it
# moves to the wall.
DRESSED = {
    "Mattress": ("vintage_day_bed", 90, "real", -27),
    "Table": ("wooden_table_02", 0, "stretch", 0),
    "Radio": ("boombox", 0, "inside", 0),
    "WateringCan": ("watering_can_metal_01", -90, "real", 0),
    "SoilBag": ("compost_bag_02", 0, "stretch", 0),
    "StarterKit_Box": ("cardboard_box_01", 0, "inside", 0),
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
DRAWN_BY_THE_GAME = {"Bud", "TrimPile"}


def open_level():
    if assets.does_asset_exist(LEVEL):
        assert levels.load_level(LEVEL), "could not open " + LEVEL
        return
    assert levels.new_level_from_template(LEVEL, "/Engine/Maps/Templates/Template_Default"), "could not make " + LEVEL
    # Unreal's Basic level brings a floor and a player start of its own. The plan has both.
    for actor in actors.get_all_level_actors():
        if isinstance(actor, (unreal.StaticMeshActor, unreal.PlayerStart)):
            actors.destroy_actor(actor)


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


def spawn(row):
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
    if name in USABLE:
        cls = getattr(unreal, USABLE[name])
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


def wire(placed):
    """Gives the things the player can use their lights, sounds, words and meshes."""
    click_on, click_off = sound("SW_LightSwitch_On"), sound("SW_LightSwitch_Off")
    placed["Closet_Door"].set_editor_properties({
        "shut_yaw": -90, "open_yaw": -165, "open_prompt": "Open the closet", "shut_prompt": "Close the closet",
        "open_sound": sound("SW_Spot_Creak_01"), "shut_sound": sound("SW_Spot_Creak_02")})
    # 8 degrees is a 14 cm gap: as far as the chain lets it go.
    placed["FrontDoor"].set_editor_properties({
        "shut_yaw": 0, "open_yaw": 8, "swing_speed": 40,
        "open_prompt": "Open the door on the chain", "shut_prompt": "Shut the door",
        "open_sound": sound("SW_FrontDoor_Open"), "shut_sound": sound("SW_FrontDoor_Close")})
    for switch, light, what in (("LightSwitch", "Bulb_Light", "the ceiling light"),
                                ("GrowLamp", "Closet_GrowLight", "the grow lamp")):
        placed[switch].set_editor_properties({
            "lights": [placed[light]], "turn_on_prompt": "Turn on " + what, "turn_off_prompt": "Turn off " + what,
            "on_sound": click_on, "off_sound": click_off})
    pot = placed["Pot"]
    pot.static_mesh_component.set_static_mesh(model("SM_Pot_Fabric11L_Empty"))
    # Only the meshes are set: each stage's size limits come from the pot's C++.
    stages = {}
    for stage in ("Seedling", "Vegetative", "Flowering", "Ripe"):
        meshes = pot.get_editor_property(stage.lower())
        meshes.set_editor_properties({"well": model("SM_Plant_" + stage),
                                      **{trouble.lower(): model(f"SM_Plant_{stage}_{trouble}")
                                         for trouble in ("Thirsty", "Hungry", "Burnt")}})
        stages[stage.lower()] = meshes
    pot.set_editor_properties({
        "empty_pot": model("SM_Pot_Fabric11L_Empty"), "filled_pot": model("SM_Pot_Fabric11L"),
        "dead_plant": model("SM_Plant_Dead"), "overripe_plant": model("SM_Plant_Overripe"),
        "stream_mesh": model("SM_WaterStream"), "puddle_mesh": model("SM_Puddle"), "pour_sound": sound("SW_PourWater_Start"), "lamp": placed["GrowLamp"],
        "lamp_row": table("Data/Growing/DT_Equipment.csv", unreal.EquipmentRow, "Lamp_GC75"), **stages})
    # The big strain: the same stages on their own models, and a lamp that can be raised for it.
    for stage in ("Vegetative", "Flowering", "Ripe"):
        name = "tall_" + stage.lower()
        meshes = pot.get_editor_property(name)
        meshes.set_editor_properties({"well": model("SM_Plant_Tall_" + stage),
                                      **{trouble.lower(): model(f"SM_Plant_Tall_{stage}_{trouble}")
                                         for trouble in ("Thirsty", "Hungry", "Burnt")}})
        pot.set_editor_property(name, meshes)
    for name in ("GrowLamp", "LampHanger"):
        placed[name].static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    box = placed["StarterKit_Box"]
    box.set_editor_properties({
        "quick_seed": table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "ShortNotice"),
        "tall_seed": table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "RentParty")})
    pot.set_editor_properties({"tall_overripe": model("SM_Plant_Tall_Overripe"), "seeds": box,
                               "hanger": placed["LampHanger"]})
    tray = placed["TrimTray"]
    tray.set_editor_properties({"pot": pot, "trim_pile_mesh": model("SM_TrimPile"), "bud_mesh": model("SM_Bud")})
    pot.set_editor_property("tray", tray)
    growth = pot.get_component_by_class(unreal.PlantGrowthComponent)
    growth.set_editor_property("strain", table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "ShortNotice"))
    growth.set_editor_property("rules", table("Data/Growing/DT_PlantRules.csv", unreal.PlantRulesRow, "VersionOne"))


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


def dress(actor, name):
    """Puts the real model where the gray one stands: same middle, same floor or shelf under it."""
    model_name, yaw, sizing, nudge = DRESSED[name]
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


def set_clock(placed):
    """Turns the two hands, about the axis out of the clock's face, to CLOCK."""
    math = unreal.MathLibrary
    hours, minutes = CLOCK
    for name, degrees in (("WallClock_HourHand", (hours % 12) * 30 + minutes * 0.5),
                          ("WallClock_MinuteHand", minutes * 6)):
        hand = placed[name]
        # In the mesh a hand points to 12 along its long axis and floats in front of the pivot,
        # out of the face. Read both directions from the mesh, so the import's axes don't matter.
        box = hand.static_mesh_component.static_mesh.get_bounding_box()
        center = [(box.max.x + box.min.x) / 2, (box.max.y + box.min.y) / 2, (box.max.z + box.min.z) / 2]
        size = [box.max.x - box.min.x, box.max.y - box.min.y, box.max.z - box.min.z]
        long_axis = size.index(max(size))
        face_axis = max((i for i in range(3) if i != long_axis), key=lambda i: abs(center[i]))
        turn = hand.get_actor_rotation()
        axes = []
        for axis in (long_axis, face_axis):
            local = [0.0, 0.0, 0.0]
            local[axis] = 1.0 if center[axis] > 0 else -1.0
            axes.append(math.greater_greater_vector_rotator(unreal.Vector(*local), turn))
        twelve, out = axes
        # The viewer looks against `out`; their right hand side is up x forward.
        right = math.cross_vector_vector(twelve, unreal.Vector(-out.x, -out.y, -out.z))
        angle = math.deg_cos(degrees), math.deg_sin(degrees)
        want = unreal.Vector(twelve.x * angle[0] + right.x * angle[1],
                             twelve.y * angle[0] + right.y * angle[1],
                             twelve.z * angle[0] + right.z * angle[1])
        for signed in (degrees, -degrees):
            spin = math.rotator_from_axis_and_angle(out, signed)
            got = math.greater_greater_vector_rotator(twelve, spin)
            if math.dot_vector_vector(got, want) > 0.999:
                hand.set_actor_rotation(math.compose_rotators(turn, spin), False)
                break
        else:
            raise AssertionError(name + ": could not turn the hand to the time")


def build():
    with open(LAYOUT, newline="", encoding="utf-8") as file:
        rows = [r for r in csv.DictReader(file) if r["Version"] == "1" and r["Name"] not in NOT_YET and r["Name"] not in DRAWN_BY_THE_GAME]
    previous = None
    for row in rows:
        # A light whose note says "Same settings" takes them from the light above it.
        if "Same settings" in row["Note"]:
            row["Note"] = previous["Note"]
        previous = row
    open_level()
    for actor in actors.get_all_level_actors():
        if actor.actor_has_tag(TAG):
            actors.destroy_actor(actor)
    placed = {row["Name"]: spawn(row) for row in rows}
    for name, actor in placed.items():
        if name in DRESSED:
            dress(actor, name)
        if name in COVERED:
            surface = COVERED[name]
            material = assets.load_asset(f"{ART}/Surfaces/{surface}")
            assert material, surface + ": not in Content/FeloniousActivity/Art"
            actor.static_mesh_component.set_material(0, material)
    rule = unreal.AttachmentRule.KEEP_WORLD
    placed["Closet_GrowLight"].attach_to_actor(placed["GrowLamp"], "", rule, rule, rule, False)
    set_clock(placed)
    wire(placed)
    assert levels.save_current_level(), "could not save the level"
    return f"L_Studio: placed {len(placed)} rows and saved"


result = build()
print(result)
result
