# M3. The grapevine

**In one line:** neighbors notice things, remember them, and then do something about them: keep quiet, gossip, ask you about it, warn you, or call the tip line. Which one depends on how sure they are and how they feel about you.

| | |
| --- | --- |
| **Fits** | Version 2 with Doreen alone. Stage 2 adds Pruitt and a second neighbor. Stage 3 gives every resident on the block a notebook. |
| **Builds on** | #165 neighbors as allies or snitches, #243 gossip and rumors, #47 and #111 witnesses, O17 and O18 from the outside ideas, the law design's leads, the `NoticedBy` column in `DT_HeatEvents`, #302 the police flyer, and 334 and 335 in the 500-idea list (the neighbor who logs plates, the neighbor who asks you to keep it away from their door) |
| **New here** | The layer between "a neighbor saw something" and "police have a lead": what ordinary people remember, how sure they are, who they tell, and how your behavior and your kindness change that |
| **Size** | 2 to 3 weeks for version 2 |

The law design covers what police do once a lead reaches them. Nothing yet covers how a lead gets made in the first place. In solo play there are no player snitches, so this is where most leads come from, and it is the answer to version 2's test: *a player who gets caught can say what gave them away.*

## How it plays

Doreen is home most of the day with her true-crime podcasts and her cat, Sergeant. When something happens in the hallway, you see her notice: the door opens a crack, the peephole darkens, the podcast goes quiet.

She keeps a notebook. You never see inside it until the end, but you see what she does with it. If she likes you, the notebook turns into warnings: "That police car's been round twice today, hon." If she doesn't, it turns into a phone call, and a week later the sheriff's flyer in the lobby has FREQUENT SHORT VISITS circled in neat pen.

You can change which Doreen you get. Return her banana bread plate, carry her groceries up, feed Sergeant while she's at her sister's, keep the music down. Or don't: brush her off, let visitors knock at midnight, let the hallway smell. Two players with the same heat number can get very different Doreens.

## The rules

**Witnesses.** Each witness has four numbers:

| Number | Range | What it does |
| --- | --- | --- |
| `Warmth` | -100 to 100 | How they feel about you. Changed by what you do for them and to them. |
| `Civic` | 0 to 1 | How much they think the police should know. |
| `Nosiness` | 0 to 1 | How likely they are to notice something when they're home and awake. |
| `Fear` | 0 to 1 | How likely they are to keep quiet if they think you're dangerous. Starts low for Doreen. |

**Observations.** When a heat event happens where a witness can see, hear or smell it, and they're home and awake, they may write it down: *what* (the event's tag), *when*, *who* (how well they saw the person: "a young man", "the one with the bike helmet", "Kai", by name) and *how sure* (0 to 1). Observations fade on the event's `FadeDays` from `DT_HeatEvents`, so this uses numbers that already exist.

**Suspicion.** A witness's suspicion is the sum of how sure they are about each observation still remembered. It is never shown as a number. You read it from behavior.

**Patterns are louder than events.** One visitor means nothing. Doreen also keeps a tally of visitors per day and how long each stays. When at least 3 short visits (under 2 minutes) happen on 3 of the last 5 days, she writes a pattern observation, *frequent short visits*, which counts for much more than any single visit. Regulars who come at exactly the same time every day make the pattern clearer (+50% confidence), and windows that move around make it fuzzier. Customers like reliable windows (#101) and detectives like them too: being predictable is a real trade-off, not a free win.

**What they do.** Whenever a witness writes a new observation, they check what to do:

| Suspicion | Warmth | They... |
| --- | --- | --- |
| Low | any | Nothing, or a passing remark ("Busy day for you!") |
| Medium | any | Gossip: they tell someone they talk to, who gets a weaker copy |
| High | warm (over 30) | Come to you: ask you to keep it away from their door, or warn you when police are near. A warm, suspicious neighbor is a lookout (#165). |
| High | cold (under 0), and `Civic` high | Call the tip line: this makes a lead for the law side, with confidence set by how well they saw the person |
| High | cold, and `Fear` high | Keep quiet, and start avoiding you in the hallway |
| High | in between | Tell the landlord, which brings Pruitt to the door |

**Hearsay counts once.** If Doreen tells Pruitt, and Pruitt calls it in, that's still one source, not two. Each observation carries the ID of whoever first saw it, so passing it along never makes it stronger. Two people who each saw something themselves do add up, the same way the law design treats two independent leads (Illinois v. Gates): together they are 1 - (1 - a)(1 - b) sure, where a and b are how sure each one is. This stops rumor loops from building a case out of nothing, and it is what keeps getting caught fair.

**The street heat number stays.** The heat code being built now adds up heat events into the levels in `DT_HeatLevels` (Calm, Noticed, People are talking...). That stays as the summary. The grapevine sits underneath: in version 2, every heat event whose `NoticedBy` is `Neighbor` also goes into Doreen's notebook if she was home and awake, and her `Warmth` decides whether the heat level's response comes as a warning, a remark or a tip.

## How it connects

- **Smell (M2):** a nose that notices a jump in smell writes an observation.
- **Heat and law:** a tip becomes a lead exactly as the law design describes; the grapevine just decides when and how sure.
- **The search (M4):** the officer at the door knows what the tip said, so a tip about visitors means they ask about visitors, and a tip about smell means they sniff.
- **Lies (M10):** what neighbors know is what can contradict what you told someone else.
- **Story:** Doreen's lookout and snitch paths are already written into the demo story. This is the system that picks between them.
- **The caught ending:** the recap reads the notebooks. "Doreen saw 14 short visits over 5 days. She called on day 9." That is the version 2 test passing.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_Witnesses` (new) | `StartingWarmth`, `Civic`, `Nosiness`, `Fear`, `TalksTo`, `HomeFromHour`, `HomeToHour` | One row per witness |
| `DT_WarmthEvents` (new) | `WarmthChange` | Returned her plate, carried groceries, fed Sergeant, loud at night, visitor at midnight, hallway smells |
| `DT_GameRules` | `PatternVisitsPerDay`, `PatternDays`, `ShortVisitMinutes` | When visits become a pattern |
| `DT_HeatEvents` | existing `NoticedBy`, `FadeDays` | Already there |

## Build it small

- **Plain C++.** An `FWitnessModel` with observations, the pattern tally and the decision table, plus tests that run 14 in-game days in under a second.
- **Version 2 cut.** One witness (Doreen), the visitor pattern, smell and noise observations, three actions (warn, remark, tip) and a handful of warmth events. Gossip arrives in stage 2, when there is someone for her to gossip to besides Pruitt.
- **Debug view.** A console command prints Doreen's notebook, so you can tune without playing for a week.

## Done when

- The automated test runs two 10-day runs with 6 visitors a day that differ only in Doreen's starting warmth. The cold Doreen calls the tip line, and the warm one warns about the patrol car.
- In the editor, two playthroughs that treat Doreen differently end differently: one with her knocking to warn you, one with the circled flyer in the lobby.
- After a caught ending, the recap lists at least two things Doreen saw, with the day and time of each.

## Risks

- **Warmth you can't see.** Show it through behavior: she waves or she shuts her door, she leaves a plate or she doesn't. Never a bar over her head.
- **Too predictable.** A little randomness in who's home and awake keeps it from becoming a timetable to exploit, while the rules stay learnable.

**Content rules:** neighbors' reports work the way news stories describe them, with invented people and an invented sheriff's office (rules 6 and 10).
