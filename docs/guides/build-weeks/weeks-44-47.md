# Build weeks 44 to 47: the case against you

**By the end of week 47** somebody is writing it all down. What the neighbors, the landlord and the patrol noticed becomes a file. A detective reads it every morning, asks a judge for a warrant, and one day at six there's a knock that doesn't wait. What they find depends on what you did about it.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 39 to 43](weeks-39-43.md) · [Build weeks](README.md) · [Weeks 48 to 52 →](weeks-48-52.md)

---

## Before week 44

- [ ] Weeks 39 to 43 are merged, and you can walk from your bed to Tallow Street
- [ ] You've read [how the case file works, in short](../../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short). Ten minutes, and it's the best explanation there is
- [ ] You know this rule by heart: police here do what a news report says they do, and no more. No tactics, no equipment, no how-to, on screen or in a comment. See [the content rules](../../content-rules.md)

**One thing is missing, and week 44 says so where it matters.** The detective's whispers have no lines yet, so [part 3](#part-3-whispers) asks for them. The officer on foot in [week 45](#week-45-the-officer-on-tallow-street) has a design page of his own now, [the deputy on your street](../../street-deputy.md). Change either: you're the director.

---

## Week 44: The file

*Ideas #6 and #47.*

**Goal:** heat becomes evidence. A detective you haven't met opens a case, and you find out from small signs that somebody's asking about you.

**Before you start:** the list above. Branch `mcp/case-file`.

### Heat and the case

Heat is how people feel. A case is what somebody can prove.

| | Heat | The case |
| --- | --- | --- |
| **Who has it** | Neighbors | A detective |
| **Made of** | Everything anybody noticed | Only what somebody told, saw or found, one item at a time |
| **Fades** | Yes, all of it | Tips and complaints do. A sale to the wrong man never does |
| **Lines** | Six levels, each with a visit | Three: they may stop you, they may arrest you, they'd win |
| **What cools it** | Shut the closet, wait | Go quiet and the leads dry up. Have nothing where they look |

You never see either one. From now on `Raided` isn't something heat does: the case brings the warrant.

### Part 1: Ask Claude for the case

1. Paste:

   > Build week 44 of docs/guides/build-weeks, part 1. First a preset for stage 2: a StageTwo row in DT_GameRules, a copy of VersionTwo with CaseRules Stage2, and its row in DT_CreatorRules. Then the case component on BP_GameState, server only, as "The case file in Unreal" in the plugin README says: one FCase per player, filled with BuildCaseData from the five tables in Data/Law, TieLink for the player and 4B, SyncHeat with Heat's LifetimeAdded and AdvanceGameHour once an in-game hour, RecordUndercoverBuy for each sale to a customer with bIsUndercover, section 60 in the save. Send each hour report's news as an event: case opened, went cold, a ruling, a whisper, serve a warrant.
   >
   > While a case is on, HeatSim's WarningEnding does nothing: the case's own warrant replaces it. At the chain, things in sight no longer end the run by themselves: RecordEvidence PlainView, then Arrest, which files charges only with probable cause. For now an arrest shows the caught card from week 38; week 49 replaces that.
   >
   > For testing, server only: fa.Case prints the strength, the line, each item with its age, and the last ruling with its reason; fa.CaseAdd with UndercoverBuy or PlainView and how many, since everything else reaches the file through fa.HeatEvent; fa.CaseReview runs the morning review now. Show strength and line in the server's WBP_DebugSim. Then tell me what's left.

2. **Import the five tables** from the repository's `Data/Law` into `Content/FeloniousActivity/Data`, with the row types Claude names. Reimport `DT_GameRules` and `DT_CreatorRules`.
3. Set **Game Rules** to `StageTwo` everywhere `VersionTwo` was picked: open `BP_GameState` from the Content Drawer and click through its components, **Game Clock**, **Economy**, **Heat**, **Hallway** and the case. **New run.**

### Part 2: Watch one get built

These numbers are what the rules really did when they were tried with the tables as they are now, without Unreal. If yours are far off, something isn't wired up.

