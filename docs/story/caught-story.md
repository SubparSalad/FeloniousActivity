# The arrest and court story

*What's said from the first sign that somebody's asking about you to the bus home, in stage 2.*

In the demo, being caught is an ending. In stage 2 it starts something: a night inside, a week to take the police's file apart, and a morning in court. The rules are in [After the arrest](../design/after-the-arrest.md). This page is the story told over them. Every line is in [the script](caught-script.md), and the tables behind it are in [Data/Story](../../Data/Story/README.md#the-story-after-an-arrest). None of it is in the game yet.

## What it's about

**It's a detective game about yourself.** For weeks other people have been watching the player, and the player only saw hints. Now the file is on the table and it says who, what and when. The question isn't only "how do I get out of this" but "who was looking at my door?"

The advice that explains the whole week comes from the quiet one in the cell, if the player sits down next to him: *"Don't read what it says about you. Read who's saying it."* Nobody in the file knows everything. Each of them saw a bit, and each of them can be asked a second question.

Three things keep it from being a punishment screen:

- **Every step gives something.** Pike lets slip what he has when the player dodges. A right guess in the night is an extra appointment. The hearing, the week and the last offer all show their numbers.
- **People are kind in it.** Everybody here is good at a job they'd sooner not be doing to the player. The jokes are about buildings, folders, coffee and soup, never about being poor, ill or locked up.
- **It ends open.** The last thing a player hears is Kai asking *"are you open or are you like. reflecting"*, and under the radiator there's one seed.

## How it goes

