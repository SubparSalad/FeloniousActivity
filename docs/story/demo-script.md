# Felonious Activity: one-room demo script

*Made by `python3 Tools/story.py build` from the tables in [Data/Story](../../Data/Story/README.md). Don't edit this file: change the tables and run the build again.*

Every line of dialogue in the one-room demo. **v1** to **v6** say which version of the [demo plan](../one-room-demo.md) first needs a scene or line. Words in braces, like {Rent}, are filled in by the game; the list is at the end.

| Version | Scene lines | Single lines |
| --- | --- | --- |
| v1 | 9 | 85 |
| v2 | 84 | 80 |
| v3 | 99 | 61 |
| v4 | 34 | 11 |
| v5 | 20 | 25 |
| v6 | 46 | 0 |

## Cast

**Ash**, 18 · v1 · `Player`  
The main character. Just turned 18, laid off from a warehouse job three weeks ago, now renting the cheapest studio in the Halcyon: unit 4B.  
*Dry, tired, funny under pressure. The player's choices stay short, under 40 characters, and never preach. Other characters never use pronouns or gendered words for Ash, never describe Ash's looks, and say the name only as {PlayerName}, so the player can make the character anyone.*

**Plumber**, 38 · v3 · `Plumber`  
The shady contact. Gives Ash the starter kit, teaches the basics by text, and later fronts product, sells seeds and buys back harvests. Real name never given. Saved in the phone as **Plumber**.  
*All lowercase, short, numbered rules. Calls Ash "student" and the debt "tuition". Friendly until money is late, then calm in a way that's worse. Had a student before Ash.*

**Lenny**, 58 · v1 · `Lenny`  
Regular customer and the heavy user. Retired bus mechanic with a bad back, short on money, the first to ask for credit and the one whose life visibly slips. Saved in the phone as **Lenny**.  
*Long, polite texts signed "- Lenny". Thinks LOL means lots of love. Has a signature knock. Funny and a little sad, and the game never laughs at him.*

