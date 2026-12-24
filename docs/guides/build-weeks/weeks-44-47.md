# Build weeks 44 to 47: the case against you

**By the end of week 47** somebody is writing it all down. What the neighbors, the landlord and the patrol noticed becomes a file. A detective reads it every morning, asks a judge for a warrant, and one day at six there's a knock that doesn't wait. What they find depends on what you did about it.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 39 to 43](weeks-39-43.md) · [Build weeks](README.md) · [Weeks 48 to 52 →](weeks-48-52.md)

---

## Before week 44

- [ ] Weeks 39 to 43 are merged, and you can walk from your bed to Tallow Street
- [ ] You've read [how the case file works, in short](../../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short). Ten minutes, and it's the best explanation there is
- [ ] You know this rule by heart: police here do what a news report says they do, and no more. No tactics, no equipment, no how-to, on screen or in a comment. See [the content rules](../../content-rules.md)

**One thing isn't decided yet, and week 46 says so where it matters.** Nobody has said what happens if you aren't home when they come at six ([week 46](#part-1-ask-claude-for-the-morning)). That one is yours: you're the director. The officer on foot in [week 45](#week-45-the-officer-on-tallow-street) has a design page of his own now, [the deputy on your street](../../design/street-deputy.md).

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
   > While a case is on, HeatSim's WarningEnding does nothing: the case's own warrant replaces it. At the chain, things in sight no longer end the run by themselves: RecordEvidence PlainView, then Arrest, which holds nobody without probable cause and something to charge. For now an arrest shows the caught card from week 38; week 49 replaces that.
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

### Part 3: Signs

There's no meter, so the case has to reach you some other way. On some mornings the model picks a sign, and somebody brings it: a text from Lenny, a note from Doreen, a dark car across the street. [The signs](../../story/caught-story.md#the-signs) has all five, with who and when. Some are false, on purpose, and they use the same words as the true ones.

1. The lines are written. The game doesn't send the events for them yet, so ask Claude:

   > Build week 44 of docs/guides/build-weeks, part 3: the signs. Follow "The signs" in docs/story/caught-story.md and in "The story after an arrest" in Data/Story/README.md. First the row structs for DT_CaughtCast, DT_CaughtScenes and DT_CaughtLines, and let week 29's story player read all three: only rows whose Release is Stage2, and only those whose Build is Smallest.
   >
   > When the case's hour report has a whisper, send Case.Whisper. with its name, and play one scene for it, never all of them: the first in the table that fits, from somebody who's still around, that hasn't played for 28 days. Save the day each one last played. If none is left, nothing comes. Set what their OnlyIf column asks for: Doreen.Friend, Doreen.Cold or Doreen.Stranger, and Case.Has. with each kind of evidence in the file. A text comes within the hour, a note by noon, a knock from Doreen in the evening. Car_Window, Records_Bill and Keen_Thought wait until I look, or until Mitch leaves. If that hasn't happened by bedtime, the next scene that fits comes instead.
   >
   > Nothing on the screen or in a client's log may tell a false sign from a true one. For testing, server only: fa.Whisper with a sign's name sends that one now. Tests, broken once each: one scene and no more, the 28 days across a save and a load, and a player who has no regulars left. Then tell me which row type goes with which table.

2. **Import the three tables** from the repository's `Data/Story` into `Content/FeloniousActivity/Data`: `DT_CaughtCast`, `DT_CaughtScenes` and `DT_CaughtLines`. **Reimport `DT_StoryTags`**, or the new events have no names.
3. **The same car twice is a thing you see.** Drag in one more `BP_StreetCar` from week 36 and name it `Car_Dark`. Make its coat nearly black: plain, with no white on it, so nobody takes it for the patrol car. Give it a space you can see from the window. `Car_A`'s is a good one (move `Car_A` along to X `1160`). Ask Claude to show `Car_Dark` for two nights running when that sign comes, for every player and whether or not anybody looks, and to hide it the rest of the time.
4. **The line on the power bill** (`Records_Bill`) needs a bill you can pick up and read. If there isn't one in your room, that scene is passed over and Mr. Pruitt texts you instead. Nothing's lost.

### Part 4: Test it

1. Play four in-game days badly: closet open, no curtains, late customers. Then `fa.Case`. Read it aloud. Every line should be something you remember doing.
2. Play four days well. There's nothing in it, or nothing that lasts.
3. `fa.CaseReview` a few mornings in a row and note which signs arrive.
4. `fa.Whisper AskingAround`, three times over a few days. Three different people, one at a time. `fa.Whisper SameCarTwice`: after dark, look out of the window. Look again the next night.
5. Do the same in a run with no case at all. Could you tell? You shouldn't be able to.
6. Save, load, `fa.Case`: the same file. Nobody who has already told you something tells you again.
7. **Two players:** the client's window has no case in its readout and `fa.Case` does nothing there. In a two-player game each player has their own file.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| `fa.Case` says the case file is off | The preset's `CaseRules` is `None`. You're still on `VersionTwo`, or an old run: a run keeps its first preset |
| Heat goes up and the file stays empty | Skip an hour. The case reads heat once an hour, and only new heat |
| Everything has strength 0 | Heat events need a row in `DT_CaseFeeds`. Two of them say `None` on purpose |
| Two endings at once | `WarningEnding` still runs. Tell Claude |
| `fa.Whisper` does nothing | Every scene of that sign has played in the last 28 days, which is how it should be. In a new run it means `DT_StoryTags` wasn't reimported |
| Four people tell you the same thing in one morning | The story player starts every scene that fits. It has to stop after the first |

**Done when:**

- [ ] Every item in the file is something that happened in the room
- [ ] Ten complaints about smell never add up to a warrant
- [ ] Going quiet makes a case go cold in a week or two, unless you sold to Mitch
- [ ] A sign makes you look out of the window, and you can't tell a false one from a true one
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: what people notice becomes a case file`, `feature: signs that somebody's asking about you`.

---

## Week 45: The officer on Tallow Street

*Ideas #47 and #111.*

**Goal:** a deputy walks the route from week 43. He sees what a person would see from there: a light in a window, somebody with a bag. If there's reason to, he follows you. You can walk on, or stand in the dark until he's gone.

**Before you start:** week 44 is merged. Branch `mcp/officer`.

### The simplest rules that fit

The whole design is in [the deputy on your street](../../design/street-deputy.md), with a number for everything `DT_PatrolRules` needs. Where that page and this week differ, the page is right. These are the rules in short, and they use only what the case file already understands:

| When the case is | He |
| --- | --- |
| **Below suspicion** (or there's no case) | Walks his route. Says good evening. Looks up at 4B when a light shows, and writes |
| **At reasonable suspicion** | Follows you for a while if he sees you, twenty steps behind. Stops you once a night at most: *What's in the bag?* |
| **At probable cause** | Stops you, and it's an arrest if there's something to charge you with |

- **He sees with eyes.** Nearer than about 15 m, in front of him, with nothing in between, and not when you're standing in one of the three dark places.
- **What's in your hands counts.** Empty hands never do.
- **You can always walk away before he reaches you.** There's no chase, no fight and no gun in this stage. If you run, he writes it down.

### Part 1: Ask Claude for his eyes and his table

1. Paste:

   > Build week 45 of docs/guides/build-weeks. A new table DT_PatrolRules in Data/Law with one row, Stage2: how far he sees in light and in the dark, the angle, how long he follows, how close, stops per night, the hours he walks and how the chance of a night with him on it grows with the case line. Put the rules table from the guide in the code's comments, and test them in plain C++.
   >
   > Server only, a Can See node: distance, angle, a trace to the head and to the hands, and whether the target stands in a BP_DarkSpot. It looks four times a second, never every frame, and only while a player is outside.
   >
   > BP_Officer in Heat, a child of BP_HallPerson with its own tree, and tasks for it: Walk Route (BP_PatrolRoute, with its waits, round and round: it never finishes), then Look Up At 4B, Follow, Stop And Talk and Give Up, which each finish when they're done. Follow finishes when he has caught up. He sends his own tree events when what he sees changes: Patrol.Sees.Player, Patrol.Lost.Player, Patrol.Sees.Light. Each time Walk Route starts, he sends again what he sees right then, so nothing is lost while he was looking up. The light he writes down is the LightLeakHour heat that's counted already: he makes it visible, he never adds it twice. A bag in hand at a stop is RecordEvidence PlainView. At probable cause the stop calls Arrest, which holds nobody it can't charge, so then he says good night. Then tell me what's left, and leave the tree to me.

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

   > Build week 46 of docs/guides/build-weeks. When the case's hour report says bServeWarrant with a Search of 4B, plan it for that hour, 6 a.m. It wakes a sleeping player, and it waits for a customer to leave as the knock does. Follow "The morning they come" in docs/story/caught-story.md: the lines are written. Send Case.Search.Started, and never Heat.Raid.Started. It plays Raid_Morning the first time in a run (Case.Searched.Never) and the shorter Raid_MorningAgain after that (Case.Searched.Before). The door opens after the first answer, whichever it is, or by itself if nobody gives one, chain or not, and four deputies come in: Coombs, the one from the street, and two others.
   >
   > The search is played, not explained. Each player is asked to the hallway and can stand there or sit on the stairs and watch through the open door. The officers walk between hiding spots, stand at each for its SearchSeconds, and open it. The order and what's missed come from the server, with a seed saved when the warrant's served so a reload can't roll again: everything lying about first, then spots by Obviousness from DT_HidingSpots, then the floorboard through StashSim's Search. Write that resolver in plain C++ as M4 describes FSearchResolver, for the warrant only, with its two tests. Nothing about how to hide or search better goes in a comment.
   >
   > Fill FSearch from what was really found, call ResolveSearch, and return what it says. What's found is gone from the room, item by item, as they carry it out. An empty search cuts the case, sends Case.Search.Empty, which plays Search_Nothing and what Doreen makes of it, and they leave. When it's an Arrest warrant instead, nobody searches: the Arrest_Warrant scene is the whole morning, and then Arrest.
   >
   > Leave Deputy_Raid alone: it's the demo's evening raid, and VersionTwo still ends with it. One thing isn't decided: what happens if nobody's home at six. Don't choose. Give me two or three ways it could go and how each would feel, and wait for my answer. Then tell me what's left.

2. **Not home at six?** You've been able to be out on Tallow Street since week 40, so it will happen. The design doesn't say yet, and this page won't guess. Read Claude's suggestions, sleep on it, and pick one. Until then, be home when you test.
3. If it's too much for one sitting: *"First the morning and an empty search. Then what's found."*

### Part 2: Your parts

1. **The knock.** Not the knock you know. Many hands at once, one long roll. Ask Claude to make it, like the police knock from week 37. The door shakes at strength 3 from the first second. Then a voice.
2. **The light.** It's six in the morning and gray. The hallway's tubes are on, and through the window, blue and red on the ceiling, turning slowly, one color fading into the other over two seconds. Make it from what you have: a Blueprint `BP_RaidLight` with `Sweep` and its **Timeline** copied from [week 36's car](weeks-34-38.md#part-1-the-patrol-car), the Timeline set to **Loop**, placed on the street below your window. Ask Claude to switch it on for every player when the search starts, and off when they leave. [Never a flash.](../../demo/settings-and-accessibility.md#motion-and-flashing)
3. **The paper.** The first deputy hands you a sheet: `BP_Note` with a `Look` of its own. The address, the date, what they may look for, and a judge's signature. Ask Claude to fill it from the ruling. A player who reads it can later say *"the smell got me the warrant"*. It's worth more than any effect.
4. **Doreen opens her door on the chain.** She always does. If they find nothing she has something to say about it afterwards, at her door or on a note, and that's written too.
5. **What goes out.** Things leave in clear bags and plain boxes: `SM_CardboardBox`. The plant goes last, whole, in somebody's arms, past every door on the floor. It should be a little sad and a little funny.
6. **The room afterwards.** The [design](../../design/after-the-arrest.md#the-calendar) says how it looks: drawers out, the closet empty, one boot print on the mail, and one seed under the radiator, because every raid misses something. Ask Claude for a second set of positions for the loose props, `After A Search`, and lay them out yourself in the editor. This is the picture people will remember, so spend an evening on it.

### Part 3: Test it

1. `fa.CaseAdd UndercoverBuy 2`, `fa.HeatEvent LandlordSmellsGrow 2`, `fa.CaseReview`, `fa.Case`. The judge has signed a search warrant, for tomorrow at six. Sleep.
2. **Six o'clock.** Everything on the table. They find it all.
3. **Again, with everything under a well-made board** and the plant harvested. They might miss it. Load the same save and do nothing different: the same result. It's the seed.
4. **An empty room.** They look, they write *nothing*, you sign next to it, and they leave. Every drawer stays open. `fa.Case`: about 60 before, about 42 after, and the detective waits days before asking again.
5. **The judge says no.** `fa.CaseAdd UndercoverBuy 3` in a new run, and two days. No to the search: strong enough, but from one source. Yes to an arrest, so this time they come for you and leave the drawers alone.
6. **A second search in the same run.** Coombs knows you by now: the words at the door are other ones, and fewer.
7. **How long is it?** Under two minutes from the knock to the end. A player who has seen it can hold E to skip ahead, and never the first time.
8. **Two players:** both are asked out to the hallway. Both see the same things carried past. If one's at the bus stop, they see the cars come first. Try to go in: a deputy at the door says no, nicely.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Four people stuck in the doorway | One at a time: ask Claude to let each in when the last is a meter clear |
| They walk past the board every time | Look at its concealment: a perfect board is missed most of the time, and that's what it's for |
| Money's missing that nobody found | Print FSearch before ResolveSearch. The room and the report must say the same |
| No warrant, however bad the case is | `fa.Case` prints the reason. *TooWeak*, *NotCorroborated* and *Stale* are three different games |
| The evening raid's words, at six in the morning | `Heat.Raid.Started` was sent. On this preset it's `Case.Search.Started` |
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
| Arrests come out of nowhere | More signs before more anything: `WhisperChancePerDay` | `DT_CaseRules` |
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
