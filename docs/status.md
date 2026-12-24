# Where everything stands

What can be played today, what is built and tested but switched off, and what is only planned.

[Home](../README.md) · **Project status** · [Roadmap](roadmap.md) · [Patch notes](patch-notes/README.md) · [Bug hunt](bug-hunt/README.md) · [All docs](README.md)

## What can be played today

The browser version is one room, one plant, three regulars and a week with rent on Sunday, played in a phone browser. It is private: the developer tests it, and there is no public link.

It runs on the same C++ simulation and data tables the 3D game will use ([how it works](../Tools/prototype/README.md) and [its plan as a phone game](browser/mobile-game.md)).

## At a glance

**The browser version is 100% of the way** through its plan as a phone game: 6 of 6 steps are built.

| Stage | Groundwork | Built in 3D |
| --- | ---: | ---: |
| Version one, now | 95% | 0% |
| Stage 2 | 84% | 0% |
| The deputy test | 75% | 0% |
| Stage 3 | 80% | 0% |
| Stage 4 | 71% | 0% |
| After launch | 65% | 0% |

Groundwork is how much of the designs, numbers, tested code, words and art a stage needs is here. Built in 3D counts the Unreal assets its parts name, and a part that names none yet counts as one still to come. Both round down.

All 77 parts of the game have a design. Each count below is out of the parts that need that thing.

| Stage | Numbers | Tested code |
| --- | --- | --- |
| Version one, now (28 parts) | 21 of 22 | 15 of 18 |
| Stage 2 (10 parts) | 7 of 10 | 7 of 10 |
| The deputy test (1 part) | 1 of 1 | 1 of 1 |
| Stage 3 (22 parts) | 19 of 22 | 15 of 21 |
| Stage 4 (9 parts) | 2 of 4 | 0 of 3 |
| After launch (7 parts) | 3 of 5 | 2 of 7 |

Numbers means data tables and helper scripts. Tested code is C++ simulation code that has tests of its own. Code for later stages stays switched off until their turn.

## What exists for each part

✅ means it's in the repository, ⬜ means it's still to come, and an empty cell means the part doesn't need it.

Words means dialogue and other writing, drawings and maps. Art means models, sounds and pictures. Months are estimates.

Tap the line under a later stage to open it. There, "Tested, switched off" means written and tested, and waiting for its turn. "Only planned" means still to be made.

### Version one, being built now

Months 0 to 9.

