# The room's HUD

A dot to aim with, a prompt such as **E** Pick up phone, and captions. Nothing else is ever on screen while you walk around.

![The room, with no HUD](../../ui/wireframes/v1-01-room-hud.svg)

**Build week:** [3, part 4](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use). **Design:** [screen 1](../../ui/README.md#1-the-rooms-hud). **Needs:** [the widget editor from zero](widget-editor-basics.md) and [the shared pieces](shared-pieces.md). **Time:** two evenings.

You make this one yourself, wiring included. It's the best practice there is: later screens only need the first half.

## Part 1: `WBP_InteractPrompt`

In `UI/`, [make a widget](widget-editor-basics.md#make-a-widget) with the parent **User Widget**, named `WBP_InteractPrompt`. Build:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Vertical Box | the empty **Hierarchy** | `Stack` | Nothing |
| 2 | Border | `Stack` | `PromptPanel` | **Padding** Bottom 6<br>**Horizontal Alignment** Left<br>rounded box: color `#101215`, **A** 0.82, corners 10<br>content **Padding** Left 12, Top 8, Right 16, Bottom 8 |
| 3 | Horizontal Box | `PromptPanel` | `PromptRow` | Nothing |
| 4 | Image | `PromptRow` | `HoldRing` ★ | **Padding** Right 10<br>**Vertical Alignment** Center<br>**Image Size** X 40, Y 40<br>leave the picture empty until [the ring](#part-5-the-ring-that-fills)<br>**Visibility** Collapsed |
| 5 | WBP_KeyHint | `PromptRow` | `Hint` ★ | **Vertical Alignment** Center<br>**Key** `E`<br>**Pad Key** `X`<br>**Words** `Pick up phone` |
| 6 | WBP_Text | `PromptRow` | `ReasonText` ★ | **Padding** Left 16<br>**Vertical Alignment** Center<br>**Line** `Needs soil first`<br>**Color** Faint<br>**Visibility** Collapsed |
| 7 | Border | `Stack` | `FirstUsePanel` ★ | **Horizontal Alignment** Left<br>rounded box: color `#101215`, **A** 0.6, corners 10<br>content **Padding** Left 16, Top 8, Right 16, Bottom 8<br>**Visibility** Collapsed |
| 8 | WBP_Text | `FirstUsePanel` | `FirstUse` ★ | **Line** `Esc or right click puts it back`<br>**Role** Small<br>**Color** Quiet |

The names here matter to *you*: the wiring below uses them. **Compile**, **Save**.

**`Hint` with every click:** drag **WBP_KeyHint** from **User Created** in the Palette onto `PromptRow`. **F2**, `Hint`, **Enter**. In Details under **Slot**, click the middle button beside **Vertical Alignment**. Lower down, type `E` in **Key**, `X` in **Pad Key** and `Pick up phone` in **Words**.

### Wire it: show and hide

1. Click **Graph** (top right).
2. In **My Blueprint** on the left, click the **+** beside **Functions**. Name it `ShowPrompt`.
3. With it selected, in Details click the **+** beside **Inputs** five times and set them:

   | Name | Type |
   | --- | --- |
   | `Key` | Text |
   | `PadKey` | Text |
   | `Verb` | Text |
   | `Reason` | Text |
   | `CanUse` | Boolean |

4. From **My Blueprint → Variables**, drag `Hint` into the graph, choose **Get**. Drag from its blue pin, let go, type `Set Hint`, **Enter**. Join the white wire from the purple **ShowPrompt** node to it, and `Key`, `PadKey` and `Verb` to its **Key**, **Pad Key** and **Words**.
5. Drag from `Hint` again: `Set Faint`. Join the white wire on. Drag from **CanUse**, type `NOT`, choose **NOT Boolean**, and join its result to **Faint**.
6. Drag `ReasonText` in with **Get**: `Set Line`. Join the white wire, and the **Reason** input to **Line**.
7. Drag from `ReasonText` again: **Set Visibility**. Drag back from its **In Visibility** pin, type `Select`, **Enter**. Join **CanUse** to **Index**. Set **True** to **Collapsed** and **False** to **Not Hit-Testable (Self Only)**.
8. Right-click an empty spot: **Set Visibility** (the one with **Target is Widget** and *self* on its Target). **In Visibility:** **Not Hit-Testable (Self & All Children)**. Join the white wire.
9. Another function, `HidePrompt`, with one node: **Set Visibility** on *self*, **Collapsed**.
10. **Compile**, **Save**.

**A piece isn't in the Variables list?** In the Designer, click it and tick **Is Variable** at the very top of Details.

## Part 2: `WBP_CaptionLine` and `WBP_Captions`

One caption, then the stack that holds them.

1. In `UI/`, make `WBP_CaptionLine` (parent **User Widget**):

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Border | the empty **Hierarchy** | `Box` ★ | rounded box: color `#101215`, **A** 0.75, corners 14<br>content **Padding** Left 24, Top 14, Right 24, Bottom 14 |
| 2 | Vertical Box | `Box` | `Rows` | Nothing |
| 3 | WBP_Text | `Rows` | `Speaker` ★ | **Line** `LENNY`<br>**Role** Small<br>**Color** Amber<br>tick **Bold** |
| 4 | WBP_Text | `Rows` | `Line` ★ | **Line** `Would you take $62? I found a coupon. It's for soup, but it's the spirit of the thing.`<br>**Role** Caption<br>**Wrap At** 620 |

2. In its **Graph**, right-click → type `Add Custom Event` → **Enter**. Name it `Start`. In Details add three **Inputs**: `SpeakerName` (Text), `Words` (Text), `Seconds` (Float).
3. From `Speaker`: **Set Line** with **SpeakerName**. From `Line`: **Set Line** with **Words**. Join both with the white wire.
4. Then **Delay**, with **Seconds** joined to **Duration**. From **Completed**: **Remove from Parent**, on *self*. **Compile**, **Save**.
5. In `UI/`, make `WBP_Captions` (parent **User Widget**). It's one empty box that the captions drop into:

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Vertical Box | the empty **Hierarchy** | `Lines` ★ | tick **Is Variable**, at the very top of Details |

6. In its Graph, add a **Custom Event** named `ShowLine` with the same three inputs: `SpeakerName`, `Words`, `Seconds`. It has to be an event, not a function: a function can't wait.
7. Join on: **Create Widget** (**Class** `WBP_CaptionLine`, **Owning Player** from **Get Owning Player**). Then drag `Lines` in with **Get**, and from it **Add Child to Vertical Box**, with Create Widget's **Return Value** as **Content**.
8. From **Add Child**'s blue **Return Value**: **Set Horizontal Alignment**, **Center**. Again from it: **Set Padding**, **Bottom** 8.
9. From Create Widget's **Return Value**: `Start`, with the three inputs joined.
10. **No more than two at once.** Before Create Widget, put a **Branch**. Its **Condition**: `Lines` → **Get Children Count** → **>=** `2`. On **True**: `Lines` → **Remove Child At**, **Index** 0, then on to Create Widget. On **False**: straight to Create Widget.
11. **Compile**, **Save**.

Two boxes at once, each of up to three lines, is what fits: with more, captions climb over the look-at prompt. At the largest text even two are too many, so in week 23 ask Claude to keep only one when Text size is Largest.

## Part 3: `WBP_HUD`

In `UI/`, make `WBP_HUD` (parent **User Widget**):

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Dot` ★ | **Anchors** center<br>**Alignment** X 0.5, Y 0.5<br>**Position** X 0, Y 0<br>**Size** X 10, Y 10<br>rounded box: color `#f3f1ec`, **A** 0.8, corners 5 |
| 3 | WBP_InteractPrompt | `Root` | `Prompt` ★ | **Anchors** center<br>**Position** X 28, Y 24<br>tick **Size To Content**<br>**Visibility** Collapsed |
| 4 | WBP_Captions | `Root` | `Captions` ★ | **Anchors** bottom center<br>**Alignment** X 0.5, Y 1<br>**Position** X 0, Y -48<br>tick **Size To Content** |

Then click `Root` in the Hierarchy and set **Visibility** to **Not Hit-Testable (Self & All Children)**, so the HUD never catches a click meant for the phone or a menu.

**Compile**, **Save**. In the Designer you see only the dot, which is right.

## Part 4: Put it on the screen

This is steps 4 and 5 of the week. In your player controller Blueprint (in `Core/`):

1. **Event BeginPlay** → **Branch**, with **Is Local Player Controller** as the **Condition**. (That's the name on the node; the week calls it Is Local Controller, which works too.)
2. **True** → **Create Widget**, **Class** `WBP_HUD`, **Owning Player**: right-click → **Get a reference to self**.
3. Right-click its **Return Value** → **Promote to Variable**, named `HUD`. Then **Add to Viewport**, from the new node's blue output pin.
4. Then **Set Timer by Event**: **Time** 0.1, **Looping** ticked. Drag from its red **Event** pin → **Add Custom Event**, named `LookForPrompt`.
5. From `LookForPrompt`, follow [the week's step 5](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use) up to where you have the **Use Prompt** struct. Right-click its pin → **Split Struct Pin** to get **Verb**, **Action**, **Can Use Now** and **Reason**.
6. **Which key?** From **Action**, a **Switch on Name** with these pins, each going to its own `ShowPrompt` (drag `HUD` in → get **Prompt** → `ShowPrompt`):

   | Action | Key | PadKey |
   | --- | --- | --- |
   | `UseHeld`, `HoldUse` | `Left mouse` | `RT` |
   | `Adjust` | `Wheel` | `D-pad` |
   | Default (everything else) | `E` | `X` |

   Join **Verb**, **Reason** and **Can Use Now** to each.
7. When nothing usable is in reach, or **Verb** is empty (**Is Empty (Text)**): `HidePrompt`.
8. **Only when it changes.** Before step 6, compare the hit actor, **Action**, **Can Use Now** and **Verb** (**Equal, Case Sensitive (Text)**) with variables that hold the last ones (`LastTarget`, `LastAction`, `LastCanUse`, `LastVerb`). All the same: stop there. Otherwise set all four and carry on.

**Too many wires?** Steps 5 to 8 are a fair thing to hand over: *"Wire the look-at prompt in my player controller as docs/guides/demo-screens/room-hud.md part 4 describes, and explain it to me."*

## Part 5: The ring that fills

A hold needs to show it's working. The ring is a small **material**: a picture made of math. Do this after the prompt works, or leave it to week 8, when pouring needs it.

1. In `UI/Common`, right-click → **Material**, named `M_HoldRing`. Open it.
2. Click an empty spot in the graph. In Details: **Material Domain: User Interface**, **Blend Mode: Translucent**.
3. Right-click in the graph → type `Custom`, choose **Custom**. Click it. In Details, set **Output Type** to **CMOT Float 1**, open **Inputs**, name the first `UV`, click **+** and name the second `Fill`. In **Code**, paste:

   ```hlsl
   float2 p = UV - 0.5;
   float a = frac(atan2(p.x, -p.y) / 6.2831853);
   float r = length(p);
   return (r > 0.36 && r < 0.48 && a < Fill) ? 1.0 : 0.0;
   ```

4. Right-click → **TextureCoordinate**, and join it to **UV**.
5. Right-click → **ScalarParameter**, named `Fill`, **Default Value** 0.7. Join it to **Fill**.
6. Hold **3** and click in the graph: a color. Double-click it, paste `f2b134` as **Hex sRGB**, **OK**. Join it to **Final Color**.
7. Join the Custom node's output to **Opacity**. **Apply**, **Save**. The preview shows most of an amber ring, starting at the top and going clockwise.
8. In `WBP_InteractPrompt`, click `HoldRing`. Under **Brush**, set **Image** to `M_HoldRing`.
9. A function `SetHold` with one input, `Fraction` (Float): `HoldRing` → **Get Dynamic Material** → **Set Scalar Parameter Value**, **Parameter Name** `Fill`, **Value** from **Fraction**. Then `HoldRing` → **Set Visibility**, with a **Select** on **Fraction > 0**: True **Not Hit-Testable (Self Only)**, False **Collapsed**.
10. Ask Claude: *"Call SetHold on WBP_InteractPrompt while a hold runs, from 0 to 1, and 0 when it stops, on the player's own PC only."*

## Look at it alone

Set [`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level)'s **Class** to `WBP_HUD`. After **Add to Viewport**, from Create Widget's **Return Value** get **Captions** and call `ShowLine` with `LENNY`, `Good evening. It's me. From the knock.` and `5`; get **Prompt** and call `ShowPrompt` with `E`, `X`, `Plant a seed`, `Needs soil first` and **CanUse** unticked. Play: the dot, a greyed prompt with its reason, and a caption that leaves after five seconds.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Key_LMB` and `T_Key_Wheel` fit the prompt's **Picture**; ask Claude to choose it from the key. `T_Icon_HoldRing`, 16 by 16, can take the dot's place when something is in reach, and at 40 by 40 it lines up with the filling ring: the material uses the same thickness.

## If it doesn't work

| You see | Try |
| --- | --- |
| No dot | Its **A** is 0, or it's off the anchor: **Position** 0, 0 and **Alignment** 0.5, 0.5 |
| The prompt sits in the top left corner | Set **Anchors** first, then **Position** again |
| The caption is one very long line | **Wrap At** 620 is missing on `Line` |
| Captions never leave | **Remove from Parent** must be on *self* in `WBP_CaptionLine`, after the Delay |
| The prompt flickers | The *only when it changes* check is missing (part 4, step 8) |
| The ring is a square | **Material Domain** isn't User Interface, or the Custom node goes to **Final Color** instead of **Opacity** |

More in [week 3's own table](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use). **Done when** it passes that week's list: it covers this screen.
