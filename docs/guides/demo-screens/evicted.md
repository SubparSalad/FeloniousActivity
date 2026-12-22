# Evicted

Black, one line, two buttons. It's plain on purpose.

![Evicted](../../ui/wireframes/v1-12-evicted.svg)

**Build week:** [19, part 2](../build-weeks/weeks-19-22.md#week-19-weekly-rent). **Design:** [screen 12](../../ui/README.md#12-the-plain-eviction-screen). **Needs:** [the shared pieces](shared-pieces.md). **Time:** half an hour.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_EndCard's parent is a C++ child of FAScreen with Can Close off. Find the pieces by the ★ names in docs/guides/demo-screens/evicted.md with BindWidget. Fill Rows with one WBP_Text per row of the ending: Role Title, Bold, Wrap, Align Center.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: Build it

Open `WBP_EndCard`, or [make it](widget-editor-basics.md#make-a-widget) in `UI/` with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Black` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#000000` |
| 3 | Size Box | `Root` | `CardWidth` | **Anchors** center<br>**Alignment** X 0.5, Y 0.5<br>**Position** X 0, Y 0<br>tick **Size To Content**<br>tick **Width Override**, 1200 |
| 4 | Vertical Box | `CardWidth` | `Stack` | Nothing |
| 5 | Vertical Box | `Stack` | `Rows` ★ | **Padding** Bottom 72<br>Leave it empty. Claude's code adds a `WBP_Text` for each row of the ending |
| 6 | Horizontal Box | `Stack` | `Buttons` | **Horizontal Alignment** Center |
| 7 | WBP_Button | `Buttons` | `StartOver` ★ | **Padding** Right 24<br>**Label** `Start over` |
| 8 | WBP_Button | `Buttons` | `QuitToTitle` ★ | **Label** `Quit to title` |

The picture sets *EVICTED.* in giant letters on its own. The line comes from the story table in one piece, and cutting a sentence up makes it impossible to translate, so here it's all one size.

**To see a line while you build,** drag a WBP_Text onto `Rows` with **Line** `EVICTED. Rent was due and the jar came up short.`, **Role** Title, **Bold**, **Wrap** and **Align** Center. Delete it before you save.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_EndCard`. Two buttons in the middle of a black screen.

## If it doesn't work

| You see | Try |
| --- | --- |
| The room shows at the edges | `Black` must fill the screen, with all four offsets 0 |
| The words start left of the buttons | **Align** Center on the rows. Tell Claude |
| Esc gets you out | **Can Close** must be off, under **Graph → Class Defaults** |

**Done when** [the week's list](../build-weeks/weeks-19-22.md#week-19-weekly-rent) passes.
