# Data for the deputy test

The tables behind the one-hour test that comes after stage 2: one case at the Halcyon, played alone as the sheriff's deputy. The design is [the first test](../../docs/proposals/solo-cop-career.md#the-first-test-the-other-side-of-the-door), and how the hour plays by these numbers is in [the plugin's README](../../Plugins/FeloniousSim/README.md#how-the-deputy-test-works-in-short).

**The rules are built, and switched off.** The switch is the `DeputyRules` column of `DT_GameRules`: a row of `DT_DeputyRules`, or `None`. Every preset says `None`, and `python3 Tools/check-data.py` refuses anything else. When it's time to play the hour, it gets a preset of its own.

**What isn't here.** What a card is worth, how fast it fades and what a judge needs to sign are the police's own numbers, in `Data/Law`. What the defense can take away, and the sentence, are in `Data/Custody`. This hour plays by the same rules that are used against you, so tuning those tables tunes this too.

Nobody is named, except Doreen from 4A, who is in the story's cast. 2C and 1B are "the one from 2C" and "the one from 1B" until somebody writes them.

## DT_DeputyRules: the shape of the hour

| Column | What it means |
| --- | --- |
| `CaseRules`, `CustodyRules` | The rows of `DT_CaseRules` and `DT_CustodyRules` the hour plays by |
| `Shifts`, `BlocksPerShift` | Three shifts of three blocks. A block buys one thing: a look, a knock, or going back to check something |
| `ShiftStartHour`, `BlockHours` | On the clock: 8:00, and two hours a block. A shift has to end the day it starts |
| `NightNoteHour` | When the deputy saw the light in 2C, the night before the first shift |
| `JudgeAsksPerShift` | How often the judge will see you in one shift. Asking costs no block |
| `SearchSecondsPerBlock` | Real seconds to search with, for every block left in the shift. A whole shift is 135 seconds |
| `TalkPatience` | How many wrong cards 2C will look at before they ask for a lawyer |
| `ShowCardNotice`, `WarrantNightNotice` | How much 2C notices when you show a card, and in a night with a signed warrant |
| `NoticeWaryAt`, `NoticeMovesAt` | How much is enough to look wary, and enough to move everything before the next morning |
| `ProductGrams`, `CashUSD` | What there is to find |

## DT_DeputyLeads: what can end up in the file

One row is one card. `Tip_2C`, `Tip_1B`, `NightNote` and `Doreen_4A` are in the file on the first morning, two for each door, so nothing says which door is the right one.

| Column | What it means |
| --- | --- |
| `How` | `InFile` on the first morning, `Legwork` for a block, `Knock` for a block and a reason, or `Lie`: what you get for catching one |
| `Door` | Which door the card is about: `2C`, who is growing, or `1B`, who has done nothing wrong |
| `Evidence` | What kind of evidence it is, a row of `DT_CaseEvidence`. `None` for a knock that only clears somebody |
| `Times` | How much of it: 1 is that row's `Strength` |
| `Shows` | What going back to check it finds. `Holds`: it counts in full from then on. `Clears`: it was wrong, and 1B is cleared. `None`: there's nothing to check |
| `bFirstBlockOnly` | Only in the first block of a shift, before the truck comes |
| `bAfterClearing` | Only talks to a deputy who has cleared 1B |
| `Notice` | How much 2C notices |
| `Who`, `WhoAge` | Who says it. Everybody is 18 or older. The age is 0 where it's nobody |
| `DisplayName`, `Card`, `FollowUp` | The card's title, what's on it, and what checking it finds |

## DT_DeputyClaims: what 2C says at the door

Each row is something 2C says (`Says`). `BrokenBy` is the one card that breaks it, or `None` where it's true. `Caught` is what they say when it breaks, and `Shrug` when you show them anything else.

## DT_DeputySpots: where to look

`Seconds` is how long a spot takes, and `Concealment` how often, out of 100, a look misses what's in it. A spot that a lead gave away is never missed. `bPlants` is the one spot with the plants. `YouDo` is what the player does there.

The floor uses the same number as the hiding spot you build yourself (`Stash_Floorboard` in `DT_Equipment`), and the check says so if they come apart.

## DT_DeputyHides: where everything is

One row is one way the flat can be. A second try never gets the row it had before.

| Column | What it means |
| --- | --- |
| `ProductSpot`, `PackagingSpot`, `CashSpot` | Where the three things are |
| `MovesTo` | Where the product goes if 2C got nervous. The plants and the cash are gone altogether |
| `ToldBy` | The lead that gives this hiding place away. Each row has its own, so no lead always says it |
| `Tell` | How it gives it away, in words |

## DT_DeputyJudge: what the judge says

`Kind` is `Ruling` for her answer, and `Card` for what she says about one card. The row names are the answers the code can give, so a line can be reworded but a row can't be renamed or left out. "No" should always say why: that's one of the things the test has to prove.
