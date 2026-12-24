# The browser game's pictures

These scripts make the pictures the browser game shows: its walls, its loose things and the parts of its plant. They build each place as a small 3D set in Blender, render it, and write what the game loads into `Tools/prototype/web/pictures/`. What the look is and why is in the [style guide](../../docs/look/visual-style.md#the-browser-games-pictures).

Nothing here is bought or downloaded. Every model is built by the script that renders it, so the repository can stay public. The people at the door are the exception: they wear [credited clothes](../../docs/legal/credits.md#the-peoples-pictures) from MakeHuman's free packs.

## What you need

Blender as a Python library, which is free. It is big (about 1 GB), so it goes in a folder of its own and not into the repository:

```
python3 -m venv ~/bl
~/bl/bin/pip install bpy numpy pillow
```

It was written with Blender 5.3. Rendering uses the processor alone, so it works without a graphics card. Expect to wait some minutes for a place.

## Making the closet again

Each line is one step. The rendered light goes to a scratch folder (`~/art/closet` here), and only the finished pictures land in the repository.

```
~/bl/bin/python Tools/browser-art/closet.py ~/art/closet
~/bl/bin/python Tools/browser-art/bake.py ~/art/closet closet
~/bl/bin/python Tools/browser-art/closet_things.py ~/art/things
~/bl/bin/python Tools/browser-art/pack.py ~/art/things closet-things --exposure=0.6
~/bl/bin/python Tools/browser-art/leaves.py ~/art/leaves
~/bl/bin/python Tools/browser-art/pack.py ~/art/leaves plant --exposure=0.65
```

Add the word `draft` to a render line for a quick, grainy try: `closet.py ~/art/closet draft`.

Then check and look:

```
node Tools/prototype/build/pictures.test.mjs
bash Tools/build-prototype.sh
```

The test says whether every picture is where its list says and whether the game has all the pictures it asks for. How it looks is for your eyes: open the built page, tap once, and go to the closet.

## Making the table again

```
~/bl/bin/python Tools/browser-art/table.py ~/art/table
~/bl/bin/python Tools/browser-art/table_things.py ~/art/table-things
for h in day dusk night; do python3 Tools/browser-art/pack.py ~/art/table-things/$h table-things-$h --shadow=0.85; done
```

The first line renders the room and the bare table at day, dusk and night straight into `pictures/` (`table-day.webp`, `table-dusk.webp`, `table-night.webp` and their list `table-room.js`); nothing needs baking. It takes 10 to 20 minutes an hour of the day. The second renders everything on the table, each thing alone with its shadow, for each hour (about an hour and a half in all); the third packs an hour's things into `table-things-<hour>.webp` and its list. Add `draft` for a quick, grainy try, and `draft look` to `table.py` for all three hours side by side with a red block for each thing. The things stand where `table.py`'s `SPOTS` say, which are the places in `table.js` you tap: change one and change the other. A thing that has words on it reports its `faces` (four corners as the camera sees them) in its note, and `tablestage.js` writes on them.

## Making the bed again

```
~/bl/bin/python Tools/browser-art/bed.py ~/art/bed
```

One line renders the whole corner at day, dusk and night into `pictures/` (`bed-day.webp`, `bed-dusk.webp`, `bed-night.webp` and their list `bed-room.js`); nothing needs baking or packing. It takes about half an hour on four cores (add `threads=4` when nothing else is rendering). Add `draft` for a quick, grainy try, which stays in `~/art/bed` and leaves the game's pictures alone, and `day`, `dusk` or `night` for one hour. The blanket is real cloth: the script drops it on the mattress and lets it fall, so change the mattress and the blanket follows. The mattress stays inside the box you hold in `bed.js`, and the list says where our window (`glass`) and the television across the street (`tv`) are seen, for the things that move.

## Making the title again

```
~/bl/bin/python Tools/browser-art/title.py ~/art/title threads=4
```

About ten minutes on four cores. It writes three pictures into `Tools/prototype/web/title/`: `room-sharp.webp` (800 by 1736), `room.webp` (the same picture at 240 by 520, the only one that counts in the game's start: `title.test.mjs` lets it weigh 5 KB) and `lights.webp` (the lamp's last fifth and a patrol car's red and blue, side by side). They are not in `pictures/`, because that folder waits for the first touch and a title can't. It also writes `~/art/title/layout.json`: if the camera moved, copy its `bloom` numbers to the top of `Tools/prototype/web/title.css`.

Add `draft look=1` (or 2 or 3) for a quick, grainy try of one of the three compositions, and `sheet=1` to see the drafts side by side. After changing only a strength or a color in `MIX`, `title.py ~/art/title bake` makes the pictures again without rendering. How the page shows them is in `titleart.js` and the [style guide](../../docs/look/visual-style.md#the-title-screen).

## What each script does

| Script | What it does |
| --- | --- |
| `rig.py` | The camera, the lights and the paints every place shares. It reads the colors of each hour from `Tools/prototype/web/roomlight.js`, the same file the game reads |
| `closet.py` | Builds the closet and renders it once for each light alone |
| `bake.py` | Turns those renders into three pictures for each wall, and the list `closet-walls.js` |
| `table.py` | Builds the table and the kitchenette behind it and renders them at each hour: three whole pictures and `table-room.js` |
| `table_things.py` | Renders each thing on the table alone, at each hour: can, baggies, trays, jar, scale, scissors, phone, bag, note |
| `closet_things.py` | Renders the loose things: pot, soil, can, lamp, soil bag, seeds, jars |
| `leaves.py` | Renders the leaves and buds the plant is grown from |
| `pack.py` | Cuts each loose thing out with its own soft shadow and packs them onto one sheet with its list |
| `bed.py` | Builds the bed corner, the window and the block across the street, and renders them at each hour: three whole pictures and `bed-room.js` |
| `people.py` | Packs the rendered pictures of one person at the door onto three sheets (head, body, walk) with one list. The people are posed and rendered by scripts of their own, kept outside this repository ([why](../../docs/to-review/characters.md)) |
| `tone.py` | Turns light into screen colors. The game does the same sum in `light.js`, and the test checks that the two agree |
| `sill.py` | Renders the big moments on the window sill: the night behind the end-of-day card and the jar of the first sale |
| `hall.py` | Renders the big moments at the flat's door: the rent's envelope and the eviction |
| `title.py` | Builds the same closet with its door ajar at night and renders the title screen's picture: a sharp one, a small one for the game's start, and three small pictures of light |

## Adding a place

Copy `closet.py`, build the new place in the same units (one scene unit is 4 mm, and a scene is 360 by 580 units as in `room.js`), and render it to the same view as the closet (`VIEW` in `closet.py`), so that every place lines up with the others. Give it a stage in the game the way `closetstage.js` does, and a stylesheet of its own. A place whose light never moves can be simpler, as the table is: whole pictures for each hour and no WebGL (`table.py`, `tablestage.js`).

The game's start has to stay small, so a place is fetched at the first touch, never before the title: its scene fetches the stage with `import()` inside a handler, the way `closet.js` does. Add the place's new files to the list in `Tools/prototype/build/first-touch.mjs`. The test of how long a phone waits for the game then leaves them out, and `pictures.test.mjs` checks that nothing the start loads pulls them in.
