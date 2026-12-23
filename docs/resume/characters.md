# Resume: characters

- **Status (23 December 2026):** the character book (`docs/story/characters.md`) is merged. Lines and lore steps for Lenny, Kai and Nadia are in their own pull request. Looks and movement come next.
- **Decisions:** people are rendered in Blender (MakeHuman base body and textures, CC0) and shown in the browser game on a small canvas behind the door slab (`data-slot="caller"`), 6.81 pixels to a cm, feet on the bottom edge. Warm key from the room at front left, cool hall tubes from above and behind, dark and dreary. The graphics thread owns everything that isn't a person.
- **Asked by d (23 December, 19:32 UTC):** a mix of ordinary people, people who really look like drug users, professional police and clean-cut types, and a darker, drearier tone.
- **Done:** `Tools/prototype/web/people.js` (275), the character book (278), first 3D versions of the three regulars, personal lines told one visit at a time.
- **Open:** choices in `docs/to-review/characters.md`.
- **Next 3 actions:** 1. Better faces, cloth and light, plus Dusty (visibly worn), Coombs and Mitch. 2. The animated caller. 3. Faces for everybody who texts.
- **Risks:** people have 500 KB of the page's 2 MB of art and sound. Two captions cover a caller's face on a 320 by 568 screen.
