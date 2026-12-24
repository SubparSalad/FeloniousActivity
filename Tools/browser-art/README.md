# The browser game's pictures

These scripts make the pictures the browser game shows: its walls, its loose things and the parts of its plant. They build each place as a small 3D set in Blender, render it, and write what the game loads into `Tools/prototype/web/pictures/`. What the look is and why is in the [style guide](../../docs/visual-style.md#the-browser-games-pictures).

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

## What each script does

| Script | What it does |
| --- | --- |
| `rig.py` | The camera, the lights and the paints every place shares. It reads the colors of each hour from `Tools/prototype/web/roomlight.js`, the same file the game reads |
| `closet.py` | Builds the closet and renders it once for each light alone |
| `bake.py` | Turns those renders into three pictures for each wall, and the list `closet-walls.js` |
| `closet_things.py` | Renders the loose things: pot, soil, can, lamp, soil bag, seeds, jars |
| `leaves.py` | Renders the leaves and buds the plant is grown from |
| `pack.py` | Cuts each loose thing out with its own soft shadow and packs them onto one sheet with its list |
| `people.py` | Packs the rendered pictures of one person at the door onto three sheets (head, body, walk) with one list. The people are posed and rendered by scripts of their own, kept outside this repository ([why](../../docs/to-review/characters.md)) |
| `tone.py` | Turns light into screen colors. The game does the same sum in `light.js`, and the test checks that the two agree |

## Adding a place

Copy `closet.py`, build the new place in the same units (one scene unit is 4 mm, and a scene is 360 by 580 units as in `room.js`), and render it to the same view as the closet (`VIEW` in `closet.py`), so that every place lines up with the others. Give it a stage in the game the way `closetstage.js` does, and a stylesheet of its own.

The game's start has to stay small, so a place is fetched at the first touch, never before the title: its scene fetches the stage with `import()` inside a handler, the way `closet.js` does. Add the place's new files to the list in `Tools/prototype/build/first-touch.mjs`. The test of how long a phone waits for the game then leaves them out, and `pictures.test.mjs` checks that nothing the start loads pulls them in.
