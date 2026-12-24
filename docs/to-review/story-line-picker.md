# To review: which line somebody says, on the PC

The rules are in `Plugins/FeloniousSim` (`Story/LinePicker.h`). Nothing you can see changes yet. Work carries on with
these picks, so nothing waits on this.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| A line with a number the game doesn't have, such as a bag nobody remembers | **It isn't picked.** Another line is said, or none | Braces can never reach the screen | **Show it anyway,** as the browser game would |
| Is the last line said remembered after closing the game? | **No** | It needs no save. At worst one line comes twice, either side of a load | **Save it,** with numbers from the save plan |
| Who puts the words into the line | **Unreal's Format Text,** from the values the picker hands over | The translation plan says so | **The picker itself:** simpler, but plurals and French break |
| A wary or loyal regular who has wary or loyal lines | **Only those lines,** and the plain ones when there are none | What `Data/Story/README.md` says | **Mix them** with the plain ones |

Playing the scripted conversations and telling the `Personal` lines in order came after: see [story-scenes.md](story-scenes.md).
