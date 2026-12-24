# The icons

Twenty small pictures for version one's [screens](README.md): drawn from code, white on a clear background, ready to import. A widget gives them their color.

**Status:** drawn, not tried in Unreal yet. The import settings below come from Epic's docs and players' reports on the Unreal forums, not from a test in this project, so do the check at the end the first time.

![Every icon, large and at its real sizes, then in use with and without color](icons.svg)

## What each one is for

| File | Looks like | Where it goes | Image Size |
| --- | --- | --- | --- |
| `T_Icon_Dot` | A filled circle | The aiming dot, the unread badge, the week's dots | 10, 32, 24 |
| `T_Icon_HoldRing` | A thick ring | Around the prompt while a key is held; also around the aiming dot when something is in reach | 40, 22 |
| `T_Icon_Alert` | A triangle with an exclamation mark | Beside a greyed reason ("Needs soil first") or a refused name | 24 |
| `T_Key_LMB` | A mouse, left button filled | "Pour", "Add" | 34 |
| `T_Key_RMB` | A mouse, right button filled | "Take back" | 34 |
| `T_Key_Wheel` | A mouse, wheel and up and down arrows | Lamp height, "Grab size", price | 34 |
| `T_Key_Mouse` | A mouse with arrows all round | "Look", on the pause screen | 34 |
| `T_Icon_Texts` | A speech bubble | The Texts app | 64 |
| `T_Icon_Price` | A price tag with a $ | The Price app | 64 |
| `T_Icon_Back` | An arrowhead pointing left | Back to the list on the phone; the choice before, in Settings | 28 |
| `T_Icon_Forward` | An arrowhead pointing right | The next choice, in Settings | 28 |
| `T_Icon_Plus`, `T_Icon_Minus` | A plus, a minus | One step up or down in price | 28 |
| `T_Icon_Handful` | A heap of buds in a cupped hand | The biggest grab at the scale | 28 |
| `T_Icon_Pinch` | Two fingertips closing on a bud | The middle grab | 28 |
| `T_Icon_Crumb` | Three loose crumbs | The smallest grab | 28 |
| `T_Icon_Check` | A check mark | Saved, the bag size you picked, an order that sold | 24 |
| `T_Icon_Cross` | An X | An order that was declined, missed or walked away | 24 |
| `T_Icon_Ring` | A thin ring | Around today, in the week's dots | 36 |
| `T_Icon_RentDay` | A dot with a $ cut out | Rent day, in the week's dots | 32 |

An icon goes beside its words, never in place of them. Good and bad news keep their colors (blue and red), and the check and the cross say the same thing without them.

**Not in the set, on purpose:**

- **Letter keys** (E, Esc, F): a text on a **Border** with a **Rounded Box** brush, because players will be able to change their keys later.
- **Gamepad buttons:** the same, with rounder corners. Drawn ones come with controller support in version 6.
- **Later versions' apps:** voicemail, calendar and notes come with version 3.

## Import them

Do this with feature 2, the first one that needs an icon (week 3). All twenty at once takes about five minutes.

1. In the Content Drawer, open `Content/FeloniousActivity/UI` and make a folder called `Icons`.
2. In your file manager, open `SourceArt/UI/Icons`, select the 20 PNG files and drag them into it. Leave the `Vector` folder behind: those are the originals, and UMG's Image widget can't show them.
3. Select all 20 in the Content Drawer, right-click, and choose **Asset Actions → Edit Selection in Property Matrix**. Set these for all of them together:

   | Setting | Value | Why |
   | --- | --- | --- |
   | **Compression Settings** | UserInterface2D (RGBA) | The usual compression leaves blocky edges on icons |
   | **Texture Group** | UI | Quality presets for the 3D world then leave them alone |
   | **Mip Gen Settings** | SimpleAverage | The icons are shown much smaller than they're stored. The UI group makes no smaller copies by default, and [players report](https://forums.unrealengine.com/t/mip-maps-for-ui-advantages-and-disadvantages/247273) jagged edges without them |
   | **Never Stream** | On | Stops an icon from showing blurry while Unreal loads it |

4. **Save All.**

If the menu doesn't have the Property Matrix, open one texture and set the four there, then do the rest as you need them.

## Use one

1. Add an **Image** to the widget. Under **Brush**, set **Image** to the icon and **Image Size** to the number in the table, for both X and Y.
2. Set **Color and Opacity** to one of the [colors](../demo/settings-and-accessibility.md#color): `F3F1EC` for normal, `9299A6` for greyed, `F2B134` for focus, rent and a new text, `6FB7E9` for good, `E8836B` for bad. Paste it into the color picker's **Hex sRGB** box.
3. When the player picks a bigger text size, multiply **Image Size** by the same amount as the text, so a prompt's key grows with its words.

**The ring that fills.** `T_Icon_HoldRing` is the whole ring. Filling it takes a small material that shows only part of it, starting from the top. Its line runs from 36% to 48% of the picture's width, measured out from the center.

## Check it

- Put `T_Icon_RentDay`, `T_Key_LMB` and `T_Icon_Pinch` in a test widget at the sizes in the table and press **Play** at 1920 × 1080. Edges should be smooth, with no dark outline.
- Change the play window to 1280 × 800, the Steam Deck's size. You should still read the $, see which mouse button is filled, and see the bud between the fingertips.
- If the edges look jagged, Mip Gen Settings didn't take: open that texture and check it.

## Change one

Icons are described in [`Tools/make-icons.py`](../../Tools/make-icons.py) as a few shapes each on a 128 × 128 grid. Ask Claude for the change, or edit the numbers, then run:

```text
python Tools/make-icons.py
```

It redraws the PNGs, the vector files and the picture on this page. It stops with an error if any line would be thinner than 1.3 pixels on a Steam Deck, or if two icons would look too much alike there. Then right-click the texture in Unreal and choose **Reimport**.

The PNGs are 128 × 128, and 256 × 256 for the two apps, which are shown bigger. That keeps them sharp on a 4K screen, where Unreal draws everything at twice the size.
