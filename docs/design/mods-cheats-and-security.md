# Mods, cheats and security

**In one line:** players may change the game through files the game can check, a sandbox run gives everybody the cheats so nobody needs somebody else's, and the game protects players from bad files and from each other rather than from themselves.

| | |
| --- | --- |
| **Fits** | Nothing in the one-room demo. The sandbox run is version 6 work, mods come after the Early Access launch, and anti-cheat is a question for Update 4. [The order](#recommended-order) |
| **What exists** | This page. Under it: the rule that [the server decides](../multiplayer.md#the-one-rule), numbers in tables, saves that find table rows by name and refuse what they can't read, and [the debug room's](../guides/debug-room.md) commands |
| **What doesn't** | Any code for mods or a sandbox run. No guest request has been written yet, so nothing checks one |

Checked on 23 December 2026 against Epic's license, Valve's Workshop pages and the plugin's code. What couldn't be confirmed is [listed](#what-couldnt-be-confirmed), and nothing here is legal advice.

## The three answers

1. **Security: yes, but not anti-cheat.** Through Early Access this is a game for up to four friends. What it needs is a host that checks everything a guest asks for, and a game that can open any save or mod file without crashing, hanging or losing a run. An anti-cheat program (Easy Anti-Cheat and the like) guards fairness among strangers. That only starts to matter with community servers in Update 4, and it is built to stop the very thing mods do. [Why](#is-anti-cheat-worth-it)
2. **Built-in cheats: yes, as a sandbox run.** The debug room's commands become a panel in a kind of run picked on **New run**. The run is marked for good, earns no achievements, and can't be turned back into a normal one. People who want free money get it from the game, so they don't go looking for a trainer program from a stranger. [How](#built-in-cheats-the-sandbox-run)
3. **Mods: yes, in steps.** First mods that are plain table files: strains, prices, customers, bag sizes, rule presets and text. Later, maybe, models and rooms as cooked packs. Mods that carry their own code aren't offered. [The steps](#what-a-player-could-change)

## What the repository already decides

| Decision | Where | What it means here |
| --- | --- | --- |
| The server decides, guests ask | [Multiplayer plan](../multiplayer.md#the-one-rule) | A guest's changed game can only ask. The host's checks are the whole defence |
| The simulation's inner numbers stay on the server | [Where each kind of state lives](../multiplayer.md#where-each-kind-of-state-lives) | A guest can't read heat, true weights or budgets out of memory, as long as they are never sent |
| A run lives on the host's PC, and what's earned in a friend's run stays in it | [Saves belong to a crew](../multiplayer.md#saves-belong-to-a-crew) | Cheating in one run can't leak into another. Nothing needs guarding between runs |
| A run can be handed to a crewmate as a file (stage 3) | Same section | Saves will travel between PCs, so a save is a file from somebody else |
| Every tunable number lives in a table | [Game data](../../Data/README.md) | A mod that changes numbers needs no code |
| Saves keep state, never numbers, and find rows by name | [Saving](../../Plugins/FeloniousSim/Saving.md#rules-for-every-section) | A changed price reaches old saves, and a row that is gone can be noticed by name |
| A save that can't be read is never overwritten | [Saving](../../Plugins/FeloniousSim/Saving.md#how-a-save-works-in-plain-words) | The rule for a run whose mods are missing is already written |
| Difficulty is a rule of the run, one `DT_GameRules` row picked on **New run** (version 6) | [Settings](../demo/settings-and-accessibility.md#difficulty-and-pacing-rules-of-the-run-not-settings) | Sandbox is the same kind of choice, on the same screen |
| Debug commands run on the server only and aren't in a Shipping build | [The debug room](../guides/debug-room.md) | Testers and players can't reach them today |
| The player license doesn't mention mods, on purpose (L5) | [Legal](../legal/README.md#decisions-for-you) | Still open. This page is what that decision needs |
| Community servers in Update 4, player cops in Update 5 | [Roadmap](../roadmap.md#after-launch) | The first time strangers, and then players on opposite sides, share a game |

No page or code mentioned mods, cheats or anti-cheat before this one, apart from L5.

## Who could hurt whom

Security starts from this list, not from "stop cheaters".

| Who | Could hurt | How | The defence |
| --- | --- | --- | --- |
| A guest with a changed game | The host's run | Asks for things the game's own screens never would: sell a bag they don't hold, pour a million litres, act from across the room | [The host checks every request](#what-the-host-checks-from-a-guest) |
| A host with a changed game | A guest's PC | Sends sizes, names and lists no honest host would | [A guest's game checks what it's sent](#what-a-guests-game-checks-from-the-host). Their own runs are safe already, because a guest never writes a save |
| A file from somebody else: a save from a website, a run from a crewmate, a table mod | Whoever opens it | A file built to crash the game, hang the load screen or fill memory | [Every byte is treated as hostile](#files-from-somebody-else) |
| A cooked pack or a code mod | Whoever installs it | It runs as the game, with the player's own rights on their PC | The game can't make these safe. It never loads one by itself, and says so plainly before the player switches one on |
| A player, to their own solo run | Nobody | Edits the save, runs a trainer | None needed. The sandbox run is the friendlier way |
| Strangers on a community server (Update 4), and cops against dealers (Update 5) | Each other's evening | The same as a guest, plus seeing what they shouldn't | Server checks first. Whether to add anti-cheat is [decided then](#is-anti-cheat-worth-it) |

**The principle:** the game protects players from files and from each other. It doesn't try to protect a solo run from its own player. Saves aren't signed or encrypted: the key would sit inside the game where anybody could take it out, and the only thing lost to a hand-edited save is an achievement.

## Mods

### What a player could change

| Step | What changes | Made with | Same file on Linux and Windows | How safe | Verdict |
| --- | --- | --- | --- | --- | --- |
| 1. Table mods | Strains and seeds, prices and bag sizes, customers, gear, rule presets, the text that goes with them | A spreadsheet or a text editor | Yes, they're plain text | The game reads and checks every value itself | **First**, after the Early Access launch |
| 2. Pictures and sounds from plain files | A label on a bag, a poster, a radio song | Any paint or sound program | Yes | The game decodes the file itself, with size limits | Maybe, with step 1 or after. Not checked in Unreal yet |
| 3. Cooked packs | New models, rooms, animations and Blueprints | The Unreal Editor, the same version as the game | No. One pack per system | Blueprints are code with fewer doors. Nothing checks them | Later, if players ask for it |
| 4. Code mods | Anything | C++ or an injected script | No | None. The mod can do whatever the player can do on their PC | **Not offered** |

### Step 1: table mods

**What the player does and feels.** Somebody opens a spreadsheet, copies the row of `ShortNotice` in `DT_PlantStrains`, changes the name and a few numbers, and that evening their friends are growing a strain they invented. Or they write a rule preset with a two-hour day and brutal rent and dare the crew to survive a week. It's the same thing the developer does in [Changing numbers](../guides/changing-numbers.md), which is why this step suits this game: its tables already are the mod format.

**The risk to them** is small and stays inside the run: a silly number makes a silly game. The run is marked as modded, and a copy is kept before a mod first touches it.

**What a mod is.** A folder with a small description file (the mod's id, name, version, and the game version it was made for) and one CSV file per table it touches, named like the game's own files and using the same column names.

- **A row with a new name is added.** New rows are named with the mod's id, two underscores, then the name, such as `greenhouse__PurpleRain`. The game's own rows never contain two underscores, so a mod's rows can't collide with another mod's or with rows a later update adds. Capitals can't do this job: Unreal compares row names without them.
- **A row with a name the game already has replaces that row,** column by column. A column the mod's file leaves out keeps the game's value, so a mod made before an update added a column still loads.
- **No row can be removed.** Saves, story scenes and other tables refer to rows by name.
- **Only tables on a short list** can be touched at first: strains and seeds, bag sizes and grade prices, customers, gear, rule presets and the lines of text for those. The list grows table by table, each time with its own checks. Story scenes, the law's rules and the world's map stay off it.
- **A new strain borrows the look of an existing one** by naming it. New models are step 3.

**How it loads in a shipped game.** Before a run starts, never during one:

1. The game lists the mods the run uses, in the player's order. With two mods changing the same row, the later one wins and the mods screen says so.
2. Each file is read as text, with a size limit, and each row goes through **the same run-time checks as the game's own rows**: every number inside its allowed range, no not-a-number, every reference to another row found, every customer an adult.
3. One bad value refuses the whole mod, with a message that names the mod, the file, the row and the column. A mod is never half loaded.
4. The checked rows are laid over the game's own, and the simulation starts from the result.

The automated tests already read the CSV files into the models without Unreal, through the column lists next to each model, so the reader exists in spirit. Whether Unreal's own table reader (`UDataTable::CreateTableFromCSVString`) works in a Shipping build of 5.9 couldn't be confirmed, so **the first experiment** is an hour's test: a packaged Shipping build on Linux that reads one CSV file from disk and prints a row. If it doesn't work, the game brings its own small reader.

**Failure states.**

| What goes wrong | What the player sees |
| --- | --- |
| A value is out of range, or a referenced row doesn't exist | The mod is switched off for this start, with the exact row and column |
| The file's name differs from a table's only in capitals (made on Windows, played on Linux) | Refused with a message that says which name was expected, rather than silently skipped |
| The mod was made for a newer game | Refused, as a newer save is |
| A file is huge, or isn't text | Refused before it is parsed |
| Two mods change the same row | Both load, the later wins, and the mods screen shows the clash |

**In the debug room.** `fa.Look` gains a line that lists the mods in use, and a command lists every row a mod added or changed with the value before and after. Everything a mod does can be inspected in `L_Studio`.

**Links to other systems.** Saving ([below](#saves-and-mods)), co-op ([below](#co-op-and-mods)), achievements (a modded run earns none, [a decision for you](#decisions-for-you)), translation (a mod's text is only in the language its author wrote), and the [content rules](../content-rules.md): the adult check is enforced by the loader, and the rest become the Workshop page's rules.

### Step 2: pictures and sounds from plain files

A mod folder could also carry PNG pictures and sound files that replace named ones: the label on a bag, a poster on the wall, a song on the radio. They need no editor and no cooking, and they are the same file on every system. Unreal can turn a picture file into a texture while the game runs (from memory, not checked for 5.9). Sound files are less certain. This step waits for a test of both, and it is the natural home for mods that only change what one player sees and hears, which need no match in co-op.

### Step 3: cooked packs

New models, rooms and Blueprints have to be made in the Unreal Editor and cooked into pack files (`.pak`, with `.utoc` and `.ucas` beside it when the game uses Unreal's newer pack format).

- **The same engine version, and one cook per system.** The documentation of mod.io's Unreal plugin says mods "must be cooked with the exact engine and release version of the game" and cooked for each target platform. So a pack cooked for Windows shouldn't be expected to load in the native Linux game. Every mod would need both cooks, or Linux players would run the Windows game through Proton to use it. That would make Linux players second-class in a game built on Linux, which is the main reason this step isn't first.
- **Every game update that moves to a new engine version breaks every pack** until its author cooks it again.
- **Modders need the editor and a kit.** The editor they get from Epic themselves. A kit from us is where Epic's license comes in: [below](#what-epic-and-steam-allow).
- **A Blueprint is code.** It can call anything the engine and the game expose to Blueprints. Nothing in Unreal checks or fences a pack, so a pack is trusted as much as its author.
- **How it would load:** as a plugin that holds only content, mounted before the run starts. Epic's knowledge-base article on loading packs at run time (2022) says a plugin's pack carries its own asset list and mounts cleanly, while a loose pack clashes with the game's own. Whether Epic's old sample for this, Simple UGC, is kept up for 5.9 couldn't be confirmed. If packs have to be signed, an unsigned mod pack is refused (from memory), so signing would stay off.
- **Rooms** would arrive as a row in the world's tables plus a map in the pack, so the save keeps finding the room by its row name.

### Not offered: mods with their own code

- **There is no fence.** Unreal has no built-in sandbox for mod scripts in an ordinary game. Verse is for Fortnite's editor, and the Python plugin is for the editor only (both from memory). Lua comes from other people's plugins, such as UnLua or LuaMachine, and is only as safe as what the game hands to it.
- **A C++ mod has to match the game's exact build,** separately for Linux and Windows, and breaks with every patch. Satisfactory's community mods had to be built again when that game moved to a new engine version. A normal Shipping build is one solid program that can't load extra code modules at all (from memory). It would take Unreal built from source, which the project doesn't need before Update 4.
- **Players who inject code anyway** (the community tool UE4SS, which targets Windows) are on their own. The game neither helps nor fights them. A run they break is theirs.
- **What "plugins" can mean safely:** the game's systems talk through one list of events, and a lot of behaviour is already a table row that names an event, such as a recipe step whose `Hazard` names a row of `DT_HeatEvents`. A table mod that adds rows like these adds behaviour without code. Growing that, table by table, is the plugin system this game can check.

Look at this again after Update 4, when the engine is built from source anyway, and only if table mods and packs turn out not to be enough.

### Saves and mods

- **A run remembers its mods:** each one's id, version and a fingerprint of its files, in the run's own section of the save. A run that never used a mod saves exactly as it does today.
- **Adding a table mod to a run** is allowed. New rows become available and changed numbers apply at once, because saves keep state and never numbers. The game keeps a copy of the run from before, and the run is marked as modded from then on. The mark stays even if the mod is later removed.
- **Opening a run whose mods are missing** doesn't happen by accident. The load screen lists what is missing and offers two things: switch them on, or **open a copy without them**. The original is never touched, which is the rule saves already follow for anything they can't read.
- **In the copy,** each part of the save drops what it can't find. Later systems already do this row by row: a hired worker whose row is gone is left out, a property whose row is gone is left out along with what was owed on it. Two parts written first don't yet: a pot whose strain is gone refuses its section, and today the rest of the run carries on without it ([gap S2](#gaps-found-in-todays-code)). Before mods ship, every section needs a written answer to "what if this row is gone", and a test.
- **Updating a mod** keeps a run working as long as its rows keep their names. A mod author who renames a row has removed it.
- **One set of limits.** Today the limits on our own tables live in `Tools/check-data.py`, which runs before a push. A mod's table never passes through it. The run-time checks in C++ have to be at least as strict, and no looser than what the save reader will accept afterwards. [Gap S1](#gaps-found-in-todays-code) is exactly this: a bill date the game accepts and the save then refuses.

### Co-op and mods

- **The host's run decides,** as with difficulty.
- **When a guest joins,** the host's game sends its list of mods with their fingerprints, and the guest's game compares. Table mods run on the host, but a guest still needs the same rows to show a modded strain's name, because the game sends row names and raw values, never finished sentences.
- **A mismatch refuses the join with a plain list:** what the guest is missing, what they have too much of, and for Workshop mods a button to get them. This is the first version, and the simplest one that can't go wrong quietly.
- **Later, table mods could travel with the join.** They're small text and go through the same checks, kept for that session only and never switched on for the guest's own runs. Deep Rock Galactic asks a joining player whether to install the host's mods; this would be the same idea. Cooked packs never travel from one player's PC to another's. They come from the Workshop or not at all.
- **Mods that only change what one player sees and hears** (step 2) need no match.
- **Linux and Windows together:** table mods are identical on both. A pack that was only cooked for Windows keeps a native Linux guest out of that run.
- **The same build is still required first.** Unreal already refuses a guest whose game version differs from the host's.

### What Epic and Steam allow

| Question | Answer | How sure |
| --- | --- | --- |
| May a mod kit or editor go to players through Steam or our own site? | **No, if it contains Unreal's tools.** Epic's license, section 6(d): "If your Product includes Engine Tools, you may only Distribute it through either the Fab Marketplace" or a fork of Epic's GitHub. Section 5(a)(i) gives "a Product's modding tool or editor to end users" as its own example. "Engine Tools" covers "editors and other tools included in the Engine Code" | Read on Epic's page, 23 December 2026 |
| Is a kit that is only our own project files, with no engine code in it, an "Engine Tool"? | Unclear. The definition also takes in "other software that may be used to develop standalone products based on the Licensed Technology" | A question for the lawyer hour |
| May players share table mods, which are their own text files? | Nothing in the license speaks about them. They contain no engine code, so my reading is yes | An inference, not confirmed |
| May players share cooked packs on the Workshop? | The license has no sentence on it. Other Unreal games do it through mod.io and the Workshop. Anyone who uses the editor has accepted Epic's license themselves | Not confirmed |
| May players build their own product out of our game? | No. Section 4(c): "You may not permit your end users to incorporate any Licensed Technology into their own products" | Read on Epic's page |
| Do mods owe Epic a royalty? What about paid mods? | Nothing found. Paid mods aren't planned, which keeps the question away | Not confirmed |
| What does the Workshop ask of the game? | The game finds subscribed items through Steam's ISteamUGC, loads them itself from the folder Steam names, and needs an upload screen. A Workshop item is a folder of files | Valve's pages, copies from October 2026 |
| What does the Workshop ask of a mod's author? | "Workshop items will be hidden by default until the contributor agrees to the Steam Workshop Legal Agreement." The game should send them to the page. Players on Family Sharing or a free weekend can't upload | Valve's pages |
| Open to everybody, or approved one by one? | Both exist. "Ready-to-use" lets anyone upload. "Curated" has the developer approve each item. Valve tells developers to publish their own rules for what may be uploaded | Valve's pages |
| Does it work for a demo or Early Access, on Linux and the Deck, and what are the size limits? | Not on the pages that could be read. From memory it works in Early Access and on Linux, and Steam hands every system the same files, which is one more reason for table mods | Not confirmed |
| Is there another way than the Workshop? | mod.io works across stores and has an Unreal plugin. Deep Rock Galactic chose it for that plugin. Its price and its Linux support weren't confirmed | Not confirmed |

**Recommendation:** ready-to-use Workshop for table mods, with the game's [content rules](../content-rules.md) as the Workshop's rules and a way to report an item. A mod that names a real brand or carries real instructions is taken down. That is moderation work for one person, so it's a reason to start small.

## Built-in cheats: the sandbox run

**What the player does and feels.** On **New run**, next to the difficulties, there's **Sandbox**. Inside it, a panel in the pause menu grows the plant, sets the cash, skips hours and brings the next order. It's for trying a strain before spending a real week on it, for showing a friend the game in ten minutes, for taking screenshots, and for anyone who just wants to mess about. Nothing is at risk in it, and that is the point of keeping it apart: the normal run keeps its stakes.

**It's the debug room with a door for players.** [Its commands](../guides/debug-room.md#the-commands) are `fa.Look`, `fa.SkipHours`, `fa.Grow`, `fa.Plant`, `fa.Cash` and `fa.NextOrder`. They are compiled out of Shipping builds (`FA_WITH_DEBUG_ROOM`), and a client that types one is refused.

| Part | Today | For the sandbox run |
| --- | --- | --- |
| What a tool does (grow, set cash, skip hours) | Inside each console command | Split out into plain functions that are always in the game and only run on the server |
| How it's asked for | The console, not in Shipping | The console stays as it is. A panel asks the server through a normal request |
| Who may | Whoever sits at the server's window | The server checks that the run is a sandbox run, and that the asker is the host or a guest the host allowed |
| New tools | One line per command | Each new system adds its command, as the debug room's rule already asks. The panel builds itself from the same list, so the sandbox grows with the game for free |

**The mark.**

- **Sandbox is chosen when the run starts** and is saved in the run's own section, beside the rule preset it already stores. A run without the mark saves exactly as today.
- **One way only.** A normal run can be copied into a sandbox run ("try something in a copy"), and the original stays as it was. A sandbox run never becomes a normal one.
- **What the mark does:** no Steam achievements and no tracked stats, the word **Sandbox** on the load screen and on the day's summary, and the same word in a playtest's session log and in a bug report.
- **Development builds mark too.** When a debug command that changes the game is used in a normal run, the run gets a second mark, "debug tools used". [The debug room's guide](../guides/debug-room.md#good-to-know) already says such a session isn't a playtest. The mark makes the save say so by itself, and tells whoever reads a bug report why the cash looks odd.
- **Can a player edit the mark out of the save?** Yes. See [the principle](#who-could-hurt-whom).

**In co-op** the host decides who may use the panel, and every use is shown to everybody ("Dana skipped 8 hours"), so a tool is never a prank that nobody can trace.

**Failure states.** A panel request in a normal run is refused by the server, whatever the guest's game claims. A tool's numbers go through the same limits as the console's (hours 1 to 336, stress and health 0 to 1).

## Security

### What the host checks from a guest

No guest request exists in the plugin yet, so this is the checklist for the first one and every one after. The [multiplayer plan](../multiplayer.md#how-players-ask-abilities) already says each ability sends what the player is aiming at and the server checks it again.

1. **Who is asking,** and is the thing theirs to use: their own pockets, a scale nobody else is using.
2. **Where they are.** Close enough to the pot, and on the right side of the door.
3. **What state it's in.** The plant is ripe, the bag exists, the order is still open.
4. **The numbers.** Finite, not negative, inside the range the game's own screens could produce.
5. **How often.** No request a hundred times a second.
6. **Never a count of time.** The functions that push the clock on loop for any count they're given. Only the host's own clock calls them.
7. **Typed text,** which today means the product's name: a length limit, plain characters only, never used as a pattern for other text or as part of a file name, and checked again when a save is loaded.

And one about what is sent out: **if a guest shouldn't know it, don't send it.** A changed game can read everything that reaches the PC, whatever the screen shows.

### What a guest's game checks from the host

The host is in charge of the game, but not of the guest's computer. Whatever arrives is treated like a file from somebody else: lists and text have limits, a name is never used as a file path, and nothing that arrives is ever run. The guest's own runs can't be touched, because a guest's game never opens a save.

### Files from somebody else

For saves, handed-over runs and table mods alike:

- **Every byte may have been chosen by somebody who wants a crash.** A checksum catches damage, not intent: anybody can compute a new one.
- **Look at the size before reading,** and cap every count: orders, memories, list entries, the length of a name.
- **Loading always finishes.** No loop runs as long as a file says it should.
- **All or nothing.** If one part of a run is refused, the whole run stays closed and untouched, with a message that says which part.
- **A file can only name things inside its own folder.** No paths that climb out, no links.
- **Text from a file is shown as plain text.** No markup, no clickable links.
- **Each new kind of file gets hostile examples** in the [save stress test](../../Tools/stress-saves/README.md), which today damages good saves but doesn't build crafted ones.

The save code already does much of this: reads can't run past the end of the file, sections and records have size limits, and numbers, slots and choices from a save are range-checked, not-a-number included.

### Is anti-cheat worth it?

**Not through Early Access.**

- **What it guards isn't at stake.** Anti-cheat keeps strangers fair to each other. In a crew of friends, a guest's cheating stops at the host's checks, and a host who cheats is changing their own run, which their friends chose to join. Nothing earned in a run leaves it.
- **It costs more than its price.** Easy Anti-Cheat is free through Epic Online Services and supports Linux natively (Epic's announcement, 2021). The cost is elsewhere: it watches the player's system, it flags honest players now and then (both from memory), and it is built to stop exactly what mods do: changed files and added code.
- **It wouldn't replace the host's checks anyway.** Those are needed with or without it.

**Decide again at Update 4.** Community servers bring 32 to 64 strangers together, and Update 5 puts players on opposite sides of the law, where seeing through a wall is worth something. The order there: server checks, sending each player only what they should know (the multiplayer plan already puts relevancy in Update 4), tools for whoever runs a server (kick, ban, a log of odd requests), and only then the question of an anti-cheat program, per server and as the server owner's choice.

### Gaps found in today's code

Found on 23 December 2026 by reading the plugin, and passed that day to the threads that test the demo's saves and hunt two-player bugs. **A guest has no way in today,** because no guest request exists yet. "Measured" means a small program built from the model's code ran it. The rest was read, not run.

| | Gap | Where | State |
| --- | --- | --- | --- |
| S1 | A bill date that the game's own check accepts (above 2,000,000 days) makes the next load refuse the money section | `ValidateSetup` in `Private/Economy/EconomyModel.cpp` | Read |
| S2 | When one section of a save is refused, the other parts keep playing and writing to the same save | The plant, tray and economy components | Read |
| S3 | A crafted journal makes the load take four times longer for each doubling of its size: 3.3 seconds at 256 KB | `Private/Saving/SaveStore.cpp` | Measured |
| S4 | No limit on open orders in a save: 20,000 take 1.07 seconds per step | `Private/Saving/EconomySaveSections.cpp` | Measured |
| S5 | No limit on how many memories a regular has in a save | `Private/Saving/RegularsSave.cpp` | Read, likely |
| S6 | A tray loaded from a save uses its rules row without the check a pot gets | `Private/Growing/ProductBatchComponent.cpp` | Read |
| S7 | Row names in a save have no length limit | `Private/Saving/SaveSections.cpp` | Read |
| S8 | A snapshot with the highest possible sequence number makes later changes vanish on reload | `Private/Saving/SaveStore.cpp` | Measured |
| S9 | Save files are read whole before their size is looked at | `Private/Saving/SaveGameSubsystem.cpp` | Read |
| N1 | A regular's exact trust change is sent to every player's PC (demo version 3) | `Private/Economy/EconomyComponent.cpp` | Read |
| N2 | Every event of a step goes out as one message, with no limit on its size | Same file | Read |
| N3 | Nothing yet checks who asks, from where, or for whose things | All components | By design, until the first request |
| N4 | The product's name has no length limit or character filter | `Private/Saving/ProductSaveSections.cpp` | Read |

Paths are inside `Plugins/FeloniousSim/Source/FeloniousSim/`. Not looked at: Blueprints, and the insides of the heat, hallway, grow-room and genetics checks.

## Recommended order

| When | What | Why then |
| --- | --- | --- |
| **Now** | The [habits](#habits-to-keep-now) below, and the gaps above through their own threads | They cost nothing now and a rewrite later |
| Stage 3, with the first guest request | The host's checklist, as part of each feature's [network check](../multiplayer.md#every-features-network-check). The handed-over run goes through the hostile-file rules | Co-op becomes real, and saves start to travel |
| Version 6, stage 4 | The sandbox run and its mark | Difficulty presets arrive on the same **New run** screen, and strangers start playing |
| Before the Steam page | Decide L5, and take the questions below to the lawyer hour that is already planned | The player license and the store page have to say something about mods |
| After the Early Access launch | Table mods from a folder, solo first. Then the co-op match. Then the Workshop | The tables have stopped changing shape by then, and there are players to make mods |
| When players ask | Pictures and sounds, then cooked packs | Both need tests in Unreal first, and packs need the kit question answered |
| Update 4 | Decide on anti-cheat for community servers. Look at code mods again | Strangers arrive, and the engine is built from source |

The sandbox run and mods are on the [roadmap](../roadmap.md#after-launch) as proposed places, not as decisions. They stay pencilled in until you say yes or move them.

## Habits to keep now

Each is cheap today and keeps a door open.

1. **Numbers stay in tables.** Already the rule. Every number that slips into code is one a mod can't reach.
2. **Rows are found by name, and a name is never reused for something else.** Already the rule for saves.
3. **No row name of the game's own contains two underscores.** That keeps `modid__Name` free for mods. One line in `Tools/check-data.py` would hold it.
4. **Every new table gets its limits in C++,** next to the model, not only in `Tools/check-data.py`. The two must agree, and neither may allow what the save reader refuses.
5. **Every save section answers "what if this row is gone"** in a comment and a test, as the crew, property and custody sections do.
6. **Every count and length that comes out of a file has a limit.**
7. **Every debug command stays one small function that changes the game through the same doors a player's action would.** Then the sandbox panel is a new front on old code.
8. **Leave room in the run's section of the save** for a mark and a list of mods. Field numbers are never reused, so this is free as long as nobody takes shortcuts there.
9. **Text is shown from table rows, and the network sends row names and raw values.** Already the rule. It's what lets a mod's text work, and what makes a guest need the same rows.
10. **A guest request never carries a result,** only an intention. "Harvest plant 12", never "add 28 grams".

## Assumptions

- **Table mods can be read from disk in a Shipping build.** Unreal's own reader is unconfirmed, and the fallback is the game's own. The one-hour test settles it.
- **Players want table mods more than new models.** A guess from what this game is about. The Workshop's first month will say.
- **One person can moderate a ready-to-use Workshop** for a small game. If not, the switch to curated exists.
- **A modded run earns no achievements.** Deep Rock Galactic lets approved mods keep progress, but it approves each one by hand, which one developer can't staff.
- **Co-op starts with an exact match of mods.** Stricter than it has to be, on purpose.

## What couldn't be confirmed

- **Epic's license:** whether players may share cooked packs, whether mods owe a royalty, paid mods, and whether a kit without engine code counts as an Engine Tool. Epic's FAQ page couldn't be opened. The copy of the license that was read carries no date.
- **Steam Workshop:** use in a demo or Early Access, size limits, that the Linux and Deck clients get items the same way, any rule about drug-themed items, and the full text of the Workshop Legal Agreement.
- **Unreal 5.9:** reading CSV into tables in a Shipping build, pictures and sounds from plain files, how pack signing treats mod packs, that a Shipping build can't load code modules, whether Simple UGC is kept up, and any page of Epic's on modding for 5.9. The run-time loading article is from 2022.
- **Scripting:** everything under [mods with their own code](#not-offered-mods-with-their-own-code) is from memory.
- **Other games:** that Deep Rock Galactic's sandbox mods use a separate save is from the developers' 2021 post, and may have changed. How *Schedule I* itself handles mods wasn't checked beyond seeing that its mods are made by the community and shared on Nexus.
- **Anti-cheat:** BattlEye's price and Valve Anti-Cheat's terms.

## Decisions for you

Nothing is held up by these, and the page follows the recommendations until you say otherwise.

| | Question | Recommendation | Why |
| --- | --- | --- | --- |
| M1 | Do mods go into the player license (L5)? | Yes to table mods and to pictures and sounds, in the license, before the Steam page. Packs and code stay unmentioned | You want mods, and a yes to the kind the game can check is easy to keep |
| M2 | Does a modded run earn achievements? | No | The game can't tell a harder mod from a free-money mod |
| M3 | Workshop: open to all, or approved one by one? | Open, for table mods only | Approval by hand doesn't fit one developer, and table mods are the kind the game checks itself |
| M4 | Steam Workshop or mod.io? | Workshop first | The game is on Steam only for now, and it's one thing fewer to sign up for. mod.io is the answer if another store comes |

**For the lawyer hour:** whether a kit of our own project files is an Engine Tool under section 6(d), whether the player license has to say anything about cooked packs, and what the Workshop page's rules need to say for an 18+ game about drugs.

## Sources

Read on 23 December 2026. Epic's and Valve's pages came back as stored copies, so their wording should be looked at once more before anything is promised to players.

- Epic: [Unreal Engine license](https://www.unrealengine.com/eula), sections 4(c), 5(a)(i) and 6(d). [What changed with 5.9](https://www.unrealengine.com/news/whats-changing-in-the-unreal-engine-eula-with-5-9), which doesn't mention mods
- Epic, knowledge base: [Loading content and pak files at runtime](https://forums.unrealengine.com/t/knowledge-base-primer-loading-content-and-pak-files-at-runtime/536669) (2022). [Simple UGC](https://forums.unrealengine.com/t/inside-unreal-adding-mod-support-with-the-simple-ugc-plugin/147657), seen but not read
- Epic Online Services: [Anti-cheat for Linux, Mac and Steam Deck](https://onlineservices.epicgames.com/news/epic-online-services-launches-anti-cheat-support-for-linux-mac-and-steam-deck) (2021)
- Valve: [Steam Workshop](https://partner.steamgames.com/doc/features/workshop), [how to build it in](https://partner.steamgames.com/doc/features/workshop/implementation), [ISteamUGC](https://partner.steamgames.com/doc/api/ISteamUGC)
- mod.io: [its Unreal mod loader](https://docs.mod.io/unreal/modio-ugc), for the rule about engine version and platform
- Deep Rock Galactic: [the developers on update 34.5](https://devtrackers.gg/deep-rock-galactic/p/511390c4-update-34-5-modding-support) (2021), [PC Gamer](https://www.pcgamer.com/deep-rock-galactic-digs-up-official-mod-support)
- Schedule I: [a community mod on Nexus](https://www.nexusmods.com/schedule1/mods/2232), as an example of where its mods live
- Satisfactory: [PC Gamer on its mod manager](https://pcgamer.com/games/sim/satisfactory-1-0-finally-has-mod-support-and-the-revamped-mod-manager-now-supports-dedicated-servers-too)
- The project: the [multiplayer plan](../multiplayer.md), [Saving](../../Plugins/FeloniousSim/Saving.md), [Game data](../../Data/README.md), and the code under `Plugins/FeloniousSim/`