1. `fa.HeatEvent SmellLeak 20`. Skip an hour. `fa.Case`: one smell complaint, not confirmed, worth next to nothing.
2. `fa.HeatEvent LandlordSmellsGrow 2`, and skip to just after nine the next morning. The detective has read it, opened a case and confirmed it. It's at about 19, a little short of the first line at 20.
3. Do nothing, `fa.SkipHours 24` at a time. After about two weeks the leads have dried up and the case goes cold. A case made of nothing but light in the window takes about eight days.
4. **New run,** then `fa.CaseAdd UndercoverBuy 3`. Three sales to Mitch, and nothing else. Two mornings later the lab's done, and the judge says no to a search, because it all comes from one man, and yes to an arrest. He's worth more than every neighbor in the building, and a case with him in it never goes cold.

### Part 3: Whispers

There's no meter, so the case has to reach you some other way. The model picks one sign now and then: someone's **asking around**, the **same car twice**, **records pulled**, a **new customer who's too keen**, a **friend who hears something**. Some are false, on purpose.

1. The lines aren't written. Ask Claude:

   > Write the whispers for stage 2 in Data/Story: two or three lines each for AskingAround, SameCarTwice, RecordsPulled, NewCustomerTooKeen and FriendOnTheForce, true and false reading the same. Who says each: Doreen by note or at the door, by how she feels about me; Lenny at the bus stop or by text; Kai by text; Mr. Pruitt in capitals about the power company. Nobody in the game has a friend on the force who'd risk a job, so FriendOnTheForce is somebody's cousin who's usually wrong. Follow docs/story and the content rules, and show me the lines before you wire them.

2. **SameCarTwice is a thing you see.** Ask for a plain dark car, not the patrol car, in the same parking spot two nights running. No text for that one, unless captions for sounds and signs are on.

### Part 4: Test it

1. Play four in-game days badly: closet open, no curtains, late customers. Then `fa.Case`. Read it aloud. Every line should be something you remember doing.
2. Play four days well. There's nothing in it, or nothing that lasts.
3. `fa.CaseReview` a few mornings in a row and note which whispers arrive.
4. Save, load, `fa.Case`: the same file.
5. **Two players:** the client's window has no case in its readout and `fa.Case` does nothing there. In a two-player game each player has their own file.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| `fa.Case` says the case file is off | The preset's `CaseRules` is `None`. You're still on `VersionTwo`, or an old run: a run keeps its first preset |
| Heat goes up and the file stays empty | Skip an hour. The case reads heat once an hour, and only new heat |
| Everything has strength 0 | Heat events need a row in `DT_CaseFeeds`. Two of them say `None` on purpose |
| Two endings at once | `WarningEnding` still runs. Tell Claude |

**Done when:**

- [ ] Every item in the file is something that happened in the room
- [ ] Ten complaints about smell never add up to a warrant
- [ ] Going quiet makes a case go cold in a week or two, unless you sold to Mitch
- [ ] A whisper makes you look out of the window
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: what people notice becomes a case file`, `feature: signs that somebody's asking about you`.

---

## Week 45: The officer on Tallow Street

*Ideas #47 and #111.*

**Goal:** a deputy walks the route from week 43. He sees what a person would see from there: a light in a window, somebody with a bag. If there's reason to, he follows you. You can walk on, or stand in the dark until he's gone.

**Before you start:** week 44 is merged. Branch `mcp/officer`.

### The simplest rules that fit

The whole design is in [the deputy on your street](../../street-deputy.md), with a number for everything `DT_PatrolRules` needs. Where that page and this week differ, the page is right. These are the rules in short, and they use only what the case file already understands:

