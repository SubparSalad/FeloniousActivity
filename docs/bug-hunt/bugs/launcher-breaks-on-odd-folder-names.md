The desktop launcher (`Tools/install-desktop-launcher.sh`) wrote the engine's and the repository's folders into the launcher as they were, so a `%` or a `$` in a folder name made a launcher that didn't start, and a data folder setting that isn't a whole path put the launcher where the desktop never looks. Now the folders are written the way the desktop standard asks, and a setting that isn't a whole path is ignored, as the standard says.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
