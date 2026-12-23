The demo's missing tables, none of them in the Unreal game yet. `Data/Core/DT_RefusedNames.csv` lists the names a
player can't give their product (real brands, and the stash jar's own name), and the simulation plugin checks a typed
name against it on the server: capitals, accents, spaces, hyphens and apostrophes don't get a name past it, and it
also refuses a name that is empty, too long or has a character the label can't draw. `Data/Core/DT_Onboarding.csv`
holds the eight nudges of [the first ten minutes](../first-ten-minutes.md#nudges-for-a-player-who-stalls). The
plugin now brings real C++ row types for the lines, characters, story scenes, screen text, captions, soundscape,
settings, equipment and crafting tables, so build weeks 10 to 23 import them instead of pasting code first.

Coming: name your first harvest, and the game turns down a real brand's name however you spell it.
