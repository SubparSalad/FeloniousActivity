# Resume: characters

- **Status (23 December 2026):** the character bible (`docs/story/characters.md`) is written. Looks and lines come next, each as its own pull request.
- **Decisions:** people are rendered in Blender (MakeHuman base body and textures, CC0) and shown as WebP pictures in the browser game, lit like the rooms: warm key from the upper left, dim cool fill, cool rim on the right. 6.81 pixels to a cm, full length, feet on the bottom edge. The graphics thread owns everything that isn't a person.
- **Done:** people moved to `Tools/prototype/web/people.js` (pull request 275); a first test face rendered.
- **Open:** choices in `docs/to-review/characters.md`.
- **Next 3 actions:** 1. Lenny, Kai and Nadia with three moods each, in the door. 2. Faces for everybody who texts in the browser game. 3. Rework version 1 lines and add the "tells" and "reasons" steps.
- **Risks:** people have 500 KB of the page's 2 MB of art and sound.
