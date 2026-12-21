# Story data

Every line of dialogue in the one-room demo, as CSV files that Unreal imports as data tables. The story itself, the cast and the endings are explained in [the demo story](../../docs/story/demo-story.md), and every line can be read like a script in [the demo script](../../docs/story/demo-script.md).

| File | What it holds | Imported as |
| --- | --- | --- |
| `DT_Characters.csv` | Everyone who speaks: name, how the phone shows them, age, voice notes | Data table |
| `DT_StoryScenes.csv` | Scripted conversations that play once: texts, voicemails, door talks, notes, endings | Data table |
| `DT_Barks.csv` | Single lines the game picks from when something comes up: an order text, a light bag, a haggle | Data table |
| `DT_StoryTags.csv` | Every event name the dialogue uses, made by the build script | Data table of Gameplay Tags |
| `Tokens.csv` | The words in braces, such as `{Rent}`, and where the game gets each value | Not imported: a reference |

## Changing a line

1. Open the CSV in a spreadsheet (LibreOffice Calc works) or a text editor, or ask Claude: *"Make Lenny's knock line funnier."*
2. Change the text in the **Line** column. Keep row names the same, because other rows point at them.
3. Run `python3 Tools/story.py build`. It checks every table and rewrites the script and the tag table. If something is wrong, it says which row and why.
4. In Unreal, right-click the data table and choose **Reimport**.

GitHub runs `python3 Tools/story.py check` on every push, so a broken link or a missing token can't slip in.

Customers also have a row in `Data/Economy/DT_Customers.csv` (prices, budgets, how often they order). The row names are the same in both tables, and the check fails if a customer's DisplayName, Age or Version differs between them, so the two tables can't drift apart.

When saving from a spreadsheet, keep the file as CSV in UTF-8, with commas between cells.

## How scenes play

Each row of `DT_StoryScenes.csv` is one line. Rows with the same **Scene** sit together and play from the first row down.

- **Starting:** a scene plays once, the first time the event in **StartsOn** happens on or after **Day**, and only if the story flag in **OnlyIf** is set. These three go on the scene's first row only. A scene with no StartsOn is started by a prop or another system by name, like the welcome note on the fridge.
- **Moving on:** after a row, the scene goes to the row in **Next**. An empty Next ends the scene.
- **Choices:** a row with **Choice1** to **Choice3** shows those as buttons instead of moving on. Each choice says where it goes in **Choice1Next** to **Choice3Next**; empty means the scene ends. A choice in brackets, like *(Pay {Rent})*, is an action, not something Ash says.
- **Events:** when a row plays, the event in **Event** goes out on the game's shared event list. `Story.` events are story flags that later scenes check with OnlyIf. The others ask a system to act, such as `Order.Requested` (Speaker is the customer) or `Rent.Pay`. The server checks and applies them, so the dialogue never moves money itself.
- **Channel** says how the line shows: `Text`, `Voicemail`, `Door`, `Note`, `Inspect`, `Thought`, `Goal`, `Prompt`, `Summary` or `Ending`.
- **Note** is for the director and the builder: stage directions, sounds, what the peephole shows. The game never shows it.

## How single lines play

`DT_Barks.csv` is for things that happen again and again. The game picks a random row that matches the **Speaker**, the **Situation** (such as `Order`, `Haggle` or `LightBag`) and the **Channel**. To add variety, add a row with the same three and a new row name.

The situations version one needs, for each of Lenny, Kai and Nadia: `FirstOrder`, `Order`, `Declined`, `DoorHello`, `Haggle`, `MetInMiddle`, `HeldPays`, `HeldLeaves`, `TooExpensive`, `Thanks`, `LightBag` and `HeavyBag`. Plus each regular's `NoAnswer` text when they give up knocking, Pruitt's `RentReminder` and `RentTaken`, and the Narrator's `NamePrompt`, `NameRefused`, `EvictedPlain` and day summaries. The day summary shows two lines: a money line (`Summary_FirstDay`, `Summary_GoodDay`, `Summary_NoSales`, `Summary_Shorted`, `Summary_RentTomorrow`, `Summary_RentPaid`) and, when something is wrong with the plant or it's ready, a plant line (`Summary_PlantDied`, `Summary_NothingPlanted`, `Summary_PlantReady`, `Summary_Burned`, `Summary_Soggy`, `Summary_Thirsty`, `Summary_Stretching`, picked in that order), plus `Summary_PassedOut` when nobody went to bed. [The first ten minutes](../../docs/first-ten-minutes.md) says when each one shows.

