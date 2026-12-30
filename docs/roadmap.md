# Roadmap

What is being made now, what comes next and what comes later, as Felonious Activity grows in updates.

[Home](../README.md) · [Project status](status.md) · **Roadmap** · [Patch notes](patch-notes/README.md) · [Bug hunt](bug-hunt/README.md) · [All docs](README.md)

## At a glance

| Step | When | What it is |
| --- | --- | --- |
| [Browser version](#done-the-browser-version) | Done | The one-room demo as a phone game, on the same rules the 3D game will use. Closed on 24 December 2026. |
| [Groundwork for the PC game](#now-groundwork-for-the-pc-game) | Now | The one-room demo's code, data and content, made in this repository. |
| [Stage 1 in Unreal](#before-launch) | Now | The same room in 3D, in the order of the [build queue](#the-build-queue). |
| [Stage 2](#stage-2-heat-and-ai-cops) | Later | Heat and AI cops: somebody notices what you do, up to a raid, arrest and bail. |
| [The deputy test](#the-deputy-test-one-hour-as-a-cop) | Later | One hour played as a sheriff's deputy, to decide about a cop career. |
| [Stage 3](#stage-3-playable-slice) | Later | One small neighborhood with residents, a front business, a car and co-op. |
| [Stage 4](#stage-4-demo-then-early-access) | Later | A Steam page, a free demo and playtests, then Early Access. |
| [After launch](#after-launch) | Later | Five updates, from cooked products to player cops, then more towns and products. |

Month ranges are estimates, assuming about 20 to 30 hours a week. The fun check at the end of stage 1 is the first real measure of pace.

## Now: groundwork for the PC game

The Unreal project was made on 26 December 2026. The room can be walked, the plant grows and drinks, the city outside has a sky, and harvest and trim are being built. The goal is the complete game: the one-room demo first, then the versions below.

- **What is ready:** [project status](status.md) counts the code, data and content, part by part. Much of it is rules that nothing in the level uses yet.
- **What comes next, in order:** the build queue below.
- **Picked, not built yet:** an order's price can move until the bag changes hands, and each pot gets its own lamp and timer ([the list](to-review/open-choices.md#picked-again-on-24-december)).

### The build queue

Jobs start from the top, each when what it needs is merged. **PC** means it needs Unreal on the developer's computer, because the game's own C++ and levels can't be built in the cloud. **Cloud** jobs can run at any time beside them. Every job passes its [Done when test](demo/one-room-demo.md) and the two-player test, and adds its own save data and sounds as it goes. "Feature" numbers are the demo page's.

**Already running:** harvest and trim on the tray (feature 8), then the second strain, Maui Wowie.

#### 1. The demo, from seed to sale

| Job | What you can do afterwards | Needs | Touches | Where | Size |
| --- | --- | --- | --- | --- | --- |
| 1. Room to work side by side | Nothing new to see. Later jobs stop queuing on one level file, and the two-player test runs | Harvest merged | `Tools/build-studio-level.py`, `docs/level/studio-layout.csv`, `L_Studio` split into a sublevel each for the grow corner, table, door and bed; in-editor tests on | PC | Medium |
| 2. Time passes (feature 3) | Watch a day go by on the wall clock and at the window, saved when you quit | 1 | A day clock, the sky and daylight code, the game mode, the pot, `DT_GameRules` | PC | Medium |
| 3. Pick up and carry (feature 2) | Carry the watering can to the closet while a friend watches | 1 | The character code, new carry code | PC | Medium |
| 4. Lamp height (feature 7) | Raise and lower the lamp, and burn or stretch the plant. **First checkpoint** | 2 | The pot and lamp code, the grow sublevel, `DT_Equipment` | PC | Easy |
| 5. Scale and bags (features 9 and 10) | Weigh trimmed bud, fill and seal bags labelled with the strain (naming your own waits for breeding) | 3 | New scale and bag code, the table sublevel, `DT_PackageSizes` | PC | Medium |
| 6. The phone (feature 11) | Feel it buzz, read an order, accept or decline | 2 | The game's first screens, the phone tables, the economy | PC | Hard |
| 7. Regulars at the door (feature 12) | Answer the knock, look through the peephole, pass a bag through the chain and hear them | 5, 6 | A visitor, the front door code, the door sublevel, `DT_Customers`, the recorded voices | PC | Hard |
| 8. Price, haggle and cash jar (features 13 and 14) | Name a price, get haggled with, watch the jar fill. **Second checkpoint: seed to sale** | 7 | A price screen, the haggle tables, the cash jar | PC | Medium |
| 9. Rent, sleep and continue (features 15 and 16) | End the day, read what happened, quit and carry on, pay the rent or lose the room | 8 | The bed, a summary screen, the save code, `DT_Bills` | PC | Hard |
| 10. Sounds (feature 17) | Hear every action | 5 to start, 9 to finish | `DT_Soundscape`, the sounds in `SourceArt` | PC | Medium |
| 11. Settings and pause | Change the 21 [version one settings](demo/settings-and-accessibility.md) | 6 | `DT_Settings`, new screens | PC | Medium |
| 12. The first ten minutes | A title screen, look-at prompts and gentle nudges, as [designed](demo/first-ten-minutes.md) | 9 | Screens and prompts | PC | Medium |
| 13. Out of the apartment | Unlock the chain, walk through the building to the street, buy a door stopper that seals the door | 9 | A new hallway sublevel, the city block script | PC | Hard |
| 14. Tuning and a tester build | Hand a Linux build to three new people: **the fun check** | 10, 11, 12 | Data tables, `Tools/package-game.sh` | PC | Medium |

The walk out of the apartment is the wish under [asked for](demo/one-room-demo.md#asked-for-not-started), placed after the sale loop.

#### 2. The grower's cut

In the order the [demo page recommends](demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator). No proper demo goes out before all of it passes.

| Job | What you can do afterwards | Needs | Where | Size |
| --- | --- | --- | --- | --- |
| 15. The bud tells its story | Look closely at a bud, and customers pay by its quality | 8, C1 | PC | Hard |
| 16. Drying line | Hang branches and watch the weight fall | 15 | PC | Medium |
| 17. Curing jars | Jar, check and burp; damp buds spoil | 16 | PC | Easy |
| 18. Loupe | Cut by the resin heads, not the hairs | 17 | PC | Easy |
| 19. Feeding | Feed, see burnt tips and hold back | 4 | PC | Medium |
| 20. Two seed packets | Pick an autoflower or a strain that flowers by light | 19 | PC | Easy |
| 21. Switch, timer and dark nights | Flower a plant by the clock, and see what broken nights do | 20, C2 | PC | Hard |
| 22. Fact pass | No plant line on screen disagrees with the [book check](research/cannabis-books.md) | 15 to 21 | Cloud | Easy |

#### Cloud jobs that can start now

| Job | What it does | Touches | Size |
| --- | --- | --- | --- |
| C1. Careful growing pays | Fixes [what was measured](proposals/perfect-weed-simulator.md#measured-first-on-todays-numbers-care-doesnt-pay): care earns less than carelessness. Job 15 needs it | `Plugins/FeloniousSim`, data tables | Medium |
| C2. Broken nights, version 3 | Makes the [broken nights rule](proposals/broken-nights.md) do something at this speed. Job 21 needs it | The plant rules, `DT_PlantRules` | Medium |

#### What can run at the same time

- **On the developer's computer:** at most two PC jobs at once, with only one of them running Unreal at any moment. This limit is a guess, to be changed if the computer copes with more or fewer.
- **Job 1 goes alone.** Then 2 with 3, then 4. Then 5 with 6. Jobs 10 to 13 can pair with each other, and 10 and 11 can start while 7 to 9 run.
- **In the grower's cut,** 15 to 18 (the table) are one line and 19 to 21 (the plant) another, side by side.
- **Cloud jobs** C1 and C2 run beside anything. They share data tables with each other only if both change `DT_PlantRules`.
- **Still shared, so keep edits there small:** the character, HUD and debug room code, the save sections, `DT_ScreenText`, `DT_GameRules` and `Tools/status/systems.toml`.

#### 3. After the demo, coarsely

Each of these is split into jobs like the ones above when the queue gets near it.

| Order | What it is | Needs from the developer |
| --- | --- | --- |
| 23. [Stage 2](#stage-2-heat-and-ai-cops) (demo version 2) | Neighbors, the landlord and the window; patrols and hiding; the case file; raid, arrest and bail | Testing |
| 24. [The deputy test](#the-deputy-test-one-hour-as-a-cop) | One hour as a deputy, to decide about a cop career | Three testers |
| 25. [Stage 3](#stage-3-playable-slice) (demo versions 3 to 5) | Customers who remember, a neighborhood, a front business, a car, character creation, co-op, a room that feels lived in | A Steam account for co-op |
| 26. [Stage 4](#stage-4-demo-then-early-access) (demo version 6) | Endings, a Steam page, the free demo, playtests, Early Access | Steam fee, going public, a Windows drive |
| 27. [After launch](#after-launch) | The five updates | Decided then |

**What only the developer can do:** play at the two checkpoints, find three testers for the fun check, switch the repository to private before the first bought asset, and everything in the last column. None of it stops the jobs before it, and the queue [carries on past the fun check](to-review/build-queue.md) while testers are found.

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
