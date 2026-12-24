# Title screen

The studio at night behind a dark panel, the game's logo, and four buttons. Plus a small question box that the settings use too.

![Title screen](../../ui/wireframes/v1-09-title.svg)

**Build week:** [20 and 21](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save), part 3, step 3. **Design:** [screen 9](../../ui/README.md#9-title-screen). **Needs:** [the shared pieces](shared-pieces.md). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_TitleMenu's parent is a C++ child of FAScreen with Can Close off. WBP_Confirm is a question box: Ask (question, yes label, no label), an event On Answer, focus on No when it opens, and Esc or B answers no. Find the pieces of both by the ★ names in docs/guides/demo-screens/title.md with BindWidget. Focus Continue when there's a save, and NewRun when there isn't. SaveTrouble shows the row of DT_ScreenText that the save's Get Problem Row names, and stays hidden when that's None, here and on WBP_PauseMenu. Ask again each time the menu opens. NewRun asks first with Title_StartOver when there's a save, and with Title_StartOverAny when there isn't one to open but Get Problem Row isn't None: the save that line warns about is still on the disk, and starting over would delete it. If Delete Save returns false, stay on the title and show its row in SaveTrouble, because a run started then would save nothing. The settings screen will reuse WBP_Confirm.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: `WBP_Confirm`

In `UI/Common`, open the one Claude made, or [make it](widget-editor-basics.md#make-a-widget) with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Overlay | the empty **Hierarchy** | `Stack` | Nothing |
| 2 | Image | `Stack` | `Dim` | **Horizontal Alignment** Fill<br>**Vertical Alignment** Fill<br>flat color `#000000`, **A** 0.6 |
| 3 | Border | `Stack` | `Panel` | **Horizontal Alignment** Center<br>**Vertical Alignment** Center<br>rounded box: color `#101215`, corners 20, outline `#3a3f47` width 2<br>content **Padding** Left 48, Top 40, Right 48, Bottom 40 |
| 4 | Size Box | `Panel` | `PanelWidth` | tick **Width Override**, 700 |
| 5 | Vertical Box | `PanelWidth` | `Rows` | Nothing |
| 6 | WBP_Text | `Rows` | `Question` ★ | **Padding** Bottom 28<br>**Line** `Start over? Your run on day 4 will be deleted.`<br>**Role** Caption<br>tick **Bold**<br>tick **Wrap** |
| 7 | Horizontal Box | `Rows` | `Buttons` | Nothing |
| 8 | WBP_Button | `Buttons` | `Yes` ★ | **Padding** Right 20<br>**Size** Fill<br>**Label** `Start over` |
| 9 | WBP_Button | `Buttons` | `No` ★ | **Size** Fill<br>**Label** `Keep my run` |

The safe answer is on the right and has the amber ring when the box opens, so pressing Enter twice by accident never deletes a run.

## Part 3: Bring in the logo

The game's name on this screen is a picture: [the logo](../../marketing/logo-and-capsules.md), the blinds, in its one color version. Make the picture and bring it in first.

1. In VS Code's terminal, in the project folder, run `python3 Tools/make-store-art.py --png`. It draws the logo and the store pictures. If it says something is missing, run `sudo pacman -S python-fonttools chromium` and try again.
2. In the Content Drawer, open `Content/FeloniousActivity/UI`, right-click → **New Folder**, `Logo`.
3. In your file manager, open `Saved/StoreArt/blinds` in the project folder and drag `logo-one-color.png` into `Logo`. Right-click it in Unreal → **Rename**, `T_Logo`.
4. Double-click `T_Logo`. Set **Compression Settings** to UserInterface2D (RGBA) and **Texture Group** to UI, and tick **Never Stream**. **Save**.

It's off-white letters with nothing behind them, so it can be hard to see on a light background.

## Part 4: `WBP_TitleMenu`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Shade` | **Anchors** down the left side<br>**Position** X 0<br>**Offset** Top 0, Bottom 0<br>**Size** X 820<br>flat color `#0d0e10`, **A** 0.88 |
| 3 | Size Box | `Root` | `MenuWidth` | **Anchors** center left<br>**Alignment** X 0, Y 0.5<br>**Position** X 120, Y 0<br>tick **Size To Content**<br>tick **Width Override**, 600 |
| 4 | Vertical Box | `MenuWidth` | `Menu` | Nothing |
| 5 | Image | `Menu` | `Logo` | **Horizontal Alignment** Left<br>**Brush → Image** `T_Logo`<br>**Image Size** X 600, Y 191 |
| 6 | WBP_Text | `Menu` | `Tagline` | **Padding** Top 8, Bottom 40<br>**Line** `Suspected of everything. Convicted of nothing.`<br>**Color** Quiet<br>tick **Slanted**<br>tick **Wrap** |
| 7 | WBP_Button | `Menu` | `Continue` ★ | **Padding** Bottom 16<br>**Label** `Continue`<br>**Sub Label** `Day 4 · $161 in the jar` |
| 8 | WBP_Button | `Menu` | `NewRun` ★ | **Padding** Bottom 16<br>**Label** `New run` |
| 9 | WBP_Button | `Menu` | `Settings` ★<br>*works from week 23* | **Padding** Bottom 16<br>**Label** `Settings`<br>**Visibility** Collapsed |
| 10 | WBP_Button | `Menu` | `Quit` ★ | **Label** `Quit` |
| 11 | WBP_Text | `Menu` | `SaveTrouble` ★ | **Padding** Top 20<br>**Line** `The game can't save. The disk may be full, or another program has the save open.`<br>**Color** Bad<br>tick **Wrap**<br>**Visibility** Collapsed |
| 12 | Border | `Root` | `BuildPanel` | **Anchors** bottom right<br>**Alignment** X 1, Y 1<br>**Position** X -40, Y -32<br>tick **Size To Content**<br>rounded box: color `#101215`, **A** 0.88, corners 10<br>content **Padding** Left 14, Top 6, Right 14, Bottom 6 |
| 13 | WBP_Text | `BuildPanel` | `BuildNumber` ★ | **Line** `0.1.0 prototype`<br>**Role** Small<br>**Color** Quiet |
| 14 | WBP_Confirm | `Root` | `Confirm` ★ | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>**ZOrder** 10<br>**Visibility** Collapsed |

`Shade` holds on to the whole left side: click **Anchors**, then the tall mark at the left. `Confirm` is last and has **ZOrder** 10, so it covers everything when it shows. To see it in the Designer, set its **Visibility** to **Visible**, then back to **Collapsed**.

`Settings` stays Collapsed until [week 23](settings.md). `SaveTrouble` stays Collapsed: Claude's code fills and shows it when [the save reports a problem](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save).

**Compile**, **Save**.

## Part 5: The room behind it

`L_Title` needs something to look at. Claude makes the level. You give it a view:

1. **File → Open Level**, `L_Title`. If it's empty, ask Claude to load `L_Studio`'s room into it.
2. Click **Window → Place Actors**, search `Camera`, and drag a **Camera Actor** into the level.
3. Fly to the doorway, looking in. With the camera still selected, open the viewport toolbar's **Camera Options** menu (the camera picture above the 3D view) and, under **Movement**, choose **Move Object to Camera**. The camera jumps to where you are.
4. In the camera's Details, under **Auto Player Activation**, set **Auto Activate for Player** to **Player 0**.
5. Keep the interesting things on the right: the dark panel covers the left 820 pixels.
6. **Ctrl+S**.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_TitleMenu`.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: an **Image** with `T_Icon_Alert`, 24 by 24, fits in front of `Question`.

## If it doesn't work

| You see | Try |
| --- | --- |
| The menu is at the top, or half off the screen | `MenuWidth`: **Anchors** center left, **Alignment** X 0, Y 0.5 |
| You see the menu over black | The camera isn't used. Check **Auto Activate for Player**, and that the level is lit |
| Clicks go through the question box | It must be the last piece and fill the screen. `Dim` in `WBP_Confirm` should be **Visible**, not Not Hit-Testable |
| The logo is a plain white box | The **Image** piece has no picture yet: set **Brush → Image** to `T_Logo` |
| The logo looks squashed or stretched | **Image Size** X 600, Y 191, and **Horizontal Alignment** Left |
| Continue shows on a first launch | Claude's code hides it. Tell Claude there's a save where there shouldn't be |

**Done when** [the week's list](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) passes.
