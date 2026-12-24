# Demo screens: building them in Unreal

How to build each of version one's 12 screens in Unreal's widget editor, piece by piece, for someone who has never opened it. The [screen design](../../ui/README.md) says what each screen shows and why. The [build weeks](../build-weeks/README.md) say when to build it, what Claude makes, and how to test it. These pages fill the gap between the two: which piece to drag where, what to call it, and what to type into it.

> **Written ahead, not yet tried in Unreal.** Nobody has built these screens yet. The sizes and positions were drawn as a mock-up on a web page, with the same boxes inside boxes, and checked at 1920 × 1080, at a Steam Deck's shape, and with the largest text: everything fits or scrolls. The same goes for [text as long as another language gets](../../translation/README.md#the-stretched-text-test). What only the editor can show is listed under [what nobody has tested](#what-nobody-has-tested). If a button or a menu has another name on your screen, tell Claude and fix the page together.

## Start here

Do these two before the first screen, in build week 3:

1. **[The widget editor from zero](widget-editor-basics.md)** (about an hour): what the panels are, how to follow a build table, and one practice widget.
2. **[Shared pieces](shared-pieces.md)** (an evening): the text, the button, the key hint and the row that every screen is made from.

## Then one screen at a time

Build each screen in its week, not before. Nothing here needs finished art; [the icons](../../ui/icons.md) are optional.

| Order | Screen | Build week | Pieces |
| --- | --- | --- | --- |
| 1 | [The room's HUD](room-hud.md) | [3](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use), part 4 | 4 small widgets |
| 2 | [Pause](pause.md) | [3](../build-weeks/weeks-01-04.md#week-3-pick-up-and-use), part 7 | 1 |
| 3 | [The scale and the bags](scale.md) | [11 and 12](../build-weeks/weeks-10-13.md#weeks-11-and-12-the-scale-and-the-bags) | 1 |
| 4 | [Name your product](name-your-product.md) | [13](../build-weeks/weeks-10-13.md#week-13-name-your-product) | 2 |
| 5 | [The phone](phone.md) | [14](../build-weeks/weeks-14-18.md#week-14-the-phone-buzzes-with-orders) | 5 |
| 6 | [At the door](door.md) | [17](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling) | 1 |
| 7 | [Your price](price.md) | [17](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling) | 1, plus a row |
| 8 | [Reading a note](note.md) | [18](../build-weeks/weeks-14-18.md#week-18-the-cash-jar), part 2 | 1 |
| 9 | [Evicted](evicted.md) | [19](../build-weeks/weeks-19-22.md#week-19-weekly-rent) | 1 |
| 10 | [End of the day](end-of-the-day.md) | [20 and 21](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) | 2 |
| 11 | [Title screen](title.md) | [20 and 21](../build-weeks/weeks-19-22.md#weeks-20-and-21-end-the-day-summary-sleep-and-save) | 2 |
| 12 | [Settings](settings.md) | [23](../build-weeks/weeks-23-26.md#settings-before-the-testers-come) | 2 |

## Who does what

- **Claude** writes the working parts in C++ first, from the week's prompt. Each screen page has one extra sentence to paste with it, so its code looks for your pieces by the names in the table.
- **You** place the pieces, name them and set how they look. Names marked ★ are the ones Claude's code looks for: spell them exactly, capitals included.
- **The words in the tables are examples.** `$62` and `Lenny` are there so you can see the size of things while you build. The game writes the real ones over them. Button labels are the exception: those stay as typed.

## What nobody has tested

- **Every click in the 5.9 editor.** Menu paths come from Epic's pages where they cover it. These come from memory, and each page says what to try if they look different: the screen-size menu in the Designer, the layout of the **Anchors** pictures, and where **Reparent Blueprint** sits in the File menu.
- **Claude's C++ classes.** The prompts describe them; the code gets written, built and tested on your PC.
- **A Steam Deck and a gamepad.** The tables include gamepad buttons so they're ready, but version one is played with keyboard and mouse.

## Where this comes from

Checked against Epic's documentation and forums in December 2026:

- [Creating widgets](https://dev.epicgames.com/documentation/en-us/unreal-engine/widget-blueprints-in-umg-for-unreal-engine) and [UMG best practices](https://dev.epicgames.com/documentation/en-us/unreal-engine/umg-best-practices-in-unreal-engine): the panels of the editor, and events rather than bindings.
- [Color picker](https://dev.epicgames.com/documentation/en-us/unreal-engine/color-picker-in-unreal-engine): the hexadecimal sRGB box, and **Alpha**.
- [Rounded box corners](https://forums.unrealengine.com/t/when-creating-a-rounded-box-in-a-ui-blueprint-have-the-default-be-fixed-radius-instead-of-half-height-radius/2729724): a new rounded box starts as **Half Height Radius**, which makes a pill until you change it, and a [bug up to 5.6](https://forums.unrealengine.com/t/ue-4-x-5-6-0-bug-umg-brush-margin-can-corrupt-the-draw-as-rounded-box/2635500) where the brush's **Margin** spoils one.
- [Scroll Box](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/UMG/UScrollBox): **Scroll When Focus Changes**.
