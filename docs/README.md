# Docs

The living design docs are kept as Claude Docs, where ideas get kept or cut by number and every change is logged. This repository holds the parts that the code depends on: the roadmap, the content rules and the guides. When the two disagree, the design doc wins and the repository gets updated to match.

## Design docs

| Doc | What's in it |
| --- | --- |
| [Design doc and release order](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y) | The master doc: every idea by number (kept, pending or cut), names, the release order, the realism line, guides plan and the master changelog. |
| [Unreal Engine tech plan](https://claude.ai/artifact/MSg7vmfadiGEK1gwuGu35n) | How the game is built: engine version, how you and Claude work, multiplayer, animation, NPCs, simulation, tools, milestones, costs and risks. |
| [One-room demo plan](https://claude.ai/artifact/QtYfhRUJ9hmutfghk7j1SW) | Version one of the one-room demo (the stage 1 build), its week-by-week order and fun check, and which version each of the 109 kept demo ideas belongs to. |
| [Growing and production systems](https://claude.ai/artifact/QvJEPxNW21wyGBC63g6keb) | The plant model, pests and mold, genetics and breeding, harvest to package, quality grades, grow spaces, heat signature, the fictional-chemistry lab framework and Unreal build notes. |
| [Law side design: cops, courts and prison](https://claude.ai/artifact/UHZ27bHP4M1QTcimAgqbcV) | Who plays the law, how police see heat, building a case, warrants and raids, arrest, bail and court, prison, getting out, and what to build first. |
| [Economy, money and laundering design](https://claude.ai/artifact/VjzDHJ2m5LbtksPMfazeHk) | Starting conditions, customers, prices and supply, territory and rivals, money as heat, fronts and property, laundering, money sinks and offline operations. |
| [Story and real-world research](https://claude.ai/artifact/PUDESLYiohRfpaKRWcnEuz) | The prologue, five acts and six endings, plus sourced numbers on prices, policing, prison and money. |
| [Crafting system design](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy) | How the player makes things: one recipe system for trimming and bagging, hiding spots, repairs, cooking and later labs, with hands-on steps, stations, skill, the trail crafting leaves, and which demo version gets what. |
| [Outside ideas and suggestions](https://claude.ai/artifact/3U6qgjL9cwvhxiCHgiuFzx) | Ideas from player reviews, similar games, game theory and real events, with the evidence for each. |
| [Character creation design](https://claude.ai/artifact/SCpM5RJLNjG3r4ep1rGCm9) | What players can set for their character, the rules every choice follows, how it's built from generated assets, how dialogue, saves and co-op refer to it, and the cheapest first version. Its tables are in [Data/Character](../Data/Character/README.md). |

The design docs are private for now, so these links open only for the project's owner.

## In this repository

| Doc | What it's for |
| --- | --- |
| [Project status](status.md) | Where everything stands: what exists for each part of the game, the path to the fun check, the choices still open, and a reading order for somebody new. Made by `python3 Tools/status.py`. |
| [Roadmap](roadmap.md) | The release order and what "done" means at each stage. |
| [One-room demo build order](one-room-demo.md) | Stage 1 feature by feature, in build order, with the test that says each one is done. |
| [What the demo still lacks](demo-readiness.md) | Version one moment by moment: what is ready, what is missing and what only you can do in the editor, in the order it blocks a playable demo. |
| [The first ten minutes](first-ten-minutes.md) | How version one teaches itself: the first frame, beat by beat, how each control is introduced, what a player who ignores everything sees, and how a second player is brought in. |
| [Studio layout](level/studio-layout.md) | The one-room demo's level: a measured floor plan of the studio and the hallway, every gray box with the numbers to type into the editor, the window view, sight lines from the door, hiding spots for later versions, the lighting plan and the day's walking routes. Checked and drawn by `python Tools/make-studio-plan.py`, with a [step-by-step blockout guide](level/studio-blockout.md) for week 3. |
| [Lighting the studio](level/room-lighting.md) | Every light in the one-room demo with the settings to type in, from paint colors to a sun that crosses the window, what each hour of the day should look like, and what to change when it looks wrong. |
| [Effects for the studio](level/room-effects.md) | The lamp's glow, dust in its light, and the drip and puddle that say the pot is full, step by step, plus notes for later versions' flicker, steam, smoke and rain. |
| [Movement and animation](animation/README.md) | Everything that moves in version one: which week needs it, what's a must and what can be faked, 27 motions made from code and timed to the sounds, and how to put one on a door, click by click. Also which free animation sources and tools the project can use, by license and on CachyOS. |
| [Screens and HUD](ui/README.md) | Every screen of the one-room demo: wireframes, the data each shows, keyboard and gamepad keys, and how to build it in Unreal's UMG. |
| [Visual style guide](visual-style.md) | How version one looks, with [one sheet](visual-style.svg) that shows all of it: every color and what it means, the three fonts and their licenses, and how the room says things without a meter on the screen. Checked and drawn by `python3 Tools/make-style-sheet.py`. |
| [Character sheets](../SourceArt/prompts/characters.md) | How to keep a person looking the same from one picture or model to the next, and the prompts that would make them: [the demo's people](../SourceArt/prompts/cast-demo.md), [the crew you can hire](../SourceArt/prompts/cast-crew.md) and [the rival crews](../SourceArt/prompts/cast-rivals.md), with [everybody side by side](../SourceArt/Characters/cast-lineup.svg). Nothing has been generated. |
| [Settings and accessibility](settings-and-accessibility.md) | Every setting the demo needs, its default, which version it arrives in, where it's saved and how to build the screen; a check of every cue in the room for players who can't hear or can't tell colors apart; Linux and Steam Deck graphics. |
| [Keeping the text translatable](translation.md) | Why the dialogue tables are ready for other languages, the habits that keep them so, what made-up longer text broke on the screens, a German machine draft of the first day, what each build week has to get right, and what translating would cost. |
| [Audio direction](audio/README.md) | When each piece of music and background sound plays, by hour, weather and heat, the theme and the mix, how to hear a whole day without Unreal, and how to build version one's part. |
| [The radio](audio/radio.md) | What two news stations say about you without knowing it's you: how a bulletin picks its stories, when listening helps, what's never on the news, and how to write a line. |
| [The phone between the scenes](story/phone.md) | How each person on your phone writes, when small talk, notices, wrong numbers and ads arrive, what makes sure none of them buries a message you need, and how to add one. |
| [Content rules](content-rules.md) | The ten rules every feature must pass. Check before adding content. |
| [Long-term progression](progression.md) | How the player grows past the one-room demo: skills that improve by doing, contacts, what unlocks when, the ladder from the closet to the way out, what getting caught keeps and takes, backgrounds, perks and flaws, and Real pace, the clock every mode uses, with its real hours. |
| [Achievements and tracked stats](achievements.md) | What the game remembers about how you play: 58 achievements for eight ways to play, from staying small to staying quiet, which of them simulated players could earn, where each number comes from in the simulation and what's still missing, and what Steam allows a new game. |
| [Vehicles and deliveries](vehicles.md) | From stage 3 on: bringing orders to people's doors, what you ride and when, where product and cash ride, traffic stops you could have seen coming, how it all plays out over eight weeks, and the smallest version to build first. |
| [The deputy on your street](street-deputy.md) | Stage 2's officer on foot: when he walks Tallow Street, what he can see, what's in your hands, how he follows and how you lose him, what a stop does to the case against you, and the numbers to start with. |
| [After the arrest](after-the-arrest.md) | What the player does once caught: booking, one phone call from memory, the night in the cell, seeing the case file, a week out on bail taking it apart, court, county jail, and prison in Update 3. Says which stage each part belongs to. `python3 Tools/caught.py` plays the numbers and checks that no arrest is a dead end. |
| [Corvale, the town past the one-room demo](world/README.md) | Where the game goes after 4B: a map of six districts and 24 blocks, the Halcyon floor by floor, 19 places to rent or buy, the fronts, where police, court and prison sit, travel times, how it's built from a few reusable pieces, and the build weeks of every stage's slice. Checked and drawn by `python Tools/make-world-map.py`. |
| [Corvale: the town guide](world/town-guide.md) | What each of the 24 blocks is like to stand on: why you'd go, who you know there and what can go wrong, plus the town's history, street names, invented brands, and how a sign is written. |
| [The crew](crew.md) | The people who work for you, from Update 2: who can be hired and who never can, twelve jobs, wages, loyalty, mistakes, theft, what they can tell police, managers, what happens when you're caught, and how a crew works in co-op. |
| [Multiplayer plan](multiplayer.md) | How co-op is networked: what lives on the server, how the plant, selling, cash, saves, bagging and heat reach every player, joining and leaving, crew saves, hosting on Linux and Steam, and the replication mistakes to avoid. |
| [Mods, cheats and security](mods-cheats-and-security.md) | What players may change and how: table mods first, cooked packs later, no code mods; a sandbox run built on the debug room's commands, with a mark in the save; what the host checks from guests, how saves and mod files are opened safely, why there is no anti-cheat before community servers, what Epic's license and the Steam Workshop allow, and the habits that keep mods possible. |
| [Running a front business](fronts.md) | Owning the laundromat from stage 3 on: who comes in, what you do there, the page you write on Sunday, the soap nobody used, the investigator who does his laundry in your shop, and seven more fronts for Update 2. `python3 Tools/fronts.py` plays twelve weeks of it. |
| [The invented product line](products.md) | What you sell after the first plant, from Update 1 on: eight made-up products, who buys each one and why, what it takes from them, how it's made from river silt and an old jar, how the police and rivals deal with it, and the fake that's always on offer. `python3 Tools/products.py` plays the numbers. |
| [Rivals and territory](rivals.md) | Who else sells in town from stage 3 on: five rival crews, how customers choose between you, how a block is gained and lost, how trouble climbs one step at a time, why being the second loudest is safest, and how it all works in co-op. |
| [Similar games](research/similar-games.md) | A short list of ideas to pick from, for the demo first and later versions after. Then what competing crime games and hands-on sims charge, sell and get praised or criticized for, how Schedule I and I Know a Guy play minute by minute, the gaps Felonious Activity can fill, and which open source games and plugins we may use or only learn from, with their licenses. Researched December 2026. |
| [Age ratings and store rules](research/age-ratings-and-stores.md) | Where a game about growing and selling drugs can be sold and how it gets rated: the ratings to expect, what got other games refused, what each design choice does, the AI disclosure text, video and ad rules, and a checklist for each release. Research, not legal advice. |
| [Cannabis books against the game](research/cannabis-books.md) | What eight books on growing, health and history say, what the game gets right and wrong, and ideas to pick from. Read December 2026. |
| [Free assets](research/free-assets.md) | Free sounds, textures, models and plugins that could replace our placeholders, what each license allows, and which may sit in a public repository. Checked December 2026. |
| [Builds and releases](builds-and-releases.md) | How the project becomes something people can run: which kind of build when, Linux and Windows, the Steam Deck, the speed to reach, versions and saves, crash reports, Steam, and what GitHub can and can't do. |
| [Marketing drafts](marketing/README.md) | Everything for telling people about the game, written ahead and not posted: [the trailer, shot by shot](marketing/trailer.md) with a storyboard drawn from the measured room, [six devlogs](marketing/devlogs/README.md), [a pitch for press and creators](marketing/press-pitch.md), [a calendar](marketing/calendar.md) from now to the public demo, [what to photograph each build week](marketing/screenshots.md), [where players gather](marketing/community.md), and [wishlists and festivals](marketing/wishlists.md). |
| [Logo and store art](marketing/logo-and-capsules.md) | The logo is the blinds, picked on 23 December 2026, with its icon and store pictures and the three ideas not chosen. Drafts, drawn by `python3 Tools/make-store-art.py`. |
| [Steam store page draft](marketing/steam-store-page.md) | The store page text, tags and mature content text, briefs for the capsule, screenshots and trailer, and which stage delivers each claim. Not submitted to Steam. |
| [Legal drafts](legal/README.md) | Texts for the people who play, not published and not legal advice: [a privacy notice](legal/privacy-notice.md) for testers, the browser version and the game, [a player license](legal/player-license.md), and [credits](legal/credits.md) for other people's work. Also what to ask a lawyer and when, and what would change each page. |
| [Budget and timeline to launch](business/budget-and-timeline.md) | What getting to Early Access costs, from the smallest path up, when each payment falls, where money could come from, what the game might earn, and what needs a professional. Research, not advice. |
| [Business checklist](business/checklist.md) | Every business and legal step in the order it has to happen, to tick off, for somebody who has never done it. Only the first part is for now. |
| [Project setup](guides/project-setup.md) | Install the tools and get the project running on your PC. |
| [Your first build](guides/first-build.md) | What to do when the first build stops: the new project, the simulation plugin, or an editor that won't open. Every click spelled out, for Linux. |
| [Saving your work](guides/saving-your-work.md) | The daily loop with Git, every click: pull, test, commit, push. How to undo each kind of mistake, what to do when Git stops with a message, and when GitHub's free space for big files runs out. |
| [Backups and recovery](guides/backups-and-recovery.md) | One backup a week on another drive, copying your game's save and putting it back, and getting everything back after a dead drive, a deleted folder or a lost GitHub account. |
| [Naming and folders](guides/naming-and-folders.md) | Where files go and what to call them. |
| [Your first month](guides/first-month/README.md) | A learning path in 20 sessions, from never having opened Unreal to walking around the gray-box studio and picking up a watering can. |
| [Build weeks](guides/build-weeks/README.md) | What comes after the first month, click by click: weeks 1 to 26 are the one-room demo's version one, from switching on the simulation plugin to the fun check, and weeks 27 to 52 are stage 2, from the first nosy neighbor to a day in court. With a [troubleshooting page](guides/build-weeks/when-it-doesnt-work.md). Written ahead of the editor. |
| [Demo screens](guides/demo-screens/README.md) | How to build version one's 12 screens in Unreal's widget editor, for someone who has never opened it: the editor from zero, the shared text and buttons, then every piece of each screen with its name, size and color. |
| [Blueprint or C++?](guides/blueprint-or-cpp.md) | Six questions that say where a new thing belongs, who makes what in version one, how the two meet, the rules our Blueprints follow, and how to move one to C++ or show it to Claude. |
| [Working with Claude](guides/working-with-claude.md) | Claude Code on your PC and Claude in the project: describing features, reporting problems, Unreal MCP and Remote Control. |
| [Unreal on Linux](guides/unreal-on-linux.md) | Where CachyOS differs from Windows tutorials, and what to do when the editor misbehaves. |
| [Changing a number](guides/changing-numbers.md) | Change a price or any other number in the data tables, run the check, and read what it says when something is typed wrong. Every click spelled out. |
| [The debug room](guides/debug-room.md) | Console commands for testing in the demo room: skip time, grow the plant, set money. |
| [Testing your work](guides/testing-your-work.md) | Ways to play in the editor, two-player tests, console commands and bug reports. |
| [Tests inside Unreal](guides/tests-in-unreal.md) | The tests that need Unreal: the five that are ready, how to run them with clicks or one command, what to do when one is red, which to ask for each build week, and how to build one yourself. |
| [Browser prototype](../Tools/prototype/README.md) | Version one playable in a phone browser on the real simulation, before it exists in Unreal: how to play it, try a different number and read a playtest from it, how it differs from the planned 3D game, and what is checked. A design tool for judging fun and pacing, not the game. |
| [To review: the loupe and feeding](to-review/loupe-and-feeding.md) | Choices made without you, to go through later: which way of handling each was picked, why, and the other one. |
| [Try-out: the loupe and feeding](../Tools/prototype/tryout-loupe-feed/README.md) | The two hand games of the perfect weed simulator on a page of their own, to try on a phone before they go into the game, and how to drop them in. |
| [The browser game as a mobile game](mobile-game.md) | The plan for making the browser prototype play like a phone game: what phone games do today, what fits and what stays out, the build order, the ways it could earn money, and what Apple's and Google's stores allow. |
| [Playtest kit](playtest/README.md) | Watching somebody else play: what to test each build week and with whom, [the words to say](playtest/running-a-session.md), sheets to print, [what counts as a pass at the fun check](playtest/fun-check.md), [how a finding becomes a change](playtest/findings.md), and [the session log](playtest/session-log.md) that plays a session again and reports on it. |
| [Making a build](guides/making-a-build.md) | The game as a folder that runs without Unreal: for yourself, for a tester, and what to do when it crashes for them. |
| [Measuring speed](guides/measuring-speed.md) | Three spots in the studio, one minute each, and a script that says whether it's fast enough. |
| [The simulation's speed](guides/simulation-speed.md) | A check that says when a change made the growing, the selling or the police much slower, played at the size the game grows to. |
| [When the game is slow](guides/when-the-game-is-slow.md) | What to do when it isn't: find the one thing in the room that costs too much by switching things off, fix it, and track down freezes. Every click spelled out, for Linux. |
| [Windows builds](guides/windows-builds.md) | The second drive with Windows 11, and making the Windows version there. For months 3 to 9. |
| [Steam builds](guides/steam-builds.md) | From joining Steam to uploading a build, letting testers in and trying it on a Deck. For stage 4. |
| [Unreal words](guides/unreal-words.md) | Every term the guides use, in plain words. |
| [The demo story](story/demo-story.md) | The one-room demo's cast, how the story unfolds and its endings. |
| [The people outside the door](people-at-the-door.md) | How everyone who comes to the door behaves: when they come, where they wait, what they notice, how they knock, react and leave, with state charts, the neighbor's day, and how to build it in Unreal for each demo version. |
| [The demo script](story/demo-script.md) | Every line of the demo's dialogue, made from the tables in [Data/Story](../Data/Story/README.md). |
| [The arrest and court story](story/caught-story.md) | What it's like to be caught in stage 2, from the cuffs to the walk home: who's new, how the week goes, what turns on what you did before, and what the game has to tell it. |
| [The arrest and court script](story/caught-script.md) | Every line of it, made from `DT_CaughtScenes` and `DT_CaughtLines` in [Data/Story](../Data/Story/README.md#the-story-after-an-arrest). |
| [The rival crews' story](story/rival-story.md) | The people on the other side of the street from stage 3 on: who the Pressers are, what they want, how it goes if you stay small, sign or say no, and the five crews after them. |
| [The rival crews' script](story/rival-script.md) | Every line of it, made from `DT_RivalScenes` and `DT_RivalLines` in [Data/Story](../Data/Story/README.md#the-rival-crews-story). |
| [The crew's story](story/crew-story.md) | The eighteen people you can hire in Update 2: who they are, how each one writes, and how to tell from a text that somebody is about to leave. |
| [The crew script](story/crew-script.md) | Everything they say, one person at a time, made from the crew tables in [Data/Story](../Data/Story/README.md#what-the-crew-says). |
| [The radio script](story/radio-script.md) | Everything both radio stations say, side by side, with three whole bulletins, made from [Data/Radio](../Data/Radio/README.md) and Data/Story. |
| [The phone script](story/phone-script.md) | Every text and voicemail that isn't an order or part of a scene, by who sends it, made from [Data/Phone](../Data/Phone/README.md). |
| [Simulation plugin](../Plugins/FeloniousSim/README.md) | The game's simulations in C++ (plant, selling, heat, crafting, saves and later stages): how each works in short, how to test them, and how to switch them on in Unreal. Its [saving page](../Plugins/FeloniousSim/Saving.md) covers what the save holds and why it never breaks. |
| [Game data](../Data/README.md) | The data tables: prices, customers, rent, gear, heat and crafting recipes, how to import them and how the numbers were chosen. |
| [Balance sweep](balance/week-one.md) | What each of version one's main numbers does to the first week, for five kinds of simulated player. Made by `bash Tools/balance-sweep.sh`. |
| [The long game](balance/long-game.md) | Six simulated players play eleven months of the whole game: when they reach each rung, who gets caught, which systems matter, where the economy breaks, and which numbers would fix it. Made by `bash Tools/long-game.sh`. |
| [Save stress test](../Tools/stress-saves/README.md) | How the save files are tested with damage, crashes, full disks and random play, what that has found, and when to run it again. |
| [Mechanics in depth](mechanics/README.md) | Ten mechanics worked out the whole way, from exact bags to the neighbor who keeps a notebook: how each plays, its rules and numbers, the data it needs and which demo version it belongs to. Then a second round of five ideas, the one picked from it, [M12: the last tenant was you](mechanics/12-the-last-tenant-was-you.md), and what keeping each mechanic adds in weeks. |
| [The quiet opening days](proposals/opening-days.md) | A proposal: why version one's days 1 to 4 are empty, eight fixes measured with the week playthrough, and the one chosen: a stash jar on day 1 and sleep as the skip. |
| [A solo cop career](proposals/solo-cop-career.md) | A design exploration: playing the law alone, with the crime game's case file from the other side of the desk. A shift walked through hour by hour, three chapters, what it would take to build, four roadmap options, and the one chosen: a one-hour test after stage 2. |
| [A roadmap that fits your hours](proposals/roadmap-order.md) | Decided: the roadmap keeps its order. Every planned piece counted in build weeks, why stage 3 is half as full again as it can be, and the other order that was turned down. |
| [Broken nights](proposals/broken-nights.md) | Written and tested in the simulation, for the strains that flower by light: a few broken nights grow male flowers, a day to pick them off, then the plant seeds itself. What the books say and where the game differs. |
| [What goes wrong with a grow](proposals/grow-problems.md) | Written and tested, waiting for demo version 4: the closet's air, mold, pests and feeding problems, what each looks like and what fixes it, and how a bad batch reaches customers. |
| [The perfect weed simulator, in one room](proposals/perfect-weed-simulator.md) | A proposal waiting for a choice: what "perfect" means for the demo, the plant followed from seed to sale against the books and today's rules, and a finish line in three groups with a size for each. |
| [Patch notes](patch-notes/README.md) | What's new, for players and anybody curious. |
| [Bug hunt](bug-hunt/README.md) | Every bug found and what was done about it, by date, newest first. [How to add one](bug-hunt/how-to.md): one small file for each. |
| [Writing down a change](changes/README.md) | How each change gets into the changelog and the patch notes: one small file for each. |

## Guides still to come

Each guide is written when the system it covers works in the game, so guides always match what's built.

| Guide | For | Written when |
| --- | --- | --- |
| Your first week | Players | The first playable slice works |
| Growing, seed to cured product | Players | The plant sim prototype works |
| Running a front business | Players | The first front business works |
| Building a case | Players on the law side | Warrants and the case board work |
| Surviving prison | Players | The prison map works |
| Adding a product or strain | Team | Products are data-driven in the build |
| Hosting a server | Server owners | Dedicated servers run |

- [Resume note: unbroken nights](resume/unbroken-nights.md): where the fix that makes flowering need one unbroken night stands.
- [Resume note: broken nights](resume/broken-nights.md): where the rule that makes a flowering plant seed itself after broken nights stands.
- [Resume note: the debug room](resume/debug-room.md): where making the demo room the debug room stands.
