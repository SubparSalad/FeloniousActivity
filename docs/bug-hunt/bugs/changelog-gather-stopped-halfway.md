Gathering the change notes for a release (`Tools/changes.py --gather`) wrote its three pages one after the other. Stopped halfway, it left the changelog with a version the patch notes didn't have, a second run wrote that version into the changelog twice, and a version name with a letter that can't be saved emptied the changelog. Now it builds all three pages before it writes any, each page replaces the old one in one step, and it refuses a version the changelog already has or a name that would break the list of patch notes.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
