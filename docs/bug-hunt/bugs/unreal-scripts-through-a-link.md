Started through a link (a shortcut made with `ln -s`, for example in `~/bin`), the scripts that open, build and set up the Unreal project couldn't find their own settings, printed an error and carried on anyway. Now they follow the link to their real folder, and stop at once if the settings can't be read.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
