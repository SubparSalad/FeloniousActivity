# M2. Smell as air

**In one line:** smell is something that moves. It builds up in the closet, leaks under doors, drifts down the hallway, clears out of an open window into the street, and people notice it when it changes, not when it stays the same.

| | |
| --- | --- |
| **Fits** | Version 2 (#231 smell in the hallway). Stage 3 adds the street, wind and more neighbors. |
| **Builds on** | #231 smell and noise meters, #14 grow room climate, G16 heat signature and G33 package smell from the growing design, the `SmellLeak` heat event, `SmellReductionPercent` in `DT_Equipment`, and 274 to 276 in the 500-idea list (cooking covers smell, the neighbor's cooking, an open window) |
| **New here** | How smell travels between rooms, and noses that get used to a smell and notice a change |
| **Size** | About 2 weeks, half of it the plain C++ model and its tests |

The growing design lists what gives off smell, and the law design decides what police do with a complaint. This is the piece in between: how a smell gets from the closet to Doreen's nose.

## How it plays

The plant has started flowering. With the closet shut you can't smell much in the studio, and the hallway is fine. Then you open the closet to trim. Ten minutes later the studio reeks, and a few minutes after that Doreen's door opens a crack.

You learn the building like a sailor learns wind. Open the window and the studio clears in about ten minutes, but the smell goes into the street, where a patrol car might be passing. Cook dinner first and the smell of onions covers you for an hour. Trim at 3 a.m. and Doreen is asleep, but the hallway still smells when Pruitt comes by in the morning with Lawsuit, his dog. Run the small fan with its filter and the closet stays sealed, but the fan hums all night (#14), and the filter wears out.

A steady, faint smell is the safest. Doreen stops noticing a smell that has always been there. What she notices is the jump.

## The rules

**Rooms and openings.** The building is a small graph. Each room has a volume and a smell level. Each opening between two rooms (a door, a gap, a vent, a window) lets a set amount of air through per in-game minute, more when it's open. Each room also leaks a little air to the outside.

| Room | Volume | Leaks to outside |
| --- | --- | --- |
| Closet | 1.5 m³ | none |
| Studio (4B) | 30 m³ | a little, a lot with the window open |
| Hallway | 40 m³ | some, through the stairwell |
| Doreen's flat (4A) | 30 m³ | a little |

**Sources.** A flowering plant gives off a steady trickle. Trimming gives off a lot for as long as it lasts. Opening a jar or a bag (G33) gives a short burst. Drying gives a steady amount, more than a living plant. Cooking is also a source, of a different smell (below).

**Sinks.** A filter takes out a share of what passes through it (`SmellReductionPercent`, already in `DT_Equipment`), until it wears out. Air leaking outside takes smell with it, which is where the street gets its share.

**The update.** Every in-game minute, smell flows from each room to its neighbors in proportion to the difference between them, sources add, and sinks remove. That runs every 1 to 10 real seconds, as the tech rules ask, never every frame.

**A trap to avoid.** The obvious way to code this, adding what flows in and subtracting what flows out one room at a time, blows up when a tiny room is open to a big one: in one tick the closet "sends" more smell than it holds and goes negative. A quick model with the rooms above did exactly that, and the closet's level fell to -24 after 20 minutes. That simple method is only safe with ticks under half an in-game minute. The fix is to solve all the rooms together each tick (an "implicit" update, a few lines with a small matrix). It never blows up at any tick length, and it is the version to build.

**What the model gives.** With the numbers above, 20 in-game minutes of trimming with the closet open and the apartment door shut:

| Where | Smell level after 20 minutes |
| --- | --- |
| Closet | 17 |
| Studio | 10.6 |
| Hallway | 0.46 |
| Doreen's flat | 0.011 |

The units are invented, so only the ratios matter. After trimming stops, the studio falls to a quarter of its level in **11 in-game minutes with the window open, and 98 with it shut**. That gap is the window's whole decision.

**Noses.** Every character who can notice (Doreen, Pruitt, Lawsuit the dog, a passing deputy) has:

- a **threshold**, how far above normal a smell has to be before they notice;
- an **adapt time**, how fast their idea of normal catches up with what's in the air.

They notice a smell when it rises above their sense of normal by more than their threshold. Real noses tire of a steady smell, so a slow, constant leak gets ignored and a sudden spike gets noticed. That makes timing matter: one long trimming session is riskier than a little every day.

**Cover smells.** Cooking, cleaning products and the neighbor's cooking are a second smell. While a cover smell is stronger than yours in the same room, noses are much less likely to pick yours out. Cooking costs food money and time, so it's a real trade.

**What noticing does.** When a nose notices, the `SmellLeak` heat event fires with who noticed and where. In version 2, that's the heat number the heat code already adds up. With the grapevine (M3), it also becomes something Doreen remembers.

## How it connects

- **Growing:** the plant simulation's stage sets how much the plant gives off; flowering and drying are the peaks.
- **Equipment:** fans, filters and the closet door become openings and sinks. The closet row in `DT_Equipment` already gives the door 10% smell reduction.
- **Heat:** `SmellLeak` fires from the model instead of from a flat chance, and the event knows whose nose it was.
- **The grapevine (M3):** a noticed smell becomes an observation in that person's memory.
- **The search (M4):** a room that smells strong makes an officer search longer.
- **Story:** Doreen's door, Lawsuit sniffing at 4B, and Pruitt's air freshener appearing in the hallway are the visible signs, whether or not #231 also shows a meter.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_SmellRooms` (new) | `VolumeM3`, `OutsideFlowPerMinute`, `OutsideFlowOpenPerMinute` | Each room's size and leak |
| `DT_SmellLinks` (new) | `FromRoom`, `ToRoom`, `FlowClosed`, `FlowOpen` | Each door, gap or vent |
| `DT_SmellSources` (new) | `UnitsPerMinute`, `bIsCover` | Flowering plant, trimming, jar opened, drying, cooking |
| `DT_Noses` (new) | `Threshold`, `AdaptMinutes`, `AwakeFromHour`, `AwakeToHour` | Who can notice, how sharply, and when |

## Build it small

- **Plain C++.** A small `FSmellModel` with rooms, links and sources, and a `Tick(minutes)` that does the implicit update. No Unreal types needed, so the automated tests run in seconds.
- **Version 2 cut.** Four rooms, one plant source, trimming, the window, the fan, Doreen's nose. Cooking can wait for version 5's hot plate (#168).
- **Debug view.** A console command prints each room's level, so you can watch the hallway rise while you trim.

## Done when

- The automated tests pass: with all outside leaks turned off, the total smell in the building grows by exactly what the sources added; 20 in-game minutes of trimming with the closet open puts Doreen over her threshold, while with the closet shut and the fan running she stays under for a whole in-game day; an open window clears the studio to a quarter in under 15 in-game minutes.
- In the editor, opening the closet to trim makes Doreen's door open within a few in-game minutes, and the debug readout shows the hallway rising first.

## Risks

- **An invisible system feels unfair.** Every notice needs a sign you can see or hear: the door, the dog, a bark, a line in the day summary. The close-call recap (304 in the 500-idea list) can show the smell's path.
- **Too much tuning.** Start with the four rooms and the few numbers above. Every number is in a table, so tuning week can fix it without code.

**Content rules:** the model is about how air moves in a game building, with invented units. It gives no real-world advice on hiding a grow (rules 1 and 10).
