# Shared pieces

Every screen is made from the same four pieces: a piece of text, a button, a key with a word beside it, and a row with a label and a number. Build them once, in week 3, and twelve screens look alike and change together.

**Before you start:** [the widget editor from zero](widget-editor-basics.md), and step 1 of [week 3, part 4](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use), the **Font Resolution** setting. **Time:** an evening.

> Not yet tried in Unreal. Claude's code for this doesn't exist yet: the prompt below makes it.

## Part 1: Ask Claude for the working parts

Week 3 asks Claude for the four text sizes. This prompt covers that and the parts every later screen needs, so paste it *instead of* asking for the enum alone. It takes the place of the Pre Construct steps in week 3's step 2: Claude's code does that job.

> Build the shared pieces in docs/guides/demo-screens/shared-pieces.md: small C++ parent classes for my Widget Blueprints, in the game module's UI folder. I make the widgets and place the pieces; your code finds them by the ★ names in that page's tables with BindWidget. Every setting named in the tables is editable on each copy in the Designer, and shows its result there through Native Pre Construct. Everything a player reads is FText.
>
> **FAText**: Line, Role (EFATextRole: Small, Body, Caption, Title), Big, Color (EFATextColor: Normal, Quiet, Faint, Amber, Good, Bad, Ink), Bold, Slanted, Typewriter, Wrap, Wrap At, Align, with Set Line and Set Color. The four sizes (20, 24, 28, 40), the seven colors and the fonts are class defaults I can change in WBP_Text. Text size multiplies the size: at 130 and 160, Small uses Body's size. Big, when it isn't 0, is the exact size and ignores Text size. Wrap At grows with Text size. Until the settings save exists, read Text size from a class default called Test Text Size, 100.
>
> **FAButton**: Label, Sub Label, Key, Picture, Chosen, an event On Press, and Set Label, Set Sub Label, Set Chosen, Set Can Press and Take Focus. Sub Label, Key and Picture show only when they're filled in. The ring shows while the button is in the focus path, and the mouse moving over a button gives it the focus, so there's never more than one highlighted. When it can't be pressed, its words turn Faint. The ring and the bar never catch clicks. Take Focus gives the focus to the inner button, not the widget around it.
>
> **FAKeyHint**: Key, Pad Key, Words, Picture, Key Width, with Set Hint and Set Faint. It shows Pad Key when the last input came from a gamepad. A Picture shows instead of the light cap, and only for keyboard and mouse. Key Width grows with Text size.
>
> **FAInfoRow**: Label, Value, Extra, with Set Values. Extra shows only when it's filled in.
>
> **FAScreen**: the parent of every full screen. Class defaults: First Focus (the name of a button), Shows Cursor (on), Can Close (on), Right Click Closes (off), Pauses Solo (off). The player controller keeps one list of open screens, with Open Screen and Close Top Screen. Opening gives focus to First Focus, sets Game and UI input and the cursor, and swaps IMC_Room for the screen's own mapping context (IMC_Menu unless it names another); closing undoes it, and the screen underneath gets its focus back. Esc and gamepad B close the top screen, once per press, and a key a screen doesn't use never reaches the room. Mouse buttons are handled in On Mouse Button Down, not On Key Down. Only solo play really pauses.
>
> Pictures grow with Text size too. Never make a widget on the server. Build it, then tell me each class's name as I'll see it in the editor.

Unreal hides the first letter of C++ names, so `UFAText` in Claude's answer is **FAText** in the editor.

## Part 2: `WBP_Text`

