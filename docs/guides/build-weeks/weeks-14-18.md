# Build weeks 14 to 18: the phone, the door, your price and the jar

**By the end of week 18** the phone on the table buzzes with a regular's order, the regular knocks that evening, you hand the bag through the chain and take the cash, and the jar on the shelf fills up. You set your price on the phone, and a regular who thinks it's too high haggles once. Then **Checkpoint B**: seed to cash in one sitting.

The money side is already written and tested: the plugin's **Economy** component runs the selling model on the server, decides who texts and when, judges each bag and price, and sends every player what happened. These weeks put it on the game state, connect it to the clock, and build the phone, the visitor and the jar around it.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 10 to 13](weeks-10-13.md) · [Build weeks](README.md) · [Weeks 19 to 22 →](weeks-19-22.md)

---

## How the economy talks to the game

| Direction | What | Where it runs |
| --- | --- | --- |
| The game tells it | **Advance To Minute** (the clock), **Answer Order** (the phone), **Offer Sealed Bag** (the handover, from C++ only, with the bag the player really holds), **Answer Door** (someone sees it open), **Answer Haggle** and **Send Away** (the door), **Set Price Per Gram** (the phone) | Server only |
| It tells every PC | **On Economy Event**, once per thing that happens, in order: Order Texted, Order Declined, Order Expired, Visitor Arrived, Visitor Left, Haggle Started, Sale Completed, Walked Away, Rent Reminder, Bill Paid, Bill Missed, Evicted, Day Ended | Every PC. Show it, play it, or pick a line for it |
| It tells every PC | **On View Changed**, with the **Economy View**: Day, Cash USD, Price Per Gram USD, Days Until Rent, Rent USD, Evicted, the open **Orders**, and **Last Day**'s summary | Every PC. Draw the jar, the phone and the summary from it |

