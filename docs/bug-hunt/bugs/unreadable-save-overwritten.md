A save file that is there but can't be opened for a moment (a virus scan or a cloud-sync program has it, or the disk gave an error) is no longer taken for "no save yet". Before, the game started an empty run and wrote it over the real one, or quietly fell back to the older backup and dropped the newest changes. Now it shows a message, changes nothing, and the run is there on the next start.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/commit/1fdc331c11f95bcbd101d0a1c0724006b9500804cf92f65926295a1f9c67ea49
