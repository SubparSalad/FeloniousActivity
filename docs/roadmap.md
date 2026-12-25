# Roadmap

What is being made now, what comes next and what comes later, as Felonious Activity grows in updates.

[Home](../README.md) · [Project status](status.md) · **Roadmap** · [Patch notes](patch-notes/README.md) · [Bug hunt](bug-hunt/README.md) · [All docs](README.md)

## At a glance

| Step | When | What it is |
| --- | --- | --- |
| [Browser version](#done-the-browser-version) | Done | The one-room demo as a phone game, on the same rules the 3D game will use. Closed on 24 December 2026. |
| [Groundwork for the PC game](#now-groundwork-for-the-pc-game) | Now | The one-room demo's code, data and content, made in this repository. |
| [Stage 1 in Unreal](#before-launch) | Next | The same room in 3D, from the day the Unreal project is made. |
| [Stage 2](#stage-2-heat-and-ai-cops) | Later | Heat and AI cops: somebody notices what you do, up to a raid, arrest and bail. |
| [The deputy test](#the-deputy-test-one-hour-as-a-cop) | Later | One hour played as a sheriff's deputy, to decide about a cop career. |
| [Stage 3](#stage-3-playable-slice) | Later | One small neighborhood with residents, a front business, a car and co-op. |
| [Stage 4](#stage-4-demo-then-early-access) | Later | A Steam page, a free demo and playtests, then Early Access. |
| [After launch](#after-launch) | Later | Five updates, from cooked products to player cops, then more towns and products. |

Month ranges are estimates, assuming about 20 to 30 hours a week. The fun check at the end of stage 1 is the first real measure of pace.

## Now: groundwork for the PC game

The one-room demo's code, data and content are made here first, so that much of it is ready when the Unreal project starts. This was [decided on 24 December 2026](proposals/perfect-weed-simulator.md#where-the-game-stands-today).

- **What is ready:** [project status](status.md) counts it, part by part.
- **What still stands between it and a playable room:** [what the demo still lacks](demo/demo-readiness.md).
- **Picked, not built yet:** an order's price can move until the bag changes hands, and each pot gets its own lamp and timer ([the list](to-review/open-choices.md#picked-again-on-24-december)).

## Done: the browser version

The browser version is the one-room demo as a phone game: one room, three regulars and rent on Sunday. It was closed on 24 December 2026, and nothing more is built in it.

It runs in a phone browser on the same C++ simulation and data tables the 3D game will use, so what it proved about pace and prices carries over. It is private, and there is no public link.

<details>
<summary>What was built, step by step</summary>

It followed a [plan of its own](browser/mobile-game.md#the-build-order):

| Step | State | What you get |
| --- | --- | --- |
| 1. The goal strip | Done | A guided first minute, with the jar and the rent on screen all day. |
| 2. Rewards | Done | Cash, finished steps, sealed bags and new plant stages each get a moment. |
| 3. Tomorrow, at bedtime | Done | One night passes while you're away, and the morning shows what grew. |
| 4. Jobs and the sticker book | Done | Version one's achievements are a list of jobs, and each one ticked off is a sticker in the book. |
| 5. Texts while you were out | Done | After a real day away, one regular has written, with a streak that never punishes a missed day. |
| 6. Shorter day | Done | A day takes 12 minutes instead of 15, and the first sale comes about three minutes in. |

What came after that, from the drying line to a second pot, followed [one build list](demo/growing-bigger.md#one-build-list).

</details>

## Before launch

### Stage 1: Prototype, one room and one plant 🔨

*Months 0 to 9, starting with learning the tools.*

You grow one plant, weigh and bag it by hand, take an order by text, sell it and see the day's result. It is played solo. Friends [were being built](multiplayer.md#friends-in-the-demo-the-browser-game) for the browser game, up to a room program for two PCs at home, and in Unreal co-op is planned for stage 3.

The one-room demo ideas belong here, from the run-down studio and the closet grow to the knock at the door and the weekly rent.

**Done when:** selling the first harvest is fun. This is the fun check.

The Unreal project comes after the [groundwork](#now-groundwork-for-the-pc-game), when the developer says go.

The [one-room demo plan](demo/one-room-demo.md) orders the demo ideas into six versions. This stage builds version one: 17 features in 22 build weeks after the learning months.

Then come a tuning week, the fun check in week 24 and 2 spare weeks. Each feature has a test that says when it's done.

<details>
<summary>The checklist, for when the Unreal build's turn comes</summary>

- [ ] Learning months: Unreal project created and committed, a character walking a gray-box space, a second player connected
- [ ] Weeks 1 to 4: groundwork, the studio and its closet, pick up and use, time that passes
- [ ] Weeks 5 to 9: a plant that grows through visible stages and responds to water and light
- [ ] Weeks 10 to 13: harvest, weigh and bag by hand; name the product
- [ ] Weeks 14 to 18: an order arrives by text; sell at the door; the cash jar
- [ ] Weeks 19 to 22: weekly rent; end-of-day summary; sleep to skip time and save; sounds
- [ ] Weeks 23 to 26: tuning, the fun check and 2 spare weeks

The day's summary shows money and a line about the plant in version one. Heat and close calls join it with demo version 2, the first version that has any.

</details>

<details>
<summary>Stage 1 ideas, by their design doc numbers</summary>

Grow one plant (#2, kept simple), weigh and bag it by hand (#68, #195), take an order by text and sell it (#22), and see the day's result (#230). The one-room demo ideas, #253 to #307, belong here too.

</details>

#### The grower's cut, before any proper demo

No proper demo is released until the one-room demo is the perfect weed simulator (decided on 23 December 2026). [The grower's cut](demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) gets it there with eight must-haves.

In Unreal they are about 12 build weeks, after version one's fun check. Much of it was tried in the browser game first, in [eight slices](proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first).

If nothing else moves, stage 2's hallway and police slip by about three months. The dates on this page will be counted again when the cut is planned.

#### Later one-room demo versions

The other 85 kept demo ideas wait for versions 2 to 6, about 44 build weeks in all. The recommendation is to fold each into the stage it already matches, so the dates below hold.

Built straight after version one, they would move stage 2 to about month 19 and every later date by about 10 months. This is decided at the fun check.

| Version | Size | Fits with |
| --- | --- | --- |
| **2.** Someone is watching | about 12 weeks | Stage 2 |
| **3.** Customers who remember | about 8 weeks | Stage 3 |
| **4.** A better grower | about 10 weeks | Stage 3 and Update 1 |
| **5.** A room that feels lived in | about 8 weeks | Stage 3 |
| **6.** Ready to share | about 6 weeks | Stage 4 |

### Stage 2: Heat and AI cops

*Months 9 to 15.*

Heat and evidence arrive: smell and noise meters, witnesses and a patrolling cop. Then come a warrant, a raid, arrest, a short jail scene and bail.

**Done when:** getting caught feels fair and opens new play (#215).

What you do from the handcuffs to the end of the case is worked out in [After the arrest](design/after-the-arrest.md). Its rules are written, tested and switched off.

Its [screens are drawn](ui/README.md#stage-2-after-the-arrest), and none of it is in Unreal yet. Stage 2 starts with the smallest version of the arrest, about 4 build weeks. The whole arrest is about 9.

<details>
<summary>Build weeks 27 to 52, and idea numbers</summary>

The [build weeks](guides/build-weeks/README.md#stage-2-heat-police-and-what-comes-after) say how, click by click. They were written ahead and haven't been tried in the editor yet.

- [ ] Weeks 27 to 29: smell, light, noise and the power bill give you away, and things for the room help
- [ ] Weeks 30 to 33: the peephole and the window; a neighbor and a landlord with days of their own
- [ ] Weeks 34 to 38: the inspection, patrol cars, thirty seconds to hide; demo version 2 is done
- [ ] Weeks 39 to 43: the Halcyon's stairs and the first piece of Tallow Street
- [ ] Weeks 44 to 47: the case file, a deputy on the street, the warrant and the raid
- [ ] Weeks 48 to 52: the jail set, the arrest, the week on bail and court

Idea numbers: heat and evidence #6, smell and noise meters #231, witnesses #47 and #111, warrant and raid #31, arrest and bail #160.

</details>

### The deputy test: one hour as a cop

*About 5 build weeks (3 to 8), around month 15.*

You play the sheriff's deputy on one case at the Halcyon, alone, from the other side of the door (L30). There's a tip, a bin, two neighbors (one of them wrong), a judge to convince and one search of the studio.

It reuses what stage 2 just built. The [solo cop career design](proposals/solo-cop-career.md#the-first-test-the-other-side-of-the-door) has the pieces and their build weeks.

If stage 2 runs more than two months late, skip this test.

**Done when:** three people who haven't seen it play the hour, at least two ask for another case without being prompted, all three can say why the judge said no, and a second try with the stash somewhere else doesn't feel the same.

**Then decide:** plan a solo cop career between Update 3 and Update 4, or leave playing the law to Update 5. Nothing past this test is on the roadmap yet.

### Stage 3: Playable slice

*Months 16 to 26.*

One small neighborhood with your home, residents with routines, needs and memory, and the phone hub. It also brings:

- Drying and packaging, your ledger and a home base room for following the news.
- [One front business](design/fronts.md), and [deliveries and one car](design/vehicles.md).
- A start at 18 with one background, character creation so each player picks a name and look, and a guided first hour.
- Co-op for up to 4 players in the Unreal build, through Steam, with saves that hold.
- One rival crew, the Pressers, quiet competitors with no threats for money, robberies or violence in this stage.

**Done when:** new players finish the first hour without help, at 60 frames per second on a mid-range PC.

The Pressers compete for your customers with good service, words and small moves. They add 3 to 4 build weeks, in three parts: customers who choose between you, the first notice and warning, then the small moves and a deal to leave each other alone.

The [rivals design](design/rivals.md) has a test for each part. If this stage runs late, build only the first.

<details>
<summary>Stage 3 ideas, by their design doc numbers</summary>

- Home #156, residents #8, #21 and #242, phone hub #157, drying and packaging #16 and #17.
- Front business #29, deliveries and car #50, ledger #228, home base room #252.
- Start at 18 #82, guided first hour #217, co-op and saves #95 and #223, rival crew #203.

</details>

### Stage 4: Demo, then Early Access

*Months 26 to 38.*

A Steam page, a free demo and playtests, then the Early Access launch with a public roadmap and player votes.

It also brings controller and Steam Deck support, accessibility, difficulty presets, content toggles and the story's prologue and first act.

**Done when:** content rules 8 and 9 are done and the [content rules checklist](content-rules.md) passes.

<details>
<summary>Stage 4 ideas, by their design doc numbers</summary>

Public roadmap and player votes #221 and #109; controller and Steam Deck #104; accessibility #219; difficulty presets #218; content toggles #226; prologue and first act #192.

</details>

## After launch

| What it adds | Done when |
| --- | --- |
| **Update 1.** [Cooked products](design/products.md) with invented chemistry, a second neighborhood, smuggling cars, breeding and two more [rival crews](design/rivals.md). | Cooked products pass content rule 2: no real reagents, steps or quantities. |
| **Update 2.** [Front businesses](design/fronts.md#the-fronts-after-it), staff and laundering, an [AI crew](design/crew.md), stash houses and a [fourth rival crew](design/rivals.md). | A front can only wash what it could earn (#27). |
| **Update 3.** The prison game, courts and a [product that's legal until a vote](design/products.md#passenger-and-the-vote). | An arrest becomes a new chapter, not a game over (#215). |
| **Update 4.** Community servers, once Unreal is built from source, and a [product that's worth more the longer it waits](design/products.md#waiting-for-it). | Servers hold up under load, and moderation tools work (#224). |
| **Update 5.** Player cops. | AI officers fill gaps when few players are cops (#52). |
| **Later.** More towns and products, factions, story depth, law seasons, gambling minigames, boats, planes, AI text chat and bigger servers. | Players vote it up (#109). |

<details>
<summary>The updates in full, with idea numbers</summary>

- **Update 1:** [Cooked products](design/products.md) with invented chemistry (#3, #19), a second neighborhood, smuggling cars and the compartment workshop (#141, #142, #147), the full breeding lab (a [simple cross that you name](to-review/open-choices.md#naming-your-product) comes sooner, in the demo after week two), pests and grow setups (#13, #15, #233, #234), and two more [rival crews](design/rivals.md) with stash robberies and price wars (#178, #124).
- **Update 2:** [Front businesses](design/fronts.md#the-fronts-after-it), staff and laundering in depth (#7, #27, #128, #137, #174), [AI crew](design/crew.md) (#120, #159), stash houses (#177), and holding blocks with your own crew (#211) against a [fourth rival crew](design/rivals.md). One more [invented product](design/products.md), and your own kiln.
- **Update 3:** The prison game (#5, #42 to #45, #77 to #79) and courts (#41). A [product that's legal until a vote](design/products.md#passenger-and-the-vote) (#132).
- **Update 4:** First, Unreal built from source, because the ready-made one [can't make a server](guides/builds-and-releases.md#when-unreal-has-to-be-built-from-source). Then community servers (#12, #106, #54, #55, #52, #224, #188, #189, #241), and a [product that's worth more the longer it waits](design/products.md#waiting-for-it).
- **Update 5:** Player cops (#4, #31 to #40, #74 to #76, #118, #119).
- **Later:** More towns and products, factions and story depth (#146, #151 to #153), law seasons (#144, #155), gambling minigames (#61 to #67), boats and planes (#199), AI text chat (#242, rule 9) and bigger servers.

</details>

**Proposed places, not decided yet (23 December 2026).** Two ideas from [Mods, cheats and security](design/mods-cheats-and-security.md#recommended-order) are pencilled in until the developer says yes or moves them:

- **A sandbox run,** in stage 4 with demo version 6: the debug room's commands as built-in cheats, in a run that is marked in its save and earns no achievements.
- **Mods,** after the Early Access launch and before Update 4: strains, prices, customers and rule presets as plain table files, from a folder first, then matched in co-op, then on the Steam Workshop.

Every kept idea not listed here joins the stage of the idea it builds on. The story has five acts, so after the prologue and first act it can ship one act per update.

## Why this order

- **Server in charge from day one, friends early.** Every version is built like a server-run game: switching co-op on later is far easier than adding it to a finished game. Friends could join in the browser game, because testing and a first playthrough are better together. The Unreal build gets co-op in stage 3.
- **AI cops before player cops.** Player cops need many players, so they arrive after community servers, and AI cops cover the law until then. A solo cop career needs no other players, so it gets a small test after stage 2.
- **Community servers, not an MMO.** They start at 32 to 64 players and reach 100 only after a load test with bots passes (#12).

## How this page is made

- This is the release order from the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y) (a private link, for the project's owner). Numbers like #2 are idea numbers there, and L30 comes from the law side design.
- **Rule:** a new idea goes on this list, not into the stage being built.
- [Project status](status.md) reads the stage with the hammer and these checkboxes, so tick a box rather than rewording it.
