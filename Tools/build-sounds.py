"""Imports the room's sounds: every file the sound tables name for version one, the volume groups, the three tables, and
the list that holds them all, DA_RoomSounds. The game's sound player reads that list (Source/FeloniousActivity/Public/Audio/RoomSoundsComponent.h).

Build the C++ first (Tools/build-editor.sh). Then, with the editor closed and no window:

    ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject -ExecutePythonScript=$PWD/Tools/build-sounds.py -nullrhi -unattended

Running it again brings in changed files and tables. Recordings aren't imported: the game plays those straight from
LocalAudio/Room/ on the computer that has them.
"""

import csv
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
BACKGROUND, HANDS, RULES = ("Data/Audio/DT_Soundscape.csv", "Data/Audio/DT_HandSounds.csv", "Data/Audio/DT_SoundRules.csv")
DATA = "/Game/FeloniousActivity/Data"
CLASSES = "/Game/FeloniousActivity/Audio/Classes"
GROUPS = ("Music", "Background", "Effects", "Cues", "Voices")  # EVolumeSlider, docs/demo/settings-and-accessibility.md
VERSION = 1


def files_of(sound, takes):
    """The folder and the files of a table's sound. MS_Snip with 3 takes is SW_Snip_01, _02 and _03."""
    path, _, name = sound.rpartition(".")
    folder = path.rpartition("/")[0]
    if takes < 2:
        return folder, [name]
    return folder, [f"SW_{name[3:]}_{take:02d}" for take in range(1, takes + 1)]


def wanted(root=ROOT, version=VERSION):
    """Every sound file up to this version: its name, then the folder in the game it goes to and its volume group."""
    found = {}
    for table in (BACKGROUND, HANDS):
        with (root / table).open(encoding="utf-8", newline="") as file:
            for row in csv.DictReader(file):
                if int(row["Version"]) <= version:
                    folder, names = files_of(row["Sound"], int(row["Takes"]))
                    found.update(dict.fromkeys(names, (folder, row["SoundGroup"])))
    return found


def source_of(name, root=ROOT):
    """The one .wav of that name, wherever it is in SourceArt."""
    found = list((root / "SourceArt").rglob(f"{name}.wav"))
    assert len(found) == 1, f"{name}: expected one .wav in SourceArt, found {len(found)}"
    return found[0]


def main():
    import unreal

    assets = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()

    def bring_in(source, folder, factory=None):
        task = unreal.AssetImportTask()
        task.set_editor_properties({"filename": str(source), "destination_path": folder, "automated": True, "save": True,
                                    "replace_existing": True})
        if factory:
            task.set_editor_property("factory", factory)
        tools.import_asset_tasks([task])
        made = assets.load_asset(f"{folder}/{source.stem}")
        assert made, f"{source.stem} did not import"
        return made

    def make(name, folder, kind, factory):
        path = f"{folder}/{name}"
        if not assets.does_asset_exist(path):
            tools.create_asset(name, folder, kind, factory)
        made = assets.load_asset(path)
        assert made, f"could not make {path}"
        return made

    master = make("SC_Master", CLASSES, unreal.SoundClass, unreal.SoundClassFactory())
    classes = {group: make(f"SC_{group}", CLASSES, unreal.SoundClass, unreal.SoundClassFactory()) for group in GROUPS}
    # Unreal sets each child's parent itself when the master's list changes.
    master.set_editor_property("child_classes", list(classes.values()))
    assert all(child.get_editor_property("parent_class") == master for child in classes.values()), "a volume group has no master"
    for made in (master, *classes.values()):
        assets.save_loaded_asset(made)

    sounds = {}
    for name, (folder, group) in sorted(wanted().items()):
        source, path = source_of(name), f"{folder}/{name}"
        # A wave that is here already stays as it is, unless its file is newer.
        wave = assets.load_asset(path) if assets.does_asset_exist(path) else None
        on_disk = pathlib.Path(ROOT / "Content" / path.removeprefix("/Game/")).with_suffix(".uasset")
        if not wave or source.stat().st_mtime > on_disk.stat().st_mtime:
            wave = bring_in(source, folder)
        loops = name.endswith("_Loop")
        # A loop goes on while you are out of its reach. By default Unreal ends it there, and it would not come back.
        far = unreal.VirtualizationMode.PLAY_WHEN_SILENT if loops else unreal.VirtualizationMode.DISABLED
        settings = {"looping": loops, "sound_class_object": classes[group], "virtualization_mode": far}
        if any(wave.get_editor_property(key) != value for key, value in settings.items()):
            wave.set_editor_properties(settings)
            assets.save_loaded_asset(wave)
        sounds[name] = wave

    for table, row in ((BACKGROUND, unreal.SoundscapeRow), (HANDS, unreal.HandSoundRow), (RULES, unreal.SoundRulesRow)):
        factory = unreal.CSVImportFactory()
        settings = factory.get_editor_property("automated_import_settings")
        settings.set_editor_property("import_row_struct", row.static_struct())
        factory.set_editor_property("automated_import_settings", settings)
        bring_in(ROOT / table, DATA, factory)

    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.RoomSoundSet)
    held = make("DA_RoomSounds", DATA, unreal.RoomSoundSet, factory)
    held.set_editor_property("sounds", sounds)
    held.set_editor_property("classes", {getattr(unreal.VolumeSlider, group.upper()): made for group, made in classes.items()})
    assets.save_loaded_asset(held)
    unreal.log(f"build-sounds: {len(sounds)} sounds, 3 tables")


if __name__ == "__main__":
    try:
        import unreal  # noqa: F401  (only Unreal's own Python has this module)
    except ImportError:
        sys.exit("Tools/build-sounds.py runs inside Unreal's editor, not in a shell. The command is at the top of this file.")
    main()