| Part | Design | Numbers | Code | Words | Art | Unreal guide |
| --- | :---: | :---: | :---: | :---: | :---: | --- |
| [The studio and the hallway](level/studio-layout.md) | ✅ | ✅ |  | ✅ | ✅ | [First month, week 3, then build week 2](guides/first-month/week-3.md) |
| [Picking things up and using them](demo/one-room-demo.md#the-features) | ✅ |  |  |  |  | [First month, week 4, then build week 3](guides/first-month/week-4.md) |
| [The demo room as the debug room](guides/debug-room.md) | ✅ |  | ✅ |  |  | [Build week 1 on](guides/debug-room.md) |
| [The clock, day and night](demo/one-room-demo.md#the-features) | ✅ | ✅ |  |  |  | [Build week 4](guides/build-weeks/weeks-01-04.md#week-4-time-passes) |
| [The plant, its water and its lamp](../Plugins/FeloniousSim/README.md#how-the-plant-works-in-short) | ✅ | ✅ | ✅ |  | ✅ | [Build weeks 5 to 9](guides/build-weeks/weeks-05-09.md) |
| [Drying on the line and curing in jars](demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) | ✅ | ✅ | ✅ |  | ✅ |  |
| [Trimming, weighing and bagging](../Plugins/FeloniousSim/README.md#how-crafting-works-in-short) | ✅ | ✅ | ✅ |  | ✅ | [Build weeks 10 to 12](guides/build-weeks/weeks-10-13.md) |
| [Naming your product](guides/demo-screens/name-your-product.md) | ✅ | ✅ | ✅ |  |  | [Build week 13](guides/build-weeks/weeks-10-13.md#week-13-name-your-product) |
| [The phone and its orders](guides/demo-screens/phone.md) | ✅ | ✅ | ✅ | ✅ | ✅ | [Build week 14](guides/build-weeks/weeks-14-18.md#week-14-the-phone-buzzes-with-orders) |
| [Regulars at the door](demo/people-at-the-door.md) | ✅ | ✅ | ✅ | ✅ | ✅ | [Build weeks 15 and 16](guides/build-weeks/weeks-14-18.md#weeks-15-and-16-three-regulars-at-the-door) |
| [Prices, haggling, the cash jar and rent](../Plugins/FeloniousSim/README.md#how-selling-works-in-short) | ✅ | ✅ | ✅ |  | ✅ | [Build weeks 17 to 19](guides/build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling) |
| [Sleep, the day's summary and saving](../Plugins/FeloniousSim/Saving.md) | ✅ |  | ✅ |  |  | [Build weeks 20 and 21](guides/build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) |
| [Sounds and music](audio/README.md) | ✅ | ✅ | ✅ |  | ✅ | [Build week 22](guides/build-weeks/weeks-19-22.md#week-22-satisfying-sounds) |
| [Screens, icons and controls](ui/README.md) | ✅ | ✅ |  | ✅ | ✅ | [From build week 3, a screen with each feature](guides/demo-screens/README.md) |
| [Settings and accessibility](demo/settings-and-accessibility.md) | ✅ | ✅ | ✅ |  |  | [Build week 23](guides/build-weeks/weeks-23-26.md#settings-before-the-testers-come) |
| [Movement and animation](animation/README.md) | ✅ |  |  | ✅ | ✅ | [Build weeks 2 to 16, each with the thing it moves](animation/README.md#put-a-motion-on-a-door-step-by-step) |
| [The first ten minutes](demo/first-ten-minutes.md) | ✅ | ✅ |  |  |  | [A little with each feature](demo/first-ten-minutes.md#what-this-adds-to-the-build-order) |
| [Story and dialogue](story/demo-story.md) | ✅ | ✅ | ✅ | ✅ |  | [Build week 13, when the lines are imported](guides/build-weeks/weeks-10-13.md#week-13-name-your-product) |
| [Tuning the first week](balance/week-one.md) | ✅ | ✅ |  |  |  | [Build week 23](guides/build-weeks/weeks-23-26.md#week-23-tuning) |
| [Playtests and the fun check](playtest/README.md) | ✅ | ✅ | ✅ | ✅ |  | [Build weeks 9, 18 and 24](playtest/README.md) |
| [Builds you can hand to somebody](guides/builds-and-releases.md) | ✅ | ✅ |  |  |  | [When a tester gets the first build](guides/making-a-build.md) |
| [Privacy, the player license and credits](legal/README.md) | ✅ |  |  | ✅ |  | [Before the first tester, about build week 9](legal/README.md) |
| [Tests inside Unreal](guides/tests-in-unreal.md) | ✅ | ✅ |  |  |  | [Switched on in build week 1](guides/tests-in-unreal.md) |
| [Co-op for up to four](multiplayer.md) | ✅ |  | ✅ |  |  |  |
| [Val, who buys the extra](proposals/cheap-buyer-and-offers.md#part-2-val-who-buys-the-extra) | ✅ | ✅ | ✅ |  |  |  |
| [Discounts, fat bags and thin bags](mechanics/16-the-price-at-the-door.md) | ✅ | ✅ | ✅ |  |  |  |
| [Offering less by text](proposals/cheap-buyer-and-offers.md#part-1-offering-less-by-text) | ✅ | ✅ | ✅ |  |  |  |
| [Regulars order bigger bags](proposals/lamps-and-gear.md#regulars-order-bigger-bags) | ✅ | ⬜ | ✅ |  |  |  |

### Stage 2: someone is watching

Months 9 to 15, with demo version 2.

<details>
<summary>10 parts, 7 with tested code</summary>

| Part | Where it stands | Design | Numbers | Code | Words | Art |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| [Heat: what gives you away](../Plugins/FeloniousSim/README.md#how-heat-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [The neighbor, the landlord and police at the door](demo/people-at-the-door.md#what-each-demo-version-needs) | Tested, switched off | ✅ | ✅ | ✅ | ✅ | ✅ |
| [Smell, hiding and the search](mechanics/02-smell-as-air.md) | Only planned | ✅ | ⬜ | ⬜ |  | ✅ |
| [The stash under the floor](../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  | ✅ |
| [Shaky hands after a close call](../Plugins/FeloniousSim/README.md#how-nerve-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [Neighbors who talk, and buyers you can't trust](mechanics/03-the-grapevine.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [The case police build](../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [The deputy on your street](design/street-deputy.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [After the arrest](design/after-the-arrest.md) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [Learning recipes from the room and from people](../Plugins/FeloniousSim/README.md#how-recipes-are-learned-in-short) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |

</details>

### The deputy test

Around month 15.

<details>
<summary>1 part, 1 with tested code</summary>

| Part | Where it stands | Design | Numbers | Code | Words | Art |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| [The deputy test](proposals/solo-cop-career.md) | Tested, switched off | ✅ | ✅ | ✅ | ⬜ |  |

</details>

### Stage 3: a neighborhood

Months 16 to 26, with demo versions 3 to 5.

<details>
<summary>22 parts, 15 with tested code</summary>

| Part | Where it stands | Design | Numbers | Code | Words | Art |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| [Regulars who remember](../Plugins/FeloniousSim/README.md#how-regulars-remember-in-short-demo-version-3) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [The phone between the scenes](story/phone.md) | Only planned | ✅ | ✅ | ⬜ | ✅ | ⬜ |
| [Making change by hand](mechanics/06-making-change.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [Free samples](../Plugins/FeloniousSim/README.md#how-regulars-remember-in-short-demo-version-3) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [Cash in bricks](../Plugins/FeloniousSim/README.md#how-cash-bricks-work-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  | ✅ |
| [Pre-rolls from Shake](../Plugins/FeloniousSim/README.md#how-pre-rolls-work-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [Skills that grow by doing](../Plugins/FeloniousSim/README.md#how-skills-work-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [Strains and breeding](../Plugins/FeloniousSim/README.md#how-strains-and-genetics-work-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  | ✅ |
| [Pests, mold and a bad batch](proposals/grow-problems.md) | Tested, switched off | ✅ | ✅ | ✅ |  | ✅ |
| [Exact buds](mechanics/01-bud-by-bud.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [The recipe notebook](../Plugins/FeloniousSim/README.md#how-the-notebook-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [Gear that breaks and home repairs](../Plugins/FeloniousSim/README.md#how-gear-wears-out-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  | ✅ |
| [The radio](audio/radio.md) | Only planned | ✅ | ✅ | ⬜ | ✅ | ⬜ |
| [Hours, nerve and cover stories](mechanics/08-hours-in-the-day.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [The long climb](design/progression.md) | Only planned | ✅ | ✅ | ⬜ |  |  |
| [The town past the Halcyon](world/README.md) | Tested, switched off | ✅ | ✅ | ✅ | ✅ | ⬜ |
| [Rival crews](design/rivals.md) | Tested, switched off | ✅ | ✅ | ✅ | ✅ | ⬜ |
| [Running the laundromat](design/fronts.md) | Tested, switched off | ✅ | ✅ | ✅ |  | ⬜ |
| [Money washing and the first front](../Plugins/FeloniousSim/README.md#how-money-washing-works-in-short) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [The financial investigator](https://claude.ai/artifact/UHZ27bHP4M1QTcimAgqbcV) (private) | Tested, switched off | ✅ | ✅ | ✅ |  |  |
| [Vehicles and deliveries](design/vehicles.md) | Tested, switched off | ✅ | ✅ | ✅ |  | ⬜ |
| [Making your character](../Data/Character/README.md) | Only planned | ✅ | ✅ |  |  | ⬜ |

</details>

### Stage 4: demo and Early Access

Months 26 to 38, with demo version 6.

<details>
<summary>9 parts, none with tested code</summary>

| Part | Where it stands | Design | Numbers | Code | Words | Art |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| [Achievements and stats](design/achievements.md) | Only planned | ✅ | ✅ | ⬜ |  |  |
| [Endings, save slots and difficulty](demo/one-room-demo.md#later-versions) | Only planned | ✅ | ⬜ |  | ✅ |  |
| [The last tenant was you](mechanics/12-the-last-tenant-was-you.md) | Only planned. Waits for version 6's endings, version 2's floorboard and the player's own file | ✅ | ⬜ | ⬜ |  |  |
| [The Steam page](marketing/steam-store-page.md) | Logo pictures are drafted. Screenshots need the finished room | ✅ |  |  | ✅ | ✅ |
| [Devlogs, the trailer and press](marketing/README.md) | The first devlog waits for the developer to read it | ✅ |  |  | ✅ |  |
| [Age ratings and store rules](research/age-ratings-and-stores.md) | Written, nothing to build | ✅ |  |  |  |  |
| [Money and the business steps](business/budget-and-timeline.md) | Part 1 of the checklist is free and can be done now | ✅ |  |  |  |  |
| [Other languages](translation/README.md) | Only planned. Translating waits until the lines stop changing | ✅ | ✅ |  | ⬜ |  |
| [Sandbox run](design/mods-cheats-and-security.md#built-in-cheats-the-sandbox-run) | Only planned. Builds on the debug room's commands, with the difficulty presets | ✅ |  | ⬜ |  |  |

</details>

### After launch

Updates 1 to 5.

<details>
<summary>7 parts, 2 with tested code</summary>

| Part | Where it stands | Design | Numbers | Code | Words | Art |
| --- | --- | :---: | :---: | :---: | :---: | :---: |
| [Cooked products](design/products.md) | Only planned | ✅ | ✅ | ⬜ |  |  |
| [The crew](design/crew.md) | Tested, switched off | ✅ | ✅ | ✅ | ✅ |  |
| [Prison and courts](design/after-the-arrest.md) | Only planned | ✅ | ⬜ | ⬜ |  |  |
| [Community servers](multiplayer.md) | Only planned. Needs Unreal built from source first | ✅ |  | ⬜ |  |  |
| [While you're away](mechanics/13-while-youre-away.md) | Tested, switched off. Waits for the community servers | ✅ | ✅ | ✅ |  |  |
| [Mods](design/mods-cheats-and-security.md) | Only planned. Proposed, and waits for the Early Access launch | ✅ |  | ⬜ |  |  |
| [Player cops](https://claude.ai/artifact/UHZ27bHP4M1QTcimAgqbcV) (private) | Only planned | ✅ | ⬜ | ⬜ |  |  |

</details>

<!-- The part up to the next marker follows the Unreal project. -->

## The Unreal build, when its turn comes

There is no Unreal project file yet, and nothing has run in the real Unreal editor. The browser game goes much further before the engine is touched ([decided on 23 December 2026](proposals/perfect-weed-simulator.md#where-the-game-stands-today)).

None of the 10 steps to the fun check is done yet. The fun check asks whether selling the first harvest is fun. This page can't see any work before [session 5](guides/first-month/week-1.md#session-5-make-the-real-project), which makes the project.

<details>
<summary>The 10 steps to the fun check</summary>

| Guide | What it ends with | Status |
| --- | --- | --- |
| [First month, week 1](guides/first-month/week-1.md) | The tools, and the real project | Not yet |
| [First month, week 2](guides/first-month/week-2.md) | Blueprints, in a sandbox you can break | Not yet |
| [First month, week 3](guides/first-month/week-3.md) | The studio in gray boxes | Not yet |
| [First month, week 4](guides/first-month/week-4.md) | Pick up a watering can | Not yet |
| [Build weeks 1 to 4](guides/build-weeks/weeks-01-04.md) | Doors, using things, and time that passes | Not yet |
| [Build weeks 5 to 9](guides/build-weeks/weeks-05-09.md) | A plant you can keep alive or kill | Not yet |
| [Build weeks 10 to 13](guides/build-weeks/weeks-10-13.md) | Trim, weigh, bag and name it | Not yet |
| [Build weeks 14 to 18](guides/build-weeks/weeks-14-18.md) | Texts, knocks, haggling and cash | Not yet |
| [Build weeks 19 to 22](guides/build-weeks/weeks-19-22.md) | Rent, sleep, saving and sounds | Not yet |
| [Build weeks 23 to 26](guides/build-weeks/weeks-23-26.md) | Tuning, then the fun check | Not yet |

</details>

<!-- End of the part that follows the Unreal project. -->

## Choices still open

Nothing is held up by these: the designs already follow the suggested answers. They are listed by when a change would start to cost something.

More of them, mostly about code, are [questions on GitHub](https://github.com/SubparSalad/FeloniousActivity/issues?q=is%3Aissue+is%3Aopen+label%3Aquestion).

### While version one is being built

<details>
<summary>17 choices</summary>

- [The first ten minutes](demo/first-ten-minutes.md#settled-for-now). Cheap to change until Unreal build weeks 4, 20 and 15.
  - The window goes dark at 8 p.m. Night's rules, such as bedtime and late visitors, still start at 10 p.m. (NightStartHour)
  - The end-of-day summary has a plant line, only when something is wrong with the plant or it's ready
  - A sale's cash goes straight into the jar
- [The studio and the hallway: measured floor plan](level/studio-layout.md#decisions-for-the-director). The first one comes up in Unreal session 15.
  - Walking speed indoors
  - The chain's gap
  - Which side the front door hinges
  - The street below in version one
- [Screens and HUD](ui/README.md#decisions-for-the-director)
  - Street prices on the price screen
  - Sound captions off by default
  - Interaction hints: Always by default
  - Plain UMG now, Common UI at stage 4
- [Audio direction: music and background sound](audio/README.md#choices-to-check-with-your-ears). Before Unreal build week 22. They need ears, not a computer.
  - There's a floor above 4B, for the footsteps
  - 4C plays the same record every evening
  - Both radio stations play records after ten
- [Legal drafts](legal/README.md#decisions-for-you). The first three come up before the first tester, about Unreal build week 9.
  - L1 Which email address do testers and players write to?
  - L2 May Anthropic train its AI on what you show Claude?
  - L3 How long do you keep a tester's things?

</details>

### At the fun check

<details>
<summary>4 choices</summary>

- [Where demo versions 2 to 6 go](roadmap.md#later-one-room-demo-versions)
- [When the Steam page goes up](marketing/steam-store-page.md#the-early-version-for-a-page-with-only-the-one-room-demo)
- [Corvale: the town past the one-room demo](world/README.md#questions-for-you)
  - W1 Should demo version 5 move from stage 3 to stage 4?
  - W2 Should stage 2 start with the smallest version of the arrest?

</details>

### Before stage 2

<details>
<summary>19 choices</summary>

- [The people outside the door](demo/people-at-the-door.md#choices-for-the-director)
  - Should a police knock wake you?
  - When is rent taken in version two?
  - Does Doreen being out make the hallway safer?
  - Is Mitch's nod too easy?
- [After the arrest](design/after-the-arrest.md#12-choices-you-may-want-to-change)
  - A short court morning comes in stage 2
  - Dialing the one call from memory
  - The week on bail is seven days on any clock
  - An appointment takes two hours
  - Your guess in the cell
  - A first arrest can't reach prison
  - You can sell while on bail
  - Rent after a stay is one week
  - The $300 in court costs, the late fee and the limits on day work
  - Day work for every broke player
  - Regulars come back
- [The one-room demo's story](story/demo-story.md#decisions-for-the-director)
  - The fronted ounce
  - Is the ending too long?
  - The third ending
  - Tobes

</details>

### Before stage 3

<details>
<summary>12 choices</summary>

- [Rivals and territory](design/rivals.md#decisions-for-the-director)
  - T2 One detective for the whole town in solo and co-op, so being second protects you?
  - T3 No gunfights before Later?
  - T4 The five crews and their names
  - T5 Is Billie Marsh the hand behind the demo's index card and a former student of Plumber's? Is Tobes her scout?
  - T6 Turf fades on in-game days in solo and co-op, real days only on servers? The economy design says real days.
  - T7 The story research has a rival recruiting local kids in Act 2
- [Long-term progression](design/progression.md#open-questions)
  - P3 Should skill travel between runs?
  - P5 Nerve's effect on dialogue checks
  - P6 M8's proposed DT_Chores has a SkillName column
- [Vehicles and deliveries](design/vehicles.md#questions-worth-playing-before-deciding)
  - Is a minute and a half at the curb tense, or just long?
  - Is an arrest for one bag on the seat fair the first time?
  - Do you want the car in Early Access even if it costs something else?

</details>

### Before the Steam page and Early Access

<details>
<summary>19 choices</summary>

- [What Early Access costs](research/similar-games.md#what-this-means-for-the-plan)
- [Legal drafts](legal/README.md#decisions-for-you)
  - L4 May people earn money from videos of the game?
- [Corvale: the town past the one-room demo](world/README.md#questions-for-you)
  - W3 Character creation lets you come from the farm county, the suburb or the port in stage 4, but those districts open in Updates 1 and 2 and later. What then?
  - W4 Does the name Corvale stay?
- [Long-term progression](design/progression.md#open-questions)
  - P4 Add the other eleven backgrounds and the perks and flaws to stage 4 on the roadmap?
- [Settings and accessibility](demo/settings-and-accessibility.md#decisions-for-the-director)
  - Safe colors instead of a colorblind mode?
  - Changing keys in version 6, not later?
- [M12. The last tenant was you](mechanics/12-the-last-tenant-was-you.md#decisions-for-the-director). Six questions about the last tenant mechanic, each with a recommended answer. None blocks anything before demo version 6.
  - R1 Should anything you can spend cross over, such as cash left under the board?
  - R2 Pick a line, or type your own?
  - R3 Which endings leave a mark?
  - R4 Does the evicted card say a note was left?
  - R5 Does Ash notice the handwriting?
  - R6 Does the list follow the player into the full game?
- [Age ratings and store rules: where this game can be sold](research/age-ratings-and-stores.md#decisions-for-you)
  - How far does the teen prologue go?
  - Who rates the game for Australia?
  - Do we say that AI helped write the game?
  - Does co-op get its own voice or text chat?
  - Russian and Korean translations?
  - Gambling minigames?

</details>

### After launch

<details>
<summary>11 choices</summary>

- [Corvale: the town past the one-room demo](world/README.md#questions-for-you)
  - W5 Is one more district per update the right rhythm?
- [The invented product line](design/products.md#decisions-for-the-director)
  - K1 Are lab products invented, instead of stand-ins for real drugs (G23)?
  - K2 The names
  - K3 Update 1 makes two products and buys one
  - K4 The Dry Spell offer never goes away
  - K5 Your own cracked batch: smash it or sell it
  - K6 Passenger starts out legal
  - K7 Small Hours is an invented species that nobody eats
- [The crew](design/crew.md#questions-worth-playing-before-deciding)
  - Is a crew of twelve (MaxCrew) fun, or a spreadsheet?
  - Should the game ever confirm that someone talked, or only show CI-1 at discovery?
  - Is one late week the right line?

</details>

### No date yet

<details>
<summary>42 choices</summary>

- [The first ten minutes](demo/first-ten-minutes.md#open-questions-and-who-has-them)
  - In the grower's cut: the slow packet on day 3 and offered at the first replant, or held back until after the first rent (the two orders, counted)
  - In the grower's cut: Plumber's branch on day 2 (without it)
- [Running a front business](design/fronts.md#decisions-for-the-director)
  - N1 Lorna sells on terms: $500 down, then half of each week?
  - N2 Soap as real boxes that pile up?
  - N3 No line on the page until Bookkeeping 4, only Lorna's face?
  - N4 Does Lorna ever find out?
  - N5 The visit as text first, and a scene only if there's time?
  - N7 New machines at $750 instead of $1,500?
  - N8 Does an old page still count after an arrest?
- [Mods, cheats and security](design/mods-cheats-and-security.md#decisions-for-you)
  - M1 Do mods go into the player license (L5)?
  - M2 Does a modded run earn achievements?
  - M3 Workshop: open to all, or approved one by one?
  - M4 Steam Workshop or mod.io?
- [Where players gather, and how to run that place](marketing/community.md#decisions-for-you)
  - C1 A Discord at all?
  - C2 Adults only, with Discord's own switch?
  - C3 Who helps you look after it?
- [The browser game's own web page](marketing/phone-game-page.md#choices-for-you)
  - "Free"
  - "For adults"
  - The plant
  - The word "cannabis"
- [Who everybody is](story/characters.md#facts-that-were-settled-here)
  - Does Lenny have a car or a truck?
  - Who gave Lenny the number?
  - How old is the robot?
  - Is Mom working?
  - Whose electric bill is it?
  - Does Mr. Pruitt say please?
  - Thirty years or thirty-one, for Doreen?
  - Is Denise a voice or texts?
  - When does Wren knock, if she works nights?
- [To review: police balance after the warrant fix](to-review/police-balance.md#the-choices)
  - A search that finds nothing to charge
  - How often police search
  - No hire pays for itself on today's numbers
- [To review: week two's balance](to-review/week-two-balance.md#choices-made-without-you)
  - The values the waiting rules switch on with
  - The first Maui Wowie sale "by day 10"
  - Drying's cost to a casual player, a fifth of their money
  - When the second packet comes, and what's in it
  - Maui Wowie earning less than quick seeds in the first two weeks ($539 against $613 for a careful player)
  - How hard a capful too many hits, once plant food is on
  - Whether the hairs alone can tell when to cut
  - The PC demo's own test shows far less money in week two than this page ($190 left for a careful player, and an ordinary one misses the second rent in 3 runs of 10)
  - A seed planted at dusk was counted as starved of light
  - How the simulated players set a price by the bud

</details>

### Ideas to keep or cut, any time

New ideas, by number. One gets built after the developer keeps it. A link marked private opens only for the project's owner.

- [Ten mechanics worked out in depth](mechanics/README.md#the-ten): M1 to M10
- [Crafting ideas](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy): C1 to C25 (private)
- [Growing ideas](https://claude.ai/artifact/QvJEPxNW21wyGBC63g6keb): G1 to G33 (private)
- [Law side ideas](https://claude.ai/artifact/UHZ27bHP4M1QTcimAgqbcV): L1 to L31 (private)
- [Economy ideas](https://claude.ai/artifact/VjzDHJ2m5LbtksPMfazeHk): E1 to E9 (private)
- [500 more ideas](https://claude.ai/artifact/KoKkDEQtUAFFWdfYBT4E3S): 241 to 740 (private)

## A reading order for somebody new

**What the game is**

1. [Felonious Activity](../README.md): The pitch, the stages and where everything is.
2. [One-room demo: version one and build order](demo/one-room-demo.md): What version one holds, feature by feature, and the test for each.
3. [The first ten minutes](demo/first-ten-minutes.md): What playing it is like, beat by beat.

**What it looks and sounds like**

4. [Screens and HUD](ui/README.md): Every screen, drawn.
5. [The studio and the hallway: measured floor plan](level/studio-layout.md): The room, measured.
6. [The one-room demo's story](story/demo-story.md): Who everybody is and how it can end.

**How it gets made**

7. [Your first month](guides/first-month/README.md): Twenty sessions from never having opened Unreal to a watering can you can pick up.
8. [Build weeks: hooking the game up in Unreal](guides/build-weeks/README.md): The 26 weeks after that.
9. [Blueprint or C++?](guides/blueprint-or-cpp.md): Which of Unreal's two ways to use for a new thing, and who makes what.
10. [Unreal words](guides/unreal-words.md): Look a word up when a page uses one you don't know.
11. [Content rules](content-rules.md): The ten rules everything has to pass.

**Where it goes later**

12. [Roadmap](roadmap.md): The whole order, stage by stage.
13. [After the arrest](design/after-the-arrest.md): What happens when you get caught.
14. [Corvale: the town past the one-room demo](world/README.md): The town past the front door, with maps.
15. [The invented product line](design/products.md): The invented products, the strangest page here.

## Not sorted yet

These arrived without being added to a part of the game in `Tools/status/systems.toml`.

- [docs/research/exploit-hunt.md](research/exploit-hunt.md)
- [docs/research/same-game-audit.md](research/same-game-audit.md)
- [docs/research/strain-name-trademarks.md](research/strain-name-trademarks.md)
- [docs/to-review/aaa-polish.md](to-review/aaa-polish.md)
- [docs/to-review/ads-and-visitor-counts.md](to-review/ads-and-visitor-counts.md)
- [docs/to-review/answers-to-a-touch.md](to-review/answers-to-a-touch.md)
- [docs/to-review/big-moments.md](to-review/big-moments.md)
- [docs/to-review/browser-graphics.md](to-review/browser-graphics.md)
- [docs/to-review/characters.md](to-review/characters.md)
- [docs/to-review/cheap-buyer-and-offers.md](to-review/cheap-buyer-and-offers.md)
- [docs/to-review/exploit-hunt.md](to-review/exploit-hunt.md)
- [docs/to-review/full-demo-money.md](to-review/full-demo-money.md)
- [docs/to-review/game-sound.md](to-review/game-sound.md)
- [docs/to-review/github-banner.md](to-review/github-banner.md)
- [docs/to-review/github-cleanup.md](to-review/github-cleanup.md)
- [docs/to-review/growing-bigger.md](to-review/growing-bigger.md)
- [docs/to-review/hanging-and-jarring.md](to-review/hanging-and-jarring.md)
- [docs/to-review/idle-github-work.md](to-review/idle-github-work.md)
- [docs/to-review/lamps-and-gear.md](to-review/lamps-and-gear.md)
- [docs/to-review/learning-to-grow.md](to-review/learning-to-grow.md)
- [docs/to-review/legal-protection.md](to-review/legal-protection.md)
- [docs/to-review/light-timer-and-flower-picking.md](to-review/light-timer-and-flower-picking.md)
- [docs/to-review/loupe-and-feeding.md](to-review/loupe-and-feeding.md)
- [docs/to-review/matching-assets.md](to-review/matching-assets.md)
- [docs/to-review/offline-rules.md](to-review/offline-rules.md)
- [docs/to-review/open-choices.md](to-review/open-choices.md)
- [docs/to-review/play-test-3.md](to-review/play-test-3.md)
- [docs/to-review/police-balance.md](to-review/police-balance.md)
- [docs/to-review/price-haggling.md](to-review/price-haggling.md)
- [docs/to-review/quality-score.md](to-review/quality-score.md)
- [docs/to-review/quiet-stretches.md](to-review/quiet-stretches.md)
- [docs/to-review/same-game-audit.md](to-review/same-game-audit.md)
- [docs/to-review/save-plan.md](to-review/save-plan.md)
- [docs/to-review/seed-packets-and-nights.md](to-review/seed-packets-and-nights.md)
- [docs/to-review/strain-lineage.md](to-review/strain-lineage.md)
- [docs/to-review/strip-rescue-lines.md](to-review/strip-rescue-lines.md)
- [docs/to-review/teaching-lines.md](to-review/teaching-lines.md)
- [docs/to-review/week-two-balance.md](to-review/week-two-balance.md)

## How this page is made

`python3 Tools/status.py` makes it from what is really in the repository, with [the list of parts](../Tools/status/systems.toml) and [the plan](../Tools/status/plan.toml).

Don't edit it by hand, and leave it out of pull requests. The weekly checks bring it up to date, so it can be a week behind.
