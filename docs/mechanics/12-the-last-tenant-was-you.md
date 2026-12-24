# M12. The last tenant was you

**Picked by the director on 23 December 2026.** This page is the design. Nothing here is built, nothing here changes version one, and it waits for demo version 6. The lines in it are drafts: once the story tables hold them, the tables win.

**In one line:** when a run ends with you leaving 4B, the room keeps a few facts about you, and your next run moves into the same room: your note is under the floorboard, your eviction notice is taped inside the closet, and the building talks about "the last one".

| | |
| --- | --- |
| **Fits** | Version 6, "Ready to share", in stage 4. It needs the endings (version 6), the loose floorboard (version 2) and the player's own file from the [achievements plan](../design/achievements.md#how-it-gets-built) (version 6) |
| **Builds on** | #307 the hidden secret, R.'s note under the floorboard. #304 the endings and #278 the closing scene. The line Ash already leaves "for whoever's next" in the evicted and moving-up endings. 716 in the 500-idea list (start over with your last character still in the world) is the big version of this, and 401 (a demo save that carries into the full game) is where it could go later |
| **New here** | "Whoever's next" turns out to be you. A short list of past tenants that outlives a run, a choice of what to write before you go, and people and things in the room that read the list |
| **Size** | About 1 week for evictions. 2 to 3 more days for the caught and moving-up endings. It makes version 6 about 7 weeks instead of 6 |

The story already has every piece but one. R. lived in 4B before Ash and left a note. Mr. Pruitt says "you lasted longer than the last one." When Ash is evicted, Ash kneels by the loose board and leaves a line for whoever's next. The missing piece is that nobody is ever next. This makes somebody next, and it's you.

## The player fantasy

*I've been here before, and the room knows it.*

You lose a run, and losing leaves a mark you made yourself. On the next run you find it, and it's the most useful advice in the game, because it's about the mistake you really made. The second run starts with a small private joke between you and the room. Ash never gets the joke. You do.

For a new player this softens the first failure: the game says "Try again?" and then proves that the last try counted for something.

## How it plays

**Run one.** It's the morning of day 11. The notice on the door says RENT OWED: $185, and Mr. Pruitt wants the keys. There are four sealed bags on the shelf that nobody bought. Before you go, Ash kneels by the loose board and you pick what to leave:

- *(Write: Sell the bag)*
- *(Write: Rent comes first)*
- *(Leave nothing)*

The card says EVICTED. Among its numbers is one new line: *You left a note under the floorboard, for whoever's next.*

**Run two.** The same room, and a new day 1.

- The note on the fridge has a P.S.: "THE LAST 4B LASTED 11 DAYS. I DON'T READ ANYTHING INTO THAT. YOU SHOULD. -MGMT"
- Plumber's welcome has one more text: "you're not my first student in that room. the last one dropped out on day 11"
- On day 3 Doreen brings banana bread, and on her way out she adds: "The last one was gone in 11 days, dear. I'd only just learned the footsteps."
- Inside the closet door there are two notices now. The newer one says RENT OWED: $185.
- When you lift the loose board, R.'s note is there. Under it, in another hand: "I had bags on the shelf and no rent. Sell the bag. - 4B". Ash thinks: "Same slant as mine. Same pen pressure. I've decided that's a coincidence."

**Run three**, after a run that ended with deputies: there is no new line on the paper, because nobody gets time to write one. Doreen has something to say about it, and there's a strip of cut evidence tape on the closet frame.

### The core loop

1. **Play a run** as always.
2. **The run ends with you leaving:** evicted, caught, or moving up.
3. **Leave a line**, if the ending gives you the time: one of two true things about this run, or nothing.
4. **The room keeps a few facts** about you. Nothing you could spend.
5. **Start again.** The new run reads those facts once.
6. **Find yourself:** on the fridge, on the phone, at the door, in the closet, under the board. Each shows once.
7. **Do better**, and leave a better line. The paper keeps the newest three.

## The rules

