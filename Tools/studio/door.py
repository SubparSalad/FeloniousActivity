"""The front door's level, L_Studio_Door: the door, its chain, the hallway behind it and who comes to it."""

import unreal

ROWS = ["FrontDoor", "DoorChain", "DoorGap_Light"]
FOLDERS = ["Hallway/"]  # every row of the hallway belongs here too
USABLE = {"FrontDoor": "PeepholeDoor"}

# Where the head and the giving hand go on each body, in cm: the rows in SourceArt/later-models.md, "Version 1".
VISITORS = {
    "Lenny": {"head": (0, 6, 148), "hand": (-1, 33, 111)},
    "Kai": {"head": (0, 1, 147), "hand": (-4, 20, 90)},
    "Nadia": {"head": (0, 0, 140), "hand": (11, 29, 111)},
}


def look(name, kit):
    visitor = unreal.VisitorLook()
    visitor.set_editor_properties({
        "person": name, "body": kit.model(f"SM_Visitor_{name}"), "head": kit.model(f"SM_Visitor_{name}_Head"),
        "head_at": unreal.Vector(*VISITORS[name]["head"]), "hand_at": unreal.Vector(*VISITORS[name]["hand"]),
        "knocks": [kit.sound(f"SW_Knock_{name}_{take}") for take in ("01", "02")],
        "shake": kit.curve(f"Curve_FrontDoor_Knock_{name}")})
    return visitor


def wire(placed, kit):
    # 8 degrees is a 14 cm gap: as far as the chain lets it go.
    placed["FrontDoor"].set_editor_properties({
        "shut_yaw": 0, "open_yaw": 8, "swing_speed": 40,
        "open_prompt": "Open the door on the chain", "shut_prompt": "Shut the door",
        "open_sound": kit.sound("SW_FrontDoor_Open"), "shut_sound": kit.sound("SW_FrontDoor_Close")})
    visits = placed["FrontDoor"].get_component_by_class(unreal.DoorVisitsComponent)
    visits.set_editor_properties({
        "looks": [look(name, kit) for name in VISITORS],
        "people": kit.table("Data/Hallway/DT_HallPeople.csv", unreal.HallPersonRow, "Lenny").data_table,
        "scenes": kit.table("Data/Story/DT_StoryScenes.csv", unreal.StorySceneRow, "Lenny_FirstDoor_01").data_table,
        "cash": kit.model("SM_Cash_Fold")})
