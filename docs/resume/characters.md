# Resume: characters

- **Status (24 December 2026):** Lenny, Kai and Nadia move at the browser game's door: arriving, breathing, blinking, talking, looking around, their own habit, taking the bag, pleased or let down, leaving.
- **Decisions:** real 3D people rendered to pictures in two layers, head and body ([how](../visual-style.md#the-people-at-the-door)). What they do is in `Tools/prototype/web/callerscript.js`, the player in `callerstage.js`, the packing in `Tools/browser-art/people.py`. The scripts that pose and render them are in the project's files under `characters/pipeline`, not here, because of Blender's license ([why](../to-review/characters.md)). The graphics thread owns everything that isn't a person, the door's own picture included.
- **Asked by d (23 December):** animated, never still pictures; a mix of ordinary, visibly drug-worn, professional police and clean-cut people; dark and dreary; no arm passing through what it holds (`animate.py` prints CROSSING when one does).
- **Done:** pull requests 275, 278, 293 and 303, and the people at the door.
- **Open:** choices in `docs/to-review/characters.md`, among them how Dusty joins the game, which changes the balance.
- **Next 3 actions:** 1. Faces for everybody who texts. 2. Lenny's windbreaker becomes his depot jacket in the scenes, the tables and the character sheets. 3. "N." and "Nadia" on the phone (R4 in docs/mobile-quality.md).
- **Risks:** when the door gets its own picture, the gap has to stay 178 to 284 across, or the numbers in `caller.css` move with it. The build machine's Blender setup is gone when its container is, so set it up again from the pipeline's README.
