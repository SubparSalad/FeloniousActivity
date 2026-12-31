"""The phone's level, L_Studio_Phone."""

import unreal

ROWS = ["Phone"]
USABLE = {"Phone": "PhoneHandset"}

# The tables the phone reads by name (PhoneComponent.cpp, PhoneUserComponent.cpp): file, row type, a row in it.
TABLES = [("Data/Core/DT_GameRules.csv", "GameRulesRow", "VersionOne"),
          ("Data/Economy/DT_Customers.csv", "CustomerRow", "Lenny"),
          ("Data/Economy/DT_PackageSizes.csv", "PackageSizeRow", "Gram"),
          ("Data/Economy/DT_GradePrices.csv", "GradePriceRow", "Exotic"),
          ("Data/Story/DT_Barks.csv", "BarkRow", "Lenny_FirstOrder_01"),
          ("Data/Story/DT_Characters.csv", "StoryCharacterRow", "Player")]


def wire(placed, kit):
    for csv_path, row_type, row_name in TABLES:
        kit.table(csv_path, getattr(unreal, row_type), row_name)
    placed["Phone"].set_editor_property("buzz_sounds", [kit.sound(f"SW_PhoneBuzz_{take:02d}") for take in (1, 2, 3)])
