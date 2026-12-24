# Your price

A page on the phone: a big number, a slider, and what each bag would cost.

![Phone: your price](../../ui/wireframes/v1-03-phone-price.svg)

**Build week:** [17](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling), step 2. **Design:** [screen 3](../../ui/README.md#3-the-phone-your-price). **Needs:** [the phone](phone.md). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> Find WBP_PhonePrice's pieces by the ★ names in docs/guides/demo-screens/price.md with BindWidget, and wire them: the slider, Minus, Plus, the wheel and Shift with the wheel change only the page's own number (the wheel changes the price wherever the mouse is on this page and never scrolls it; the right stick and moving the focus scroll) and the rows in BagRows (a WBP_InfoRow per bag size: name and grams, your price, street price). SetPrice sends one Request Set Price. NowPrice shows what the server's view says. The limits and the step come from DT_GameRules. The words are the rows Price_Now, Price_Step and, for each bag, Order_BagSize. PriceApp on WBP_PhoneHome opens the page.

The week has you wire this page by hand. Do that instead if you like the practice: every ★ piece is there under its name.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: Build it

Open `WBP_PhonePrice`, or [make it](widget-editor-basics.md#make-a-widget) in `UI/` with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Vertical Box | the empty **Hierarchy** | `Page` | Nothing |
| 2 | Horizontal Box | `Page` | `Header` | **Padding** Bottom 8 |
| 3 | WBP_Button | `Header` | `Back` ★ | **Padding** Right 18<br>**Vertical Alignment** Center<br>**Label** `Back` |
| 4 | WBP_Text | `Header` | `PageName` | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `Price`<br>**Role** Caption<br>tick **Bold** |
| 5 | Scroll Box | `Page` | `Middle` | **Size** Fill<br>**Scroll When Focus Changes** Instant Scroll |
| 6 | WBP_Text | `Middle` | `BigLabel` | **Line** `Your price per gram`<br>**Role** Small<br>**Color** Quiet<br>tick **Wrap**<br>**Align** Center |
| 7 | WBP_Text | `Middle` | `BigPrice` ★ | **Horizontal Alignment** Center<br>**Line** `$10.00`<br>**Big** 88<br>tick **Bold** |
| 8 | WBP_Text | `Middle` | `NowPrice` ★ | **Padding** Bottom 12<br>**Line** `Now: $9.00`<br>**Color** Faint<br>tick **Wrap**<br>**Align** Center |
| 9 | Slider | `Middle` | `PriceSlider` ★ | the settings: [below](#the-slider) |
| 10 | Horizontal Box | `Middle` | `Ends` | **Padding** Bottom 10 |
| 11 | WBP_Text | `Ends` | `Lowest` ★ | **Size** Fill<br>**Line** `$4`<br>**Role** Small<br>**Color** Faint |
| 12 | WBP_Text | `Ends` | `Highest` ★ | **Line** `$30`<br>**Role** Small<br>**Color** Faint |
| 13 | Horizontal Box | `Middle` | `Steps` | **Padding** Bottom 20 |
| 14 | WBP_Button | `Steps` | `Minus` ★ | **Vertical Alignment** Center<br>**Label** `−` |
| 15 | WBP_Text | `Steps` | `StepSize` ★ | **Padding** Left 8, Right 8<br>**Size** Fill<br>**Vertical Alignment** Center<br>**Line** `$0.25 a step`<br>**Role** Small<br>**Color** Faint<br>tick **Wrap**<br>**Align** Center |
| 16 | WBP_Button | `Steps` | `Plus` ★ | **Vertical Alignment** Center<br>**Label** `+` |
| 17 | WBP_InfoRow | `Middle` | `BagsHeading` | **Padding** Bottom 8<br>**Label** `A bag at this price`<br>**Value** `You`<br>**Extra** `Street` |
| 18 | Vertical Box | `Middle` | `BagRows` ★ | Leave it empty. Claude's code adds a `WBP_InfoRow` for each bag size |
| 19 | WBP_Button | `Page` | `SetPrice` ★ | **Padding** Top 12, Bottom 6<br>**Label** `Set price` |
| 20 | WBP_Text | `Page` | `AppliesNote` | **Line** `Counts from your next yes`<br>**Role** Small<br>**Color** Faint<br>tick **Wrap**<br>**Align** Center |

For `Minus`, copy the sign from the table: `−` is a true minus, as wide as the plus. A hyphen looks thin beside it.

### The slider

Click `PriceSlider`:

1. Under **Appearance**: **Value** 10, **Min Value** 4, **Max Value** 30, **Step Size** 0.25. Tick **Mouse Uses Step**. Claude's code sets the limits again from the data table when the page opens: these are so it looks right while you build.
2. Open **Style**. **Bar Thickness** 10.
3. **Slider Bar Color** `#3a3f47`, **Slider Handle Color** `#f2b134`.

The picture shows a lighter line up to the handle. Unreal's slider has one color for the whole bar, which is fine for now.

### Put it in the phone

1. Open `WBP_Phone`. Drag `WBP_PhonePrice` from **User Created** onto `Pages`, below `Thread`. Name it `Price` ★.
2. Open `WBP_PhoneHome`. Click `PriceApp`, set **Visibility** to **Visible**.
3. **Compile**, **Save**, all three.

## Look at it alone

In `WBP_Phone`, click `Pages` and set **Active Widget Index** to 2. Set it back to 0 when you're done.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Icon_Minus` and `T_Icon_Plus` fit the two buttons' **Picture** (then empty their **Label**), and `T_Icon_Back` the Back button.

## If it doesn't work

| You see | Try |
| --- | --- |
| The slider jumps from one end to the other | **Min Value** and **Max Value** are still 0 and 1 |
| The slider has no height | A piece above it takes all the room: only `Middle` has **Size** Fill |
| Dragging gives $10.13 | Tick **Mouse Uses Step** |
| **Set price** scrolls away | It belongs on `Page`, not in `Middle` |
| The gamepad gets stuck on the slider | Up and down should leave it, left and right change it. Tell Claude |

More in [the week's table](../build-weeks/weeks-14-18.md#week-17-your-price-and-one-line-of-haggling). **Done when** its list passes.