**Kai**, 26 · v1 · `Kai`  
Regular customer and Ash's old coworker. They were laid off by the same robot. Steady, loyal, talks too much, brings people. Saved in the phone as **Kai**.  
*lowercase slang, hype, no emoji. Says "yo", "W", "say less". Saves "bro" for Tobes. Loyal for now; the full game can let him rise with Ash or turn (idea #201).*

**Nadia**, 41 · v1 · `Nadia`  
Regular customer who buys less often and pays more. A paralegal who reads case files all day. Cares about weight, smell and how a bag looks. Saved in the phone as **N.**  
*Full sentences, correct punctuation, no small talk. Precise times. Weighs everything. Her compliments are also warnings.*

**Mr. Pruitt**, 63 · v1 · `Pruitt`  
The landlord of the Halcyon. Collects rent in cash every week. On the phone he's only MGMT until he starts knocking in version 2. Saved in the phone as **MGMT**.  
*Texts in capitals signed -MGMT. In person, flat and tired. Calls tenants by unit number. Has a small dog named Lawsuit. Doesn't want to know; wants rent.*

**Doreen**, 67 · v2 · `Doreen`  
The neighbor in 4A. Retired mail carrier, true-crime podcast fan, with a cat named Sergeant. Becomes a lookout or a snitch depending on how Ash treats her.  
*Polite, sharp, a little lonely. Writes notes on flowered stationery signed "- D." Notices everything and says half of it.*

**Mom**, 44 · v5 · `Mom`  
Ash's mother, on the phone. Off work after shoulder surgery, picking up extra shifts at a care home, and sitting on a hospital bill. Saved in the phone as **Mom**.  
*Warm, tired, proud, funny. Mostly voicemails, because Ash doesn't pick up. Never asks for money. Asks the questions Ash has to lie to.*

**Sal**, 51 · v2 · `Repairman`  
The real plumber, sent by the landlord when Ash's pipe leaks.  
*Blunt and cheerful. Sees everything, and charges for forgetting it.*

**Tobes**, 29 · v3 · `Stranger`  
Kai's plus-one. Too curious, too clean. Left ambiguous on purpose.  
*Eager, flattering, asks how much Ash moves and wants to come in.*

**Wren**, 33 · v3 · `Referral`  
Nadia's friend, a bartender. Nadia sends her once she trusts Ash. Works late, so most visits come after 10 p.m., which the neighbors notice. Saved in the phone as **Wren**.  
*Polite and nervous. Follows Nadia's rules to the letter.*

**Mitch**, 38 · v2 · `Undercover`  
A buyer who isn't what he says. Says he manages a warehouse but can't say which one. His tells are the kind news reports describe: too eager, wants in, asks about amounts, never haggles. Saved in the phone as **Mitch**.  
*Over-friendly, overpays, asks one question too many.*

**Marjorie**, 61 · v3 · `LennysSister`  
Lenny's sister, texting from his phone. Saved in the phone as **Lenny**.  
*Calm, tired, direct. Asks instead of threatens.*

**Deputy Coombs**, 40 · v2 · `Deputy`  
Corvale County Sheriff's Office. Knocks when the heat is high enough.  
*Polite, procedural, unhurried. Never explains the law.*

**Ms. Varga**, 56 · v2 · `Inspector`  
The county building inspector. Comes once, with Mr. Pruitt, two days after the inspection notice.  
*Pleasant, thorough, unhurried. Says "mm-hm" and writes everything down. Has a very good nose and no interest in a chase.*

**R.**, 23 · v6 · `PreviousTenant`  
Lived in 4B before Ash. Appears only in a note under the loose floorboard.  
*Short, urgent, handwritten.*

**Unknown number**, 30 · v2 · `Unknown`  
The rival crew that wants the building and, later, Calder Street. Only ever a note or a number.  
*Neat block capitals on paper, lowercase in texts. Never gives a name.*

**** · v1 · `Narrator`  
Not a person: goals, prompts, the day's summary and end cards.  
*Deadpan and short. States the cost and lets it sit.*

## Scenes

Scenes play once, in order, starting from their first line. **▸** marks a choice the player picks; **→** jumps to a numbered line. A scene ends where no line follows.

### Tut_MoveIn

*v3 · phone text · day 1+ · on `Time.Morning`*

> *First thing the player sees after the intro. The phone buzzes on the bare floor.*

**Plumber:** welcome home, student

**Plumber:** i know. it's a lot of apartment for one person

**Plumber:** save me as Plumber. anybody asks, you got a leak

- ▸ *Who is this?* → `04`
- ▸ *Ok, Plumber* → `05`

`04` **Plumber:** the guy who's about to make your rent possible. save the number

`05` **Plumber:** closet. pot, soil, a lamp, seeds. starter kit

**Plumber:** it's a gift

**Plumber:** class is in session. go open the closet  
<sub>event `Story.Tutorial.Started`</sub>


### Plumber_Front

*v4 · phone text · on `Story.Tutorial.Started` · only if `Feature.Front`*

> *Arrives with the front and the debt (version 4). A minute after the move-in texts.*

**Plumber:** about that gift

**Plumber:** it's a loan. {Debt} by day {DebtDueDay}. call it tuition  
<sub>event `Story.Debt.Started`</sub>

- ▸ *And if I can't pay?* → `03`
- ▸ *Deal* → `04`

`03` **Plumber:** then we have a different conversation, and it's not by text

`04` **Plumber:** pleasure doing business, student


### Pruitt_Welcome

*v1 · paper note*

> *A note taped to the fridge. The player reads it by picking it up.*

**Mr. Pruitt:** WELCOME TO THE HALCYON. RENT IS {Rent} CASH EVERY {RentDay}. NO PETS. NO GUESTS AFTER 10. NO HOT PLATES. THE HOT PLATE IS FINE. -MGMT


### Tut_FrontedOunce

*v4 · phone text · on `Room.Closet.Opened` · only if `Feature.FrontedOunce`*

> *Only if the economy keeps the fronted ounce, so the first sale can happen before the first harvest. Its product name is fixed: Plumber's Choice.*

**Plumber:** the jar in the closet is mine. an ounce. it's called Plumber's Choice. don't rename it

**Plumber:** sell it while yours grows. it's on the bill  
<sub>event `Story.Tutorial.ReadyToSell`</sub>


### Tut_Plant

*v3 · phone text · on `Room.Closet.Opened`*

**Plumber:** soil in the pot. seed in the soil. don't overthink it, it's been doing this longer than you

**Plumber:** lamp goes above it. close, not touching. you're growing a plant, not a grilled cheese


### Tut_Lamp

*v3 · phone text · on `Grow.Seed.Planted`*

**Plumber:** lamp on. the switch by the door is for you, the lamp is for it

**Plumber:** rule 1. too close and the leaves go crispy. too far and it gets tall and sad. watch the leaves, they'll tell you


### Tut_Water

*v3 · phone text · on `Grow.Lamp.On`*

**Plumber:** watering can's under the sink. pour slow

**Plumber:** rule 2. droopy and dry means thirsty. droopy and soggy means you're drowning it

**Plumber:** both kill it. ask me how i know

- ▸ *How do you know?* → `04`
- ▸ *Got it* → `05`

`04` **Plumber:** i had a fern once. her name was Denise

`05` **Plumber:** fan on too. it moves the air and it moves the smell. this building has noses


### Mom_Voicemail1

*v5 · voicemail · day 1+ · on `Time.Evening`*

**Mom:** Hi baby, it's Mom. I know you're busy unpacking. I just wanted to hear your voice, and instead I'm hearing mine, which is less fun.

**Mom:** Your brother says your new place is probably haunted. I told him every first apartment is haunted. Mine was haunted by a man named Ray who lived in the wall. He turned out to be a pipe.

**Mom:** Are you eating? Eat something green. Ketchup is not green.

**Mom:** Okay. Love you. Call me back. Or text. Or send a pigeon.


### Tut_Sleep

*v3 · phone text · day 1+ · on `Time.Night`*

**Plumber:** it grows while you sleep. so sleep

**Plumber:** that mattress is a time machine. a lumpy one


### Tut_Growing

*v3 · phone text · on `Grow.Plant.StageChanged`*

**Plumber:** see that? it's alive. don't name it

**Plumber:** you're going to name it

- ▸ *I named it Kevin* → `03`
- ▸ *I would never* → `04`

`03` **Plumber:** kevin is inventory, student. inventory gets a name when it's in a bag

`04` **Plumber:** good. it's inventory


### Tut_Thirsty

*v3 · phone text · on `Grow.Plant.Thirsty`*

**Plumber:** your plant looks like me on a monday. water it


### Tut_Drowning

*v3 · phone text · on `Grow.Plant.Overwatered`*

**Plumber:** easy. it's a plant, not a fish. let the soil dry out


### Tut_Burned

*v3 · phone text · on `Grow.Plant.Burned`*

**Plumber:** crispy tips means that lamp's too close. back it off before you're growing potpourri


### Doreen_Door

*v2 · at the door · day 3+ · on `Time.Evening`*

> *Three polite knocks. Peephole: a woman in a quilted robe holding a cat and a plate covered in foil.*

**Doreen:** Hello, dear. Doreen, 4A. I brought banana bread, because that's what neighbors do, and because I wanted to see who you were.

**Doreen:** This is Sergeant. He's a cat. He doesn't like anyone. He likes your door, which is interesting.

**Doreen:** You get a lot of visitors for someone who just moved in.

- ▸ *Just friends. Thanks for the bread* → `04`
- ▸ *How long have you lived here?* → `06`
- ▸ *Good night, Doreen* → `05`

`04` **Doreen:** Friends. How nice. Young people don't have friends anymore. They have followers.  
<sub>event `Story.Doreen.Friendly`</sub>

`05` **Doreen:** Good night, dear. I'll leave the bread on the mat. I'll know if you don't eat it.  
<sub>event `Story.Doreen.Cold`</sub>

`06` **Doreen:** Thirty-one years. Four landlords, two fires, and one man in 3C who I'm almost certain is a murderer.

**Doreen:** I listen to a podcast about it. Not about him. About men like him. Anyway, you seem nice. Nicer than him.  
<sub>event `Story.Doreen.Friendly`</sub>


### Mom_Voicemail2

*v5 · voicemail · day 4+ · on `Time.Evening`*

**Mom:** Hi, it's me. Good news, the shoulder's healing. Bad news, the hospital sent a bill with a number on it I had to sit down for.

**Mom:** Don't worry about it. I'm only telling you so you don't hear it from your aunt. I'm picking up extra shifts at the care home.

**Mom:** I'm proud of you for getting your own place. I don't say it enough. I'm saying it to a machine, but it counts.


### Tut_Ready

*v4 · phone text · on `Grow.Plant.Ready`*

**Plumber:** magnifier's in the drawer. look close. when the little hairs go from white to amber and it looks frosty, it's ready

**Plumber:** cut early and it's weak. wait too long and it's sleepy. customers notice both

**Plumber:** scissors are in the drawer too. snip it, don't rip it


### Tut_Dry

*v4 · phone text · on `Grow.Plant.Harvested` · only if `Feature.Drying`*

> *Only if drying ships in the first demo version. If it does, Tut\_Bag should start on Product.Dried instead.*

**Plumber:** hang it upside down, like a bat. it needs a few days

**Plumber:** rush it and it tastes like a lawn. nobody pays for lawn


### Tut_Bag

*v3 · phone text · on `Order.Accepted`*

> *The first accepted order, so the scale lesson lands when there's a bag to make.*

**Plumber:** before they knock: the scale. a bag is {BagWeight}. a bag is always {BagWeight}

**Plumber:** rule 3. people weigh what they buy. some of them out loud

**Plumber:** short somebody and you save a little today and lose a customer forever. your call. it's always your call


### Tut_Harvested

*v3 · phone text · on `Grow.Plant.Harvested`*

**Plumber:** look at you. a farmer

> *The naming box opens when the first bag of this harvest is sealed. Whatever the player types fills {ProductName} from then on.*

**Plumber:** first bag you seal gets a name. nobody texts asking for "plant number one." make it a good one


### Tut_Named

*v3 · phone text · on `Product.Named`*

**Plumber:** {ProductName}. sure. i've heard worse. i've sold worse  
<sub>event `Story.Tutorial.ReadyToSell`</sub>


### Plumber_Buyback

*v4 · phone text · on `Grow.Plant.Harvested` · only if `Story.FirstSale.Done`*

> *From the second harvest on, once Ash has sold by hand. Later harvests use Plumber's Buyback line instead.*

**Plumber:** or i take the whole harvest off your hands right now for {BuybackPrice}. less money. no knocking

- ▸ *I'll sell it myself* → `03`
- ▸ *Take it, Plumber* → `02`

`02` **Plumber:** easy money for me, safe money for you. but rent's every week, student. so is this conversation  
<sub>event `Story.Buyback.Taken`</sub>

`03` **Plumber:** good answer


### Tut_Door

*v3 · phone text · on `Story.Tutorial.ReadyToSell`*

> *The first time there's something to sell: the fronted ounce on day 1 if it's in the game, otherwise the first named harvest.*

**Plumber:** price is yours. around here a bag goes {PriceLow} to {PriceHigh}. go high and they walk. go low and they tell everybody, which isn't all good

**Plumber:** i gave your number to somebody. Lenny. he's harmless. mostly to himself

**Plumber:** rule 4. you sell through the door, chain on. window first, then peephole. two looks are free. nobody comes in. nobody

- ▸ *Why nobody?* → `04`
- ▸ *Got it* → `05`

`04` **Plumber:** because a room tells on you. the smell, the lamp, the plant. a door only tells them you have a door

`05` **Plumber:** rule 5. don't smoke the product. you're running a business, not a party  
<sub>event `Story.Tutorial.RulesDone`</sub>


### Lenny_First

*v3 · phone text · on `Story.Tutorial.RulesDone`*

**Lenny:** Hello this is Lenny. Plumber gave me your number. He said you are the new guy. Or gal. Or whoever. He did not specify. - Lenny

- ▸ *It's me. What do you need?* → `04`
- ▸ *Wrong number* → `02`

`02` **Lenny:** Plumber said you would say that. He said to say "the pipes are fine." The pipes are fine. - Lenny

- ▸ *...okay. What do you need?* → `04`
- ▸ *The pipes are fine* → `03`

`03` **Lenny:** Great. I did not know what that meant. I still don't. - Lenny

`04` **Lenny:** One bag of the {ProductName} please. What a name. LOL - Lenny

**Lenny:** LOL means lots of love. The internet says it does not. The internet is wrong - Lenny

**Lenny:** I can be there around {Time}. I will knock like this. Knock knock. Knock. That's my knock - Lenny  
<sub>event `Order.Requested`</sub>


### Lenny_FirstDoor

*v1 · at the door · on `Visitor.Arrived.Lenny`*

> *Knock knock. Knock. Peephole: a man in a windbreaker holding a grocery bag for no reason.*

**Lenny:** It's Lenny. Knock knock. Knock. That was the knock, but out loud.

**Lenny:** I have your money in an envelope. I wrote "plant money" on it. In hindsight.

> *The bag-for-cash swap and any haggle come next, from the Lenny lines in DT\_Barks.*

**Lenny:** Pass it through the chain? Like a drive-through. A very small drive-through.


### Tut_FirstSale

*v3 · phone text · on `Sale.Completed`*

**Plumber:** lenny says you're "very professional." that's the nicest thing lenny has ever said about anyone

**Plumber:** cash goes in the jar. count it. then count it again

**Plumber:** that's a sale. do it a few hundred more times and you're me  
<sub>event `Story.FirstSale.Done`</sub>


### Tut_CloseCall

*v3 · phone text · on `Heat.Patrol.Slowed`*

> *The first patrol car slows outside, soon after the first sale. Tires on a wet road; red and blue sweep the ceiling once.*

**Plumber:** car out front? relax. they slow down for everybody. that's the job

**Plumber:** but no sales for a bit. closet shut. fan stays on

**Plumber:** rule 6. it's never the first time a car goes by. it's the third time the same car comes back

- ▸ *How many times has it been?* → `04`
- ▸ *Noted* → ends

`04` **Plumber:** once. you're fine. probably


### Kai_Hello

*v3 · phone text · day 2+ · on `Time.Morning` · only if `Story.FirstSale.Done`*

**Kai:** {PlayerName}!!!

**Kai:** why is a 58 year old man named lenny at the bus stop telling everyone you're "the new guy or gal or whoever" now

- ▸ *I don't know a Lenny* → `03`
- ▸ *Lenny talks a lot* → `04`

`03` **Kai:** he described your door. in detail. he said it has "a nice peephole"

`04` **Kai:** yo we got laid off by the same robot three weeks ago and now you have a BUSINESS

**Kai:** i'm proud of you. also i need a bag. also what's it called

**Ash:** {ProductName}

**Kai:** {ProductName}?? that's hard. that's so hard. i'm telling everybody  
<sub>event `Story.Kai.Met`</sub>

- ▸ *Please don't tell everybody* → `08`
- ▸ *Tell everybody* → `09`

`08` **Kai:** ok i'm telling like four people. five max. ok six  
<sub>event `Story.Referral.Quiet`</sub>

→ `10`

`09` **Kai:** say less. you're about to be famous  
<sub>event `Story.Referral.Loud`</sub>

`10` **Kai:** omw. i'll knock like a normal person. lenny tried to teach me his knock  
<sub>event `Order.Requested`</sub>


### Kai_FirstDoor

*v1 · at the door · on `Visitor.Arrived.Kai`*

> *Peephole: Kai in a hoodie with the warehouse logo picked off, waving at the peephole like it's a camera.*

**Kai:** it's me. open up. i'm not a cop. a cop would say that too. but i'm not

**Kai:** wait you're doing the chain thing. this is so professional  
<sub>event `Story.Kai.Visited`</sub>


### Kai_WantsIn

*v2 · at the door · on `Visitor.Arrived.Kai` · only if `Story.Kai.Visited`*

> *Kai's second visit. Needs heat and witnesses, so it waits for version 2.*

**Kai:** can i at least see the plant? i want to meet {ProductName}'s mom

- ▸ *Nobody comes in* → `02`
- ▸ *Quick look. Don't touch* → `03`

`02` **Kai:** respect. rules are rules. Plumber's rules? sounds like Plumber's rules  
<sub>event `Story.Kai.KeptOut`</sub>

> *Letting anyone in adds a witness who has seen the grow. Kai is loyal for now (idea #201: a friend who rises with you and can turn on you).*

`03` **Kai:** ...wait it's so small. it's like a baby. a baby that pays rent  
<sub>event `Story.Kai.LetIn`</sub>


### Nadia_Hello

*v3 · phone text · day 3+ · on `Time.Evening` · only if `Story.Kai.Met`*

**Nadia:** Hello. Kai gave me this number. I'm Nadia. I'll be brief.

**Nadia:** One bag, between {WindowStart} and {WindowEnd}. I'll be on time, and I'd appreciate the same.

**Nadia:** I don't need your name. Please don't ask for mine. I already gave it to you, which was a mistake.

- ▸ *Sounds good* → `04`
- ▸ *What do you do?* → `05`

`04` **Nadia:** Good.  
<sub>event `Order.Requested`</sub>

`05` **Nadia:** I'm a paralegal. I read about people like you all day. Most of them talked too much.

**Nadia:** {WindowStart} to {WindowEnd}.  
<sub>event `Order.Requested`</sub>


### Nadia_FirstDoor

*v1 · at the door · on `Visitor.Arrived.Nadia`*

> *Exactly on time. Peephole: a woman in a long coat checking her watch, then the peephole, then her watch.*

**Nadia:** Nadia. On time. I'll note whether you are.

**Nadia:** I'll weigh this at home. I weigh everything. I weigh my mail.

**Nadia:** That's not a threat. It's a policy.


### Kai_PlusOne

*v3 · phone text · day 5+ · on `Time.Evening` · only if `Story.Kai.Met`*

**Kai:** yo i'm bringing my boy Tobes. he's cool. he's like me but taller

**Kai:** he wants to buy a lot. like a LOT a lot

- ▸ *Just you, Kai* → `03`
- ▸ *Fine. Bring him* → `04`

`03` **Kai:** ok ok. just me. tobes is gonna be sad. he's sensitive  
<sub>event `Order.Requested`</sub>

`04` **Kai:** W. we're omw  
<sub>event `Story.Stranger.Coming`</sub>


### Stranger_Door

*v3 · at the door · on `Visitor.Arrived.Stranger` · only if `Story.Stranger.Coming`*

> *Peephole: Kai, and behind him a tall man in a very clean jacket. Nobody in this building has a clean jacket. Tobes is left ambiguous on purpose. He could be nobody, a rival's eyes or a future informant; later stages decide.*

**Tobes:** Hey hey. Tobes. Big fan. Of the product. And of you. Of the whole operation.

**Tobes:** So how much do you move in a week? Ballpark. Just curious.

- ▸ *Not a thing I talk about* → `03`
- ▸ *Enough* → `04`

`03` **Tobes:** Totally. Totally. Can I come in? Just to see the setup. I'm a plant guy.

→ `05`

`04` **Tobes:** "Enough." Love that. Can I come in? I'm a plant guy.

`05` **Kai:** tobes. bro. the chain is there for a reason

- ▸ *Nobody comes in* → `06`
- ▸ *Two minutes* → `07`

> *One of Tobes's bills is fake (idea #179). The player can spot it by holding it up to the lamp.*

`06` **Tobes:** Respect. Here. Keep the change.  
<sub>event `Story.Stranger.KeptOut`</sub>

`07` **Tobes:** Oh, this is cute. Is that the only plant? Where do you keep the money? I'm kidding. Where though?  
<sub>event `Story.Stranger.LetIn`</sub>


### Plumber_FakeBill

*v3 · phone text · on `Cash.Fake.Found`*

**Plumber:** somebody paid you in fake paper? welcome to the industry

**Plumber:** new faces get every bill checked. old faces too, eventually


### Lenny_Credit

*v3 · phone text · day 6+ · on `Time.Morning` · only if `Story.FirstSale.Done`*

**Lenny:** Good morning. Question. Could I owe you until the 1st? My check comes the 1st. The 1st is reliable. I am less reliable but the 1st is - Lenny

- ▸ *Sure. You're good for it* → `02`
- ▸ *Cash only, Lenny* → `03`

> *The ledger (idea #228) opens with Lenny's name and what he owes.*

`02` **Lenny:** You are royalty. Royalty of the night. I'll come by later. You write it down so I don't forget. Actually so you don't forget - Lenny  
<sub>event `Story.Lenny.Fronted`</sub>

`03` **Lenny:** Understood. Business is business. I respect that. I'm going to go sit in my car for a while - Lenny  
<sub>event `Story.Lenny.Refused`</sub>


### Mom_Text

*v5 · phone text · day 8+ · on `Time.Morning`*

**Mom:** You didn't call back Sunday. Just tell me you're alive.

- ▸ *Alive. Busy. Love you* → `02`
- ▸ *Sorry. New job's crazy* → `03`

`02` **Mom:** Alive is the main thing. Busy is the second thing. Call me when busy stops.

`03` **Mom:** A job! What kind of job?

- ▸ *Deliveries, sort of* → `04`
- ▸ *Customer service* → `06`

`04` **Mom:** Deliveries? You don't have a car.

- ▸ *Very local deliveries* → `05`

`05` **Mom:** Well. Wear a coat.  
<sub>event `Story.Mom.Lied`</sub>

`06` **Mom:** You'll be good at that. You always knew exactly what people wanted to hear.  
<sub>event `Story.Mom.Lied`</sub>


### Plumber_DebtDue

*v4 · phone text · on `Debt.Due`*

**Plumber:** tuition's due. {Debt}. i'll come by tonight. don't make me knock twice


### Plumber_CollectPaid

*v4 · at the door · on `Visitor.Arrived.Plumber` · only if `Cash.Enough.Debt`*

> *One knock. Peephole: a man in a clean work jacket with a toolbox he never opens.*

**Plumber:** maintenance

**Plumber:** chain stays on. good. you were listening

**Ash:** (Pay {Debt})  
<sub>event `Debt.Pay`</sub>

**Plumber:** on time. you know how rare that is? i had a student before you. lived right where you're standing

**Plumber:** wasn't on time. anyway. see you around, student


### Plumber_CollectShort

*v4 · at the door · on `Visitor.Arrived.Plumber` · only if `Cash.Short.Debt`*

> *Same knock. Same toolbox.*

**Plumber:** maintenance

**Plumber:** you're short. i can hear it. short people breathe different

- ▸ *Two more days* → `03`
- ▸ *Tomorrow. I swear* → `03`

`03` **Plumber:** tomorrow it's {DebtLate}. the day after that it's a different conversation  
<sub>event `Debt.Late`</sub>

**Plumber:** i like you, student. don't make me stop


### Pruitt_FirstRent

*v2 · at the door · on `Visitor.Arrived.Pruitt` · only if `Cash.Enough.Rent`*

> *Two flat knocks. Peephole: a man in a cardigan with a cash envelope book and a dog the size of a loaf of bread.*

**Mr. Pruitt:** 4B. Rent.

**Mr. Pruitt:** Through the chain. Smart. The last tenant in there never used the chain.

**Ash:** (Pay {Rent})  
<sub>event `Rent.Pay`</sub>

**Mr. Pruitt:** Counted. I count twice. This is Lawsuit. He's a dog. I named him after how I got the building.

**Mr. Pruitt:** Something smells funny on this floor. I don't want to know. I want {Rent} every {RentDay}. We understand each other.


### Pruitt_FirstShort

*v2 · at the door · on `Visitor.Arrived.Pruitt` · only if `Cash.Short.Rent`*

> *Two flat knocks. The dog sneezes.*

**Mr. Pruitt:** 4B. Rent.

**Mr. Pruitt:** That's not {Rent}. That's a hope.

**Mr. Pruitt:** Late fee is {LateFee}. You've got till {GraceDay}. After that, I don't knock. I tape.  
<sub>event `Rent.Late`</sub>


### Lenny_Late

*v3 · phone text · day 10+ · on `Time.Morning` · only if `Story.Lenny.Fronted`*

**Lenny:** The 1st came. Then the gas bill came. Then my truck made a noise like a goose. I can pay you half - Lenny

- ▸ *Half is fine. Rest next week* → `02`
- ▸ *I need all of it, Lenny* → `03`

`02` **Lenny:** Thank you. I mean it. I'll get you the rest. Could I also get one more on the book? That's a joke. Mostly - Lenny  
<sub>event `Story.Lenny.HalfPaid`</sub>

`03` **Lenny:** I know. I know. I'll figure it out. I always figure it out. That's not true but it's nice to say - Lenny  
<sub>event `Story.Lenny.Pressed`</sub>


### Pruitt_PowerBill

*v2 · phone text · on `Power.Bill.High`*

**Mr. Pruitt:** 4B. YOUR ELECTRIC IS ON MY METER. IT'S UP {PowerIncrease}. ARE YOU RUNNING A TANNING SALON. -MGMT

- ▸ *Space heater. It's cold* → `02`
- ▸ *I'll cover it* → `03`

`02` **Mr. Pruitt:** THEN YOU'RE THE WARMEST PERSON IN THIS BUILDING. {PowerCharge} ADDED TO RENT. -MGMT  
<sub>event `Rent.Surcharge`</sub>

`03` **Mr. Pruitt:** {PowerCharge} ADDED TO RENT. I LIKE A TENANT WHO DOESN'T MAKE ME ASK TWICE. -MGMT  
<sub>event `Rent.Surcharge`</sub>


### Notice_Smell

*v2 · a thought, shown as a subtitle · on `Heat.Noticed.SmellLeak`*

> *The first hour the grow's smell reaches the hallway in a run. A shut closet door, the fan and carbon filter or a jar each cut it (#231).*

**Ash:** The whole apartment smells like the closet now. The hallway probably does too.


### Notice_Light

*v2 · a thought, shown as a subtitle · on `Heat.Noticed.LightLeakHour`*

> *The first night hour a lit grow shows through an uncovered window (#257). Blackout curtains stop it.*

**Ash:** The lamp lights up the whole window. From the street, this place must glow like a fish tank.


### Notice_Noise

*v2 · a thought, shown as a subtitle · on `Heat.Noticed.NoiseHour`*

> *The first night hour the equipment is louder than NightNoiseLimitDb (#14).*

**Ash:** The fan sounds twice as loud at night. These walls are mostly paper, and 4A is on the other side.


### Notice_LateVisitor

*v2 · a thought, shown as a subtitle · on `Heat.Noticed.VisitorAtNight`*

> *The first visit between NightStartHour and NightEndHour.*

**Ash:** A knock after ten carries down the whole hallway. Everybody on this floor just heard that.


### Notice_Trash

*v2 · phone text · on `Heat.Noticed.GrowWasteInTrash`*

> *Sent to every unit, the first time grow waste goes in the building's bin (#287).*

**Mr. Pruitt:** TO WHOEVER PUT PLANT CLIPPINGS IN THE BIN: THIS BUILDING DOES NOT HAVE A GARDEN. -MGMT

**Ash:** Trash is the one thing anybody in the building is allowed to look through.


### Pruitt_NiceThings

*v5 · at the door · on `Visitor.Arrived.Pruitt` · only if `Room.Upgrades.Visible`*

> *Plays instead of the usual rent visit the first time Pruitt sees a bought upgrade through the gap (idea #250).*

**Mr. Pruitt:** 4B. Rent. ...That's new.

**Mr. Pruitt:** Funny thing about new things. They make me think the rent's too low.

**Mr. Pruitt:** {RentIncrease} more starting next week. Inflation. Yours, specifically.  
<sub>event `Rent.Raise`</sub>


### Patrol_First

*v2 · a thought, shown as a subtitle · on `Heat.Patrol.Slowed`*

> *The first time heat reaches Watched: version 2's first close call (#217). Tires on a wet road; red and blue sweep the ceiling once. Plumber's lesson about it (Tut\_CloseCall) joins in version 3. Later patrols use the PatrolOutside thoughts in DT\_Barks.*

**Ash:** A patrol car. It slowed down right outside the building.

**Ash:** It's gone. Maybe skip the door tonight. Maybe shut the closet.


### Doreen_Lookout

*v2 · paper note · on `Heat.Patrol.Slowed` · only if `Story.Doreen.Friendly`*

> *Slid under the door on flowered stationery, the first time a patrol car slows outside after Doreen has warmed to Ash.*

**Doreen:** 4B. A police car went around the block twice this afternoon. Sergeant noticed. I'm only telling you because you seem like a young person who likes to know things. - D.  
<sub>event `Story.Doreen.Lookout`</sub>


### Doreen_Warning

*v2 · paper note · on `Heat.Noticed.ExtraVisitor` · only if `Story.Doreen.Cold`*

> *Slid under the door on the back of a utility bill envelope.*

**Doreen:** 4B. You had {VisitorsToday} visitors today. I counted. I have a lot of time and a very good peephole. I'd hate to have to call someone about it. - D.  
<sub>event `Story.Doreen.Hostile`</sub>


### Doreen_VisitorsWarm

*v2 · at the door · on `Heat.Noticed.ExtraVisitor` · only if `Story.Doreen.Friendly`*

> *Friendly Doreen's side of Doreen\_Warning: she knocks instead of writing. Three polite knocks; the cat is under one arm.*

**Doreen:** Me again, dear. You had {VisitorsToday} visitors today. I only know because I notice everything. The rest of this floor notices too, and they're not as nice as me.


### Lobby_Flyer

*v2 · paper note · on `Heat.Tipline.Posted`*

> *A flyer slid under every door on the floor (idea #302). If Doreen is hostile, someone has circled FREQUENT SHORT VISITS in pen.*

**Deputy Coombs:** CORVALE COUNTY SHERIFF'S OFFICE. HAVE YOU NOTICED UNUSUAL ACTIVITY IN YOUR BUILDING? STRONG ODORS? FREQUENT SHORT VISITS? CALL THE ANONYMOUS TIP LINE. YOU DON'T HAVE TO GIVE YOUR NAME.


### Plumber_Package

*v4 · phone text · day 11+ · on `Time.Evening` · only if `Story.FirstSale.Done`*

**Plumber:** favor. a friend's leaving a box at your door tonight. hold it two days. don't open it. {PackageFee} for your trouble

- ▸ *What's in it?* → `02`
- ▸ *Sure* → `03`
- ▸ *No* → `04`

`02` **Plumber:** a box. that's what's in it

- ▸ *Fine. Two days* → `03`
- ▸ *Not for me* → `04`

`03` **Plumber:** knew i could count on you  
<sub>event `Story.Package.Accepted`</sub>

`04` **Plumber:** fair. not everybody's built for boxes  
<sub>event `Story.Package.Refused`</sub>


### Plumber_PackageDone

*v4 · phone text · on `Package.PickedUp` · only if `Story.Package.Accepted`*

**Plumber:** box is gone. {PackageFee} under your mat. see? easy

**Plumber:** easy is how it starts, student


### Plumber_Squeeze

*v4 · phone text · on `Supply.Ordered` · only if `Debt.Paid`*

> *The first restock after the debt is cleared (idea #296: a supplier who squeezes once you depend on him).*

**Plumber:** heads up. seeds went up. everybody's seeds went up. it's the economy

**Plumber:** i don't make the rules. i make some of the rules. i made this one

- ▸ *That's robbery* → `03`
- ▸ *Fine* → `04`

`03` **Plumber:** it's a markup. robbery is what happens to people who don't have a plumber  
<sub>event `Supply.PriceRaise`</sub>

`04` **Plumber:** that's what i like about you. you know when to say fine  
<sub>event `Supply.PriceRaise`</sub>


### Pruitt_Outage

*v5 · phone text · on `Power.Outage`*

**Mr. Pruitt:** POWER'S OUT IN THE WHOLE BUILDING. NOT MY FAULT. PROBABLY YOUR FAULT. -MGMT


### Plumber_Outage

*v5 · phone text · on `Power.Outage`*

**Plumber:** lights out? your plant thinks it's winter. candles and a lighter in the drawer. they're for you, not it


### Pruitt_PipeText

*v2 · phone text · on `Room.Pipe.Burst`*

**Mr. Pruitt:** 4B. YOUR PIPE IS LEAKING INTO 3B. A PLUMBER IS COMING AT {Time}. A REAL ONE. LET HIM IN. -MGMT


### Plumber_RealPlumber

*v3 · phone text · on `Room.Pipe.Burst`*

**Plumber:** heard there's a real plumber coming. don't let him take my job

**Plumber:** and shut that closet before you open the door


### Repairman_Clean

*v2 · at the door · on `Visitor.Arrived.Repairman` · only if `Room.Grow.Hidden`*

> *The player has to let him in: the leak is under the sink. The closet is shut and the lamp is off.*

**Sal:** Plumber. The real kind. Name's Sal. Where's the leak?

**Sal:** Under the sink. Course it is. It's always under the sink.

**Sal:** Smells like a gym bag in here. Not my business. Pipes are my business.

**Sal:** You're good. Don't put anything heavy in that cabinet. That's not advice, that's the pipe talking.


### Repairman_Seen

*v2 · at the door · on `Visitor.Arrived.Repairman` · only if `Room.Grow.Visible`*

> *Same visit, but the closet is open or the lamp is still glowing through the gap.*

**Sal:** Plumber. The real kind. Name's Sal. Where's the leak?

**Sal:** ...

**Sal:** I didn't see that closet. I'm gonna fix this pipe, and I'm gonna keep not seeing that closet.

**Sal:** Not seeing things costs extra. {Bribe}.

- ▸ *(Pay {Bribe})* → `05`
- ▸ *I don't know what you mean* → `06`

`05` **Sal:** Pleasure. Your pipe's fixed and my memory's foggy.  
<sub>event `Story.Repairman.Paid`</sub>

`06` **Sal:** Sure you don't. I fix a lot of pipes for a lot of landlords, you know. Just saying.  
<sub>event `Story.Repairman.Talks`</sub>


### Pruitt_InspectionNotice

*v2 · paper note · on `Building.Inspection.Announced`*

> *Slid under every door (idea #300).*

**Mr. Pruitt:** NOTICE. BUILDING INSPECTION ON {InspectionDay}. EVERY UNIT. SMOKE ALARMS, PIPES, WIRING. THE INSPECTOR HAS A NOSE. -MGMT

> *On {InspectionDay} the inspector comes with Mr. Pruitt (Inspection\_Clean or Inspection\_Seen). Until then there is time to make the apartment boring.*

**Ash:** Smoke alarms, pipes, wiring. And a closet with a plant in it.


### Plumber_Inspection

*v3 · phone text · on `Building.Inspection.Announced`*

**Plumber:** heard your building's getting inspected

- ▸ *How did you hear that?* → `02`
- ▸ *What do I do?* → `03`

`02` **Plumber:** i'm a plumber. pipes talk

`03` **Plumber:** you've got two days to make that apartment boring

**Plumber:** boring is the whole job, student


### Inspection_Clean

*v2 · at the door · on `Visitor.Arrived.Inspector` · only if `Room.Grow.Hidden`*

> *Inspection day (#300). Two flat knocks. Peephole: Mr. Pruitt, Lawsuit, and a woman with a clipboard and a small flashlight. The one visitor who has to come in. The closet is shut and the lamp is off.*

**Mr. Pruitt:** 4B. Inspection. This is Ms. Varga from the county. Chain off, please. She has to come in.

**Ms. Varga:** Smoke alarm. Mm-hm. Outlets. Mm-hm. Under the sink.

**Mr. Pruitt:** She's thorough. Last year she failed 3C over a toaster in the bathroom.

> *She breathes in through her nose, slowly, and writes something.*

**Ms. Varga:** Mm.

**Mr. Pruitt:** Is that a good mm or a bad mm?

> *The building decides from the smell in the room: Building.Inspection.Passed, or Building.Inspection.Failed when it smells. Any smell also adds LandlordSmellsGrow heat. The smell limit goes in a data table when the inspection is built.*

**Ms. Varga:** It's an mm. You'll both get it in writing.  
<sub>event `Building.Inspection.Done`</sub>


### Inspection_Seen

*v2 · at the door · on `Visitor.Arrived.Inspector` · only if `Room.Grow.Visible`*

> *Same visit, but the closet is open or the lamp still glows through the gap.*

**Mr. Pruitt:** 4B. Inspection. This is Ms. Varga from the county. Chain off, please. She has to come in.

**Ms. Varga:** Smoke alarm. Mm-hm. Outlets. Mm-hm. Closet.

> *The flashlight stays on the closet for a long time.*

**Ms. Varga:** ...Mm-hm.

**Mr. Pruitt:** That's a plant, 4B.

- ▸ *It's a tomato* → `05`
- ▸ *(Say nothing)* → `06`

`05` **Ms. Varga:** It's not a tomato.

> *She writes for a long time.*

`06` **Ms. Varga:** I write down what I see. That's the whole job.

> *Counts as LandlordSmellsGrow heat (the landlord inspecting and finding the grow) and fails the inspection.*

**Mr. Pruitt:** I didn't see anything. She did. I can't do anything about what she saw.  
<sub>event `Building.Inspection.GrowSeen`</sub>


### Pruitt_InspectionGrowSeen

*v2 · phone text · on `Building.Inspection.GrowSeen`*

**Mr. Pruitt:** 4B. SHE WROTE "PLANT" WITH A QUESTION MARK. THEN SHE ERASED THE QUESTION MARK. I DON'T DO TWO WARNINGS. THAT WAS ONE. -MGMT  
<sub>event `Story.Pruitt.Warned`</sub>


### Pruitt_InspectionPassed

*v2 · phone text · on `Building.Inspection.Passed`*

**Mr. Pruitt:** 4B PASSED. CONGRATULATIONS ON BEING BORING. -MGMT


### Pruitt_InspectionFailed

*v2 · phone text · on `Building.Inspection.Failed`*

**Mr. Pruitt:** 4B. THE INSPECTOR WROTE "ODOR" AND UNDERLINED IT TWICE. THAT'S A WARNING. I DON'T DO TWO WARNINGS. -MGMT  
<sub>event `Story.Pruitt.Warned`</sub>


### Mom_Voicemail3

*v5 · voicemail · day 12+ · on `Time.Evening`*

**Mom:** Hi baby. Your aunt Lorraine asked if you're "doing okay for money," in the voice. You know the voice.

**Mom:** I told her you're doing great. I hope that's true. If it isn't, you can come home. We'll make room. We'll make it out of the couch, but we'll make room.


### LennysSister_Text

*v3 · phone text · day 13+ · on `Time.Evening` · only if `Story.Lenny.Fronted`*

> *From Lenny's number. Shows what the product costs the person buying it, without a lecture (idea #204).*

**Marjorie:** This is Marjorie. Lenny's sister. I'm using his phone because he gave me his phone.

**Marjorie:** He says he owes you money. He also owes the gas company, me, and a man named Duane.

**Marjorie:** I'm not threatening you. I don't even know what you look like. I'm asking. Please don't sell to him on credit anymore.

- ▸ *Okay. No more credit* → `04`
- ▸ *That's between me and Lenny* → `05`
- ▸ *(Don't reply)* → ends

`04` **Marjorie:** Thank you. He'll be mad at me. He's been mad at me since 1987.  
<sub>event `Story.Lenny.CreditCut`</sub>

`05` **Marjorie:** Then I hope he pays you before he pays Duane.  
<sub>event `Story.Lenny.CreditKept`</sub>


### Rival_Note

*v2 · paper note · day 12+ · on `Time.Morning`*

> *An index card slid under the door. Neat block capitals. No name. Teases the rival crew of the neighborhood (stage 3). Day 12 so it lands before the 14-day demo ends (DemoLengthDays in DT\_GameRules): after Plumber's package (day 11) and before Lenny's sister (day 13).*

**Unknown number:** 4B. THIS BUILDING IS SPOKEN FOR. FINISH YOUR LITTLE SEMESTER AND MOVE ALONG.  
<sub>event `Story.Rival.NoteRead`</sub>


### Plumber_Rival

*v3 · phone text · on `Story.Rival.NoteRead`*

**Plumber:** a note? neat handwriting?

- ▸ *How did you know?* → `02`
- ▸ *What do I do?* → `03`

`02` **Plumber:** because i know who has neat handwriting

`03` **Plumber:** nothing. you pay your rent and you keep your door shut. notes are cheap

**Plumber:** worry when they stop writing


### Floorboard_Found

*v2 · a thought, shown as a subtitle · on `Room.Floorboard.Opened`*

> *The floorboard hiding spot (#116): whatever is under it is out of sight when the door opens. R.'s note under it (Secret\_Floorboard) comes in version 6.*

**Ash:** A loose board, and a dry gap under it. Room for a jar. Or a bag. Or a bad idea.


### Secret_Floorboard

*v6 · paper note · on `Room.Floorboard.Opened`*

> *The hidden secret (idea #307). A folded note under the loose floorboard, left by the last tenant of 4B.*

**R.:** If you found this, you found the only good spot in this apartment.

**R.:** The starter kit isn't a gift. Pay him early. Don't let him get comfortable. And don't let anyone in. I let one person in.

**R.:** - R., 4B, before you  
<sub>event `Story.Secret.Found`</sub>


### Deputy_Knock

*v2 · at the door · on `Heat.Knock.Police`*

> *Three hard knocks. A radio crackles in the hallway. The thirty-second hide timer starts on the first knock (idea #273), and the Player's Hiding thoughts show while it runs. When the door opens on the chain, Coombs first says his CallAbout line for the biggest cause of heat, then Deputy\_Clean or Deputy\_Caught plays. Second and later knocks use his KnockAgain, IgnoredAgain and CleanAgain lines.*

**Deputy Coombs:** Corvale County Sheriff's Office. Can you open the door, please?

- ▸ *(Stay quiet)* → `02`
- ▸ *Just a second!* → `03`

`02` **Deputy Coombs:** I can hear you in there, 4B. ...All right. I'm leaving a card.  
<sub>event `Heat.Knock.Ignored`</sub>

> *The hide timer keeps running. When it ends, the door opens on the chain and Deputy\_Clean or Deputy\_Caught plays.*

`03` **Deputy Coombs:** Take your time.  
<sub>event `Heat.Knock.Answered`</sub>


### Deputy_Card

*v2 · paper note · on `Heat.Knock.Ignored`*

> *A business card slid under the door after an ignored knock.*

**Deputy Coombs:** DEPUTY T. COOMBS. CORVALE COUNTY SHERIFF'S OFFICE. On the back, in pen: Stopped by. Would like a word.

**Ash:** Nobody calls the number on these cards. Everybody keeps them.


### Deputy_Clean

*v2 · at the door · on `Heat.Knock.DoorOpened` · only if `Room.Grow.Hidden`*

> *Plays after Coombs's CallAbout line. Through the gap: a mattress, a table, a shut closet door. He takes his time looking at all three.*

**Deputy Coombs:** ...Huh.

**Deputy Coombs:** That's a lot of nothing in there. Nothing's a strange thing to find in this building.

**Deputy Coombs:** All right. Keep it down, keep it legal. Have a good night.  
<sub>event `Heat.Knock.Passed`</sub>


### Doreen_KnockWarm

*v2 · paper note · on `Heat.Knock.Passed` · only if `Story.Doreen.Friendly`*

> *Slid under the door a few minutes after the deputy leaves. The lookout pays off.*

**Doreen:** 4B. That deputy knocked on my door too. I told him you work nights and you're very tired. I don't know why I said nights. Don't make me a liar. - D.


### Doreen_KnockCold

*v2 · paper note · on `Heat.Knock.Passed` · only if `Story.Doreen.Cold`*

> *Slid under the door a few minutes after the deputy leaves. The snitch, politely.*

**Doreen:** 4B. That deputy knocked on my door too. He asked about you. I told him everything I know, and I know a great deal. - D.


### Deputy_Caught

*v2 · at the door · on `Heat.Knock.DoorOpened` · only if `Room.Grow.Visible`*

> *Plays after Coombs's CallAbout line.*

**Deputy Coombs:** ...And I can see why.

**Deputy Coombs:** Step into the hallway for me, please.  
<sub>event `Demo.Ending.Caught`</sub>


### Deputy_Raid

*v2 · a thought, shown as a subtitle · on `Heat.Raid.Started`*

> *Heat has reached Raided: the warning ending (#274), with no thirty seconds this time. Heavy knocks, several voices, radios in the hallway. Kept at news level: no tactics, no procedure.*

**Ash:** That isn't a knock. That's a lot of knocks.

**Deputy Coombs:** Corvale County Sheriff's Office! We have a warrant for unit 4B. Open the door.

- ▸ *(Open the door)* → `03`

`03` **Deputy Coombs:** Evening, 4B. Hallway, please. We're going to be here a while.  
<sub>event `Demo.Ending.Caught`</sub>


### End_MoveUp_Plumber

*v6 · phone text · on `Demo.Ending.MoveUp`*

> *Plays when the demo's moving-up check passes: every rent paid, the debt cleared and enough saved. The numbers live in the data tables.*

**Plumber:** student

**Plumber:** rent paid every week. tuition paid. door on the chain. you know how rare that is

**Plumber:** i got a friend with a place on Calder Street. two rooms. a basement. a landlord who has never once asked a question

**Plumber:** graduation isn't free. but it's cheaper than staying

- ▸ *When can I move?* → `05`
- ▸ *What happened to the last student?* → `06`

`05` **Plumber:** end of the week. pack light. leave the floorboard for whoever's next  
<sub>event `Story.MoveUp.Accepted`</sub>

`06` **Plumber:** he wasn't on time

**Plumber:** end of the week. pack light  
<sub>event `Story.MoveUp.Accepted`</sub>


### End_MoveUp_DoreenWarm

*v6 · paper note · on `Story.MoveUp.Accepted` · only if `Story.Doreen.Friendly`*

**Doreen:** 4B. I saw the boxes. Sergeant will miss your door. I'll miss knowing where you are. Be careful out there, dear. The man in 3C says goodbye. I don't trust it. - D.


### End_MoveUp_DoreenCold

*v6 · paper note · on `Story.MoveUp.Accepted` · only if `Story.Doreen.Cold`*

**Doreen:** 4B. Moving out? Good. I've written down your forwarding address. I write down everything. - D.


### End_MoveUp_Pruitt

*v6 · at the door · on `Story.MoveUp.Accepted`*

> *Last visit. Pruitt holds out his hand for the keys. Lawsuit sits on his foot.*

**Mr. Pruitt:** 4B. Keys.

**Mr. Pruitt:** You paid every week. In cash. You never once asked me to fix anything.

**Mr. Pruitt:** You were the worst kind of tenant. The kind I'll actually miss.

**Mr. Pruitt:** Lawsuit says goodbye. He doesn't. He's a dog. But he would.


### End_MoveUp_Mom

*v6 · voicemail · on `Story.MoveUp.Accepted`*

> *Ash mails Mom an envelope as part of the ending. There's no send-money system in the demo.*

**Mom:** Baby, there was an envelope in the mail. With cash in it. A lot of cash. And a sticky note that says "for the shoulder."

**Mom:** I'm going to say thank you. And I'm going to say I love you.

**Mom:** And on Sunday, I'm going to ask you where it came from. So think about what you'll say.


### End_MoveUp_Tease

*v6 · phone text · on `Story.MoveUp.Accepted`*

> *The closing scene (idea #278). Ash at the window with the last box. Sirens far off; the neighborhood lights up block by block. Then one last text from a number with no name.*

**Unknown number:** heard 4B is moving to Calder Street

**Unknown number:** Calder is ours. see you soon


### End_MoveUp_Card

*v6 · end card · on `Story.MoveUp.Accepted`*

> *End card, shown after the tease. The last line is the wishlist prompt (idea #306).*

**:** MOVED UP

**:** You paid every rent, cleared your debt and kept the door on the chain.

**:** Calder Street has two rooms, a basement and someone who already knows your name.

**:** Suspected of everything. Convicted of nothing.

**:** Wishlist Felonious Activity on Steam to see what's on Calder Street.


### End_Evicted_Notice

*v6 · paper note · on `Demo.Ending.Evicted`*

> *Plays when rent is still unpaid after the grace day. A sheet is taped to the outside of the door. Pruitt doesn't knock anymore.*

**Mr. Pruitt:** NOTICE TO PAY OR QUIT. UNIT 4B. RENT OWED: {RentOwed}. PAY IN FULL OR VACATE BY {EvictionDeadline}. I DON'T LIKE THIS PART EITHER. -MGMT


### End_Evicted_Door

*v6 · at the door · on `Demo.Ending.Evicted`*

> *Deadline day. Two flat knocks, the last ones.*

**Mr. Pruitt:** 4B. I'm not here for rent. I'm here for keys.

**Mr. Pruitt:** Take what you can carry. What you can't carry, I call abandoned. I don't look at abandoned things. I throw them out.

**Mr. Pruitt:** For what it's worth, you lasted longer than the last one.

- ▸ *Where did the last one go?* → `04`
- ▸ *(Hand over the keys)* → `05`

`04` **Mr. Pruitt:** Same place everybody goes. Somewhere cheaper.

`05` **Mr. Pruitt:** Lawsuit, say goodbye. He won't. He's a dog.  
<sub>event `Story.Evicted.KeysReturned`</sub>


### End_Evicted_PlumberOwed

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Debt.Unpaid`*

**Plumber:** heard about the apartment

**Plumber:** that's rough. genuinely

**Plumber:** you still owe me {Debt}. that part isn't rough. that part is math


### End_Evicted_PlumberPaid

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Debt.Paid`*

**Plumber:** heard about the apartment

**Plumber:** you paid me, though. that's more than most. land somewhere and call me. class isn't over


### End_Evicted_Mom

*v6 · voicemail · on `Story.Evicted.KeysReturned`*

**Mom:** Hi baby. Mr. Pruitt called the number on your rental application. I'm still on your rental application.

**Mom:** I'm not mad. I'm a lot of things right now, but I'm not mad.

**Mom:** The couch pulls out. It doesn't pull out well, but it pulls out. Come home.


### End_Evicted_Floorboard

*v6 · paper note · on `Story.Evicted.KeysReturned`*

> *Before leaving, Ash kneels by the loose floorboard. If R.'s note was found, it's still there, and Ash adds a line under it. If not, Ash leaves this on its own for whoever's next.*

**Ash:** Rent comes first. Every week. - 4B


### End_Evicted_Card

*v6 · end card · on `Story.Evicted.KeysReturned`*

**:** EVICTED

**:** You lasted {DaysSurvived} days at the Halcyon.

**:** Rent was due every {RentDay}. It didn't care what kind of week you had.

**:** Suspected of everything. Convicted of nothing. Evicted, though.

**:** Try again?


### End_Caught_Card

*v2 · end card · on `Demo.Ending.Caught`*

**:** CAUGHT

**:** A first offense and a small amount. A court date, a fine, and a record that follows you to every job application.

> *Then, for each of the top three causes in the heat breakdown (TopCauses), its GaveAway line from DT\_Barks and the share of the heat it made. This is version 2's goal: a player who gets caught can say what gave them away.*

**:** What gave you away, biggest first:

**:** In the full game, getting caught opens a new chapter. In this demo, it's a restart.

**:** Try again?


## Single lines

Lines the game picks from when a situation comes up, such as an order text or a light bag. When a situation has several lines, the game picks one at random.

### Lenny

**FirstOrder** · phone text · v1

- Hello this is Lenny. A man at the bus stop gave me your number. He said you're the new guy. Or gal. Or whoever. He did not specify. One bag around {Time}? - Lenny

**Order** · phone text · v1

- Good evening. {Amount} of the {ProductName} please, around {Time}. Same knock. I've been practicing the knock - Lenny
- Is the store open. I know it's not a store. Is it open. {Amount}, {Time} - Lenny
- Rough day. Rough back. Rough everything. {Amount} of {ProductName} around {Time} please - Lenny
- Hello it's Lenny. I'm texting from the bathtub. That's not important. {Amount}, {Time} - Lenny

**Order** · voicemail · v3

- Hello, this is a voicemail. From Lenny. You know that, it says Lenny. Texting hurts my thumbs. {Amount} of the {ProductName}, around {Time}. Okay. This is Lenny. Goodbye. ...How do I stop this.

**Declined** · phone text · v1  
*Turned-down replies for the dry spell between the stash jar running out and the first harvest, so one line doesn't repeat (docs/proposals/opening-days.md).*

- That's all right. I'll survive. Probably. LOL - Lenny
- Understood. I will wait by the phone. Not literally. My back won't let me - Lenny
- No problem at all. Tell the plant I said hello. LOL - Lenny

**DoorHello** · at the door · v1

- Knock knock. Knock. It's Lenny. Obviously.
- It's Lenny. I'd wave but you can't see me. I'm waving.

**Haggle** · at the door · v1

- Would you take {OfferPrice}? I found a coupon. It's for soup, but it's the spirit of the thing.
- {OfferPrice}? For a loyal customer? For a man with one working knee?

**MetInMiddle** · at the door · v1

- {MiddlePrice}. You're a saint. A criminal saint. They have those.

**HeldPays** · at the door · v1

- Worth a shot. Here you go. Pleasure doing crimes with you.

**HeldLeaves** · at the door · v1

- Then I'm afraid I'm going to go sit in my car and think about my choices. Goodnight.

**TooExpensive** · at the door · v1

- {Price}? I could buy a used tire for that. Not a good one. But still.

**Thanks** · at the door · v1

- Thank you. You're the most dependable person in my life. That's not a compliment to my life.
- Pleasure as always. Same knock next time.

**LightBag** · at the door · v1

- Small question. This bag feels light. Either that or my hands are getting stronger.

**HeavyBag** · phone text · v1

- The bag was generous. I noticed. I'm telling everyone at the bus stop - Lenny

**NoAnswer** · phone text · v1  
*Sent when a regular gives up knocking because nobody opened the door, so a missed knock is never silent.*

- I knocked. Then I did the knock. Nothing. I'll try another day - Lenny

**Waiting** · phone text · v3

- I'm outside. It's cold. I'm not complaining. I'm describing - Lenny

**GaveUp** · phone text · v3

- I waited. Then I went home. Then I watched a show about people who wait - Lenny

**LowQuality** · phone text · v4

- The {ProductName} was weak. Like decaf. I respect the effort - Lenny

**AsksCredit** · phone text · v3

- Could you put this one on the book? The 1st is coming. It always comes - Lenny
- I'm a little short. Only on money. Otherwise I'm average height - Lenny

**CreditRefused** · phone text · v3

- Understood. I'll find a way. I'm resourceful. I once fixed a bus with a shoelace - Lenny

**OrderAfterLightBag** · phone text · v3

- Hello it's Lenny. {Amount} around {Time}. I weighed the last one. I'm not saying anything. I'm saying I weighed it - Lenny

**OrderAfterLate** · phone text · v3

- {Amount} around {Time} please. I'll bring a folding chair this time. For the hallway. In case - Lenny

**OrderAfterCredit** · phone text · v3

- {Amount} around {Time}? I'm bringing what I owe you too. I counted it twice. Then once more for luck - Lenny

**OrderAfterGoodBag** · phone text · v3

- Hello it's Lenny. The last one was very good. I told my plant about it. I don't have a plant. {Amount} around {Time}? - Lenny

**OrderAfterPriceRise** · phone text · v3

- {Amount} around {Time} please. I see the price went up. Everything goes up. Except me, in the mornings - Lenny

**DoorAfterLightBag** · at the door · v3

- It's Lenny. I brought my own scale. That's a joke. It's in my pocket. That part isn't a joke.

**DoorAfterLate** · at the door · v3

- It's Lenny. Last time I stood out here a long while. I learned a lot about your hallway.

**DoorAfterCredit** · at the door · v3

- It's Lenny. I've got what I owe you. It's mostly fives. I've been saving fives.

**DoorAfterGoodBag** · at the door · v3

- It's Lenny. The last bag was so good I wrote you a review. In my head. Five stars.

**Tip** · at the door · v3

- Keep the change. I don't know how much change there is. Keep it anyway.

### Kai

**FirstOrder** · phone text · v1

- yo it's kai. word is you got something now?? we got laid off by the same robot so i get first dibs. one bag, {Time}?

**Order** · phone text · v1

- yo u open? need {Amount}. maybe more. no. {Amount}. {Time}
- {ProductName} restock? asking for me. {Time}
- {Amount} pls. i'll be there at {Time}. or a little after. i'll be there
- big day today. jk nothing happened. {Amount}, {Time}

**Declined** · phone text · v1

- all good. tomorrow tho?
- dry?? its ok. text me the SECOND
- no stress. im telling ppl ur worth the wait

**DoorHello** · at the door · v1

- it's kai. the chain thing still gets me. so professional
- open up it's me. there's a cat in your hallway staring at me like i owe it money

**Haggle** · at the door · v1

- {OfferPrice}? family discount. we're basically family. we got fired by the same robot

**MetInMiddle** · at the door · v1

- {MiddlePrice}. deal. this is how business works right? i've seen movies

**HeldPays** · at the door · v1

- ok ok. full price. for the robot survivors fund

**HeldLeaves** · at the door · v1

- nah i'm good. love u tho. text me when ur feeling generous

**TooExpensive** · at the door · v1

- {Price}?? i got laid off. YOU got laid off. we were there

**Thanks** · at the door · v1

- ur the goat. not a real goat. that would be weird
- love u. not in a weird way. in a customer way

**LightBag** · at the door · v1

- uh this feels light? not accusing. just vibes. light vibes

**HeavyBag** · phone text · v1

- yo u put extra in that?? ur too good to me

**NoAnswer** · phone text · v1

- yo i was at ur door. knocked like a hundred times. text me when ur alive

**Waiting** · phone text · v3

- yo i'm outside. ur hallway is spooky

**GaveUp** · phone text · v3

- waited like 20 min. u good? text me

**LowQuality** · phone text · v4

- ngl this batch is mid. still love u

**Referral** · phone text · v3

- told my cousin about u. he's 30 and has a job. he's legit. ish
- my roommate's girlfriend wants ur number. she's a dental hygienist. she's so normal it's scary

**AsksCredit** · phone text · v3

- {Amount} {Time}? can u spot me til payday. i'm good for it. i'm good for most things

**CreditRefused** · phone text · v3

- fair. the robot took my job and now this. jk. all good

**OrderAfterLightBag** · phone text · v3

- {Amount} {Time}? full weight this time pls. i weighed the last one on my kitchen scale. it's a food scale but still

**OrderAfterLate** · phone text · v3

- {Amount} at {Time}. and actually open the door this time lol. ur hallway cat judged me

**OrderAfterCredit** · phone text · v3

- {Amount} {Time}? got ur money from last time too. told u i'm good for it

**OrderAfterGoodBag** · phone text · v3

- last one was crazy good. {Amount} {Time}? the exact same thing pls

**OrderAfterPriceRise** · phone text · v3

- {Amount} {Time}. saw the price went up. inflation got u too huh

**DoorAfterLightBag** · at the door · v3

- it's kai. not saying anything about last time. ok i'm saying a little

**DoorAfterLate** · at the door · v3

- it's kai. i timed u last time. not mad. i just know the number

**DoorAfterCredit** · at the door · v3

- it's kai. brought what i owe u. we're square after this. square-ish

**DoorAfterGoodBag** · at the door · v3

- it's kai. been thinking about the last bag all week. that's normal right

**Tip** · at the door · v3

- keep a little extra. for the robot survivors fund

### Nadia

**FirstOrder** · phone text · v1

- Hello. Kai gave me this number. I'm Nadia. I'll be brief. One bag at {Time}. I'll be on time, and I'd appreciate the same.

**Order** · phone text · v1

- {Amount}. {Time}. Thank you.
- Same as last time, at {Time}. Please be the same person you were last time.
- It's been a long week. Don't respond to that. {Amount}, {Time}.

**Declined** · phone text · v1

- Understood. I'll note it.
- That's fine. I'd rather hear no than get a light bag.
- Noted. I'll ask again in a day or two. Please don't make me ask three times.

**DoorHello** · at the door · v1

- Nadia. On time.
- It's me. I'd like to be gone in under a minute.

**Haggle** · at the door · v1

- I'll pay {OfferPrice}. That's not an opening bid. It's my number.

**MetInMiddle** · at the door · v1

- {MiddlePrice}. Fine. I'll remember that you're flexible. That's a compliment and a warning.

**HeldPays** · at the door · v1

- Fine. You're consistent. I'll pay for consistent.

**HeldLeaves** · at the door · v1

- Then we're done for today. I don't negotiate twice.

**TooExpensive** · at the door · v1

- No. That isn't a price, that's a test. I don't take tests anymore.

**Thanks** · at the door · v1

- Correct weight. Thank you. You'd be surprised how rare that is.
- Good. See you next week. Probably.

**LightBag** · phone text · v1

- This is {Weight}. I paid for {BagWeight}. I'm not angry. I'm documenting.

**HeavyBag** · phone text · v1

- This was heavy. I'm not complaining. I am noticing.

**NoAnswer** · phone text · v1

- I was at your door at {Time}. You weren't. Noted.

**Waiting** · phone text · v3

- It's {Time}. The window is closing. I'm leaving in two minutes.

**GaveUp** · phone text · v3

- Window missed. I've adjusted my expectations. Please adjust your schedule.

**LowQuality** · phone text · v4

- This was cut too early or too late. Either way, it wasn't cut right.

**Smell** · at the door · v2

- Your hallway smells like your apartment. That's a problem for both of us.
- I could smell your door from the stairwell. Fix that before I come back.

**Looks** · phone text · v4

- It looked like it was packed in a hurry. Presentation is how I know you're careful.

**Referral** · phone text · v3

- A friend would like your number. Wren. She tends bar, so she keeps late hours. She's discreet, or I wouldn't have asked.

**OrderAfterLightBag** · phone text · v3

- {Amount}. {Time}. The last one was light. I'll be weighing this one.

**OrderAfterLate** · phone text · v3

- {Amount}. {Time}. Last time I waited. Please don't make it a pattern.

**OrderAfterGoodBag** · phone text · v3

- {Amount}. {Time}. Last time was good. I'd like exactly that again.

**OrderAfterPriceRise** · phone text · v3

- {Amount}. {Time}. Your price went up. I noticed. I'm still texting, for now.

**DoorAfterLightBag** · at the door · v3

- Nadia. I'll be checking the weight before I go.

**DoorAfterLate** · at the door · v3

- Nadia. On time. Again. One of us is.

**DoorAfterGoodBag** · at the door · v3

- Nadia. Last time was good. I'm hoping that wasn't an accident.

**Tip** · at the door · v3

- There's a little extra in there. For consistency. Don't spend it on being late.

### Wren

**Order** · phone text · v3

- Hi, it's Wren. Nadia's friend. She said text first, knock once, don't chat. One bag after my shift, around {Time}?

**DoorHello** · at the door · v3

- Hi. Nadia's friend. I'm told I'm supposed to say nothing else.

**Thanks** · at the door · v3

- Thank you. She was right about you. She's always right. It's exhausting.

### Mitch

**Order** · phone text · v2  
*The undercover buyer's tells (idea #34), kept at news level: too eager, too curious about quantity, wants inside, won't haggle.*

- hey!! friend of a friend. how much for a bunch? like a real amount. price is no problem
- you the one with {ProductName}? i'll take whatever you got. all of it. i'm a big fan of whatever you got

**DoorHello** · at the door · v2

- Hey! Can I come in? It's kind of exposed out here.
- Love the setup. Well, the door. Love the door. Can I see the rest?
- Mitch. I manage a warehouse. Shipping, receiving, boxes. Which one? Oh, you know. The big one.

**Probing** · at the door · v2

- So is this all yours, or are you working for somebody? Just curious who to thank.
- How much do you move, like weekly? I might want to buy in bulk. Regularly. For a long time.

**Thanks** · at the door · v2

- Wow, no haggling, I'll just pay full price. Keep the change. Here's a little extra too.

### Deputy Coombs

**CallAbout_SaleAtDoor** · at the door · v2  
*What the call was about. When the door opens on a knock, Coombs says the line for the biggest cause of heat right now (the first of TopCauses), so the player hears what gave them away before it's too late. One per row of DT\_HeatEvents.*

- Evening. We've had calls about a lot of short visits to this unit.

**CallAbout_VisitorAtNight** · at the door · v2

- Evening. Your neighbors say your door gets knocks at all hours.

**CallAbout_ExtraVisitor** · at the door · v2

- Evening. We had a call about foot traffic. A lot of foot traffic, for one studio.

**CallAbout_NewFaceAtDoor** · at the door · v2

- Evening. A neighbor says there's a new face at your door every other day.

**CallAbout_SmellLeak** · at the door · v2

- Evening. We had a call about an odor on this floor.

**CallAbout_LightLeakHour** · at the door · v2

- Evening. One of our cars keeps seeing a bright light in your window. Every night, same window.

**CallAbout_NoiseHour** · at the door · v2

- Evening. Noise complaint. Something running all night, right through the wall.

**CallAbout_PowerBillSpike** · at the door · v2

- Evening. Somebody's been very interested in this unit's electric bill.

**CallAbout_GrowWasteInTrash** · at the door · v2

- Evening. Somebody found plant waste in the building's bin and wanted us to know.

**CallAbout_DeliverySeesGrow** · at the door · v4

- Evening. A delivery driver mentioned something about this unit.

**CallAbout_LandlordSmellsGrow** · at the door · v2

- Evening. The building's management has some concerns about this unit.

**CallAbout_RepairmanSeesGrow** · at the door · v2

- Evening. A repairman who worked on this floor had a few things to say about your closet.

**CallAbout_CustomerInTrouble** · at the door · v3

- Evening. We've been talking to someone who says they get what they need at this door.

**CallAbout_UndercoverSale** · at the door · v2

- Evening. We've had some reports about this unit. Let's leave it at that.

**CallAbout_LoudWork** · at the door · v2

- Evening. Your neighbors heard a lot of banging and cracking from this unit.

**CallAbout_SmokeAlarm** · at the door · v5

- Evening. We had a call about a smoke alarm up here. Everything all right?

**KnockAgain** · at the door · v2  
*Second and later knocks, through the door. The hide timer starts on the knock, and the door's own buttons stay quiet or open on the chain.*

- Sheriff's office again, 4B. Same building, same door. Can you open up, please?
- Corvale County Sheriff's Office. Me again. Door, please.

**IgnoredAgain** · at the door · v2  
*A later knock that nobody answers. Another card goes under the door.*

- Another card, then. I've got a whole box of them, 4B.

**CleanAgain** · at the door · v2  
*After the CallAbout line, when a later knock finds nothing in sight.*

- Still nothing in there. You run a very tidy nothing.
- Same nothing as last time. I'll be back to check on it.

### Mr. Pruitt

**RentReminder** · phone text · v1  
*The day before rent (version 1). Pruitt is only MGMT on the phone until he knocks in version 2.*

- RENT IS DUE TOMORROW. {Rent}. CASH. -MGMT
- TOMORROW IS {RentDay}. YOU KNOW WHAT THAT MEANS. -MGMT
- RENT. TOMORROW. -MGMT

**RentTaken** · phone text · v1

- RECEIVED. SEE YOU NEXT {RentDay}. -MGMT
- RENT RECEIVED. DON'T GET USED TO ME BEING NICE. -MGMT

**RentPaid** · at the door · v2

- Counted twice. See you next week.
- Good. Lawsuit approves.
- Cash. On time. Don't change.

**RentShort** · at the door · v2

- Short again. The tape's in my pocket, 4B.
- That's not rent. That's a deposit on rent.

**Smell** · at the door · v2

- Smells like a farm up here. I'm not asking. I'm noticing.

### Doreen

**Comment_SaleAtDoor** · at the door · v2  
*The neighbor's comment (#165), the Noticed level's response. The situation is Comment\_ plus the DT\_HeatEvents row of the biggest cause a neighbor noticed. Door lines when Story.Doreen.Friendly is set (she knocks to chat), Note lines otherwise (slid under the door). The story check fails if a cause a neighbor notices is missing either one.*

- Hello, dear. Your visitors never stay long, do they? In and out like the mail. People on this floor talk about that kind of thing. Not me. Other people.

**Comment_VisitorAtNight** · at the door · v2

- Hello, dear. Somebody knocked on your door at {Time}. Sergeant didn't care for it. Late knocks carry in this building.

**Comment_ExtraVisitor** · at the door · v2

- Busy day, dear? I stopped counting at {VisitorsToday}. I stopped because I'm polite. The others on this floor aren't.

**Comment_NewFaceAtDoor** · at the door · v2

- Hello, dear. A new friend today? Lovely. New faces are lovely. They're also what people remember.

**Comment_SmellLeak** · at the door · v2

- Hello, dear. I'll be quick. The hallway smells like your apartment. I like you, so I'm telling you before anyone else does.

**Comment_NoiseHour** · at the door · v2

- Hello, dear. Your fan hums through my wall all night. I don't mind. Sergeant minds. Sergeant has opinions about walls.

**Comment_GrowWasteInTrash** · at the door · v2

- Hello, dear. Somebody put plant clippings in the bin. I moved them under the newspapers. I'm not saying it was you. I'm saying they're under the newspapers now.

**Comment_LoudWork** · at the door · v2

- Hello, dear. Was that a floorboard? It sounded like the building was arguing with you. Everyone on this floor heard who won.

**Comment_SmokeAlarm** · at the door · v5

- Hello, dear. I heard your smoke alarm. I'm not here about the smoke. I'm here because I've never once seen you eat.

**Comment_SaleAtDoor** · paper note · v2

- 4B. Your visitors never stay long. In and out, like the mail. I would know. I was the mail. - D.

**Comment_VisitorAtNight** · paper note · v2

- 4B. Someone knocked on your door at {Time}. Sergeant woke up. Then I woke up. Then I stayed up. - D.

**Comment_NewFaceAtDoor** · paper note · v2

- 4B. A new face at your door today. I didn't recognize them. I recognize everyone. - D.

**Comment_GrowWasteInTrash** · paper note · v2

- 4B. Someone put plant clippings in the bin. Sergeant found them. I'm not saying it was you. Sergeant is. - D.

**Comment_LoudWork** · paper note · v2

- 4B. Something in your apartment went CRACK this afternoon. Sergeant is still under the bed. - D.

**Comment_SmokeAlarm** · paper note · v5

- 4B. Your smoke alarm went off at {Time}. I banged on the wall. You may have heard. The whole floor did. - D.

**Comment_ExtraVisitor** · paper note · v2

- 4B. Your door gets more knocks than mine got all of last year. - D.

**Comment_SmellLeak** · paper note · v2

- 4B. Sergeant sat by your door for an hour today, sniffing. He's never done that. - D.

**Comment_NoiseHour** · paper note · v2

- 4B. Your fan hums all night. It's a lovely hum. It's also through my wall. - D.

**PatrolSeen** · paper note · v2  
*Friendly Doreen's tip on later patrols, slid under the door (Doreen\_Lookout covers the first). Only when Story.Doreen.Friendly is set.*

- 4B. The police car went by again. Slowly. The same one as before, I think. Sergeant and I are keeping an eye out. - D.
- 4B. A patrol car sat on the corner for twenty minutes this afternoon. I made tea and watched it. It didn't make tea. - D.

### Plumber

**Checkin** · phone text · v3

- how's the plant. don't send pictures. never send pictures
- you eating? not my business. you're my business
- slow day? slow days are how you know nobody's looking

**Buyback** · phone text · v4

- harvest's in? i'll take it all for {BuybackPrice}. less money, no knocking. offer stands till sundown

**DebtReminder** · phone text · v4

- {Debt} by day {DebtDueDay}. i'm not reminding you. i'm just saying numbers
- tuition. {DaysLeft} days

**DebtLate** · phone text · v4

- you're late, student. late is a habit. don't start habits

### Mom

**Missed** · voicemail · v5

- Hi, it's me again. Not calling about anything. Just calling. Call me back.
- It's Mom. I made too much soup. That's the whole message. Love you.

### Ash

**Inspect_Mirror** · looking at something · v5

- Eighteen. Looks twenty-five. Rent will do that.
- You look like someone with a plan. Nice try, face.

**Inspect_Window** · looking at something · v5

- Corvale. Four floors down, everybody's busy not looking at each other.
- Nobody's out there. Or everybody is. Hard to tell from up here.

**Inspect_Mattress** · looking at something · v5

- It came with the apartment. So did the stain. Don't think about the stain.

**Inspect_CashJar** · looking at something · v5

- A pickle jar full of money. Less dignified than a bank. Asks fewer questions.

**Inspect_CashJarEmpty** · looking at something · v5

- It's empty. It's just a jar.

**Inspect_StashJar** · looking at something · v1  
*Looking at the stash jar on the closet shelf. It holds FrontedProductGrams of ready buds (8 g in version one, free), and its name fills {ProductName} until the player names their own harvest. Nobody says who Plumber is until version 3.*

- A little jar with masking tape on the lid. In marker: PLUMBER'S CHOICE. Whoever Plumber is, they left you a head start.

**Inspect_Closet** · looking at something · v5

- The last tenant left an eviction notice taped inside the door. Nice touch.

**Inspect_EvictionNotice** · looking at something · v5

- NOTICE TO PAY OR QUIT. Unit 4B. Someone wrote "TELL PLUMBER" across the bottom in pen, then crossed it out.

**Inspect_Clock** · looking at something · v5

- It runs four minutes fast. Rent day still shows up on time.

**Inspect_Calendar** · looking at something · v5

- Every {RentDay} is circled in red. Somebody else circled them first.

**Inspect_Radio** · looking at something · v5

- It gets two stations. One is news. The other is also news, but angrier.

**Inspect_HotPlate** · looking at something · v5

- NO HOT PLATES. THE HOT PLATE IS FINE.

**Inspect_Plant** · looking at something · v5

- It's growing. Faster than your savings.

**Inspect_PlantSick** · looking at something · v5

- It looks how you feel.

**Inspect_Peephole** · looking at something · v5

- A fish-eye view of a hallway that has seen things.

**Inspect_Floorboard** · looking at something · v5

- This board creaks differently from the others.

**Inspect_Scale** · looking at something · v5

- Accurate to a tenth of a gram. Nadia's is probably accurate to a hundredth.

**Inspect_Ledger** · looking at something · v5

- Who owes what. Useful. Also exactly the kind of notebook that ends up in a courtroom.

**PatrolOutside** · a thought, shown as a subtitle · v2

- That car is going very slowly.
- Don't look at the car. Looking is suspicious. Is not looking suspicious?
- Same car as last time? It's always the same car. Every car is the same car.

**Hiding** · a thought, shown as a subtitle · v2  
*Shown while the thirty-second hide timer runs after a knock (#273).*

- Lamp off. Closet shut. Breathe.
- Thirty seconds. Make this place boring.
- Where does a plant go? Where does a plant go?

**KnockUnknown** · a thought, shown as a subtitle · v2

- Nobody's supposed to come today.

### 

**Goal** · goal list · v3  
*The short goal list (idea #220). One line per goal, shown in order.*

- Open the closet
- Plant the seed
- Turn on the lamp
- Water the plant
- Sleep to let it grow
- Harvest when it's ready
- Weigh and bag it
- Name your product
- Make your first sale
- Pay {Rent} rent by {RentDay}

**GoalDebt** · goal list · v4

- Pay Plumber {Debt} by day {DebtDueDay}

**NamePrompt** · on-screen prompt · v1

- Name your product. It goes on every bag, and customers will ask for it by name.

**NameRefused** · on-screen prompt · v1

- That name belongs to somebody else. Pick one that's yours.

**EvictedPlain** · end card · v1  
*Version 1's plain eviction screen. Version 6 replaces it with the full evicted ending.*

- EVICTED. Rent was due and the jar came up short. The Halcyon already has a new tenant.

**GaveAway_SaleAtDoor** · end card · v2  
*The caught ending's list of what gave you away: the line for each of the top three causes of heat, biggest first. One per row of DT\_HeatEvents; the story check fails if one is missing.*

- The door. Every sale was quick. All of them together made a pattern, and patterns get noticed.

**GaveAway_VisitorAtNight** · end card · v2

- Late knocks. After ten, every knock on your door woke somebody up.

**GaveAway_ExtraVisitor** · end card · v2

- Too many visitors. One studio, one tenant, and a line of people who never stayed.

**GaveAway_NewFaceAtDoor** · end card · v2

- New faces. Every new buyer was one more stranger in the hallway for the neighbors to remember.

**GaveAway_SmellLeak** · end card · v2

- The smell. You got used to it. The hallway never did.

**GaveAway_LightLeakHour** · end card · v2

- The window. Every night the grow lit it up, and patrol cars drive past windows for a living.

**GaveAway_NoiseHour** · end card · v2

- The noise. Something hummed all night through a very thin wall.

**GaveAway_PowerBillSpike** · end card · v2

- The electric bill. A studio doesn't use that much power unless something in it is growing.

**GaveAway_GrowWasteInTrash** · end card · v2

- The trash. Plant clippings in a shared bin, where anyone can look.

**GaveAway_DeliverySeesGrow** · end card · v4

- The delivery. The driver saw more than a doorway.

**GaveAway_LandlordSmellsGrow** · end card · v2

- Mr. Pruitt. He didn't want to know. He found out anyway, and landlords keep records.

**GaveAway_RepairmanSeesGrow** · end card · v2

- Sal. He saw the closet, and he fixes pipes for a lot of landlords.

**GaveAway_CustomerInTrouble** · end card · v3

- One of your regulars. Their life came apart where people could see it, and somebody asked where they'd been going.

**GaveAway_UndercoverSale** · end card · v2

- Mitch. He never haggled, never checked a bag, and wanted to come in. He didn't manage a warehouse.

**GaveAway_LoudWork** · end card · v2

- The racket. A cracking floorboard and a lot of banging, through walls that carry everything.

**GaveAway_SmokeAlarm** · end card · v5

- The smoke alarm. A burnt dinner brings the whole floor into the hallway, and everyone looks at your door.

**Summary_FirstDay** · end-of-day summary · v1

- Day one. You own a plant, a lamp and a small amount of hope.

**Summary_GoodDay** · end-of-day summary · v1

- Good day. The cash jar is heavier and the hallway is quieter than you deserve.
- Money in. Nothing went wrong. Enjoy it while it lasts.

**Summary_NoSales** · end-of-day summary · v1

- No sales. The plant grew. The rent didn't care.

**Summary_HeatRose** · end-of-day summary · v2  
*When heat climbed to a higher level during the day. The summary also lists the day's biggest causes by their DisplayName in DT\_HeatEvents.*

- You made money. You also made an impression. Neighbors remember impressions.

**Summary_HeatFell** · end-of-day summary · v2  
*When heat dropped to a lower level during the day.*

- Quiet day. The building is forgetting you, a little at a time.

**Summary_Shorted** · end-of-day summary · v1

- You shorted a customer. They'll be back once, to tell you about it.

**Summary_PatrolSlowsDown** · end-of-day summary · v2  
*Close calls on the day's summary (#230): one line for each heat response today, Summary\_ plus its ResponseEvent in DT\_HeatLevels. The story check fails if a response has none.*

- A patrol car slowed down. Your heart didn't.
- A patrol car took the long way past your building. It was not lost.

**Summary_NeighborComment** · end-of-day summary · v2

- Doreen had a word. Doreen always has a word. Today the word was about you.

**Summary_InspectionNotice** · end-of-day summary · v2

- An inspection notice went up, and so did a flyer with a phone number on it. You have until {InspectionDay} to be boring.

**Summary_PoliceKnock** · end-of-day summary · v2

- A deputy knocked. You're still here. Today that counts as a good day.

**Summary_RentTomorrow** · end-of-day summary · v1

- Rent is due tomorrow. The cash jar knows. The cash jar is worried.

**Summary_RentPaid** · end-of-day summary · v1

- Rent paid. One more week at the Halcyon. Congratulations?

**Summary_RentLate** · end-of-day summary · v2

- You're behind on rent. Mr. Pruitt owns tape.

**Summary_PlantDied** · end-of-day summary · v1

- The plant died. You had one job, and it was mostly watering.

**Summary_NothingPlanted** · end-of-day summary · v1  
*The plant line of the day summary, beside the money line. Shown on day one when nothing is planted. See docs/first-ten-minutes.md.*

- Day one. You own a lamp, a pot and a packet of seeds that are still seeds.
- Another day, and the seeds are still in the packet. The rent isn't waiting for them.

**Summary_Thirsty** · end-of-day summary · v1  
*The pot ended the day below its comfort band.*

- The soil's gone pale and the leaves are hanging. Somebody's thirsty.

**Summary_Soggy** · end-of-day summary · v1  
*The roots stayed wetter than the comfort band (overwatering).*

- The pot stayed soaked all day and the leaves are hanging. That's drowning, not thirst.

**Summary_Burned** · end-of-day summary · v1  
*Tip burn rose today.*

- The top leaves are going crispy. The lamp's too close.

**Summary_Stretching** · end-of-day summary · v1  
*The plant is stretching with the lamp farther than its best distance.*

- Long, thin stems, reaching for a lamp that's too far away.

**Summary_PlantReady** · end-of-day summary · v1  
*The plant turned ripe today.*

- The plant looks finished. Tomorrow it's inventory.

**Summary_PassedOut** · end-of-day summary · v1  
*The day ended at PassOutHour because nobody went to bed.*

- You fell asleep on the floor. The mattress was right there.

## Words the game fills in

- **{Amount}** How much the customer wants, as a bag count or weight. *From: the order.*
- **{BagWeight}** What one bag should weigh. *From: DT_PackageSizes.*
- **{Bribe}** What Sal wants to forget the closet. *From: DT_GameRules.*
- **{BuybackPrice}** What Plumber pays for the whole harvest. *From: the harvest weight times ContactBuysPerGramUSD in DT_GameRules.*
- **{DaysLeft}** Days until the debt is due. *From: the debt.*
- **{DaysSurvived}** Days played before the ending. *From: the clock.*
- **{Debt}** What Ash owes Plumber for the front. *From: FrontedDebtUSD in DT_GameRules.*
- **{DebtDueDay}** The day the debt is due. *From: DT_GameRules.*
- **{DebtLate}** The debt plus the late charge. *From: DT_GameRules.*
- **{EvictionDeadline}** The day Ash has to be out. *From: DT_Bills.*
- **{GraceDay}** The last day late rent is accepted. *From: DT_Bills.*
- **{InspectionDay}** The day of the building inspection. *From: the event that announces it.*
- **{LateFee}** Pruitt's late fee. *From: DT_Bills.*
- **{MiddlePrice}** Halfway between the player's price and the customer's offer. *From: the haggle.*
- **{OfferPrice}** The customer's counter-offer. *From: the customer's row in DT_Customers.*
- **{PackageFee}** What Plumber pays for holding the box. *From: DT_GameRules.*
- **{PlayerName}** The player character's name: Ash unless the player picks another. *From: Character creation (stage 3); Ash until then.*
- **{PowerCharge}** What Pruitt adds to rent for the electric bill. *From: DT_Bills.*
- **{PowerIncrease}** How much the electric bill went up, as a percent. *From: DT_Bills.*
- **{Price}** The player's asking price for this order. *From: the price set on the phone.*
- **{PriceHigh}** The top of the usual street price for a bag. *From: DT_Customers.*
- **{PriceLow}** The bottom of the usual street price for a bag. *From: DT_Customers.*
- **{ProductName}** The name the player gave the product being sold. Product from the stash jar in the closet is always Plumber's Choice: version one's free 8 g, and Plumber's fronted ounce from version 4. *From: the naming box.*
- **{Rent}** Weekly rent. *From: Rent in DT_Bills.*
- **{RentDay}** The day of the week rent is due. *From: DT_Bills.*
- **{RentIncrease}** How much rent goes up after Pruitt sees something new. *From: DT_Bills.*
- **{RentOwed}** Rent owed at eviction, with fees. *From: the rent system.*
- **{Time}** A time of day, such as 8 p.m. *From: the order or event.*
- **{VisitorsToday}** How many people knocked today. *From: the heat system.*
- **{Weight}** What the bag actually weighed. *From: the scale.*
- **{WindowEnd}** End of the customer's meeting window. *From: the order (version 3).*
- **{WindowStart}** Start of the customer's meeting window. *From: the order (version 3).*
