# Screens and HUD

Every screen the one-room demo's version one needs, with sketches for versions 2 and 3, the arrest and court screens of stage 2, and a look at what comes after. For each screen: a wireframe, what it shows and where that data comes from, the keys for keyboard and mouse and for a gamepad, how to build it in Unreal's UMG, and a test that says it's done.

**How they look:** [the visual style guide](../look/visual-style.md) has every color, size and font, and the reasons.

**Building them:** [Demo screens](../guides/demo-screens/README.md) goes through every version one screen piece by piece, with each name, size and color to type.

**Status:** designed, not built. Each screen is built with the feature it belongs to in the [one-room demo build order](../demo/one-room-demo.md), never before. The wireframes are gray boxes on purpose: final art waits for the fun check.

The pictures are SVG files in [wireframes/](wireframes/), drawn at 1920 × 1080, the size Unreal's widget designer uses by default, so a box at x 1400 in a picture is at x 1400 in the designer. They are made by `python3 Tools/make-ui-wireframes.py`: change a screen there and run it again rather than editing the SVG by hand. Run it too after changing a table that a picture reads from.

The small pictures on the screens (the phone's apps, the mouse buttons, the scale's grab sizes, the week's dots) are drawn and ready to import: [the icons](icons.md).

## The rule: the room is the interface

Version one has almost no HUD. The design keeps meters off the plant (#255), puts money in a jar that fills up (#258) and orders on a phone that buzzes on the table (#22, #157). So the player reads the game from the room:

| What the player wants to know | Where it shows | Not on screen |
| --- | --- | --- |
| What time it is | The wall clock, daylight through the window, the phone's status bar | No clock in a corner |
| How much money there is | How full the cash jar is; hold E on it to count exactly | No money counter |
| How the plant is doing | Leaf droop, yellowing, burnt tips, stretch and soil colour | No health or water bars |
| Whether there's an order | The phone buzzes and its screen lights up on the table | No pop-up |
| What a bag weighs | The scale's own display | No weight readout on screen |
| Who's at the door | The knock, then their voice as captions when the door opens | No name tag |
| How the day went | The end-of-day summary after sleeping | No running totals |

What does show on screen in the room, and only when it's needed:

1. **A small dot** in the centre, so the player can aim at things to pick up.
2. **The look-at prompt**: key and verb ("E  Pick up phone"), only while something usable is in reach.
3. **Captions**: door and phone lines (version one has no voices) and, if switched on, sound captions like *[Phone buzzes]*.

Anything else is a screen of its own that the player opens on purpose: the phone, the scale, a note, the menus.

When a new feature wants something on screen, ask first whether the room could show it. Smell, heat and the electric bill in version 2 follow the same rule: neighbours and the landlord react in the world, and the numbers wait for the day's summary.

## The screens

| # | Screen | Widget | Built with | Picture |
| --- | --- | --- | --- | --- |
| 1 | The room's HUD: dot, prompt, captions | `WBP_HUD` | Feature 2, pick up and use (week 3) | [v1-01](wireframes/v1-01-room-hud.svg) |
| 2 | Phone: home page and an order text | `WBP_Phone` | Feature 11, the phone (week 14) | [v1-02](wireframes/v1-02-phone-messages.svg) |
| 3 | Phone: your price | `WBP_PhonePrice` | Feature 13, your price (week 17) | [v1-03](wireframes/v1-03-phone-price.svg) |
| 4 | The scale and the bags | `WBP_ScaleStation` | Feature 9, the scale (weeks 11 and 12) | [v1-04](wireframes/v1-04-scale-station.svg) |
| 5 | Name your product | `WBP_NameProduct` | Feature 10, naming (week 13) | [v1-05](wireframes/v1-05-name-product.svg) |
| 6 | At the door, through the chain | `WBP_DoorChoices` | Features 12 and 13 (weeks 15 to 17) | [v1-06](wireframes/v1-06-door.svg) |
| 7 | Reading a note, counting the jar | `WBP_NoteView` | Feature 2 (the welcome note) and feature 14 (the jar) | [v1-07](wireframes/v1-07-note-and-jar.svg) |
| 8 | End of the day | `WBP_DaySummary` | Feature 16, end the day (weeks 20 and 21) | [v1-08](wireframes/v1-08-day-summary.svg) |
| 9 | Title screen | `WBP_TitleMenu` | Feature 16, with saving | [v1-09](wireframes/v1-09-title.svg) |
| 10 | Pause | `WBP_PauseMenu` | Feature 2, then filled in as features land | [v1-10](wireframes/v1-10-pause.svg) |
| 11 | Settings | `WBP_Settings` | Feature 16, or the tuning week | [v1-11](wireframes/v1-11-settings.svg) |
| 12 | The plain eviction screen | `WBP_EndCard` | Feature 15, weekly rent (week 19) | [v1-12](wireframes/v1-12-evicted.svg) |

Sketches for later versions, so version one's widgets leave room for them:

| # | Sketch | Version | Picture |
| --- | --- | --- | --- |
| V2.1 | The peephole and a knock you can't ignore | 2 | [v2-01](wireframes/v2-01-peephole-and-hiding.svg) |
| V2.2 | End of the day with heat and close calls | 2 | [v2-02](wireframes/v2-02-summary-heat.svg) |
| V2.3 | The caught ending card | 2 | [v2-03](wireframes/v2-03-caught-card.svg) |
| V3.1 | Phone apps: voicemail, calendar and goals | 3 | [v3-01](wireframes/v3-01-phone-apps.svg) |
| V3.2 | The notebook and counting cash | 3 | [v3-02](wireframes/v3-02-notebook-and-cash.svg) |
| S2.1 | The case file, at the lawyer's table | Stage 2 | [s2-01](wireframes/s2-01-case-file.svg) |
| S2.2 | The same file, on your own table | Stage 2 | [s2-02](wireframes/s2-02-file-at-home.svg) |
| S2.3 | The bail, added up out loud | Stage 2 | [s2-03](wireframes/s2-03-bail.svg) |
| S2.4 | The ways out, side by side | Stage 2 | [s2-04](wireframes/s2-04-ways-out.svg) |
| S2.5 | Court: the last offer, and three buttons | Stage 2 | [s2-05](wireframes/s2-05-court.svg) |
| S2.6 | Court: the sentence, one step at a time | Stage 2 | [s2-06](wireframes/s2-06-sentence.svg) |
| L.1 | Save slots, difficulty, the moved-up card | 4 to 6, stage 3 and 4 | [later-01](wireframes/later-01-menus-grow.svg) |

## Every line has a home

The story tables in [Data/Story](../../Data/Story/README.md) give every line a **Channel**. Each channel shows in one widget, so new lines need no new screens:

| Channel | Shows in | Version |
| --- | --- | --- |
| `Text` | A bubble in the phone's thread for that contact (screen 2) | 1 |
| `Door` | A caption with the speaker's name (screens 1 and 6) | 1 |
| `Note` | The paper note view (screen 7) | 1 |
| `Prompt` | A small dialog, such as Name your product (screen 5) | 1 |
| `Summary` | The money line and the plant line on the end-of-day summary (screen 8) | 1 |
| `Ending` | The end card, one row after another (screen 12) | 1 |
| `Voicemail` | The phone's voicemail page, with a transcript (V3.1) | 3 |
| `Call` | A live phone call: a caption with the speaker's name while the phone is off the table, and choices as at the door (screen 6). The room stays playable | 5 |
| `Radio` | A caption with the newsreader's name while the radio is on and you're near it. It gives way to anybody at the door or on the phone | 5 |
| `Goal` | The phone's goals page (V3.1) | 3 |
| `Inspect` | A caption with no speaker's name, in Ash's own words, the first time you pick something up or work it ([item lines](screen-text.md#item-lines)). Looking closely at things in the room comes in version 5 | 1 |
| `Thought` | A caption in italics, Ash's own words | 2 |
| `Talk` | A caption with the speaker's name, face to face anywhere but your own door: the station, the cell, the lawyer's table, the court. Choices as at the door | Stage 2 |

Words in braces such as `{Rent}` and `{ProductName}` are filled in by one shared helper before any widget sees the line ([Tokens.csv](../../Data/Story/Tokens.csv) lists where each comes from). The filling in happens on each player's own PC, with Unreal's **Format Text**, so the game can speak another language later: the server sends which line and which values, never a finished sentence ([keeping the text translatable](../translation/README.md)).

The words that nobody says, such as **Pour**, *Needs soil first* or *Around 8 p.m.*, are rows of [`DT_ScreenText`](../../Data/UI/DT_ScreenText.csv). [The small words](screen-text.md) says where each kind shows and how long it may be.

## Version one, screen by screen

Numbers on the screens are examples from the version one tables: rent $160 due Sunday (day 7), a price of $10 a gram, the product named Kevin after Plumber's joke in the script.

### 1. The room's HUD

![The room, with no HUD](wireframes/v1-01-room-hud.svg)

**Shows**

| On screen | Data |
| --- | --- |
| The dot | Always on, 10 px across, 80% white. Wears a small ring, 22 px across, when something usable is in reach. |
| The look-at prompt | Shown within the pick-up reach (about 2 m). The looked-at thing's verb ("Pick up", "Open", "Pour") and whether it can be used now, or why not ("Needs soil first"). The thing answers for itself through one Blueprint interface (`BPI_Usable`), so the HUD never needs to know what a pot is. |
| First-use hint | A second line, shown until the player has done that action once. Counted per player and kept in the settings save, not the run's save. |
| Captions | Door lines and phone lines always. Sound captions such as *[Phone buzzes]* and *[Knock knock. Knock.]* only when switched on in Settings. |

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Pick up, open, put down | E | X |
| Use what you're holding (pour, snip) | Left mouse | Right trigger |
| Raise or lower the lamp (looking at its chain) | Mouse wheel | D-pad up and down |
| Sleep (on the mattress) | Hold E | Hold X |
| Count the cash (on the jar) | Hold E | Hold X |
| Pause | Esc | Menu |

E only ever picks up, opens and puts down, as in the first-month guide's week 2. Using what you hold is its own action, so "hold to pour" can never be confused with "put the can down".

**Prompt states.** Plain; hold (a ring fills while the key is held); first use (a second line of help); blocked (greyed, with the reason). A press that does nothing must always say why.

**Build it in UMG**

1. Create `WBP_HUD` in `Content/FeloniousActivity/UI/` with a **Canvas Panel** as its root. Add an **Image** for the dot, anchored to the centre.
2. Create `WBP_InteractPrompt`: a **Horizontal Box** with an Image for the key glyph and a **Text** for the verb, inside a **Border** with a dark background, 88% solid like every [panel over the room](../look/visual-style.md#panels-over-the-room), and a second Text for the hint underneath. Place it in `WBP_HUD`, anchored to the centre, offset down and to the right.
3. Create `WBP_Captions`: a **Vertical Box** anchored bottom centre, holding up to two captions of up to three lines each. Give it one event, `ShowLine(Speaker, Line, Seconds)`.
4. In the player controller Blueprint, on **Begin Play**, check **Is Local Controller**, then **Create Widget** (`WBP_HUD`) and **Add to Viewport**. Only the local player's machine makes widgets. The server never does.
5. Feed the prompt from the look-at trace you built in week 2 (`FindThingInReach`). Call it every tenth of a second with a timer, not every frame, and only update the prompt when the thing looked at changes.

**Done when:** looking at the phone shows "E  Pick up phone" and looking away hides it; a can held while looking at the dry pot shows "LMB  Pour", and holding it fills the ring; looking at the pot before there's soil shows the greyed reason; picking up a gamepad and touching a stick swaps every glyph. Two-player test: each window shows its own prompt for what that player is looking at.

### 2. The phone: home page and an order text

![Phone: an order text](wireframes/v1-02-phone-messages.svg)

The phone is a real object on the table. Pressing E on it picks it up and raises the screen. In version one it goes back on the table when put down; carrying it in a pocket comes with the phone hub (#157) in stage 3, alongside demo version 3.

**Shows**

| On screen | Data |
| --- | --- |
| Status bar time and day | The game clock's minute, as "7:42 PM" and "Thursday · Day 4". Day names start from `StartDayOfWeek` in `DT_GameRules`. |
| Home page | The newest text, the two version one apps (Texts and Price) and an unread badge. |
| Threads | One per contact, newest first, named by `ContactName` in `DT_Characters` (Lenny, Kai, N., MGMT). The history comes from the phone log on the server ([issue 23](https://github.com/SubparSalad/FeloniousActivity/issues/23)), so a second player, a late joiner or a reloaded save sees the same texts. |
| A text bubble | A `DT_Barks` line for that speaker with Channel `Text`: `FirstOrder` on their first order, then `Order`, `Declined`, `HeavyBag`, and MGMT's `RentReminder` and `RentTaken`. |
| The order card | From the economy view's order list (`FEconomyOrderView`): the bag size (`Package`, shown with `DisplayName` and `Grams` from `DT_PackageSizes`), the visit time (`VisitMinute`), and the bag's price: at your current price while it waits for your answer (`BagPriceUSD`), and the agreed price once you've said yes (`AskUSD`). |
| Accept and Decline | Shown while the order's status is `Texted`. An order leaves the economy view once it ends, so afterwards the card's ending comes from the phone log: Declined, Missed (whoever gave up knocking counts as missed too), Sold, Walked away or Sent away. An order the customer calls off (version 3) has no word yet. |

The economy code lives in the selling simulation (`EconomyComponent.h`); its `On View Changed` event fires whenever cash, price, orders or the summary change, and `On Economy Event` fires once for each buzz, knock and sale. Events are one-off messages: a player who isn't listening at that moment never gets them. So the phone never builds its history from events. It reads the phone log for past texts and the economy view for open orders, and uses events only to buzz and light up.

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Choose (open an app, a thread, a button) | Click | A |
| Move between items | Mouse | D-pad or left stick |
| Scroll a thread | Mouse wheel | Right stick |
| Back, and put the phone down from the home page | Esc or right click | B |

**Build it in UMG**

1. Create `WBP_Phone`: a **Size Box** (540 × 1000) holding the phone frame, with a **Widget Switcher** inside for the pages. Anchor it right of centre. Make `WBP_PhoneHome`, `WBP_PhoneThread` and `WBP_PhonePrice` as separate widgets and put one in each slot of the switcher.
2. Make one small widget per bubble (`WBP_PhoneBubble`) and add them to a **Scroll Box** in `WBP_PhoneThread`, so a thread is just a list of bubbles.
3. When the server says the phone is picked up, the local player creates `WBP_Phone`, adds it to the viewport, calls **Set Input Mode Game and UI**, shows the mouse cursor and gives keyboard focus to the first button, so a gamepad can move around straight away. Putting it down reverses all four.
4. UMG moves focus with the D-pad and presses the focused button with A by itself. For Back, override **On Key Down** in `WBP_Phone` and catch **Escape** and **Gamepad Face Button Right**, and override **On Mouse Button Down** for the **Right Mouse Button**: Unreal reports mouse buttons as an event of their own, not as keys.
5. Bind to the economy component's **On View Changed** once, when the phone opens, and rebuild the open page from the view. Don't use UMG's property bindings (the "Bind" dropdown): they run every frame.
6. Accept and Decline send a request that the server checks (a Gameplay Ability or a Server event on the player controller, which then calls **Answer Order**). The buttons disable when pressed and come back only when the next view arrives, so a double click can't answer twice.

**Done when:** an order arrives at its set time, the phone on the table lights up and buzzes; picking it up opens Lenny's text with the order card; Accept and Decline both work and the card changes to say so; Esc and gamepad B both put it down. Two-player test: player 1 picks up the phone and player 2 sees it in their hand, not on the table; when player 2 picks it up later, the thread shows the same texts and the same answer. This last check needs the phone log from issue 23.

### 3. The phone: your price

![Phone: your price](wireframes/v1-03-phone-price.svg)

**Shows**

| On screen | Data |
| --- | --- |
| The big number | The price you're about to set. Under it, the price the server has now (`PricePerGramUSD`). |
| Slider ends | `PlayerMinPricePerGramUSD` and `PlayerMaxPricePerGramUSD` in `DT_GameRules` ($4 and $30). |
| Step | 25 cents. It should live in `DT_GameRules` too (a new column, added with feature 13). |
| A bag at this price | `BagPriceUSD(price, Grams)` for each row of `DT_PackageSizes` in this version, in whole dollars. |
| On the street | `StreetPriceUSD` from `DT_PackageSizes`: a hint for new players. It never shows what a regular will pay. |

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Change by a step | Mouse wheel, or the − and + buttons | D-pad left and right |
| Change by a dollar | Shift + mouse wheel | LB and RB |
| Set price | Click Set price, or Enter | A |
| Back | Esc or right click | B |

**Build it in UMG:** a **Slider** and two **Buttons**. Moving the slider changes only the widget's own number and the bag prices beside it (worked out with `BagPriceUSD`, which is safe on any machine because it changes nothing). **Set price** sends one request; the server calls **Set Price Per Gram**, which keeps the price inside the limits, and the screen shows what comes back.

**Done when:** moving the slider updates the three bag prices; Set price changes "Now" after a moment; a price set to $3 through a test comes back as $4. Two-player test: a price set by player 1 shows as "Now" on player 2's phone.

### 4. The scale and the bags

![The scale and the bags](wireframes/v1-04-scale-station.svg)

Pressing E on the scale moves the camera to a close-up of the table: the tray of buds on the left, the scale in the middle and the sealed bags on the right.

**Shows**

| On screen or in the world | Data |
| --- | --- |
| The scale's display (in the world) | The server's reading: the true grams on the pan, rounded to the scale's step (`ScaleStepGrams` 0.1 for the pocket scale in `DT_Equipment`). |
| Making | The bag sizes of `DT_PackageSizes` for this version: a gram, an eighth, a quarter. |
| Orders to fill | Accepted orders from the economy view: who, which size, around what time. |
| Grab | Handful, pinch or crumb, from `DT_CraftRules` (about 1 g, 0.3 g and 0.04 g, each varying by up to half). |
| Sealed bags (in the world) | Each bag's label: the product name and the size. Never the true weight, and never whether it's exact, light or heavy. |

The bag's true weight and whether it's light are kept by the server (the crafting rules' `FBag`), and the player finds out at the door. That surprise is part of the design: Nadia texts "This is 3.3 g. I paid for 3.5 g. I'm not angry. I'm documenting."

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Add buds to the pan | Left mouse | Right trigger |
| Take buds back | Right mouse | Left trigger |
| Change grab size | Mouse wheel | LB and RB |
| Pick the bag size | 1, 2, 3 | D-pad left and right |
| Seal the bag | Hold F | Hold A |
| Step away | Esc | B |

**Build it in UMG**

1. Put a **Camera Actor** above the table. Entering the station calls **Set View Target with Blend** to it (half a second), and stepping away blends back to the player.
2. Swap input: **Remove Mapping Context** `IMC_Room`, **Add Mapping Context** `IMC_Station`. The station's keys then can't move the player.
3. `WBP_ScaleStation` holds only the two panels and the controls strip. The scale's display is a **Text Render** component on `BP_Scale`, set from the replicated reading, so both players see the same number on the same scale.
4. Every add, take back and seal is a request to the server. The widget never adds grams itself.
5. The first seal of a cross the player bred opens Name your product (screen 5) before the bag appears. A bought strain keeps its own name, so version one never shows it.

**If bud by bud is kept.** The proposed [bud-by-bud mechanic](../mechanics/01-bud-by-bud.md) (M1) swaps grab sizes for real buds of different sizes. The screen still works: the Grab panel goes away, the reticle picks a bud on the tray (left mouse puts it on the pan, right mouse takes it back), and holding the use key on a bud tears it. Everything else on this screen stays.

**Done when:** you make one exact bag, one light and one heavy; the scale reads 7.0 for the exact one; the test readout (the debug overlay below) shows each bag's true weight; nothing on screen gives away which was light. Two-player test: player 2, standing by the table, sees the scale's number change as player 1 adds buds.

### 5. Name your product

![Name your product](wireframes/v1-05-name-product.svg)

**Shows**

| On screen | Data |
| --- | --- |
| The prompt | `Narrator_NamePrompt_01` in `DT_Barks` (Channel `Prompt`). |
| The name box | Up to 24 characters (a suggested limit for a new `DT_GameRules` column), letters, numbers, spaces, hyphens and apostrophes. Letters are A to Z and the ones with accents, `À` to `ž`: the handwriting on the label [has no others](../translation/README.md#letters-the-fonts-dont-have). |
| Label preview | What the bag in the world will say, in the same handwriting, updating as you type. |
| A refusal | `Narrator_NameRefused_01`, shown only when the server's block-list check refuses the name. |
| Suggest a name | Fills the box from a small table of invented words, made with feature 10, so a controller player can name without typing. |

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Type | Keyboard | Steam's on-screen keyboard (Steam + X on a Steam Deck) |
| Suggest a name | Tab | Y |
| Done | Enter | A |

It opens on the first sealed bag of the player's own harvest. Bags from the stash jar never open it, because their name is always Plumber's Choice. There's no Cancel: the harvest needs a name. The bagging waits behind this screen.

**Build it in UMG:** an **Editable Text Box** that takes keyboard focus when the screen opens, a label widget fed from its **On Text Changed** event, and two buttons. Done sends the name to the server, which checks it against the block list and either keeps it or sends back the refusal. The name then fills `{ProductName}` everywhere.

**Done when:** the first seal opens the screen; the label preview follows your typing; a name on the block list is refused with the narrator's line; the accepted name shows on the bag's label and in the next order text. Two-player test: player 2 sees the same name on the label.

### 6. At the door, through the chain

![At the door](wireframes/v1-06-door.svg)

E on the door opens it as far as the chain. The customer talks; their lines are captions.

**Shows**

| On screen | Data |
| --- | --- |
| Captions with the speaker's name | `DT_Barks` lines with Channel `Door` (`DoorHello`, `Haggle`, `MetInMiddle`, `HeldPays`, `HeldLeaves`, `TooExpensive`, `Thanks`, `LightBag`), and the `FirstDoor` scenes in `DT_StoryScenes` on a first visit. The economy event's `Line` and `BagLine` say which situation to pick from. |
| The offer line | `OfferUSD` from the order ({OfferPrice}). |
| Two choices | Only while the order is `Haggling`: Hold your price (`AskUSD`) or Meet in the middle (`MiddleUSD`). Each says what happens, without pronouns, so the same widget works for every customer. |

**Inputs**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Hand over the bag you hold | Left mouse, looking at the gap | Right trigger |
| Choose | Click, or 1 and 2 | D-pad and A |
| Close the door (send them away) | E | X |

Handing over is a world action, not a button: hold a bag, look at the gap, press. That asks the server to hand over the bag the player holds (`OfferSealedBag`, which reads the bag's true grams and grade on the server), and the result picks the next line.

**Build it in UMG:** `WBP_DoorChoices` is a dark panel with one Text and two Buttons, shown when an order's status becomes `Haggling` and removed when it changes. While it's up, the mouse cursor shows and the camera stops turning (**Set Input Mode Game and UI**, **Set Ignore Look Input**). Choosing sends **Answer Haggle** through the server.

**Done when:** an accepted order brings a knock; opening the door shows the hello line as a caption; a high price brings the two choices; both choices work and the right line follows; a light bag gets a grumble. Two-player test: player 2 sees the door open and reads the same captions.

### 7. Reading a note, counting the jar

![Reading a note](wireframes/v1-07-note-and-jar.svg)

**Shows**

| On screen | Data |
| --- | --- |
| The note | A `DT_StoryScenes` line with Channel `Note`: in version one, Pruitt's welcome note on the fridge, with `{Rent}` and `{RentDay}` filled in. |
| The jar's count | A caption, "You count it: $161.": the row `Jar_Count` of `DT_ScreenText` with `CashUSD` from the economy view, for a few seconds. |

The jar's fill level in the world follows the same `CashUSD`. One jar mesh with a fill height that rises with cash is enough in version one.

**Inputs:** E (gamepad B) puts the note back; the mouse wheel or left stick scrolls a long note. Hold E (gamepad X) on the jar to count.

**Build it in UMG:** `WBP_NoteView` is a full-screen **Image** for the paper with a **Text** on top in a large typewriter-style font. Notes are short and read once, so big type matters more than layout.

**Done when:** picking up the welcome note shows it with the real rent amount and day; holding E on the jar shows the exact cash; three sales raise the jar in three steps. Two-player test: both players see the same jar level.

### 8. End of the day

![End of the day](wireframes/v1-08-day-summary.svg)

Holding E on the mattress fades to black, the night passes and the game saves. Then this card shows.

**Shows**

| On screen | Data |
| --- | --- |
| Day name and number | The day that just ended. |
| The money line | One `DT_Barks` line from the Narrator's summary situations, picked in this order: `RentTomorrow` (or `RentTomorrowCovered` when the jar already holds the rent), `RentPaid`, `Shorted`, `NoSales`, `GoodDay` (`MixedDay` when a customer was lost too), and `FirstDay` on day 1. `NoSales` and `FirstDay` talk about a living plant, so they stay off when the plant line is one of its first two. If nobody went to bed, `PassedOut` comes first. |
| The plant line | Only when something is wrong with the plant or it's ready. One line, the most urgent: `PlantDied`, `NothingPlanted`, `PlantReady` or `PlantPastBest`, `Burned`, `Soggy`, `Thirsty`, `Stretching`. The server picks it from the plant at bedtime ([when each shows](../demo/first-ten-minutes.md#lines-this-page-added)). |
| Money | `MoneyInUSD`, `MoneyOutUSD` and `CashAtEndUSD` from `LastDay` in the economy view. Rent taken that day counts as money out. |
| Rent | `RentUSD` and `DaysUntilRent`, with seven dots for the week: a ring on today, a bigger amber dot with a $ on rent day. |
| Product | `BagsSold` and `GramsSold`, bags still on the table, and grams left on the tray (the batch's `WeightGrams`). |
| Customers | `OrdersTexted` and `CustomersLost`. |
| Saved | Shown once the night's save is written. Until then Wake up waits. If it can't be written, the save's `Save_` line shows here in red, and Wake up works anyway: a full disk never locks a player in. |

The plant line is the safety net for a run that is going wrong without the player knowing why. It says what the player could have seen in the closet, never a number. On a day when the plant is fine there's no line, so it never becomes a reason to stop looking. At the fun check, note whether each tester had looked at the plant before their first plant line.

**Inputs:** Wake up with Enter, Space or A; Save and quit with a click or the D-pad.

**Build it in UMG:** a full-screen widget with the numbers as rows in two cards. Fill it once, and never update it while it's up. Fill it from the economy's **On View Changed**, the first time `LastDay`'s **Day** is a day this PC hasn't shown yet, not from the **Day Ended** event: the numbers are in the view, and a guest's PC gets that event before the view, so a card filled at the event shows the day before there. The host's PC has the view first, so one rule fits both. A guest's PC can't see the host's save either: the server sets a replicated flag when the night's save is written (or can't be), and **Saved** and **Wake up** read that.

**Done when:** after a day with two sales, the card's money in matches the cash taken at the door, the money line fits the day, a plant left dry gets the thirsty line, and Saved appears before Wake up works. After Save and quit and a restart, Continue brings back the same day. Two-player test: both players see the same card.

### 9. Title screen

![Title screen](wireframes/v1-09-title.svg)

**Shows:** the game's logo and tagline, Continue (only when a save exists, with its day and cash), New run, Settings, Quit, and the build number. With a save, New run asks first, and the safe answer has focus. It also asks when a save is there that the game can't open, because the red line may just have told the player to keep it.

**The logo** is [the blinds](../marketing/logo-and-capsules.md), shown as a picture and not typed words. It's the one color version, in the paper white of the other words: the logo's stronger red and blue are [only for store art](../marketing/logo-and-capsules.md#change-something). [Bringing the picture into Unreal](../guides/demo-screens/title.md#part-3-bring-in-the-logo) is part of the build guide.

**Inputs:** mouse, or D-pad and A; Esc or B backs out of the question.

**Build it in UMG:** the title is its own small level (`L_Title`) with a camera looking at the studio, so it shows the real room as it gets built. Continue needs the save system to say whether a save exists and read its day and cash without loading the run; that comes with feature 16.

**Done when:** a first launch shows no Continue; after a day and a quit, Continue shows the right day and loads it; New run with a save asks before deleting, also when that save is damaged or from a newer version.

### 10. Pause

![Pause](wireframes/v1-10-pause.svg)

**Shows:** Resume, Settings, Quit to title, the day and time, and a card of version one's controls so a fun-check tester can help themselves without being told.

There's no Save button. The save writes changes as they happen ([Saving.md](../../Plugins/FeloniousSim/Saving.md)), so quitting at any moment keeps the run.

**Pausing.** In solo, **Set Game Paused** stops the world. With two players the world keeps running, as in any co-op game, and the menu says so.

**Inputs:** Esc or Menu opens and closes it; Esc or B also backs out.

**Done when:** Esc pauses solo play and the plant stops growing; Quit to title then Continue returns to the same moment. Two-player test: player 1 pausing doesn't stop player 2.

### 11. Settings

![Settings](wireframes/v1-11-settings.svg)

Four tabs in version one, 21 settings. Every change applies at once so it can be felt, and Back saves. The rows, help lines, limits and defaults are data ([`DT_Settings`](../../Data/UI/DT_Settings.csv) and [`DT_SettingOptions`](../../Data/UI/DT_SettingOptions.csv)); what each one does in Unreal, which come later and why is in [Settings and accessibility](../demo/settings-and-accessibility.md).

| Tab | Settings |
| --- | --- |
| Controls | Look speed, invert look, field of view, camera movement (Full, Reduced), hold to use (Hold, Press on and off), interaction hints (Always, First time only, Off) |
| Sound | Everything, then one slider each for phone and knocks, things you do, room and street, and music |
| Display | Window, resolution, frame rate limit, match the screen's refresh, brightness, render scale (Unreal's TSR fills in the rest; no NVIDIA-only options) |
| Captions | Sound captions (off by default), text size (Normal, Large, Largest), caption background, caption time |

**Hold to use: Press on and off** makes long holds (pouring, trimming) press to start and press to stop, and turns safety holds (seal, sleep) into a press and a second press to confirm. It's cheap to build now, and it's part of accessibility (#219) later.

**Inputs:** Q and E (gamepad LB and RB) switch tabs; arrows or D-pad move and change; Esc or B goes back.

**Build it in UMG:** one row widget, `WBP_SettingRow`, that shows a slider, a choice or a button, and one of them added to a **Scroll Box** for each table row in the open tab. The Display tab uses **Get Game User Settings** and its nodes (Set Screen Resolution, Set Fullscreen Mode, Apply Settings, Save Settings). The rest live in a small save of their own (`SG_Settings`, saved with **Save Game to Slot** as "Settings"), never inside the run's save, so starting over keeps your settings. Display changes that can leave a black screen (resolution, window mode) ask "Keep these settings?" and undo themselves after 10 seconds.

**Done when:** each setting changes something you can see or hear; settings survive a restart and a New run; a bad resolution undoes itself; and at the largest text size, nothing on any screen is cut off.

### 12. The plain eviction screen

![Evicted](wireframes/v1-12-evicted.svg)

**Shows:** `Narrator_EvictedPlain_01` (Channel `Ending`) on black, with Start over and Quit to title. It opens on the economy's **Evicted** event, or when the view says `bEvicted`.

Both buttons delete the save (**Delete Save**), because an evicted run can't continue. `WBP_EndCard` shows the rows of any ending one after another, so version 6's full eviction card and version 2's caught card reuse it.

**Done when:** with less than $160 in the jar on day 7, the night ends on this screen; Start over begins a fresh run with $60; the title screen then has no Continue.

### For testing only: the sim readout

A debug overlay, `WBP_DebugSim`, toggled by a console command and never shipped. It shows the numbers the player never sees: the plant's look values (droop, yellowing, tip burn, stretch, water level), the tray's weight, each bag's true weight and verdict, the cash in cents and the open orders. Several done-when tests in the [build order](../demo/one-room-demo.md) read "the test readout"; this is that readout. Build it the first week a test needs it.

## Inputs, all in one place

Version one is built and played with keyboard and mouse. The gamepad column is designed now so that adding it later only touches the mapping contexts: controller support is a stage 4 feature (#104), and it's cheap to keep the door open. Gamepad names follow the Xbox layout, which a Steam Deck matches.

| Context | Active when | Actions |
| --- | --- | --- |
| `IMC_Room` | Walking around | `IA_Move`, `IA_Look`, `IA_Jump`, `IA_Interact`, `IA_UseHeld`, `IA_Adjust` (the wheel), `IA_Pause` |
| `IMC_Phone` | The phone is up | UMG handles the clicks and focus; the context only adds `IA_Back` |
| `IMC_Station` | At the scale | `IA_Add`, `IA_TakeBack`, `IA_GrabSize`, `IA_BagSize`, `IA_Seal`, `IA_Back` |
| `IMC_Menu` | Any menu | `IA_Back`, `IA_TabLeft`, `IA_TabRight` |

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Move | W A S D | Left stick |
| Look | Mouse | Right stick |
| Jump | Space | A |
| Pick up, open, put down | E | X |
| Use what you hold | Left mouse | Right trigger |
| Adjust (lamp height) | Mouse wheel | D-pad up and down |
| Sleep, count cash | Hold E | Hold X |
| Pause | Esc | Menu |
| Scale: add, take back | Left mouse, right mouse | Right trigger, left trigger |
| Scale: grab size, bag size | Mouse wheel; 1, 2, 3 | LB and RB; D-pad left and right |
| Scale: seal | Hold F | Hold A |
| Back, anywhere | Esc (right click on the phone) | B |

Glyphs on prompts and hint strips follow whichever device was used last. Unreal's Input Device Subsystem reports the most recently used device and fires an event when it changes; Claude can wire one `OnInputDeviceChanged` handler in the player controller that every widget listens to.

## How to build UI in this project

These rules keep the screens simple to build, cheap to run and safe with the server in charge.

1. **Widgets only show and ask.** A widget never changes money, weights, orders or the plant. It displays what the server sent (the economy view, the plant's look, the batch view) and sends requests through server-checked abilities. If a widget's number disagrees with the server's, the server wins.
2. **Widgets live on the player's own machine.** Create them only after **Is Local Controller** is true. A listen server's host is also a player, so the check still matters there.
3. **Update on events, never every frame.** Bind to `On View Changed`, `On Economy Event`, `On Look Changed` and your own events, then set the text. Don't use UMG's property bindings: they run every frame. The simulation only changes every in-game hour anyway. An event can reach a player before the view it belongs to, so a screen redraws from the view (`On View Changed`), and an event handler uses only what is in the event itself: play the buzz, show the caption.
4. **Every screen has a way back, and the same key does it.** Esc on a keyboard, B on a gamepad, closes the top screen. Put this in one place, the player controller, which keeps a list of open screens.
5. **Give focus when a screen opens.** Call **Set Keyboard Focus** on the first button (or **Set User Focus** for the player's controller), so a gamepad works without a mouse. The confirm dialogs focus the safe choice.
6. **Text comes from data tables.** Lines live in `Data/Story`, prompts and words that code picks or fills in live in [`DT_ScreenText`](screen-text.md), and names and sizes in the other tables. A widget never holds a sentence a player reads, except button labels, so changing a line never means opening a widget. Never glue a sentence together from pieces ([why](../translation/README.md)).
7. **Readable on a Steam Deck.** Set **Font Resolution** to 72 once, before the first widget, so sizes here match sizes in Unreal. Make all text with one shared widget, `WBP_Text`, in one of four sizes: Small 20, Body 24, Caption 28, Title 40. Nothing is smaller than 20, not even a timestamp, and no text box has a fixed height, because the player can make text 60% bigger ([text size](../demo/settings-and-accessibility.md#text-size)). A few huge pieces (the game's name, a screen's heading, the price) set an exact size above 40 instead and stay as they are. Unreal scales the whole UI down for a smaller screen (the DPI scaling curve in Project Settings → Engine → User Interface), so small text gets smaller.
8. **Never by colour alone, never by sound alone.** A refused name or heat rising also says so in words or a shape. The plant's yellowing comes with droop, not only a colour change. Good news is blue (`#6fb7e9`) and bad news red (`#e8836b`), because green and red look alike to many people. Every sound that carries news also shows in the room, and has a row in [`DT_SoundCaptions`](../../Data/UI/DT_SoundCaptions.csv) saying how.
9. **Plain UMG for version one.** Epic's Common UI plugin handles controller glyphs and back buttons for you, but it takes a lot of setup before the first button works. With about a dozen screens, moving to it in stage 4 with controller support is a few days' work. Revisit it then.
10. **Folders and names.** Widgets go in `Content/FeloniousActivity/UI/` with the `WBP_` prefix ([naming and folders](../guides/naming-and-folders.md)). A widget used inside others (a button, a bubble, a key glyph) is still a `WBP_`, kept in `UI/Common/`.
11. **Fonts.** Three, all free to sell inside a game: Inter for the interface, JetBrains Mono for MGMT's texts, the notes and the scale's number, and Caveat Brush for what Ash writes by hand. The files and their licenses are in `SourceArt/UI/Fonts/`, and [the style guide](../look/visual-style.md#fonts) says which goes where. Any new font has to come with a license that allows it, and as `.ttf`: `.otf` would need adding to `.gitattributes` in the same commit.

## Versions 2 and 3 and stage 2, sketched

These are sketches, not specs: enough to check that version one's widgets have room for them. [After the arrest](#stage-2-after-the-arrest) goes further, because weeks 50 to 52 are built from it.

### Version 2: someone is watching

![The peephole](wireframes/v2-01-peephole-and-hiding.svg)

- **The peephole (#272)** is a camera behind the door with a fisheye and a round mask, made as a post-process material. No widget: the visitor is simply visible.
- **Thirty seconds to hide (#273)** runs on the knocks: they get louder and `Deputy_Knock` lines play as captions. No countdown by default. A player who can't hear them has no clock, so the door has to shake harder with each one too, and a countdown ring is a setting from version 2 ([why](../demo/settings-and-accessibility.md#version-2-needs-more)).
- **Notes (#300, #302)**: the inspection notice and the police flyer reuse the note view (screen 7).
- **The electric bill (#234)** arrives as an MGMT text and in the day's money out.

![End of the day with heat](wireframes/v2-02-summary-heat.svg)

- **The search recap.** If [thirty seconds and a search](../mechanics/04-thirty-seconds-and-a-search.md) (M4) is kept, the summary after a knock also lists the officer's path in order and what each spot held.
- **Heat on the summary (#230)** as words, never a number: the band's `DisplayName` from `DT_HeatLevels` (Calm, Noticed, People are talking, Watched...) and whether it rose or fell since yesterday. The day's heat events are listed in `DT_HeatEvents` words with a time, and close calls, like the first patrol car slowing down (#217), sit apart. Heat never appears in the room's HUD.

![Caught](wireframes/v2-03-caught-card.svg)

- **The caught card** reuses `WBP_EndCard` with the `End_Caught_Card` rows. `{CaughtReasons}` names the two or three heat events that counted most, which is version 2's done-when test: a player who gets caught can say what gave them away.

### Version 3: customers who remember

![Phone apps](wireframes/v3-01-phone-apps.svg)

- **Voicemail (#297)**: a phone page listing voicemails, with a transcript that always shows as it plays (Channel `Voicemail`).
- **More than orders**: small talk, notices and, from version 5, wrong numbers and ads. An order, a scene, rent or an inspection is pinned on top, strangers and ads go on a second list called Other, and at most two everyday ones arrive in a day. Who writes, how and when is in [the phone between the scenes](../story/phone.md).
- **Calendar (#303)**: rent day from `DT_Bills`, regulars' paydays from `DT_Customers`, and meeting windows from accepted orders (#101).
- **Goals (#220)**: three short goals at a time from the Narrator `Goal` lines. The guided first hour (#217) runs through Plumber's texts in the Texts app.
- **The phone in your pocket (#157)**: from here the phone can be raised anywhere (a key such as Tab, gamepad View), since there's now more on it than orders.

![Notebook and cash](wireframes/v3-02-notebook-and-cash.svg)

- **The notebook (#228)** is a physical book on the table, opened like a note, that writes itself from credit and trust events. Found in a search, it's evidence.
- **Counting cash note by note (#69)** at the door, with a fake bill (#179) to catch by looking closer.

### Stage 2: after the arrest

Four screens for [what happens once you're caught](../design/after-the-arrest.md), in six pictures, because the file and the court each have two moments. They're built in [weeks 50 to 52](../guides/build-weeks/weeks-48-52.md#week-50-the-file-and-the-ways-out). What people say on them is from [the script](../story/caught-script.md), and nearly everything else from `Data/Custody` and `Data/Law`. All six show the same case, [the week played in the design](../design/after-the-arrest.md#a-week-played), so the numbers follow from one picture to the next.

Four rules for all of them:

- **What's said is the usual caption** at the bottom. Everything else ends above it.
- **Longer words push things down, never out.** At normal text size, words as long as another language gets fit in all six pictures, and only the file's page may have to scroll. At the largest text size every box scrolls. The button for a line of the file, and *Go on*, stay in view. The cards of the ways out, and the three choices in court, scroll together with their words, never one by one. The script that draws these checks it each time and stops if something doesn't fit.
- **Nothing by color alone.** Weights are squares and a word, sums have a sign and an arrow, and the chosen line has a thick bar.
- **The server sends words and prices, never the case's strength.** There's no total on the file, on purpose: there's no meter for the case anywhere in the game.

**The case file** (`WBP_CaseFile`, week 50)

![The case file at the lawyer's table](wireframes/s2-01-case-file.svg)

- **It opens as a screen of its own,** the way a note does, from the folder on the table. A page of 1000 × 1400 that lies on the table has to shrink to about three quarters before all of it is in view, and then its smallest words are 15 px instead of 20.
- **The page has only the lines:** what, when, how much it weighs, and whether it has a weak spot. What the line says and what you can do about it is beside it, large, for the chosen line only.
- **The search hangs together.** What it found is on one bar under it, and the lines the judge read come first. So before anybody explains it, the page shows what to push on.
- An arrest without a search has no second half. The heading then says *What they have*.

![The same file at home](wireframes/s2-02-file-at-home.svg)

- **The same widget on your own table** in week 51. The button says *Work on it*, and a line you've worked says *Done* with a tick. In week 52 the rulings are drawn on it with a pencil while you're on the phone.

**The bail sum** (`WBP_BailSheet`, week 50)

![The bail sum](wireframes/s2-03-bail.svg)

- One line at a time, each with the judge's own sentence. Lines that don't apply aren't there.

**The ways out** (`WBP_WaysOut`, with `WBP_WayOutCard` for each card, week 50)

![The ways out](wireframes/s2-04-ways-out.svg)

- Cards of the same size, no recommended one. A closed one says why.
- Week 50 builds three: the bondsman, supervised release and waiting inside. **Pay all of it** and **Take it today** come with the full version, and their room is already here.

**Court** (`WBP_Court`, week 52)

![Court: three buttons](wireframes/s2-05-court.svg)

- Every choice says what it gives before you make it, in words and as a tag on the ladder. The odds are a word and a number.

![Court: the sentence](wireframes/s2-06-sentence.svg)

- The same ladder, now with one marker that moves while each step comes in beside it. The player can add it up.

**Keys**

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Another line in the file | Click it, or the mouse wheel | D-pad up and down |
| Ask about it, or work on it | Click the button, or Enter | A |
| Close the file | Esc or right click | B |
| Choose a way out | Click | D-pad and A |
| Choose in court | Click, or 1, 2 and 3 | D-pad and A |
| Go on | Click, or Enter | A |

The bail, the ways out and court have no way back: Esc opens the pause menu there, as in the room.

**Done when:** a tester who has never seen the file can say, without help, which line to work on first and why; a broke player finds a way out that's open; and before choosing in court, a tester can say where each button leads. All three once more at the largest text size, on a TV from the sofa. Two-player test: only the arrested player has these screens, and the other one's prices, lines and odds are never sent to them.

### Later

![How the menus grow](wireframes/later-01-menus-grow.svg)

- **Version 4:** the grow journal (#293) opens like the notebook, with a page for each recipe: how often you've made it, your best, your usual, and how many good ones are left until you can repeat it from your notes ([how the notebook works](../../Plugins/FeloniousSim/README.md#how-the-notebook-works-in-short)).
- **Version 4:** if [hours in the day](../mechanics/08-hours-in-the-day.md) (M8) is kept, the summary gains a time card: hours spent growing, selling, working and sleeping.
- **Version 6:** three save slots (#95), difficulty presets (#218) as a choice of `DT_GameRules` row, changing keys and the controller settings (#104, #219), quality presets, end-of-demo stats on the end cards (#230, the `EndCard_` rows of `DT_ScreenText`), the closing scene before the card (#278), a feedback button (#305) and a wishlist prompt once the Steam page exists (#306). [The words are written](screen-text.md#version-six), and so is [the order an ending plays in](../../Data/Story/README.md#how-the-endings-play).
- **Stage 3:** Host and Join for co-op, which the co-op plan will shape.
- **Stage 4:** the Steam Deck pass, more languages if the wishlists ask for them, and content toggles (#226). There's no colorblind mode on the list: the colors are safe for everyone from the start ([why](../demo/settings-and-accessibility.md#color)).

## What the screens need from other code

Gaps found while designing, for whoever builds each feature:

| Need | For | When |
| --- | --- | --- |
| A shared helper that fills `{Tokens}` in a line with **Format Text**, on the player's own PC | Every screen that shows a line | Features 10 and 11 |
| A phone log on the server, replicated and saved, that keeps each text's row name and values, not its words ([issue 23](https://github.com/SubparSalad/FeloniousActivity/issues/23)) | Screen 2's thread history | Feature 11 |
| `BPI_Usable`: verb, can-use-now and reason, for the look-at prompt | Screen 1 | Feature 2 |
| `Screen Text`: a node that takes a row name of `DT_ScreenText` and gives its words back ([what to ask](screen-text.md#part-1-the-table-week-11)) | Every greyed reason, and every line a screen fills in | Feature 9 |
| A price step column, a product-name length limit and a block list, in data tables | Screens 3 and 5 | Features 10 and 13 |
| A small table of invented words for Suggest a name | Screen 5 | Feature 10 |
| Bags as things you can carry, with a label (name and size) and a hidden true weight | Screens 4 and 6 | Feature 9 |
| Reading a save's day and cash without loading it | Screen 9 | Feature 16 |
| A settings save separate from the run's save | Screen 11 | Feature 16 |
| `WBP_Text`, the one text widget with four sizes | Every screen | Feature 2, before the first widget |
| Rows in `DT_ScreenText` for the words that code picks: Light, Medium, Heavy, the five things a line can say about its weak spot, why a way out is closed, and the odds in words (*About one in four*) | Screens S2.1 to S2.5 | Weeks 50 and 52 |
| Two numbers in a data table for where Medium and Heavy begin. A first guess is 10 and 25 points of strength for all of a kind together | Screens S2.1 and S2.2 | Week 50 |
| Which ties to the town count (rent, a job, somebody who'd speak), not only how many | Screen S2.3 | Week 50 |

## Decisions for the director

Each has a default already drawn in; change any by saying so.

- **Street prices on the price screen.** Drawn in as a hint for new players. Take them out if the fun check shows players copy them instead of experimenting.
- **Sound captions off by default.** Door and phone lines always show. Switch the default on if testers miss buzzes from inside the closet.
- **Interaction hints: Always by default.** First time only gives a cleaner screen once the controls are learned.
- **Plain UMG now, Common UI at stage 4.** Explained in rule 9 above.
- **Settings:** two more, on colors and changing keys, are in [Settings and accessibility](../demo/settings-and-accessibility.md#decisions-for-the-director).
