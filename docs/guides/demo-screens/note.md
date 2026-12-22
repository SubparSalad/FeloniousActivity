# Reading a note

A sheet of paper, big type, and a key to put it back. The jar's count isn't a screen of its own: it's a [caption](room-hud.md#part-2-wbp_captionline-and-wbp_captions).

![Reading a note](../../ui/wireframes/v1-07-note-and-jar.svg)

**Build week:** [18, part 2](../build-weeks/weeks-14-18.md#week-18-the-cash-jar). **Design:** [screen 7](../../ui/README.md#7-reading-a-note-counting-the-jar). **Needs:** [the shared pieces](shared-pieces.md). **Time:** under an hour.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_NoteView's parent is a C++ child of FAScreen with Shows Cursor off. E closes it as well as Esc and B. Find the pieces by the ★ names in docs/guides/demo-screens/note.md with BindWidget. The mouse wheel, the arrow keys and the left stick scroll PaperScroll.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: Build it

Open `WBP_NoteView`, or [make it](widget-editor-basics.md#make-a-widget) in `UI/` with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Dim` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#000000`, **A** 0.55 |
| 3 | Vertical Box | `Root` | `Stack` | **Anchors** center<br>**Alignment** X 0.5, Y 0.5<br>**Position** X 0, Y 0<br>tick **Size To Content** |
| 4 | Size Box | `Stack` | `PaperSize` | **Padding** Bottom 28<br>**Horizontal Alignment** Center<br>tick **Width Override**, 800<br>tick **Max Desired Height**, 780 |
| 5 | Border | `PaperSize` | `Paper` | rounded box: color `#eee7d8`, corners 6, outline `#bdb39f` width 2<br>content **Padding** Left 72, Top 64, Right 72, Bottom 64 |
| 6 | Scroll Box | `Paper` | `PaperScroll` ★ | Nothing |
| 7 | WBP_Text | `PaperScroll` | `NoteText` ★ | **Line** `WELCOME TO THE HALCYON. RENT IS $160 CASH EVERY SUNDAY. NO PETS. NO GUESTS AFTER 10. NO HOT PLATES. THE HOT PLATE IS FINE. -MGMT`<br>**Role** Title<br>**Color** Ink<br>tick **Bold**<br>tick **Typewriter**<br>tick **Wrap** |
| 8 | Border | `Stack` | `KeysPanel` | **Horizontal Alignment** Center<br>rounded box: color `#101215`, **A** 0.88, corners 10<br>content **Padding** Left 24, Top 10, Right 24, Bottom 10 |
| 9 | Horizontal Box | `KeysPanel` | `Keys` | Nothing |
| 10 | WBP_KeyHint | `Keys` | `KeyBack` | **Padding** Right 36<br>**Key** `E`<br>**Pad Key** `B`<br>**Words** `Put it back` |
| 11 | WBP_KeyHint | `Keys` | `KeyScroll` | **Key** `Wheel`<br>**Pad Key** `L stick`<br>**Words** `Scroll` |

The paper is as tall as the note, up to 780, and a longer note scrolls. The paper is a plain rounded box for now, not a picture as the week says: it needs no art, and a texture can go in **Brush → Image** later.

The words run on as one paragraph, where the design's picture has one rule per line. Notes are single lines in the story table, so line breaks would have to be added there. Ask Claude if you want them.

**Compile**, **Save**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_NoteView`.

## If it doesn't work

| You see | Try |
| --- | --- |
| The paper is one very wide strip | **Width Override** 800 on `PaperSize`, and **Wrap** on `NoteText` |
| White words on white paper | **Color** on `NoteText` is Ink |
| E opens the note again straight away | One press is counted twice. Tell Claude: closing and picking up both see the same E |
| It says `{Rent}` | The words weren't filled in. Tell Claude which note |

**Done when** [the week's list](../build-weeks/weeks-14-18.md#week-18-the-cash-jar) passes.
