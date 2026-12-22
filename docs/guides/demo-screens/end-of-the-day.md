# End of the day

What you see after sleeping: a line about the day, the money, the product, and the days until rent.

![End of the day](../../ui/wireframes/v1-08-day-summary.svg)

**Build week:** [20 and 21](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save), part 3, step 2. **Design:** [screen 8](../../ui/README.md#8-end-of-the-day). **Needs:** [the shared pieces](shared-pieces.md). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_DaySummary's parent is a C++ child of FAScreen with Can Close off and First Focus WakeUp. Find its pieces, and WBP_DayDot's, by the ★ names in docs/guides/demo-screens/end-of-the-day.md with BindWidget. The number rows are WBP_InfoRows, filled from the Summary_ and Weight_Grams rows of DT_ScreenText. Fill WeekDots with seven WBP_DayDots, 8 apart: a ring on today, the amber dot with a $ on rent day. WakeUp can't be pressed until the night's save has been tried. If it worked, Saved shows as it is. If it didn't, Saved shows the row of DT_ScreenText that the server's Get Problem Row names, in Bad instead of Good, on both players' screens. Either way WakeUp works from that moment, because a full disk must never lock a player in, and it gets the focus again, so Enter and Space work: a button that was switched off when the screen opened may not have taken it.

Each line of numbers is one [WBP_InfoRow](shared-pieces.md#part-7-wbp_inforow).

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: `WBP_DayDot`

One day of the week. Four pieces on one spot, of which Claude's code shows the right ones.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Size Box | the empty **Hierarchy** | `DotSize` | tick **Width Override**, 40<br>tick **Height Override**, 40 |
| 2 | Overlay | `DotSize` | `Stack` | Nothing |
| 3 | Image | `Stack` | `Day` ★ | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>rounded box: color `#5c636e`, corners half<br>**Image Size** X 24, Y 24 |
| 4 | Image | `Stack` | `RentDay` ★ | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>rounded box: color `#f2b134`, corners half<br>**Image Size** X 36, Y 36<br>**Visibility** Collapsed |
| 5 | WBP_Text | `Stack` | `Dollar` ★ | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>**Line** `$`<br>**Big** 24<br>**Color** Ink<br>tick **Bold**<br>**Visibility** Collapsed |
| 6 | Image | `Stack` | `Today` ★ | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>rounded box: color `#f3f1ec`, **A** 0, corners half, outline `#f3f1ec` width 3<br>**Image Size** X 36, Y 36<br>**Visibility** Collapsed |

A circle is a rounded box with **Rounding Type** on **Half Height Radius**. That's the one place where you leave it.

## Part 3: `WBP_DaySummary`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Background` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#0d0e10` |
| 3 | Vertical Box | `Root` | `Rows` | **Anchors** fill the screen<br>**Offset** Left 160, Top 72, Right 160, Bottom 56 |
| 4 | Scroll Box | `Rows` | `Card` | **Size** Fill |
| 5 | WBP_Text | `Card` | `DayName` ★ | **Line** `Thursday · Day 4`<br>**Role** Caption<br>**Color** Quiet<br>tick **Bold** |
| 6 | WBP_Text | `Card` | `Heading` | **Padding** Top 4, Bottom 18<br>**Line** `End of the day`<br>**Role** Title<br>**Big** 64<br>tick **Bold** |
| 7 | WBP_Text | `Card` | `MoneyLine` ★ | **Padding** Bottom 10<br>**Line** `Good day. The cash jar is heavier and the hallway is quieter than you deserve.`<br>**Role** Caption<br>tick **Slanted**<br>tick **Wrap** |
| 8 | WBP_Text | `Card` | `PlantLine` ★ | **Line** `The soil's gone pale and the leaves are hanging. Somebody's thirsty.`<br>**Role** Caption<br>tick **Slanted**<br>tick **Wrap**<br>Claude's code hides it on a day the plant is fine |
| 9 | Horizontal Box | `Card` | `Cards` | **Padding** Top 30 |
| 10 | Border | `Cards` | `MoneyCard` | **Padding** Right 32<br>**Size** Fill<br>rounded box: color `#17191d`, corners 16, outline `#2a2e35` width 2<br>content **Padding** Left 36, Top 28, Right 36, Bottom 24 |
| 11 | Vertical Box | `MoneyCard` | `MoneyRows` | Nothing |
| 12 | WBP_Text | `MoneyRows` | `MoneyHeading` | **Padding** Bottom 18<br>**Line** `Money`<br>**Color** Quiet<br>tick **Bold** |
| 13 | WBP_InfoRow | `MoneyRows` | `MoneyIn` ★ | **Padding** Bottom 14<br>**Label** `In`<br>**Value** `+$101`<br>**Value Color** Good<br>Claude's code makes it Normal on a day with no sales |
| 14 | WBP_InfoRow | `MoneyRows` | `MoneyOut` ★ | **Padding** Bottom 14<br>**Label** `Out`<br>**Value** `−$0` |
| 15 | WBP_InfoRow | `MoneyRows` | `InTheJar` ★ | **Padding** Bottom 14<br>**Label** `In the jar`<br>**Value** `$161` |
| 16 | WBP_Text | `MoneyRows` | `RentLine` ★ | **Padding** Top 14, Bottom 14<br>**Line** `Rent $160 is due in 3 days, on Sunday`<br>tick **Wrap** |
| 17 | Horizontal Box | `MoneyRows` | `WeekDots` ★ | Leave it empty. Claude's code adds seven `WBP_DayDot`s |
| 18 | Border | `Cards` | `ProductCard` | **Size** Fill<br>rounded box: color `#17191d`, corners 16, outline `#2a2e35` width 2<br>content **Padding** Left 36, Top 28, Right 36, Bottom 24 |
| 19 | Vertical Box | `ProductCard` | `ProductRows` | Nothing |
| 20 | WBP_Text | `ProductRows` | `ProductHeading` | **Padding** Bottom 18<br>**Line** `Product`<br>**Color** Quiet<br>tick **Bold** |
| 21 | WBP_InfoRow | `ProductRows` | `BagsSold` ★ | **Padding** Bottom 14<br>**Label** `Bags sold`<br>**Value** `2 · 10.5 g` |
| 22 | WBP_InfoRow | `ProductRows` | `BagsLeft` ★ | **Padding** Bottom 14<br>**Label** `Bags on the table`<br>**Value** `1` |
| 23 | WBP_InfoRow | `ProductRows` | `BudsLeft` ★ | **Padding** Bottom 14<br>**Label** `Buds on the tray`<br>**Value** `6.2 g` |
| 24 | WBP_InfoRow | `ProductRows` | `Orders` ★ | **Padding** Bottom 14<br>**Label** `Orders`<br>**Value** `3` |
| 25 | WBP_InfoRow | `ProductRows` | `CustomersLost` ★ | **Padding** Bottom 14<br>**Label** `Customers lost`<br>**Value** `1` |
| 26 | Horizontal Box | `Rows` | `Bottom` | **Padding** Top 24 |
| 27 | WBP_Text | `Bottom` | `Saved` ★ | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `✓ Saved`<br>**Color** Good<br>tick **Bold**<br>tick **Wrap**<br>**Visibility** Hidden<br>Claude's code writes what's wrong here, in red, when the night couldn't be saved |
| 28 | WBP_Button | `Bottom` | `WakeUp` ★ | **Padding** Right 20<br>**Label** `Wake up` |
| 29 | WBP_Button | `Bottom` | `SaveAndQuit` ★ | **Label** `Save and quit` |

**Quicker:** build `MoneyIn`, then **Ctrl+D** for `MoneyOut` and `InTheJar`. Build `BagsSold`, then four copies.

`Card` scrolls and `Bottom` doesn't. With the largest text on a Steam Deck the numbers are a little taller than the screen, and Wake up still has to be in reach.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_DaySummary`. Everything but the dots and *Saved* shows.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: an **Image** with `T_Icon_Check`, 24 by 24, fits in front of `Saved` instead of the ✓. Use it if the ✓ shows as an empty box. `T_Icon_Dot`, `T_Icon_Ring` and `T_Icon_RentDay` can replace the three shapes in `WBP_DayDot`: then remove `Dollar`, since the picture has its own.

## If it doesn't work

| You see | Try |
| --- | --- |
| One card is taller than the other | Neither card should have a **Vertical Alignment** set: they start as fill |
| Numbers stick to the labels | **Size** Fill on `LabelText`, inside `WBP_InfoRow` |
| The buttons are in the middle of the screen | `Card` needs **Size** Fill |
| The dots are squares | **Rounding Type** in `WBP_DayDot` |
| Wake up is grey for good | It waits for the save to be tried, and has to work after a failed one too. Look for `Save:` in the Output Log and tell Claude what it says |
| Red words where *Saved* should be | The night wasn't saved, and the words say why. Wake up still works. Make room on the disk, or close whatever has the save open, and the next change is saved again |
| Enter does nothing, but a click on **Wake up** works | The button was switched off when the screen gave it the focus. Tell Claude to give it the focus again when *Saved* shows |

**Done when** [the week's list](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) passes.
