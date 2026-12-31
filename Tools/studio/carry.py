"""The level of the things to pick up and carry, L_Studio_Carry."""

ROWS = ["WateringCan", "SoilBag"]
DRESSED = {"WateringCan": ("watering_can_metal_01", -90, "real", 0),
           "SoilBag": ("compost_bag_02", 0, "stretch", 0)}
USABLE = {"WateringCan": "Holdable"}


def wire(placed, kit):
    """Gives the things to carry the name their prompts use."""
    placed["WateringCan"].set_editor_property("name", "watering can")
