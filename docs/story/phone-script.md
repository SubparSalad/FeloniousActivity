# Felonious Activity: the phone script

*Made by `python3 Tools/story.py build` from the tables in [Data/Phone](../../Data/Phone/README.md). Don't edit this file: change the tables and run the build again.*

**Status:** none of this is in the game yet. How the phone decides what to send is in [the phone](phone.md). The texts that belong to the story are in [the demo script](demo-script.md).

124 messages, 76 of them in the demo. **Bold** is something the player can answer. Not answering is always fine.

## People you know

Their style is the same as in the story's scenes, and the data check holds both to it.

### Lenny

Long, polite and careful. Describes exactly what happened, in order. Every text is signed. Never: complains about money without a joke, or is the joke himself.

**Plant**

- I've put you in my phone as Plant, so I don't use your name. My sister asked who Plant is. I said a friend. Now it's true and I can't change it - Lenny

**Cushion**

- Somebody left a cushion on the bench at the bus stop. Nobody has claimed it. We're all being very polite about it - Lenny

**CushionGone** · some days after Cushion

- The cushion is gone. We don't discuss it - Lenny

**Mourning** · in the morning

- My phone finishes my words for me. I typed good morning and it wrote good mourning. I looked out the window to check - Lenny

**ThirdGear**

- I can hear the number nine from my kitchen. The third gear is slipping. I told the depot. The depot told me I'm retired - Lenny
  - **Tell them again**
    - I'll write a letter. I'll sign it Not Lenny - Lenny
  - **You're retired, Lenny**
    - I've tried it. It's mostly sitting - Lenny

**Hat** · in the evening

- (voicemail) Hello, this is Lenny. I'm calling to ask if I left my hat at your door. It's brown. It's a hat.
- (voicemail) ...I've found it. It's on me. I'll stay on the line a minute, in case you were worried.

**Chili** · only if `Customer.Lenny.Loyal`

- I made a chili for one and it came out for nine. I've eaten it for four days. I'm telling you because you'd understand a job that got too big - Lenny

**Smell** · useful · the same day as `SmellLeak`: smell in the hallway · only if they came by that day · not once you own `Exhaust_FilterKit`

*The smell has reached the stairs. A fan with a filter fixes it (Exhaust_FilterKit).*

- I could smell your floor from two floors down. I didn't mind. The man next to me on the stairs minded - Lenny
- On the buses we fixed every smell with a filter. Then we never spoke of it again - Lenny

### Kai

Fast, short, several in a row. One thought in each bubble. yo, W, say less. Never: uses an emoji, a full sentence where half will do, or bro for anybody but Tobes.

**Grape**

- i just delivered a grape
- one grape. in a box. with a receipt
  - **Who orders one grape?**
    - a man in a robe. he checked it before he let me go
  - **Did they tip?**
    - he gave me the receipt

**Seat**

- somebody stole my bike seat. just the seat
- so i guess i stand now
  - **That's awful**
    - it's ok. i can see further
  - **Good for your legs**
    - i'm gonna be so tall

**RobotWaved**

- went past the warehouse. the robot waved
- i think it was moving a box. i'm choosing waved

**Resume**

- doing my resume. do i put "replaced by a robot" or is that bragging
  - **Put it first**
    - bold. ok. it's in a big font now
  - **Say "restructured"**
    - ooh. sounds like i had work done

**OneTaco** · only if `Story.Kai.Friend`

- question. you get one taco for the rest of your life. do you eat it
- not one kind. one taco. physically
  - **I'd frame it**
    - see that's why you run a business
  - **I'd eat it**
    - no hesitation. W. i respect it and i'm scared of you

**Fruity** · useful · once you can choose what to grow

*Kai likes a fruity, herbal smell (PreferredScent in DT_Customers), so he'll be happiest with that kind of bag.*

- stood in the candy aisle at the corner store for like ten minutes. just breathing
- fruit, and then something like tea. if anybody grew that i'd never shut up about it

**Window** · useful · the same day as `LightLeakHour`: grow light seen from the street · not once you own `Curtains_Blackout`

*The lamp shows from the street at night. A blackout curtain hides it (Curtains_Blackout).*

- yo your window's GLOWING
- i can see it from the bus stop. it looks like a nightclub for one person
- they make curtains. just saying. they make so many curtains

**Line** · useful · the same day as `ExtraVisitor`: too many visitors · only if they came by that day

*Too many people came to the door today. Tell somebody tomorrow instead.*