**The tenant list.** The game keeps a short list of who left 4B, newest first. R. is always underneath it and is never on it: R. is written, the list is played.

**Leaving adds a line. Staying doesn't.**

| Ending | On the list? | What the room keeps |
| --- | --- | --- |
| Evicted | Yes | Days you lasted, rent owed, whether Plumber was still owed, your product's name, the lesson you chose |
| Caught | Yes | Days you lasted, the biggest cause of heat, whether Plumber was still owed, your product's name. No lesson: there's no time to write one |
| Moved up | Yes | Days you lasted, your product's name, and the answer to R. that the ending already writes, if you found R.'s note |
| Stayed | No | Nothing. Nobody moved out, so the last tenant is still whoever left before |
| A run you never finished | No | Nothing |

**What a line never holds.** No cash, product, gear, skill, trust or heat. Nothing you can spend, sell or use crosses from one run to the next, so every run's first week is the same test it is today. The only thing that crosses is words.

**The lesson.** In the evicted ending, Ash kneels by the loose board, as today. Today Ash always writes the same line. With this, the game goes down the lessons in the table's order, offers the first two that are true of this run, and adds *(Leave nothing)*. Three buttons, like any other choice. Nothing is typed.

| Lesson | Offered when | On the button | What the paper says (draft) |
| --- | --- | --- | --- |
| `PayHimFirst` | Plumber is still owed (`Debt.Unpaid`) | *(Write: Pay Plumber first)* | Pay Plumber before he asks twice. - 4B |
| `WeighItRight` | A regular stopped texting (`Customer.Anyone.Left`) | *(Write: They weigh it at home)* | They weigh it when they get home. All of them. - 4B |
| `SellTheBag` | Sealed bags or loose product were left over | *(Write: Sell the bag)* | I had bags on the shelf and no rent. Sell the bag. - 4B |
| `WaterIt` | A plant died this run | *(Write: Water the plant)* | It's one plant. Water it. - 4B |
| `RentFirst` | Always | *(Write: Rent comes first)* | Rent comes first. Every week. - 4B |
| `ReadBoth` | Moved up, and R.'s note was found. Written without asking, as the ending does today | none | R. - You were right about the spot. It's empty again. Whoever's next: read both of these. - 4B |

`RentFirst` and `ReadBoth` are the two lines the endings already have. `RentFirst` is last on purpose: it's what you're offered when nothing more exact is true.

**The next run reads the list once,** when it's created, and keeps its own copy. From that copy the game answers questions a scene can ask with `OnlyIf`, and fills three words in braces.

| A scene can ask | True when |
| --- | --- |
| `Tenant.Before.Any`, `Tenant.Before.None` | The list holds somebody, or nobody |
| `Tenant.Before.Many` | It holds `ManyTenants` lines or more |
| `Tenant.Last.Evicted`, `Tenant.Last.Caught`, `Tenant.Last.MovedUp` | That's how the newest line ended |
| `Tenant.Last.OwedPlumber` | The last tenant left with the debt unpaid |
| `Tenant.Last.NamedProduct` | The last tenant named a product of their own |
| `Tenant.Last.SeenBy.` plus a `NoticedBy` word of `DT_HeatEvents`, such as `Tenant.Last.SeenBy.Neighbor` | The last tenant was caught, and that is who noticed the biggest cause |
| `Tenant.Outlasted`, `Tenant.NotOutlasted` | This run has lasted longer than the last tenant did, or it hasn't. A first tenant has outlasted R. |
| `Tenant.Lesson.Any`, and `Tenant.Lesson.` plus a lesson's row name | That lesson is one of the newest `MaxLessonsShown` on the paper |

A scene's `OnlyIf` holds one question and can't say "not". So where one line takes another's place, both sides get a question, the way `Feature.Front` and `Feature.ShortEnding` work today.

| Word | Meaning |
| --- | --- |
| `{LastTenantDays}` | How many days the last tenant lasted |
| `{LastTenantOwed}` | The rent they owed, with fees: the `{RentOwed}` of their notice |
| `{LastTenantProduct}` | The name they gave their product |

