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

The situations version one needs, for each of Lenny, Kai and Nadia: `FirstOrder`, `Order`, `Declined`, `DoorHello`, `Haggle`, `MetInMiddle`, `HeldPays`, `HeldLeaves`, `TooExpensive`, `Thanks`, `LightBag` and `HeavyBag`. Plus Pruitt's `RentReminder` and `RentTaken`, and the Narrator's `NamePrompt`, `NameRefused`, `EvictedPlain` and day summaries.

## Versions

Every row has a **Version** from 1 to 6: the version of the [demo plan](../../docs/one-room-demo.md) that first needs it. Version one only needs the rows marked 1: the three regulars' texts and door lines, the haggle, the light bag, the rent reminder and the eviction screen. The game can skip any row above the version it's built as, so everything can be imported now.

## Words in braces

`{Rent}`, `{ProductName}`, `{Time}` and the rest are filled in when the line shows. `Tokens.csv` lists each one and where its value comes from, mostly the data tables in [Data](../). The numbers never live in the dialogue, so changing rent never means rewriting a line.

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