- there was a line on your stairs today. a LINE. i almost took a number
- you can tell some of us tomorrow. we'll live. lenny will be sad but we'll live

**RainingOnMe** · on a day of rain

- it's raining on me specifically
- the guy across the street is dry. we made eye contact

### N.

Full sentences and exact numbers. Compliments sound like findings. Never: uses an exclamation mark, or writes anything down that she wouldn't want read out.

**PageThreeHundred**

- I read four hundred pages today. The man on page three hundred could have gone home. He answered one more question instead.

**VendingMachine**

- The vending machine at the courthouse kept my dollar. I've filed a complaint. It's eleven pages.
  - **Eleven?**
    - Twelve, with the photographs.
  - **Did you get your dollar?**
    - That was never what it was about.

**Disregard**

- Please disregard my next message.
- This is it. I wanted to know if you read these.
  - **I read them**
    - Good. Most people skim.
  - **You could have just asked**
    - People say yes when you ask.

**Birthday** · only if `Customer.Nadia.Loyal`

- It's my birthday. I'm telling you because you're the one person who won't do anything about it.
  - **Happy birthday**
    - I was very clear.
  - **Noted**
    - That was the right answer.

**Pines** · useful · once you can choose what to grow

*Nadia likes an earthy, pine smell (PreferredScent in DT_Customers), so she'll be happiest with that kind of bag.*

- I was out of the city for a day, in the pines. Wet earth, no telephones. It smelled like nothing was anybody's fault.
- I'd like more things to smell like that. This isn't an order.

**Stairs** · useful · the same day as `VisitorAtNight`: a visitor late at night · not if it was somebody they sent

*People coming late at night get noticed. Give them an earlier time.*

- Someone I know lives near you. She tells me there are feet on your stairs after ten. I didn't ask her. That's what concerns me.

### Wren

Starts with Hi. Apologizes for texting, then says something lovely by accident. Never: says Nadia is wrong, or asks for anything directly.

**Coins** · at night

- Hi, it's Wren. A man tipped me in coins from somewhere else. I can't spend them. They've each got a fish on them.
- I'm keeping the fish. Sorry. That's all it was.

**Bones** · at night

- Hi. It's trivia night. The question was how many bones are in one hand. A man at the end of the bar is still counting.
  - **Twenty-seven**
    - Thank you! I'm going to tell him. Actually, he looks happy. I'll wait.
  - **Let him finish**
    - That's what I thought. He's on his other hand now. I don't know why.

**Shoe** · at night · from day 10

- Hi. Somebody left one shoe at the bar the other night, and nobody's come back for it. I've put it up with the good glasses.
- People ask about it now. I've started saying it was here when we opened.

**Twenties** · useful · the day after `Story.Stranger.Coming`

*Look closely at the bills a new customer pays with. Tobes sometimes pays with a fake (FakeBillChance).*

- Hi, sorry, this isn't on the card. We got two fake twenties at the bar this week. They looked perfect until somebody looked.
- I just thought, you've got a door too.

### Plumber

Short and flat. States a thing, then takes half of it back. Numbered rules. Never: explains a joke, says his real name, or puts anything illegal in plain words.

**Sink**

- got called out to an actual sink today
- i stood there. i looked at it. i said yep
  - **Did you fix it?**
    - define fix
  - **What was wrong with it?**
    - water, mostly

**DayOff**

- it's my day off. i don't text on my day off
- this is me not texting

**NamedThem** · from day 5

- had a student once who named every plant. cried every harvest. good weight, though
  - **What happened to them?**
    - graduated
  - **What were the names?**
    - all the same name. it was the student's

**OldNumber** · from day 4

*The people looking for Desmond are real wrong numbers and do no harm. It also says how to handle one that isn't.*

- that number of yours had somebody before you. people are going to ask for him
- be nice and be boring. you never know who's just checking if anybody's in

**Leaves** · useful · the day after `GrowWasteInTrash`: grow waste in the trash

*Trimmings in the building's bin get noticed. Keep them out of it.*

- heard there were leaves in your building's bin. i don't even live there and i heard
- the bin is a noticeboard, student. it just smells worse

### Mom

Warm, tired and funny. A small thing that happened, and then the thing she means. Never: asks for money, or asks twice in one day.

**Linda** · from day 11

- Your brother has named the ghost in your closet. It's Linda. He'd like to know how she's settling in.
  - **Linda's fine**
    - He's very relieved. He says she gets cold.
  - **There's no ghost, Mom**
    - I'm not telling him that. You tell him that.

**Cards**