Each event names a **Line**, the situation in `Data/Story/DT_Barks.csv` to pick a line from, such as `Haggle` or `Thanks`, and sometimes a **Bag Line** (`LightBag` or `HeavyBag`). The line picker from [week 13](weeks-10-13.md#week-13-name-your-product) turns that into words.

**Only the server should change anything because of an event.** Events reach every PC, so a Blueprint that answers one (such as a stand-in that meets every haggle in the middle) needs **Switch Has Authority** first.

The regulars in version one, from `DT_Customers`:

| Regular | Usual order | Pays per gram | Haggles up to | Starts texting |
| --- | --- | --- | --- | --- |
| Lenny | a quarter (7 g) | $9.00 | $11.00 | day 1 |
| Kai | an eighth (3.5 g) | $10.00 | $12.00 | day 2 |
| Nadia | an eighth (3.5 g) | $11.50 | $15.00 | day 3 |

Your starting price is $10 a gram (`StartingPricePerGramUSD` in `DT_GameRules`), so Lenny haggles from his very first visit.

---

## Week 14: The phone buzzes with orders

*Ideas #22 and #157, in their smallest form.*

**Goal:** a phone on the table buzzes. Pick it up to read a regular's text, with the amount, your product's name and a time, then accept or decline. Order texts come from a data table, so new lines need no code.

**Before you start:** weeks 10 to 13 are merged, and the economy tables from [week 1](weeks-01-04.md#part-4-wire-in-the-data-tables) are imported. Branch `mcp/phone-orders`.

### Part 1 (optional, about an hour): try selling on a stand-in

The plugin's README has a stand-in test that plays a whole week of orders, knocks and haggles in about 80 seconds, with known results for seed 1: [Switch on selling in Unreal](../../../Plugins/FeloniousSim/README.md#switch-on-selling-in-unreal-build-week-14). Doing it first shows the economy works before any of your props are involved. Delete `BP_EconomyTest` afterwards.

### Part 2: The economy on the game state

1. Open `BP_GameState`, click **Add**, search `Economy`, and add it. In its Details:
   - **Game Rules:** `DT_GameRules`, row `VersionOne`.
   - **Customers**, **Package Sizes**, **Grade Prices**, **Bills:** the four economy tables.
   - **Seed:** `1` while you build and test, so the same week plays every time. Set it back to `0` (a new week each run) for the tuning week.
   - **Run Own Clock:** off. The game's clock drives it.
2. **Drive it from the clock.** On BeginPlay → **Switch Has Authority → Authority** → **Set Timer by Event**, **Time** 1, **Looping**. In the timer's custom event: Economy → **Advance To Minute** with **Game Clock → Get Minute**. Once a real second is "simulate slowly" enough, and after a sleep the next call catches up on every skipped minute in order.
3. **A first look:** click **Economy** in the **Components** panel. At the bottom of its **Details**, under **Events**, click the **+** beside **On Economy Event**. A red event node appears in the Event Graph. Drag off its **Event** pin and choose **Break Economy Event**, then **Print String** its **Type**, **Customer** and **Line**. Play with the 2-minute day: on day 1, Lenny's first text should print between 10 a.m. and noon (`OrderTextFirstHour` and `FirstTextBeforeHour`).

### Part 3: Ask Claude for the phone's plumbing

1. Paste:

   > Build week 14 of docs/guides/build-weeks. Add server-checked requests for every economy choice a player makes (answer an order, set the price, and later offer a bag, answer a haggle and send someone away) as nodes my widgets and props can call, such as Request Answer Order, going through the ability system to the Economy component on BP_GameState. Build the phone log from issue 23 in docs/multiplayer.md on the plugin's PhoneSim (Phone/PhoneLog.h), which is written and tested; its top comment says what to call when. The server keeps it, every player gets a copy, and selling writes to it, later the story too. While Economy's Save And Load is ticked, save it in section 4 (Saving/PhoneSaveSections.h) in the same save action as the change that caused it: write it whenever Economy sends its events, which Economy saves together with its own change (PhoneSim's Heard needs the model's own events, not the Blueprint kind that On Economy Event carries, so give Economy a C++ delegate that hands them over from Publish), and open an FSaveActionScope around reading a thread, which changes section 3 too. After loading, once Economy's Get View is Ready, call MatchOrders, so every open order can be answered. Add PhoneSim's LookLines to fa.Look. As docs/translation/README.md says, an entry keeps the table and row name of its line and the raw values its {Tokens} need, never a finished sentence; each player's own PC writes the sentence when it draws the bubble. The server picks the row, so everyone sees the same line. Finish week 13's fill-in helper so it covers every token in Data/Story/Tokens.csv that version one uses. Make BP_Phone in UI, a holdable item with SM_Phone, following docs/ui/README.md screen 2: E picks it up and raises WBP_Phone on the player's own screen, with Set Input Mode Game and UI and focus on the first button, and putting it down puts it back on the table; one player holds it at a time. While a text is unread, the phone buzzes again once each game hour, up to three times. While there's nothing to sell (no sealed bag, and not enough loose buds for the smallest order), Accept is switched off with Not enough to sell yet under it, and only Decline works. Those two numbers are PhoneRebuzzGameMinutes and PhoneRebuzzTimes in the preset's row of DT_GameRules, and the rule is in the plugin's Day/DayModel.h (TextArrived, BuzzesAgain, PickedUp, ThreadRead and WokeUp), which the browser prototype calls too. Make WBP_Phone with its Widget Switcher and empty WBP_PhoneHome, WBP_PhoneThread and WBP_PhoneBubble for me to lay out. Tell me what's left for me.

2. Drag `SourceArt/UI/SM_Phone.glb` into `Content/FeloniousActivity/UI` and add box collision.

### Part 4: Your parts of the phone

[The phone's page](../demo-screens/phone.md) has every piece to place; read its part 1 before you paste the prompt above. The [screen design](../../ui/README.md#2-the-phone-home-page-and-an-order-text) has the picture, and the rules: the phone shows what the server sent and asks for changes, and never decides anything itself.

1. **The buzz.** In `BP_Phone`, bind the game state's Economy **On Economy Event** on BeginPlay (every PC, no Switch: a buzz is only a look). When **Type** is **Order Texted**, play a short **Timeline** that wiggles the phone's mesh a few degrees around Z and back, twice, and light its `Graybox_Screen` slot with an emissive material for a few seconds. Sounds come in week 22. [`Curve_Phone_Buzz`](../../animation/README.md#the-other-motions) is that wiggle, ready-made and timed to the sound.
2. **The pages.** Lay out `WBP_PhoneHome` (the time and day at the top, from the Game Clock, the newest text, and the Texts app with an unread badge), `WBP_PhoneThread` (a **Scroll Box** of `WBP_PhoneBubble`s, one per text) and the order card at the bottom of a thread. Price comes in week 17.
3. **Fill it from the server.** When the phone opens, build the open page from the phone log (the past texts) and Economy's **Get View** (the open orders). Bind Economy's **On View Changed** once, while it's open, and rebuild the page from the new view. Never build the history from **On Economy Event**: an event reaches only the players who were listening at that moment.
4. **The order card.** For an order in the view's **Orders** with **Status** Texted, show the bag size, the visit time and the price at your current price (Economy's **Bag Price USD**), with **Accept** and **Decline**. Your yes fixes that price, so once the order is accepted show its **Ask USD** instead. Claude wired the buttons to **Request Answer Order**; check they pass the order's **Order Id**, and that both buttons disable when pressed and come back only when the next view arrives, so a double click can't answer twice.
5. **The lines.** Each bubble gets its line and values from the phone log, and Claude's fill-in helper turns them into words. A widget never holds a sentence a player reads, only button labels. Never build a sentence with **Append**: it can't be translated ([why](../../translation/README.md)).
6. **Room to grow.** Give text boxes no fixed height, and tick **Auto Wrap Text** (or a **Wrap Text At** width) on `WBP_Text`. The largest text size and other languages both need more room.
7. Put the phone on the table in `L_Studio`, at the `Phone` row of the [studio layout](../../level/studio-layout.md#placement-table), in place of the model if you put one there by hand.

### Part 5: Test it

1. Play with the 2-minute day and seed 1. Lenny texts on day 1. The phone wiggles and lights up. If you leave it, it buzzes again an hour later, and stops after three times. Press E on it: his first text, with the bag size, the product's name and a time that evening. The name is Plumber's Choice until you've named a harvest of your own.
2. **Decline** it: his `Declined` line, and he tries again tomorrow.
3. Next day, **Accept**. Nothing else happens yet: next week makes him knock. To see the other case, set `FrontedProductGrams` to `0` in the `VersionOne` row of `Data/Core/DT_GameRules.csv`, check, reimport and play: Accept is grey and says `Not enough to sell yet`. Put it back to `8`.
4. **Leave one unanswered** until its visit time: it expires (an **Order Expired** event).
5. Press Esc, or right-click: the phone goes back on the table.
6. **New lines without code:** in `Data/Story/DT_Barks.csv`, copy the row `Lenny_Order_01`, give the copy a new row name (`Lenny_Order_08`: the table already goes up to `Lenny_Order_07`, and two rows can't share a name) and a new line. Leave its **Channel** `Text` and its **Version** `1`. Run `python3 Tools/story.py build`, then **Reimport** `DT_Barks`. Play until Lenny has texted a few times: your line turns up.
7. **Old texts follow the table:** with a text on the phone and the game still running (**Shift+F1** frees the mouse), change a word of that line in the CSV and **Reimport** `DT_Barks`. Put the phone down and pick it up again: the old bubble shows the new word. If it still shows the old one, the log is keeping sentences.
8. **Two players:** both windows' phones wiggle together. Player 1 picks up the phone: player 2 sees it in player 1's hand, not on the table. Accept from the client: the server's view shows it accepted. Put it down, and let player 2 pick it up: the thread shows the same texts and the same answer.
9. **Stop and play again**, then do the same with the **Bad** network profile on.
10. **Ten minutes on translation.** Follow [the check with the `keys` test language](../../translation/README.md#week-14-a-ten-minute-check-that-everything-has-a-key). Anything that stays in plain English can never be translated, and it's quickest to fix now, while there are only a few screens.
11. **Quit and play again, with saving on.** In `BP_GameState`, click **Economy** and under **Economy → Save** tick **Save And Load**. Play until you've declined an order and left a text unread, press **Stop**, then **Play**: the same texts, the same read marks, the same endings, and an open order can still be answered. The clock starts over on day 1, because it isn't saved until week 20. Then press `~`, type `fa.DeleteSave`, press **Stop**, and untick **Save And Load** until week 20.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No events at all | Red text at the top left says why the economy couldn't load: usually a table missing from the Economy component's Details, or `DT_GameRules`'s row not set |
| Events, but never an order | Is the timer calling **Advance To Minute**? Print **Game Clock → Get Minute**: it should climb. Lenny texts from day 1, during the day |
| Accept does nothing | Accept must go through **Request Answer Order** to the server. A widget that calls **Answer Order** directly does nothing on a player's PC, by design |
| Player 2's phone shows no history | The thread must come from the phone log, not from events. Check the page is built from the log when it opens |
| The phone's screen opens for both players | The widget is made on the wrong PC. Only the player holding it makes `WBP_Phone`, after **Is Local Controller** |
| The text shows `{ProductName}` | The fill-in helper found no name. Before your own harvest has one, it should say Plumber's Choice, the stash jar's name. Tell Claude |
| A bubble still shows an old line after you changed the CSV | The phone log is keeping finished sentences. Tell Claude it should keep the row name and the values |

**Done when:**

- [ ] An order arrives at its set time and the phone buzzes
- [ ] Accept and decline both work, from either window, and Esc puts the phone down
- [ ] The text shows the amount, the product's name and a time
- [ ] A text you leave alone buzzes again, and stops after three times. With nothing to sell, Accept says why it's grey
- [ ] A line added to `DT_Barks.csv` turns up in game with no code changed
- [ ] With the `keys` test language on, every bubble, prompt and button turns into key names
- [ ] Player 2 sees the phone in player 1's hand, and later sees the same texts and answers on it
- [ ] The phone passes the [network check](README.md#every-features-network-check)

**Commits:** `art: add the phone`, `feature: order texts arrive on the phone`, `feature: accept or decline an order`, `feature: the phone keeps its texts, so everyone sees the same thread`.

---

## Weeks 15 and 16: Three regulars at the door

*Idea #256, and #8 in its smallest form.*

**Goal:** after you accept, the regular knocks that evening. Open the door to the chain, hand over the bag and take the cash. A light bag gets a grumble. Nobody knocks without an order, and player 2 sees the door and the customer.

**Before you start:** week 14 is merged. Branch `mcp/door-visits`.

### Part 1: Ask Claude for the visitor

1. Paste:

   > Build weeks 15 and 16 of docs/guides/build-weeks. Make BP_Visitor in Economy: a gray-box adult figure in the hallway, spawned and removed by the server, sent to every player, knowing its order id and customer. Who stands there always follows the Economy component's GetVisitorsAtDoor, by the rule in its tooltip. The Visitor Arrived event only plays the knock, because it isn't sent again after loading. Whoever is on the first list is at Spot_Visitor already; anybody new later spawns at Spot_VisitorArrive and walks there (both from docs/level/studio-layout.md). As docs/ui/README.md screen 6 says, handing over is a world action: holding a BP_Baggie and looking at the gap of the door on the chain, left mouse offers that bag to the visitor's order on the server, through the Economy component's OfferSealedBag, which reads the server's own bag. When the door opens on a visitor, or one steps up to a door that's already open, call the component's AnswerDoor for their order, so they know somebody is in. E on the open door while a visitor waits closes it on them and sends them away. Destroy the bag on a sale, and play a short cash hand-over on Sale Completed. When a Visitor Left event names a line (NoAnswer, because nobody opened the door), write it to the phone log as a text from that customer and buzz the phone. Until week 17, meet every haggle in the middle automatically, on the server. Show door lines as captions with the speaker's name in WBP_Captions from week 3, using the event's Line and Bag Line and the FirstDoor scenes on a first visit. Their hello line (DoorHello) is on the GetVisitorsAtDoor list: show it when AnswerDoor returns true, not before. The server picks the row of each door line, as it does for texts, so every player reads the same one. Tell me what's left for me.

2. Drag `SM_Cash_Fold.glb` and `SM_Cash_Bill.glb` from `SourceArt/Economy/` into `Content/FeloniousActivity/Economy`.

### Part 2: Your parts

1. **Dress `BP_Visitor`.** Lenny, Kai and Nadia each have a gray-box body and head, about 165 to 180 cm tall. Drag them from `SourceArt/Characters/Visitors/` into `Content/FeloniousActivity/Characters/Visitors`, then follow [The people at the door](../../../SourceArt/later-models.md#the-people-at-the-door) for where the head goes and which way they turn. (A capsule with a box for a head works too, if you'd rather sell something first.) Give each regular a different color, from a **Map** variable of customer name to color: it's how they're drawn, nothing more. No name tag over their head: the [screen design](../../ui/README.md#6-at-the-door-through-the-chain) has the captions say who's talking, as people do through a door.
2. **The hallway.** They stand outside the front door, in [the hallway](../../level/studio-layout.md#the-hallway). If you built it in the layout's [bonus session](../../level/studio-blockout.md#bonus-session-the-hallway), check that `Spot_Visitor` and `Spot_VisitorArrive` are in the level. If not, build it now from that session: gray boxes, 180 cm wide, with only the rows marked 1 in the table.
3. **The knock.** Open `BP_FrontDoor`. On BeginPlay, add a **Branch** on **bChained** and carry on from **True** only: the closet's door is a child of this Blueprint, and it must not knock. Then bind the game state's Economy **On Economy Event**, as the phone did in week 14 (every PC, no Switch: a knock is only a look). Until sounds arrive in week 22, when **Type** is **Visitor Arrived**, shake the door a little with a Timeline, three times. That's the knock. Better: each regular's own knock is [ready-made](../../animation/README.md#the-other-motions), so you can tell who it is by eye before there's any sound. The same page has the hand reaching through the gap, the walk, the nod and the head shake.
4. **Captions.** Check `WBP_Captions` from week 3 shows the speaker's name before the line, in capitals (a color as well is fine, never a color alone), on a dark box. No more than two captions show at once, each of up to three lines. Use `WBP_Text` with **Role** `Caption`. A line wraps at about 40 characters; ask Claude to split anything over three lines into two captions at the end of a sentence, and to work out how long each stays from its length: about a second, plus one for every 15 characters, both as variables you can tune. Claude's code calls its `ShowLine`. [More on captions](../../demo/settings-and-accessibility.md#captions).

### Part 3: Play a full evening

1. Play with the 2-minute day and seed 1. Accept Lenny's order on day 1.
2. Bag a quarter (7 g) on the scale while you wait.
3. At his visit time (9 p.m. in the plugin's seed 1 test), the door shakes. He's standing in the hallway.
4. Press E on the door: it opens to the chain, and his caption says hello (`DoorHello`). Hold the bag, look at the gap and click: he takes it. He haggles first, because your $10 a gram is above his $9: he offers about $63 for a 7 g bag, and the stand-in meets him in the middle at about $67, with his `MetInMiddle` line. Cash changes hands through the gap.
5. **A light bag:** on Kai's eighth, seal a bag at 3.0 g. Kai lets up to 0.3 g go (`LightBagToleranceGrams` in `DT_Customers`), so at half a gram short he grumbles (`LightBag`) but pays. A bag that looks like a smaller size is refused at the door and nothing changes: for an eighth, that's anything under 2.25 g, half way down to a gram.
6. **Nobody answers:** accept an order and don't open the door. After two in-game hours (`DoorWaitMinutes` in `DT_GameRules`), they give up and leave, and the phone buzzes with a text about it (`NoAnswer`). Lenny's is *I knocked. Then I did the knock. Nothing.* Then try it with the door open: open it to somebody, hand over nothing and wait. They leave after the same two hours, and no text comes, because they saw you.
7. **Send them away:** with someone at the open door, press E: the door closes on them, which calls **Send Away**, and they leave.
8. **No order, no knock:** decline everything for a day. Nobody comes.
9. **Two players:** the client sees the visitor, the door and the hand-over, and reads the same captions. Hand over the bag from the client window: it works the same, through the server. Then once with the **Bad** network profile.
10. **Quit with somebody at the door.** In `BP_GameState`, tick Economy's **Save And Load**, for this one test. Press **Play**, type `fa.NextVisitor` to skip to a knock, and press **Stop**. Press **Play** again: the same customer is already standing there, once, with no new knock. (The clock says 7 a.m. again: it isn't saved until week 20.) The pot has started over too, so type `fa.Grow` for a ripe plant, cut it, bag their order and sell it to them. Then type `fa.DeleteSave`, press **Stop** and untick **Save And Load** until week 20.

### Part 4: Give the regulars their manners

Follow [version one of the people outside the door](../../demo/people-at-the-door.md#version-one-inside-build-weeks-15-16-and-22): import `DT_HallPeople`, place `Spot_VisitorWait`, and paste its prompt. After it, each regular walks at their own pace, knocks again in their own time if you don't answer, and waits their turn if someone else is at the door. Its own **Done when** list says how to check.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Nobody comes after you accept | Their knock comes on the hour of their visit time, that evening. Print the order's **Visit Minute** from the phone and the clock's minute |
| The visitor appears in the server window only | `BP_Visitor` must replicate, and only the server spawns it |
| Clicking with the bag does nothing | The door must be open to the chain, and you must be looking at the gap. The trace may hit the door instead of the visitor; tell Claude which you looked at |
| They walk away at a fair price | Check **Price Per Gram USD** in the view: it should be 10 unless you changed it. Next week sets it on the phone |
| Two visitors at once | Possible: a customer waits two in-game hours, so the next can turn up while the first is still there. Part 4 gives them a line to stand in |

**Done when:**

- [ ] An accepted order brings a knock, and a bag-for-cash swap through the chain
- [ ] A light bag gets a grumble
- [ ] Nobody knocks without an order
- [ ] A knock you miss ends with that regular's text on the phone
- [ ] With two regulars there at once, the second waits until the first has gone
- [ ] Player 2 sees the door, the customer and the swap, and reads the same captions
- [ ] The hand-over passes the [network check](README.md#every-features-network-check)

**Commits:** `art: add the cash models and the hallway`, `feature: regulars knock and buy through the door chain`, `feature: door lines as captions`.

---

## Week 17: Your price and one line of haggling

*Ideas #270 and #256.*

**Goal:** set your price per gram on the phone. Each regular pays, haggles once, or leaves. Haggling is one choice: hold your price, or meet in the middle.

**Before you start:** weeks 15 and 16 are merged. Branch `mcp/price-and-haggle`.

### How each regular decides

- At or below what they usually pay per gram: they pay.
- Above that, up to their haggle limit: they make one counter-offer (**Haggle Started**, with the offer).
  - **Meet in the middle:** they pay half way between.
  - **Hold your price:** they may walk, more likely the closer you are to their limit (`WalkAwayChanceAtLimit`).
- Above their haggle limit: they leave (`TooExpensive`).

All of these numbers are in `DT_Customers`. The prices you can set run from $4 to $30 a gram (`PlayerMinPricePerGramUSD` and `PlayerMaxPricePerGramUSD` in `DT_GameRules`).

### Part 1: The price screen

1. Ask Claude:

   > Build week 17 of docs/guides/build-weeks. Remove the meet-in-the-middle stand-in from weeks 15 and 16. Check that Request Set Price and Request Answer Haggle from week 14 are there and reach the Economy component's SetPricePerGram and AnswerHaggle, and add them if they aren't. Add the price step to DT_GameRules (25 cents), with the struct and check-data.py in the same commit. Following docs/ui/README.md screens 3 and 6, make an empty WBP_PhonePrice for the phone's switcher and an empty WBP_DoorChoices, shown only on the screen of the player who handed over the bag, while the order at the door is Haggling, and removed when it changes, with the cursor shown and looking turned off while it's up. While nobody in the room is that player (after loading, or when they've left the game), it opens by itself for the first player who looks at the haggling customer from up close (no key: E there sends them away). The bag on offer is the server's until the order ends (docs/multiplayer.md): keep it in a container of its own with the save id OnOffer, saved as the sealed bags are (section 22) in the same action as the order, and after loading put it back on the shelf if no order is Haggling. Tell me what to lay out and wire.

2. **`WBP_PhonePrice`**, from the [screen design](../../ui/README.md#3-the-phone-your-price), piece by piece with [its own page](../demo-screens/price.md): the big number you're about to set, and under it **Now**, the price the server has (**Price Per Gram USD** in the view). A **Slider** from the $4 to the $30 limit in `DT_GameRules`, in 25-cent steps, with **−** and **+** buttons. Beside it what each bag costs at the slider's price, from Economy's **Bag Price USD** (it rounds to whole dollars, as cash does, and changes nothing, so it's safe to call on any PC): *Gram $10 · Eighth $35 · Quarter $70*. And the street price from `DT_PackageSizes` as a hint. Moving the slider changes only the widget; **Set price** sends one **Request Set Price**, and **Now** changes when the server's view comes back. Add a Price app to `WBP_PhoneHome` that opens it.
3. **`WBP_DoorChoices`** ([piece by piece](../demo-screens/door.md)): a dark panel with the offer line and two buttons, **Hold your price** and **Meet in the middle** (keys 1 and 2), each calling **Request Answer Haggle**. Their labels say what happens without pronouns, so the same widget works for every customer. The visitor's `Haggle` line arrives as a caption, which already says the offer.

### Part 2: Test with Kai's eighth

Kai pays $10 a gram and haggles up to $12. Seed 1 brings his first order on day 2.

| Your price | Eighth costs | Kai should |
| --- | --- | --- |
| $10.00 | $35 | Pay (`Thanks`) |
| $11.50 | $40 | Haggle. Meet in the middle: pays. Hold: may walk (`HeldLeaves`) or pay (`HeldPays`) |
| $20.00 | $70 | Leave (`TooExpensive`) |

1. Set each price on the phone before you accept his text, because your yes fixes the price. Then try each answer to the haggle.
2. Try the limits: the slider stops at $4 and $30. Ask Claude for a test that sends $3 straight to **Request Set Price**: **Now** comes back as $4.
3. **Two players:** set the price from the client. Player 2's phone shows it as **Now**. Answer a haggle from the client window: the choices show only for the player at the door.
4. **Quit in the middle of a haggle,** once saving is switched on in week 20: press **Stop** while the choices show, then **Play**. The customer still stands there. Walk up and look at them: the same offer comes back, and the bag is neither lost nor on the shelf as well.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The price snaps back | It's kept between $4 and $30. If it snaps back inside that range, the request isn't reaching the server |
| They never haggle | Your price must be above their usual price and at or under their limit. Check the bag cost line on the phone |
| The choices never show | They show only while the order's status is **Haggling**. Print the status from the view. Is the widget made only on the local player's PC? |
| You can't click the choices | **Set Input Mode Game and UI** and **Show Mouse Cursor** when they appear, and undo both when they go |

**Done when:**

- [ ] A high price gets a haggle, a fair price gets paid, and a silly price sends them away
- [ ] Holding your price and meeting in the middle both work, and the right line follows each
- [ ] A price set by player 1 shows as **Now** on player 2's phone
- [ ] Their limits come from `DT_Customers`: change Kai's `HaggleLimitPerGramUSD` to 11 in the CSV, check, reimport, and $11.50 now sends him away. Put it back

**Commits:** `feature: set your price on the phone`, `feature: hold your price or meet in the middle`.

### Extra, later: regulars who push for a discount

The browser game's customers sometimes push for a discount, with a reason ([the price at the door](../../mechanics/16-the-price-at-the-door.md)). Version one's don't, and its screens don't need them. The selling rules already do it in the engine; this is how to try it. It was written without an editor, so tell Claude where it doesn't match.

1. In the **Content Browser**, open `Content/FeloniousActivity/Data`. Click **Import**, pick `Data/Economy/DT_HaggleReasons.csv`, choose **Data Table** with the row type `HaggleReasonRow`, and click **Apply**.
2. Do the same with `Data/Economy/DT_HaggleRules.csv`, row type `HaggleRulesRow`.
3. Right-click `DT_Customers` and pick **Reimport**, then `DT_GameRules` the same way. Press **Ctrl+S**.
4. Open `BP_GameState`, click the **Economy** component, and under **Economy | Haggling** in the **Details** panel set **Haggle Rules** to `DT_HaggleRules`, row `Demo`, and **Haggle Reasons** to `DT_HaggleReasons`.
5. Under **Economy**, change **Game Rules** to the row `Phone`. **Compile** and **Save**.
6. Press **Play**, press the backtick key, type `fa.Push Lenny ShortOnCash` and press **Enter**. Type `fa.NextVisitor`, then `fa.HandBag 7`. The log says `Haggling`, and `fa.Look` shows the rolls and the reason.
7. Answer with your **Hold** button, or type `fa.SkipHours 2`: saying nothing is holding. A push can also come by text, right after your yes. `fa.Look` then shows the order as `pushing by text`.
8. Set **Game Rules** back to `VersionOne` when you're done.

A bag weighed short or heavy can be charged for what it weighs: `fa.HandBag 6 weighed`. The third answer, their price, is the node **Answer Push**; the door widget above only has two buttons. If the wait runs out in the middle of a push and they pay, **Sale Completed** arrives without anybody handing over, so whatever holds the offered bag must drop it on **Sale Completed**, however the sale happened.

---

## Week 18: The cash jar

*Idea #258.*

**Goal:** a sale's cash goes straight into a jar on the shelf, which fills up as you earn. The money itself lives on the server. Then Checkpoint B.

**Before you start:** week 17 is merged. Branch `mcp/cash-jar`.

### Part 1: Build the jar

This one is all Blueprint.

1. Drag `SM_CashJar.glb` and `SM_CashJar_Fill.glb` from `SourceArt/Economy/` into `Economy/`.
2. Make `BP_CashJar` (Actor). Components: `Jar` (`SM_CashJar`) and `Fill` (`SM_CashJar_Fill`), both at the jar's pivot. The fill is scaled on Z from 0 (empty) to 1 (full).
3. Variable `FullAtUSD`, Float, default 500, **Instance Editable**: how much cash makes the jar look full. It's how the jar is drawn, not what anything costs.
4. Make a function `DrawJar` with an **Economy View** input. On BeginPlay (every PC), call it once with the game state's Economy **Get View**, then bind Economy's **On View Changed** to call it too, as with the plant. In it: Fill's Z scale = **Cash USD** ÷ `FullAtUSD`, clamped between 0 and 1, with **Set Relative Scale 3D** (X and Y stay 1). Hide `Fill` when it's 0.
5. Give the jar's `Graybox_Glass` slot a see-through material: **Blend Mode: Translucent**, **Opacity** 0.3.
6. Put it on the shelf by the front door, at the `CashJar` row of the [studio layout](../../level/studio-layout.md#placement-table). Delete the jar, the bill and the folded cash if you placed them there by hand.

There's no Switch Has Authority anywhere here: the jar only draws what the server sent. That's why a player's PC can't fake the cash.

### Part 2: Count it, and read the welcome note

The jar shows roughly how much there is. Holding E on it counts it exactly, as a caption, and the same paper-note screen shows Mr. Pruitt's welcome note on the fridge. Both are [screen 7](../../ui/README.md#7-reading-a-note-counting-the-jar) of the screen design.

1. Ask Claude:

   > Build week 18, part 2. Add the story scenes' row struct for Data/Story/DT_StoryScenes.csv if it isn't there yet, and a server-only Tell Player node that shows a caption on one player's screen only. Tell Player takes a row name of DT_ScreenText and the values to fill in, as the Screen Text node from week 11 does, so counting the jar can show the row Jar_Count with {Cash} filled from the economy view's CashUSD, rather than a sentence typed into a Blueprint. Make an empty WBP_NoteView that shows one Note-channel line, filled by the token helper, and a BP_Note holdable item whose E opens it on the holder's screen. Tell me what's left for me.

2. **The jar's prompt.** Add **BPI_Usable** to `BP_CashJar`. **Get Use Prompt:** **Verb** from **Screen Text** with the row `Verb_CountJar` (it says *Count*), **Action** `HoldInteract`. **On Used**, on `HoldInteract`: call **Tell Player** with the **User**, the row `Jar_Count` of `DT_ScreenText`, and the Economy's **Get View** → **Cash USD** to fill in. **On Used** runs on the server, where the cash is always the true number.
3. **`WBP_NoteView`** ([piece by piece](../demo-screens/note.md)): a full-screen **Image** for the paper and a **Text** on top in big type. E or Esc puts it back.
4. Import `DT_StoryScenes` with the row type Claude names, if it isn't in yet. Place a `BP_Note`, with `SM_Note_Welcome` as its mesh, on the fridge, at the `Note_Welcome` row of the [studio layout](../../level/studio-layout.md#placement-table), showing the `Pruitt_Welcome` scene. Delete the plain note model if you placed one there by hand.

### Part 3: Test it

1. Play with seed 1 and the 2-minute day, and sell three bags over the first days. The jar rises in three steps: $60 at the start, about $127 after Lenny's first sale, and so on.
2. **Player 2 sees the same level.** Check both windows after each sale.
3. **Count it:** hold E on the jar. A caption shows the exact cash, only in your window. Do it from the client window too.
4. **The note:** pick up the welcome note: it shows the real rent amount and day from `DT_Bills`, not `{Rent}`.
5. **The cheat test:** in `BP_Player`, add a keyboard event **9** that calls Economy's **Debug Set Cash** with `1000`, with no Switch Has Authority. Press 9 in the **client** window: nothing happens, in either window, because **Debug Set Cash** only works on the server. Press it in the server window: the jar fills, which is what a test key on the server is for. Delete the key afterwards.

### Checkpoint B

Seed to cash in one sitting, sped up through the day-length table if needed.

1. Set `RealMinutesPerGameDay` to 5 for this, check, reimport. Seed `0`, so it's a week you haven't seen.
2. Start from an empty pot. Plant, water, raise the lamp, harvest, trim, weigh, name, accept a text, sell at the door, watch the jar.
3. Note the real minutes from Play to the first cash in the jar, and anything that confused you, bored you or felt good.
4. Ask Claude:

   > I just played Checkpoint B of docs/guides/build-weeks. Here are my notes: (paste them). What should I look at first, and which numbers in Data/ are the knobs for it? Don't change anything yet.

5. Set the day length back to 15.
6. Then one new first-timer for 15 minutes, at normal speed. [Checkpoint B in the playtest kit](../../playtest/README.md#checkpoint-b-week-18) says what to look for.

**Done when:**

- [ ] Three sales fill the jar in steps, and player 2 sees the same level
- [ ] Adding cash from the player's side is refused
- [ ] Holding E on the jar shows the exact cash, and the welcome note shows the real rent and day
- [ ] **Checkpoint B:** seed to cash in one sitting, with notes on what to fix
- [ ] One new first-timer has played day 1 for 15 minutes while you watched

**Commits:** `art: add the cash jar`, `feature: a cash jar on the shelf that fills as you earn`, `feature: hold E on the jar to count the cash`, `feature: the landlord's welcome note on the fridge`. Then tick **Weeks 14 to 18** on the [roadmap](../../roadmap.md).

---

[← Weeks 10 to 13](weeks-10-13.md) · [Build weeks](README.md) · [Weeks 19 to 22: rent, sleep, saving and sounds →](weeks-19-22.md)