1. Open the Content Drawer at `Content/FeloniousActivity/UI`. Right-click → **New Folder**, named `Common`. Open it.
2. Make a widget as in [Make a widget](widget-editor-basics.md#make-a-widget), with the parent **FAText**, named `WBP_Text`. (Already made one in week 3? Open it, **File → Reparent Blueprint → FAText**, and delete what's in its Pre Construct.)
3. Build this. It's one row:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Text | the empty **Hierarchy** | `Txt` ★ | Nothing |

4. **Compile**, **Save**.
5. Change the Designer's **Fill Screen** menu to **Desired**.
6. **Try the largest text.** Click **Class Defaults** in the toolbar, find **Test Text Size**, type `160`. The word in the Designer grows. Put it back to `100`.

**The settings you'll use on every screen:** drag a WBP_Text into any widget and these show in Details.

| Setting | What it does |
| --- | --- |
| **Line** | The words |
| **Role** | How big: Small, Body, Caption or Title. It starts as Body |
| **Color** | Normal (near white), Quiet, Faint, Amber, Good (blue), Bad (red), Ink (dark, for paper) |
| **Bold**, **Slanted**, **Typewriter** | The style. Typewriter looks like normal text until you [add the fonts](#optional-the-games-own-fonts) |
| **Wrap** | Starts a new line at the edge of the box around it |
| **Wrap At** | Starts a new line after this many pixels |
| **Big** | An exact size, for a few huge headings that are already easy to read |

## Part 3: `WBP_KeyHint`

A key on a light cap, and what it does: **E** Pick up phone.

1. In `UI/Common`, make a widget with the parent **FAKeyHint**, named `WBP_KeyHint`.
2. Build this:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Horizontal Box | the empty **Hierarchy** | `Row` | Nothing |
| 2 | Size Box | `Row` | `KeyBox` ★ | **Vertical Alignment** Center |
| 3 | Horizontal Box | `KeyBox` | `KeySpot` | Nothing |
| 4 | Image | `KeySpot` | `PictureImage` ★ | **Vertical Alignment** Center<br>**Image Size** X 34, Y 34<br>**Visibility** Collapsed |
| 5 | Border | `KeySpot` | `Cap` ★ | **Vertical Alignment** Center<br>rounded box: color `#f3f1ec`, corners 6<br>content **Padding** Left 11, Top 4, Right 11, Bottom 4 |
| 6 | WBP_Text | `Cap` | `KeyText` ★ | **Line** `E`<br>**Role** Small<br>**Color** Ink<br>tick **Bold** |
| 7 | WBP_Text | `Row` | `WordsText` ★ | **Padding** Left 12<br>**Vertical Alignment** Center<br>**Line** `Pick up phone` |

3. **Compile**, **Save**. In the Designer you see a light cap with an E, and the words beside it.

## Part 4: `WBP_Button`

1. In `UI/Common`, make a widget with the parent **FAButton**, named `WBP_Button`.
2. Build this. Rows 3 to 13 all sit in the same spot, one on top of the other, which is what an **Overlay** does: the frame, then an invisible button that catches the clicks, then the words, the bar and the ring.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Size Box | the empty **Hierarchy** | `MinSize` | tick **Min Desired Height**, 64 |
| 2 | Overlay | `MinSize` | `Stack` | Nothing |
| 3 | Border | `Stack` | `Frame` | **Horizontal Alignment** Fill<br>**Vertical Alignment** Fill<br>rounded box: color `#2a2e35`, corners 10, outline `#5c636e` width 2<br>content **Padding** 0<br>**Visibility** Not Hit-Testable (Self Only) |
| 4 | Button | `Stack` | `Press` ★ | **Horizontal Alignment** Fill<br>**Vertical Alignment** Fill<br>**Background Color**: **A** 0, so you see the frame behind it |
| 5 | Horizontal Box | `Stack` | `Row` | **Padding** Left 20, Top 14, Right 20, Bottom 14<br>**Horizontal Alignment** Fill<br>**Vertical Alignment** Center<br>**Visibility** Not Hit-Testable (Self & All Children) |
| 6 | Border | `Row` | `KeyCap` ★ | **Padding** Right 14<br>**Vertical Alignment** Center<br>rounded box: color `#f3f1ec`, corners 6<br>content **Padding** Left 9, Top 4, Right 9, Bottom 4<br>**Visibility** Collapsed |
| 7 | WBP_Text | `KeyCap` | `KeyText` ★ | **Line** `1`<br>**Role** Small<br>**Color** Ink<br>tick **Bold** |
| 8 | Image | `Row` | `PictureImage` ★ | **Padding** Right 14<br>**Vertical Alignment** Center<br>**Image Size** X 40, Y 40<br>**Visibility** Collapsed |
| 9 | Vertical Box | `Row` | `WordsRows` | **Size** Fill<br>**Vertical Alignment** Center |
| 10 | WBP_Text | `WordsRows` | `LabelText` ★ | **Line** `Button`<br>tick **Bold**<br>tick **Wrap** |
| 11 | WBP_Text | `WordsRows` | `SubText` ★ | **Line** `More words`<br>**Role** Small<br>**Color** Quiet<br>tick **Wrap**<br>**Visibility** Collapsed |
| 12 | Image | `Stack` | `ChosenBar` ★ | **Padding** Left 14, Right 14, Bottom 8<br>**Horizontal Alignment** Fill<br>**Vertical Alignment** Bottom<br>flat color `#f2b134`<br>**Image Size** X 32, Y 5<br>**Visibility** Collapsed |
| 13 | Image | `Stack` | `FocusRing` ★ | **Horizontal Alignment** Fill<br>**Vertical Alignment** Fill<br>rounded box: color `#2a2e35`, **A** 0, corners 10, outline `#f2b134` width 4<br>**Visibility** Hidden |

3. **Turn off Unreal's own dotted focus line,** since the ring does that job: **Edit → Project Settings → Engine → User Interface**, **Render Focus Rule: Never**.
4. **Compile**, **Save**.
5. **Try it:** in [`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), set **Class** to `WBP_Button` and press **Play**. It fills the screen, which is fine here. Move the mouse over it: the amber ring appears.

**On a screen,** a WBP_Button has **Label**, **Sub Label** (a smaller second line), **Key** (a small cap such as `1`), **Picture** and **Chosen** (the bar underneath).

**To make one do something yourself** (most screens leave that to Claude): click the button in the Hierarchy, scroll Details to the bottom, and under **Events** click the green **+** beside **On Press**. The Graph opens with a red event node. Whatever you join to its white pin happens on a press.

## Part 5: `WBP_InfoRow`

A label on the left and a number on the right. The price page and the day's summary use it.

1. In `UI/Common`, make a widget with the parent **FAInfoRow**, named `WBP_InfoRow`.
2. Build this:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Horizontal Box | the empty **Hierarchy** | `Row` | Nothing |
| 2 | WBP_Text | `Row` | `LabelText` ★ | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `Bags sold`<br>tick **Wrap** |
| 3 | WBP_Text | `Row` | `ValueText` ★ | **Padding** Left 16<br>**Vertical Alignment** Center<br>**Line** `2`<br>**Role** Caption<br>tick **Bold**<br>**Align** Right |
| 4 | Size Box | `Row` | `ExtraBox` ★ | **Padding** Left 16<br>**Vertical Alignment** Center<br>tick **Min Desired Width**, 90<br>**Visibility** Collapsed |
| 5 | WBP_Text | `ExtraBox` | `ExtraText` ★ | **Line** `$12`<br>**Color** Faint<br>**Align** Right |

3. **Compile**, **Save**.

## Optional: the game's own fonts

The built-in font is fine until the fun check. To swap it:

1. Download **Inter** from [its releases page](https://github.com/rsms/inter/releases) and **JetBrains Mono** from [its own](https://github.com/JetBrains/JetBrainsMono/releases). Both are free, under the SIL Open Font License. You want the `.ttf` files: Regular, Bold and Italic of Inter, and Bold of JetBrains Mono.
2. In `UI/Common`, make a folder `Fonts`. Drag the `.ttf` files from Dolphin (the file manager) into it. When Unreal asks about creating a **Font Face**, choose **Yes**.
3. Ask Claude to set them as `WBP_Text`'s fonts and to add both license files to the repository.

## Optional: pictures

Every screen works with words and plain shapes. Twenty icons are drawn and ready: [the icons](../../ui/icons.md) says how to bring them into Unreal, in about five minutes. To use one, set **Picture** on a WBP_Button or WBP_KeyHint. The screen pages say which picture fits where.

## Done when

- [ ] Changing **Test Text Size** in `WBP_Text`'s Class Defaults to 160 makes the words in all the other pieces bigger, with nothing cut off (then back to 100)
- [ ] Hovering over a button shows one amber ring, and moving away to another moves it
- [ ] All four compile without errors

**Commit:** `feature: shared text, buttons and key hints for every screen`.

## If it doesn't work

| You see | Try |
| --- | --- |
| The parent isn't in the list | The C++ isn't built: close the editor, `bash Tools/build-editor.sh`, open it again |
| The settings (**Line**, **Role**) aren't in Details | You're looking at `WBP_Text` itself. They show when you click a WBP_Text *inside another widget*. In `WBP_Text`, they're under **Class Defaults** |
| The button shows a grey box over the frame | `Press`'s **Background Color** still has **A** 1 |
| The button doesn't react to the mouse | A piece on top is catching the click. `Row` must be **Not Hit-Testable (Self & All Children)** |
| No ring | `FocusRing` is Collapsed or missing. It should be **Hidden**, and last in the list. Still nothing? Give its color **A** 0.01 instead of 0: Unreal may skip drawing a fully invisible box, outline and all |
| Everything is a third too big | **Font Resolution** isn't 72 |
| The words don't wrap | **Wrap** needs a box with a set width around it. On its own in the Designer there's nothing to wrap at |
