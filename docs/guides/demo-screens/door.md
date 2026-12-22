# At the door

When a customer haggles, two buttons: hold your price, or meet in the middle. Everything else at the door happens in the room and in the [captions](room-hud.md#part-2-wbp_captionline-and-wbp_captions).

![At the door](../../ui/wireframes/v1-06-door.svg)

**Build week:** [17](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling), step 3. The captions are checked earlier, in [15 and 16](../build-weeks/weeks-14-18.md#weeks-15-and-16-three-regulars-at-the-door). **Design:** [screen 6](../../ui/README.md#6-at-the-door-through-the-chain). **Needs:** [the shared pieces](shared-pieces.md). **Time:** under an hour.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_DoorChoices's parent is a C++ child of FAScreen with Can Close off, so Esc doesn't answer by accident, and with looking around turned off while it's up. Find the pieces by the ★ names in docs/guides/demo-screens/door.md with BindWidget. The keys 1 and 2 press Hold and Meet. Fill OfferLine and the two Sub Labels with Format Text from translatable patterns, and wire both buttons to Request Answer Haggle.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: Build it

Open `WBP_DoorChoices`, or [make it](widget-editor-basics.md#make-a-widget) in `UI/` with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Border | `Root` | `Panel` | **Anchors** bottom center<br>**Alignment** X 0.5, Y 1<br>**Position** X 0, Y -300<br>tick **Size To Content**<br>rounded box: color `#101215`, **A** 0.88, corners 16<br>content **Padding** Left 32, Top 24, Right 32, Bottom 28 |
| 3 | Size Box | `Panel` | `PanelWidth` | tick **Width Override**, 800 |
| 4 | Vertical Box | `PanelWidth` | `Rows` | Nothing |
| 5 | WBP_Text | `Rows` | `OfferLine` ★ | **Padding** Bottom 16<br>**Line** `Lenny offers $62 for the quarter.`<br>**Color** Quiet<br>tick **Wrap** |
| 6 | Horizontal Box | `Rows` | `Choices` | Nothing |
| 7 | WBP_Button | `Choices` | `Hold` ★ | **Padding** Right 20<br>**Size** Fill<br>**Label** `Hold your price`<br>**Sub Label** `$70 · may walk away`<br>**Key** `1` |
| 8 | WBP_Button | `Choices` | `Meet` ★ | **Size** Fill<br>**Label** `Meet in the middle`<br>**Sub Label** `$66 · a sure sale`<br>**Key** `2` |

`Hold` and `Meet` both have **Size** Fill, so they share the width equally.

The panel stands a little higher than in the picture. That's room for the customer's caption underneath, at the largest text size too.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_DoorChoices`.

## If it doesn't work

| You see | Try |
| --- | --- |
| The panel covers the caption | **Position** Y must be -300, with **Alignment** Y 1 |
| One button is much wider | **Size** Fill is missing on the other |
| Press 1 and nothing happens | The focus isn't on this screen. Tell Claude it should open through **Open Screen** |

More in [the week's table](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling). **Done when** its list passes.
