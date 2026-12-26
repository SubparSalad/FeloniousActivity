# The sky

A sky any level can use, from dawn to midnight: the Sun and the Moon where they would be, clouds, overcast and storms with lightning, and at night the Milky Way, every star you could see with your own eyes, shooting stars and constellations. Three of the constellations are made up.

## See it in the demo room

The sky is there as soon as you press Play, stopped at 4:20 like the clock on the wall. To see it:

1. In a terminal, type this and press Enter (works in fish):
   `bash ~/Dev/FeloniousActivity/Tools/open-editor.sh`
2. When the editor has opened `L_Studio`, click the green **Play** triangle at the top.
3. Take your keys, go down to Tallow Street and look up. Keep looking at one group of stars for two seconds.
4. To try the things below, press the **`** key (top left of the keyboard, under Esc), type one and press Enter.

## Things to type

| Type this | What happens |
| --- | --- |
| `fa.Sky` | The sky on or off |
| `fa.Sky.Reveal Impudicus` | Draws the middle finger. Also `HerbaFelix`, `TorusVigilum`, `Ori` (Orion), `All`, `Off` |
| `fa.Sky.Shoot` | A shooting star, now |
| `fa.Sky.Sight Aurora` | A rare sight, now. Also `Comet`, `Satellite`, `Rainbow` (by day), `Off` |
| `fa.Sky.Time 4 20` | The sky at 4:20 on the first day. Try 5 45, 8 30, 13 0 and 20 0 too |
| `fa.Sky.Set CityGlow 0.6` | Tries any number from `DT_SkySettings` without saving it |

## Changing it for good

Edit `Data/World/Sky/DT_SkySettings.csv`, then close the editor and rebuild the sky's assets with the command at the top of `Tools/build-sky.py`.

## For whoever builds levels

The demo room and Tallow Street get theirs when the game starts (`USkyOverStudio`; start the game with `-NoSky` to leave it out). In any other level, drag a **Night Sky** actor in, or spawn `ANightSky`. It hides the level's own sky sphere, atmosphere and clouds. The game drives it with `SetMoment(game minute, run seed)`, so every player sees the same sky. It lights the sky only: the level's own lamps and sunlight don't follow it yet.