**What the next run shows after an eviction.** Each plays once in a run.

| Where, and who | Only if | Draft |
| --- | --- | --- |
| The note on the fridge, under Mr. Pruitt's welcome | `Tenant.Last.Evicted` | P.S. THE LAST 4B LASTED {LastTenantDays} DAYS. I DON'T READ ANYTHING INTO THAT. YOU SHOULD. -MGMT |
| The phone, Plumber, after "class is in session" | `Tenant.Last.Evicted` | you're not my first student in that room. the last one dropped out on day {LastTenantDays} |
| The phone, Plumber, right after | `Tenant.Last.OwedPlumber` | left owing me, too. that's theirs, not yours. the room's on thin ice though |
| The door, Doreen, as her first visit ends | `Tenant.Last.Evicted` | The last one was gone in {LastTenantDays} days, dear. I'd only just learned the footsteps. |
| Inside the closet door, a second notice to look at | `Tenant.Last.Evicted` | Two notices taped up now. The newer one says RENT OWED: {LastTenantOwed}. Somebody lost this room over {LastTenantOwed}. |
| The same notice, on moving day | `Tenant.Last.Evicted` | Two notices. Neither one is mine. I'm leaving them both up. |
| Under the floorboard, the paper, after R.'s note | `Tenant.Lesson.` plus the row | The lesson's own line, three at most |
| Under the floorboard, Ash's thought, after the paper | `Tenant.Lesson.Any` | Same slant as mine. Same pen pressure. I've decided that's a coincidence. |
| The phone, Lenny, after his first bag from you | `Tenant.Last.NamedProduct` | P.S. The last one in 4B sold something called {LastTenantProduct}. I am not comparing. I am only saying. - Lenny |
| The door at an eviction, Mr. Pruitt, in place of "you lasted longer than the last one" | `Tenant.NotOutlasted` | For what it's worth, the last one lasted longer. I don't keep score. I keep keys. |
| The evicted card, with its numbers | A lesson was left | You left a note under the floorboard, for whoever's next. |

**What it shows after the other two endings.** These come second, if there's time.

| Where, and who | Only if | Draft |
| --- | --- | --- |
| The note on the fridge | `Tenant.Last.Caught` | P.S. THE LAST 4B LEFT WITH THE COUNTY. I HAD TO SIGN FOR THAT. DON'T MAKE ME SIGN AGAIN. -MGMT |
| The note on the fridge | `Tenant.Last.MovedUp` | P.S. THE LAST 4B LEFT ON PURPOSE. IT CAN BE DONE. -MGMT |
| The phone, Plumber | `Tenant.Last.Caught` | you're not my first student in that room. the last one got a visit. we don't say from who |
| The phone, Plumber | `Tenant.Last.MovedUp` | the last student in that room graduated. no pressure |
| The door, Doreen | `Tenant.Last.Caught` | The last one left with a deputy, dear. I wasn't asked. I'd have had notes. |
| The door, Doreen, right after | `Tenant.Last.SeenBy.Neighbor` | I'd mentioned the smell, to be fair. To everyone. |
| The door, Doreen, right after | `Tenant.Last.SeenBy.Police` | They knew before I did. That's never happened in this building. |
| The door, Doreen | `Tenant.Last.MovedUp` | The last one left with boxes and a smile, dear. I didn't trust it. |
| The closet frame, cut evidence tape to look at | `Tenant.Last.Caught` | Evidence tape, cut through. Somebody's lease ended early. |
| The same tape, on moving day | `Tenant.Last.Caught` | The tape stays. It was here first. |
| The door, Deputy Coombs, the first time he knocks and you answer | `Tenant.Last.Caught` | We've been to this door before, 4B. |

**Lines that are already there.** A few lines talk about a last tenant today. They were written about R., and with a list some of them are about you.

