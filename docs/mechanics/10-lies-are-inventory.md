# M10. Lies are inventory

**In one line:** every cover story you tell is something you now own and have to look after. Each lie has a strength, people who could break it, and things that prop it up, and two lies told to people who know each other are a risk waiting for the day they meet.

| | |
| --- | --- |
| **Fits** | Version 5 with one lie (Mom asks what the new job is). Stage 3 for lies to the landlord, neighbors and a day-job boss. Update 3 for detectives and court reading the same lies. |
| **Builds on** | 381 in the 500-idea list (lies the game remembers, one of that list's top picks), #108 and O14 a cover life that counts, #164 family, #74 interrogation, 382 and 578 in the 500-idea list (gig delivery as cover, a pre-sentence report that grades your cover life), and the demo story's thread about Mom |
| **New here** | How a lie is kept, how it breaks, what props it up, and why telling everyone the same thing is safer and also more fragile |
| **Size** | A day or two in version 5, using the story flags that already exist. About 2 weeks for the general version in stage 3. |

The demo story says it plainly: *She never asks for money. She asks what the job is. Every answer Ash can give is a lie.* This is the system that makes that line playable beyond one scene.

## How it plays

Version 5. Mom calls. "So what's the new job, baby?"

- "Deliveries." Easy to believe, Kai really does deliveries, and Mom will ask which app.
- "Warehouse temp again." She knows the warehouse laid you off. A weak lie.
- "Plant care for a guy." Half true. Hard to break, but if she ever sees the closet she'll know exactly what kind.

The game writes your answer down. Two weeks later, in the moving-up ending, Mom finds an envelope marked "for the shoulder". What she says next depends on what you told her, and on what Doreen told her in the lobby.

In stage 3 it gets bigger. You tell Pruitt you work nights at a bakery, to explain the visitors at odd hours. You tell your boss you're taking care of your mom. Doreen thinks you're a student. Each story is fine on its own. Then Pruitt and Doreen get talking at the building meeting (#247).

## The rules

**A lie** is a record: who believes it, what they believe (a tag such as `Cover.Job.Deliveries`), when you told it, and its strength.

**Strength** is support minus exposure.

- **Support** comes from things that make the lie true-ish: actually doing some delivery shifts (382 in the 500-idea list), owning a prop that backs it (a delivery bag, from the crafting thread), being seen leaving at the right times. Support fades if you stop.
- **Exposure** comes from people who know something that contradicts the lie and are connected to the believer. From the grapevine (M3), each witness holds observations with how sure they are; any observation that contradicts the lie, held by someone who talks to the believer, adds to exposure.

**Breaking.** Lies are checked whenever two connected people meet: a scripted scene, a building meeting, a phone call between characters. The chance a lie breaks at a meeting rises with the exposure the other person brings. Lies are also checked when the believer sees something directly, such as Mom visiting and the closet being open.

**Kinds of lie.**

| Kind | Easy to break? | When it breaks |
| --- | --- | --- |
| A plain lie ("warehouse temp") | Yes: one contradicting fact does it | Trust drops, and the believer asks harder questions next time |
| A half-truth ("plant care for a guy") | Only by a strong fact | It leaks: the believer gets closer to the truth anyway, without a scene |
| A supported lie ("deliveries", with real shifts) | Hard while you keep up the support | Rarely, but it costs hours every week (M8) |

**One story or many.** Telling everyone the same story means fewer contradictions to manage, but if it breaks with one person, it breaks with everyone they talk to. Telling each person something different means each break stays small, but there are more ways for two people to compare notes. Neither is right. That's the decision.

**Coming clean** is always an option. It ends the lie with a scene, costs trust now, and stops the exposure for good. With Mom it's the hardest scene in the game, which is why it should exist.

**Later, the law reads the same records.** In stage 2 and Update 3, a detective's questions in interrogation (#74) are checked against what you've told other people and what witnesses saw (735 in the 500-idea list). At sentencing, the pre-sentence report (578 in the 500-idea list) interviews the same people. A good cover life helps you there, and a tangle of lies hurts.

## How it connects

- **The grapevine (M3):** what witnesses know is the exposure.
- **Hours in the day (M8):** supporting a lie costs time, so a cover job is a lie you pay for in hours.
- **Nerve (M9):** every lie to someone close costs a little calm.
- **Crafting:** props that back a lie. The crafting thread has this.
- **Story:** Mom's thread, the moving-up ending's envelope, and Doreen and Pruitt as people who compare notes.
- **Law:** interrogation and sentencing read the same records instead of a separate system.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_CoverStories` (new) | `Claim`, `ContradictedBy`, `SupportedBy`, `Kind` | Each story you can tell, which facts break it and which activities or props back it |
| `DT_Characters` | `TalksTo` | Who passes things to whom. The same column the grapevine needs. |
| `DT_StoryScenes` | rows with `OnlyIf` on `Cover.` tags | Scenes that play differently for each story |

## Build it small

- **Version 5.** Written ([how the room plays](../../Data/Story/README.md#how-the-room-plays)), and it needs no new code. Mom's question (`Mom_Text`) is a scene with three choices, and each answer sets a story flag, which `DT_StoryScenes` already supports with `OnlyIf`. *Warehouse temp again* breaks on the spot, because she knows about the robot, and Ash has to pick a better one. After the day 13 call she comes back to whichever it was, and in the moving-up ending each answer has its own P.S. Coming clean is there too: she stops Ash, because she wants to hear it at her own table.
- **Stage 3.** A plain C++ `FCoverLedger` with lies, support and exposure, and a check that runs when connected characters meet. Tests run a scripted month.

## Done when

- In version 5, choosing "deliveries" and choosing "plant care for a guy" give different Mom scenes in the moving-up ending.
- In stage 3, the automated test gives two connected characters a contradicting fact at 0.8 confidence, and the lie breaks within a few in-game weeks in most runs. With high support, it rarely breaks in the same time.

## Risks

- **Writing load.** Each story needs lines for when it holds and when it breaks. Start with three stories for Mom and add more only for characters players actually talk to.
- **Players don't notice the system.** Make breaks loud and specific: the believer says exactly what they heard and from whom.

**Content rules:** lies and cover stories are about ordinary life and work, with invented people and places (rule 6).
