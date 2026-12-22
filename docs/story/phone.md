# The phone between the scenes: who writes, how, and when

**Status: words and rules for demo version 3 onward.** None of it is in the game yet. The texts that carry the story are in [the demo script](demo-script.md), and orders are in [the screens plan](../ui/README.md#2-the-phone-home-page-and-an-order-text). This page is about everything else: small talk, notices, wrong numbers, ads and voicemails.

Every message is in [the phone script](phone-script.md).

## The short version

- **119 messages, 76 of them in the demo.** A 14-day game gets about 23 everyday ones, at most two a day, and a second game shares only about half of them. Tips come on top, when something happens.
- **Everybody sounds like themselves.** How each person writes is a row in a table. The data check holds their capitals, their sign-off and their length, in the story and here.
- **Nothing here can be missed in a way that hurts.** No message on this page changes money, trust, heat or the story.
- **Some of it is worth reading.** Kai can see your window from the bus stop. Nadia misses the smell of pines.
- **Your number used to be Desmond's.** People are still looking for him.

## How each of them writes

| Who | You can tell because | They never |
| --- | --- | --- |
| **Plumber** | small letters, flat, takes half of it back | explain a joke |
| **Lenny** | long, polite, exactly what happened, signed *- Lenny*. The slowest to answer | complain without a joke |
| **Kai** | three short bubbles where one would do | use an emoji, or call anybody but Tobes *bro* |
| **Nadia** | full sentences and exact numbers | use an exclamation mark |
| **Wren** | starts with *Hi*, says sorry, then says something lovely | say Nadia is wrong |
| **Tobes** | *Hey hey!* and two questions. The second is the real one | say what he does |
| **Mitch** | two exclamation marks, *buddy*, and back to how much | complain, haggle, or name the warehouse |
| **MGMT** | capitals, signed, bad news first | say please |
| **Mom** | a small thing that happened, then the thing she means | ask for money |
| **Denise** | dry, warm, and it's a tomato | ask what the lamp is for |
| **Nowish** | good news, with a word in CAPITALS | have bad news |

How long, how many in a row, and how fast they answer are in [DT_PhoneContacts](../../Data/Phone/DT_PhoneContacts.csv).

## Nothing you need gets buried

1. **What you need stays on top.** An order, a scene, rent or an inspection is pinned above every other thread until you've answered it. If there's nothing to answer, such as *A PLUMBER IS COMING AT 4*, it stays pinned until the next morning, or until the day it names is over.
2. **There are two lists.** People you know and the town are on the main one. Wrong numbers and ads go on **Other**, one tap away, and never add to the number on the phone's icon.
3. **A full buzz always means somebody needs you.** Only orders, scenes and a rival's warning ring like that, and only an order buzzes again. Small talk and tips give one short buzz. Everything else is silent.
4. **Two everyday ones a day, all together.** Nobody writes again until two quiet days have passed. Nobody makes small talk on a day they have a scene, on the phone or at the door.
5. **Everyday ones wait their turn.** They're held while an order is waiting for an answer, while somebody is due within the hour or at the door, and for an hour after a knock from Mr. Pruitt, the inspector or the police. A scene you haven't answered holds them until the end of that day, and no longer. It stays pinned, and the phone goes on. If the day runs out first, the message goes back in the pile.
6. **What just happened isn't everyday.** A tip or a warning comes within the hour, even on a full day, because tomorrow it might not be true. It only waits while somebody is at the door.
7. **Nobody starts with small talk.** A person has written to you before, from any phone, for an order or a scene. A regular who has gone wary, or stopped texting, doesn't chat at all, and the silence says it.
8. **Under arrest, there's no phone.** It's in a bag at the station, so nothing arrives, and days inside don't count. Anybody the court tells you to stay away from doesn't text until the case is over.

| Kind | Buzz | Most a day | Quiet days after one | From day |
| --- | --- | --- | --- | --- |
| A warning, from the people who want your block | Full | 1 | 0 | Any |
| A tip, from somebody who saw something | Soft | 2 | 0 | 2 |
| Small talk | Soft | 1 | 0 | 3 |
| A notice, from MGMT or the town | None | 1 | 1 | 2 |
| A wrong number | None | 1 | 1 | 5 |
| An ad | None | 1 | 2 | 4 |
| **All the everyday ones together** | | **2** | | 2 |

These are first numbers to try. They're in [DT_PhoneRules](../../Data/Phone/DT_PhoneRules.csv), so changing one needs no code.

## When it's worth reading

A tip is only sent when it's true, and only by somebody who could know.

| What happened | Who tells you | Only if | What it's good for |
| --- | --- | --- | --- |
| The smell has reached the stairs | Lenny | He came by that day, and you don't own the filter | A fan with a filter |
| Your lamp shows from the street | Kai | You don't own the curtains | Curtains |
| Too many people came today | Kai | He was one of them | Tell some of them tomorrow |
| Somebody came late at night | Nadia | It wasn't Wren, who she sent you | An earlier time |
| A fan ran all night | MGMT, next morning | | Turn it off |
| There were leaves in the bin | Plumber, next day | | Not that bin |
| Kai is bringing a friend | Wren, who has had two fake twenties at the bar | | Look at the bills |

**Two hints are small talk.** Nadia misses the smell of pines, and Kai stands in the candy aisle. Each is about the smell that regular likes. Plumber says they'll tell you, and that *you just have to read your texts*, so both come in every game.

After the demo, the phone keeps promises other pages have made: Kai says somebody has been asking about you, a regular tells you what's being said, the one another crew tried to win over tells you so, your phone reminds you about the sticker on your plate, and the day before a robbery there's one more wrong number. The data check fails if one of those has no message.

**Mitch is a clue all by himself.** Everybody else on the phone remembers something, minds something or wants to go home. He's always free, and it always comes back to how much.

## What the phone never says

| Not on the phone | Because |
| --- | --- |
| A storm is coming, or there are cones on the bridge | [The radio](../audio/radio.md) says it, so listening is worth something |
| You sold to an undercover buyer | You'd learn from a text who it was |
| Somebody had a word with your landlord, or called the police | You find out the way you'd really find out |
| Your name, your door or your friends, from a stranger or a company | They've never heard of you |
| How to hide, make or get away with anything | [Content rule 10](../content-rules.md) |

## Desmond

*This part gives the story away.*

The number belonged to a man called Desmond, who changed it to get some peace and quiet. His dentist's machine still writes. His bowling team is one short. Arlo next door wants the ladder back, because he's on the roof. On about day 8 his sister leaves a voicemail with a whole room behind her, because it's his birthday. On about day 12, he writes himself, to ask whether anybody has called.

By then you've stopped worrying about wrong numbers. That matters in Update 1, when somebody you don't know wants to hear if you're home. There are three of those, so no two robberies start the same way, and each always comes the day before. Four harmless ones keep coming back for the rest of the game, and they ask nearly the same thing: is this the shop, are you home, is this Danny. The wrong number should never be the only sign. A car sits outside, or a dog won't stop barking, so a player who missed it still has a chance.

Two more stories run underneath: a prize machine that can't bring itself to stop, and a pizza.

## How the phone picks

The server does this once, for everybody in the game.

**In the morning,** for the whole day:

1. **Take what could come today.** The day is right, it hasn't been sent, what it follows has been, and `OnlyIf`, `Unless` and `Who` all hold.
2. **Put it in order.** First what answers something from an earlier day. Then the weather and what a regular likes, a wrong number with a day of its own, and the next part of a story. Then the rest, shuffled.
3. **Go down the list** and take each one that still fits the limits above.
4. **Give each a time** in its part of the day. Look at the rules again when that time comes, because a scene may have started since.

**During the day,** when something happens that somebody could write about, send that one within the hour. Only the most a day of its own kind can stop it. If it's stopped, the next time it happens sets it off again.

`Tools/phone.py` picks the same way, so you can read a whole game's phone without the game. It can't see hours, orders or who has written to you, so it goes by `FromDay` for that.

## See it

Open **Terminal**, **New Terminal** in VS Code and type one of these:

```
python3 Tools/phone.py
python3 Tools/phone.py 7
python3 Tools/phone.py Kai
python3 Tools/phone.py SmellLeak
```

The first prints the 14 days of the demo as one player might get them, if nobody notices the room. Any number prints a different player's. A name shows how that person writes and everything they can send. Something that can happen shows who would write about it.

## Add a text

1. In VS Code, open **Data**, then **Phone**, then **DT_PhoneItems.csv**. Copy a line like yours from the same person, paste it on a new line, and change the first word, for example to `Kai_Pigeon`. If it's just talk, `Kind` is `Chat`, `ReactsTo`, `Trigger` and `Unless` are `None`, `Who` is `Anyone`, and the numbers are `0`.
2. Open **DT_PhoneLines.csv**. Copy one of their lines, paste it at the end, and change three things: the first word to `Kai_Pigeon_01`, the second to `Kai_Pigeon`, and the words.
3. For a second bubble, add `Kai_Pigeon_02` the same way, and write `Kai_Pigeon_02` in the first line's `Next`.
4. Press **Ctrl+S** in both files. Then open **Terminal**, **New Terminal**, and type these one at a time:

   ```
   python3 Tools/check-data.py
   python3 Tools/story.py build
   python3 Tools/phone.py Kai_Pigeon
   ```

The first says what's wrong and where. The second rewrites the script page. The third shows you the text. What each column means is in [Data/Phone](../../Data/Phone/README.md).

**How to write one.** Read three of that person's texts out loud first. One small thing that happened is enough. If it's a joke, stop on the joke. Never make the player answer.

## Building it

For demo version 3, once the phone has threads and a voicemail page:

- **One new thing on the server:** which messages have been sent and on what day, and what has happened that somebody could write about. It goes in the save.
- **It uses the phone log.** Each text is kept as its row's name, as orders are, so a second player and a loaded game see the same threads, in any language.
- **Everything it listens for already exists** as an event or a table row.
- **A tip is queued when its event fires,** not in the morning, or it would come a day late.
- **An answer is only words.** The server writes it to the log and sends the reply after `ReplyMinutes`. Nothing else happens.
- **Version 3 needs only the main list.** Other arrives with the first wrong numbers and ads, in version 5.
- **Voicemails** are read as words on the voicemail page. Recording them costs money or a day with a microphone, so that waits for a yes.

## Left for later

- **A crew member who has had a better offer** (Update 2) is the one thing in the rivals' tables that still needs its text. It depends on who you've hired.
- **Three texts about the one phone call after an arrest** are set for stage 3, with the rest. If this is built sooner, they can move to stage 2: Nadia on knowing a number by heart, Night Heron's own number, and whoever picked up when you misdialed.

## Checked against the content rules

- **Everything is invented (6):** the companies, the numbers and the people. The numbers are 555-01 ones, kept for fiction, and no line may hold a web address or any other long number. Every company is a row in [DT_Brands](../../Data/World/DT_Brands.csv), with the day its name was looked up.
- **Adults only (5):** every stranger has an age. Ash's brother is only talked about, and never writes.
- **Nothing is taught (10):** the fakes, the bin and the smell stay at the level of a neighbor's remark.
- **Nobody is laughed at** for being poor, ill, old or alone. The machines, the bus and the landlord are fair game.
