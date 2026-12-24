# The phone

The phone you pick up from the table: its clock, its texts and an order to accept. It's the biggest screen of the demo, so it's five small widgets instead of one large one.

![Phone: an order text](../../ui/wireframes/v1-02-phone-messages.svg)

**Build week:** [14](../build-weeks/weeks-14-18.md#week-14-the-phone-buzzes-with-orders), part 4. **Design:** [screen 2](../../ui/README.md#2-the-phone-home-page-and-an-order-text). **Needs:** [the shared pieces](shared-pieces.md). **Time:** two or three evenings.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_Phone's parent is a C++ child of FAScreen with Right Click Closes on and IMC_Phone as its mapping context. The phone is five widgets: WBP_Phone, WBP_PhoneHome, WBP_PhoneThread, WBP_PhoneBubble and WBP_OrderCard. Find their pieces by the ★ names in docs/guides/demo-screens/phone.md with BindWidget, and leave their layout to me. Fill Bubbles with WBP_PhoneBubble and OtherThreads with WBP_Button. Esc, B, right click and the Back button go from a thread to the home page, and from the home page they put the phone down. When a thread opens with a waiting order, scroll to the order card and focus Accept. Handle the right mouse button in On Mouse Button Down. Fill every line from the Phone_, Order_ and Clock_ rows of DT_ScreenText, with the money, time and weight helper from docs/translation/README.md.

Build the small ones first: the big one is made of them. Open each if Claude already made it, or [make it](widget-editor-basics.md#make-a-widget) in `UI/` with the parent Claude named.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: `WBP_PhoneBubble`

One text message.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Vertical Box | the empty **Hierarchy** | `Stack` | Nothing |
| 2 | WBP_Text | `Stack` | `When` ★ | **Padding** Bottom 8<br>**Line** `Today 7:41 PM`<br>**Role** Small<br>**Color** Faint<br>tick **Wrap**<br>**Align** Center |
| 3 | Border | `Stack` | `Bubble` | rounded box: color `#2a2e35`, corners 22<br>content **Padding** Left 20, Top 14, Right 20, Bottom 14 |
| 4 | WBP_Text | `Bubble` | `Words` ★ | **Line** `Good evening. A quarter of the Kevin please, around 8 p.m. Same knock. I've been practicing the knock - Lenny`<br>tick **Wrap** |
| 5 | WBP_Text | `Stack` | `Ending` ★ | **Padding** Top 6<br>**Line** `Declined`<br>**Role** Small<br>**Color** Faint<br>tick **Wrap**<br>**Align** Right<br>**Visibility** Collapsed |

`Words` wraps at the edge of the phone by itself, and the bubble grows downwards. It has no height anywhere in the table, and that's on purpose.

Mr. Pruitt writes in capitals, on what looks like a typewriter. In week 19, ask Claude to give his bubbles **Transform Policy: To Upper** and tick **Typewriter** on `Words` for him alone.

## Part 3: `WBP_OrderCard`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Border | the empty **Hierarchy** | `Card` | rounded box: color `#20242b`, corners 18, outline `#5c636e` width 2<br>content **Padding** Left 24, Top 18, Right 24, Bottom 20 |
| 2 | Vertical Box | `Card` | `CardRows` | Nothing |
| 3 | WBP_Text | `CardRows` | `CardHeading` | **Line** `Order`<br>**Role** Small<br>**Color** Quiet<br>tick **Bold** |
| 4 | WBP_Text | `CardRows` | `BagSize` ★ | **Padding** Top 6<br>**Line** `A quarter · 7 g`<br>**Role** Caption<br>tick **Bold**<br>tick **Wrap** |
| 5 | WBP_Text | `CardRows` | `VisitTime` ★ | **Padding** Top 4<br>**Line** `Around 8 p.m.`<br>**Color** Quiet<br>tick **Wrap** |
| 6 | WBP_Text | `CardRows` | `BagPrice` ★ | **Padding** Top 4<br>**Line** `$70 at your price`<br>**Color** Quiet<br>tick **Wrap** |
| 7 | Wrap Box | `CardRows` | `Buttons` ★ | **Padding** Top 16<br>**Inner Slot Padding** X 16, Y 12 |
| 8 | WBP_Button | `Buttons` | `Accept` ★ | **Label** `Accept` |
| 9 | WBP_Button | `Buttons` | `Decline` ★ | **Label** `Decline` |
| 10 | WBP_Text | `CardRows` | `Answer` ★ | **Padding** Top 12<br>**Line** `Accepted`<br>tick **Bold**<br>**Visibility** Collapsed |

`Buttons` is a **Wrap Box**: at the largest text size Decline moves under Accept instead of being squashed. Once the order is answered, Claude's code hides `Buttons` and shows `Answer`.

## Part 4: `WBP_PhoneHome`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Scroll Box | the empty **Hierarchy** | `Page` | **Scroll When Focus Changes** Instant Scroll |
| 2 | WBP_Text | `Page` | `BigTime` ★ | **Padding** Top 24<br>**Horizontal Alignment** Center<br>**Line** `7:42 PM`<br>**Big** 72 |
| 3 | WBP_Text | `Page` | `LongDay` ★ | **Padding** Bottom 24<br>**Line** `Thursday · Day 4`<br>**Color** Quiet<br>tick **Wrap**<br>**Align** Center |
| 4 | WBP_Button | `Page` | `Newest` ★ | **Padding** Bottom 24<br>**Label** `Lenny · now`<br>**Sub Label** `Good evening. A quarter of the...` |
| 5 | Overlay | `Page` | `TextsSpot` | **Padding** Bottom 12 |
| 6 | WBP_Button | `TextsSpot` | `TextsApp` ★ | **Horizontal Alignment** Fill<br>**Label** `Texts` |
| 7 | Border | `TextsSpot` | `UnreadBadge` ★ | **Padding** Right 20<br>**Horizontal Alignment** Right<br>**Vertical Alignment** Center<br>rounded box: color `#f2b134`, corners 18<br>content **Padding** Left 14, Top 5, Right 14, Bottom 5<br>**Visibility** Not Hit-Testable (Self & All Children), so a click on it still reaches the button |
| 8 | WBP_Text | `UnreadBadge` | `Unread` ★ | **Line** `1`<br>**Role** Small<br>**Color** Ink<br>tick **Bold** |
| 9 | WBP_Button | `Page` | `PriceApp` ★<br>*works from week 17* | **Label** `Price`<br>**Visibility** Collapsed |

`UnreadBadge` sits on top of the Texts button because both are in the **Overlay** `TextsSpot`, and it's lower in the list. It's amber, not red: a new text is worth a look, and red means bad news.

`PriceApp` waits for [week 17](price.md). Before the first text arrives, Claude's code shows `Phone_NoTexts` from [the table of small words](../../ui/screen-text.md) on `Newest` and switches the button off.

## Part 5: `WBP_PhoneThread`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Vertical Box | the empty **Hierarchy** | `Page` | Nothing |
| 2 | Horizontal Box | `Page` | `Header` | **Padding** Bottom 14 |
| 3 | WBP_Button | `Header` | `Back` ★ | **Padding** Right 18<br>**Vertical Alignment** Center<br>**Label** `Back` |
| 4 | WBP_Text | `Header` | `ContactName` ★ | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `Lenny`<br>**Role** Caption<br>tick **Bold** |
| 5 | Scroll Box | `Page` | `Thread` ★ | **Size** Fill<br>**Scroll When Focus Changes** Instant Scroll |
| 6 | Vertical Box | `Thread` | `Bubbles` ★ | **Padding** Bottom 16<br>Leave it empty. Claude's code adds a `WBP_PhoneBubble` for each text |
| 7 | WBP_OrderCard | `Thread` | `OrderCard` ★ | **Padding** Bottom 16 |
| 8 | WBP_Text | `Thread` | `OthersHeading` ★ | **Line** `Other texts`<br>**Role** Small<br>**Color** Faint<br>tick **Bold** |
| 9 | Vertical Box | `Thread` | `OtherThreads` ★ | Leave it empty. Claude's code adds a `WBP_Button` for each of the other people |

`Thread` takes all the height left over (**Size** Fill) and scrolls when there's more in it. **Scroll When Focus Changes** makes it follow the arrow keys and a gamepad.

## Part 6: `WBP_Phone`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Dim` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#000000`, **A** 0.5 |
| 3 | Size Box | `Root` | `PhoneSize` | **Anchors** center<br>**Alignment** X 0, Y 0.5<br>**Position** X 20, Y 0<br>tick **Size To Content**<br>tick **Width Override**, 540<br>tick **Height Override**, 1000 |
| 4 | Border | `PhoneSize` | `Case` | rounded box: color `#0d0e10`, corners 56, outline `#3a3f47` width 3<br>content **Padding** 18 |
| 5 | Border | `Case` | `Glass` | rounded box: color `#1a1d23`, corners 42<br>content **Padding** Left 30, Top 26, Right 30, Bottom 22 |
| 6 | Vertical Box | `Glass` | `Rows` | Nothing |
| 7 | Horizontal Box | `Rows` | `StatusBar` | **Padding** Bottom 16 |
| 8 | WBP_Text | `StatusBar` | `Time` ★ | **Line** `7:42 PM`<br>**Role** Small<br>tick **Bold** |
| 9 | WBP_Text | `StatusBar` | `ShortDay` ★ | **Padding** Left 16<br>**Size** Fill<br>**Line** `Thu · Day 4`<br>**Role** Small<br>**Color** Quiet<br>tick **Wrap**<br>**Align** Right |
| 10 | Widget Switcher | `Rows` | `Pages` ★ | **Size** Fill<br>Its three pages are the next step |
| 11 | Image | `Rows` | `FootLine` | **Padding** Top 14, Bottom 12<br>flat color `#2a2e35`<br>**Image Size** X 32, Y 2 |
| 12 | Wrap Box | `Rows` | `Keys` | **Inner Slot Padding** X 28, Y 8 |
| 13 | WBP_KeyHint | `Keys` | `KeyBack` | **Key** `Esc`<br>**Pad Key** `B`<br>**Words** `Back` |
| 14 | WBP_KeyHint | `Keys` | `KeyChoose` | **Key** `LMB`<br>**Pad Key** `A`<br>**Words** `Choose` |

Two boxes make the phone's body: `Case` is the black edge, `Glass` the screen inside it.

**Put the pages in.** Drag `WBP_PhoneHome` from **User Created** onto `Pages`, and name it `Home` ★. Then `WBP_PhoneThread`, named `Thread` ★. A **Widget Switcher** shows one of its pages at a time. To look at another in the Designer, click `Pages` and change **Active Widget Index**: 0 is Home, 1 is Thread. Set it back to 0.

The phone stands right of the center, so you still see the room on the left.

**Compile**, **Save**, all five.

## Look at it alone

[`L_ScreenTest`](widget-editor-basics.md#seeing-it-in-the-game-a-test-level), **Class** `WBP_Phone`. For the thread page, set **Active Widget Index** to 1 first. The bubbles are empty here: open `WBP_PhoneBubble` itself to see one.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Icon_Texts` and `T_Icon_Price` fit the two apps' **Picture**, and `T_Icon_Back` the Back button. On `WBP_OrderCard`, `T_Icon_Check` fits Accept and `T_Icon_Cross` Decline.

## If it doesn't work

| You see | Try |
| --- | --- |
| The phone is a tiny box in a corner | `PhoneSize` needs **Width Override** 540 *and* **Height Override** 1000, both ticked |
| The top and bottom are cut off | **Alignment** Y must be 0.5 on `PhoneSize` |
| Both pages show at once, or neither | They must be *inside* `Pages`, side by side. Check they're indented under it |
| The bottom keys sit right under the time | `Pages` needs **Size** Fill |
| A long text runs out of the bubble | **Wrap** isn't ticked on `Words` |
| Right click does nothing | It has to be caught as a mouse button, not a key. Tell Claude |
| Moving down with the arrow keys leaves the screen behind | **Scroll When Focus Changes** on `Thread` |

**Done when** [the week's list](../build-weeks/weeks-14-18.md#week-14-the-phone-buzzes-with-orders) passes.
