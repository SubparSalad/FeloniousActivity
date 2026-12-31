"""The table's level, L_Studio_Table: the table and what is used on it to weigh, bag and be paid.

The stash jar is here too: it starts in the closet and is weighed from on the table.
"""

import unreal

ROWS = ["Table", "Scale", "Baggie_Empty", "BaggieBox", "StashJar", "CashJar", "Cash_Bill", "Cash_Fold"]
DRESSED = {"Table": ("wooden_table_02", 0, "stretch", 0)}
USABLE = {"Scale": "PocketScale", "StashJar": "StashJar", "CashJar": "CashJar"}


def wire(placed, kit):
    """Gives the scale and the stash jar their tables, meshes, sounds and names in the save, and the cash jar
    what goes in it."""
    rules = kit.table("Data/Core/DT_GameRules.csv", unreal.GameRulesRow, "VersionOne")
    strains = kit.table("Data/Growing/DT_PlantStrains.csv", unreal.PlantStrainRow, "ShortNotice").get_editor_property("data_table")
    plant_rules = kit.table("Data/Growing/DT_PlantRules.csv", unreal.PlantRulesRow, "VersionOne")
    equipment = kit.table("Data/Growing/DT_Equipment.csv", unreal.EquipmentRow, "Scale_Pocket").get_editor_property("data_table")

    def gear(name):
        return unreal.DataTableRowHandle(data_table=equipment, row_name=name)

    scale = placed["Scale"]
    scale.set_editor_properties({
        "bud_mesh": kit.model("SM_Bud"), "bag_mesh": kit.model("SM_Baggie_Filled"), "strains": strains,
        "customers": kit.table("Data/Economy/DT_Customers.csv", unreal.CustomerRow, "Lenny").get_editor_property("data_table"),
        "tap_sounds": [kit.sound(f"SW_Scale_Tap_0{n}") for n in (1, 2, 3)],
        "seal_sounds": [kit.sound(f"SW_BagSeal_0{n}") for n in (1, 2, 3)]})
    scale.get_component_by_class(unreal.WeighingComponent).set_editor_properties({
        "game_rules": rules, "scale_row": gear("Scale_Pocket"), "baggie_row": gear("Baggies_100"),
        "craft_rules": kit.table("Data/Crafting/DT_CraftRules.csv", unreal.CraftRulesRow, "VersionOne"),
        "weigh_step": kit.table("Data/Crafting/DT_RecipeSteps.csv", unreal.RecipeStepRow, "Bag_Zip_1"),
        "package_sizes": kit.table("Data/Economy/DT_PackageSizes.csv", unreal.PackageSizeRow, "Gram").get_editor_property("data_table"),
        "save_and_load": True, "save_id": "Scale"})

    jar = placed["StashJar"]
    jar.set_editor_properties({
        "game_rules": rules, "strains": strains, "plant_rules": plant_rules, "lamp_row": gear("Lamp_GC75"),
        "buds_mesh": kit.model("SM_StashJar_Fill")})
    jar.get_component_by_class(unreal.ProductBatchComponent).set_editor_properties({
        "rules_table": plant_rules.get_editor_property("data_table"), "save_and_load": True, "save_id": "StashJar"})

    placed["CashJar"].set_editor_properties({
        "fill_mesh": kit.model("SM_CashJar_Fill"),
        "count_sounds": [kit.sound(f"SW_CashCount_0{n}") for n in (1, 2, 3)]})
