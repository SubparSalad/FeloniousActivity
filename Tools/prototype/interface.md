# How the browser prototype's parts talk to each other

This page is for whoever changes the [browser prototype](README.md). It fixes what the screens may ask the game core and what the core answers, so either side can change without breaking the other.

## One entry point

The core has one function, in C:

```
const char* proto_call(const char* line);
```

One line of text goes in, one line of JSON comes out. The answer stays valid until the next call. Everything goes through it, so the same list of lines gives the same list of answers in a browser, in Node and in a native program. That's what the test compares.

`core/NativeMain.cpp` wraps it for a terminal: it reads lines on standard input and prints one answer per line. It is left out of the browser build.

### Calls that aren't the player's

| Line | Answer |
| --- | --- |
| `rules` | The numbers and lines that never change during a run: see [Rules](#rules). |
| `tables` | Reads every table again, for a page that has [changed some of their numbers](#the-sandboxs-numbers). The game that was on is over. Answers like `rules`. |
| `new <seed> <tester> [phone]` | Starts day 1, by the newest rules (`NewRunPreset` in `core/World.h`), and a new sitting's log. `seed` is a whole number; the same seed plays the same week. `tester` is a label such as `P1`, letters and digits only, never a name. With `phone` on the end it plays by the `Phone` row instead: those rules at [a phone's pace](../../docs/browser/mobile-game.md#the-phones-pace). Answers with a [reply](#the-reply). |
| `resume <save>` | Continues from a save made by `save`, by the rules that run was started with, and starts a new sitting's log. A reply. One that can't be opened leaves the game that was on as it is. Rules this page doesn't know are refused with `NewerSave`. |
| `tick <ms>` | Real milliseconds since the last tick. A reply. |
| `view` | The whole [view](#the-view), changing nothing. |
| `save` | `{"save":"..."}`: the game as it is right now, as one word of plain text, or `""` before `new`. |
| `book` | `{"book":"..."}`: the sticker book as one word of plain text, to keep outside the run, or `""` before `new`. |
| `book of <save>` | `{"book":"..."}`: the sticker book that save holds, or `""`, changing nothing. |
| `book <text>` | Adds a book kept earlier to the run that's on: stickers, names and counts, nothing counted twice, but not the book's streak. A reply, refused with `BadSave` or `NewerSave`, and nothing changes. |
| `book new <text>` | The same for a run just started, which also takes the book's streak. |
| `sandbox` | This run plays by other numbers than the game's own, so it earns no stickers. A reply. |
| `log` | `{"log":"..."}`: this sitting's [session log](../../docs/playtest/session-log.md). |
| `state` | `{"state":{"Plant:Pot1":"...","Batch:Tray1":"...","Money":"...","Bags:Shelf":"..."}}`: the save sections the session log starts from, as hexadecimal, for the test that replays the log. Compare them right after a `wake`, where the log's last line is the game's last minute. `Orders` holds a running sum that a replay adds up in bigger steps, so its last digit may differ. |
| `truth` | The numbers the player isn't shown (true bag weights, the plant's water and health, and what each regular has told about themselves: `told`, `stepsTold` of `steps`, `nextStep`, and the `toldDay` of the last one), for a designer's readout and for the test. |

**Pots.** The core holds a list of pots, one for now, and saves each under its own key in the Plant section: `Plant:Pot1`. A pot in a save under another key is kept and written back as it came, and isn't grown or shown. Commands and the `pots` view name a pot by that key.

**One air.** In a run with loose seeds, the pots of the closet share their air. From the hour a male opens (`joint.open`), every flowering female in another pot that has no seeds yet gets his pollen, a bought plant too. `pull` before that hour, and nothing comes of him. The rules are the simulation's (`Growing/ClosetPollen.h`).

**The envelope.** `pot.seeded` is `dark` once her seeds can sprout and `pale` before, and always `pale` for a female's own pollen, which never does. When `trim` cuts a plant with dark seeds, up to `SeedsPerEnvelope` of them (`DT_GameRules`) go in an envelope on the shelf in the same save, and a `Seeds` cue says so. Pale ones are lost. The shelf keeps `EnvelopesKept`; one more stays until `tip` throws one of them out. Which plants the seeds grow into is settled already (`Growing/CrossBook.h`), so a reload changes nothing. `sow` plants the next seed of an envelope in any pot with soil and no plant.

**A cross's name** belongs to the cross, not to the run. A bought strain has its own name and is never asked for one. The first bag of a cross that has no name opens the naming box, and every later harvest of that cross, in any generation, takes the name without asking.

**The family.** A cross keeps its one name while it goes on: two of its plants give seeds one generation further. An envelope says which from F2 on (`generation`), and the sticker book keeps what each name was bred from (`of`, mother first) and the furthest generation there has been. The book keeps that itself, because the cross stays with its run. A Sandbox run puts nothing in the book, so its own named crosses are told beside it, in `book.bred`.

### Time

The page calls `tick` about ten times a second while it is visible, with the real milliseconds since the last call. Pausing is simply not ticking. The core adds the time to the sitting's clock and moves the game on in whole game minutes: 625 real milliseconds each at the PC's pace and 500 at the phone's, from `RealMinutesPerGameDay` in `DT_GameRules`. One call never adds more than `TickMaxMs`.

Game minutes only pass while the [phase](#the-view) is `awake`. `sleep` runs the whole night inside one call.

## The reply

```
{ "ok": true, "why": "", "cues": [ ... ], "view": { ... } }
```

- `ok` is false when the core refused the command. Then nothing changed, and `why` holds a [reason](#reasons).
- `cues` are things that happened just now and won't be said again: a buzz, a knock, a line somebody says. Oldest first.
- `view` is what the screens draw from, after the command. On this line it holds only the parts that changed since the last reply, because the phone's texts alone can be longer than everything else together. `core.js` puts the parts back into one whole view, so the screens never see the difference.

The page never keeps its own copy of the game. After every reply it draws the view it was given.

## What the player does

Every action is one line. Words are separated by single spaces.

A command about a pot (`soil`, `seed`, `pour`, `look`, `pick`, `cut`, `clear`, `joint`, `pull`) may end with its key, `Pot2`: without one it means `Pot1`, and a pot that isn't there is refused with `NoSuchPot`. `lamp <cm> Lamp2` moves the second lamp (`NoSuchLamp`). There are more pots and a second lamp only once they are owned.

| Line | What it asks for | Refused with |
| --- | --- | --- |
| `closet` | The closet door swings open. | |
| `closet shut` | It is shut. The plant can't be seen or reached behind it, and no light gets in. | |
| `switch [on\|off]` | The room's light goes on or off; with neither word, the other way round. Lying down puts it out for the night, and in the morning it is back where it was. | |
| `dial <on> <off>` | The lamp's timer: the hour it comes on and the hour it goes off, 0 to 23. Send it when the hand lets go. `dial off`, or the same hour twice, is always on. | `NoTimer`, `BadNumber` |
| `pick` | Pick the male flowers off, all of them. | `NoMaleFlowers` |
| `look` | A full second spent looking at the plant. Send it once per look, at most every `LookAgainSeconds`. | `NothingPlanted` |
| `soil` | Fill the pot from the soil bag. | `HasSoil` |
| `packet` | Take in the second seed packet and what hangs with it (the lamp's timer), off the door handle. It comes on the day and hour the preset says (`SecondSeedsDay` and `SecondSeedsHour` in `DT_GameRules`), once in a run, and waits until this line. | `NoPacket` |
| `seed [<kind>]` | Plant a seed. `kind` is a `DT_Seeds` row, such as `RentParty`; with none it is the starter's. The seed starts with the water `StartWater` in `DT_PlantRules` gives it. | `NeedsSoil`, `AlreadyPlanted`, `NoSeeds` |
| `feed` | One capful of plant food into the can. It goes in with the next pour, and is not saved until then. | `NoFood` (rules without hunger), `NothingPlanted`, `CapfulInCan` |
| `pour <ms>` | The can has been pouring for this many real milliseconds since the last `pour`. At most `PourSliceMaxMs` per line. | `NothingPlanted`, `BadNumber` |
| `pour end` | The can came up. The pour becomes one watering. | |
| `lamp <cm>` | Move the lamp to this height above the soil. It is kept inside the chain's travel. | `BadNumber` |
| `lamp end` | The hand left the chain. | |
| `own <row> <n>` | Own `n` extra pots (`Pot_11L`, up to 2) or a second lamp (`Lamp_GC75`, 1), until the shop sells them. In the Sandbox only. A pot with soil or a plant in it stays. | `NotSandbox`, `BadNumber`, `PotInUse` |
| `cut` | Start harvesting: the trimming mini-game opens. | `NothingToCut` |
| `trim <clean> <of>` | The mini-game ended with this many clean cuts out of `TrimCuts`. The buds land in a new tray on the table, or, where they come off wet, in the basket. | `NotTrimming`, `BadNumber`, `TooFast` |
| `trim cancel` | Put the scissors down. The plant stays. | `NotTrimming` |
| `clear` | Pull a dead plant out of the pot. | `NotDead` |
| `breeding` | The Sandbox's: bag seed and regular Afghan Kush, half of them male, with a text from Plumber about them. | `NotSandbox` (not after `sandbox`), `NoBreeding` (given already, or no genes in these rules) |
| `loose male` or `loose female` | The Sandbox's: which sex the next loose seed turns out to be. | `NotSandbox` |
| `joint` | The close look at the flowering plant's stem joints. From it on Plumber talks about a male. | `NothingPlanted`, `NotFlowering` |
| `pull` | Pull a male out of the pot. | `NothingPlanted`, `NotAMale` |
| `tip <lot>` | Throw out the envelope with this `lot`, while the shelf holds one too many. | `NoEnvelope`, `ShelfNotFull` |
| `sow <lot> [PotN]` | Plant the next seed of this envelope, in the pot named or the first. | `NoEnvelope`, `AlreadyPlanted`, `NeedsSoil`, `ShelfFull` (one has to be tipped out first), `NoSuchPot`, `ClosetShut`, `Dark` |
| `stash` | Carry the stash jar from the closet shelf to the table. What the player thinks of it comes back as a `Say` cue. | `NoStash` |
| `phone` | Pick the phone up. It stops buzzing. | |
| `read <contact>` | Open that thread. Its texts count as read. `contact` is the character's row name, such as `Lenny`. | `NoSuchThread` |
| `accept <order>` | Say yes to an order text. | `NoSuchOrder`, `NothingToSell` |
| `decline <order>` | Say no. | `NoSuchOrder` |
| `less <order> <size>` | Offer a smaller bag than they asked for, one of the order's `less` sizes. Once an order. | `NoSuchOrder` |
| `price <cents>` | Set your price per gram. It counts from your next yes. It lands on the nearest `PriceStepCents` inside the rules' limits. | `BadNumber` |
| `tray <key>` | Weigh from this tray. | `NoSuchTray`, `TrayInCloset`, `PanNotEmpty`, `StillHanging` |
| `size <package>` | Make this bag size, such as `Eighth`. | `NoSuchSize` |
| `add <grab>` | Drop a `handful`, `pinch` or `crumb` from the tray onto the pan. | `NothingToWeigh`, `TrayEmpty`, `NoSuchGrab`, `Damp`, `StillHanging` |
| `take <grab>` | Take one back off the pan. | `PanEmpty`, `NoSuchGrab` |
| `seal` | Seal what is on the pan into a bag. A harvest's bag carries the strain's name. The first bag of a cross you bred that has no name yet opens the naming box instead, and seals once the name is in. | `PanEmpty`, `NoBaggies`, `NameFirst`, `Damp` |
| `name <text>` | The name of the player's own cross, as they typed it. The label's rules check it (`Naming/ProductName.h` and `DT_RefusedNames`): Latin letters, digits, spaces, `-` and `'`, and no real brand. A name that another cross, the run or a shop strain has is taken. | `NotNaming`, `NameEmpty`, `NameTooLong`, `NameCharacters`, `NameRefused`, `NameTaken` |
| `suggest` | Ask for an invented name to put in the box, one that isn't taken. It comes back as a cue. | `NotNaming` |
| `door open` | Open the door as far as the chain. | |
| `door close` | Close it. Somebody still waiting for a bag is sent away. | |
| `offer <bag>` | Hand this bag through the gap. `bag` is the number on its label. | `DoorShut`, `NobodyThere`, `AnswerFirst`, `NoSuchBag`, `BagTooLight`, `BagMoldy` |
| `val yes\|no` | Answer Val's Saturday text: come by, or not this week. Only by rules where she is switched on (`bBuysExtra`). | `ValNotAsking`, `ValTooLate` |
| `val put <tray> <grams>` | With Val at the open door: how many grams of this jar are in her tin. It sets the amount, so 0 takes the jar out again, and more than the jar or the tin holds counts as all there's room for. Nothing is sold yet. | `DoorShut`, `NobodyThere`, `ValNoJar`, `ValMoldy`, `ValTooLittle` |
| `val tip` | Tip the tin back out. | `DoorShut`, `NobodyThere` |
| `val close` | She pays for what is in the tin and leaves. An empty tin sends her off with nothing. Closing the door instead leaves the bud in the jars. | `DoorShut`, `NobodyThere` |
| `val now` | For testers: she has texted, whatever day it is and however little there is to sell. | `ValNotAsking` |
| `clip <branch> line\|lamp <at>` | Hang a branch, or move it. `at` runs from 0 to 1000 along the rail. A harvest hangs on one rail, so its other hung branches go along. | `NoBranch`, `NoPlace` |
| `weigh <branch>` | Weigh a branch and write its tag. The tag keeps the first weight. | `NoBranch` |
| `down <branch>` | Take a branch off the rail. Once all of a harvest's are off, it is in its tray. | `NoBranch`, `NotHung` |
| `fill <jar> <grams>` | Pour this much of the harvest in the tray into the empty jar. It is jarred once all of it is in. | `NoJar`, `TrayEmpty`, `JarFull`, `NoAmount` |
| `lid <jar> on\|off` | Take the lid off a jar, or put it back. | `NoJar`, `Unknown` |
| `hold` | In a haggle: hold your price. | `NotHaggling` |
| `middle` | In a haggle: meet in the middle. | `NotHaggling` |
| `theirs` | In a haggle where they push for less (`push` isn't empty): let them have it for what they offer, or charge what a thin bag weighs. | `NotHaggling`, `Unknown` where the preset has no pushes |
| `count` | Count the jar. The total comes back as a cue. | |
| `sleep` | Lie down. The night passes, the game saves, and the phase becomes `summary`. | |
| `wake` | Leave the summary. The next morning starts. | `NotAsleep` |
| `saw <what> <which>` | The page tells the core what the player has just been shown, for [the strip's lessons](../../docs/browser/mobile-game.md#the-strip-in-the-growers-cut). `saw line Look` or `saw line Price`: the strip has said that lesson. `saw bud stash` or `saw bud own`: a close look at the stash jar, or at bud of your own. `saw prices`: the price page is open. Nothing in the room changes by it, and it lets go of nothing. | `Unknown` |
| `back` | Somebody is back after a day away (the page reads the clock). One text that was coming today arrives now, or a regular says hello; at most once a game day, and nothing before waking. | |

While the naming box or the trimming is open, every other action but `saw` is refused with `NameFirst` or `TrimFirst`, and the clock keeps running, so the page keeps calling `tick`. Before `new` or `resume` everything is refused with `NotStarted`, and outside the `awake` phase with `NotAwake`.

**The dark and the shut door.** Once somebody has shut the closet, `look`, `soil`, `seed`, `feed`, `pour`, `lamp`, `cut`, `clear`, `pick`, `dial` and `stash` are refused with `ClosetShut`. A closet nobody ever opened refuses nothing. All of those but `pour` and `lamp`, which can be done by feel, are refused with `Dark` when neither the lamp nor the room lights the closet. In a dark room `tray`, `add`, `take`, `seal`, `packet`, `clip`, `weigh`, `down`, `fill`, `lid` and `door open` are refused with `Dark` too. The room is lit by its switch, or by the window from sunrise to sunset.

**Who times a hold.** The page times the gesture, the core owns the amount. For pouring the page reports time as it passes and the core turns it into water. Sealing, sleeping and counting are safety holds: the page runs the hold (`HoldSealMs`, `HoldSleepMs`, `HoldCountMs`) and then sends the one line. Holding Add or Take back at the scale is neither: the page sends one ordinary `add` or `take` for every grab, the first after `HoldGrabDelayMs` and the next every `HoldGrabEveryMs`, so the core can't tell a hold from quick taps.

## The view

```
{
  "phase": "awake",
  "clock":   { "minute": 1532, "day": 2, "weekday": 1, "hour": 1, "minuteOfHour": 32,
               "window": "dark", "night": true },
  "closet":  { "opened": true },
  "light":   { "switchOn": true, "lit": true },
  "dial":    null,
  "pot":     { "soil": true, "planted": true, "seeds": 2, "strain": "ShortNotice", "stage": "Seedling",
               "size": 0.12, "heightCm": 5.3, "budFill": 0, "droop": 0, "yellowing": 0,
               "tipBurn": 0, "legginess": 0,
               "soilWater": 0.62, "soilLook": "dark", "rootsSoaked": false, "dripping": false,
               "harvest": "no" },
  "packets": { "atDoor": null, "gear": [],
               "kinds": [ { "seed": "ShortNotice", "left": 2, "can": "AlreadyPlanted" } ] },
  "lamp":    { "heightCm": 80, "gapCm": 74.7, "intensity": 0.1, "harsh": false, "on": true },
  "trays":   [ { "key": "Tray1", "kind": "stash", "product": "Plumber's Choice",
                 "where": "closet", "grams": 8.0 } ],
  "scale":   { "tray": "", "size": "Eighth", "targetGrams": 3.5, "reading": 0, "exact": false,
               "baggies": 100 },
  "bags":    [ { "number": 1, "product": "Plumber's Choice", "size": "Quarter" } ],
  "orders":  [ { "id": 1, "customer": "Lenny", "package": "Quarter", "visitMinute": 1260,
                 "status": "Accepted", "bagPriceCents": 7000 } ],
  "phone":   { "lit": true, "unread": 1, "priceCents": 1000,
               "threads": [ { "contact": "Lenny", "unread": 1, "entries": [
                 { "minute": 610, "line": { ... }, "about": "", "order": { "id": 1, "package": "Quarter",
                   "visitMinute": 1260, "status": "Texted", "bagPriceCents": 7000 } } ] } ] },
  "door":    { "open": false, "knocking": true, "knock": "Knock_Lenny", "caller": null, "behind": 0 },
  "jar":     { "cents": 6000 },
  "rent":    { "cents": 16000, "dueDay": 7, "dueWeekday": 6, "daysUntil": 5 },
  "mattress": { "prompt": "SleepUntilMorning", "lit": false, "coming": null },
  "naming":  { "open": false, "refused": false },
  "trim":    { "open": false },
  "can":     { "soil": "HasSoil", "seed": "AlreadyPlanted", "pour": "", "cut": "NothingToCut",
               "clear": "NotDead", "stash": "", "weigh": "TrayInCloset", "seal": "PanEmpty",
               "accept": "", "sleep": "" },
  "summary": null,
  "ending":  null,
  "lessons": { "up": [ { "name": "Look", "tray": "Tray1", "shown": false } ], "done": [] },
  "saves":   12
}
```

| Part | What to know |
| --- | --- |
| `phase` | `title` before a game starts, `awake` while playing, `summary` after a sleep until `wake`, `evicted` when the run is over. |
| `clock` | `minute` counts game minutes from midnight at the start of day 1, like every clock in the simulation. `weekday` is 0 for Monday to 6 for Sunday. `window` is `day`, `orange` or `dark`. `night` turns true at `NightStartHour`. |
| `packets` | Only in a run whose preset has a second packet. `atDoor` is what hangs on the door handle, such as `{ "seed": "RentParty", "seeds": 2, "gear": "Timer_Outlet" }`, or null. `kinds` is every kind of seed this run has had, the starter's first, also when its last seed is planted: `left` seeds, and `can` is empty when `seed <kind>` would work now, or the reason it wouldn't. `gear` is what came with a packet, as `DT_Items` rows. What to print on a packet is in the `seeds` of [the rules](#rules). |
| `pot` | `seeds` counts the starter's kind only; every kind is in `packets`. `strain` is the `DT_PlantStrains` row of the plant in the pot, or empty. `stage` is `Seed`, `Seedling`, `Vegetative`, `Flowering`, `Ripe`, `Overripe` or `Dead`, and empty with nothing planted. The numbers from `size` to `legginess` are the plant model's own look (`PlantSim::FLook`), each 0 to 1 except the height. `soilWater` runs from 0, dust dry, to 1, soaked, and already includes a pour in progress. `soilLook` is `pale` below the comfort band, `dark` inside it and `soaked` above it. `rootsSoaked` means the roots have stayed too wet for a while: a damp ring under the pot. `dripping` is true while water runs out of the bottom. `harvest` is `no`, `early`, `ready` or `late`. `feeding` is true where the rules let a plant go hungry, so there is a bottle; `capful` while one waits in the can. Only a plant that flowers by its nights has the rest: `waitingForNight` is the two white hairs where a leaf meets the stem, on a plant that is old enough and lacks only a whole night. `nightLeaves` is new leaf among the buds after a broken night, the warning. `maleFlowers` come after two in a row, and `malesOpen` runs from 0 to 1, when they open and seed the buds. Open ones can't be picked any more. In a run with loose seeds, any plant, whatever it flowers by, also has `seeded` once pollen has reached it: `pale` while the seeds are young, `dark` once they can sprout. It stays after the male is gone. A plant grown from a cross's seed also has `cross`, what to call it: the cross's name, or its two parents. |
| `lamp` | `gapCm` is from the lamp down to the top of the plant, or to the soil with nothing planted. `harsh` means closer than the burn distance. `on` is false in the hours the timer has it off. |
| `closet` | `opened` is whether its door is open now. |
| `pots`, `lamps` | Only with more than one pot or lamp; `pot` and `lamp` stay the first one's. `pots` is `[{key, sideCm, intensity, pot, can, kinds}]`, with `pot` like the part above and `can` for that pot's commands (`can.seed` there is the starter's packet and `packets.kinds[].can` is the first pot's) and `kinds`, `[{seed, can}]`, one for every packet owned. `lamps` is `[{key, sideCm, heightCm}]`. `sideCm` is to the side of the closet's middle, left below 0. A `Stage` cue names its `pot` when there are several. |
| `envelopes` | `null` but in a run with loose seeds. `{shelf, over, list}`: `shelf` is how many envelopes are kept, `over` how many have to be tipped out, and `list` is `[{lot, name, seeds}]`, oldest first. `name` is the strain or the cross's name, or for a cross with none its two parents, mother first, such as `Maui Wowie x Afghan Kush`. A named cross also has `of`, its parents. From F2 on there is `generation`, the number (2 for F2). `seeds` is how many are left in it. |
| `light` | The room's own light: `switchOn`, and `lit` when that or the window lights the room. |
| `dial` | Null until the timer is owned. Then `{ "alwaysOn", "onHour", "offHour", "can" }`: `can` is empty when it can be turned now, or the reason it can't. |
| `trays` | Loose buds. `kind` is `stash` for the jar that was in the closet on day 1 and `harvest` for a tray you cut. `where` is `closet`, `table`, or `drying` for a harvest in the basket or on the line, which has 0 `grams`: its weight is in `drying`. `grams` is what the tray weighs, to a tenth, without what is on the pan. `product` is the strain's name, or a cross's own name, or its parents until it has one. `named` is there, and true, for a harvest that goes by the player's own name. `naming.of` is there while the box is open: the parents of the cross being named. Where buds come off wet, `damp` is true while it is too wet to bag. `story` is [what the bud tells](#a-buds-story), or null. |
| `drying` | Only where buds come off wet. [The line, the tray and the jars](#the-line-the-tray-and-the-jars). |
| `scale` | `reading` is what the display shows: the true weight on the pan, rounded to the scale's step by the core. `exact` is true while the reading equals the target. |
| `bags` | Sealed bags on the table. A label has the product and the size, never the weight and never whether it came out light. By the rules where the price follows the bud, `from` is the key of the tray it was filled from and `grade` the word stamped on it; otherwise both are empty. `cutDay` is the day you cut it, on a bag of your own harvest only. `moldy` is there, and true, on a bag that would be refused at the door. |
| `orders` | Open orders, oldest first. `status` is `Texted`, `Offered` (they're thinking about your smaller bag), `Accepted`, `AtDoor` or `Haggling`. An `Offered` order has `offered`, the smaller size. Where you're short of a `Texted` order, `less` lists the bags you can offer instead, largest first: `{ "size", "priceCents" }`. An entry of a phone thread that you wrote yourself has `"mine": true`. |
| `phone` | `lit` means an unread text that nobody has picked the phone up for. An entry's `order` card keeps its last `status` after the order ends: `Declined`, `Missed`, `Sold`, `WalkedAway`, `GaveUp` or `SentAway`. Its `bagPriceCents` is what that bag costs at your price now until you say yes, the price you agreed from then on, and what was paid once it is sold. Threads are newest first; entries are oldest first. A text about a bag has `about`, the key of the tray the bag was filled from, so the page can put that tray's label under it. It's empty on every other text. |
| `door` | Through a shut door there is only the knock. `caller` is filled in while the door is open and somebody is there: `{ "customer", "order", "package", "status", "firstVisit", "bagPriceCents", "askCents", "offerCents", "middleCents", "bag", "final", "push", "story" }`, the last seven only while haggling. `push` is `push` when they try for less, `thin` when the bag shows it's thin, and empty for a last offer or a run without pushes. `bag` is the number on the bag on offer. `final` means they have named their price once: `middle` takes the offer as it stands, and `hold` always loses the sale. `story` is [the bag's](#a-buds-story), priced for the size they came for. `behind` counts who waits in the hallway behind them. |
| `val` | Null unless the run's rules switch her on. `asking` and `coming` are the text waiting for an answer and the yes she's on her way for, with `visitMinute`. `here` is her at the door, after any regular. While she's there: `jars` (`{ "key", "kind", "name", "number", "has", "put", "grade", "moldy" }`), `grams` and `cents` in the tin, `most`, `left` to sell afterwards, and `regular` (`{ "name", "grams" }`, or null) for the line under the tin. Her knock is `door.knock` `Knock_Val`. |
| `mattress` | `prompt` is `SleepUntilMorning` before night and `Sleep` after. `lit` is the beam of light that says nothing is left to do. `coming` is the next accepted order still to arrive, `{ "customer", "visitMinute" }`. |
| `can` | For each action, an empty text when it would work now, or the reason it wouldn't, for greyed prompts. `weigh` is about walking up to the scale, so buds on the pan or on any tray on the table are enough. `add` can still be refused there. |
| `summary` | Filled in the `summary` phase: `{ "day", "weekday", "passedOut", "moneyLine", "plantLine", "moneyInCents", "moneyOutCents", "cashCents", "bagsSold", "gramsSold", "bagsOnTable", "gramsOnTrays", "ordersTexted", "customersLost", "rentCents", "daysUntilRent", "rentWeekday", "saved", "harvests" }`. `harvests` has a list of lines for each harvest that sold out that day. The two lines are [lines](#lines). `plantLine` is null on a day the plant is fine, and `moneyLine` is null when the plant line has already said it all. When pollen has reached a plant since the last card, there is also `pollen`: `{ "pots": ["Pot1"], "line": <line> }`. It is said once, but a card that was left without `wake` is said again by the next one. |
| `ending` | Filled in the `evicted` phase: `{ "line", "day" }`. |
| `lessons` | The strip's lessons, which each run gives once. `up` are those whose moment has come, newest first: `name` is `Look` or `Price`, `tray` is the key of the tray with the bud to look at, and `shown` is true once `saw line` has been sent. For `Price`, `tray` is empty once that bud has been looked at, or when all of it is in bags and they have seen a harvest up close before. `done` holds the names of the lessons that are learned. |
| `saves` | Counts the save actions written so far. When it changes, there is a newer `save`. |
| `book` | The sticker book: `counts` (false in a Sandbox run), `earned` and `new` (job rows; `new` are the stickers of the day that just ended), `have` (progress of the jobs whose `of` isn't 0, by row) and `names` (`{ "name", "grams" }`, the heaviest harvest of each product, 0 where none was recorded; a bred one also has `of` and `generation`, 1 for a first cross). `bred` is there only in a Sandbox run with a named cross: `{ "name", "of", "generation" }` for each, never saved in the book. |

### Lines

The core never sends a finished sentence. A line is the table's own row, with the raw values its tokens need:

```
{ "row": "Lenny_Order_01", "speaker": "Lenny", "channel": "Text",
  "line": "Good evening. {Amount} of the {ProductName} please, around {Time}. Same knock. I've been practicing the knock - Lenny",
  "values": { "Amount": { "package": "Quarter" }, "Time": { "minute": 1260 },
              "ProductName": { "text": "Plumber's Choice" } } }
```

A value is one of `{ "cents" }`, `{ "minute" }`, `{ "weekday" }`, `{ "package" }`, `{ "grams" }`, `{ "number" }` or `{ "text" }`. The page turns it into words by [the translation rules](../../docs/translation/README.md#filling-in-the-words): money as currency, a time as 8:00 PM, a bag size by its `DisplayName`, the capital letter rule, and MGMT in capitals. `core/core.js` does this in one place, `core.text(line)`, so no screen fills a token itself.

### Cues

A cue is an object: its type under `cue`, and what it carries beside it, such as `{ "cue": "PhoneBuzz", "contact": "Lenny", "again": false }`.

| Cue | Carries | When |
| --- | --- | --- |
| `PhoneBuzz` | `contact`, `again` | A text arrived, or an unread one buzzes again. The answer to a `decline` comes already read, without a buzz: the player is looking at that thread. |
| `Knock` | `knock`, `again` | Somebody knocks on the shut door. `knock` is a `DT_SoundCaptions` row, such as `Knock_Lenny`. |
| `Say` | `line`, `where` | Somebody says a line now. `where` is `door`, or `thought` for the player's own. |
| `Chain` | | The door opened to the chain. |
| `Priced` | `customer`, `result`, `askCents`, `paidCents`, `story` | How a sale of bud with [a story](#a-buds-story) ended, once: `Sold`, right after `Cash`, or `WalkedAway`, before `CallerLeft`, with `paidCents` 0. |
| `CallerLeft` | `customer`, `how` | The person at the door went: `Sold`, `WalkedAway`, `GaveUp` or `SentAway`. |
| `Cash` | `cents` | Cash came through the gap into the jar. |
| `JarCount` | `cents` | The jar was counted. |
| `Branch` | `type`, which is `Branch` | The Plumber's branch is in the basket, once a run. |
| `Sprout` | | The seed came up while the player was awake. |
| `NightBroken` | | A flowering plant's night was too short or had light in it. It is judged the hour the lamp comes on, and there is no cue for one judged while everybody sleeps. |
| `MaleFlowers` | | That was one too many: it has male flowers now. |
| `Seeds` | `lot`, `seeds` | A cut has just filled an envelope with this many seeds. |
| `Pollen` | `from`, `pots` | In a run with loose seeds: pollen from the plant in pot `from` has just seeded the plants in `pots`. A puff of dust. None while everybody sleeps: the morning card says it. |
| `Stage` | `stage` | The plant moved to a new stage. |
| `PotDrips` | | Water started running out of the bottom of the pot. |
| `ScaleBeep` | | The reading reached the target. |
| `Packet` | `seed` | The second packet was taken in. |
| `BagSealed` | `number` | A bag was sealed. |
| `NameSuggested` | `text` | An invented name for the box. |
| `Nudge` | `step` | The room asks for attention: `OpenCloset`, `FillPot`, `PlantSeed`, `FirstWatering`, `SkipQuiet` or `GoToBed`. The last two are a yawn. |
| `Saved` | | The night's save. Every smaller one only moves the view's `saves`. |

Sounds for the player's own actions (the soil pouring, the snip) need no cue: the page sent the command and saw `ok`.

### Reasons

`NotStarted`, `NotAwake`, `NotAsleep`, `Unknown`, `BadNumber`, `NameFirst`, `TrimFirst`, `HasSoil`, `NeedsSoil`, `AlreadyPlanted`, `NoSeeds`, `NoPacket`, `ClosetShut`, `Dark`, `ShelfFull`, `NoSuchPot`, `NoTimer`, `NoMaleFlowers`, `NothingPlanted`, `NoFood`, `CapfulInCan`, `NothingToCut`, `NotTrimming`, `TooFast`, `NoEnvelope`, `ShelfNotFull`, `NotDead`, `NoStash`, `NoSuchThread`, `NoSuchOrder`, `NothingToSell`, `NoSuchTray`, `TrayInCloset`, `PanNotEmpty`, `NoSuchSize`, `NoSuchGrab`, `NothingToWeigh`, `TrayEmpty`, `PanEmpty`, `NoBaggies`, `NotNaming`, `NameEmpty`, `NameTooLong`, `NameCharacters`, `NameRefused`, `NameTaken`, `DoorShut`, `NobodyThere`, `AnswerFirst`, `NoSuchBag`, `BagTooLight`, `NotHaggling`, `NoBranch`, `NoPlace`, `NotHung`, `NoJar`, `JarFull`, `NoAmount`, `Damp`, `StillHanging`, `BagMoldy`, and for a save that can't be read `BadSave` or `NewerSave`.

## The line, the tray and the jars

Only where buds come off wet (`WetMoisture` over `SellableMaxMoisture`, `core/Drying.cpp`).

```
{ "line": { "apart": 150, "branches": [ { "id": 5, "place": "line", "at": 200, "fat": 1.00, "wetGrams": 20.6, "grams": 6.2,
              "stem": "creaks", "dryness": 0.820, "touching": [6], "moldy": false, "tag": { "grams": 12.3, "hour": 19 } } ] },
  "tray": { "grams": 0.0, "damp": 0.000 },
  "jars": [ { "id": 1, "grams": 0.0, "holds": 22.3, "lidOff": false, "sign": "empty", "damp": 0.000, "aired": false, "smell": "", "fog": 0.000 } ] }
```

- **Branches.** `place` is `basket`, `line`, `lamp` or `tray`; a harvest taken down still damp shows in the basket again. `stem` is `bends`, `creaks`, `snaps` or `crumbles`. `touching` lists the branches closer than `apart`. `tag.hour` is on `clock.hour`'s scale, so `clock.hour - tag.hour` is how many hours ago it was weighed, and it can be negative.
- **Ids.** A jar's number is its harvest's, counting the Plumber's branch, and a branch's is `(harvest - 1) * BranchesPerHarvest + 1` and up. They aren't always 1, 2, 3.
- **Jars.** One for each harvest that is curing, and one empty jar to pour into. `holds` is the whole harvest. `pouring` is there, and true, on the jar being filled; a jar with less than it `holds` and without it has been bagged from or has dried. `sign` is `empty`, `crisp`, `soft` or `fog`, `damp` is the sweat from 0 to 1, and `smell` is words.
- **What a save keeps** is the batch: whether it was hung, on which rail, and the share that touched. Places, tags and a half-done pour are the open page's alone.

## A bud's story

What a harvest is like, why, and how that became its price. It's null by rules where every bag of a grade costs the same (`VersionOne`).

```
{
  "stash": false,
  "label": { "name": "Northern Lights", "hand": "Player", "lines": [ { ... } ] },
  "grade": "Mids", "flawless": false,
  "harvestGrams": 14.5, "bestGrams": 23.4,
  "look": { "trim": 0.3, "health": 0.72, "ripeness": "ready", "trouble": "burn" },
  "lines": [ { ... }, { ... } ],
  "price": { "package": "Eighth", "bestCents": 3800, "usualCents": 3500, "worthCents": 3000, "perGramCents": 850,
             "steps": [ { "cause": "Grow", "kind": "Burnt", "cents": -500 },
                        { "cause": "Cut",  "kind": "Fine",  "cents": 0 },
                        { "cause": "Trim", "kind": "Rough", "cents": -300 } ] }
}
```

- **`label`** is the writing on the jar: what was done to it, never how it turned out. `name` is the product, `hand` is who wrote it (`Plumber` on the stash jar, `Player` on your own) and `lines` are [lines](#lines). So far a label has one line, about the cut. A harvest saved before labels existed has none.
- **Held against the best.** `bestCents` is what this strain could have fetched under this lamp, grown and cut with the most careful hands, and `bestGrams` what that would have weighed. The lamp itself is never blamed. `usualCents` is the street price of the bag, for ordinary bud.
- **Wet buds** are priced as they will be if they come down as soon as they're dry. A moldy bud, or one dried until the smell went, is never `flawless`.
- **It adds up.** `bestCents` and every step together are exactly `worthCents`, in whole dollars. The steps come in the order they happened. The model is `Day/BudStory.h` in the simulation, and Unreal's screens can use the same one.
- **`kind`** is `Fine`, or what went wrong. Grow: `Dry`, `Soaked`, `Hungry`, `Burnt` (the lamp too close, or too much plant food), `Dim` (too far) or `Uneven` (nothing in particular, a little too often). Cut: `Early` or `Late`. Trim: `Rough`. A mistake is named from `BudRemarkPoints` in `tuning.csv` on; a smaller one is `Fine` and may still have a dollar in `cents`. `flawless` is true only when no step cost anything, so the page never says so beside money lost. Under rules without a bottle, a pot that ran out of food was washed out by the can and is told as `Soaked`.
- **`look`** goes straight into the drawing (`web/closeups/bud.js`), and never shows a fault that the words leave out.
- **`lines`** are [lines](#lines) of the player's own, one for each thing wrong or one good one. Only a tray's story has them.
- **The stash jar** came from somebody else: `stash` is true, there are no steps, and `bestCents` is `worthCents`.

What customers say about a bud comes as an ordinary `Say` at the door (what can be seen: leaf, loose, burnt, or nothing wrong) and as a text later (what they found out: weak, sleepy, or great). Each of them says each thing once a harvest. Nobody praises a bag they found light. The night a harvest sells out, `summary.harvests` has its last lines: what it weighed and made, and the two remarks heard most. Sold out means that the buds left don't fill the smallest bag anybody orders, and no bag of it is left that somebody would take. A page closed on that card gets the lines again the next night.

The first time a run meets a fault or a finish, the customer says it plainly and guesses at the step (the bark's situation with `_First` on the end, such as `BudWeak_First`), if they have such a line. After that it's only their own way of putting it. Somebody who buys from the stash jar texts that it's the usual (`BudUsual`), unless the bag was light.

## Rules

`rules` answers with what a page needs once, at the start:

```
{
  "build": "prototype", "gameRules": "GrowersCut",
  "msPerGameMinute": 625, "wakeUpHour": 7, "nightStartHour": 22, "visitFirstHour": 18, "startWeekday": 0,
  "tuning": { "PourSliceMaxMs": 250, "LampMinCm": 25, "LampMaxCm": 140, ... },
  "lamp": { "bestGapCm": 40, "burnGapCm": 25 },
  "water": { "comfortMin": 0.3, "comfortMax": 0.75 },
  "scale": { "stepGrams": 0.1 },
  "price": { "minCents": 400, "maxCents": 3000, "startCents": 1000 },
  "seeds": [ { "seed": "RentParty", "strain": "RentParty", "displayName": "Maui Wowie", "flowersBy": "light",
               "lineage": "...", "peopleReport": "...", "blurb": "..." }, ... ],
  "packages": [ { "row": "Gram", "displayName": "a gram", "grams": 1, "streetCents": 1200,
                  "bagCents": { "400": 400, "425": 400, ... } }, ... ],
  "contacts": [ { "row": "Lenny", "contactName": "Lenny", "displayName": "Lenny", "knock": "Knock_Lenny" },
                { "row": "Pruitt", "contactName": "MGMT", "displayName": "Mr. Pruitt", "knock": "" }, ... ],
  "captions": { "PhoneBuzz": "[Phone buzzes]", "Knock_Lenny": "[Knock knock. Knock.]", ... },
  "note": { "row": "Pruitt_Welcome_01", ... },
  "stashNote": { "row": "Player_Inspect_StashJar_01", ... },
  "namePrompt": { "row": "Narrator_NamePrompt_01", ... },
  "nameRefused": { "row": "Narrator_NameRefused_01", ... },
  "jobs": [ { "row": "FirstThousand", "title": "...", "what": "...", "path": "Money", "spoiler": false, "of": 1000, "money": true }, ... ]
}
```

`seeds` is what each packet says, the starter's first. `flowersBy` is `age` for a plant that flowers by itself and `light` for one that waits for long nights. A `light` plant only grows taller while the lamp never goes off: it needs `dial`.

**Loose seeds** ([your own cross](../../docs/proposals/your-own-cross.md), steps P1 and P2). In a run that has them, `pot.joint` is there from the first hour of flowering and never before: `{ "male", "open", "looked" }`. A male makes no buds, so `cut` is refused with `IsMale`. `truth` says each plant's `sex`, and for the first pot's plant its `parents` (empty for a bought one) and `generation`.

`tuning` is every row of [tuning.csv](tuning.csv), and before them the numbers the page needs from the game's tables, under the page's names: `PourPotSharePerSecond` and `LampStartCm`, `LampMinCm`, `LampMaxCm`, `LampStepCm` (the `WateringCan` and `Lamp_GC75` rows of `DT_Equipment`), `TrimCuts` (`Repeats` of the trim step in `DT_RecipeSteps`), and from `DT_GameRules` `PassOutHour`, `WindowDarkHour` (its `SunsetHour`), `PriceStepCents`, `NameMaxLength` (its `ProductNameMaxLength`), `PhoneRebuzzGameMinutes`, `PhoneRebuzzTimes` and `BagTextDelayGameMinutes`. `bagCents` is what a bag of that size costs at each price the slider can stop on, worked out by the selling model, so the price page never does the sum itself. `note` is the welcome note on the fridge, a [line](#lines). `jobs` is version one's rows of `DT_Achievements` that the core can count. `of` is the number to reach, or 0 where showing progress would give something away (runs in a row, "at most" jobs).

## The page's side: `core/core.js`

The page imports one file and never touches the compiled module:

```
import { loadCore } from './core.js';

const core = await loadCore();   // WebAssembly, or the JavaScript build where that is refused
core.engine                      // "wasm" or "js"; loadCore({ engine: 'js' }) asks for one of them
core.storageLasts                // false where the run isn't kept: the browser forgets it, or the device is full
core.rules                       // the Rules object above. A run with other numbers has its own
core.hasSave()                   // is there a game to continue on this device?
core.newGame({ seed, tester })   // a reply. With { numbers: { Rent: 200 } } the run plays by those
core.resume()                    // a reply: continues the device's save
core.tick(ms)                    // a reply
core.send('pour 100')            // a reply
core.view()                      // the view
core.text(line)                  // a line as a finished sentence
core.clockText(minute)           // "7:42 PM"
core.dayText(minute)             // "Thursday · Day 4"
core.moneyText(cents)            // "$160.00"
core.truth()                     // the hidden numbers, for a designer's readout
core.log()                       // this sitting's session log
core.logs()                      // every sitting kept on this device: { id, tester, started, day, realMinutes, text },
                                 // and { numbers } where its run changed some
core.report(ids)                 // a promise of the replay report's text, for these ids or for all of them
core.steps(id)                   // a promise of one sitting as steps, for openWalk() in walk.js (Tools/playtest/walk)
core.exportLog(id)               // one sitting's log for Tools/replay-session.sh, under the numbers it changed
core.exportSave()                // the save as text, to move a game by hand. Before a game is on, the one Continue opens
core.importSave(text)            // a reply. Spaces and line breaks in the text don't matter
core.sliders                     // the numbers a run can change: { name, title, means, table, row, column, stops, game, text(value) }
core.numbers()                   // what this run changed, such as { Rent: 200 }
core.savedNumbers()              // the same for the run that Continue opens
core.numbersText({ Rent: 200 })  // "Weekly rent: $200 (the game: $160)", a line for each
core.forget()                    // removes the save, the sticker book and the logs from this device
```

Every reply from `core.js` also carries `changed`, the names of the view's parts that differ from the reply before, so a screen can redraw only what moved.

`core.js` keeps the save, the sticker book (`book`) and the logs in the browser's own storage, on the device, under names that begin with `felonious-prototype.`. The book outlasts the run: every new or opened run gets it, and a book from a newer page is never written over. The screens keep the settings, the numbers tried and the title's summary of the last run under names that begin with `fa.`. **Settings, About, Delete everything** clears both. Nothing is sent anywhere: [the session log's privacy rule](../../docs/playtest/session-log.md#privacy) holds here too.

Before a New run or a pasted save takes the place of a save from before the book, the page keeps that save's counts and names. A damaged book is put aside under `book.unread` and recovered from the save where it can be. A later book format takes a new storage key and merges `book` in, because a tab still open on an older page keeps writing `book`.

Only the logs of the latest sittings are kept (`LOGS_KEPT` in `core.js`). Where the device's storage is full, the run comes before them: the logs of older sittings that the device holds go, oldest first, until the run fits. Where it still doesn't fit, or storage fails for another reason than room, the run stays in the page's memory and `core.storageLasts` is false until a later write succeeds. A device that is full when the page opens is still read, so its run is there to continue. A list of sittings that can't be read counts as an empty one: the logs it named stay on the device until **Delete everything**. A sitting whose log never reached the device isn't in `core.logs()`. All of this holds for one page on a run: a second page open on the same run counts the first one's sitting as an older one.

### The Sandbox's numbers

`core/numbers.js` knows which numbers a run can change and how far. The list is the balance sweep's: the rows of [levers.csv](../balance/levers.csv) with `yes` under `Slider`, in that order, each with its stops under `Values`. Starting a run with `numbers` puts them into the page's own copy of the tables and sends `tables`, so the C++ reads them the way it reads any table and nothing in it knows about sliders. A number beyond a slider's ends stops at the end, and one that equals the game's own is left out.

The numbers stay with the run:

- **The save** ends in them after a dot: `<save>.Rent=200,DayLength=20`. A run by the game's own numbers has no dot, and saves from before there were sliders still open.
- **Each sitting in `core.logs()`** has them under `numbers`, because a log only replays the same by the same tables. The report plays such runs apart from the others and says above them what was changed. `core.exportLog(id)` puts them in a line above the log, such as `# numbers Rent=200`, and `Tools/replay-session.sh` plays the log by them.
