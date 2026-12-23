# The widget editor from zero

Unreal builds screens in the **widget editor**. A **widget** is anything flat on the screen: a word, a button, a box, or a whole menu made of them. This page shows you around, then explains how to read the build tables on the other pages. It ends with a practice widget you throw away.

**You need:** the project open in the editor, on build week 3 or later. **Time:** about an hour.

> Written from Epic's documentation, not yet tried in 5.9 ([what nobody has tested](README.md#what-nobody-has-tested)).

## Make a widget

1. Press **Ctrl+Space** to open the Content Drawer. Click your way to `Content/FeloniousActivity/UI`.
2. Right-click an empty spot in the folder. Choose **User Interface → Widget Blueprint**.
3. A small window asks you to pick a parent. Click **User Widget**. (Some pages ask for another parent. It's in the list under **All Classes**: type its name in the search box, click it, then **Select**.)
4. The new file waits for a name. Type `WBP_Practice` and press **Enter**.
5. Double-click it. The widget editor opens.

**If you can't find the parent a page asks for,** pick **User Widget** and change it afterwards: open the widget, then **File → Reparent Blueprint**, type the name, click it. No such entry in the menu? Delete the widget and make it again with the right parent. If the name isn't in either list, Claude's C++ hasn't been built yet: close the editor, run `bash Tools/build-editor.sh`, and open the editor again.

## The parts of the window

| Part | Where | What it's for |
| --- | --- | --- |
| **Palette** | Top left | Every kind of piece you can add. Use its search box |
| **Hierarchy** | Under the Palette | The pieces in your widget, as a list. A piece indented under another sits inside it |
| **Designer** | The middle | What it looks like. The dashed outline is a 1920 × 1080 screen |
| **Details** | Right | Every setting of the piece you clicked |
| **Compile** and **Save** | Top left | Press both, in that order, after every few steps |
| **Designer** and **Graph** | Top right | Two views of the same widget: how it looks, and what it does |

**Moving around the Designer:** roll the mouse wheel to zoom (with **Ctrl** to go past 100%), and drag with the **right** mouse button to slide the view.

**Seeing it at the right size:** near the top right of the Designer is a menu that says **Fill Screen**. For a whole screen, leave it. For a small piece such as a button, change it to **Desired**, so the outline shrinks to fit. **Screen Size**, beside it, tries other screens.

## How to read a build table

Every screen page has a table like this. One row is one piece.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 2 | Border | `Root` | `Panel` | **Anchors** center<br>**Position** X 28, Y 24<br>content **Padding** 12 |
| 3 | WBP_Text | `Panel` | `Heading` ★ | **Line** `Making` |

Do the rows from top to bottom. For each one:

1. **Drag this.** Type the piece's name in the **Palette**'s search box. Pieces with a `WBP_` name are your own: they're under **User Created**.
2. **Onto.** Drag it into the **Hierarchy** and let go when the row it belongs on lights up. Drop it *on* the name, not between two names. It appears indented below. The first piece goes on the widget's own name at the top of the empty Hierarchy.
3. **Name it.** With the new piece selected, press **F2**, type the name, press **Enter**. ★ means Claude's code looks for that exact name.
4. **Then set.** Find each setting in **Details** and type the value. The search box at the top of Details finds any setting by name. Anything the table doesn't mention, leave alone.

**Order matters.** Pieces in the same box line up in the order they were added, and in the same spot the later one is drawn on top. Wrong place? Drag its name in the Hierarchy.

**Made a mess?** **Ctrl+Z** undoes. **Ctrl+D** makes a copy of a selected piece, settings and all, which is quicker than a new one when two rows are nearly alike. Rename the copy.

## Where each setting is

Details shows two kinds of setting. The group at the very top is called **Slot**, with the parent's kind in brackets: that's *where the piece sits in the box around it*. Everything below is *the piece itself*.

| The table says | Do this |
| --- | --- |
| **Anchors** center (or another place) | In **Slot**, click **Anchors**. A grid of small pictures opens. The [next section](#anchors) says which to click |
| **Alignment** X 0.5, Y 0.5 | In **Slot**. Which point of the piece sits on its position: 0 is its left or top edge, 0.5 its middle, 1 its right or bottom edge |
| **Position** X and Y | In **Slot**. How far from the anchor, in pixels. Minus goes left or up |
| **Size** X and Y | In **Slot**, on a Canvas Panel's pieces only |
| tick **Size To Content** | In **Slot**. The piece grows to fit what's in it, so big text never gets cut off |
| **Padding** 12, or Left 12, Top 8 | In **Slot**. Empty space around the piece. Click the small arrow beside **Padding** to see the four sides. Sides that aren't mentioned are 0 |
| content **Padding** | On a **Border** only. It's further down, under **Content**, not in Slot. The space between its edge and what's inside. It starts at 4 and 2, so type 0 when the table says 0 |
| **Horizontal Alignment** and **Vertical Alignment** | In **Slot**: a row of small buttons (left, center, right, fill). Hover over one to see its name. **Content Horizontal Alignment** is the same thing further down, under **Content** |
| **Size** Fill | In **Slot**, inside a Horizontal or Vertical Box: click **Fill** instead of **Auto**. The piece takes all the room left over |
| **Image Size** X and Y | On an **Image**. Under **Appearance**, open **Brush** with its small arrow |
| **Visibility** Collapsed, Hidden | Under **Behavior**. *Collapsed*: not there, and leaves no gap. *Hidden*: not there, but keeps its place |
| tick **Min Desired Width**, 64 | Tick the box beside the setting's name first, then type |
| flat color, rounded box | [Colors and boxes](#colors-and-boxes) below |

The anchors, then the alignment, then the position: always in that order. Changing the anchors afterwards makes Unreal rewrite the other numbers.

## Anchors

An **anchor** is the spot on the screen a piece holds on to. Screens differ: a TV is wider than a Steam Deck. A panel anchored to the top right corner stays in that corner on both.

Click **Anchors** and look at the pictures. Each is a tiny screen with a mark on it:

- The **nine single spots** (three rows of three, on the left) are the corners, the middles of the edges, and the center. *Top left* is the first, *center* is the middle one, *bottom center* the middle of the third row.
- The **wide marks** stretch from side to side, and the **tall marks** from top to bottom.
- The **last picture, bottom right,** fills the whole screen.

| The table says | Click |
| --- | --- |
| top left, center, bottom right … | That single spot |
| along the bottom | The wide mark at the bottom |
| down the left side | The tall mark at the left |
| fill the screen | The last picture, bottom right |

After a stretching anchor, some boxes in **Slot** change their name: **Position X** and **Size X** become **Offset Left** and **Offset Right**. An offset is the gap to that edge of the screen.

To check you clicked the right one, look at the Designer: a white shape like a flower sits where the anchor is.

## Colors and boxes

Unreal calls the way a box is painted its **brush**.

**Type a color.** Click any colored bar. In the window that opens, find the box for **Hex sRGB** (there are two hex boxes; not the linear one), paste the six letters and numbers such as `101215`, and press **Enter**. If the table gives an **A** (alpha), type that too: 1 is solid, 0 is invisible. A hex value can reset **A** to 1, so type **A** last. Click **OK**.

**A flat color.** On a **Border**: under **Appearance**, set **Brush Color**. On an **Image**: under **Appearance**, set **Color and Opacity**.

**A rounded box.** The table gives a color, the corners and sometimes an outline.

1. Under **Appearance**, click the small arrow beside **Brush** to open it.
2. **Draw As:** choose **Rounded Box**.
3. **Tint:** white, or leave it if it already is. The color goes in the next step, never in both.
4. Set the box's color as above: **Brush Color** on a Border, **Color and Opacity** on an Image.
5. Open **Outline Settings**. **Rounding Type:** choose **Fixed Radius**. (It starts as Half Height Radius, which turns every box into a pill.) When the table says corners **half**, leave it on Half Height Radius: that's how a circle is made.
6. **Corner Radii:** type the number in all four boxes (X, Y, Z, W).
7. **An outline?** Set **Color** and **Width** right there, and leave **Use Brush Transparency** unticked, so a see-through box keeps a solid outline. No outline in the table: **Width** 0.
8. Leave **Margin** at 0. It can spoil a rounded box.

## Seeing it in the game: a test level

You don't need to play the whole game to look at one screen. Make this once. It's only a scratch pad: check the finished screen in `L_Studio`.

1. **File → New Level → Basic → Create.** (An empty level is black, and dark panels don't show on it.) Then **File → Save Current Level As**, open the folder `Content/FeloniousActivity/Maps`, name it `L_ScreenTest`, **Save**.
2. **Window → World Settings.** Set **GameMode Override** to **GameModeBase**, so the game's own HUD stays out of the picture.
3. In the toolbar at the top of the main window, click the Blueprints button (its picture is a few joined boxes) and choose **Open Level Blueprint**.
4. Right-click an empty spot, type `BeginPlay`, choose **Event BeginPlay**. (It may already be there, faded.)
5. Drag from its white pin into empty space, let go, type `Create Widget`, press **Enter**.
6. On that node, click the **Class** box and choose the screen you want to see.
7. Right-click an empty spot, type `Get Player Controller`, press **Enter**. Drag from its blue pin to **Owning Player** on Create Widget.
8. Drag from Create Widget's blue **Return Value**, let go, type `Add to Viewport`, press **Enter**. The white wire joins up by itself.
9. Drag from Get Player Controller's blue pin again, type `Set Show Mouse Cursor`, press **Enter**. Tick its box, and join its white pin after Add to Viewport.
10. **Compile**, **Save**. Press **Play**.

To see another screen, change the **Class** box. A screen looks right here but does nothing: there's no money, plant or phone in an empty level. Press **Shift+Esc** to stop (or **Esc**, before week 3 moves it). Don't commit changes to this level that only switch the class.

**Go back to your own level** afterwards: **File → Open Level**, `L_Studio`.

## Practice: ten minutes

Make `WBP_Practice` as in [Make a widget](#make-a-widget). Then:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Border | `Root` | `Panel` | **Anchors** bottom center<br>**Alignment** X 0.5, Y 1<br>**Position** X 0, Y -48<br>tick **Size To Content**<br>rounded box: color `#101215`, corners 14, outline `#f2b134` width 2<br>content **Padding** 24 |
| 3 | Text | `Panel` | `Hello` | Under **Content**, **Text** `It works` |

Here is row 2 with every click written out:

1. Click in the Palette's search box and type `Border`. Drag **Border** onto `Root` in the Hierarchy.
2. Press **F2**, type `Panel`, press **Enter**.
3. In Details, under **Slot**, click **Anchors**, then the picture with a single mark in the middle of the bottom edge.
4. Open **Alignment** with its small arrow. Type `0.5` in X, press **Tab**, type `1` in Y, press **Enter**.
5. **Position X**: type `0`, **Enter**. **Position Y**: type `-48`, **Enter**.
6. Tick **Size To Content**.
7. Scroll down to **Content**. In **Padding**, type `24`, press **Enter**.
8. Under **Appearance**, open **Brush**. **Draw As:** **Rounded Box**. Open **Outline Settings**. **Rounding Type:** **Fixed Radius**. Type `14` in all four **Corner Radii**. Click the **Color** bar there, paste `f2b134` in **Hex sRGB**, **Enter**, **OK**. **Width:** `2`.
9. Click the **Brush Color** bar, paste `101215` in **Hex sRGB**, **Enter**, set **A** to `1`, **OK**.
10. **Compile**, **Save**.

**It worked if** a dark box with an amber edge sits near the bottom of the dashed outline, in the middle, with your words inside. Change **Screen Size** to something narrow: it stays in the middle.

Delete it when you're done: in the Content Drawer, right-click `WBP_Practice` → **Delete**.

## If it doesn't work

| You see | Try |
| --- | --- |
| The piece won't drop where you want it | Some pieces hold only one thing (Border, Size Box, Button). If it's full, the new piece goes inside the box *in* it. Check the **Onto** column |
| It dropped in the wrong place | Drag its name in the Hierarchy onto the right one |
| No **Anchors** or **Position** in Details | Only pieces directly on a Canvas Panel have them. Check what it's indented under |
| The box is a pill, or a circle | **Rounding Type** is still Half Height Radius. Choose **Fixed Radius** |
| The box is white, or the wrong shade | The color went in the linear hex box, or in both **Tint** and **Brush Color**. Set Tint back to white |
| The outline is as see-through as the box | Untick **Use Brush Transparency** in **Outline Settings** |
| *A required widget binding "X" was not found* when you compile | Claude's code looks for a piece called X, and there isn't one yet. Until you finish the table that's normal: the errors are your list of what's left. At the end, check the spelling, capitals included |
| The same error, but the piece is there | It's the wrong kind of piece (a plain Text where the table says WBP_Text), or its name has a space at the end |
| The settings a page finds in **Class Defaults** | Click **Graph** (top right) first, then **Class Defaults** in the toolbar |
| Two pieces can't have the same name | Names are unique inside one widget. Look for a leftover piece in the Hierarchy |
| Clicking in the Designer selects the wrong thing | Click its name in the Hierarchy instead |
| Clicks don't land, or menus open somewhere else | The editor must be started with `bash Tools/open-editor.sh`. See [Unreal on Linux](../unreal-on-linux.md#when-things-go-wrong) |