Version 3, regulars who remember, adds `Waiting` (a text from outside the door), `GaveUp`, `AsksCredit`, `CreditRefused`, `Referral` and `Tip`, and the memory lines: `OrderAfterLightBag`, `OrderAfterGoodBag`, `OrderAfterLate`, `OrderAfterPriceRise` and `OrderAfterCredit` for order texts (with `{Amount}` and `{Time}` like `Order`), and `DoorAfterLightBag`, `DoorAfterGoodBag`, `DoorAfterLate` and `DoorAfterCredit` for the hello at the door. A memory line replaces the regular's usual `Order` or `DoorHello` line while the memory is vivid; which memory picks which situation is the `OrderLine` and `DoorLine` of `Economy/DT_TrustEvents.csv`. A regular with no line for a situation just says their usual line, so a new character only needs the lines that suit them (Nadia never asks for credit, so she has no credit lines).

Version two adds the heat lines in [How heat plays](#how-heat-plays): Doreen's `Comment_` lines and `PatrolSeen`, Coombs's `CallAbout_`, `KnockAgain`, `IgnoredAgain` and `CleanAgain`, the Player's `PatrolOutside` and `Hiding` thoughts, the Narrator's `GaveAway_` lines and a summary line for each close call.

## How heat plays

Heat is version 2 of the demo, "Someone is watching". The heat model in `Plugins/FeloniousSim` keeps a list of everything somebody noticed (each a row of `Data/Heat/DT_HeatEvents.csv`, such as `SmellLeak` or `UndercoverSale`) and each morning lets the heat level in `DT_HeatLevels.csv` set off one response. The heat component in Unreal, written when version 2 starts, turns those into events on the shared event list, and the dialogue answers:

| In the heat model | Event it sends | What plays |
| --- | --- | --- |
| A cause adds heat for the first time in a run | `Heat.Noticed.` plus its DT_HeatEvents row, such as `Heat.Noticed.SmellLeak` | A one-off scene that shows the leak: a thought about the smell, the glowing window, the fan or a late knock; MGMT's text about the bin; Doreen about the visitors |
| `NeighborComment` (Noticed) | none: the game shows a line | Doreen's `Comment_` line for the biggest cause a neighbor noticed, such as `Comment_SmellLeak`. At the door if `Story.Doreen.Friendly` is set, as a note otherwise |
| `InspectionNotice` (People are talking) | `Building.Inspection.Announced` and `Heat.Tipline.Posted` | The notice and the sheriff's flyer. On `{InspectionDay}`, `Visitor.Arrived.Inspector` brings Ms. Varga: `Inspection_Clean` or `Inspection_Seen` |
| `PatrolSlowsDown` (Watched) | `Heat.Patrol.Slowed` | The first time, `Patrol_First` (and Doreen's tip if she's friendly). Later, the `PatrolOutside` thoughts and friendly Doreen's `PatrolSeen` notes |
| `PoliceKnock` (Police at the door) | `Heat.Knock.Police` | The first time, `Deputy_Knock`, with the `Hiding` thoughts during the thirty seconds. When the door opens, Coombs's `CallAbout_` line for the biggest cause of heat, then `Deputy_Clean` or `Deputy_Caught`. Later knocks use `KnockAgain`, `IgnoredAgain` and `CleanAgain` |
| `WarningEnding` (Raided) | `Heat.Raid.Started` | `Deputy_Raid`, then the caught ending |
| The caught ending | `Demo.Ending.Caught` | `End_Caught_Card`, with the `GaveAway_` line for each of the top three causes of heat, biggest first |
| The day's summary | none: the summary shows lines | `Summary_` plus the response for each close call that day, and `Summary_HeatRose` or `Summary_HeatFell` when the level changed |

Other systems report heat to the model from what the dialogue sends: a sale and a knock at the door (the economy), a high electric bill (`Power.Bill.High`, the `PowerBillSpike` row), Sal seeing the closet (the visit that plays `Repairman_Seen`, the `RepairmanSeesGrow` row), and the inspection (`Building.Inspection.Done` with smell, or `Building.Inspection.GrowSeen`, both the `LandlordSmellsGrow` row).

`python3 Tools/story.py check` makes sure every cause has its lines. It fails if a row of `DT_HeatEvents` has no `GaveAway_` or `CallAbout_` line, if a cause a neighbor notices (`NoticedBy` Neighbor) has no Doreen `Comment_` line at the door and as a note, if a heat level's response has no summary line or starts no scene, or if a `Heat.Noticed.` event names a row that doesn't exist. A new cause of heat needs code first (ask Claude), and then its lines.

## Versions

Every row has a **Version** from 1 to 6: the version of the [demo plan](../../docs/one-room-demo.md) that first needs it. Version one only needs the rows marked 1: the three regulars' texts and door lines, the haggle, the light bag, the rent reminder and the eviction screen. The game can skip any row above the version it's built as, so everything can be imported now.

## Words in braces

`{Rent}`, `{ProductName}`, `{Time}` and the rest are filled in when the line shows. `Tokens.csv` lists each one and where its value comes from, mostly the data tables in [Data](../). The numbers never live in the dialogue, so changing rent never means rewriting a line.

## Keeping lines translatable

The demo is in English, but the tables are ready for other languages. [Keeping the text translatable](../../docs/translation.md) has the reasons. While writing:

- **A row's name is its line's name tag.** Never rename a row, and never reuse one for a different line. Add new rows instead.
- **Whole sentences only.** A line doesn't continue from a button or from another line.
- **Write around plurals.** "Rent is due Sunday" needs none. If a line must say "3 days", use Unreal's form: `{DaysSurvived} {DaysSurvived}|plural(one=day,other=days)`.
- **Use the Note column** to say who's joking, and about what. A translator sees a list, not the scene.
- **A line may start with a token.** The game gives "a quarter" its capital letter when it starts a sentence, except for people who never use capitals, like Kai.

## Importing into Unreal

Each data table needs a row structure whose fields match the column names (the first column, **Name**, becomes the row name). Claude writes these structures when the phone and the door are built (version one, features 11 and 12). The field types:

| Columns | Type |
| --- | --- |
| Line, Choice1, Choice2, Choice3, DisplayName, ContactName | Text |
| Scene, Speaker, Situation, Channel, Next, Choice1Next, Choice2Next, Choice3Next | Name |
| Event, StartsOn, OnlyIf | Name, holding a Gameplay Tag's name |
| Day, Version, Age | Integer |
| Role, Voice, Note | String |

Then, for each CSV:

1. In the Content Browser, open `Content/FeloniousActivity/Data/Story/` and click **Import**.
2. Pick the CSV, choose **DataTable** and the matching row structure. For `DT_StoryTags.csv`, pick **GameplayTagTableRow**.
3. Save. After changing the CSV, right-click the table and choose **Reimport**.

To make the event names real Gameplay Tags, open **Project Settings → Gameplay Tags** and add `DT_StoryTags` to **Gameplay Tag Table List**.

## Content rules

Every line here was checked against the [content rules](../../docs/content-rules.md). The build script checks what a script can: every character is 18 or older, every token exists, every choice fits on a button and no line uses an emoji the game font may not draw. The rest is on whoever writes the line:

- Players will be able to rename and redesign Ash (stage 3). Write `{PlayerName}` instead of Ash, and never give Ash a gender or describe Ash's looks. The build script catches the name.
- No real brands, places, agencies or people. The city is Corvale, the building is the Halcyon and the police are the Corvale County Sheriff's Office.
- Nobody, Ash included, gains anything from using product. Customers use off screen. Plumber's rule 5 says it out loud.
- The costs are shown, never preached: Lenny's sister, Mom's questions, the record in the caught ending.
- Growing tips stay at the level of what the game shows (droopy leaves, crispy tips), and police and street tactics stay at the level of news reports.
