# M9. Nerve

**In one line:** close calls rattle Ash, and a rattled Ash has shaky hands at the scale, a weaker voice in a haggle and a worse face for a deputy. Ordinary life brings calm back: sleep, a meal, the radio, a call home. Product never does.

| | |
| --- | --- |
| **Fits** | Version 5, which brings the radio (#170), the fridge and hot plate (#168) and Mom's calls (#164). The first effects can start in version 2, when close calls arrive. Stage 2 uses it in police stops. |
| **Builds on** | #164 family, #170 radio, #168 fridge and hot plate, #217 the first close call, the law design's composure check in interrogation (#74), and 278, 293 and 386 in the 500-idea list (bad dreams after a close call, a steady-breathing minigame, tiredness that shows in your hands) |
| **New here** | One hidden number that links close calls, lies and debt to how well you work, and a calm-down loop built only from ordinary life |
| **Size** | About 1 week for the number and three effects |

## How it plays

The first close call: a patrol car slows outside the window and moves on (#217). Nothing happens. But when you bag Kai's eighth that evening, the pinch is wider, and you overshoot twice. When Kai haggles, one of your answers comes out as "uh, I mean, sure", and he gets the better price. When someone knocks, the camera glances at the peephole before you move.

You don't see a meter. You see your hands.

That night you could keep working, or you could cook something on the hot plate, put the radio on and sleep. Next morning your hands are steady again. Or Mom calls. Talking to her helps, until she asks about the job (M10), and the lie costs some of the calm back.

## The rules

**One number.** Nerve runs from 0 (calm) to 100 (rattled). It is never shown, except as an accessibility option.

**What raises it.**

| Event | Change |
| --- | --- |
| A patrol car slows (`Heat.Patrol.Slowed`) | +15 |
| Police at the door (`Heat.Knock.Police`) | +25 |
| A search of your room (M4) | +20, +10 more if they found something |
| A rent or debt payment late (`Rent.Late`, `Debt.Late`) | +5 a day |
| Telling a lie to someone close (M10) | +3 |
| A stranger at the door you weren't sure about (M5) | +3 |
| Staying up past `TiredAfterHour` (M8) | +10 |

**What brings it down.** Only ordinary life. This is the content rule built into the mechanic: nothing Ash grows or sells is on this list, and none of it ever will be.

| Action | Change |
| --- | --- |
| A full night's sleep | -25, only -10 if Nerve was over 70 |
| Cooking a meal (#168) | -8 |
| An hour of the radio (#170) | -5 |
| A call with Mom (#164) | -10, then +3 for each lie she asks about |
| A walk outside (stage 3) | -8 |
| Talking with a friend who isn't a customer | -5 |

**What it changes, by band.**

| Nerve | Effect |
| --- | --- |
| Under 30 | Nothing. Most days are here. |
| 30 to 59 | The pinch on the scale is 1.5 times wider (M1). Customers sense it and haggle one step further. Knocks make the camera glance at the door. |
| 60 to 84 | A short bad dream after sleeping (278 in the 500-idea list), and sleep brings Nerve down by less. Police questions are harder: the composure check in the law design starts lower. The gut feeling about strangers (M5) gets less accurate. |
| 85 and over | Hands visibly shake. Exact weights on the pocket scale become hard. Ash's thoughts suggest taking a day off. |

**It's a spiral you can get out of.** High Nerve makes sleep work less, which keeps Nerve high. But every calming action always works a little, and a day off from selling (no orders, no knocks) always brings it down. The way out is to stop and live for a day, which costs money and customers: a real choice, not a punishment.

## How it connects

- **Exact bags (M1):** the pinch widens.
- **The search (M4):** nervous answers stretch an officer's search, and calm ones shorten it.
- **Who sent you? (M5):** a rattled player sees danger in every stranger, and the gut-feeling hint gets worse.
- **Lies (M10):** each lie to someone close costs a little calm.
- **Hours in the day (M8):** tiredness feeds it, so a schedule with no slack wears you down.
- **Story:** Mom's calls become a real resource with a real cost, which fits the story's "she asks what the job is" thread.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_NerveEvents` (new) | `Event`, `NerveChange` | Both lists above, keyed by the event tags that already exist |
| `DT_NerveBands` (new) | `MinNerve`, `PinchMultiplier`, `HaggleSteps`, `SleepRestore`, `ComposurePenalty` | What each band does |

## Build it small

- **Version 2.** The number, three raising events (patrol, knock, search) and one effect (the pinch), with sleep as the only calm.
- **Version 5.** The rest of the calming list as the room gains a radio, a hot plate and Mom's calls.
- **Hands on screen.** A small tremble in the first-person hands at 30 and over (#195 hands visible in version 5) does more than any meter.

## Done when

- After a patrol car slows, bagging an exact eighth is visibly harder. After a night's sleep and a cooked meal, it's back to normal.
- The automated test runs a scripted week and Nerve stays between 0 and 100, and a week of calm actions always brings it under 30.
- A check of `DT_NerveEvents` finds no product item among the calming rows. The data check can enforce this.

## Risks

- **Punishing the player twice.** A close call already costs heat. Keep the effects small and the way out clear, so Nerve adds tension, not misery.
- **Tone.** This is nerves after a scare, not an illness. No diagnosis, no medication, nothing that makes fun of anxiety. Calm comes from food, sleep, music and people.

**Content rules:** using product never calms Ash or gives any advantage, and there is no player use at all (rule 3). The data check should refuse a calming row that names product.
