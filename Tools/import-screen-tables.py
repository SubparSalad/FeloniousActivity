"""Imports the tables the menus and captions read by name: DT_Settings, DT_SettingOptions, DT_SoundCaptions and
DT_ScreenText, from Data/UI into Content/FeloniousActivity/Data. Run it after one of those CSVs changes, without a window:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd "$PWD/FeloniousActivity.uproject" \
      -ExecutePythonScript="$PWD/Tools/import-screen-tables.py" -nullrhi -unattended -traceautostart=0
"""

import csv
import pathlib

import unreal

ROOT = pathlib.Path(__file__).resolve().parent.parent
FOLDER = "/Game/FeloniousActivity/Data"
TABLES = [("DT_Settings", unreal.SettingRow), ("DT_SettingOptions", unreal.SettingOptionRow),
          ("DT_SoundCaptions", unreal.SoundCaptionRow), ("DT_ScreenText", unreal.ScreenTextRow)]


def bring_in(name, row_type):
    file = ROOT / "Data/UI" / f"{name}.csv"
    factory = unreal.CSVImportFactory()
    settings = factory.get_editor_property("automated_import_settings")
    settings.set_editor_property("import_row_struct", row_type.static_struct())
    factory.set_editor_property("automated_import_settings", settings)
    task = unreal.AssetImportTask()
    task.set_editor_properties({"filename": str(file), "destination_path": FOLDER, "factory": factory,
                                "automated": True, "save": True, "replace_existing": True})
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    table = unreal.EditorAssetLibrary.load_asset(f"{FOLDER}/{name}")
    assert isinstance(table, unreal.DataTable), f"{name}: the CSV did not import"
    # An import that failed leaves the table of last time, so the rows alone don't prove it.
    assert task.get_editor_property("imported_object_paths"), f"{name}: Unreal imported nothing"
    rows = {str(row) for row in unreal.DataTableFunctionLibrary.get_data_table_row_names(table)}
    with file.open(encoding="utf-8-sig", newline="") as lines:
        wanted = {line[0] for line in list(csv.reader(lines))[1:] if line}
    assert rows == wanted, f"{name}: after the import these rows differ: {sorted(rows ^ wanted)[:5]}"
    return f"{name} {len(rows)} rows"


print("Imported " + ", ".join(bring_in(*each) for each in TABLES))
