# Pause

Esc freezes the room and shows a menu, with the controls beside it so a tester can help themselves.

![Pause](../../ui/wireframes/v1-10-pause.svg)

**Build week:** [3, part 7](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use). **Design:** [screen 10](../../ui/README.md#10-pause). **Needs:** [the shared pieces](shared-pieces.md). **Time:** an evening.

## Part 1: Before you start

1. Do steps 1 and 2 of the week's part 7: Stop moves to **Shift+Esc**, and `IA_Pause` is on **Escape**.
2. Paste to Claude:

   > Make FAPauseScreen, a C++ child of FAScreen for docs/guides/demo-screens/pause.md: First Focus Resume, Pauses Solo on, and On Press wired for Resume and QuitToTitle (quit to the desktop for now). Find the ★ pieces in that page's table with BindWidget. IA_Pause opens WBP_PauseMenu through the open-screens list when nothing else is open. Leave the layout to me.

   This replaces the week's step 4: opening, focus, the cursor and pausing all come from the shared screen parent.

## Part 2: Build it

In `UI/`, [make a widget](widget-editor-basics.md#make-a-widget) with the parent **FAPauseScreen**, named `WBP_PauseMenu`.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Dim` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#000000`, **A** 0.65 |
| 3 | Size Box | `Root` | `LeftWidth` | **Anchors** top left<br>**Position** X 160, Y 130<br>tick **Size To Content**<br>tick **Width Override**, 480 |
| 4 | Vertical Box | `LeftWidth` | `Left` | Nothing |
| 5 | WBP_Text | `Left` | `Heading` | **Line** `Paused`<br>**Role** Title<br>**Big** 64<br>tick **Bold** |
| 6 | WBP_Text | `Left` | `DayAndTime` ★ | **Padding** Top 8, Bottom 28<br>**Line** `Thursday · Day 4 · 7:42 PM`<br>**Color** Quiet<br>tick **Wrap**<br>From week 4 on, Claude fills it from the clock |
| 7 | WBP_Button | `Left` | `Resume` ★ | **Padding** Bottom 16<br>**Label** `Resume` |
| 8 | WBP_Button | `Left` | `Settings` ★<br>*works from week 23* | **Padding** Bottom 16<br>**Label** `Settings`<br>**Visibility** Collapsed |
| 9 | WBP_Button | `Left` | `QuitToTitle` ★ | **Padding** Bottom 28<br>**Label** `Quit`<br>Becomes `Quit to title` in weeks 20 and 21 |
| 10 | WBP_Text | `Left` | `SavedLine`<br>*from week 20* | **Line** `Your run is saved as you play.`<br>**Role** Small<br>**Color** Quiet<br>tick **Wrap**<br>**Visibility** Collapsed |
| 11 | Border | `Root` | `ControlsCard` | **Anchors** top right<br>**Alignment** X 1, Y 0<br>**Position** X -160, Y 160<br>tick **Size To Content**<br>rounded box: color `#17191d`, corners 16, outline `#2a2e35` width 2<br>content **Padding** Left 40, Top 32, Right 40, Bottom 20 |
| 12 | Vertical Box | `ControlsCard` | `ControlRows` | Nothing |
| 13 | WBP_Text | `ControlRows` | `ControlsHeading` | **Padding** Bottom 20<br>**Line** `Controls`<br>**Role** Caption<br>tick **Bold** |
| 14 | WBP_KeyHint | `ControlRows` | `Key1` | **Padding** Bottom 18<br>**Key** `W A S D`<br>**Pad Key** `L stick`<br>**Words** `Move`<br>**Key Width** 150 |
| 15 | WBP_KeyHint | `ControlRows` | `Key2` | **Padding** Bottom 18<br>**Key** `Mouse`<br>**Pad Key** `R stick`<br>**Words** `Look around`<br>**Key Width** 150 |
| 16 | WBP_KeyHint | `ControlRows` | `Key3` | **Padding** Bottom 18<br>**Key** `E`<br>**Pad Key** `X`<br>**Words** `Pick up, open, put down`<br>**Key Width** 150 |
| 17 | WBP_KeyHint | `ControlRows` | `Key4` | **Padding** Bottom 18<br>**Key** `Left mouse`<br>**Pad Key** `RT`<br>**Words** `Use what you hold`<br>**Key Width** 150 |
| 18 | WBP_KeyHint | `ControlRows` | `Key5` | **Padding** Bottom 18<br>**Key** `Wheel`<br>**Pad Key** `D-pad`<br>**Words** `Raise or lower the lamp`<br>**Key Width** 150 |
| 19 | WBP_KeyHint | `ControlRows` | `Key6` | **Padding** Bottom 18<br>**Key** `Hold E`<br>**Pad Key** `Hold X`<br>**Words** `Sleep, on the mattress`<br>**Key Width** 150 |
| 20 | WBP_KeyHint | `ControlRows` | `Key7` | **Padding** Bottom 18<br>**Key** `Esc`<br>**Pad Key** `Menu`<br>**Words** `Pause`<br>**Key Width** 150 |

**Quicker:** `Key2` to `Key7` are copies of `Key1`. Click `Key1`, press **Ctrl+D** six times, then rename each copy and change its words.

**Two pieces wait for later.** `Settings` and `SavedLine` are built now and stay Collapsed. When their week comes, click them and set **Visibility** to **Visible**.

**Compile**, **Save**. Tell Claude: *"WBP_PauseMenu is laid out. Point IA_Pause at it."*

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_PauseMenu`. The buttons light up as you move over them. Then play for real in `L_Studio` and press **Esc**.

## Try it

1. **Esc**: the room darkens and Resume has the amber ring. **Enter** goes back to the room.
2. **Esc**, **Esc**: open and closed.
3. Open it and press **W** and **E**: you don't move, and nothing is picked up.
4. Two players: the other window keeps running.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Key_Mouse`, `T_Key_LMB` and `T_Key_Wheel` fit `Key2`, `Key4` and `Key5`, in **Picture**.

## If it doesn't work

| You see | Try |
| --- | --- |
| Esc closes the game window instead | Stop is still on Escape: the week's part 7, step 1 |
| It opens but Esc won't close it | A paused game ignores most keys. Ask Claude to tick **Trigger When Paused** on `IA_Back` and `IA_Pause` |
| It opens and closes at once | One press is counted twice. Tell Claude: the open and the close both see the same Esc |
| No ring on Resume | **First Focus** in **Class Defaults** must say `Resume`, spelled like the piece |
| The controls card is cut off on the right | **Alignment** X must be 1, and **Position** X -160 with the minus |

**Done when** [week 3's list](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use) passes.
