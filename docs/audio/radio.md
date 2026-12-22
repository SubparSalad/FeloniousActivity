# The radio: what's on it, and why

**Status: words and rules for demo version 5 onward.** None of it is in the game yet, and nobody has recorded a line. The songs and the hiss are in [audio direction](README.md#the-radio-version-5-170). This page is about the talking.

*"It gets two stations. One is news. The other is also news, but angrier."*

Every line, both stations side by side, is in [the radio script](../story/radio-script.md).

## The short version

- **The news answers what the block noticed.** Your stairs smelled yesterday, so today somebody on the radio says the gas company came, and it isn't gas.
- **It never knows it was you.** You're the only listener who gets the joke.
- **It never tells you something first,** unless telling you first is its job. The day's summary, your regulars and the notice in the hall all beat the radio. The weather, the bridge and the law are the exceptions.
- **Two readers, one script.** Odile says it as if it's normal. Buck says it as if it's the last straw.
- **118 things to say so far,** 79 of them for the demo.

## Who's talking

**Odile Penn**, 52, reads the news on **Corvale Radio, 109.1**. She has never raised her voice, and she's never been surprised. The joke is always in the last sentence, and she doesn't know it's there.

**Buck Tarrant** reads the same news on **Corvale Louder, 109.5**. He shouts one or two words in every line, usually the wrong ones. He takes everything personally, above all the bus. He has worked there nineteen years, has never won anything, and is right more often than he sounds.

Both stations are in the same building, with one newsroom and one kettle. Neither has ever mentioned the other.

109.1 and 109.5 are just past the end of a real FM dial, so no real station can have them.

## What a bulletin is

The opening, two stories, the weather and the close. It takes about 20 to 30 seconds, which is less time than a kettle.

**Two new ones a day, at 7:00 and 18:00.** Each one is read again every hour, on the hour, until you've heard it. Then the station goes back to music, and ads from version 6. So you can be out at seven and still hear about the storm at nine, and nobody ever has to sit through the same bulletin twice.

Two a day is a number to try first. The finished demo has 26 everyday stories, and half of them are read only once. Somebody who never misses a bulletin hears each of the others two or three times in 14 days. Three bulletins a day would make it four or five, which is too often for a joke about a goose.

## How it picks the two stories

The server picks, once, when a new bulletin starts. Everybody in the room hears the same one.

1. **Is there something to answer?** Look for a story whose cause has happened. It has to be at least `WaitDays` old and no more than `FreshDays` past that.
2. **Take one.** A serious one first, then the newest. Only ever one of these in a bulletin, or the town starts to sound like it's about you.
3. **Fill the rest with everyday stories,** starting with the one that hasn't been read for longest.
4. **A serious story goes last,** and no ad follows it.
5. **Keep the order.** The goose can't move before it has arrived. A story with a `Follows` waits until the first one has been read, and then the first one never comes back.
6. **Don't repeat it.** Once a story has answered something, it's off the air for a week, however often the thing happens again. One marked `bOnce` never comes back: a statue is only found once.

Then the weather, which is always true. `News_Storm` is the only warning before a storm takes the power out.

To hear one without the game:

```
python3 Tools/radio.py Smell Rain
```

`python3 Tools/radio.py list` shows every story you can ask for.

## What it answers

| What happened | Column `ReactsTo` | An example |
| --- | --- | --- |
| Something the block noticed: smell, light, visitors, the bin | `HeatEvent` | *It isn't gas.* |
| The heat has dropped back to calm | `HeatFell` | *A deputy checked that it was plugged in.* |
| A bag that was too light, or too heavy | `TrustEvent` | *Sales of kitchen scales are up in Kilnside.* |
| Something in the story: the inspection, a burst pipe, Emmett's tomato | `StoryEvent` | *First prize went to a tomato. The runner-up was also a tomato.* |
| The week at the laundromat | `FrontWeek` | *Rain until Friday. After that, more rain.* |
| What a rival did | `RivalMove` | *The port blames paperwork. The paperwork blames the port.* |
| A checkpoint on the bridge | `StopReason` | *Drivers can expect delays and questions.* |
| A product being made illegal | `ProductListing` | *It's a crime from midnight on Sunday.* |

Every cause of heat in `DT_HeatEvents` has a story but one. The data check tells you when a new cause needs one.

## When it's worth listening

Mostly the radio is company. Four times, it's useful, and somebody who listens does better:

- **A storm is coming.** Charge your phone and find the candles.
- **There are cones on Merrow Bridge.** Take the bag tomorrow.
- **It'll rain all week, or be a hundred degrees, or it's payday.** The laundromat will be busier or emptier, and none of your regulars can tell you. For the other weeks, somebody at the folding table knows first, and the radio only says it a day later. If it said it sooner, knowing people would be worth nothing.
- **The state is voting.** The radio always gives the last day a product is legal. The game never takes something away without telling you the date.

## What it never says

| Never on the news | Because |
| --- | --- |
| That you sold to an undercover buyer | You'd learn from the radio who he was |
| A rival courting your regular, or your crew | They tell you themselves, if they trust you |
| A story somebody is spreading about you | It's gossip. You hear it from a regular |
| A word in your landlord's ear | The notice in the hall is how you find out |
| A tip to the police about you | Nothing has happened yet, and you'd know somebody called |
| Who came to your door, and what's in your room | Nobody saw but you |
| Your name, your door, or anything only you did | It doesn't know. Nobody does yet |
| How anything is hidden, made or got away with | [Content rule 10](../content-rules.md) |

All but the last are held in `Tools/check-data.py`, so a story about one of them can't get in by accident. It also refuses a line that names somebody you know, or the Halcyon.

## When it stops being funny

Three stories are marked `bSerious`: a customer in trouble, a driver hurt with a Passenger card in the car, and, one day, shots in the city. Odile reads them as she reads everything. **Buck doesn't shout.** That's how you know.

They're never a joke, never a win, and never followed by an ad. The first one asks you to go and knock on somebody's door. If it's Lenny's, you should.

## Ads and station idents

- **Idents** are one line between things. They never mention news.
- **Ads** start in version 6. One every couple of hours, never at night, and each one twice a day at most. Both readers do their own, and Buck's always goes wrong.
- **Every ad is for a shop or a brand in [DT_Brands](../../Data/World/DT_Brands.csv),** so you hear about the mattress store long before you drive past it.
- **One isn't an ad.** *If you see something, say something. If it's parking, say something else.* It's from the sheriff, and it starts the day after the tip line flyer goes up.
- **At 22:00 the news stops.** Each reader introduces a record, and at 2:00 the second one. Buck has only got one.

## How a line is written

1. **It's true in Corvale.** The joke is how it's put, not that it's nonsense.
2. **Twenty words at most** for a story. Say it out loud before you keep it.
3. **Odile:** two or three flat sentences. No capitals, and no exclamation marks.
4. **Buck:** the same news, with one or two words in capitals, three at most. He asks questions nobody answers.
5. **No numbers in digits.** Write *eleven*, the way it's said.
6. **Nothing the game fills in.** Each line is recorded once, so it can't hold a name or a price that changes.
7. **Nobody is laughed at** for being poor, ill, old or in trouble. The county, the bus and the robot are fair game.

The data check enforces 2 to 6.

## Add a story

1. In VS Code, open **Data**, then **Radio**, then **DT_RadioItems.csv**. Copy the line of a story like yours, paste it on a new line, and change the first word, for example to `News_Pigeon`.
2. If it answers something, set `ReactsTo` and `Trigger`. If not, both are `None`, and the two numbers are `0`. If it can only happen once, `bOnce` is `True`.
3. Write both readers' lines. If `Version` is 1 to 6, they go in **Data**, **Story**, **DT_Barks.csv**. If it's `0`, they go in **DT_RadioLines.csv**. Copy a `NewsCalm` line and a `NewsAngry` line and change the name and the words.
4. Press **Ctrl+S** in each file. Then open **Terminal**, **New Terminal**, and type these one at a time:

   ```
   python3 Tools/check-data.py
   python3 Tools/story.py build
   python3 Tools/radio.py Pigeon
   ```

The first says what's wrong and where. The second rewrites the script page. The third reads you the bulletin. What each column means is in [Data/Radio](../../Data/Radio/README.md).

## Building it

When version 5's radio is built:

- **One new thing on the server:** a short list of what has happened that the radio could answer, with the day it happened, and which stories have been read. It goes in the save.
- **Everything it listens for already exists** as an event or a table row. No other system needs to know the radio is there.
- **What each PC gets** is the bulletin's item names. It plays them itself, so two players hear it together and the captions work in any language.
- **Captions** use the `Radio` channel, as [the screens plan](../ui/README.md#every-line-has-a-home) says. They give way to anyone at the door.
- **The hours, the two a day and the week off** go in a data table then, not in code.
- **Voices:** each demo item is one short file for each reader, 154 files in all. Making them costs money or a day with a microphone, so that waits for a yes.

## Checked against the content rules

- **Everything is invented (6):** the stations, readers, shops and brands.
- **Adults only (5):** both readers are adults, and the students in the news are too.
- **Nothing here rewards using product (3).** When somebody's hurt, the news treats it as somebody hurt.
- **News level (10):** patrols, checkpoints and searches are said the way a local station says them.
- **Made with AI (9):** the lines were written with Claude, and Steam's content survey says so.
