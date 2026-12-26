# The night sky

A sky any level can use: the Milky Way, every star you could see with your own eyes, the Moon, drifting clouds, shooting stars and constellations. Three of the constellations are made up.

## See it in the demo room

1. In a terminal, type this and press Enter (works in fish):
   `bash ~/Dev/FeloniousActivity/Tools/open-editor.sh`
2. When the editor has opened `L_Studio`, click the green **Play** triangle at the top.
3. Press the **`** key (top left of the keyboard, under Esc). A line to type in appears at the bottom.
4. Type `fa.Sky` and press Enter. The sky is now outside.
5. Walk to the window and look out and up. Keep looking at one group of stars for two seconds.

## Things to type

| Type this | What happens |
| --- | --- |
| `fa.Sky` | The sky on or off |
| `fa.Sky.Reveal Impudicus` | Draws the middle finger. Also `HerbaFelix`, `TorusVigilum`, `Ori` (Orion), `All`, `Off` |
| `fa.Sky.Shoot` | A shooting star, now |
| `fa.Sky.Time 4 20` | The sky at 4:20. Daytime hours hide it |
| `fa.Sky.Set CloudCover 0.6` | Tries any number from `DT_SkySettings` without saving it |

## Changing it for good

Edit `Data/World/Sky/DT_SkySettings.csv`, then close the editor and rebuild the sky's assets with the command at the top of `Tools/build-sky.py`.

## For whoever builds levels

Drag a **Night Sky** actor into the level, or spawn `ANightSky`. It hides the level's own sky atmosphere and clouds while it shows. The game's clock drives it with `SetClock(hours)`.