| When the case is | He |
| --- | --- |
| **Below suspicion** (or there's no case) | Walks his route. Says good evening. Looks up at 4B when a light shows, and writes |
| **At reasonable suspicion** | Follows you for a while if he sees you, twenty steps behind. Stops you once a night at most: *What's in the bag?* |
| **At probable cause** | Stops you, and it's an arrest |

- **He sees with eyes.** Nearer than about 15 m, in front of him, with nothing in between, and not when you're standing in one of the three dark places.
- **What's in your hands counts.** Empty hands never do.
- **You can always walk away before he reaches you.** There's no chase, no fight and no gun in this stage. If you run, he writes it down.

### Part 1: Ask Claude for his eyes and his table

1. Paste:

   > Build week 45 of docs/guides/build-weeks. A new table DT_PatrolRules in Data/Law with one row, Stage2: how far he sees in light and in the dark, the angle, how long he follows, how close, stops per night, the hours he walks and how the chance of a night with him on it grows with the case line. Put the rules table from the guide in the code's comments, and test them in plain C++.
   >
   > Server only, a Can See node: distance, angle, a trace to the head and to the hands, and whether the target stands in a BP_DarkSpot. It looks four times a second, never every frame, and only while a player is outside.
   >
   > BP_Officer in Heat, a child of BP_HallPerson with its own tree, and tasks for it: Walk Route (BP_PatrolRoute, with its waits, round and round: it never finishes), then Look Up At 4B, Follow, Stop And Talk and Give Up, which each finish when they're done. Follow finishes when he has caught up. He sends his own tree events when what he sees changes: Patrol.Sees.Player, Patrol.Lost.Player, Patrol.Sees.Light. Each time Walk Route starts, he sends again what he sees right then, so nothing is lost while he was looking up. The light he writes down is the LightLeakHour heat that's counted already: he makes it visible, he never adds it twice. A bag in hand at a stop is RecordEvidence PlainView. At probable cause the stop is Arrest. Then tell me what's left, and leave the tree to me.

2. Place three `BP_DarkSpot` boxes over the dark places on your plan. They're invisible trigger boxes, about 3 × 3 × 2 m.

### Part 2: Draw his tree

`ST_Patrol`, with the schema and the classes you know, in `Heat/`:

| State | Its task | Its arrows |
| --- | --- | --- |
| `Walk` | Walk Route | **On Event** `Patrol.Sees.Light` → `Look Up`. **On Event** `Patrol.Sees.Player` → `Follow` |
| `Look Up` | Look Up At 4B | **On State Completed** → `Walk` |
| `Follow` | Follow | **On State Completed** → `Talk`. **On Event** `Patrol.Lost.Player` → `Give Up` |
| `Talk` | Stop And Talk | **On State Completed** → `Walk` |
| `Give Up` | Give Up | **On State Completed** → `Walk` |

Add an **Enter Condition** to `Follow`: the case is at least at reasonable suspicion. With no way in, he stays in `Walk`, and that's how he ignores you on an ordinary night.

### Part 3: Your parts

1. **Who he is.** Not Deputy Coombs: he knocks on doors and he's tired. Use Coombs's body with another head, another coat color and another name. Ask Claude for *"a name and eight short lines for a second deputy, polite and bored, in Data/Story, checked against the content rules"*. Good evening, what's in the bag, all right then, have a good night.
2. **A flashlight.** The `SM_Flashlight` with a **Spot Light**, as for Ms. Varga. On when he looks at something, off when he walks. So you can see from the window where he's looking, which is the fairest warning in the game.
3. **You've been seen.** No meter and no icon. His steps change: they were slow, and now they match yours. Two footstep sounds, one behind the other. For a player who can't hear: `[Footsteps behind you]`, and under each lamp there's a second shadow next to yours.
4. **Choices when he stops you** come through `WBP_DoorChoices`, the same buttons as at the door: `Groceries`, `Trash`, `Do I have to say?`. The third is always there, always fine and never held against you.

### Part 4: Test it

1. Stand at the window. A man walks round, looks at the steps, and looks up at the bus stop. Turn the lamp on with the curtains open: he stops, and his light comes on.
2. `fa.CaseAdd UndercoverBuy 2` puts the case past the first line and short of the second. Then go out with the trash. He follows. Stand in the dark by the parked cars. He walks past you. Your heart rate is the test.
3. Go out again and let him stop you, with the bag, and with empty hands.
4. **From above:** a friend at the window can text what he's doing. That's a two-player game nobody designed. Write down whether it was fun.
5. **Two players,** with the **Bad** profile: he looks at the player he's following, on both screens. A stop happens to one player, and the other sees it from the outside.
6. Leave the game running at the window for an hour of real time. He must never be stuck on a bin.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| He sees you through walls | The trace ignores the building's walls: a packed actor needs collision that blocks **Visibility** |
| He sees you in the dark | You're half out of the `BP_DarkSpot` box, or it's too low. It must hold a standing person's head |
| He stops at the end of his route and starts from the beginning | Walk Route finished. It has to go round, because `Walk` has no arrow for the end of it |
| He turns on the spot between two boxes | Two arrows send him to and fro. Ask Claude for one second of patience before `Patrol.Lost.Player` |
| He follows you into your flat | He shouldn't pass the building's front door. Take the lobby out of his reach: Claude can add it to Can See |

**Done when:**

- [ ] On an ordinary night he's part of the street
- [ ] You can tell from the window where he's looking
- [ ] The dark places work, and testers find one without being told
- [ ] Empty hands are never a problem, and saying nothing isn't either
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: a deputy walks Tallow Street`, `feature: he follows if he has a reason to`.

---

## Week 46: The warrant

*Idea #31.*

**Goal:** a judge says yes. At six in the morning they knock, and this time nobody waits thirty seconds. They look where people look, and you stand in the hallway in your socks.

**Before you start:** week 45 is merged. Branch `mcp/warrant`.

### What you should feel, and what you shouldn't see

The player should feel watched, slow and small. They should see **who** came, **what** was found, and **that there was a paper with a judge's name on it.** They shouldn't see how anything is done: no entry, no positions, no equipment. The door opens, there are six people in a room that wasn't built for two, and it's oddly quiet. The scene's first line says it better than a cutscene would.

### Part 1: Ask Claude for the morning

1. Paste:

   > Build week 46 of docs/guides/build-weeks. When the case's hour report says bServeWarrant with a Search of 4B, plan it for that hour, 6 a.m. It wakes a sleeping player, and it waits for a customer to leave as the knock does. Heat.Raid.Started and the Deputy_Raid scene play at the door; after its line the door opens, chain or not, and four deputies come in: Coombs, the one from the street, and two others.
   >
   > The search is played, not explained. Each player is asked to the hallway and can stand there or sit on the stairs and watch through the open door. The officers walk between hiding spots, stand at each for its SearchSeconds, and open it. The order and what's missed come from the server, with a seed saved when the warrant's served so a reload can't roll again: everything lying about first, then spots by Obviousness from DT_HidingSpots, then the floorboard through StashSim's Search. Write that resolver in plain C++ as M4 describes FSearchResolver, for the warrant only, with its two tests. Nothing about how to hide or search better goes in a comment.
   >
   > Fill FSearch from what was really found, call ResolveSearch, and return what it says. What's found is gone from the room, item by item, as they carry it out. An empty search cuts the case and they leave. When it's an Arrest warrant instead, the same morning without the search: the knock, the paper, and Arrest.
   >
   > Deputy_Raid was written for version two's evening: its third line says good evening, and it ends the run. Write a morning version for stage 2, two or three lines, without the ending. Then tell me what's left.

2. If it's too much for one sitting: *"First the morning and an empty search. Then what's found."*

### Part 2: Your parts

1. **The knock.** Not the knock you know. Many hands at once, one long roll. Ask Claude to make it, like the police knock from week 37. The door shakes at strength 3 from the first second. Then a voice.
2. **The light.** It's six in the morning and gray. The hallway's tubes are on, and through the window, blue and red on the ceiling, turning slowly, one color fading into the other over two seconds. Make it from what you have: a Blueprint `BP_RaidLight` with `Sweep` and its **Timeline** copied from [week 36's car](weeks-34-38.md#part-1-the-patrol-car), the Timeline set to **Loop**, placed on the street below your window. Ask Claude to switch it on for every player when the search starts, and off when they leave. [Never a flash.](../../settings-and-accessibility.md#motion-and-flashing)
3. **The paper.** The first deputy hands you a sheet: `BP_Note` with a `Look` of its own. Your name, the unit, the date, a judge's signature, and what they may look for. Ask Claude to fill it from the ruling. A player who reads it can later say *"the smell got me the warrant"*. It's worth more than any effect.
4. **Doreen opens her door on the chain.** She always does. If she's friendly she says something to them, not to you.
5. **What goes out.** Things leave in clear bags and plain boxes: `SM_CardboardBox`. The plant goes last, whole, in somebody's arms, past every door on the floor. It should be a little sad and a little funny.
6. **The room afterwards.** The [design](../../after-the-arrest.md#the-calendar) says how it looks: drawers out, the closet empty, one boot print on the mail, and one seed under the radiator, because every raid misses something. Ask Claude for a second set of positions for the loose props, `After A Search`, and lay them out yourself in the editor. This is the picture people will remember, so spend an evening on it.

### Part 3: Test it

1. `fa.CaseAdd UndercoverBuy 2`, `fa.HeatEvent LandlordSmellsGrow 2`, `fa.CaseReview`, `fa.Case`. The judge has signed a search warrant, for tomorrow at six. Sleep.
2. **Six o'clock.** Everything on the table. They find it all.
3. **Again, with everything under a well-made board** and the plant harvested. They might miss it. Load the same save and do nothing different: the same result. It's the seed.
4. **An empty room.** They look, they leave, they're polite. `fa.Case`: about 60 before, about 42 after, and the detective waits days before asking again.
5. **The judge says no.** `fa.CaseAdd UndercoverBuy 3` in a new run, and two days. No to the search: strong enough, but from one source. Yes to an arrest, so this time they come for you and leave the drawers alone.
6. **How long is it?** Under two minutes from the knock to the end. A player who has seen it can hold E to skip ahead, and never the first time.
7. **Two players:** both are asked out to the hallway. Both see the same things carried past. If one's at the bus stop, they see the cars come first. Try to go in: a deputy at the door says no, nicely.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Four people stuck in the doorway | One at a time: ask Claude to let each in when the last is a meter clear |
| They walk past the board every time | Look at its concealment: a perfect board is missed most of the time, and that's what it's for |
| Money's missing that nobody found | Print FSearch before ResolveSearch. The room and the report must say the same |
| No warrant, however bad the case is | `fa.Case` prints the reason. *TooWeak*, *NotCorroborated* and *Stale* are three different games |
| It's 6 a.m. and nobody comes | The warrant is for the next morning, and it runs out after `ValidDays` |

**Done when:**

- [ ] Nobody could learn from it how a search is done, or how to beat one
- [ ] The paper says why, in words
- [ ] What's found is what was there, to the gram and the dollar
- [ ] A reload can't change it
- [ ] The room afterwards is worth a screenshot
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: a judge signs a warrant, and they come at six`, `feature: a search finds what's there`, `art: the room after a search`.

---

## Week 47: Is it fair?

**Goal:** the case, the officer and the raid feel like something you did. This is a week for numbers, bugs and one tester, and there's a day in it for a rest.

**Before you start:** week 46 is merged. Branch `mcp/case-tuning`.

### Part 1: What gave you away

1. The day's summary gets a line on the day after a search. Ask Claude:

   > After a warrant, WBP_DaySummary shows where they looked, in order, and what each place held, from the resolver's path; and after a day with a ruling, nothing at all: the player isn't told that. The caught card's reasons now come from the arrest report's list of what gave the player away, the leads and not what the raid found, in DT_CaseEvidence's DisplayNames.

2. Read ten of those cards from ten runs. If two are the same, that's fine. If all ten say the undercover buyer, he's too strong or too well hidden.

### Part 2: The long test

Ask Claude to let the machine play it, since it can:

> Run a hundred simulated runs of 28 days on the StageTwo preset for three players: careless, ordinary and careful. For each tell me the day a case opened, the day of the first warrant, how many searches found nothing and what the first arrest's top reason was. Use the test harness, change no numbers, and give me one table.

What you want to see: the careless one arrested within about three weeks, the ordinary one later or not at all, and the careful one with no case at all in 28 days. The plugin's own tests already hold the first and the last to that, with stand-in players. This time it's with your street, your officer and your search.

### Part 3: Change one number at a time

| If | Change | In |
| --- | --- | --- |
| Arrests come out of nowhere | More whispers before more anything: `WhisperChancePerDay` | `DT_CaseRules` |
| The case never opens | Lower `OpenCaseAt` a little | `DT_CaseRules` |
| Mitch is the only thing that matters | `UndercoverBuy`'s strength, or make his signs plainer | `DT_CaseEvidence`, `DT_HallReactions` |
| The street feels empty | How often he walks | `DT_PatrolRules` |
| The street feels like a siege | The same number, the other way | `DT_PatrolRules` |

Check, test, reimport, play. As in [week 38](weeks-34-38.md#part-3-set-the-numbers).

### Part 4: One tester

One person, one evening, on the full demo's day length. At the end, ask two things: *"What gave you away?"* and *"What would you do differently?"* The second one matters more now. A player with an answer to it wants another go.

**Done when:**

- [ ] Every arrest in ten runs had at least one sign first
- [ ] The three simulated players come out in the right order
- [ ] Your tester can answer the second question
- [ ] It's still 60 frames per second with the officer, two passers-by and a customer on the stairs
- [ ] `docs/status.md` is up to date and everything's merged

**Commits:** `balance: ` and what you changed, `feature: the summary shows where they looked`. Then tick **Weeks 44 to 47** on the [roadmap](../../roadmap.md).

---

[← Weeks 39 to 43](weeks-39-43.md) · [Build weeks](README.md) · [Weeks 48 to 52: after the arrest →](weeks-48-52.md)
