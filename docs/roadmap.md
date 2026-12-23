# Roadmap

Felonious Activity ships small and grows in updates. This is the release order from the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y); numbers like #2 are idea numbers there. Months assume about 20 to 30 hours a week and are estimates. The fun check at the end of stage 1 is the first real measure of pace.

**Rule:** a new idea goes on this list, not into the stage being built.

## Before launch

### Stage 1: Prototype, one room and one plant 🔨

*Months 0 to 9, starting with learning the tools.*

The Unreal build isn't next yet: [decided on 23 December 2026](proposals/perfect-weed-simulator.md#where-the-game-stands-today), the browser game goes much further before the engine is touched.

Grow one plant (#2, kept simple), weigh and bag it by hand (#68, #195), name it (#229), take an order by text and sell it (#22), and see the day's result (#230). Played solo or with up to three friends in the same room: [decided on 23 December 2026](multiplayer.md#friends-in-the-demo-the-browser-game), friends join the demo to test it and play it through together, in the browser game first. The one-room demo ideas, #253 to #307, belong here, from the run-down studio and the closet grow to the knock at the door and the weekly rent.

The [one-room demo plan](one-room-demo.md) orders those ideas into six versions. Version one is this stage's build: 17 features in 22 build weeks after the learning months, then a tuning week and the fun check in week 24, with 2 spare weeks. Each feature there has a test that says when it's done.

- [ ] Learning months: Unreal project created and committed, a character walking a gray-box space, a second player connected
- [ ] Weeks 1 to 4: groundwork, the studio and its closet, pick up and use, time that passes
- [ ] Weeks 5 to 9: a plant that grows through visible stages and responds to water and light
- [ ] Weeks 10 to 13: harvest, weigh and bag by hand; name the product
- [ ] Weeks 14 to 18: an order arrives by text; sell at the door; the cash jar
- [ ] Weeks 19 to 22: weekly rent; end-of-day summary; sleep to skip time and save; sounds
- [ ] Weeks 23 to 26: tuning, the fun check and 2 spare weeks

The day's summary shows money and a line about the plant in version one. Heat and close calls join it with demo version 2, the first version that has any.

**Done when:** selling the first harvest is fun. This is the fun check.

#### Later one-room demo versions

The other 85 kept demo ideas wait for versions 2 to 6, about 44 build weeks in all. The recommendation is to fold each into the stage it already matches, so the dates below hold. Built straight after version one, they would move stage 2 to about month 19 and every later date by about 10 months. This is decided at the fun check.

| Version | Theme | Size | Fits with |
| --- | --- | --- | --- |
| 2 | Someone is watching | about 12 weeks | Stage 2 |
| 3 | Customers who remember | about 8 weeks | Stage 3 |
| 4 | A better grower | about 10 weeks | Stage 3 and Update 1 |
| 5 | A room that feels lived in | about 8 weeks | Stage 3 |
| 6 | Ready to share | about 6 weeks | Stage 4 |

### Stage 2: Heat and AI cops

*Months 9 to 15.*

Heat and evidence (#6) with smell and noise meters (#231), witnesses (#47, #111), a patrolling cop, a warrant and a raid (#31), then arrest, a short jail scene and bail (#160). What the player does from the handcuffs to the end of the case is worked out in [After the arrest](after-the-arrest.md). Its rules are written, tested and switched off, and its [screens are drawn](ui/README.md#stage-2-after-the-arrest); nothing of it is in Unreal yet. Stage 2 starts with its 4-week smallest version; all of it is about 9 build weeks.

The [build weeks](guides/build-weeks/README.md#stage-2-heat-police-and-what-comes-after) say how, click by click:

- [ ] Weeks 27 to 29: smell, light, noise and the power bill give you away, and things for the room help
- [ ] Weeks 30 to 33: the peephole and the window; a neighbor and a landlord with days of their own
- [ ] Weeks 34 to 38: the inspection, patrol cars, thirty seconds to hide; demo version 2 is done
- [ ] Weeks 39 to 43: the Halcyon's stairs and the first piece of Tallow Street
- [ ] Weeks 44 to 47: the case file, a deputy on the street, the warrant and the raid
- [ ] Weeks 48 to 52: the jail set, the arrest, the week on bail and court

**Done when:** getting caught feels fair and opens new play (#215).

### The deputy test: one hour as a cop

*About 5 build weeks (3 to 8), around month 15.*

One case at the Halcyon, played alone from the other side of the door (L30): you're the sheriff's deputy, with a tip, a bin, two neighbors (one of them wrong), a judge to convince and one search of the studio. It reuses what stage 2 just built. The [solo cop career design](proposals/solo-cop-career.md#the-first-test-the-other-side-of-the-door) has the pieces and their build weeks. If stage 2 runs more than two months late, skip this test.

**Done when:** three people who haven't seen it play the hour, at least two ask for another case without being prompted, all three can say why the judge said no, and a second try with the stash somewhere else doesn't feel the same.

**Then decide:** plan a solo cop career between Update 3 and Update 4, or leave playing the law to Update 5. Nothing past this test is on the roadmap yet.

### Stage 3: Playable slice

*Months 16 to 26.*

One small neighborhood with your home (#156), residents with routines, needs and memory (#8, #21, #242), the phone hub (#157), drying and packaging (#16, #17), [one front business](fronts.md) (#29), [deliveries and one car](vehicles.md) (#50), your ledger (#228), a home base room for following the news (#252), a start at 18 with one background (#82), character creation so each player picks their own name and look, a guided first hour (#217), and co-op for up to 4 players in the Unreal build, through Steam, with saves that hold (#95, #223).

One rival crew sells there too (#203): the Pressers, a quiet crew who compete for your customers with good service, words and small moves. No threats for money, no robberies and no violence in this stage. It adds 3 to 4 build weeks, in three parts: customers who choose between you, the first notice and warning, then the small moves and a deal to leave each other alone. The [rivals design](rivals.md) has a test for each part. If this stage runs late, build only the first.

**Done when:** new players finish the first hour without help, at 60 frames per second on a mid-range PC.

### Stage 4: Demo, then Early Access

*Months 26 to 38.*

A Steam page and a free demo, playtests, then launch with a public roadmap and player votes (#221, #109), controller and Steam Deck (#104), accessibility (#219), difficulty presets (#218), content toggles (#226) and the story's prologue and first act (#192).

**Done when:** content rules 8 and 9 are done and the [content rules checklist](content-rules.md) passes.

## After launch

| Update | What it adds | Done when |
| --- | --- | --- |
| **Update 1** | [Cooked products](products.md) with invented chemistry (#3, #19), a second neighborhood, smuggling cars and the compartment workshop (#141, #142, #147), breeding, pests and grow setups (#13, #15, #233, #234), and two more [rival crews](rivals.md) with stash robberies and price wars (#178, #124). | Cooked products pass content rule 2: no real reagents, steps or quantities. |
| **Update 2** | [Front businesses](fronts.md#the-fronts-after-it), staff and laundering in depth (#7, #27, #128, #137, #174), [AI crew](crew.md) (#120, #159), stash houses (#177), and holding blocks with your own crew (#211) against a [fourth rival crew](rivals.md). One more [invented product](products.md), and your own kiln. | A front can only wash what it could earn (#27). |
| **Update 3** | The prison game (#5, #42 to #45, #77 to #79) and courts (#41). A [product that's legal until a vote](products.md#passenger-and-the-vote) (#132). | An arrest becomes a new chapter, not a game over (#215). |
| **Update 4** | First, Unreal built from source, because the ready-made one [can't make a server](builds-and-releases.md#when-unreal-has-to-be-built-from-source). Then community servers (#12, #106, #54, #55, #52, #224, #188, #189, #241), and a [product that's worth more the longer it waits](products.md#waiting-for-it). | Servers hold up under load, and moderation tools work (#224). |
| **Update 5** | Player cops (#4, #31 to #40, #74 to #76, #118, #119). | AI officers fill gaps when few players are cops (#52). |
| **Later** | More towns and products, factions and story depth (#146, #151 to #153), law seasons (#144, #155), gambling minigames (#61 to #67), boats and planes (#199), AI text chat (#242, rule 9) and bigger servers. | Players vote it up (#109). |

**Proposed places, not decided yet (23 December 2026).** Two things from [Mods, cheats and security](mods-cheats-and-security.md#recommended-order) are pencilled in here until the developer says yes or moves them:

- **A sandbox run,** in stage 4 with demo version 6: the debug room's commands as built-in cheats, in a kind of run that is marked in its save and earns no achievements.
- **Mods,** after the Early Access launch and before Update 4: strains, prices, customers and rule presets as plain table files, from a folder first, then matched in co-op, then on the Steam Workshop.

Every kept idea not listed here joins the stage of the idea it builds on. The story has five acts, so after the prologue and first act it can ship one act per update.

## Why this order

- **Server in charge from day one, friends early.** Every version is built the way a server-run game is, because switching co-op on later is far easier than adding it to a finished solo game. Friends join in stage 1 already, in the browser game, because testing and a first playthrough are better together; the Unreal build gets co-op in stage 3.
- **AI cops before player cops.** Player cops need many players, so they arrive after community servers. AI cops cover the law until then. A solo cop career doesn't need other players, which is why it gets a small test of its own after stage 2.
- **Community servers, not an MMO.** They start at 32 to 64 players and reach 100 only after a load test with bots passes (#12).
