# The scale and the bags

Two small panels and a strip of keys, laid over a close-up of the table. The weight itself is on the scale in the room, never here.

![The scale and the bags](../../ui/wireframes/v1-04-scale-station.svg)

**Build week:** [11 and 12](../build-weeks/weeks-10-13.md#weeks-11-and-12-the-scale-and-the-bags), part 2, step 4. **Design:** [screen 4](../../ui/README.md#4-the-scale-and-the-bags). **Needs:** [the shared pieces](shared-pieces.md). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_ScaleStation's parent is a C++ child of FAScreen, with Shows Cursor off and IMC_Station as its mapping context. Find its pieces by the ★ names in docs/guides/demo-screens/scale.md with BindWidget. The size and grab buttons only show what's chosen (Set Chosen): the keys do the choosing. Fill the three sizes from DT_PackageSizes, as the row Weight_Grams of DT_ScreenText. Each line in OrderList gets Wrap At 400, so a long one starts a second line and never reaches the grab panel.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: Build it

If Claude already made `WBP_ScaleStation`, open it. If not, [make it](widget-editor-basics.md#make-a-widget) in `UI/`, with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Border | `Root` | `MakingPanel` | **Anchors** top left<br>**Position** X 40, Y 40<br>tick **Size To Content**<br>rounded box: color `#101215`, **A** 0.88, corners 14<br>content **Padding** Left 28, Top 24, Right 28, Bottom 24 |
| 3 | Vertical Box | `MakingPanel` | `MakingRows` | Nothing |
| 4 | WBP_Text | `MakingRows` | `MakingHeading` | **Padding** Bottom 10<br>**Line** `Making`<br>**Role** Small<br>**Color** Quiet<br>tick **Bold** |
| 5 | Horizontal Box | `MakingRows` | `Sizes` | **Padding** Bottom 22 |
| 6 | WBP_Button | `Sizes` | `Size1` ★ | **Padding** Right 12<br>**Label** `1 g`<br>**Key** `1` |
| 7 | WBP_Button | `Sizes` | `Size2` ★ | **Padding** Right 12<br>**Label** `3.5 g`<br>**Key** `2` |
| 8 | WBP_Button | `Sizes` | `Size3` ★ | **Padding** Right 12<br>**Label** `7 g`<br>**Key** `3`<br>tick **Chosen** |
| 9 | WBP_Text | `MakingRows` | `OrdersHeading` | **Padding** Bottom 8<br>**Line** `Orders to fill`<br>**Role** Small<br>**Color** Quiet<br>tick **Bold** |
| 10 | Vertical Box | `MakingRows` | `OrderList` ★ | **Padding** Bottom 12<br>Leave it empty. Claude's code adds one WBP_Text per accepted order, from week 14, each with **Wrap At** 400 |
| 11 | WBP_Text | `MakingRows` | `BagsMade` ★ | **Line** `Bags made today: 2`<br>**Role** Small<br>**Color** Faint |
| 12 | Border | `Root` | `GrabPanel` | **Anchors** top right<br>**Alignment** X 1, Y 0<br>**Position** X -40, Y 40<br>tick **Size To Content**<br>rounded box: color `#101215`, **A** 0.88, corners 14<br>content **Padding** Left 28, Top 24, Right 16, Bottom 24 |
| 13 | Vertical Box | `GrabPanel` | `GrabRows` | Nothing |
| 14 | WBP_Text | `GrabRows` | `GrabHeading` | **Padding** Bottom 10<br>**Line** `Grab`<br>**Role** Small<br>**Color** Quiet<br>tick **Bold** |
| 15 | Horizontal Box | `GrabRows` | `Grabs` | Nothing |
| 16 | WBP_Button | `Grabs` | `Handful` ★ | **Padding** Right 12<br>**Label** `Handful` |
| 17 | WBP_Button | `Grabs` | `Pinch` ★ | **Padding** Right 12<br>**Label** `Pinch`<br>tick **Chosen** |
| 18 | WBP_Button | `Grabs` | `Crumb` ★ | **Padding** Right 12<br>**Label** `Crumb` |
| 19 | Border | `Root` | `KeysPanel` | **Anchors** along the bottom<br>**Offset** Left 40, Right 40<br>**Alignment** X 0, Y 1<br>**Position** Y -32<br>tick **Size To Content**<br>rounded box: color `#101215`, **A** 0.88, corners 14<br>content **Padding** Left 24, Top 14, Right 24, Bottom 14 |
| 20 | Wrap Box | `KeysPanel` | `Keys` | **Inner Slot Padding** X 36, Y 12<br>**Horizontal Alignment** (the one under **Content Layout**) Center |
| 21 | WBP_KeyHint | `Keys` | `KeyAdd` | **Key** `LMB`<br>**Pad Key** `RT`<br>**Words** `Add` |
| 22 | WBP_KeyHint | `Keys` | `KeyBack` | **Key** `RMB`<br>**Pad Key** `LT`<br>**Words** `Take back` |
| 23 | WBP_KeyHint | `Keys` | `KeyGrab` | **Key** `Wheel`<br>**Pad Key** `LB RB`<br>**Words** `Grab size` |
| 24 | WBP_KeyHint | `Keys` | `KeySeal` | **Key** `Hold F`<br>**Pad Key** `Hold A`<br>**Words** `Seal bag` |
| 25 | WBP_KeyHint | `Keys` | `KeyLeave` | **Key** `Esc`<br>**Pad Key** `B`<br>**Words** `Step away` |

**Quicker:** make `Size2` and `Size3` from `Size1` with **Ctrl+D**, and `Pinch` and `Crumb` from `Handful`. Then change the names and the words.

**`KeysPanel` stretches.** Click **Anchors**, then the *wide mark at the bottom*. Slot now shows **Offset Left** and **Offset Right** instead of Position X and Size X. The keys strip runs along the bottom on any screen, and starts a second line when the text is big. That's the **Wrap Box**'s job.

The grab panel sits in the corner here, further right than in the picture, to leave room for big text.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_ScaleStation`. The middle of the screen must stay empty: that's where the tray, the scale and the bags are.

Then in the week's own test: press **1**, **2**, **3** and roll the wheel. The amber bar moves to the chosen one. The room's dot stays, to aim at the buds.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Icon_Handful`, `T_Icon_Pinch` and `T_Icon_Crumb` fit the three grab buttons' **Picture**. `T_Key_LMB`, `T_Key_RMB` and `T_Key_Wheel` fit the first three keys.

## If it doesn't work

| You see | Try |
| --- | --- |
| A mouse cursor appears, and clicking adds nothing | **Shows Cursor** must be off for this screen, under **Graph → Class Defaults** |
| The keys strip is a tall block at the left | Its anchor is a single spot. Use the wide mark at the bottom, then set the offsets again |
| The strip is off the bottom of the screen | **Alignment** Y must be 1 |
| The bar never moves | The names `Size1` to `Size3`, `Handful`, `Pinch` and `Crumb` must match exactly |
| Orders to fill is empty | Right until week 14: there are no orders yet |

**Done when** [the week's list](../build-weeks/weeks-10-13.md#weeks-11-and-12-the-scale-and-the-bags) passes, and nothing on this screen says which bag was light.
