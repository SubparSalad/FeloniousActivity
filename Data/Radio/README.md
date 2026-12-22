# Radio data

What the two news stations can say, and what makes them say it. None of it is in the game yet: the radio arrives in demo version 5. The design is [the radio](../../docs/audio/radio.md), and every line reads side by side in [the radio script](../../docs/story/radio-script.md).

| File | What it holds | Rows |
| --- | --- | --- |
| [DT_RadioItems.csv](DT_RadioItems.csv) | Everything that can be on the air: openings, stories, weather, ads, idents and song introductions, with what each one answers | 118 |
| [DT_RadioLines.csv](DT_RadioLines.csv) | The words for everything after the demo | 78 |

**The demo's words are in [DT_Barks](../Story/DT_Barks.csv),** with the rest of its dialogue. `DT_Barks` only knows the demo's versions, so later words have a table of their own, with the same columns.

## Check it, then rebuild the script

After changing anything, run these. They work in fish.

- `python3 Tools/check-data.py` checks that both stations have every story, that each line fits and sounds like its reader, that what a story answers exists by then, and that nothing is on the news that the player should hear from somebody else.
- `python3 Tools/story.py build` rewrites the script page.
- `python3 Tools/radio.py Smell Rain` prints a bulletin with the story about the smell, on a wet day.

## What the columns mean

### DT_RadioItems

| Column | Meaning |
| --- | --- |
| `Name` | Starts with what it is: `News_`, `Ad_`, `Ident_` or `Song_`. The lines name it in `Situation` |
| `Version` | The demo version it arrives in, or 0 if it isn't in the demo. It also says where its lines go |
| `Release` | The roadmap stage or update it arrives in. For the demo, the stage its version belongs to |
| `Kind` | `Open`, `Story`, `Weather`, `Close`, `Ident`, `Ad` or `Song` |
| `Station` | `Both`, `Calm` or `Angry`. A story is always `Both` |
| `ReactsTo` | What sort of thing it answers, or `None`. The table below says where `Trigger` comes from |
| `Trigger` | Which one: a row of that table, or an event's tag |
| `WaitDays` | How many days to wait after it happens. 0 means the next bulletin, and is only for what everybody needs to know at once |
| `FreshDays` | How many days it stays news after that |
| `Follows` | The story this one picks up from, or `None`. It waits until that one has been read, and then that one is off the air for good: once the goose has moved, nobody says it's still there |
| `bOnce` | True if it's read once and then never again in that game. A statue is only found once |
| `bSerious` | True if nobody shouts it, it's read last, and no ad follows it |
| `Brand` | For an ad or an ident: its row in [DT_Brands](../World/DT_Brands.csv) |

| `ReactsTo` | `Trigger` is a row of | It happens when |
| --- | --- | --- |
| `HeatEvent` | `DT_HeatEvents` | That cause has added heat |
| `HeatFell` | `DT_HeatLevels` | The heat has dropped back to that level |
| `TrustEvent` | `DT_TrustEvents` | A regular will remember it |
| `StoryEvent` | A `Tag` in `DT_StoryTags` | The dialogue sends that event |
| `FrontWeek` | `DT_FrontWeeks` | The coming week at the laundromat is that kind |
| `RivalMove` | `DT_RivalMoves` | A rival crew has done it |
| `StopReason` | `DT_StopReasons` | Police are stopping people for it today |
| `ProductListing` | `DT_ProductListing` | A product has reached that step on the way to being banned |
| `Weather` | `Dry`, `Rain` or `Storm` | That's the day's weather |

### DT_RadioLines

`Speaker` is `NewsCalm` or `NewsAngry`, `Situation` is a row of `DT_RadioItems`, `Channel` is always `Radio`, and `Release` is the item's. The rest is as in [the story tables](../Story/README.md).
