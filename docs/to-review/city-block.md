# Choices to review: the city block

Picked so the work could carry on. Each is easy to change.

## 1. How you get down to the street

- **Picked:** a small block of "keys" on the wall left of the front door. E takes you down to the sidewalk, and E on the Halcyon's front door takes you home.
- **Why:** the Halcyon's stairs and lobby aren't built, and the front door only opens as far as its chain, which the story uses.
- **Other option:** build the stairs and lobby and walk down. It's more work and it comes with Stage 2.

## 2. What the block is

- **Picked:** the Tallow Street gray boxes already in the project, plus Kiln Street, Arch Street and a back lane ("Mortar Lane") as plain ground, painted lines, lamps and plain walls of buildings.
- **Why:** you can walk right round one block, and nothing new had to be designed for the part you see from the window.
- **Other option:** only Tallow Street, with both ends closed off.

## 3. A level of its own

- **Picked:** the block is its own level, `L_TallowStreet`, loaded with the room.
- **Why:** the room's jobs and the street's jobs then never save the same file.
- **Other option:** put everything in `L_Studio`.

## 4. Mortar Lane's name

- **Picked:** "Mortar Lane" for the back lane, only in notes. No sign carries it.
- **Why:** the two streets beside it already have names and this one needed one to talk about.
- **Other option:** any other name.

## 5. Stage

- **Picked:** built now, although the plan had the street in Stage 2, because you asked for it.
- **Why:** you asked for more of a city on the next walk-through.
- **Other option:** leave it out of the demo until Stage 2.

## How the real art sits on the block (26 December 2026)

- **Picked:** the gray pieces stay, unseen, as what you bump into, and the real art is laid over them with nothing to bump into. Why: the walk is exactly as tested, and one line in `dress()` in `Tools/build-city-block.py` swaps a piece back. **Other option:** give every real mesh its own collision and delete the gray pieces.
- **Picked:** the street lamp is made 1.6 times its downloaded size (about 6 m) and its light moved into its head. **Other option:** its real 3.9 m, which looks small beside four floors.
- **Picked:** shop fronts, doors, the bus stop, benches and signs stay gray for now, because nothing downloaded replaces them. **Other option:** find free models for them next.
- **Picked:** loose things (bins, utility boxes, fire escapes) are listed in `docs/level/city-dressing.csv`, against the outer walls, out of the walk.