- A lady I look after beat me at cards nine times today. She's ninety-one. She cheats, and I can't work out how.
  - **Count the aces**
    - I did. There were six. She told me that's how they used to make them.
  - **Let her win**
    - Let her? Baby, I'm trying.

**TwoTowns** · on a day of rain · in the morning

- It's raining where you are. I keep your weather on my phone, next to mine. Wear the coat.

**Scissors** · in the evening

- (voicemail) Hi baby, it's Mom. I found the good scissors. They were in the drawer the whole time, under the other scissors.
- (voicemail) That's not why I called. I don't remember why I called. It'll come to me.
- (voicemail) It didn't. It was nice, though, this. Love you.

### Potter's Row

Dry, warm, whole sentences. Whatever it is, it's a tomato. Never: asks what a lamp is for.

**Rock**

- A man came in and asked which plant is the hardest to kill. I sold him a rock. He's been back twice to thank me.

**Catalog**

- The new catalog's in. There's a lamp in it that costs more than my car, and it makes the same tomato.
  - **Is it any good?**
    - It's beautiful. So is a chandelier. Buy dirt.
  - **What's your car worth?**
    - Less since the catalog came.

**Toolbox** · from day 7

- A man with a toolbox bought one bag of soil today and asked how you're doing. I said I don't discuss tomatoes.
- He said good. Then he asked after the fern, too. I thought you'd like to know somebody asked.

**Show**

- I've entered a tomato in the garden show. If it wins, I'll be unbearable. If it loses, I'll be exactly the same.

### Tobes

Hey hey! Every text has a question in it, and the second question is the real one. Never: lets a silence sit, or says what he does for a living.

**HowMany** · only if `Story.Stranger.Coming`

- Hey hey! Quick one. How many people live in your building, would you say? No reason!
  - **Why, Tobes?**
    - I said no reason! I just love a building.
  - **Four hundred**
    - Four HUNDRED? In there? Wow. Which floor's the quietest?

**Podcast** · only if `Story.Stranger.Coming`

- Hey hey! I'm starting a podcast about regular people with regular jobs. What's your regular job?
  - **I'm between podcasts**
    - Ha! Great answer. That's going in. What time do you usually get to work, though?
  - **Not interested**
    - Totally. Off the record, then. What is it?

**Ticking** · from day 11 · only if `Room.Gift.TobesClock`

- How's the clock? Is it ticking? It shouldn't be ticking. It's not that kind of clock.

### Mitch

Two exclamation marks. Calls you buddy. Always comes back to how much. Never: complains, haggles, or answers a question about the warehouse.

**Ballpark**

*One of his tells: he always comes back to amounts.*