| When | What happens | What the player finds out or decides |
| --- | --- | --- |
| **The signs** | Somebody asked about you. A car across the street. [More below](#the-signs) | Whether to go quiet, and who to believe |
| **Six in the morning** | A lot of knocks, a sheet of paper and a blanket in the hallway. If they find nothing, they write "nothing" and go | What the judge signed |
| **The arrest** | It picks up from the raid. Coombs has only ever known a door number, and now he has a name. Doreen is in the hallway, or her peephole goes dark | Whether to say anything |
| **The station** | Dot names every object out loud. The photo. Pike's three questions, with "I want a lawyer" on screen the whole time | Reading the property sheet can turn up a mistake. Three easy lies come back on day 6 |
| **One call** | A number from memory. Seven people can answer, and one of them is a stranger making soup. Mom and Plumber make it nine in stage 3 | Who keeps the room going, and what it costs them |
| **The cell** | A friendly one and a quiet one. Then three in the morning, and memories one at a time | One guess: what gave you away? |
| **The file** | Ms. Abara turns it round on the table | Whether the guess was right, and which lines have a weak spot |
| **The hearing** | A judge half a second behind her own picture does a sum out loud | How to get out: money, a bondsman, rules, or not at all |
| **Day 1** | Home. Everything on the floor, in rows. The seed. The texts | Where to start |
| **Day 2** | Doreen has notes. If she's a friend, she may own up to one of the calls | Who to be angry at |
| **Day 4** | Mr. Sewell calls from his car with an offer | Take it, or trust the week |
| **Day 5** | Somebody would like a box kept warm for one night | How much the money matters |
| **Day 6** | The rulings, one line at a time, from a lawyer trying to be quiet on a bus. Then Pike, about the lies | What's left, and whether the search still stands |
| **Day 7** | Nobody knocks. Somebody should have a key | Kai, Doreen or nobody |
| **Day 8** | A bench outside a courtroom, and whoever came | Sign, plead, or make them prove it |
| **After** | A sentence of a few game days, or none. Then the bus, which is on time for once | How to start again |

Between the fixed days are the appointments, a few surprises that turn up in any order, and the rules as they come up. Someone who waits in county skips the visits, and gets the same offer, the same rulings and the same bench, with the small moments of county jail in between. A second arrest is shorter, and people remember the first.

## The signs

There's no meter for the case. Instead, on some mornings, something reaches the player. The rules pick which sign it is ([how the case file works](../../Plugins/FeloniousSim/README.md#how-the-case-file-works-in-short)), and these are the people who bring it:

| Sign | When | Who and how |
| --- | --- | --- |
| **Somebody's asking around** | A case is open, and still thin | A text from Lenny, Kai, Nadia or MGMT. Doreen rings if she's a friend, and writes if she isn't |
| **The same car twice** | There's enough for police to follow you | A plain dark car across the street, two nights running. If you never look out, somebody mentions it |
| **Records pulled** | Your power bills or your trash are in the file | A new line on the power bill, or whoever noticed the bins |
| **A customer who's too keen** | You've sold to Mitch | A thought after he leaves, one more question from him, or somebody he was friendly to |
| **A friend hears something** | A judge has signed, and it's for tomorrow | A cousin with vending machines, a niece on the county's phones, a man who drives a van. They're usually wrong. This time they aren't |

- **Some are false.** The first two also come now and then when there's no case at all. They use the same lines, so nobody who tells you can know who was asking. The check stops a line in those two that says *police* or anything like it.
- **One at a time.** A sign plays one scene, never all of them: the first in the table that fits, from somebody who's still around, that hasn't played for 28 days. When they've all played, nothing comes. In a case that stays open for weeks, that's the point where you know.
- **Nobody is cut off.** Each sign has at least two scenes from people who never leave: Doreen, Mr. Pruitt or your own eyes. A player who has lost every regular still gets it.
- **Nobody says Mitch.** A sign can say that one of your visitors asks too much. It never says which one, or why ([what the phone never says](phone.md#what-the-phone-never-says)).
- **When it comes.** The detective reads the file at nine. A text comes within the hour, a note under the door by noon, a knock from Doreen in the evening. Something to look at waits until bedtime, and if nobody looked, the next scene comes instead. Nothing comes while the player is locked up.

## The morning they come

The demo's raid is in the evening and ends the run. That one stays as it is. In stage 2 the heat no longer brings a raid, a judge does, and it's at six in the morning.

- **What's said:** the knock, Coombs, one sheet of paper, and whether you can put some socks on. A second search in the same run is shorter.
- **If it's an arrest,** the arrest scenes follow once the search is over. If they come only for the player and leave the room alone, `Arrest_Warrant` is the whole morning.
- **If they find nothing,** and there isn't enough without it, they go. Coombs writes *nothing* and the player signs next to it. Then Doreen has something to say, whatever she thinks of the player.
- **What isn't said:** how a search is done, or how to beat one.
- **Not decided yet:** what happens when the player isn't home at six.

## Who's new

| Who | Age | Voice |
| --- | --- | --- |
| **Ruth Abara**, public defender | 36 | Quick, exact, kind. The hard part first. Thinks best on the bus. What she hasn't got is time |
| **Conrad Loring**, the lawyer you pay for | 58 | Long courteous sentences. Every joke is about the bill |
| **Hollis**, the lawyers' investigator | 66 | Thirty years on the census. Good at doors |
| **Detective Pike** | 49 | Means the kindness, and writes down the answer. Never drinks the coffee |
| **Judge Whitlow** | 61 | Does the arithmetic out loud |
| **Grant Sewell**, prosecutor | 44 | Eleven other folders. Honest about what he won't tell you |
| **Dot**, the booking clerk | 55 | Flat, funny, kinder than she sounds |
| **Norris**, the quiet one in the cell | 63 | Eleven parking tickets and the best advice in the building |
| **Denny**, the friendly one | 28 | Sounds like Mitch on purpose. He's collecting stories he can trade |
| **Maxine**, Night Heron Bail Bonds | 59 | Calls every day. Calls everybody sweetheart |
| **Officer Lusk**, check-ins | 52 | Ninety cases, and usually the wrong folder. Very interested in a boat |
| **Gene**, the evening class | 57 | Claps |

And bit parts: the night desk, the wrong number, Murray who lends soup, somebody from 2C, and the fines office. Everyone is an adult. Nobody here is a villain. Pike and the player are reading the same pages from two sides of the table.

## What turns on how you've played

| If | Then |
| --- | --- |
| Doreen is a friend | She sees to the lock, brings her notes, and tells the investigator about people instead of dates. She may say that one of the calls was hers. She brings a cushion to court |
| Doreen isn't | The notes stay in the notebook. But give her the key on the last night and she starts a nicer page, and on another arrest she's a friend |
| You never got to know her | She introduces herself. She already knows a great deal |
| You sat with Norris, and gave him the orange | His advice comes back when the file opens. He's on the bench at court with half an orange, even if nobody else came |
| You lied to Pike | He looks for your cousin. He gets a bit fond of them |
| Lenny, Kai or Nadia trust you | They speak for you, each in their own way. Nadia's is one page and she weighed every word |
| One of them talked to the police | They tell you so themselves, and answering is against the rules |
| You sold to Mitch | He's at court with a badge on, as friendly as ever. *"Which warehouse?"* finally gets an answer |
| You sold something in the week on bail | It takes its time and still arrives: in court, or at the gate on the morning you leave. The lawyer says so when the rules are read out |
| You told Lusk the boat was fine | It keeps coming up |

## What it leans on

- **Nobody leans on a witness.** The player never tells anyone what to say, and Doreen says so out loud. What helps is having been decent to people before any of this.
- **"I want a lawyer" is a button, not a line to find.** It comes first on the screen from the first question to the last, and Pike says it was the right answer.
- **Nothing is a how-to.** Courts, police and jail stay at the level of a news report, and the county and its rules are invented ([content rules](../content-rules.md)).
- **No gendered word and no looks for the player,** and nobody says "my place", as in the demo.
- **Numbers come from the tables.** A line that would quote one uses a word in braces.
- **The bus is late, the elevator's out and the light never goes off.** The Halcyon has never had an elevator. The courthouse has one, and it's the radio's oldest story.

## The smallest version

[After the arrest](../design/after-the-arrest.md#10-what-to-build-and-when) asks for a four-week version first: the photo, the guess, the file, the hearing, a week with weak spots, and one screen for the end. The rows marked **Smallest** are that story, complete by themselves, about a third of the lines. The station, the call, the cell evening, Doreen's visit, the box and the last night come after it. The call comes first and the questions second.

## What waits for stage 3

- **Mom and Plumber** arrive with demo versions 3 to 5, which fold into stage 3. Their calls and texts are written and marked Stage3. In stage 2 an unknown number asks about the box.
- **The walk home.** Until it's built, the game cuts to the bus stop on Tallow Street.
- **What the player said.** The story already marks when something real is said to Pike, on the recorded phone or to Denny. Turning that into evidence is on the rules' own list.

## To check with a real tester

1. When the file opens, do they lean in? Ask them who gave them away, before and after.
2. Do they laugh at least once before the hearing?
3. On day 6, do they remember which appointment each ruling came from?
4. At the end, ask if they'd rather have loaded a save. That's the question [the rules](../design/after-the-arrest.md#10-what-to-build-and-when) are judged by too.
