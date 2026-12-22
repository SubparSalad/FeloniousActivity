# The phone between the scenes: who writes, how, and when

**Status: words and rules for demo version 3 onward.** None of it is in the game yet. The texts that carry the story are in [the demo script](demo-script.md), and orders are in [the screens plan](../ui/README.md#2-the-phone-home-page-and-an-order-text). This page is about everything else: small talk, notices, wrong numbers, ads and voicemails.

Every message is in [the phone script](phone-script.md).

## The short version

- **114 messages, 78 of them in the demo.** A 14-day game gets about 25, at most two a day, so a second game reads differently.
- **Everybody sounds like themselves.** How each person writes is a row in a table, and the data check holds their story texts and their small talk to the same rules.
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

1. **What needs an answer stays on top.** An order or a scene that's waiting for you is pinned above every other thread until you've answered it or it has run out.
2. **There are two lists.** People you know and the town are on the main one. Wrong numbers and ads go on **Other**, one tap away, and never add to the number on the phone's icon.
3. **A full buzz always means somebody needs you.** Only orders, scenes and a rival's warning ring like that, and only an order buzzes again. A friend's small talk gives one short buzz. Everything else is silent.
4. **Two a day, all together.** Nobody writes again until two quiet days have passed, or on a day they have a scene. Only a tip about something that just happened doesn't wait: whoever sees your lamp from the street tells you.
5. **They wait their turn.** While an order or a scene is waiting for an answer, while somebody is due within the hour or at the door, and for an hour after a knock from Mr. Pruitt, the inspector or the police, nothing on this page arrives. If the day runs out first, an everyday message goes back in the pile.
6. **Nobody starts with small talk.** They've written to you before, for an order or a scene. A regular who has gone wary, or stopped texting, doesn't chat at all, and the silence says it.

| Kind | Buzz | Most a day | Quiet days after one | From day |
| --- | --- | --- | --- | --- |
| A warning, from the people who want your block | Full | 1 | 0 | Any |
| A tip, from somebody you know | Soft | 1 | 0 | 2 |
| Small talk | Soft | 1 | 0 | 3 |
| A notice, from MGMT or the town | None | 1 | 1 | 2 |
| A wrong number | None | 1 | 1 | 5 |
| An ad | None | 1 | 2 | 4 |
| **All of them together,** not counting a warning | | **2** | | 2 |

These are first numbers to try. They're in [DT_PhoneRules](../../Data/Phone/DT_PhoneRules.csv), so changing one needs no code.

## When it's worth reading

A tip is only ever sent when it's true.

| What happened | Who tells you | What it's good for |
| --- | --- | --- |
| The smell has reached the stairs | Lenny | A fan with a filter |
| Your lamp shows from the street | Kai | Curtains |
| Too many people came today | Kai | Tell some of them tomorrow |
| Somebody came late at night | Nadia | An earlier time |
| A fan runs all night | MGMT | Turn it off |
| There are leaves in the bin | Plumber | Not that bin |
| Kai is bringing a friend | Wren, who has had two fake twenties at the bar | Look at the bills |
| You can choose what to grow | Nadia and Kai | Which smell each of them likes. Plumber says they'll tell you, and that *you just have to read your texts* |

After the demo, the phone keeps promises other pages have made: Kai says somebody has been asking about you, a regular tells you what's being said or who tried to win them over, your phone reminds you about the sticker on your plate, and the night before a robbery there's one more wrong number. The data check fails if one of those has no message.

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

The number belonged to a man called Desmond, who changed it to get some peace and quiet. His dentist's machine still writes. His bowling team is one short. Arlo next door wants the ladder back, because he's on the roof. On day 8 his sister leaves a voicemail with a whole room behind her, because it's his birthday. On about day 12, he writes himself, to ask whether anybody has called.

By then you've had a dozen harmless wrong numbers, and you've stopped worrying about them. That matters in Update 1, when somebody asks for Danny and wants to know if you're home.

Two more stories run underneath: a prize machine that can't bring itself to stop, and a pizza.

## How the phone picks

The server picks each morning, once, for everybody.

1. **Take what could come today.** The day is right, it hasn't been sent, what it follows has been, and what it answers has happened no more than `FreshDays` ago.
2. **Put it in order.** Warnings, then tips. Then what answers something, then the next part of a story, then what has a day of its own, then the rest, shuffled.
3. **Go down the list** and take each one that still fits the limits above.
4. **Give each a time** in its part of the day, and hold it back while the phone or the door is busy.

`Tools/phone.py` does the first three the same way, so you can read a whole game's phone without the game.

## See it

Open **Terminal**, **New Terminal** in VS Code and type one of these:

```
python3 Tools/phone.py
python3 Tools/phone.py 7
python3 Tools/phone.py Kai
python3 Tools/phone.py SmellLeak
```

The first prints the 14 days of the demo as one player might get them. Any number prints a different player's. A name shows how that person writes and everything they can send. Something that can happen shows who would write about it.

## Add a text

1. In VS Code, open **Data**, then **Phone**, then **DT_PhoneItems.csv**. Copy a line like yours from the same person, paste it on a new line, and change the first word, for example to `Kai_Pigeon`. If it's just talk, `Kind` is `Chat`, `ReactsTo` and `Trigger` are `None`, and the numbers are `0`.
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
- **An answer is only words.** The server writes it to the log and sends the reply after `ReplyMinutes`. Nothing else happens.
- **Version 3 needs only the main list.** Other arrives with the first wrong numbers and ads, in version 5.
- **Voicemails** are read as words on the voicemail page. Recording them costs money or a day with a microphone, so that waits for a yes.

## Left for later

- **A crew member who has had a better offer** (Update 2) is the one thing in the rivals' tables that still needs its text. It depends on who you've hired.
- **Three texts about the one phone call after an arrest** are set for stage 3, with the rest. If this is built sooner, they can move to stage 2: Nadia on knowing a number by heart, Night Heron's own number, and whoever picked up when you misdialed.

## Checked against the content rules

- **Everything is invented (6):** the companies, the numbers and the people. The numbers are 555-01 ones, kept for fiction, and no line may hold a web address.
- **Adults only (5):** every stranger has an age. Ash's brother is only talked about, and never writes.
- **Nothing is taught (10):** the fakes, the bin and the smell stay at the level of a neighbor's remark.
- **Nobody is laughed at** for being poor, ill, old or alone. The machines, the bus and the landlord are fair game.
