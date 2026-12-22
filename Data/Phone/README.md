# Phone data

How everybody writes on the phone, and every text and voicemail that isn't an order or part of a scene. None of it is in the game yet: it starts in demo version 3, when the phone gets its voicemail page. The design is [the phone between the scenes](../../docs/story/phone.md), and every message is in [the phone script](../../docs/story/phone-script.md).

| File | What it holds | Rows |
| --- | --- | --- |
| [DT_PhoneContacts.csv](DT_PhoneContacts.csv) | Everybody and everything that can write: the name on the screen, and how they text | 47 |
| [DT_PhoneItems.csv](DT_PhoneItems.csv) | Each message: who sends it, what sets it off, and when | 119 |
| [DT_PhoneLines.csv](DT_PhoneLines.csv) | The words, with what the player can answer | 239 |
| [DT_PhoneRules.csv](DT_PhoneRules.csv) | How often each kind may come, and whether it buzzes | 8 |

**There is no column that changes anything.** A message here can't take money, move trust, add heat or start a scene, so missing one costs the player nothing. A text that does change something is a scene, and belongs in [DT_StoryScenes](../Story/README.md).

## Check it, then rebuild the script

After changing anything, run these. They work in fish.

- `python3 Tools/check-data.py` checks that everybody sounds like themselves, that each message can be reached and only says what's true by then, and that nothing the player needs is missing.
- `python3 Tools/story.py build` rewrites the script page.
- `python3 Tools/phone.py` prints the 14 days of the demo as one player might get them. `python3 Tools/phone.py 7` is a different player.

## What the columns mean

### DT_PhoneContacts

| Column | Meaning |
| --- | --- |
| `Name` | For somebody in the story, their row in [DT_Characters](../Story/DT_Characters.csv). Every message they send starts with it |
| `Version`, `Release` | When they arrive, as in every table. `Version` 0 isn't in the demo |
| `Character` | Who they are in `DT_Characters`, or in `DT_RivalCast` for the rival crews, or `None` |
| `Brand` | The company, in [DT_Brands](../World/DT_Brands.csv), or `None` |
| `ShownAs` | The name on the thread. A stranger is a number from 555-0100 to 555-0199, which are kept for fiction |
| `Kind` | `Known`: somebody the player knows. `Town`: the landlord's side of life, such as the bus. `Stranger`: a wrong number. `Ad`: spam. Strangers and ads go on the phone's Other list |
| `Age` | Only for a stranger, who is always an adult. For a machine, it's the recorded voice's |
| `FromDay` | The first day they'd write about nothing. They also have to have written to the player before |
| `Case` | `Sentence`, `Small` (every sentence starts small, but names keep their capital) or `Capitals` |
| `Ending` | What every text ends with, such as `- Lenny`, or `None` |
| `MostLetters` | The longest text they send. One part of a voicemail can have 195 |
| `MostInARow` | How many bubbles they send before they wait |
| `ReplyMinutes` | Game minutes before they write back when the player answers |
| `Style`, `Never` | For whoever writes the next one |

The case, the ending and the length are checked on their lines in the story too, and so are Nadia's exclamation marks and MGMT's question marks. An ad has to be from a company in `DT_Brands`, because that's where its name was looked up.

### DT_PhoneItems

| Column | Meaning |
| --- | --- |
| `Name` | The contact, then a word for it: `Kai_Grape` |
| `Kind` | `Warning`, `Tip`, `Notice`, `Chat`, `WrongNumber` or `Spam`. Its limits are the row of that name in `DT_PhoneRules` |
| `ReactsTo`, `Trigger` | What sets it off: see below. `None` for an everyday one |
| `WaitDays` | How many days after it happens. 0 is sent as it happens. Below 0 is before, for the few things the game plans ahead. After a `PhoneCall`, days are counted from getting home |
| `FreshDays` | How many days after that it's still worth sending |
| `FromDay` | The first day it can come, or 0 |
| `TimeOfDay` | `Any`, `Morning`, `Evening` or `Night`. `Any` is from 9 in the morning to 9 at night, or whenever it happens if `WaitDays` is 0 |
| `Follows` | The message it picks up from. It comes on a later day than that one |
| `OnlyIf` | A tag from [DT_StoryTags](../Story/DT_StoryTags.csv) that has to be set |
| `Unless` | A row of [DT_Equipment](../Growing/DT_Equipment.csv). Nobody who owns it gets the message, so nobody is told to buy what they have |
| `Who` | Whether this contact could know. `Anyone`: always. `CameByToday`: they were at the door that day. `Them`: it happened to them. `NotTheirFriend`: whoever it was isn't somebody they sent you |
| `AgainDays` | 0 if it's sent once in a game. Otherwise, how many days before it can come again |
| `Helps` | What it tells the player that's useful, if anything. A `Tip` and a `Warning` always say. If it names something to buy, in brackets, that's the `Unless` |

| `ReactsTo` | `Trigger` is | It happens when |
| --- | --- | --- |
| `HeatEvent` | A row of `DT_HeatEvents` | That cause has added heat |
| `StoryEvent` | A `Tag` in `DT_StoryTags` | The dialogue sends that event |
| `Likes` | A scent | The player can choose what to grow. It has to be that regular's `PreferredScent` in `DT_Customers` |
| `Weather` | `Dry`, `Rain` or `Storm` | That's the day's weather |
| `RivalStep` | A row of `DT_RivalSteps` | A crew has reached that step with the player |
| `RivalMove` | A row of `DT_RivalMoves` | A crew does it. `LeanOnRegular` is about one regular, so its `Who` is `Them` |
| `StopReason` | A row of `DT_StopReasons` | Police could stop the player for it |
| `PhoneCall` | A row of `DT_PhoneCalls` | The player used their one call on it, and is home again |

### DT_PhoneLines

The first row of an `Item` is what arrives. `Next` is the bubble after it. `Choice1` and `Choice2` are what the player can answer, up to 40 letters each, and `Choice1Next` and `Choice2Next` are where each one leads. A choice that leads nowhere is fine: they don't write back. Words the game fills in are in [Tokens.csv](../Story/Tokens.csv).

### DT_PhoneRules

| Column | Meaning |
| --- | --- |
| `Name` | A kind of message, or one of two limits on all of them: `AnyExtra` for the day, `SameContact` for one person |
| `MostPerDay` | How many of these in one day |
| `DaysBetween` | How many quiet days after one. 0 means there can be one every day. Only everyday messages wait for this |
| `FromDay` | The first day of the demo it can come |
| `Buzz` | `Full` rings like an order. `Soft` is one short buzz. `None` only lights the dot |
| `bCounts` | False if it doesn't use up the day's `AnyExtra` |
| `KeepDays` | How many days the message stays in its thread, or 0 if it stays for good. The rest of the thread isn't touched |
