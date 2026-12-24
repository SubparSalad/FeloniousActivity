# Settings

Four tabs and one kind of row. The 21 settings come from a table, so you build one row and Claude's code makes the rest.

![Settings](../../ui/wireframes/v1-11-settings.svg)

**Build week:** [23](../build-weeks/weeks-23-26.md#settings-before-the-testers-come). **Design:** [screen 11](../../ui/README.md#11-settings) and [settings and accessibility](../../demo/settings-and-accessibility.md). **Needs:** [the shared pieces](shared-pieces.md) and `WBP_Confirm` from [the title screen](title.md#part-2-wbp_confirm). **Time:** an evening.

## Part 1: Tell Claude the names

Paste this with the week's prompt:

> WBP_Settings's parent is a C++ child of FAScreen. Find its pieces, and WBP_SettingRow's, by the ★ names in docs/guides/demo-screens/settings.md with BindWidget. In a row, a Slider shows Bar and hides Less and More; a Choice or a Switch does the opposite; Value shows for all. The row that has the focus gets an amber outline 4 wide on RowFrame, and its Help line shows. Left and right change the row. The open tab has Chosen on. Value's words are the option's DisplayName for a Choice, the rows Settings_On and Settings_Off for a Switch, and for a Slider Settings_Times, Settings_Degrees or As Percent, by its Unit. A screen size is plain digits, with no comma in 3440. KeepSettings is the 10-second question, with undo on No and its words from the Settings_ rows of DT_ScreenText. Read Text size from the settings save in FAText now, and update every open WBP_Text when it changes. At Largest, keep only one caption box on screen.

When Claude is done, close the editor, run `bash Tools/build-editor.sh`, and open it again with `bash Tools/open-editor.sh`. Its new parents show up only then.

## Part 2: `WBP_SettingRow`

In `UI/Common`, open the one Claude made, or [make it](widget-editor-basics.md#make-a-widget) with the parent Claude named.

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Border | the empty **Hierarchy** | `RowFrame` ★ | rounded box: color `#17191d`, corners 12, outline `#2a2e35` width 2<br>content **Padding** Left 32, Top 10, Right 20, Bottom 10 |
| 2 | Horizontal Box | `RowFrame` | `Row` | Nothing |
| 3 | WBP_Text | `Row` | `RowName` ★ | **Size** Fill<br>**Vertical Alignment** Center<br>**Line** `Look speed`<br>tick **Wrap** |
| 4 | Slider | `Row` | `Bar` ★ | **Padding** Left 24<br>**Size** Fill<br>**Vertical Alignment** Center<br>**Bar Thickness** 10 |
| 5 | WBP_Button | `Row` | `Less` ★ | **Padding** Left 24<br>**Vertical Alignment** Center<br>**Label** `‹` |
| 6 | WBP_Text | `Row` | `Value` ★ | **Padding** Left 24, Right 24<br>**Vertical Alignment** Center<br>**Line** `1.0×`<br>tick **Bold** |
| 7 | WBP_Button | `Row` | `More` ★ | **Vertical Alignment** Center<br>**Label** `›` |

`‹` and `›` are single characters: copy them from the table. In the Designer the row shows the slider *and* the arrows. In the game it shows one or the other.

Give `Bar` the colors of [the price slider](price.md#the-slider).

## Part 3: `WBP_Settings`

| # | Drag this | Onto | Name it | Then set |
| --- | --- | --- | --- | --- |
| 1 | Canvas Panel | the empty **Hierarchy** | `Root` | Nothing |
| 2 | Image | `Root` | `Background` | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>flat color `#0d0e10` |
| 3 | Vertical Box | `Root` | `Page` | **Anchors** fill the screen<br>**Offset** Left 120, Top 64, Right 120, Bottom 56 |
| 4 | WBP_Text | `Page` | `Heading` | **Padding** Bottom 24<br>**Line** `Settings`<br>**Role** Title<br>**Big** 56<br>tick **Bold** |
| 5 | Horizontal Box | `Page` | `Columns` | **Size** Fill |
| 6 | Size Box | `Columns` | `TabsWidth` | **Padding** Right 60<br>tick **Width Override**, 360 |
| 7 | Vertical Box | `TabsWidth` | `Tabs` | Nothing |
| 8 | WBP_Button | `Tabs` | `TabControls` ★ | **Padding** Bottom 14<br>**Label** `Controls`<br>tick **Chosen** |
| 9 | WBP_Button | `Tabs` | `TabSound` ★ | **Padding** Bottom 14<br>**Label** `Sound` |
| 10 | WBP_Button | `Tabs` | `TabDisplay` ★ | **Padding** Bottom 14<br>**Label** `Display` |
| 11 | WBP_Button | `Tabs` | `TabCaptions` ★ | **Padding** Bottom 24<br>**Label** `Captions` |
| 12 | WBP_KeyHint | `Tabs` | `KeyTabs` | **Key** `Q E`<br>**Pad Key** `LB RB`<br>**Words** `Switch tab`<br>**Wrap At** 150 |
| 13 | Vertical Box | `Columns` | `Right` | **Size** Fill |
| 14 | Scroll Box | `Right` | `SettingRows` ★ | **Size** Fill<br>**Scroll When Focus Changes** Instant Scroll<br>Leave it empty. Claude's code adds a `WBP_SettingRow` for each setting |
| 15 | WBP_Text | `Right` | `Help` ★ | **Padding** Top 16, Bottom 20<br>**Line** `How fast the view turns when you move the mouse.`<br>**Color** Quiet<br>tick **Wrap** |
| 16 | Horizontal Box | `Right` | `Bottom` | Nothing |
| 17 | WBP_KeyHint | `Bottom` | `KeyBack` | **Size** Fill<br>**Vertical Alignment** Center<br>**Key** `Esc`<br>**Pad Key** `B`<br>**Words** `Back` |
| 18 | WBP_Button | `Bottom` | `Defaults` ★ | **Padding** Right 20<br>**Label** `Defaults` |
| 19 | WBP_Button | `Bottom` | `Back` ★ | **Label** `Back` |
| 20 | WBP_Confirm | `Root` | `KeepSettings` ★ | **Anchors** fill the screen<br>**Offset** Left, Top, Right and Bottom 0<br>**ZOrder** 10<br>**Visibility** Collapsed |

**Compile**, **Save**.

## Part 4: Two doors into it

1. Open `WBP_PauseMenu`, click `Settings`, set **Visibility** to **Visible**.
2. The same in `WBP_TitleMenu`.
3. **Compile**, **Save**, both. Tell Claude both buttons should open `WBP_Settings`, and that Back returns to the menu they came from.

## Part 5: The largest text, on every screen

This is the test the whole folder was built for. Set **Text size** to **Largest** and open every screen in turn.

| Screen | What should happen |
| --- | --- |
| Pause, Title, Evicted | Bigger words, longer lines wrap |
| The phone's texts, the price page | They scroll. **Set price** and the keys at the bottom stay |
| The scale | The key strip may take a second line. The middle stays empty |
| The door | The buttons' words wrap. The caption below stays clear of the panel |
| End of the day | Both buttons stay in reach. On a Steam Deck the numbers scroll a little |

Anything cut off has a fixed size somewhere it shouldn't. Look for an unticked **Size To Content**, or a WBP_Text without **Wrap**.

## Pictures, if you like

With [the icons](../../ui/icons.md#import-them) imported: `T_Icon_Back` and `T_Icon_Forward` fit `Less` and `More` (then empty their **Label**).

## If it doesn't work

| You see | Try |
| --- | --- |
| No rows at all | `DT_Settings` isn't imported or not chosen. See [the week's steps](../build-weeks/weeks-23-26.md#settings-before-the-testers-come) |
| Every row has a slider and arrows | Claude's code can't tell the kinds apart. Give it the row's **Kind** |
| Only half the rows can be reached | **Scroll When Focus Changes** on `SettingRows` |
| The tabs are as wide as the screen | **Width Override** 360 on `TabsWidth` |

**Done when** [the week's list](../build-weeks/weeks-23-26.md#settings-before-the-testers-come) passes.
