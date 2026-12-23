One broken line in the list of made art (`SourceArt/asset-log.csv`), such as a note with a comma in it and no quotes round it, made the scripts that make the icons, motions, gray boxes and sounds empty the list or cut it short, and stopping one of them halfway did the same. Now each script reads the whole list before it makes anything, names the line that's wrong and writes nothing, and the new list replaces the old one in one step.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
