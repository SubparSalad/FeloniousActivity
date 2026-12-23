# Resume: characters

- **Status (23 December 2026):** the round is finished. The character book, the lines, the lore told one visit at a time and the rebuilt cast are done. Nothing of the new pictures is in the game yet.
- **Decisions:** people are rendered in Blender from free MakeHuman bodies and clothes ([pictures](../../SourceArt/Characters/Cast/README.md)). The scripts and how to run them are in the project's files under `characters/pipeline`, not here, because of Blender's license ([why](../to-review/characters.md)). At the door they go on a small canvas behind the slab (`data-slot="caller"`, 178 to 284 across and 100 to 561 down, in a scene of 360 by 580). The graphics thread owns everything that isn't a person.
- **Asked by d (23 December):** animated, never still pictures; a mix of ordinary, visibly drug-worn, professional police and clean-cut people; dark and dreary; no arm passing through what it holds (run `crossings.py` after every change of pose).
- **Done:** pull requests 275, 278 and 293, and the rebuilt cast.
- **Open:** choices in `docs/to-review/characters.md`, among them how Dusty joins the game, which changes the balance.
- **Next 3 actions:** 1. Animate the caller, Lenny first: blinks, breathing, talking, pleased, let down, arriving, leaving. 2. Faces for everybody who texts. 3. Lenny's windbreaker becomes his depot jacket in the scenes, the tables and the character sheets.
- **Movement plan:** each person is a few picture layers on a grid with depth, drawn with WebGL, with swapped patches for eyes and mouth, a still picture as the fallback, and only while the door is open.
- **Risks:** people have 500 KB of the page's 2 MB of art and sound. Two captions cover a caller's face on a 320 by 568 screen. The build machine's Blender setup is gone when its container is, so set it up again from the pipeline's README.
