# The small words

What a key does, why it does nothing right now, the line that explains a key the first time, the words a screen fills in, one line for each thing you pick up, and the tips on the loading screen. Version one, and [version six's screens](#version-six).

**Status:** written and measured, not in Unreal yet. The words are rows of two tables, so changing one never means opening a Blueprint:

- [`DT_ScreenText`](../../Data/UI/DT_ScreenText.csv): everything nobody says out loud.
- [`DT_Barks`](../../Data/Story/DT_Barks.csv): the item lines, because Ash thinks them. They have the channel `Inspect`.

An AI (Claude) wrote these lines. Change any of them.

## Where each kind shows

The `Kind` column of `DT_ScreenText` says where a row goes.

| Kind | Example | Where it shows | When |
| --- | --- | --- | --- |
| `Verb` | `Pick up phone` | The look-at prompt, `Hint` in [`WBP_InteractPrompt`](../guides/demo-screens/room-hud.md#part-1-wbp_interactprompt) | You look at something you can use |
| `Reason` | `Needs soil first` | The same prompt, `ReasonText`, greyed, on a line of its own under the verb. [Three other places](#reasons-away-from-the-prompt) at the scale and on the phone | The key would do nothing |
| `Hint` | `Hold to pour, let go to stop` | The panel under the prompt, `FirstUse` | Until that player has done it once |
| `Screen` | `Around {Time}` | One screen, named by the start of the row's name: `Order_`, `Scale_`, `Title_`, `Save_`. `Weight_Grams` is for every weight on any screen | Code picks the row, or fills in its `{words}` |
| `Tip` | `Forgot a key? The pause menu has a card for that.` | [The loading screen](#part-3-optional-a-line-while-the-studio-loads) | The studio loads |

**Hints for a gamepad.** A hint that names a key has a second row ending in `_Pad`. The game shows that one when the last thing touched was a gamepad. `Hint_Pour_Press` takes the place of `Hint_Pour` when **Hold to use** is set to **Press on and off**. With that setting `Hint_HoldKey` never shows, because the prompt itself changes to `Again to sleep`.

### Reasons away from the prompt

A press that does nothing must always say why. Three presses have no look-at prompt to say it in:

| Press | Where the reason goes |
| --- | --- |
| Add, take back or seal at the scale | The key strip at the bottom. The reason takes the place of the key's word, greyed: **Hold F** *Nothing on the pan* |
| **Accept** with nothing to sell | The button's **Sub Label**, with the button switched off |
| **Done** with no name typed | `Refusal` on the naming screen, with the row `Name_Empty` |

## Item lines

A caption with no speaker's name, once for each player, on that player's screen only. It's a joke or a detail, never help.

| Situation in `DT_Barks` | Shows the first time you |
| --- | --- |
| `Inspect_SeedPacket`, `Inspect_Soil`, `Inspect_WateringCan`, `Inspect_Scissors`, `Inspect_StashJar`, `Inspect_SealedBag` | pick it up |
| `Inspect_Pot` | fill the pot |
| `Inspect_Lamp` | raise or lower the lamp |
| `Inspect_Scale` | step away from the scale, because the key strip covers the captions' place while you weigh |

If a caption is already up, a screen is open or a customer is at the door, the line waits for the next time. It never pushes away something a customer says.

**Things with no line:** the phone, the welcome note and the cash jar already say something when you use them. The baggies, the tray, the table, the closet and the door chain are never picked up, so there's no moment for one.

## Version six

The rows marked 6 wait for version six's screens. By the start of their names:

| Rows | Screen |
| --- | --- |
| `EndCard_` | The player's numbers on every end card, each named after a row of `DT_TrackedStats` (#230). Leave out the grade until something is harvested |
| `Slot_` | The three save slots (#95). A run that moved up or stayed keeps its slot, so the full game can read it. One that was evicted or caught has no line, because both buttons on its card delete the save |
| `Difficulty_`, `Pace_` | New run: [difficulty and pacing](../demo/settings-and-accessibility.md#difficulty-and-pacing-rules-of-the-run-not-settings) (#218). The lines give no numbers, because those live in `DT_GameRules` and will move |
| `Feedback_` | **Send a note**, on the pause menu and the end cards (#305). It never opens by itself and never asks for a name or an address. Where a note goes isn't decided yet |

## What the words may not say

1. **How to look after the plant.** [The fun check](../playtest/fun-check.md) asks whether players go and look at it without being told. So no hint says how much water, no line says how high the lamp goes, and no tip mentions the plant's health. The room and the day's summary do that ([the first ten minutes](../demo/first-ten-minutes.md#rules-for-teaching)).
2. **What to do next.** The prompt teaches keys, never goals.
3. **Anything a real grower, dealer or police officer could use.** No amounts, times, distances or methods ([content rules](../content-rules.md)).
4. **That product does anything for you.** `Tip_NotForUse` says so out loud. Some countries refuse a rating to a game that rewards drug use ([age ratings](../research/age-ratings-and-stores.md)).
5. **Half a sentence.** A row never carries on from another row. A number and its word stay together ([keeping the text translatable](../translation/README.md#rules-for-writing-lines)). Never rename a row.

## How long a row may be

Measured with Inter at **Text size: Largest**, in the boxes the [demo screens](../guides/demo-screens/README.md) give, at 1920 × 1080 and at a Steam Deck's 1280 × 800. That was in a web browser, not in Unreal, so check it once more in the game.

Every one of these boxes wraps, so a longer row never runs off the screen: it takes another line. That's what lets [another language](../translation/README.md#the-stretched-text-test) fit. These are the lengths up to which **English** stays short enough to read at a glance.

| Kind | Longest | What it was measured against |
| --- | --- | --- |
| `Verb` | 24 characters | One line, 464 pixels. The widest, `Pick up watering can`, takes 380 |
| `Reason` | 40 characters | One line, 736 pixels. The widest, `Less than they asked for`, takes 444 |
| `Hint` | 40 characters | One line, 736 pixels. The widest takes 690 |
| Item line | 120 characters | Three lines of a caption. All the new ones take two |
| `Tip` | 110 characters | Two lines |
| `Save_` rows | 90 characters | Five lines on the title screen and the pause menu, beside the buttons at the end of the day |
| Other `Screen` rows | No limit | Their boxes wrap. The day and time on the phone still fit on one line |

## Putting it in Unreal

> Not yet tried in Unreal. Claude's code for this doesn't exist yet: the prompts below make it.

### Part 1: the table, week 11

Until week 11 you type each verb and reason into a Blueprint yourself, and that's fine. The scale is the first thing with many reasons, so the table comes with it. **Time:** half an hour.

1. Paste this before the [week's prompt](../guides/build-weeks/weeks-10-13.md#weeks-11-and-12-the-scale-and-the-bags):

   > The row struct for DT_ScreenText is in the plugin (UI/ScreenTextRow.h). Make a Blueprint node called Screen Text that takes a row name and gives back that row's Text, with a second version that also fills in {words} with Format Text. A filled-in value that starts the row always gets a capital, unless a player typed it (docs/translation/README.md). If the row is missing, print the name in red and give back the name, so I notice. It only reads, so it works on every PC. From now on take every verb, greyed reason and line that a screen fills in from this table, as docs/ui/screen-text.md says, and never write one in code. Then tell me which Get Use Prompt functions I typed words into in weeks 2 to 9, and which row each word is.

2. When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`.
3. In the Content Drawer, open `Content/FeloniousActivity/Data`. Click **Import**, pick `Data/UI/DT_ScreenText.csv`, and choose **DataTable** and the row type `ScreenTextRow`. **Apply**, then **Save All**.
4. **Swap the words you typed.** Open the first Blueprint on Claude's list, such as `BP_Plant`, and double-click **Get Use Prompt** under **Interfaces**.
   - Right-click an empty spot, type `Screen Text`, press **Enter**. Type the row's name in it, such as `Verb_PlantSeed`.
   - Join its result to **Verb** on **Make Use Prompt**, in place of the typed words. Do the same for **Reason**.
   - **Compile**, **Save**. Then the next one on the list.
5. **Try it.** Press **Play** and hold the seed packet at a pot with a plant in it: **LMB** *Plant a seed*, *Already planted*. Press **Shift+Esc**. In the CSV, change `Already planted` to `Taken`, save, right-click `DT_ScreenText` in the Content Drawer, **Reimport**, and play again: the prompt says *Taken*. Change it back and reimport.

**What uses it after that:**

| Week | Rows |
| --- | --- |
| 11 and 12, the scale | `Verb_UseScale`, `Verb_PickUpStashJar`, `Verb_PickUpBag`, the scale's reasons, `Scale_BagsMade`, `Weight_Grams` |
| 13, the name | `Name_Empty`, `Name_Count` |
| 14, the phone | `Phone_`, `Order_`, `Clock_`, `Day_`, `DayShort_`, `Scale_OrderLine`, `Scale_NoOrders`, `Reason_NothingToSell`, `Reason_InUse` |
| 15 to 17, the door and the price | `Verb_HandOver`, `Verb_SendAway`, `Reason_NeedsBag`, `Reason_LessThanAsked`, `Door_`, `Price_` |
| 18, the cash jar | `Verb_CountJar`, `Jar_Count` |
| 20 and 21, the end of the day | `Verb_Sleep`, `Verb_SleepEarly`, `Sleep_Waiting`, `Summary_`, `Title_`, `Save_`, and part 2 below |
| 23, the settings | `Settings_`, and the `Verb_AgainTo` rows |

### Part 2: hints and item lines, weeks 20 and 21

The game has to remember who has seen what, and that memory (`HintsSeen` in the settings save) arrives in these weeks. **Time:** half an hour.

1. After the [week's prompt](../guides/build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) is done and tested, paste:

   > Build part 2 of docs/ui/screen-text.md. Show the Hint rows of DT_ScreenText in FirstUse on WBP_InteractPrompt until this player has done that action once: Hint_PickUp for the first thing picked up, Hint_Phone for the phone, Hint_UseHeld for UseHeld, Hint_Pour for HoldUse, Hint_LampHeight for Adjust and Hint_HoldKey for HoldInteract. Use the _Pad row when the last input was a gamepad. Show the item lines from DT_Barks (Speaker Player, Channel Inspect) as captions with no speaker's name, at the moments that page's table gives, once for each player, on that player's own PC only. Wait for the next time if a caption is up, a screen is open or a customer is at the door. Count both in HintsSeen in the settings save, by row name for hints and by Situation for item lines, never in the run's save.

2. When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`.
3. **Start as a new player.** With the editor closed, delete the file `Saved/SaveGames/Settings.sav` in the project's folder. Do this again whenever you want to see the hints from the start.
4. Press **Play** and walk through it:
   - Look at the watering can: **E** *Pick up watering can*, and under it *The same key puts it down*.
   - Press **E**: *A watering can. The most legal thing in the apartment.* shows at the bottom, with no name above it.
   - Put it down and pick it up again: no second line, and no caption.
   - Hold the can and look at the pot: *Hold to pour, let go to stop*. Pour once, and it's gone.
5. **Two players:** pick up the can in one window. The caption shows in that window only. Then pick it up in the other: it shows there too.
6. **Stop**, then **Play**: nothing you've already seen comes back.

### Part 3, optional: a line while the studio loads

Version one has no loading screen. The screen goes black for a moment after **Continue**, **New run** and **Start over**. If that moment is short on your PC, skip this part until somebody plays on a slower one. **Time:** an hour.

A tip nobody can finish reading is worse than none. So it waits one second before it shows, and once it shows, it stays until it can be read or a key is pressed.

1. Paste:

   > Build part 3 of docs/ui/screen-text.md. While L_Studio loads from the title screen, or loads again after an eviction, show WBP_LoadingLine with Unreal's movie player, because an ordinary widget freezes or disappears while a level loads. It stays black for the first second, so a fast load never shows a line. After that it shows one random row of Kind Tip from DT_ScreenText, never the same one twice running, and stays until loading is done and the line has been up for a second plus one for every 15 characters. Any key or button ends it as soon as loading is done. Find Tip by its name in that page's table with BindWidget, and leave the layout to me.

2. When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`.
3. In `UI/`, open `WBP_LoadingLine`, or [make it](../guides/demo-screens/widget-editor-basics.md#make-a-widget) with the parent Claude named. Build:

   | # | Drag this | Onto | Name it | Then set |
   | --- | --- | --- | --- | --- |
   | 1 | Border | the empty **Hierarchy** | `Black` | flat color `#000000` |
   | 2 | WBP_Text | `Black` | `Tip` ★ | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>**Line** `The game saves as you play. Quit whenever you like. The rent will still be here.`<br>**Role** Caption<br>**Color** Quiet<br>**Align** Center<br>**Wrap At** 690 |

4. **Compile**, **Save**.
5. **Try it outside the editor's own window.** People report that the movie player doesn't run in the editor ([Epic's forum](https://forums.unrealengine.com/t/loading-screen-nothing-being-displayed/407115)). Open `L_Title`, click the **⋮** next to **Play**, and choose **Standalone Game**. Click **New run**. On a fast PC you may see only black, and that's right: ask Claude to make the studio take five seconds to load, look at the line, and take that out again.

## If it doesn't work

| You see | Try |
| --- | --- |
| A row's name on the screen, such as `Verb_Pour` | The row isn't in the table. Check the spelling, capitals included, then **Reimport** `DT_ScreenText` |
| `{Time}` with its braces | The words weren't filled in. Tell Claude which row |
| A changed line still shows the old words | The CSV isn't saved, or the table wasn't reimported |
| No hints at all | You've seen them. Delete `Settings.sav` (part 2, step 3). Or **Interaction hints** is Off in the settings |
| An item line shows in both windows | It was sent to everyone. Tell Claude it belongs on the PC of the player who picked it up |

**Done when:**

- [ ] Week 11: a word changed in the CSV and reimported shows in the prompt, with no Blueprint opened
- [ ] Week 11: at the scale, sealing an empty pan says why it can't
- [ ] Weeks 20 and 21: each hint and each item line shows once for each player, and never again after a restart
- [ ] Week 23: with **Text size** on **Largest**, no prompt runs off the screen

**Commits:** `feature: every prompt says what a key does or why it can't`, `feature: a line the first time you pick something up`.