| Line today | With a list |
| --- | --- |
| "The last tenant left an eviction notice taped inside the door. Nice touch." and the notice with TELL PLUMBER crossed out | Stay. That notice is R.'s, and yours goes beside it |
| Mr. Pruitt at the first rent: "The last tenant in there never used the chain." | Stays. He never says who he means |
| Mr. Pruitt at an eviction: "you lasted longer than the last one." | Has to be true now, so it plays only with `Tenant.Outlasted`, and the line in the table above takes its place otherwise |
| "Where did the last one go?" "Same place everybody goes. Somewhere cheaper." | Stays |

**Three rules for whoever writes the lines.**

- **Nobody says who the last tenant was.** The building says "the last one" and "4B". No line here uses `{PlayerName}`, and the story check can refuse one that does.
- **Only the building remembers.** Mr. Pruitt, Doreen, Plumber, the regulars, Deputy Coombs and the room itself. Mom, Kai as a friend and anybody else from Ash's own life never mention a past tenant, so the story stays whole.
- **Dry, never mocking.** A player who has been evicted three times should feel teased by the building, not told off by the game.

**A first tenant's run plays as it does today, up to its ending.** With an empty list nothing above shows. The only new things a first run meets are at its end: the choice at the floorboard and the line on the card.

## Inputs and outputs

**What goes in**

