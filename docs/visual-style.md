# Visual style guide

How version one looks, and why: its colors, its three fonts, and how the room says things without a meter on the screen. Everything on one page:

![One page with the room at four hours, its colors, the plant and other signs in the room, the screens, the three fonts, and how the colors look to somebody who can't tell red from green](visual-style.svg)

The shapes on it stand in for the models. The colors are worked out from the planned lights, not taken from Unreal, where nothing here has been tried yet.

## The look in five words

**Worn, cramped, lived-in, muted, lamp-lit.** One cheap room, one bulb, and a closet that glows. Nothing is shiny or new except the plant.

The words come from the art plan. They and the colors below are what every page now uses, and they stay open until the director has looked at the sheet and says yes or changes them.

- **The closet is the brightest thing in the room at night.** Your eye goes to the plant first.
- **The plant is the only strong green.** Screens never use green, so a strong green always means the plant.
- **The room is warm and the screens are near-black.** You always know which one you're looking at.
- **Gray boxes stay until the fun check.** This page gives them the right colors and light. It doesn't ask for finished art.

## Colors on a screen

Five do nearly all the work. The full list, with every gray in between, is [visual-style.csv](visual-style.csv).

| Color | Hex | It means | It always comes with |
| --- | --- | --- | --- |
| Night | `#0d0e10` | The back of a screen. Panels are a touch lighter, `#101215` | |
| Paper white | `#f3f1ec` | Words. Second lines are `#a7adb6`, labels and greyed reasons `#9299a6` | |
| **Amber** | `#f2b134` | **Look here:** the chosen button, what you chose, who's talking, a new text, rent day | A thick ring, a bar, a name in capitals, a number, a $ |
| **Blue** | `#6fb7e9` | **Good news:** money in, saved, sold | A + or a check mark |
| **Red** | `#e8836b` | **Bad news:** a refused name, a missed order | The words that say what's wrong |

- **Keep amber rare.** One ring, for the button Enter will press, and at most two other amber things. The scale has the most: a bar under the bag size and one under the grab size you chose.
- **Paper is the exception.** Notes and labels are `#eee7d8` with dark ink, `#26221c`.
- **Words always have a panel, a card or a full dark screen behind them.** On those, every color of text passes 4.5 to 1, the usual line for easy reading. The closest is 4.7.

### Panels over the room

A panel with the room behind it is **88% solid**. The window at noon is nearly white, and at 60%, where one page had it, the second lines disappeared in front of it. At 88% every text color can still be read against pure white.

Captions start at 75%, because the player can change that one in the settings. So captions only use paper white and amber, which can still be read there. They get to 4.5 in front of a white window.

A menu over the room darkens it by half or more first. **That isn't enough for words:** at 65% dark, small gray words in front of the window only get to 3.1. So they still go on a card.

### Shapes

| What | How round the corners are |
| --- | --- |
| Key caps | 6 |
| Buttons and prompts | 10 |
| Panels | 14 to 16 |
| Dialogs | 20 |
| Text bubbles | 22 |

All buttons look the same. The amber ring says which one Enter will press.

## Colors in the room

These are the paints, as the numbers to type in Unreal. They look dull in the color window on purpose: [the lights](level/room-lighting.md) do the rest.

| Paint | R, G, B | On |
| --- | --- | --- |
| Old cream | 0.50, 0.46, 0.40 | Walls |
| Dull white | 0.60, 0.58, 0.54 | Ceilings |
| Worn brown | 0.22, 0.15, 0.10 | Floors |
| Gray-brown | 0.35, 0.33, 0.30 | The table, counter and shelves |
| Off-white | 0.60, 0.59, 0.55 | Doors, fridge, mattress |

The same wall is pale at noon and deep orange at 9 p.m. That's the room's clock, so don't paint anything orange to make it "warmer". The bulb does that.

### The plant

| Part | R, G, B | What else changes |
| --- | --- | --- |
| Healthy leaf | 0.055, 0.15, 0.03 | |
| Sick leaf | 0.36, 0.28, 0.06 | The leaves sag |
| Burnt tip | 0.05, 0.025, 0.01 | The tips curl up, unless the leaf already hangs |
| Stem | 0.075, 0.14, 0.04 | |
| Bud | 0.13, 0.25, 0.10 | |

- **Dark on purpose.** The lamp is so strong that a normal leaf green turns nearly white under it. The gray-box plant had that problem and has been repainted. Nothing on the plant should be much brighter than the bud.
- **Sick is pale, not just yellow.** Somebody who can't tell red from green sees a dark yellow leaf and a green one as almost the same. A paler yellow is about twice as easy to tell apart.
- **The lamp sets the limit.** These colors are for the best lamp height, 40 cm. At 25 cm everything gets brighter, and healthy and sick leaves come closer together. The sag matters most there.
- **In version one, yellow means low health,** whatever caused it. Hunger is switched off until later.

### The soil

Dry is pale brown, `0.27, 0.195, 0.13`. Wet is nearly black, `0.035, 0.02, 0.012`, and shines a little. The two stay far apart for everybody, even in black and white, because one is so much lighter than the other.

### Things that light up

The scale's display is pale green-gray, `0.56, 1.0, 0.51` at Brightness 4.6, with dark digits, `#1d2a1b`. It's lit so you can read it at night with the bulb off. It belongs to the scale, so don't use it on the game's own screens.

## How the room shows information

Before adding anything to the screen, ask whether the room could say it. In version one it says all of this:

| You want to know | The room shows it with | So it never depends on color |
| --- | --- | --- |
| What time it is | The wall clock, the light through the window | The clock's hands |
| Is the plant thirsty? | Pale soil | The leaves hang |
| Did I pour too much? | Dark, shiny soil | A drip and a puddle |
| Is it sick? | Pale yellow leaves | They sag |
| Is the lamp too close? | Dark tips | The tips curl up |
| Is it ready? | Fat buds | Their size and shape |
| How much money is there? | The jar | How full it is |
| Did somebody text? | The phone's screen lights up | It rattles on the table |
| Is somebody at the door? | A knock | The door shakes in its frame, and a caption says so |
| What does the bag weigh? | The scale's display | It's a number |
| Which bag is this? | Your handwriting on the label | It's a name |

Four rules hold for all of them, and for anything added later:

1. **Never by color alone.** A shape, a size, a movement or a word says it too.
2. **Never by sound alone.** The room moves or lights up at the same moment.
3. **What you did shows twice:** where you did it, and in the day's summary.
4. **Nothing flashes** more than three times a second.

[Settings and accessibility](settings-and-accessibility.md#what-the-room-tells-you-checked-cue-by-cue) checks each cue one by one, for players who can't hear or can't tell colors apart. What does go on a screen is in [Screens and HUD](ui/README.md).

## Fonts

Three fonts, one voice each.

| Font | Whose voice | Where |
| --- | --- | --- |
| **Inter** | The game's | Buttons, prompts, captions, texts from customers, every number |
| **JetBrains Mono** | The landlord's, and machines' | MGMT's texts, the notes, the scale's digits |
| **Caveat Brush** | Ash's hand | The name on a bag |

Caveat Brush was picked over four other handwriting fonts because it's thick, like a marker, so it can still be read on a Steam Deck. Its capital I, small l and 1 also look different from each other.

It has no Cyrillic or Greek letters. JetBrains Mono and Inter do. For any letter a font is missing, use Inter.

### Sizes

Sizes are for a 1920 × 1080 screen. A Steam Deck shows them at about 74%.

| Role | Size | For |
| --- | --- | --- |
| Small | 20 | Times, key names, second lines. **Nothing is smaller** |
| Body | 24 | Anything you're meant to read |
| Caption | 28 | Captions, numbers in a list. **Handwriting starts here** |
| Title | 40 | The top of a screen |

[Text size](settings-and-accessibility.md#text-size) has the measurements behind these, and how they grow at the player's largest setting.

### Licenses

All three can be used in a game that's sold. They're free, and nothing was bought. Each license was read at its source on 22 December 2026.

| Font | Version | From | License |
| --- | --- | --- | --- |
| Inter | 4.1 | [rsms/inter](https://github.com/rsms/inter/releases/tag/v4.1) | SIL Open Font License 1.1 |
| JetBrains Mono | 2.304 | [JetBrains/JetBrainsMono](https://github.com/JetBrains/JetBrainsMono/releases/tag/v2.304) | SIL Open Font License 1.1 |
| Caveat Brush | 1.096 | [google/fonts](https://github.com/google/fonts/tree/main/ofl/caveatbrush) | SIL Open Font License 1.1 |

[The license](https://openfontlicense.org/ofl-faq/) asks for two things:

- **The license text goes along with the fonts.** Each one is beside its font in `SourceArt/UI/Fonts/`, and `Tools/package-game.sh` copies them into every build.
- **Nobody sells the fonts by themselves.** Selling a game that has them inside is fine.

A new font needs the same: a license that allows selling a game with it, read at the source, saved beside the font as `Name-License.txt`, and a row in `SourceArt/asset-log.csv`.

### Fonts on things in the room

The bag's label and the scale's digits are **Text Render** pieces: words standing in the 3D room. They can't use the fonts from the screens. They need a second copy, made another way.

**Leave this until after the fun check.** Until then the label and the digits use Unreal's own font, and everything works. Nobody has tried these steps on Linux, and the guides they come from ([one](https://www.stevestreeting.com/2025/05/23/creating-distance-field-fonts-in-unreal-engine-5/), [two](https://forums.unrealengine.com/t/how-to-make-clean-big-text-renderers-with-custom-fonts/328859)) are for Windows. Step 5 is where it may stop.

1. Install the font on your PC: in Dolphin (the file manager), open the project's folder, then `SourceArt/UI/Fonts`. Double-click `CaveatBrush-Regular.ttf` and click **Install**. Close Unreal and open it again.
2. In the Content Drawer, open `UI/Common/Fonts`, right-click → **New Folder**, named `World`. Open it. (No `Fonts` folder yet? Do [the game's own fonts](guides/demo-screens/shared-pieces.md#optional-the-games-own-fonts) first.)
3. Drag `CaveatBrush-Regular.ttf` from Dolphin into `World`. When Unreal asks whether to make a new **Font** as well, choose **Yes**. Don't duplicate the font you made for the screens: a duplicate can't be updated in step 7.
4. You now have a Font and a Font Face. Rename the **Font** to `Font_Handwritten_World` and double-click it.
5. In Details, set **Font Cache Type** to **Offline** and answer **Yes**. A window should open where you choose **Caveat Brush**, size **48**. **If no window opens, or the setting jumps back,** stop here, delete the `World` folder and tell Claude: *"Offline fonts don't work in the Linux editor. Make the bag's label from WBP_BagLabel in a Widget Component instead, with a material that takes the room's light."*
6. Still in Details, open **Import Options** and set:
   - **Texture Page Width** and **Texture Page Max Height** to `1024`
   - **Unicode Range** to `0020-017F`, so names with é or ł keep those letters
   - tick **Use Distance Field Alpha**, which keeps the edges sharp close up
7. **Save** and close the window. In the Content Drawer, right-click `Font_Handwritten_World` → **Reimport**. The settings do nothing until you do.
8. Open `BP_Baggie`, click the label's Text Render, and in Details set **Font** to `Font_Handwritten_World`. **Compile**, **Save**.
9. For the scale's digits, do the same with `JetBrainsMono-Bold.ttf`, named `Font_Typewriter_World`, on the scale's Text Render.

**When it's right:** the bag's name looks written with a marker, both in your hand and in the scale's close-up.

| You see | Try |
| --- | --- |
| The words vanished | **Font Cache Type** isn't **Offline**, or you skipped **Reimport** |
| Little boxes instead of some letters | **Unicode Range** is empty or mistyped. Set it again, then **Reimport** |
| Gibberish or solid shapes | Untick **Use Distance Field Alpha**, then **Reimport** |
| None of that works | Set the Text Render's **Font** back to what it was, and tell Claude what you saw |

**How big it has to be:** on a Steam Deck, about 1.4 cm tall for every meter you read it from. A bag's label is only 3.2 cm tall, so it's made for your hand and the scale's close-up, not for reading across the room.

## For people who can't tell red from green

That's about 1 man in 12. The bottom of the sheet shows the colors as they see them. There's no colorblind mode to switch on, because the colors work for everybody.

How far apart two colors look. About 2 is the least anybody notices, and this project asks for 30 between screen colors that mean different things:

| | Most people | Can't see green light | Can't see red light |
| --- | --- | --- | --- |
| Good and bad | 77 | 69 | 54 |
| Look here and bad | 46 | 35 | 49 |
| Look here and good | 103 | 103 | 100 |
| Healthy and sick leaf | 30 | 19 | 23 |
| Healthy leaf and burnt tip | 63 | 33 | 43 |

A sick leaf is the closest pair, which is why it also sags. With the lamp at 25 cm it drops from 19 to 13. The screen drawings, the icons and the browser version of the game use the same colors.

## Changing a color

1. Tell Claude which color and what's wrong with it, such as *"the red is too pink"*. A screenshot helps.
2. Claude changes it once, in [visual-style.csv](visual-style.csv), and runs `python3 Tools/make-style-sheet.py`. That measures the new color and names the pages, drawings and scripts that still have the old one.
3. Look at the sheet again.

`bash Tools/check-repo.sh` runs the same check before every push. It reads the screen guides, the plant and lighting pages, the icons, the screen drawings and the browser version. It also looks for thin panels, words with no panel, and fonts without the right license. A color on any other page is for whoever writes it to check.

**Adding something new?** Use a color, a size and a corner that's already here. If nothing fits, that's worth a question first.

## What was settled

Pages had grown their own answers. These were the differences, and what every page says now:

| It was | Now |
| --- | --- |
| Panels from 60% to 85% solid, depending on the page | 88%, measured against a white window |
| The pause menu's words and the title screen's version number lay straight on the room | Each has a card or a panel |
| A new text's number was red on some screens and amber on others | Amber. A text isn't bad news |
| One button on a screen was brighter than the others | All alike. The amber ring does that job |
| A sick plant had "spots" on one page and none anywhere else | No spots. Its leaves sag |
| Sick leaves were dark yellow | Pale yellow, so they stand out for everybody |
| Burnt tips only changed color, and barely showed on small leaves | They go fully dark on every leaf, and curl up too |
| A bag's size was written four ways | `an eighth`, the table's own words |
| The bag's name had no handwriting font | Caveat Brush |

## What hasn't been tested

- **All of it, in Unreal.** The first real look is in build weeks 5 to 7, when the plant stands under the lamp. Take a screenshot in black and white too: every state of the plant should still be clear.
- **Fonts on things in the room,** on Linux.
- **A real Steam Deck,** and somebody who really is color-blind. The numbers come from a standard simulation of how they see.
