# Name your product

One question, one box to type in. It opens on the first seal of a harvest, and there's no way past it but a name.

![Name your product](../../ui/wireframes/v1-05-name-product.svg)

**Build week:** [13](../build-weeks/weeks-10-13.md#week-13-name-your-product), part 2, step 1. **Design:** [screen 5](../../ui/README.md#5-name-your-product). **Needs:** [the shared pieces](shared-pieces.md). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_NameProduct's parent is a C++ child of FAScreen with Can Close off, so Esc does nothing. Count is the row Name_Count of DT_ScreenText. WBP_BagLabel is the label preview; its name may break inside a word (Wrapping Policy: Allow Per Character Wrapping), so one long word stays on the label. Find the pieces by the ★ names in docs/guides/demo-screens/name-your-product.md with BindWidget. NameBox gets the focus when it opens. Catch Tab in On Preview Key Down, before the text box takes it, for Suggest. Enter in the box presses Done.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: `WBP_BagLabel`

A small paper label. In `UI/`, open the one Claude made, or [make it](widget-editor-basics.md#make-a-widget) with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Border | the empty **Hierarchy** | `Paper` | rounded box: color `#eee7d8`, corners 8<br>content **Padding** Left 28, Top 16, Right 28, Bottom 16 |
| 2 | Vertical Box | `Paper` | `PaperRows` | Nothing |
| 3 | WBP_Text | `PaperRows` | `BagName` ★ | **Horizontal Alignment** Center<br>**Line** `Kevin`<br>**Role** Title<br>**Color** Ink<br>tick **Handwritten**<br>**Align** Center<br>**Wrap At** 480 |
| 4 | WBP_Text | `PaperRows` | `BagSize` ★ | **Horizontal Alignment** Center<br>**Line** `a quarter`<br>**Role** Caption<br>**Color** Ink<br>tick **Handwritten** |

Most names fit on one line. At the largest text size a long one takes two, and the label grows downward. The size is `DT_PackageSizes`' **DisplayName**, the same words as on the bag in the room.

## Part 3: `WBP_NameProduct`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Dim` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#000000`, **A** 0.6 |
| 3 | Border | `Root` | `Panel` | **Anchors** center<br>**Alignment** X 0.5, Y 0.5<br>**Position** X 0, Y 0<br>tick **Size To Content**<br>rounded box: color `#101215`, corners 20, outline `#3a3f47` width 2<br>content **Padding** Left 70, Top 48, Right 70, Bottom 40 |
| 4 | Size Box | `Panel` | `PanelWidth` | tick **Width Override**, 900 |
| 5 | Vertical Box | `PanelWidth` | `Rows` | Nothing |
| 6 | WBP_Text | `Rows` | `Prompt` ★ | **Padding** Bottom 28<br>**Line** `Name your product. It goes on every bag, and customers will ask for it by name.`<br>**Role** Caption<br>tick **Bold**<br>tick **Wrap** |
| 7 | Editable Text Box | `Rows` | `NameBox` ★ | **Text** empty<br>the look: [below](#the-name-box) |
| 8 | Horizontal Box | `Rows` | `UnderBox` | **Padding** Top 10, Bottom 28 |
| 9 | WBP_Text | `UnderBox` | `Rules` | **Size** Fill<br>**Line** `Letters, numbers, spaces and - ' only`<br>**Role** Small<br>**Color** Faint<br>tick **Wrap** |
| 10 | WBP_Text | `UnderBox` | `Count` ★ | **Padding** Left 24<br>**Line** `5 / 24`<br>**Role** Small<br>**Color** Faint |
| 11 | Horizontal Box | `Rows` | `Middle` | **Padding** Bottom 28 |
| 12 | WBP_BagLabel | `Middle` | `LabelPreview` ★ | **Padding** Right 32<br>**Vertical Alignment** Center |
| 13 | WBP_Text | `Middle` | `Refusal` ★ | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `That name belongs to somebody else. Pick one that's yours.`<br>**Color** Bad<br>tick **Wrap**<br>**Visibility** Hidden |
| 14 | Horizontal Box | `Rows` | `Buttons` | **Padding** Bottom 16 |
| 15 | WBP_Button | `Buttons` | `Suggest` ★ | **Padding** Right 20<br>**Size** Fill<br>**Label** `Suggest a name` |
| 16 | WBP_Button | `Buttons` | `Done` ★ | **Size** Fill<br>**Label** `Done` |
| 17 | Horizontal Box | `Rows` | `Keys` | Nothing |
| 18 | WBP_KeyHint | `Keys` | `KeySuggest` | **Padding** Right 36<br>**Key** `Tab`<br>**Pad Key** `Y`<br>**Words** `Suggest` |
| 19 | WBP_KeyHint | `Keys` | `KeyDone` | **Key** `Enter`<br>**Pad Key** `A`<br>**Words** `Done` |

`Refusal` is **Hidden**, not Collapsed: it keeps its place, so the panel doesn't jump when a name is refused. Set it to **Visible** for a moment to see where it lands, then back.

### The name box

An **Editable Text Box** has its own look, separate from WBP_Text. Click `NameBox`, open **Style** in Details, and:

1. Open **Text Style → Font** and set **Size** to `40`. If there's a **Font** group in Style itself, use that one.
2. **Foreground Color**: `#f3f1ec`. **Focused Foreground Color**: the same.
3. **Padding**: Left 28, Top 16, Right 28, Bottom 16.
4. Open **Background Image Normal**. **Draw As: Rounded Box**, **Tint** `#20242b`, **Rounding Type: Fixed Radius**, corners 12, outline `#5c636e` width 2.
5. Do the same for **Background Image Hovered**. For **Background Image Focused**, the outline is `#f2b134`, width 4.
6. If there's a **Background Color** below, leave it white: it tints everything above.

40 is big enough as it is, so this box doesn't grow with the text size setting.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_NameProduct`. Click in the box and type a long name. When it reaches the edge, the words slide along inside the box and the box stays put.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: an **Image** with `T_Icon_Alert`, 24 by 24, fits in front of `Refusal`, so the refusal has a shape as well as a color.

## If it doesn't work

| You see | Try |
| --- | --- |
| You type and nothing happens | The box doesn't have the focus. Tell Claude: NameBox should get it when the screen opens |
| Typing **E** or **W** does things in the room | The room's keys are still on. The screen must be opened through **Open Screen** |
| Tab jumps to a button instead of suggesting | Tab has to be caught in **On Preview Key Down**. Tell Claude |
| The text in the box is black | **Foreground Color** in the box's **Style** |
| The box is a pill | **Rounding Type** in all three backgrounds |
| `LabelPreview` is empty | It's `WBP_BagLabel`: compile and save that one first |

**Done when** [the week's list](../build-weeks/weeks-10-13.md#week-13-name-your-product) passes.
