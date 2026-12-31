"""The bed's level, L_Studio_Bed."""

import unreal

ROWS = ["Mattress"]
# The bed is narrower than the mattress was, so it moves to the wall.
DRESSED = {"Mattress": ("vintage_day_bed", 90, "real", -27)}
USABLE = {"Mattress": "StudioBed"}


# The tables the night reads by name: PhoneComponent.cpp the bills, NightUserComponent.cpp the words when a save fails.
TABLES = [("Data/Economy/DT_Bills.csv", "BillRow", "Rent"),
          ("Data/UI/DT_ScreenText.csv", "ScreenTextRow", "Save_Damaged")]


def wire(placed, kit):
    for csv_path, row_type, row_name in TABLES:
        kit.table(csv_path, getattr(unreal, row_type), row_name)