| From | What |
| --- | --- |
| The player | One choice at the floorboard as the run ends. Later: lifting the board, looking at the closet door, reading the fridge note, all of which exist already. One button in Settings, **Forget past tenants** |
| The endings | Which ending, the moment its card comes up |
| The clock | The days lasted, `{DaysSurvived}` |
| The rent and the debt | `{RentOwed}`, and `Debt.Unpaid` |
| Heat | The biggest cause of heat, by its `DT_HeatEvents` row name, for a run that ends caught |
| The product | The name the player gave it (#229) |
| The stash and the plant | Whether product was left over, and whether a plant died. Two new questions, for two of the lessons |

**What comes out**

| To | What |
| --- | --- |
| The player | The lines in the tables above |
| Story scenes and single lines | The `Tenant.` questions and the three words in braces |
| The shared event list | `Tenant.Left` when a line is written, and `Story.Tenant.NoteFound` the first time a lesson is read in a later run |
| The tally and the achievements | How the last run ended, kept with the player. *Second Lease* ("Lose the place, start over, and pay the first rent on time") can't be earned without it |

It does nothing every hour or every day. It acts twice: when a run is created, and when a run's card comes up.

## Data it needs

Nothing is added to a table by this page. When it's built:

| Table | What | Meaning |
| --- | --- | --- |
| `Core/DT_TenantRules.csv` (new, one row, `Demo`, Version 6) | `MaxTenantsKept` 5, `MaxLessonsOffered` 2, `MaxLessonsShown` 3, `ManyTenants` 3 | How long the list is, how many lessons the floorboard offers and the paper shows, and when the building starts to say "this room goes through people" |
| `DT_GameRules` | A new `TenantRules` column | Names the rules row. `None` switches all of this off, as for money, the case file and the crew. `VersionOne` says `None`, `FullDemo` says `Demo`, and `FullGame` says `None` until question R6 is answered |
| `Story/DT_TenantLessons.csv` (new) | `Name`, `Version`, `Ending`, `OnlyIf`, `ShownIf` | One row per lesson, in the order they're offered. `ShownIf` keeps a lesson that names Plumber out of a demo that has no Plumber |
| `DT_Barks` | `Lesson_` plus the row | What the paper says. One line, used twice: written in one run, read in the next |
| `UI/DT_ScreenText` | `LessonChoice_` plus the row, `LessonChoice_Nothing`, and `EndCard_NoteLeft` | The words on the buttons, 40 characters at most like every choice, and the card's line |
| `DT_StoryScenes` | The scenes in the tables above, each with its `OnlyIf` | They sit beside the scenes they follow, so they play in order |
| `DT_Characters` | A new row, `Tenant4B`, shown as *4B* | The hand on the paper that isn't R.'s. R. keeps `PreviousTenant` |
| `Tokens.csv` | `LastTenantDays`, `LastTenantOwed`, `LastTenantProduct` | Where each word in braces gets its value |
| `Progression/DT_TrackedStats` | `NoteLeft`, a flag | So the card can show its line the way it shows every other number |
| `UI/DT_Settings` | One row, **Forget past tenants** | A button that asks first. The table has sliders, switches, choices and pages today, so this is its first button |

**One thing is new for the story system.** A row's buttons are fixed today. The floorboard's buttons come from a table, so that choice is a small screen of its own and not a scene row.

**The story check** gets five small rules:

1. Every lesson has its line and its button.
2. Every ending either adds a line to the list or is `Stayed`.
3. No line in a scene that asks a `Tenant.` question uses `{PlayerName}`.
4. A word in braces from the last tenant is only used where that tenant has it: `{LastTenantOwed}` only with `Tenant.Last.Evicted`, `{LastTenantProduct}` only with `Tenant.Last.NamedProduct`.
5. Where one line takes another's place, exactly one of the two can play.

## Failure states

| What goes wrong | What the game does |
| --- | --- |
| There is no list yet: a first run, or a new PC | The room is a first tenant's. Only R.'s note |
| The player's own file can't be read, is damaged, or was made by a newer game | The new run starts as a first tenant, and nothing is written over the file, the same rule as for [any save](../../Plugins/FeloniousSim/Saving.md#saves-must-never-break). The run still plays |
| The game closes while the ending plays | On the next start the ending plays again from the run's save. A line is filed under its run, so writing it twice leaves one line |
| A run is deleted or never finished | It leaves nothing |
| Three save slots, and another slot's run ends while this one is going | Nothing changes for this run: it kept its own copy when it started. "The last tenant" is whoever left most recently, from any slot, when a run is created |
| A lesson, an ending or a cause of heat is renamed or removed in a later version | That part of the line is dropped when the list loads, and the rest stays, like a memory the game no longer knows |
| A lesson names somebody this demo doesn't have, such as Plumber in a demo without versions 3 to 5 | It isn't offered and isn't shown (`ShownIf`). Plumber's own lines aren't in that demo either |
| The list is full | The oldest line goes. The paper shows the newest three lessons |
| The player leaves nothing | No lesson on the paper and no line on the card. The rest still shows |
| The player never lifts the board on the next run | They still get the fridge, the phone, Doreen and the closet. The floorboard stays a secret |
| Somebody else plays on the same PC: a friend, a tester, a stream | **Forget past tenants** in Settings empties the list. Deleting the save folder before a tester sits down, which the [playtest kit](../playtest/README.md) already asks for, empties it too |
| The last tenant's product name is something you wouldn't show a stranger | It's only ever shown on the PC it was typed on, and **Forget past tenants** removes it |
| The same line every time | Every scene here plays once in a run, and from `ManyTenants` on Doreen and Mr. Pruitt can have a second version. Add those only if testers start again that often |
| Version one, or any preset with `TenantRules` `None` | All of it is off, and version one's plain eviction screen stays as it is |
| Co-op | Only the host's list is read and written, on the server. Guests see the same notes the host does, and their own lists don't change |

## In the demo and debug room

The demo's room, `L_Studio`, is also the debug room: everything new has to be reachable and inspectable there, through `fa.` console commands that work only on the server and are left out of builds for players. [The debug room](../guides/debug-room.md) has the rule, the first six commands and how to add one. Everything in this mechanic is in that one room already: the fridge, the phone, the front door, the closet and the loose board.

| Command | What it does | Example |
| --- | --- | --- |
| `fa.Tenants` | Prints the list this run started with, and the list in the player's own file | `fa.Tenants` |
| `fa.TenantAdd` | Puts a made-up last tenant on top of this run's copy: an ending, days, dollars owed and a lesson. Every scene here can then play again | `fa.TenantAdd Evicted 11 185 SellTheBag` |
| `fa.TenantsClear` | Empties this run's copy, so the room is a first tenant's | `fa.TenantsClear` |
| `fa.TenantsForget` | Empties the list in the player's own file, like the button in Settings | `fa.TenantsForget` |

- **`fa.Look` gets one line:** "Tenants before you: 2. Last: evicted on day 11, $185 owed, left SellTheBag."
- **Made-up tenants stay in the run.** `fa.TenantAdd` never touches the player's own file, so testing can't leave a tenant behind that nobody played.
- **To see a real one:** start a new run, type `fa.Cash 0`, then `fa.SkipHours 240`, which is the morning of day 11. Hand over the keys, pick a lesson, start again.

## Save and load

Two places, and they do different jobs.

**The player's own file** holds the list. The [achievements plan](../design/achievements.md#how-it-gets-built) already wants this file in version 6, next to the saves and not inside one, for totals over all runs. The tenant list is one more thing in it.

- **One line per run that left,** at most `MaxTenantsKept`: which run it was, the ending, the days, the rent owed in whole cents, whether Plumber was owed, the biggest cause of heat, the lesson, and the product's name. Rows of tables are saved by name, never by position.
- **Written once, when the ending's card comes up,** and before the run's save is deleted. Every ending has exactly one card, and the story check already makes sure of it.
- **Filed under its run.** The file and the run's save are two files, so one crash-safe action can't cover both. Writing the same run again replaces its line. Run info saves the run's seed today. If two runs can share a seed, the run needs one more number of its own.
- **It belongs to the player,** like the settings: it survives a new run, and all three slots share it.

**The run's save** holds the copy the run started with, in a small section of its own. [Adding something to the save](../../Plugins/FeloniousSim/Saving.md#adding-something-to-the-save) has the steps, and the next free section number goes in its table.

- **Written once, when the run is created.** After that, nothing in the player's own file can change this run. Closing and opening the game gives the same room.
- **A first tenant writes nothing,** so version one's save stays the same to the byte.
- **Which notes were read** is kept where the story keeps the scenes that have played. `Story.Secret.Found` already needs that.
- **The checks that keep saves whole apply:** the new values go on the saved list, every one is changed and read back, and a run played straight through has to end the same as one that was closed and opened all along ([nothing may be missing from the save](../../Plugins/FeloniousSim/Saving.md#nothing-may-be-missing-from-the-save)).
- **The session log** starts with a copy of the save, so the tenant copy rides along and playing the log again starts in the same room.

## How it connects

| System | The link |
| --- | --- |
| [The endings](../../Data/Story/README.md#how-the-endings-play) (version 6) | Three of the four add a line. The evicted ending's floorboard moment becomes a choice. The card gets one line |
| [The loose floorboard](../../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short) (version 2) | Lifting it sends `Room.Floorboard.Opened`, which already starts R.'s note. The lessons start on the same event and play after it |
| The story tables | About 25 new lines and six buttons. One new thing: buttons that come from a table |
| Selling and rent | Reads the days, the rent owed, the debt and the product's name. Changes none of them |
| [Heat](../../Plugins/FeloniousSim/README.md#how-heat-works-in-short) (version 2) | Reads the biggest cause when a run ends caught. Adds no heat, ever |
| [Achievements](../design/achievements.md) | Shares the player's own file, and gives *Second Lease* how the last run ended. *The Last Tenant* stays what it is: finding R.'s note. A second secret one for finding your own note is the achievements page's call, and `Story.Tenant.NoteFound` is its event |
| [Settings](../demo/settings-and-accessibility.md) | One button, **Forget past tenants** |
| Save slots (#95) and difficulty (#218) | All slots and all difficulty levels share the one list |
| [Playtests](../playtest/README.md) | A fun check or a stranger's first session has to be a first tenant's. The fresh save it already asks for does that |
| [Translation](../translation/README.md) | Every line is a row, so every line can be translated. The product's name is the player's own text and is shown as typed |
| [Co-op](../multiplayer.md) | The host's room, the host's list |
| M3, the grapevine | Doreen's notebook is about this run. Her line about the last one is the page before yours |
| M7, regulars keep a diary | No trust crosses over. Lenny may remember a name on a bag and nothing else |
| [After the arrest](../design/after-the-arrest.md) (stage 2) | The tenant Mr. Pruitt puts in 4B while you're locked up is somebody else, and isn't on the list |
| The full game | Not designed here. A new run there [keeps nothing](../design/progression.md#getting-caught-feeds-the-climb) today, and this would be its one exception. The full game could also read the demo's list, so your demo run is the last tenant of your first full run. Decide both in stage 4 |

## Build it small

1. **The list, in plain C++.** Add a line, keep the newest five, make a run's copy, answer the `Tenant.` questions. Tested without Unreal. About a day.
2. **Save it.** The list in the player's own file and the copy in the run's save, with the save tests. About a day.
3. **Join it to the endings and to a new run:** the floorboard's three buttons, the two new questions for the lessons, and the four debug commands. About two days.
4. **The eviction lines:** 14 lines, six buttons, and the story check's five rules. One to two days.
5. **Later, if there's time:** the 11 lines for the caught and moving-up endings. Two to three days.

## Done when

- **In the tests:** a scripted run is evicted on day 11 owing $185 and leaves `SellTheBag`. The next run answers yes to `Tenant.Last.Evicted` and `Tenant.Lesson.SellTheBag`, and its three words in braces come out as 11, $185 and the product's name. Closing and opening the game anywhere in between changes nothing. Playing the ending twice leaves one line. Six evictions leave five.
- **A first tenant's run is untouched:** a version 6 run with an empty list plays event for event as it did before this existed, up to its ending.
- **In the debug room:** `fa.TenantAdd Evicted 11 185 SellTheBag`, then lift the board. R.'s note, then yours. `fa.Look` shows the list.
- **With people:** of three testers who lose a run and start again, at least two say something about the note or the notice without being asked.

## Risks

- **It only pays off if they start again.** That's why the evicted card gets its line. If testers still stop there, the line isn't doing its job, and that's a tuning note for the card and not for this.
- **The secret gets less secret.** The floorboard is #307's hidden spot. Only somebody who has already knelt there in an ending is told about it, so a first tenant still has to find it.
- **Writing load.** About 25 lines in seven voices. The eviction cut is 14 of them.
- **It reads as a time loop.** It shouldn't. The three rules for the lines keep it a wink.
- **Version 6 gets a week longer.** Stage 4 has about 52 weeks and 43.5 planned in [the roadmap count](../proposals/roadmap-order.md), so the week is there. That count is from before [the grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) was decided, and the dates will be counted again when the cut is planned. Version 6 is also the last thing before strangers play, and the caught and moving-up lines are the part to drop first.

## Decisions for the director

**All six are open as of 23 December 2026.** Each has a recommended answer, and the page is written for that answer. None of them has to be answered before version 6 is being built.

| | Question | Recommended |
| --- | --- | --- |
| R1 | Should anything you can spend cross over, such as cash left under the board? | No. It would make the second run's first rent easier than the first run's, and the first rent is the game's first test |
| R2 | Pick a line, or type your own? | Pick. Typed text can't be translated, and the lines on offer are about what really went wrong |
| R3 | Which endings leave a mark? | Evicted first. Caught and moved up when there are two or three days to spare. Stayed never |
| R4 | Does the evicted card say a note was left? | Yes, one line, only when one was |
| R5 | Does Ash notice the handwriting? | Once, as a joke, and nobody ever explains it |
| R6 | Does the list follow the player into the full game? | Decide in stage 4. Nothing has to be built differently now |

**Content rules:** the notes are about rent, weight and watering inside the game, never real-world advice (rule 10). Nothing crosses between runs that could be used, and nothing about using product (rule 3). The paper is signed "4B", so no name, real or typed, ends up on it, and the people who talk about the last tenant are the fictional adults already in the building (rules 5 and 6).
