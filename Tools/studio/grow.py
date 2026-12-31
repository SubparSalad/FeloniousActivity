"""The grow corner's level, L_Studio_Grow: the closet's door, the pot and lamp, the seeds and the trimming.

The pot, the seed box, the tray and the lamp point at each other, and Unreal keeps such a link only
between things in the same level, so they stay together here.
"""

import unreal

ROWS = ["Closet_Door", "Closet_GrowLight", "Pot", "LampHanger", "GrowLamp",
        "Outlet", "LampPlug", "Cord_Wall", "Cord_Turn", "Cord_Closet",
        "StarterKit_Box", "SeedPacket", "TrimTray", "TrimScissors"]
DRESSED = {"StarterKit_Box": ("cardboard_box_01", 0, "inside", 0)}
USABLE = {"Closet_Door": "StudioDoor", "GrowLamp": "LightToggle", "Pot": "PottedPlant",
          "TrimTray": "TrimTray", "StarterKit_Box": "SeedBox"}


def wire(placed, kit):
    """Gives the closet's things their lights, sounds, words, meshes and tables."""
    placed["Closet_Door"].set_editor_properties({
        "shut_yaw": -90, "open_yaw": -165, "open_prompt": "Open the closet", "shut_prompt": "Close the closet",
        "open_sound": kit.sound("SW_ClosetCreak_Long"), "shut_sound": kit.sound("SW_ClosetCreak_Short")})
    kit.switch(placed["GrowLamp"], placed["Closet_GrowLight"], "the grow lamp")
    pot = placed["Pot"]
    pot.static_mesh_component.set_static_mesh(kit.model("SM_Pot_Fabric11L_Empty"))
    # Only the meshes are set: each stage's size limits come from the pot's C++.
    stages = {}
    for stage in ("Seedling", "Vegetative", "Flowering", "Ripe"):
        meshes = pot.get_editor_property(stage.lower())
        meshes.set_editor_properties({"well": kit.model("SM_Plant_" + stage),
                                      **{trouble.lower(): kit.model(f"SM_Plant_{stage}_{trouble}")
                                         for trouble in ("Thirsty", "Hungry", "Burnt")}})
        stages[stage.lower()] = meshes
    pot.set_editor_properties({
        "empty_pot": kit.model("SM_Pot_Fabric11L_Empty"), "filled_pot": kit.model("SM_Pot_Fabric11L"),
        "dead_plant": kit.model("SM_Plant_Dead"), "overripe_plant": kit.model("SM_Plant_Overripe"),
        "stream_mesh": kit.model("SM_WaterStream"), "puddle_mesh": kit.model("SM_Puddle"),
        "pour_sound": kit.sound("SW_PourWater_Start"), "lamp": placed["GrowLamp"],
        "lamp_row": kit.table("Data/Growing/DT_Equipment.csv", unreal.EquipmentRow, "Lamp_GC75"), **stages})
    # The big strain: the same stages on their own models, and a lamp that can be raised for it.
    for stage in ("Vegetative", "Flowering", "Ripe"):
        name = "tall_" + stage.lower()
        meshes = pot.get_editor_property(name)
        meshes.set_editor_properties({"well": kit.model("SM_Plant_Tall_" + stage),
                                      **{trouble.lower(): kit.model(f"SM_Plant_Tall_{stage}_{trouble}")
                                         for trouble in ("Thirsty", "Hungry", "Burnt")}})
        pot.set_editor_property(name, meshes)
    for name in ("GrowLamp", "LampHanger"):
        placed[name].static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    box = placed["StarterKit_Box"]
    box.set_editor_properties({
        "quick_seed": kit.table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "ShortNotice"),
        "tall_seed": kit.table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "RentParty")})
    pot.set_editor_properties({"tall_overripe": kit.model("SM_Plant_Tall_Overripe"), "seeds": box,
                               "hanger": placed["LampHanger"]})
    tray = placed["TrimTray"]
    tray.set_editor_properties({"pot": pot, "trim_pile_mesh": kit.model("SM_TrimPile"), "bud_mesh": kit.model("SM_Bud")})
    pot.set_editor_property("tray", tray)
    # What the scale takes out of the tray is saved with the bag, so the tray is saved too.
    tray.get_component_by_class(unreal.ProductBatchComponent).set_editor_properties({
        "rules_table": kit.table("Data/Growing/DT_PlantRules.csv", unreal.PlantRulesRow, "VersionOne").get_editor_property("data_table"),
        "save_and_load": True, "save_id": "TrimTray"})
    # The can is in the carry level, so the pot finds it by its tag.
    pot.set_editor_property("watering_can_tag", "WateringCan")
    growth = pot.get_component_by_class(unreal.PlantGrowthComponent)
    # The plant is saved with the run, so a night slept through is still there after the game is closed.
    growth.set_editor_properties({"save_and_load": True, "save_id": "Pot"})
    growth.set_editor_property("strain", kit.table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "ShortNotice"))
    growth.set_editor_property("rules", kit.table("Data/Growing/DT_PlantRules.csv", unreal.PlantRulesRow, "VersionOne"))
    rule = unreal.AttachmentRule.KEEP_WORLD
    placed["Closet_GrowLight"].attach_to_actor(placed["GrowLamp"], "", rule, rule, rule, False)