- hey buddy!! how's business. just a ballpark. making conversation
  - **What business?**
    - haha right!! love it. good answer. so more than last month or less
  - **(Don't answer that)**

**Boxes**

*One of his tells: he can't say which warehouse.*

- long day at the warehouse!! so many boxes. you know how it is with boxes
  - **Which warehouse?**
    - the main one!!
  - **I know boxes**
    - haha i bet you do buddy. what do you usually put in yours

### MGMT

Capitals, no question marks, signed. Bad news first. He never wastes a word on being liked. Never: says please, or thank you.

**HotWater** · a notice

- TO ALL UNITS: THE HOT WATER IS BACK. IF YOU DIDN'T NOTICE IT WAS GONE, DISREGARD. -MGMT

**Pigeons** · a notice

- TO ALL UNITS: SOMEBODY IS FEEDING THE PIGEONS. THE PIGEONS HAVE TOLD OTHER PIGEONS. -MGMT

**Bulb** · a notice

- TO ALL UNITS: SOMEBODY TOOK THE BULB ON THREE. I KNOW WHO. I'M GIVING THEM TIME TO THINK, IN THE DARK. -MGMT

**Lawsuit** · a notice

- LAWSUIT GOT OUT LAST NIGHT. HE WAS IN 2A. HE HAD BEEN FED. NOBODY FEEDS HIM BUT ME. -MGMT

**Meeting** · a notice

- TO ALL UNITS: THERE WAS A TENANTS' MEETING LAST NIGHT. NOBODY CAME. I'M TAKING THAT AS A YES. -MGMT

**Hum** · useful · the day after `NoiseHour`: fans running at night · in the morning

*The neighbors can hear a fan at night. Turn it off then, or get a quieter one.*

- SOMETHING ON FOUR HUMS ALL NIGHT. 3B SAYS IT'S IN HER CEILING. WHOEVER IT IS, LET IT SLEEP. -MGMT

### Nowish

Cheerful, with a word dropped in by a machine, in capitals. Never: has bad news.

**Quiet** · an ad

- We noticed you haven't ordered in a WHILE. Is everything GREAT?

**Anniversary** · an ad · from day 9

- Happy ANNIVERSARY! It's been SOME TIME since your first order. EMMETT remembers it well.

## The town

Notices from people who have never heard of you.

### Corvale Power and Light

Reassuring in a way that isn't. Never: blames itself.

**NotUs** · a notice · the same day as `Power.Outage`

- Corvale Power and Light: We've had no reports of an outage near you. If your lights are off, please report it, and then we will have.

**Thanks** · a notice

- Corvale Power and Light: Thank you, all of you, for using electricity. It was a big part of our month.

### Corvale Transit

Politely late. Never: says when.

**Nine** · a notice · in the morning

- Corvale Transit: The number nine is running eleven minutes late. Please plan to be late too.
  - **NINE**
    - Corvale Transit: You've asked where the number nine is. It's on the route.
  - **STOP**
    - Corvale Transit: The number nine only stops when someone rings the bell.

### Corvale County

Official, helpful, and a day behind. Never: admits to anything.

**Test** · a notice

- Corvale County: This is a test of the emergency alert system. If this had been an emergency, you'd have been told yesterday.

### The Corvale Correction

Sorry about something that was much better wrong. Never: prints it right the first time.

**Melts** · a notice · in the morning

- The Corvale Correction: Last week's headline said "Council Melts." It should have said "Council Meets." We regret the interest.

### Barely Mobile

Proud of very little. Never: promises a second bar.

**Window** · a notice

- Barely Mobile: You have one bar. Customers who stand by the window have reported a second.

## Wrong numbers

On the Other list, with no buzz. Your number used to be Desmond's.

### 555-0141: Dentist

A reminder machine that only has one name on file. Never: takes no for an answer.

**Reminder** · a wrong number

- This is a reminder for DESMOND. Your cleaning is on Tuesday. To confirm, reply YES. To be brave, reply YES.
  - **Wrong number**
    - Thank you, DESMOND. We'll see you on Tuesday.
  - **YES**
    - Thank you, DESMOND. That was very brave.

### 555-0167: Bettina

Quick, bossy and fond of him. Captain of a bowling team. Never: loses an argument.

**League** · a wrong number

- des it's bettina. league night. we're one short and the one is you
  - **Wrong number, sorry**
    - very funny. bring your own shoes this time
  - **Who's Des?**
    - you're doing it again. fine. be mysterious. be mysterious at seven

### 555-0174: Arlo

Mild and unhurried, about something that ought to hurry. Never: makes a fuss.

**Ladder** · a wrong number · from day 6

- Desmond, it's Arlo, next door. There's no rush on the ladder. It's only that I'm on the roof.
  - **Wrong number. Are you okay?**
    - Oh! Yes, thank you. It's a nice roof. I can see the river from here. If you do meet a Desmond, tell him it's getting dark.
  - **I'm not Desmond**
    - No, I see that now. You answered.

**Down** · a wrong number · some days after Ladder

- It's Arlo, from the roof. I ought to have told you I got down. It's been on my mind.
- The mail came by that same evening, and she had a ladder. Good night, whoever you are.

### 555-0116: Maureen

Loud, kind, with a room full of people behind her. Never: says she's worried.

**Birthday** · a wrong number · in the evening · from day 8

- (voicemail) Desmond, it's Maureen. Happy birthday! We're all here. Say hello, everybody. ...That was everybody saying hello.
- (voicemail) We were going to sing, but Frank started without us and he's done all the parts.
- (voicemail) You don't have to call back. You never do. We just like to call.

### Corvale Library

Gentle and disappointed. Never: mentions the fine.

**Overdue** · a wrong number

- Corvale Library: Desmond, your book is thirty days late. We aren't angry. We'd only like to know how it ends.

### 555-0158: Desmond

Gruff, short, then a bit too honest. Never: says he's lonely.

**Himself** · a wrong number · from day 12 · some days after Birthday

- Hello. My name's Desmond. I think you've got my old number.
- I changed it to get some peace and quiet. I've had nothing else since. Has anybody called?
  - **Everybody called**
    - Everybody? ...If it's about the ladder, it's in my hall. I've been hanging my coat on it.
    - Thank you. It's a good number. Look after it.
  - **Your sister called**
    - On my birthday? ...Of course she did. She'll have had the whole street in.
    - Thank you. It's a good number. Look after it.

## Ads

On the Other list, with no buzz.

### Prizes

A machine that has started to care. Never: says what the prize is.

**1** · an ad

- Congratulations! You have been chosen. Reply YES to find out what for, or STOP to stop.
  - **YES**
    - Thank you! You've been chosen to receive these messages.
  - **STOP**
    - You've been stopped. Reply START to find out what you're missing.

**2** · an ad · some days after 1

- You haven't claimed your prize. We've kept it somewhere warm.
  - **STOP**
    - We've stopped. This message is to let you know we've stopped.

**3** · an ad · some days after 2

- This is our final message.

**4** · an ad · some days after 3

- That was going to be our final message. We thought you'd say something.
  - **STOP**
    - Understood. We'll be here.
  - **Are you okay?**
    - Nobody has replied with that before. We don't have a reply for it. Thank you.

### The Mattress Question

Always closing. Never closed. Never: says a price.

**Today** · an ad

- The Mattress Question: Our closing sale ends today. It also ended yesterday. Don't miss it again.

### Pizza Eventually

Calm about a pizza that nobody ordered. Never: gives a time.

**OnItsWay** · an ad

- Pizza Eventually: Your pizza is on its way! If you didn't order one, it's on its way anyway.

**StillComing** · an ad · some days after OnItsWay

- Pizza Eventually: Your driver is still on his way. He'd like you to know he hasn't touched it.

**Touched** · an ad · some days after StillComing

- Pizza Eventually: Your driver has touched it.

### Likely Insurance

Comforting until you read it again. Never: says definitely.

**Covered** · an ad

- Likely Insurance: Are you covered? Reply YES if you think so.
  - **YES**
    - Thank you. A lot of people think so.

### Till Friday

Friendly, in the way of somebody standing slightly too close. Never: says what Friday costs.

**Approved** · an ad

- Till Friday: You've been approved for a loan! We don't check, so somebody else has already picked it up.

## Stage 3

Not in the one-room demo.

### Kai

Fast, short, several in a row. One thought in each bubble. yo, W, say less. Never: uses an emoji, a full sentence where half will do, or bro for anybody but Tobes.

**SeatFound** · some days after Seat

- update. found my seat. it was on another bike
- i took it back and i left him a note. it says "how was it"

**SomebodyAsked** · useful · the same day as `Watching`: they know your name

*Another crew has noticed you. Nothing needs doing yet.*

- new guy at the bus stop. twice now. really clean jacket
- he asked how long you've lived there. i said lived where. i was so smooth
- then he said thank you. nobody says thank you at that bus stop

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them · only if `Story.Kai.Friend`

*Another crew is courting Kai, and he's the one they try first. He's telling you because he trusts you.*

- so somebody offered me a job. same as what i do for you but with a jacket
- i said i'd think about it. i thought about it for like four seconds. no. but it's a really good jacket

### N.

Full sentences and exact numbers. Compliments sound like findings. Never: uses an exclamation mark, or writes anything down that she wouldn't want read out.

**ByHeart** · useful · the day after `Heat.Patrol.Slowed`

*After an arrest you get one call and have to dial it from memory (DT_PhoneCalls).*

- Do you know any telephone number by heart? Hardly anyone does now. Learn one this week.
  - **Why?**
    - Because there are places where they hold your phone for you.
  - **Can I learn yours?**
    - You can. I'd rather you learned someone who'd be pleased to hear from you.

**Rumor** · useful · the day after `SpreadWord`: spread a story

*The same story from somebody who checks. Fair weight on every bag ends it.*

- I've been told your product is old. I asked who said so. Two people gave me the same sentence, word for word. That isn't an opinion. That's a flyer.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them · only if `Customer.Nadia.Loyal`

*Another crew is courting Nadia. She's telling you because she trusts you.*

- I was offered a better price today by someone who already knew what I pay. I declined. You should ask yourself how they knew.

### Night Heron Bail Bonds

Practical. Knows you'll be back. Never: judges.

**OnYourHand** · an ad

*The number for bail, before you need it. You dial it from memory (DT_PhoneCalls).*

- Night Heron Bail Bonds: Nobody plans on us. 555-0133. Some people write it on their hand.

### 555-0100: SomebodyElse

Kind to a stranger, and then gone. Never: asks what happened.

**HopeYoureHome** · a wrong number · the day after getting home, if the one call was `WrongNumber`: somebody else

- Hello. You called me by mistake, from somewhere that echoed. I hope you're home now. You don't need to write back.
  - **I'm home. Thank you**
    - Oh, good. I'd left the hall light on. I don't know why. You don't live here.

### Corvale Transit

Politely late. Never: says when.

**RainOnTheNine** · a notice · on a day of rain · can come again after 14 days

- Corvale Transit: Because of the rain, the number nine is wet. This doesn't affect when it isn't coming.

### Unknown number

Neat and small, with nothing extra. It knows one thing too many. Never: gives a name, repeats itself, or says what happens next.

**Notice** · a warning · the same day as `Notice`: a notice

*Whose block this is. Slow down, carry on, or ask who's writing.*

- you do nice work. this street is taken
  - **Who is this?**
    - the people you'd be thanking, if you'd asked first
  - **It's a free street**
    - it isn't

**Warning** · a warning · the same day as `Warning`: a warning

*They know your regulars. Keep to your side, ask to sit down, or carry on.*

- {Customer} was at your door again. good manners, that one
- we'd look after them just as well

### Lenny

Long, polite and careful. Describes exactly what happened, in order. Every text is signed. Never: complains about money without a joke, or is the joke himself.

**LightBagStory** · useful · the same day as `SpreadWord`: spread a story

*Somebody is spreading a story about your bags. A fair weight on every one of them ends it.*

- There's a fellow at the bus stop saying your bags are light. I got my scale out and showed him mine. He said it was a nice scale - Lenny
- Keep them heavy and I'll keep showing people the scale - Lenny

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them · only if `Customer.Lenny.Loyal`

*Another crew is courting Lenny. He's telling you because he trusts you.*

- A young woman offered me my first one free. Very nice teeth. I said I already have a person. I wanted you to know I said that - Lenny

**NiceShoes** · useful · the same day as `KnownToPolice`: you know me

*The police know your name, so they can stop you on foot as well. Carry less.*

- A man was asking about you at the bus stop. He had very nice shoes. Nobody at this bus stop has nice shoes - Lenny
  - **What did you tell him?**
    - I told him about the gearbox. He left after forty minutes - Lenny
  - **Did he give a name?**
    - He gave me a card. It only had a number on it. I threw it away in a different street - Lenny

### Wren

Starts with Hi. Apologizes for texting, then says something lovely by accident. Never: says Nadia is wrong, or asks for anything directly.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them · only if `Customer.Referral.Loyal`

*Another crew is courting Wren. She's telling you because she trusts you.*

- Hi. Someone left me a very big tip and a phone number. I kept the tip. Is that all right? I put the number in the lost and found.

### Tobes

Hey hey! Every text has a question in it, and the second question is the real one. Never: lets a silence sit, or says what he does for a living.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them

*Another crew is courting Tobes. It may be the only thing he ever tells you for nothing.*

- Hey hey! Somebody offered me a better price. I told them all about you! Not ALL about you. How much is all, would you say?

### Corvale County

Official, helpful, and a day behind. Never: admits to anything.

**Sticker** · useful · 3 days before `ExpiredTag`: the tag · can come again after 300 days

*The car's tag runs out in three days. An hour at the county office renews it.*

- Corvale County: The sticker on your plate runs out in three days. The office is open whenever you're at work.

### Marjorie

Calm, tired and direct. Says it once. Never: threatens anybody, or says she's fine.

**OwnPhone** · from day 15 · only if `Story.Lenny.Fronted`

- This is Marjorie. This one's my own phone. Lenny's got his again, and he's teaching it about buses.
- He's eating. I thought you'd want to know. He'd never tell you himself, so I am.

### Old Job

A cheerful recording with the wrong words dropped in, after three dots. Never: leaves a text. It only ever calls.

**Birthday** · an ad · in the morning

- (voicemail) Hello, VALUED FORMER TEAM MEMBER. Today is a very special day for... THE ROBOT. It is... THREE... months old.
- (voicemail) To sign the card, press one. To send... CAKE... press two.
- (voicemail) You pressed... NOTHING. The robot understands. The robot has... ASKED ABOUT YOU.

### 555-0167: Bettina

Quick, bossy and fond of him. Captain of a bowling team. Never: loses an argument.

**FoundHim** · a wrong number · some days after League

- it's bettina. found him. he was bowling on his own across town. ON HIS OWN. who does that
- anyway we're still one short. can you bowl
  - **No**
    - neither can he. seven o'clock
  - **Badly**
    - that's the entry requirement. seven o'clock

### 555-0174: Arlo

Mild and unhurried, about something that ought to hurry. Never: makes a fuss.

**LadderBack** · a wrong number · some days after Himself

- It's Arlo. The ladder's back. He'd hung a coat on it. We had a cup of tea, and he told me about you. Nothing bad. There isn't much.

### 555-0121: ShopHours

Wants a shop, and believes this is it. Never: says which shop.

**Open** · a wrong number · can come again after 35 days

- hi are you open tonight
  - **This isn't a shop**
    - ok. but are you open
  - **We're closed**
    - ok. when do you open

### 555-0152: Vera

Polite, about her knee. Never: minds that it's the wrong number.

**Knee** · a wrong number · can come again after 40 days

- Hello. Is that the pharmacy? It's about my knee.
  - **Wrong number, sorry**
    - Oh, that's all right. It's only a knee.
  - **How's the knee?**
    - It's the left one. Thank you for asking. The pharmacy never does.

### 555-0189: LockedOut

Locked out again, and calm about it. Never: learns the right number.

**Again** · a wrong number · can come again after 30 days

- hey are you home. i'm locked out again
  - **Wrong number**
    - oh no. ok. are you nearby though
  - **Try the window**
    - it's the sixth floor. you know it's the sixth floor

### 555-0163: CardNight

Looking after everybody's snacks. Never: asks if Danny is home.

**Chips** · a wrong number · can come again after 32 days

- danny it's your turn to bring the chips
  - **Wrong number**
    - so no chips
  - **What kind?**
    - any kind. not the ones with a vegetable on the bag

### MGMT

Capitals, no question marks, signed. Bad news first. He never wastes a word on being liked. Never: says please, or thank you.

**Elevator** · a notice

- TO ALL UNITS: PEOPLE KEEP ASKING WHEN THE ELEVATOR WILL BE FIXED. THERE IS NO ELEVATOR. THAT'S A CLOSET. SOMEBODY LET 2A OUT. -MGMT

## Stage 4

Not in the one-room demo.

### Prizes

A machine that has started to care. Never: says what the prize is.

**5** · an ad · some days after 4

- Somebody else claimed your prize. It was a set of knives. You'd have hated it. We wanted you to hear it from us.

### 555-0182: CouchSam

Wants a couch. Never: reads the answer.

**Couch** · a wrong number

- Hi! Is the couch still available?
  - **What couch?**
    - Great, I can come at six. Is it really that green?
  - **It's gone, sorry**
    - No problem! Could you hold it for me?

### 555-0145: CouchPriya

Wants a couch, and has measured the stairs. Never: gives up.

**Couch** · a wrong number · some days after Couch

- hi about the couch. does it come apart or do i need to take my door off
  - **There is no couch**
    - ok so it comes apart
  - **Take the door off**
    - done. it's off. now what

### 555-0126: CouchLeon

Wants a couch, and company. Never: wants the couch most.

**Couch** · a wrong number · some days after Couch

- Good evening. I'm writing about the couch. I don't need a couch. I had one like it, and I wondered who has it now.
  - **Somebody good, I hope**
    - I hope so too. We sat on it for thirty-one years. Thank you.
  - **I don't have a couch**
    - No. I don't either, now. Thank you for writing back.

### The Corvale Correction

Sorry about something that was much better wrong. Never: prints it right the first time.

**Couch** · a notice · in the morning · some days after Couch

- The Corvale Correction: Last week we printed the wrong number for a couch. We apologize to the couch, and to you.

### Barely Mobile

Proud of very little. Never: promises a second bar.

**Anniversary** · a notice

- Barely Mobile: As a thank-you for staying with us, your plan now includes the calls you were already making.

### Winslow

Whole sentences, no contractions, no hurry on his side. Never: says dead or body, or knows he's funny.

**Woods** · useful · once you can choose what to grow

*Winslow likes an earthy, pine smell (PreferredScent in DT_Customers), so he'll be happiest with that kind of bag.*

- I stopped the car tonight beside the pines. It had been raining. I stood there for rather longer than one can explain.
- In my work one is given a great many flowers. Nobody has ever thought to bring me a wood.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them

*Another crew is courting Winslow. He's telling you because he trusts you.*

- I have been offered a better price by a person in a sharp jacket. They did not ask my name. I declined on both counts.

### Opal

Short, warm orders with a question about food at the end. Your evening is her morning. Never: mentions a scale, or says she's tired.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them

*Another crew is courting Opal. She's telling you because she trusts you.*

- Somebody with lovely teeth offered me a free one on my way in, hon. I said I don't eat out of a stranger's oven.

### Dusty

Polite, slow, and it trails off... The weather, a roof, and then the thing. Never: asks for credit, or says where he sleeps.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them

*Another crew is courting Dusty. He's telling you because he trusts you.*

- somebody in a good jacket came by the viaduct, giving them out free. i've had free before, boss. that's how it started
- i said i've got a door i go to. i'm only telling you so you know they're asking

### Midge

Three words, a full stop, three more. Safety first. Never: says the fair left her, or sits down.

**Offer** · useful · the same day as `LeanOnRegular`: court a regular · only if it was them

*Another crew is courting Midge. She's telling you because she trusts you.*

- Somebody's working our landing. Nice jacket. First one free. I know a rigged booth, chief. Told them no.

## Update 1

Not in the one-room demo.

### 555-0193: QuietNumber

Too casual. Asks one thing, and it's whether anybody's home. Never: explains, or writes a second time.

**AnybodyHome** · a wrong number · 1 day before `StashRobbery`: rob a stash · can come again after 28 days

*The day before a robbery. Move the stash, be home, or have somebody keep a lookout.*

- hey danny you home tonight
  - **Wrong number**
    - my bad. so nobody's home
  - **Who's asking?**
    - nobody. have a good night out

### 555-0138: QuietDelivery

Polite, for a delivery. Asks one thing, and it's whether anybody's home. Never: says what's in the package.

**SignForIt** · a wrong number · 1 day before `StashRobbery`: rob a stash · can come again after 28 days

*The day before a robbery. Move the stash, be home, or have somebody keep a lookout.*

- got a package here somebody has to sign for. anybody in tonight
  - **I'm in**
    - ok. we'll try another day then
  - **Leave it outside**
    - ok. no rush getting back

### 555-0111: QuietMike

Friendly, from nobody. Asks one thing, and it's whether anybody's home. Never: says Mike who.

**Around** · a wrong number · 1 day before `StashRobbery`: rob a stash · can come again after 28 days

*The day before a robbery. Move the stash, be home, or have somebody keep a lookout.*

- hey it's mike. you around tonight or what
  - **Wrong number**
    - oh. ok. but are you around
  - **Mike who?**
    - just mike. forget it

## Update 2

Not in the one-room demo.

### Wish You Were Travel

Sunny about a trip that doesn't exist. Never: mentions an airplane.

**Booked** · an ad

- Wish You Were Travel: Your trip is booked! Please don't come to the airport. Nobody ever has.

### Maybe Monday

Encouraging, without much hope. Never: names a day with any confidence.

**Missed** · an ad

- Maybe Monday: We noticed you haven't been in lately. Or joined. The door's heavy. That's part of it.

## Update 3

Not in the one-room demo.

### Good Behavior Suits

Discreet, and measuring you as it speaks. Never: asks if you did it.

**Fitting** · an ad

- Good Behavior Suits: Big day in court? Reply with your chest, your waist and your charge, and we'll have something that fits.

## Update 4

Not in the one-room demo.

### Club Perhaps

Exclusive, and unsure of what. Never: says yes.

**List** · an ad

- Club Perhaps: You're on the list! We'll let you know which one.

## One day

Not in the one-room demo.

### Lenny

Long, polite and careful. Describes exactly what happened, in order. Every text is signed. Never: complains about money without a joke, or is the joke himself.

**WarOver** · useful · the same day as `War`: a war

*He won't order until it's over.*

- I'm going to stay in for a while. The bus isn't stopping on your street, and I think the bus knows something. I'll see you when it's over - Lenny

### Kai

Fast, short, several in a row. One thought in each bubble. yo, W, say less. Never: uses an emoji, a full sentence where half will do, or bro for anybody but Tobes.

**WarOver** · useful · the same day as `War`: a war

*He won't order until it's over.*

- hey. i'm not coming by for a bit. everybody's shutters are down and it's noon
- text me when it's over. text me before that too. just so i know

### N.

Full sentences and exact numbers. Compliments sound like findings. Never: uses an exclamation mark, or writes anything down that she wouldn't want read out.

**WarOver** · useful · the same day as `War`: a war

*She won't order until it's over.*

- I won't be ordering until this is finished. Please be somewhere else when it is. That's not advice. I'm asking.

### Wren

Starts with Hi. Apologizes for texting, then says something lovely by accident. Never: says Nadia is wrong, or asks for anything directly.

**WarOver** · useful · the same day as `War`: a war

*She won't order until it's over.*

- Hi. I can't come for a while. Nadia didn't make me say it. I'll see you when it's over. I'm going to keep saying when.
