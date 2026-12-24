# Felonious Activity: one-room demo script

*Made by `python3 Tools/story.py build` from the tables in [Data/Story](../../Data/Story/README.md). Don't edit this file: change the tables and run the build again.*

Every line of dialogue in the one-room demo. **v1** to **v6** say which version of the [demo plan](../demo/one-room-demo.md) first needs a scene or line. Words in braces, like {Rent}, are filled in by the game; the list is at the end.

| Version | Scene lines | Single lines |
| --- | --- | --- |
| v1 | 9 | 394 |
| v2 | 84 | 86 |
| v3 | 190 | 527 |
| v4 | 111 | 417 |
| v5 | 142 | 232 |
| v6 | 131 | 768 |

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

**Val**, 61 · v1 · `Val`  
Buys the bud nobody ordered, by weight, one price. Clears out rooms for a living and sells what she finds from a folding table on Sundays. Saved in the phone as **Val**.  
*Short, flat and practical, like somebody pricing a room. Names a price once. Sold as seen. Never asks why anyone is selling.*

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
Nadia's friend, a bartender. Nadia sends her once she trusts Ash. Works late, but knocks between 6 and 9 p.m., like the other regulars. Saved in the phone as **Wren**.  
*Polite and nervous. Follows Nadia's rules to the letter.*

**Mitch**, 38 · v2 · `Undercover`  
A buyer who isn't what he says. Says he manages a warehouse but can't say which one. His tells are the kind news reports describe: too eager, wants in, asks about amounts, never haggles. Saved in the phone as **Mitch**.  
*Over-friendly, overpays, asks one question too many.*

**Marjorie**, 61 · v3 · `LennysSister`  
Lenny's sister, texting from his phone. Saved in the phone as **Lenny**.  
*Calm, tired, direct. Asks instead of threatens.*

**The old job**, 40 · v3 · `OldJob`  
The automated phone line of the warehouse that laid off Ash and Kai. Only ever a voicemail, and the company is never named. The age is the recorded voice's. Saved in the phone as **Old Job**.  
*A cheerful recording with the wrong words dropped in, in capitals. Thinks everything is great.*

**Deputy Coombs**, 40 · v2 · `Deputy`  
Corvale County Sheriff's Office. Knocks when the heat is high enough.  
*Polite, procedural, unhurried. Never explains the law.*

**Ms. Varga**, 56 · v2 · `Inspector`  
The county building inspector. Comes once, with Mr. Pruitt, two days after the inspection notice.  
*Pleasant, thorough, unhurried. Says "mm-hm" and writes everything down. Has a very good nose and no interest in a chase.*

**Denise**, 57 · v4 · `GardenClerk`  
The clerk at Potter's Row Garden Supply, who sells the better gear and teaches growing over the phone. She taught Plumber once. In the demo she's only ever a voice in the phone. Saved in the phone as **Potter's Row**.  
*Full, warm, dry sentences, like somebody leaning on a counter. Calls every plant a tomato. Never asks what a lamp is for, and stops anyone who tries to tell her.*

**Emmett**, 34 · v4 · `DeliveryDriver`  
Brings the gear up four floors for Nowish, a delivery app that times him at every door and asks him about the address.  
*Out of breath, friendly, already leaving. Kind about what he sees, and still one point away from a free sandwich.*

**Nowish**, 30 · v4 · `DeliveryApp`  
The delivery app's automatic texts. Not a person: the age is the recorded voice's. Saved in the phone as **Nowish**.  
*Cheerful and automatic, with words dropped in by a machine in capitals. Thinks everything is good news.*

**Odile Penn**, 52 · v5 · `NewsCalm`  
Reads the news on the radio's first station.  
*A calm adult newsreader who has read worse. Short, level sentences. The joke is that there's no joke in the voice.*

**Buck Tarrant**, 47 · v5 · `NewsAngry`  
Reads the same news on the second station, and takes it personally.  
*The same stories as Odile Penn, taken personally. One or two words in capitals in every line.*

**R.**, 23 · v6 · `PreviousTenant`  
Lived in 4B before Ash. Appears only in a note under the loose floorboard.  
*Short, urgent, handwritten.*

**Unknown number**, 30 · v2 · `Unknown`  
The rival crew that wants the building and, later, Calder Street. Only ever a note or a number.  
*Neat block capitals on paper, lowercase in texts. Never gives a name.*

**** · v1 · `Narrator`  
Not a person: goals, prompts, the day's summary and end cards.  
*Deadpan and short. States the cost and lets it sit.*

**Opal**, 54 · v6 · `Opal`  
A regular who comes after the first fortnight. Bakes bread all night at Daybreak and has never seen her husband on a Tuesday. Kai carries her rolls. Saved in the phone as **Opal**.  
*Warm and bossy. Good morning at six in the evening. Tells you what to do, then asks if you've eaten. Calls everybody hon.*

**Dusty**, 36 · v6 · `Dusty`  
A regular who comes after the first fortnight. Used to be a roofer, came off a roof, and lives nowhere on paper. The first who looks like years of hard use, and never the joke. Saved in the phone as **Dusty**.  
*Hoarse, jittery and polite: stumbles, sniffs, then trails off. Small letters in texts. Calls Ash boss. Never asks for credit and never says where he sleeps.*

**Winslow**, 48 · v6 · `Winslow`  
A regular who comes after the first fortnight. Drives for Hearn & Pell, funeral directors, and is the one who comes in the night. Wren sends him. Saved in the phone as **Winslow**.  
*Hushed and complete, like a letter of condolence. No contractions. Never says dead or body. Doesn't know he's funny.*

**Midge**, 47 · v6 · `Midge`  
A regular who comes after the first fortnight. Ran the big wheel of Holloway's Traveling Fair for twenty-six seasons, until it left. Dusty sends her. Saved in the phone as **Midge**.  
*Three words, a breath, three more. Safety instructions. Calls everybody chief. Never says the fair left her.*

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

`03` **Plumber:** kevin is inventory, student. and it's already got a name. it's on the packet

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

**Plumber:** magnifier's in the drawer. orange hairs are just a hint. look at the tiny resin heads. clear is early. cloudy with a few gone amber, it's ready

**Plumber:** cut early and it's weak. wait too long and it's sleepy. customers notice both

**Plumber:** scissors are in the drawer too. snip it, don't rip it


### Tut_Dry

*v4 · phone text · on `Grow.Plant.Harvested` · only if `Feature.Drying`*

> *Only if drying ships in the first demo version. If it does, Tut\_Bag should start on Product.Dried instead.*

**Plumber:** hang it upside down, like a bat. it takes as long as it takes

**Plumber:** rush it and it tastes like a lawn. nobody pays for lawn


### Plumber_Jars

*v4 · phone text · on `Product.Dried`*

> *Curing (idea #17): the wait that turns a fair harvest into a good one.*

**Plumber:** when the little stems snap, it's dry. now put it in a jar and pretend you forgot about it

**Plumber:** open the lid once a day. if the buds feel damp again, leave it open a while. damp is how it starts going bad

- ▸ *Can't I sell it now?* → `03`
- ▸ *How long?* → `04`

`03` **Plumber:** you can. it's worth less now and more later. that's this whole class, by the way

→ `05`

`04` **Plumber:** till it smells like something you'd buy. then a little longer

`05` **Plumber:** rule 12. anybody can grow it. the money's in the waiting


### Plumber_Tent

*v4 · phone text · on `Gear.Installed.GrowTent_2x4`*

> *Room for more plants (idea #276).*

**Plumber:** a tent. look at you. that's not a closet anymore, that's a payroll

**Plumber:** the tent leaks light, though. you've got a window. so does everybody across the street. buy a curtain


### Plumber_Test

*v4 · phone text · on `Gear.Installed.Kit_pH`*

> *The pH kit (idea #290). He knows it works. He'd rather not say so.*

**Plumber:** she's got you testing the water now? i've got a faucet and a dream

**Plumber:** ...what color was it


### Plumber_SmellProof

*v4 · phone text · on `Gear.Installed.Bags_Mylar_50`*

> *Teaches the smell-proof bags (DT\_RecipeLearning, row Mylar\_Plumber). The first pack picked up. Both answers get the lesson.*

**Plumber:** Denise sold you the shiny bags. for the tomatoes

**Plumber:** they only work closed right. you're about to close them wrong

- ▸ *How do you close a bag wrong?* → `03`
- ▸ *Show me* → `04`

`03` **Plumber:** like a sandwich. everybody does the sandwich

`04` **Plumber:** close one. now smell it

- ▸ *I smell it* → `05`
- ▸ *Nothing* → `06`

`05` **Plumber:** then it's a sandwich. again. slower

> *The recipe is learned here.*

`06` **Plumber:** there. now it's a bag  
<sub>event `Contact.Plumber.SmellProofBags`</sub>

> *What somebody teaches you, they know about you.*

**Plumber:** so that's one more thing i know about you, student. i keep a list


### Denise_Offer

*v4 · phone text · on `Contact.GardenClerk.Met`*

> *The third gear order. In the demo an order counts as one of the visits DT\_Contacts asks for.*

**Denise:** That's enough boxes that I know your apartment number by heart. Regulars can ask me things.

**Denise:** I give a lesson over the phone, for {LessonPrice}. You hold it up to the leaf. I tell you what the leaf is saying.

- ▸ *(Pay {LessonPrice})* → `03`
- ▸ *Not right now* → `04`

> *The economy checks the cash and the skill gets the lesson (Hort\_Lesson in DT\_SkillXp).*

`03` **Denise:** Good. First thing. Stop looking at the leaves and look at the soil. The leaves are old news.  
<sub>event `Contact.GardenClerk.Lesson`</sub>

→ `05`

`04` **Denise:** Then water less until you can afford it. That part's free.

`05` **Denise:** Second thing. Most tomatoes in this city die of kindness. Put the watering can down.

**Denise:** Third thing. If a man with a toolbox says he taught himself, he didn't.

- ▸ *You know Plumber?* → `07`
- ▸ *Thank you, Denise* → `08`

`07` **Denise:** I know his real name. It suits him, which is why he won't tell you. He named a fern after me once. I only heard about it after the funeral.

`08` **Denise:** Water less. Call more.  
<sub>event `Story.Denise.Taught`</sub>


### Denise_Tomato

*v5 · phone text · day 8+ · on `Gear.Ordered` · only if `Story.Denise.Met`*

> *The first gear order from day 8 on. The cover story comes true.*

**Denise:** There's something extra in your box. It's a tomato plant. A real one.

**Denise:** Put it in the window, where people can see it. Then if anybody asks what you grow, you can say so with a straight face.

- ▸ *Thank you, Denise* → `03`
- ▸ *I thought I had tomatoes* → `04`

`03` **Denise:** It wants what the others want. Less of you.  
<sub>event `Room.Gift.Tomato`</sub>

`04` **Denise:** Of course you do. Now you have one more.  
<sub>event `Room.Gift.Tomato`</sub>


### Denise_Job

*v5 · phone text · day 7+ · on `Time.Evening` · only if `Story.Denise.Met`*

> *A legal part-time job (idea #108). The hours are the shift in the hours mechanic (M8).*

**Denise:** I need a pair of hands in the shop, ten to four. It's lifting soil and telling people their fern is dead.

**Denise:** It's the legal kind. It comes with a paycheck and an apron.

- ▸ *I'll take it* → `03`
- ▸ *What does it pay?* → `05`
- ▸ *I've sort of got a job* → `06`

`03` **Denise:** Good. Wear shoes you don't love.  
<sub>event `Job.Accepted`</sub>

**Denise:** I've put a name tag in the mail. I checked the spelling against your orders.  
<sub>event `Room.Gift.NameTag`</sub>

`05` **Denise:** Less than you're making now, and they take tax out of it. But you could tell your mother about it.

- ▸ *I'll take it* → `03`
- ▸ *Not right now* → `07`

`06` **Denise:** I know you do. This one has a name tag.

- ▸ *All right. I'll take it* → `03`
- ▸ *Not right now* → `07`

`07` **Denise:** Then it's on the shelf. It'll keep.  
<sub>event `Job.Declined`</sub>


### Plumber_Jealous

*v4 · phone text · on `Story.Denise.Taught`*

**Plumber:** she do the one about the leaves being old news? that's mine. i got it from her, but it's mine

- ▸ *She says hi* → `02`
- ▸ *What's your real name?* → `03`

`02` **Plumber:** no she doesn't. ...did she?

`03` **Plumber:** plumber


### Tut_Bag

*v3 · phone text · on `Order.Accepted`*

> *The first accepted order, so the scale lesson lands when there's a bag to make.*

**Plumber:** before they knock: the scale. a bag is {BagWeight}. a bag is always {BagWeight}

**Plumber:** rule 3. people weigh what they buy. some of them out loud

**Plumber:** short somebody and you save a little today and lose a customer forever. your call. it's always your call


### Tut_Harvested

*v3 · phone text · on `Grow.Plant.Harvested`*

**Plumber:** look at you. a farmer

> *A bought strain sells under its own name, which fills {ProductName}. No naming box: that waits for a cross the player bred.*

**Plumber:** weigh it. bag it. the strain's name goes on the label. nobody texts asking for "plant number one"  
<sub>event `Story.Tutorial.Harvested`</sub>


### Plumber_Strains

*v4 · phone text · on `Time.Morning` · only if `Story.Tutorial.Harvested`*

> *The morning after the first harvest: three starter strains (idea #288).*

**Plumber:** next one's your pick. northern lights, same as before. afghan kush. maui wowie

**Plumber:** afghan kush keeps to itself. maui wowie pays better, and they can smell it from the stairs

- ▸ *Which one sells best?* → `03`
- ▸ *Which one's safest?* → `04`

> *Kai likes the fruity one and Nadia the piney one (PreferredScent in DT\_Customers). Their RightScent lines say so.*

`03` **Plumber:** depends who's knocking. some of them like fruit. some of them like a forest. they'll tell you which. you just have to read your texts

→ `05`

`04` **Plumber:** none of them. afghan kush is the closest

`05` **Plumber:** rule 9. grow what the room can hide, not what the jar wants


### Plumber_Seeds

*v4 · phone text · on `Grow.Planted.Bagseed`*

> *The player planted the free seeds found in the ounce.*

**Plumber:** you planted the ones from the bottom of my jar? those aren't seeds. those are rumors

**Plumber:** half of them come out male. i'll explain when it comes up. it comes up


### Plumber_JarSeeds

*v4 · phone text*

> *The loose seeds (your-own-cross.md step P1); the Sandbox gives them for now.*

**Plumber:** found some seeds at the bottom of a jar. don't ask which jar

**Plumber:** threw in a couple of regular afghan too. half are male. that's biology, not me


### Plumber_Topping

*v4 · phone text · on `Grow.Plant.ReadyToTop`*

> *Topping (idea #291). Sent for strains that flower on a timer. An auto is too quick for it, so it never sends this.*

**Plumber:** it's tall enough now. if you want it wide, cut the top off

- ▸ *You want me to cut it?* → `02`
- ▸ *What if I don't?* → `03`

`02` **Plumber:** one snip, up top. it sulks for a bit and then it grows two tops, out of spite

→ `04`

`03` **Plumber:** then you get one big bud on a stick, and a lot of light on your floor. nobody buys floor

`04` **Plumber:** rule 10. if you're going to hurt it, hurt it early. once it's flowering, leave it alone


### Plumber_Male

*v4 · looking at something · on `Grow.Male.Seen`*

> *A male plant (idea #292), the first time one can be told apart.*

**Ash:** This one's different. Little sacs where the white hairs should be.

**Plumber:** that's a male. he won't make you anything. he'll just leave the others full of seeds

**Plumber:** rule 11. one of them has to go. you know which one

- ▸ *He's gone* → `04`
- ▸ *I could use free seeds* → `05`

`04` **Plumber:** good. don't say goodbye. it's a plant

`05` **Plumber:** sure. trade a harvest for a handful of maybe. some people do. some people also fish


### Tut_Bagged

*v3 · phone text · on `Product.Bagged`*

> *The first bag sealed from the player's own harvest.*

**Plumber:** {ProductName}. good name. not yours. breed your own someday and you get to pick  
<sub>event `Story.Tutorial.ReadyToSell`</sub>


### Tut_Named

*v4 · phone text · on `Product.Named`*

> *The player has named a cross they bred themselves.*

**Plumber:** {ProductName}. sure. i've heard worse. i've sold worse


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

> *The first time there's something to sell: the fronted ounce on day 1 if it's in the game, otherwise the first bag of their own harvest.*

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


### Plumber_Store

*v4 · phone text · on `Story.FirstSale.Done`*

> *The gear shop opens (idea #259). The first sale has just been made.*

**Plumber:** you've got money now. spend some on the plant before you spend it on yourself

**Plumber:** potter's row, garden supply. they deliver. ask for Denise

- ▸ *Who's Denise?* → `03`
- ▸ *What should I buy?* → `04`

> *The fern from Tut\_Water. It's funnier to a player who asked about it there, and still makes sense to one who didn't.*

`03` **Plumber:** she taught me. i had a fern named after her. it went worse than the lessons

`04` **Plumber:** a better light. then whatever she says. she's never wrong. it's the worst thing about her


### Denise_Hello

*v4 · phone text · on `Gear.Ordered`*

> *The first gear order. She calls everybody's plant a tomato, and she has never once been told otherwise.*

**Denise:** Hello, this is Denise at Potter's Row. Your order's packed. How are the tomatoes?

- ▸ *What tomatoes?* → `02`
- ▸ *The tomatoes are fine* → `03`
- ▸ *It's not tomatoes* → `04`

`02` **Denise:** The ones you're buying all this for. Everybody who shops here has tomatoes.

→ `05`

`03` **Denise:** Good. I like a person who catches on.

→ `05`

`04` **Denise:** I couldn't read that. I'm not wearing my glasses, and I'm going to keep not wearing them. How nice that you grow tomatoes.

`05` **Denise:** If a leaf looks wrong, describe it to me. I've seen every way a tomato can be unhappy.

**Denise:** A man from the app will bring your box up. He's quick. He isn't quiet.  
<sub>event `Story.Denise.Met`</sub>


### Driver_Clean

*v4 · at the door · on `Visitor.Arrived.DeliveryDriver` · only if `Room.Grow.Hidden`*

> *Three fast knocks. Peephole: a man with a box on one shoulder, reading a phone strapped to his wrist. Plays when the closet is shut or the lamp is off.*

**Emmett:** Nowish! Four floors, no elevator. I'm not complaining. The app can hear me.

**Emmett:** It gives me nine seconds a door. I've used six of them telling you that.

> *Sets up the leak (idea #294): next time the closet might be open.*

**Emmett:** It always asks if there's anything unusual at the address. I press no. Everybody's a little unusual. Have a good one.


### Driver_Seen

*v4 · at the door · on `Visitor.Arrived.DeliveryDriver` · only if `Room.Grow.Visible`*

> *Same knock, but the closet is open and the lamp is on. He looks for nine seconds. DT\_WeakSpots remembers how long.*

**Emmett:** Nowish! Four floors, no elevator, and... wow. That's a very bright closet.

- ▸ *It's tomatoes* → `02`
- ▸ *(Take the box and close the door)* → `03`

`02` **Emmett:** My aunt grows tomatoes. Hers don't hum.

`03` **Emmett:** It's not my business. My business is boxes. But the app asks, and it gives you a point if you say yes, and I'm one point from a free sandwich.

> *He means it. The heat itself is the DeliverySeesGrow row of DT\_HeatEvents.*

**Emmett:** I'm sorry in advance.  
<sub>event `Story.Driver.Saw`</sub>


### App_Reported

*v4 · phone text · on `Heat.Noticed.DeliverySeesGrow`*

> *An automatic text, sent to everyone a driver reports. It thinks this is good news.*

**Nowish:** EMMETT answered a question about your address today! Thank you for being part of a SAFER NEIGHBORHOOD.


### Plumber_DriverSaw

*v4 · phone text · on `Heat.Noticed.DeliverySeesGrow`*

**Plumber:** never let a man with a survey see your closet

**Plumber:** closet first. then the door. a box can wait. a box has nowhere to be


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


### Kai_HeardLight

*v3 · phone text · day 3+ · on `Time.Morning` · only if `Customer.Lenny.Remembers.LightBag`*

> *The morning after Lenny gets a light bag. Word of mouth (#21) the player can hear: the regulars talk, and Kai passes it on.*

**Kai:** yo lenny's at the bus stop with a kitchen scale

**Kai:** he's not even mad. he's just showing people the number

- ▸ *It was one bag* → `03`
- ▸ *I'll fix it with him* → `04`
- ▸ *Let him talk* → `05`

`03` **Kai:** one bag is like four people at that bus stop. they've got nothing else to do. there's no bus

`04` **Kai:** W. he likes extra. he'll say he doesn't notice. he notices

`05` **Kai:** ok but he's really good at it


### Kai_HeardGood

*v3 · phone text · day 3+ · on `Time.Morning` · only if `Customer.Lenny.Remembers.HeavyBag`*

> *The morning after Lenny gets a generous bag. The other side of Kai\_HeardLight.*

**Kai:** what did you put in lenny's bag

**Kai:** he told the whole bus stop he's "been blessed." there was applause. ok it was one person

**Kai:** two people asked me for your number. i said what number

- ▸ *Good. Don't give it out* → `04`
- ▸ *Give it to someone you trust* → `05`

`04` **Kai:** say less. literally. i'll say less

> *Tobes. Kai brings him up on day 5.*

`05` **Kai:** ok. i got somebody in mind. he's a lot. but he's a good a lot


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


### Robot_Voicemail1

*v3 · voicemail · day 4+ · on `Time.Morning`*

> *A cheerful recording with the wrong words dropped in, each a different volume. Voicemails (#297).*

**The old job:** Hello, VALUED FORMER TEAM MEMBER. This is an automated wellness call. Our records show you were recently... REPLACED.

**The old job:** How are you feeling about being... REPLACED? Press one for good. Press two for great.

**The old job:** You pressed... NOTHING. Great! Your final paycheck will arrive in... SIX TO EIGHT... MONTHS.


### Kai_RobotCall

*v3 · phone text · day 4+ · on `Time.Evening` · only if `Story.Kai.Met`*

**Kai:** did the robot call you

**Kai:** it asked how i felt and i told it. for like twenty minutes

**Kai:** it said great

- ▸ *What did you tell it?* → `04`
- ▸ *It left me a voicemail* → `05`

`04` **Kai:** that i miss the vending machine. i didn't know that about myself until i said it

`05` **Kai:** a VOICEMAIL. you're so senior


### Plumber_Calendar

*v3 · phone text · day 5+ · on `Time.Morning`*

> *Points at the calendar (#303). The circle is already there, in Mr. Pruitt's red pen.*

**Plumber:** look at your calendar. {RentDay} has a circle on it

**Plumber:** that circle is the whole job. everything else on there is decoration


### Plumber_MissedDoor

*v3 · phone text · on `Customer.Anyone.Remembers.MissedMeeting`*

> *The first time anyone gives up at the door. Teaches requested times (#101).*

**Plumber:** somebody knocked and you weren't there

**Plumber:** they give you a time, be home for the time. a customer in a hallway is just a witness with feelings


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


### Kai_Tacos

*v5 · at the door · day 7+ · on `Time.Morning` · only if `Story.Kai.Visited`*

> *A friend who drops by (idea #201): the first visit in the demo from somebody who doesn't want to buy anything. Peephole: Kai, holding a paper bag up to it like evidence.*

**Kai:** it's kai. i'm not here for a bag. i'm here for breakfast. tacos are breakfast

**Kai:** a taco fits through the chain. i measured. at home. with my own door

- ▸ *You measured?* → `03`
- ▸ *(Take the taco)* → `04`

`03` **Kai:** i used three tacos. i had to eat the tests

> *They eat on both sides of the door, backs against it. The chain stays on.*

`04` **Kai:** it's like the break room. same wall, same eleven minutes. except you don't have to pretend you like Gary

**Kai:** the robot never got a lunch break, you know. i think about that

- ▸ *Do you miss it?* → `06`
- ▸ *Good taco* → `07`

`06` **Kai:** i miss you saying see you tomorrow. nobody says that to a guy on a bike

→ `08`

`07` **Kai:** right?? it's a truck under the viaduct. don't tell lenny. he'd move there

> *He won't be back tomorrow. That isn't what it means.*

`08` **Kai:** ok i got a delivery. next sunday, same door. see you tomorrow  
<sub>event `Story.Kai.Friend`</sub>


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


### Stranger_FakeBill

*v3 · a thought, shown as a subtitle · on `Cash.Fake.Spotted`*

> *The player spots a fake while Tobes is still at the door (#179). He's the only regular who pays with one. The chain is on and he's smiling.*

**Ash:** One of these is fake. The ink's still thinking about it.

- ▸ *This one's fake, Tobes* → `02`
- ▸ *(Take it and say nothing)* → `03`

> *He swaps it without looking for a real one. He knew which pocket.*

`02` **Tobes:** What? No. Let me see. Oh wow. Somebody must have gotten me. I am so embarrassed. Here, a real one. They're all real from here.  
<sub>event `Story.Stranger.FakeBill`</sub>

> *The fake goes in the jar and Plumber hears about it.*

`03` **Tobes:** Great doing business. You count fast. Do you always count that fast?  
<sub>event `Cash.Fake.Found`</sub>


### Plumber_FakeBill

*v3 · phone text · on `Cash.Fake.Found`*

**Plumber:** somebody paid you in fake paper? welcome to the industry

**Plumber:** new faces get every bill checked. old faces too, eventually


### Kai_FakeBill

*v3 · phone text · on `Time.Morning` · only if `Story.Stranger.FakeBill`*

> *The morning after the player calls out Tobes's fake bill.*

**Kai:** tobes told me what happened. he says he got it as change at a car wash

**Kai:** i checked his wallet. he had like three more from the same car wash

- ▸ *He's not coming back* → `03`
- ▸ *One more chance* → `04`

> *Tobes does keep texting. Keeping him out is up to the player.*

`03` **Kai:** yeah. no. i get it. i'll tell him. he's gonna text you anyway. he's like that

`04` **Kai:** ok. but count everything. count his hands


### Stranger_Clock

*v5 · at the door · day 9+ · on `Visitor.Arrived.Stranger`*

> *Probably just a clock. Like Tobes himself, it's left ambiguous on purpose, and the player can say no to it.*

**Tobes:** It's Tobes. Housewarming! I got you a clock. Everybody needs a clock.

- ▸ *What does it do?* → `02`
- ▸ *(Take the clock)* → `03`
- ▸ *No thanks, Tobes* → `04`

`02` **Tobes:** It tells the time. What else would it do? Why, what have you heard?

- ▸ *(Take the clock)* → `03`
- ▸ *No thanks, Tobes* → `04`

`03` **Tobes:** Great! Put it somewhere it can see the room. I mean, somewhere you can see it. From the room.  
<sub>event `Room.Gift.TobesClock`</sub>

`04` **Tobes:** No, totally. That's smart. That's what I'd do. I'll find it a good home.  
<sub>event `Story.Stranger.ClockRefused`</sub>


### Stranger_Closets

*v5 · phone text · day 14+ · on `Time.Morning` · only if `Story.Stranger.LetIn`*

> *Only if Ash let him in on his first visit. Still ambiguous, and a little worse.*

**Tobes:** Hey hey, it's Tobes. Weird question. Does your closet door stick? Mine sticks. I was just thinking about closets.

- ▸ *Stop thinking about closets* → `02`
- ▸ *(Don't reply)* → ends

`02` **Tobes:** Ha. Done. Forget I said closets. I've already forgotten which one's yours.


### Undercover_Card

*v5 · at the door · day 8+ · on `Visitor.Arrived.Undercover`*

> *A clue for a player who reads things (idea #280). He never changes and never remembers, so nothing else about him moves.*

**Mitch:** Here, take my card. In case you ever need a warehouse.

- ▸ *Which warehouse?* → `02`
- ▸ *Sure. Thanks* → `03`

`02` **Mitch:** The big one. Ha. You know the one.

`03` **Mitch:** Call any time, day or night. Somebody always picks up.  
<sub>event `Room.Gift.MitchCard`</sub>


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


### Plumber_Book

*v3 · phone text · on `Customer.Anyone.Remembers.GaveCredit`*

> *The first time the player gives credit (#24). Introduces the notebook (#228).*

**Plumber:** put somebody on the book?

**Plumber:** then get a book. write the name, write the number, cross it out when they pay. people remember what's convenient. paper doesn't

- ▸ *What if somebody finds it?* → `03`
- ▸ *Got it* → ends

`03` **Plumber:** then it's the only thing in that room that can testify. keep it somewhere boring


### Referral_FirstDoor

*v3 · at the door · on `Visitor.Arrived.Referral`*

> *One knock. Peephole: a woman with a bar apron under her coat, reading an index card. Plays on her first visit instead of DoorHello.*

**Wren:** Hi. Wren. Nadia's friend. I'm supposed to say that once and then stop talking.

**Wren:** She gave me a card. It says exact cash, be polite, don't look past the door. I'm not looking past the door.

**Wren:** I looked a little. I didn't see anything. That's the right answer, right?

- ▸ *There's nothing to see* → `04`
- ▸ *What's on the back of the card?* → `05`

`04` **Wren:** Perfect. That's what the card says you'd say.

`05` **Wren:** Your address. Oh. That's probably bad. I'll eat it.


### Referral_Slow

*v5 · phone text · day 8+ · on `Time.Night` · only if `Customer.Referral.Remembers.FairWeight`*

> *Only while she remembers a correct bag.*

**Wren:** It's Wren. I'm not ordering. The bar's dead, and the card doesn't say anything about texting just to text.

- ▸ *Then it's allowed* → `02`
- ▸ *How's the bar?* → `03`

`02` **Wren:** That's what I thought. A man just ordered a glass of milk. That's all my news.

`03` **Wren:** Somebody left one shoe. Not two. I keep looking at the door.


### Referral_Card

*v5 · at the door · day 6+ · on `Visitor.Arrived.Referral` · only if `Customer.Referral.Loyal`*

> *Nadia's index card from Referral\_FirstDoor, once Wren is loyal.*

**Wren:** Hi. I know the card by heart now, so I've been crossing things out.

**Wren:** It says don't linger. I'm lingering. It says don't talk about your day.

- ▸ *How was your day?* → `03`
- ▸ *Nadia won't like that* → `04`

`03` **Wren:** A man proposed at my bar. She said she'd think about it, and then she ordered. I gave them both limes.

→ `05`

`04` **Wren:** She knows. She always already knows.

`05` **Wren:** The last one's crossed out too. That wasn't me. That's her pen.

**Wren:** You keep it. If I have it, I'll start following it again.  
<sub>event `Room.Gift.IndexCard`</sub>


### Nadia_AboutWren

*v3 · phone text · on `Time.Morning` · only if `Customer.Referral.Remembers.LightBag`*

> *The morning after Wren gets a light bag. Whoever sent a friend hears how it went (#21).*

**Nadia:** You shorted Wren. She apologized to me for it. I'd like you to think about that.

- ▸ *I'll make it right* → `02`
- ▸ *It was a mistake* → `03`
- ▸ *That's between me and Wren* → `04`

`02` **Nadia:** Good. She won't ask you to. So I am.

`03` **Nadia:** Then it'll be a short conversation. Make it right.

`04` **Nadia:** It was, until you shorted her. Now there are three of us.


### Lenny_Voicemail_Bus

*v3 · voicemail · day 8+ · on `Time.Evening` · only if `Story.FirstSale.Done`*

> *Who he was before. It plays before his bad night, so the player knows what the tools were.*

**Lenny:** Hello, this is Lenny. I'm not calling for a bag. I'm calling because I found a picture from when I worked on the buses.

**Lenny:** There's eleven of us in it. I'm the one with the hair. I'm holding a wrench like it's a fish I caught.

**Lenny:** I didn't know who to show it to, so I'm describing it to your phone.

**Lenny:** Okay. That's the picture. Goodbye. ...The red button. It's the red button.


### Kai_PocketDial

*v3 · voicemail · day 9+ · on `Time.Evening` · only if `Story.Kai.Met`*

> *A pocket dial: street noise, a bike bell, Kai talking to somebody else.*

**Kai:** ...no, i'm telling you, it's the realest thing i've got going. and it's not even mine. it's my friend's. i just knock.

**Kai:** ...four B. no, i didn't say four B. who said four B?

**Kai:** ignore that voicemail. i sat on my phone

- ▸ *You said my apartment number* → `04`
- ▸ *What friend?* → `05`

`04` **Kai:** i said it quietly. i'll stop. i'm stopping. i'm a vault now  
<sub>event `Story.Kai.Warned`</sub>

`05` **Kai:** you. obviously you. i'm not out here knocking for other people


### Kai_VendingMachine

*v5 · at the door · day 10+ · on `Visitor.Arrived.Kai` · only if `Story.Kai.Friend`*

> *The vending machine he told the robot about in Kai\_RobotCall.*

**Kai:** ok before the bag. close your eyes. no wait, i can't see your eyes. fine. just imagine they're closed

**Kai:** the warehouse threw out the vending machine. it was just sitting on the curb. so i took a piece of it

**Kai:** it's the label. B4. that's you, backwards

- ▸ *That one was always empty* → `04`
- ▸ *This is perfect* → `05`

`04` **Kai:** it was ALWAYS empty. and you pressed it every single day. that's why it's you

`05` **Kai:** put it on the wall. i'm serious. this is a museum now  
<sub>event `Room.Gift.VendingLabel`</sub>


### Kai_Sunday

*v5 · at the door · day 14+ · on `Time.Morning` · only if `Story.Kai.Friend`*

> *He came back (Kai\_Tacos). Rent is due the same day.*

**Kai:** it's sunday. i said sunday

**Kai:** they raised the price of the tacos. everybody's raising everything. i got you two

- ▸ *You remembered* → `03`
- ▸ *(Sit down by the door)* → `04`

`03` **Kai:** it's the only thing in my calendar that isn't a delivery

→ `05`

`04` **Kai:** already sitting. i can hear you sitting. this is nice

> *The first time Ash is the one who says it.*

`05` **Kai:** ok. gotta ride

- ▸ *See you tomorrow, Kai* → `06`

`06` **Kai:** ...yeah. see you tomorrow


### Mom_Box

*v5 · phone text · day 9+ · on `Time.Morning`*

> *A box from home. What's in it stays in the room (ideas #28 and #164).*

**Mom:** I'm sending you a box. Don't get excited. It's mostly soup.

**Mom:** Your brother put something in there too. He says it's for the closet.

- ▸ *What's wrong with the closet?* → `03`
- ▸ *Tell him thanks* → `04`

`03` **Mom:** That's where the ghost lives. He drew it for you. He's very sure about the closet.

→ `05`

`04` **Mom:** I will. He'll say you're welcome, and then he'll ask if the ghost is eating enough. He gets that from me.

> *Ash's brother is a child. He's only ever talked about: he never speaks and never appears.*

`05` **Mom:** Hang it up somewhere. A place needs one thing on the wall that didn't come with it.  
<sub>event `Room.Gift.GhostDrawing`</sub>


### Mom_Text

*v5 · phone text · day 8+ · on `Time.Morning`*

**Mom:** You didn't call back Sunday. Just tell me you're alive.

- ▸ *Alive. Busy. Love you* → `02`
- ▸ *Sorry. New job's crazy* → `03`

`02` **Mom:** Alive is the main thing. Busy is the second thing. Call me when busy stops.  
<sub>event `Story.Mom.Job.NotSaid`</sub>

> *The first lie, and the one she'll remember (mechanic M10). Each answer sets its own flag, and she comes back to it after Mom\_Call and in the moving-up ending.*

`03` **Mom:** A job! What kind of job?

- ▸ *Deliveries, sort of* → `04`
- ▸ *Plant care, for a guy* → `07`
- ▸ *Warehouse temp again* → `08`

`04` **Mom:** Deliveries? You don't have a car.

- ▸ *Very local deliveries* → `05`

`05` **Mom:** Well. Wear a coat.  
<sub>event `Story.Mom.Job.Deliveries`</sub>

`06` **Mom:** You'll be good at that. You always knew exactly what people wanted to hear.  
<sub>event `Story.Mom.Job.Service`</sub>

`07` **Mom:** Plant care. You killed a cactus, baby. With kindness, but you killed it.  
<sub>event `Story.Mom.Job.Plants`</sub>

> *The weak lie. One fact breaks it on the spot, and it's a fact she already has.*

`08` **Mom:** The warehouse with the robot? Baby, the robot has that job.

- ▸ *Fine. Customer service* → `06`
- ▸ *Fine. Deliveries, sort of* → `04`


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


### MoveUp_HintPlumber

*v6 · phone text · on `Rent.Paid`*

> *The first time a rent goes through. It's the only place anybody says what the moving-up ending takes, and it comes with a week left to do it. GoalMoveUp joins the goal list at the same moment.*

**Plumber:** first rent's behind you. question. you planning to get old in that room

**Plumber:** everybody starts there. some of them finish there

- ▸ *What else is there?* → `03`
- ▸ *I just got here* → `04`

`03` **Plumber:** rooms with doors on them. people ask me who's good for one

→ `05`

`04` **Plumber:** so did the guy on two. eleven years ago

`05` **Plumber:** pay every rent. owe nobody. have {MovingUpSavings} left in the jar when day {LastDay} is over. then you and me talk


### MoveUp_HintPruitt

*v6 · phone text · on `Rent.Paid` · only if `Feature.ShortEnding`*

> *Does the job of MoveUp\_HintPlumber in a demo that's built before the Plumber is (Feature.ShortEnding).*

**Mr. Pruitt:** 4B. MY COUSIN HAS TWO ROOMS TO RENT. HE ASKED ME WHO PAYS. IT WAS A SHORT CONVERSATION. -MGMT

**Mr. Pruitt:** HE WANTS {MovingUpSavings} UP FRONT, ONCE RENT IS PAID ON DAY {LastDay}. I'M NOT RECOMMENDING YOU. I'M WATCHING YOU. -MGMT


### Lenny_Late

*v3 · phone text · day 10+ · on `Time.Morning` · only if `Story.Lenny.Fronted`*

**Lenny:** The 1st came. Then the gas bill came. Then my truck made a noise like a goose. I can pay you half - Lenny

- ▸ *Half is fine. Rest next week* → `02`
- ▸ *I need all of it, Lenny* → `03`

`02` **Lenny:** Thank you. I mean it. I'll get you the rest. Could I also get one more on the book? That's a joke. Mostly - Lenny  
<sub>event `Story.Lenny.HalfPaid`</sub>

`03` **Lenny:** I know. I know. I'll figure it out. I always figure it out. That's not true but it's nice to say - Lenny  
<sub>event `Story.Lenny.Pressed`</sub>


### Lenny_PaidCash

*v3 · phone text · day 10+ · on `Time.Morning` · only if `Story.Lenny.Refused`*

> *The other side of Lenny\_Late: the player said cash only on day 6.*

**Lenny:** The 1st came. I paid the gas company, and my sister, and what's left is in an envelope. I wrote "what's left" on it - Lenny

**Lenny:** You were right not to let me owe you. I was mad for an afternoon. Then I had soup - Lenny


### Lenny_Trouble

*v3 · at the door · day 10+ · on `Visitor.Arrived.Lenny`*

> *A customer in visible trouble (#204). The knock comes out wrong. Peephole: Lenny without the windbreaker, in slippers, one hand on the wall. Never played for laughs. Plays instead of DoorHello.*

**Lenny:** It's Lenny. I forgot the knock. I stood here and I couldn't think how it went.

**Lenny:** I sold my tools today. The good ones. Thirty years of wrenches. It came to one bag.

- ▸ *Sit down. I'll get you some water* → `03`
- ▸ *Go home, Lenny. No sale tonight* → `05`
- ▸ *(Sell him the bag)* → `06`

> *He slides down the wall. The glass goes out through the gap; the chain stays on. No sale tonight.*

`03` **Lenny:** That's kind. I'll sit. Don't sell me anything for a minute. Let me just sit here like a person.

> *Helping him or sending him home ends the visit with no sale and no lost trust. It isn't a SentAway.*

**Lenny:** Would you call my sister? Marjorie. It's under M. I can't see the buttons too well.  
<sub>event `Story.Lenny.Helped`</sub>

`05` **Lenny:** You're right. You're right. That's the first time anybody's told me no and I felt better.  
<sub>event `Story.Lenny.SentHome`</sub>

> *The sale goes on as usual. The money's the same as any other night. Heat gets the CustomerInTrouble row.*

`06` **Lenny:** Thank you. You're very dependable.  
<sub>event `Story.Lenny.SoldAnyway`</sub>


### Lenny_AfterHelped

*v3 · voicemail · day 11+ · on `Time.Morning` · only if `Story.Lenny.Helped`*

**Lenny:** Hello. This is Lenny. I'm at my sister's. She has a guest room with a duck theme. I don't know why ducks.

**Lenny:** She's making me eat an egg. I wanted to say thank you for the water. It was good water.

**Lenny:** My sister says she doesn't know whether to thank you or report you. She says I ate dinner, so it's a tie.

**Lenny:** I'll still want a bag on Friday. I'm not a new man. I'm the same man with an egg in him. Goodbye.  
<sub>event `Story.Lenny.Steadier`</sub>


### Lenny_AfterSentHome

*v3 · phone text · day 11+ · on `Time.Morning` · only if `Story.Lenny.SentHome`*

**Lenny:** I went home. I slept nine hours. I'd forgotten there were that many - Lenny

**Lenny:** I went back for my tools. The man wants double. I'm thinking about one wrench - Lenny  
<sub>event `Story.Lenny.Steadier`</sub>


### Lenny_AfterSold

*v3 · phone text · day 11+ · on `Time.Morning` · only if `Story.Lenny.SoldAnyway`*

**Lenny:** I don't remember getting home. My keys were in the refrigerator. I'm all right - Lenny

**Lenny:** Did I do the knock? I'd like to think I did the knock - Lenny

- ▸ *You did the knock* → `03`
- ▸ *You should see somebody, Lenny* → `04`

`03` **Lenny:** Good. That's good - Lenny

`04` **Lenny:** I see you twice a week - Lenny


### Lenny_Wrench

*v5 · at the door · day 12+ · on `Visitor.Arrived.Lenny` · only if `Story.Lenny.Steadier`*

> *After Lenny\_Trouble, if Ash helped him or sent him home. Peephole: the windbreaker is back. So is the grocery bag, and this time there's a reason for it.*

**Lenny:** It's Lenny. Knock knock. Knock. I'm here for a bag. But first I'm here for something else.

**Lenny:** I bought one back. The half-inch. That was the good one. Have you got somewhere to put a wrench?

- ▸ *Don't you want to keep it?* → `03`
- ▸ *I'll look after it* → `04`

`03` **Lenny:** If it's at home, I'll sell it. If it's here, I'd have to ask you for it. I'd be embarrassed. It's a good system.

> *It comes through the gap handle first, the way you pass someone scissors.*

`04` **Lenny:** Thank you. It doesn't need anything. You don't have to oil it or talk to it.  
<sub>event `Room.Gift.Wrench`</sub>

**Lenny:** You can talk to it.  
<sub>event `Story.Lenny.WrenchKept`</sub>


### Lenny_Photo

*v5 · at the door · day 12+ · on `Visitor.Arrived.Lenny` · only if `Story.Lenny.SoldAnyway`*

> *The other side of Lenny\_Wrench: Ash sold to him on his bad night. The knock is right, and slower.*

**Lenny:** It's Lenny. I brought you the picture. The bus one. I described it to your phone.

**Lenny:** I've been giving things away, so they go to people and not to Duane.

- ▸ *You should keep it* → `03`
- ▸ *I'll put it up* → `04`

`03` **Lenny:** I can't look at it lately. Somebody ought to be looking at it.

`04` **Lenny:** I'm the one with the hair. In case anybody asks.  
<sub>event `Room.Gift.BusPhoto`</sub>

> *The sale goes on as usual. That's the point of it.*

**Lenny:** One bag, please. Same as always.  
<sub>event `Story.Lenny.PhotoKept`</sub>


### Doreen_SawLenny

*v3 · paper note · on `Time.Evening` · only if `Story.Lenny.SoldAnyway`*

> *Slid under the door the evening after. The neighbors saw it too, which is what the CustomerInTrouble heat is.*

**Doreen:** 4B. The gentleman with the grocery bag sat on our stairs for an hour. I gave him a blanket. He folded it and gave it back. - D.


### Robot_Voicemail2

*v3 · voicemail · day 11+ · on `Time.Morning`*

**The old job:** Hello, VALUED FORMER TEAM MEMBER. We are hiring! Your experience as a... BOX PERSON... makes you a strong match.

**The old job:** The position is... ASSISTANT TO THE ROBOT. The robot requested you by... NUMBER.

**The old job:** To accept, say your full name after the tone. There is... NO... tone.


### Nadia_Voicemail

*v3 · voicemail · day 11+ · on `Time.Evening` · only if `Customer.Nadia.Remembers.FairWeight`*

> *Only while she remembers a correct bag. The warmest thing she does in the demo.*

**Nadia:** This is Nadia. I don't leave voicemails. They're discoverable.

**Nadia:** This one says hello. That's all it says.


### Nadia_Folder

*v5 · at the door · day 6+ · on `Visitor.Arrived.Nadia` · only if `Customer.Nadia.Loyal`*

> *Only once she's loyal. The nicest thing she knows how to do.*

**Nadia:** Before the bag, I brought you something. It's empty.

**Nadia:** It's a folder with your apartment number on it. At work, that's how it starts.

- ▸ *Is that a threat?* → `03`
- ▸ *What goes in it?* → `04`

`03` **Nadia:** It's a goal. There's one with my name on it at home. It's been empty for nineteen years.

→ `05`

`04` **Nadia:** Nothing. That's the whole idea.

`05` **Nadia:** Keep it that way.  
<sub>event `Room.Gift.Folder`</sub>


### Nadia_Case

*v5 · phone text · day 14+ · on `Time.Evening` · only if `Customer.Nadia.Loyal`*

> *Teases the case file of stage 2. It may be about somebody else entirely. Nobody finds out in the demo.*

**Nadia:** I was given a new file at work today. I can't tell you anything about it. I'm telling you that I can't tell you.

- ▸ *Is it about me?* → `02`
- ▸ *Thank you* → `03`

`02` **Nadia:** If it were, you'd have heard nothing from me at all. Be glad of the text.

`03` **Nadia:** For what? I didn't say anything. I was very careful not to.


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


### Notice_Foil

*v5 · a thought, shown as a subtitle · on `Heat.Noticed.FoilWindowHour`*

> *The first daylight hour the window has foil over it. Taking it down stops it; so do blackout curtains, which look like curtains.*

**Ash:** The foil shines in the daylight. Every other window on this street has a curtain in it.


### Pruitt_NiceThings

*v5 · at the door · on `Visitor.Arrived.Pruitt` · only if `Room.Upgrades.Visible`*

> *Plays instead of the usual rent visit the first time Pruitt sees a bought upgrade through the gap (idea #250).*

**Mr. Pruitt:** 4B. Rent. ...That's new.

**Mr. Pruitt:** Funny thing about new things. They make me think the rent's too low.

**Mr. Pruitt:** {RentIncrease} more starting next week. Inflation. Yours, specifically.  
<sub>event `Rent.Raise`</sub>


### Home_First

*v5 · a thought, shown as a subtitle · on `Room.Feels.Home`*

> *Plays once, when enough of the room is the player's own. It never says "my place": version five's test is whether a player says that unprompted.*

**Ash:** The stain, the squeak, the light by 4C. I'd know this room in the dark.


### Pruitt_Pictures

*v5 · phone text · on `Room.Feels.Home`*

> *The kindest text he sends. It's still about nails.*

**Mr. Pruitt:** 4B. I'M TOLD IT LOOKS NICE IN THERE. NOBODY EVER SAID THAT ABOUT 4B BEFORE. NO MORE THAN FOUR NAILS. -MGMT


### Plumber_Decorating

*v5 · phone text · on `Room.Feels.Home`*

**Plumber:** heard you've been decorating

**Plumber:** rule 14. don't fall in love with a room. it's the first place anybody looks for you

- ▸ *It's a nice room* → `03`
- ▸ *Who told you?* → `04`

`03` **Plumber:** i'm sure it is. could you leave it in ten minutes?

`04` **Plumber:** Lenny. he saw all of it through four inches of door. he described it in detail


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


### Doreen_Tin

*v5 · paper note · day 6+ · on `Time.Evening` · only if `Story.Doreen.Friendly`*

> *Left on the mat with a small dent in it and no cookies. The lid shuts without a sound.*

**Doreen:** 4B. This tin held the keys to my mail route for twenty-six years. It wants a job. Buttons, cookies, I won't ask. - D.  
<sub>event `Room.Gift.Tin`</sub>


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


### Denise_Cuttings

*v4 · phone text · on `Supply.PriceRaise` · only if `Story.Denise.Met`*

> *Clones (idea #13) are the way around Plumber's price rise (idea #296). Table order puts her text right after his.*

**Denise:** I hear seeds went up. You know you can grow a tomato from a cutting? Hardly anybody asks.

- ▸ *How does that work?* → `02`
- ▸ *Who told you they went up?* → `03`

`02` **Denise:** Snip a side branch while it's all leaves and no flowers. Keep it damp, out of the bright light, and leave it alone. In a while it has roots, and it's the same tomato.

→ `04`

`03` **Denise:** Nobody had to. They go up every time he gets a student who's any good.

→ `02`

> *Autoflowers can't be cloned (DT\_PlantStrains, FloweringType).*

`04` **Denise:** It won't work with the quick ones that flower on their own. They're in too much of a hurry to share.


### Plumber_Clones

*v4 · phone text · on `Grow.Clone.Cut`*

**Plumber:** so you found out you can photocopy them

**Plumber:** i was going to mention it. eventually

- ▸ *You sell seeds, Plumber* → `03`
- ▸ *Were you really?* → `04`

`03` **Plumber:** i sold you seeds. past tense. this is me being happy for you

→ `05`

`04` **Plumber:** no

`05` **Plumber:** rule 13. a copy's only as good as the original. and she gets tired. don't cut on her till there's nothing left


### Clone_Rooted

*v4 · looking at something · on `Grow.Clone.Rooted`*

**Ash:** It has roots. It was a piece of a plant, and now it's a plant.

**Ash:** The same one, exactly. I'm not sure how I'd feel about that.


### Pruitt_Outage

*v5 · phone text · on `Power.Outage`*

**Mr. Pruitt:** POWER'S OUT IN THE WHOLE BUILDING. NOT MY FAULT. PROBABLY YOUR FAULT. -MGMT


### Outage_Dark

*v5 · a thought, shown as a subtitle · on `Power.Outage`*

> *The outage (idea #298) belongs in the evening, while 4C's record is playing, because the record stops with everything else.*

**Ash:** The fridge, the fan, the radio. It all stops at once. I didn't know how much of the quiet was noise.

**Ash:** 4C's record slows down in the middle of the song, and then it's gone.

> *A low hum, a little flat, to the end of the verse. Nobody in the demo ever meets 4C.*

**Ash:** Then somebody hums the rest of it, through the wall.


### Plumber_Outage

*v5 · phone text · on `Power.Outage`*

**Plumber:** lights out? your plant thinks it's winter. candles and a lighter in the drawer. they're for you, not it


### Doreen_OutageWarm

*v5 · at the door · on `Power.Outage` · only if `Story.Doreen.Friendly`*

> *Three polite knocks. The cat's eyes are the brightest thing in the hallway.*

**Doreen:** It's only me, dear. I have a flashlight and nobody to point it at.

- ▸ *Stay and talk a while* → `02`
- ▸ *I'm all right, Doreen* → `03`

`02` **Doreen:** Through the chain is fine. The man in 3C has eleven candles going. Eleven. Who owns eleven candles?

`03` **Doreen:** Of course you are. I'll be across the hall, not seeing a thing. For once it's true.


### Doreen_OutageCold

*v5 · paper note · on `Power.Outage` · only if `Story.Doreen.Cold`*

**Doreen:** 4B. The power is out. I expect you noticed first, since you use most of it. - D.


### Kai_Outage

*v5 · phone text · on `Power.Outage` · only if `Story.Kai.Met`*

**Kai:** is your power out. mine's out. the whole street's out

**Kai:** the robot's still on. i can see it from here. it's just working in the dark


### Power_Back

*v5 · a thought, shown as a subtitle · on `Power.Restored`*

**Ash:** Everything comes back at once and pretends nothing happened.

**Mr. Pruitt:** POWER IS BACK. YOU'RE WELCOME. I DIDN'T DO ANYTHING. -MGMT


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


### Mom_Call

*v5 · phone call · day 13+ · on `Time.Morning`*

> *The first live call (idea #164). Every other time it went to voicemail. The phone rings in the room, and Ash can do other things while Mom talks.*

**:** Mom is calling.

- ▸ *(Pick up)* → `02`
- ▸ *(Let it ring)* → `15`

`02` **Mom:** You picked up. Hold on. I had a whole voicemail ready.

**Mom:** You sound tired. Is that the job or the mattress?

- ▸ *The job* → `04`
- ▸ *The mattress* → `05`
- ▸ *I'm fine, Mom* → `06`

`04` **Mom:** Then I hope they're paying you for it. Nobody ever paid me for the tired part.

→ `07`

`05` **Mom:** I'd send you mine, but your brother's on it. He says the couch has a ghost now too.

→ `07`

`06` **Mom:** That's what I say. I know what it means when I say it.

`07` **Mom:** The hospital wrote again. I put it in the drawer with the others. Don't worry. I'm only telling you what's in the drawer.

- ▸ *How much is it?* → `08`
- ▸ *I can help with that* → `09`
- ▸ *How's the shoulder?* → `10`

`08` **Mom:** More than the car. It's fine. They let you pay it off a little at a time, until you're a hundred and four.

→ `11`

> *She never asks for money. In the moving-up ending an envelope turns up anyway.*

`09` **Mom:** You pay your rent. I'll fight the hospital. We've each got one.

→ `11`

`10` **Mom:** It clicks. I told the doctor, and he clicked his pen back at me.

`11` **Mom:** Okay. That's my break. Say something nice, so I can hang up.

- ▸ *I love you* → `12`
- ▸ *Mom. About the job* → `13`

`12` **Mom:** There it is. I love you too. Eat something green.  
<sub>event `Story.Mom.PickedUp`</sub>

> *Coming clean is always possible (mechanic M10). She'd rather hear it in person, so the moving-up ending can still ask on Sunday.*

`13` **Mom:** Not on the phone, baby. I know that voice. That's the voice from when you broke the window.

**Mom:** I'm going to ask you on a Sunday, at my table. And then you're going to tell me. Okay? Okay.  
<sub>event `Story.Mom.Knows`</sub>

`15` **Ash:** It rings six times. She always gives it six.  
<sub>event `Story.Mom.Missed`</sub>


### Mom_AfterDeliveries

*v5 · phone text · on `Story.Mom.PickedUp` · only if `Story.Mom.Job.Deliveries`*

> *An hour after the call. She checks (mechanic M10): each answer from Mom\_Text has its own way of not adding up.*

**Mom:** I asked the man who brings our lunch what deliveries pay. I'm not saying anything. I'm just saying he has two other jobs.

- ▸ *I'm really fast* → `02`
- ▸ *It's mostly tips* → `03`

`02` **Mom:** You must be. He's got a car, and a sad look about it.

`03` **Mom:** Then people in your neighborhood are very kind. That's not what I heard about your neighborhood.


### Mom_AfterService

*v5 · phone text · on `Story.Mom.PickedUp` · only if `Story.Mom.Job.Service`*

**Mom:** What's the company called? Lorraine wants to write them a nice review.

- ▸ *It's a small company* → `02`
- ▸ *Tell her five stars* → `03`

`02` **Mom:** Those need reviews the most. She'll wait. She's got all day and a very good memory.

`03` **Mom:** She doesn't do five. She says five is showing off.


### Mom_AfterPlants

*v5 · phone text · on `Story.Mom.PickedUp` · only if `Story.Mom.Job.Plants`*

**Mom:** I told the ladies at work you look after plants for a man. They asked what kind of plants. I said I'd ask.

- ▸ *Mostly tomatoes* → `02`
- ▸ *The quiet kind* → `03`

`02` **Mom:** Huh. You hate tomatoes.

`03` **Mom:** I didn't know there was a loud kind.


### Mom_AfterNotSaid

*v5 · phone text · on `Story.Mom.PickedUp` · only if `Story.Mom.Job.NotSaid`*

**Mom:** You never did say what the new job is. I noticed. I notice right away, and then I wait a while.


### Mom_AfterKnows

*v5 · phone text · on `Story.Mom.Knows`*

**Mom:** I'm not upset. I'm making a list. Bring your laundry.


### Mom_GardenJob

*v5 · phone text · day 13+ · on `Time.Evening` · only if `Job.Accepted`*

> *Only if Ash took the shifts at Potter's Row (idea #108). The one true thing in the pile.*

**Mom:** I nearly forgot. Lorraine's friend saw you at a garden store, in an apron. You have an apron?

- ▸ *It's a real job, Mom* → `02`
- ▸ *Did I look good in it?* → `03`

`02` **Mom:** I know it is. She said you carried a lady's soil to her car. I had to go and stand in the supply closet for a minute.

→ `04`

`03` **Mom:** She says you looked busy. From Lorraine's friend, that's a rave.

`04` **Mom:** I'm telling everybody. I'm sorry. It's already done.  
<sub>event `Story.Mom.KnowsGarden`</sub>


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


### Lenny_CreditCut

*v3 · phone text · day 14+ · on `Time.Morning` · only if `Story.Lenny.CreditCut`*

> *The player promised Marjorie: no more credit. He'll still ask now and then. Keeping the promise is up to the player.*

**Lenny:** My sister says the book is closed. I told her it's your book. She said it's closed anyway - Lenny

**Lenny:** She's right. Don't tell her I said so. She keeps track. If I ask you again, say no - Lenny


### Batch_Bad

*v3 · looking at something · on `Product.Batch.Bad`*

> *A bad batch (#133), noticed while bagging. The plant model has no mold until version 4, so until then nothing sends this event.*

**Ash:** There's gray fuzz on the buds at the bottom. The good ones are touching it.

**Ash:** Rent doesn't care what's in the bag. The people who buy it might.

- ▸ *(Throw the batch out)* → `03`
- ▸ *(Bag it like nothing happened)* → `04`

`03` **Ash:** Days of watering, in the bin. Under the newspapers.  
<sub>event `Product.Batch.ThrownOut`</sub>

> *Every bag from this harvest is a SoldBadBatch for whoever buys it.*

`04` **Ash:** It looks fine in the bag. Everything looks fine in a bag.  
<sub>event `Product.Batch.Kept`</sub>


### Plumber_BatchOut

*v3 · phone text · on `Product.Batch.ThrownOut`*

**Plumber:** threw out a batch? good

**Plumber:** that hurt. it's supposed to. sick customers hurt longer


### Plumber_BatchSold

*v3 · phone text · on `Customer.Anyone.Remembers.SoldBadBatch`*

> *The first time a bad bag makes someone sick.*

**Plumber:** heard somebody got sick off your bag

**Plumber:** rule 7. bad product is worse than no product. no product is just a slow week

- ▸ *How bad are they?* → `03`
- ▸ *I didn't know* → `04`

`03` **Plumber:** they'll live. they'll also talk

`04` **Plumber:** you looked at it. you always look at it


### Plumber_Regulars

*v3 · phone text · on `Customer.Anyone.Loyal`*

> *The first time any regular turns loyal.*

**Plumber:** somebody put in a good word for you. that's worth more than the bag was

**Plumber:** rule 8. a regular is rent that knocks

**Plumber:** careful though. regulars know where you live. that's what makes them regulars


### Plumber_LostOne

*v3 · phone text · on `Customer.Anyone.Left`*

> *The first time a regular says goodbye (their StopsTexting line).*

**Plumber:** lost one?

**Plumber:** they don't come back because you're sorry. they come back because somebody else is worse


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

*v6 · paper note · on `Room.Floorboard.Opened` · only if `Feature.Front`*

> *The hidden secret (idea #307). A folded note under the loose floorboard, left by the last tenant of 4B.*

**R.:** If you found this, you found the only good spot in this apartment.

**R.:** The starter kit isn't a gift. Pay him early. Don't let him get comfortable. And don't let anyone in. I let one person in.

**R.:** - R., 4B, before you  
<sub>event `Story.Secret.Found`</sub>


### Secret_FloorboardShort

*v6 · paper note · on `Room.Floorboard.Opened` · only if `Feature.ShortEnding`*

> *The same note for a demo with no Plumber in it: nobody has to be paid early yet, so R. warns about the stash jar instead.*

**R.:** If you found this, you found the only good spot in this apartment.

**R.:** The jar in the closet isn't a gift. Nobody leaves those for free. And don't let anyone in. I let one person in.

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

> *Heat has reached Raided: the warning ending (#274), with no thirty seconds this time. Heavy knocks, several voices, radios in the hallway. Kept at news level: no tactics, no procedure. It's evening, and only the demo's: stage 2's search is Raid\_Morning in DT\_CaughtScenes.*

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


### End_MoveUp_Cousin

*v6 · at the door · on `Demo.Ending.MoveUp` · only if `Feature.ShortEnding`*

> *The offer when there's no Plumber to make it (Feature.ShortEnding). Two flat knocks, no envelope book, and Lawsuit under one arm.*

**Mr. Pruitt:** 4B. It's not rent day. I don't like it either.

**Mr. Pruitt:** My cousin has two rooms on Calder Street, with a basement. He asked who pays. I said you do.

**Mr. Pruitt:** He won't ask you any questions. It runs in the family.

- ▸ *When can I move?* → `05`
- ▸ *Are you kicking me out?* → `04`

`04` **Mr. Pruitt:** I'm recommending you. It feels the same. I had to sit down.

`05` **Mr. Pruitt:** End of the week. Leave the keys, the fridge and the stain.  
<sub>event `Story.MoveUp.Accepted`</sub>


### End_MoveUp_Boxes

*v6 · a thought, shown as a subtitle · on `Story.MoveUp.Accepted`*

> *Cut to the end of the week, late afternoon. The room is the player's to walk around in until the keys go back. The goodbyes below arrive one at a time while they do, and looking at things plays the Inspect lines that end in \_Leaving.*

**Ash:** Moving day. Everything I own fits in three boxes.

**Ash:** The closet gets its own.


### End_MoveUp_DoreenWarm

*v6 · paper note · on `Story.MoveUp.Accepted` · only if `Story.Doreen.Friendly`*

**Doreen:** 4B. I saw the boxes. Sergeant will miss your door. I'll miss knowing where you are. Be careful out there, dear. The man in 3C says goodbye. I don't trust it. - D.


### End_MoveUp_DoreenCold

*v6 · paper note · on `Story.MoveUp.Accepted` · only if `Story.Doreen.Cold`*

**Doreen:** 4B. Moving out? Good. I've written down your forwarding address. I write down everything. - D.


### End_MoveUp_Mom

*v6 · voicemail · on `Story.MoveUp.Accepted`*

> *Ash mails Mom an envelope as part of the ending. There's no send-money system in the demo.*

**Mom:** Baby, there was an envelope in the mail. With cash in it. A lot of cash. And a sticky note that says "for the shoulder."

**Mom:** I'm going to say thank you. And I'm going to say I love you.

**Mom:** And on Sunday, I'm going to ask you where it came from. So think about what you'll say.


### End_MoveUp_MomDeliveries

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Mom.Job.Deliveries`*

> *Right after End\_MoveUp\_Mom, one for each thing Ash told her (mechanic M10).*

**Mom:** P.S. I looked up what deliveries pay. Then I counted the envelope again. Then I sat down.


### End_MoveUp_MomService

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Mom.Job.Service`*

**Mom:** P.S. Lorraine asked what kind of customer service pays in twenties. I said a very good kind. I don't think either of us believed me.


### End_MoveUp_MomPlants

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Mom.Job.Plants`*

**Mom:** P.S. I made a list of plants that pay like this. It's a short list.


### End_MoveUp_MomNotSaid

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Mom.Job.NotSaid`*

**Mom:** P.S. You never said what the job is. I've put it at the top of the list for Sunday.


### End_MoveUp_MomKnows

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Mom.Knows`*

**Mom:** P.S. You already tried to tell me once. I haven't forgotten. There'll be soup, whatever it is.


### End_MoveUp_Lenny

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Lenny.WrenchKept`*

> *The regulars' goodbyes, each only if their own story got that far. They play one after another as the last boxes go out.*

**Lenny:** You are moving up in the world. Take the wrench with you. I'll come and ask how it is, so I have a reason to ask how you are - Lenny


### End_MoveUp_LennyPhoto

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Lenny.PhotoKept`*

**Marjorie:** This is Marjorie. Lenny's staying with me for a while. He wants to know if you still have the picture. Say yes.

- ▸ *Yes. It's on the wall* → `02`
- ▸ *Yes* → `02`

`02` **Marjorie:** Good. Then somebody knows which one he is.


### End_MoveUp_LennyShort

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Feature.ShortEnding`*

> *The regulars' goodbyes in the short ending. Nobody's trust or story is kept there, so each of the three gets one that's always true.*

**Lenny:** I hear you are going to Calder Street. That's the number nine bus. I used to fix the number nine. Sit on the left - Lenny


### End_MoveUp_Kai

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Kai.Friend`*

**Kai:** calder street??? that's four minutes by bike. i already timed it

**Kai:** see you tomorrow


### End_MoveUp_KaiShort

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Feature.ShortEnding`*

**Kai:** you're MOVING and i had to hear it from lenny at the bus stop. send me the address. i deliver


### End_MoveUp_Nadia

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Customer.Nadia.Loyal`*

**Nadia:** I'll need the new address. Don't text it to me. Write it down, hand it to me, and watch me put it in an empty folder.


### End_MoveUp_NadiaShort

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Feature.ShortEnding`*

**Nadia:** I'll need the new address and the same hours. Congratulations. I put those in order of importance.


### End_MoveUp_Wren

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Customer.Referral.Loyal`*

**Wren:** It's Wren. Nadia made me a new card, for Calder Street. There's only one rule on it. It says go.


### End_MoveUp_Tobes

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Stranger.Coming`*

**Tobes:** Heard you're moving! Where to? Just the street is fine. Or the building. Or the door.


### End_MoveUp_Denise

*v6 · phone text · on `Story.MoveUp.Accepted` · only if `Story.Denise.Met`*

**Denise:** A bigger window, I hear. Tomatoes don't like being moved. Go slowly, water after, and don't be surprised if they sulk. People too.


### End_MoveUp_OldJob

*v6 · voicemail · on `Story.MoveUp.Accepted`*

> *The third voicemail from the old job, on the day it stops mattering. It ends on a very long hold tone, until the player puts the phone away.*

**The old job:** Hello, VALUED FORMER TEAM MEMBER. The robot has... RESIGNED. Your old position is now... OPEN.

**The old job:** It pays the same as... BEFORE. You start... YESTERDAY.

**The old job:** If you are happy where you are, please... HANG UP. If you are not, please... HOLD.


### End_MoveUp_Floorboard

*v6 · paper note · on `Story.MoveUp.Accepted` · only if `Story.Secret.Found`*

> *Only if R.'s note was found. The answer goes under it, and the board goes back down.*

**Ash:** R. - You were right about the spot. It's empty again. Whoever's next: read both of these. - 4B


### End_MoveUp_Pruitt

*v6 · at the door · on `Story.MoveUp.Accepted`*

> *Last visit, once the goodbyes are in. Pruitt holds out his hand for the keys. Lawsuit sits on his foot. Then he goes down to read the meter, and the room is the player's for one more minute.*

**Mr. Pruitt:** 4B. Keys.

**Mr. Pruitt:** You paid every week. In cash. You never once asked me to fix anything.

**Mr. Pruitt:** You were the worst kind of tenant. The kind I'll actually miss.

**Mr. Pruitt:** Lawsuit says goodbye. He doesn't. He's a dog. But he would.


### End_MoveUp_Window

*v6 · a thought, shown as a subtitle · on `Story.MoveUp.Accepted`*

> *The closing scene (#278), 39 seconds, as long as its music, which starts with the first line. The player is at the window with the last box in their arms and can look around, but not walk. It's evening. About eight seconds a line, the siren far off under the third, and the phone buzzes on the last one.*

**Ash:** It echoes in here now.  
<sub>event `Story.MoveUp.Window`</sub>

**Ash:** The lights come on a block at a time. Tallow Street. The viaduct. Then Calder.

**Ash:** There's a siren out there. It isn't for me. I checked.

**Ash:** Okay. Last box.


### End_MoveUp_Tease

*v6 · phone text · on `Story.MoveUp.Accepted`*

> *The end of the closing scene: one last text, from a number with no name. The music stops on a question here.*

**Unknown number:** heard 4B is moving to Calder Street

**Unknown number:** Calder is ours. see you soon


### End_MoveUp_Card

*v6 · end card · on `Story.MoveUp.Accepted`*

> *The end card, after the tease. The player's numbers follow its last line (EndCard\_ in DT\_ScreenText), then the wishlist line if there's a page to send them to.*

**:** MOVED UP

**:** You paid every rent, owed nobody and left by the front door.

**:** Calder Street has two rooms, a basement and someone who already knows your name.

**:** Suspected of everything. Convicted of nothing.


### End_MoveUp_Wishlist

*v6 · end card · on `Story.MoveUp.Accepted` · only if `Feature.SteamPage`*

> *The wishlist prompt (#306), under the player's numbers, with one button. Feature.SteamPage is on once the page is up, so the demo never asks for something nobody can do.*

**:** Wishlist Felonious Activity on Steam to see what's on Calder Street.


### End_Stayed_Pruitt

*v6 · at the door · on `Demo.Ending.Stayed`*

> *The morning after the last day, when every rent is paid but moving up is out of reach. Most first runs end here, so it's a small win and not a failure. Two flat knocks, no envelope book. The label maker is in his cardigan pocket.*

**Mr. Pruitt:** 4B. You're still here. I came up to check.

**Mr. Pruitt:** Most people in this unit are gone by now. It's my tape or a better offer. You got neither.

**Mr. Pruitt:** So I'm putting your name on the mailbox.

- ▸ *Is that good?* → `04`
- ▸ *Do I get a lease?* → `05`

`04` **Mr. Pruitt:** It's a label. I own a machine. Don't make it a moment.

→ `06`

`05` **Mr. Pruitt:** You get a label. Nobody in this building has a lease. It keeps things friendly.

`06` **Mr. Pruitt:** Rent's {Rent}. Every {RentDay}. You know the knock.  
<sub>event `Story.Stayed.Settled`</sub>


### End_Stayed_PlumberOwed

*v6 · phone text · on `Story.Stayed.Settled` · only if `Debt.Unpaid`*

**Plumber:** you kept the apartment. good

**Plumber:** you still owe me {Debt}. so really we both kept it


### End_Stayed_PlumberPaid

*v6 · phone text · on `Story.Stayed.Settled` · only if `Debt.Paid`*

**Plumber:** rent paid. tuition paid. jar's a little light

**Plumber:** i had two rooms and a basement for you. somebody else got them

**Plumber:** there's always a next time. that's how i stay employed


### End_Stayed_PruittCousin

*v6 · phone text · on `Story.Stayed.Settled` · only if `Feature.ShortEnding`*

> *The Plumber's part in the short ending: there was a better offer, and this is what it took.*

**Mr. Pruitt:** MY COUSIN GAVE THE ROOMS TO SOMEBODY ELSE. THEY HAD {MovingUpSavings}. THEY ALSO HAVE A DRUM KIT. HE'LL BE BACK. -MGMT


### End_Stayed_DoreenWarm

*v6 · paper note · on `Story.Stayed.Settled` · only if `Story.Doreen.Friendly`*

**Doreen:** 4B. Your name's on the mailbox. He spelled it right. I checked it twice, out of habit. I'm glad it's you, dear. - D.


### End_Stayed_DoreenCold

*v6 · paper note · on `Story.Stayed.Settled` · only if `Story.Doreen.Cold`*

**Doreen:** 4B. I see you have a name on the mailbox now. I'll have to start a new page. - D.


### End_Stayed_Mom

*v6 · voicemail · on `Story.Stayed.Settled`*

**Mom:** Hi baby. I mailed you a card and it didn't come back. So you really live there.

**Mom:** Your brother wants to know if the ghost gets a mailbox too. I said it's the same mailbox.

**Mom:** Come on Sunday. There's soup. You can tell me about the job, or you can just have the soup.


### End_Stayed_Kai

*v6 · phone text · on `Story.Stayed.Settled` · only if `Story.Kai.Visited`*

**Kai:** still in 4B? W. i just got good at the stairs


### End_Stayed_Rival

*v6 · phone text · on `Story.Stayed.Settled` · only if `Story.Rival.NoteRead`*

> *The same number that sends the tease on Calder Street.*

**Unknown number:** still in 4B

**Unknown number:** noted


### End_Stayed_Mailbox

*v6 · a thought, shown as a subtitle · on `Story.Stayed.Settled`*

> *The last moment of staying, for everybody, whoever they made friends with. Evening, in the room, with the lamp off and the window lit. The music starts with this line: the tune that's left hanging, because it only lands if you move out.*

**Ash:** I went down to look at the mailbox. It says {PlayerName}, a little crooked.  
<sub>event `Story.Stayed.Mailbox`</sub>

**Ash:** I'm not fixing it. That's how you know it's mine.


### End_Stayed_Card

*v6 · end card · on `Story.Stayed.Settled`*

> *The third line is the one that starts a second run: it says how close this one came. The player's numbers follow the last line.*

**:** STILL HERE

**:** Every rent got paid, and there's a label on the mailbox to prove it.

**:** Moving up takes {MovingUpSavings} left in the jar and nobody left to pay. You had {JarAtEnd}.

**:** Suspected of everything. Convicted of nothing. Paid up until {RentDay}.

> *Not the Try again? of losing. This run wasn't lost.*

**:** Same time next week?


### End_Stayed_Wishlist

*v6 · end card · on `Story.Stayed.Settled` · only if `Feature.SteamPage`*

> *As End\_MoveUp\_Wishlist. Losing the place or getting caught never asks: nobody wants to be sold something right then.*

**:** There's a lot more city past this door. Wishlist Felonious Activity on Steam to see it.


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


### End_Evicted_Kai

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Story.Kai.Visited`*

**Kai:** my couch is yours. it's not a good couch. there's a bike on it. i'll move the bike


### End_Evicted_Lenny

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Customer.Lenny.Loyal`*

> *He means it kindly, and it's the most useful thing he knows.*

**Lenny:** This is Lenny. I lived in a bus for most of a March once. The heater is under seat fourteen. I thought you should have that - Lenny


### End_Evicted_Nadia

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Customer.Nadia.Loyal`*

**Nadia:** I heard. If you need a reference, I'll write one. It will say you answered the door. That's rarer than you'd think.


### End_Evicted_DoreenWarm

*v6 · paper note · on `Story.Evicted.KeysReturned` · only if `Story.Doreen.Friendly`*

**Doreen:** 4B. There's a sandwich in the side pocket of your bag. Don't argue. Sergeant sat in your doorway all afternoon. He doesn't do that for people. - D.


### End_Evicted_DoreenCold

*v6 · paper note · on `Story.Evicted.KeysReturned` · only if `Story.Doreen.Cold`*

**Doreen:** 4B. I always wrote down who came to your door. Today I wrote down who left. I didn't enjoy it. - D.


### End_Evicted_Floorboard

*v6 · paper note · on `Story.Evicted.KeysReturned`*

> *Before leaving, Ash kneels by the loose floorboard. If R.'s note was found, it's still there, and Ash adds a line under it. If not, Ash leaves this on its own for whoever's next.*

**Ash:** Rent comes first. Every week. - 4B


### End_Evicted_Rival

*v6 · phone text · on `Story.Evicted.KeysReturned` · only if `Story.Rival.NoteRead`*

> *Answers the card under the door on day 12: FINISH YOUR LITTLE SEMESTER.*

**Unknown number:** semester's over, 4B


### End_Evicted_Card

*v6 · end card · on `Story.Evicted.KeysReturned`*

**:** EVICTED

**:** You lasted {DaysSurvived} days at the Halcyon.

**:** Rent was due every {RentDay}. It didn't care what kind of week you had.

**:** Suspected of everything. Convicted of nothing. Evicted, though.

**:** Try again?


### End_Caught_Phone

*v6 · a thought, shown as a subtitle · on `Demo.Ending.Caught`*

> *Version 2 goes straight to the card. From here on the phone keeps ringing first. A plain desk and nothing else to look at. The texts light up inside the bag, and nobody can answer them.*

**Ash:** My phone's in a clear bag on a table. It keeps lighting up.


### End_Caught_Kai

*v6 · phone text · on `Demo.Ending.Caught` · only if `Story.Kai.Visited`*

**Kai:** yo there's a cruiser outside your building

**Kai:** it's not you right

**Kai:** say it's not you


### End_Caught_Plumber

*v6 · phone text · on `Demo.Ending.Caught`*

> *The first and last time he apologizes. It's the only text he sends.*

**Plumber:** sorry. wrong number


### End_Caught_DoreenWarm

*v6 · paper note · on `Demo.Ending.Caught` · only if `Story.Doreen.Friendly`*

> *Taped to the outside of an empty apartment.*

**Doreen:** 4B. I told the deputy you were polite. It's true, so I said it twice. I'll take in your mail. I know how. - D.


### End_Caught_DoreenCold

*v6 · paper note · on `Demo.Ending.Caught` · only if `Story.Doreen.Cold`*

> *Taped to the outside of an empty apartment.*

**Doreen:** 4B. For my records: one tenant, one closet, one box with leaves sticking out. I thought I'd feel better about it. - D.


### End_Caught_Mom

*v6 · voicemail · on `Demo.Ending.Caught`*

> *She doesn't know yet. Nothing plays after it but the card.*

**Mom:** Hi baby, it's just me. I had a funny feeling, so I'm calling. It's probably the soup.

**Mom:** Call me when you get this. It doesn't matter how late.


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

- Good day. {Amount} of the {ProductName} please, around {Time}. Same knock. I've been practicing the knock - Lenny
- Is the store open. I know it's not a store. Is it open. {Amount}, {Time} - Lenny
- Rough day. Rough back. Rough everything. {Amount} of {ProductName} around {Time} please - Lenny
- Hello it's Lenny. I'm texting from the bathtub. That's not important. {Amount}, {Time} - Lenny
- I have counted my fives twice and got the same number both times, which is new. {Amount} around {Time} please - Lenny
- Hello it's Lenny. I am at the grocery store. They are out of the soup I like, so the day needs rescuing. {Amount}, {Time} - Lenny
- I walked to the bus stop and back to see if I could. I could. {Amount} of the {ProductName} at {Time}, if that suits - Lenny
- I typed this with one finger and it took a while, so please read it slowly. {Amount}, around {Time} - Lenny
- Please put me down for {Amount} around {Time}. I like being put down for things. It doesn't happen as often as you'd think - Lenny

**Order** · voicemail · v3

- Hello, this is a voicemail. From Lenny. You know that, it says Lenny. Texting hurts my thumbs. {Amount} of the {ProductName}, around {Time}. Okay. This is Lenny. Goodbye. ...How do I stop this.

**Declined** · phone text · v1  
*Turned-down replies for the dry spell between the stash jar running out and the first harvest, so one line doesn't repeat (docs/proposals/opening-days.md).*

- That's all right. I'll survive. Probably. LOL - Lenny
- Understood. I will wait by the phone. Not literally. My back won't let me - Lenny
- No problem at all. Tell the plant I said hello. LOL - Lenny
- That's fine. I had the evening set aside, so now I have an evening. I'll think of something - Lenny
- No harm done. I'll listen for the number nine instead. It's due, which means nothing - Lenny
- Understood. Please don't feel bad. I have a crossword and a working lamp. I'm practically busy - Lenny
- Not to worry. I'd already put my shoes on, so I'll take them for a walk around the kitchen - Lenny
- All right. I'll put the envelope back in the drawer. It was looking forward to this more than I was - Lenny

**OfferTakes** · phone text · v1

- That's fine. I'll make it last. I won't, but it's good to have a plan - Lenny
- Yes please. A small bag is still a bag. I've explained that to myself and I took it very well - Lenny
- That will do nicely. You told me before I came, which is more than my landlord does. Same time - Lenny

**OfferWaits** · phone text · v1

- That's all right. Write to me when there's a whole one. I'm not going anywhere, that's my whole situation - Lenny
- I'll wait for the full one, if it's all the same to you. I'm not cross. I checked in the hall mirror. LOL - Lenny
- I'll hold off for the whole one. It'll give me something to look forward to. I was running low on those too - Lenny

**DoorHello** · at the door · v1

- Knock knock. Knock. It's Lenny. Obviously.
- It's Lenny. I'm leaning on your wall. I'll put it back how I found it.
- It's Lenny. I stopped on the third floor to look at a radiator. There was nothing to see. I needed the stop.
- It's Lenny. I have soup in the bag and money in the envelope. Please don't let me mix those up again.
- Hello. It's Lenny. I'm early. I walked slower and I'm still early. I don't know what to tell you.
- It's Lenny. That was the knock. If it ever sounds wrong, it's the door. It's never me.
- It's Lenny. Your chain's on. Good. Mine broke years ago. Nobody's noticed. Nobody's tried.

**Haggle** · at the door · v1

- Would you take {OfferPrice}? I found a coupon. It's for soup, but it's the spirit of the thing.
- {OfferPrice}? I ask because the bus fare went up, and nobody haggled with me about that.
- Would {OfferPrice} do? I had a discount at the depot canteen for thirty years. I mention it as precedent.
- {OfferPrice}. I'm told you start low and act hurt. I'm not acting. It's my back.
- {OfferPrice}, and I'll tell you what's wrong with your radiator. I can tell from here. It isn't good news.
- I can do {OfferPrice}. I could do more when my check comes. The check keeps its own hours.

**Haggle_Again** · at the door · v1

- {OfferPrice}? For a loyal customer? For a man with one working knee?

**MetInMiddle** · at the door · v1

- {MiddlePrice}. Thank you. I'll break it to the envelope gently. It was braced for worse.

**HeldPays** · at the door · v1

- Worth asking. Full price, then. It's all fives. I counted them on the bus, which I don't recommend.

**HeldLeaves** · at the door · v1

- Then I'll go and sit in my car. It doesn't run. It's where I do my thinking. Goodnight.

**TooExpensive** · at the door · v1

- {Price}? I rebuilt a gearbox for less. It was 1994 and it was the county's gearbox. But still.

**Thanks** · at the door · v1

- Thank you. You're the most dependable person in my life. That's not a compliment to my life.
- Thank you. I'm going to lean here one more minute. It isn't you. It's the four flights back down.
- Thank you. I'll walk home past the depot. It isn't on the way. It's never been on the way.
- Thank you. I've written you on the calendar. You're the only thing on it that isn't trash day.
- Thank you. You opened the door like you expected me. I'm going to think about that on the bus.

**Thanks_Again** · at the door · v1

- Thank you. That was my errand for today. I had one errand and I did it well.
- Thank you. All fives again. I ask for them specially. The woman at the bank has stopped asking why.

**LightBag** · at the door · v1

- Small question. I have a scale in my pocket. I'd rather not introduce the two of you. Is this bag light?
- I don't like to say it. The bag's a little shy. I'll weigh it at home and hope I owe you an apology.
- This one's light. I held a lot of bolts in thirty years. The hand knows. The hand is rarely thanked.
- It feels under. I could be wrong. I was wrong in 1996, about a fan belt. That felt different.
- A little light, I think. I'm not upset. I'd rather hear it from you than from the scale. The scale gloats.
- Is this the whole bag? I ask because the envelope was the whole envelope.

**Push_ShortOnCash** · at the door · v1

- Could you do {OfferPrice}? My check comes Friday. Until then it's me and the soup.
- I've turned the envelope inside out. It says {OfferPrice}. My check lands Friday.
- I get paid Friday. I'm telling you like it's news. Would {OfferPrice} see us through?

**Push_Regular** · at the door · v1

- I keep coming back. My shoes know the way on their own now. Would you do {OfferPrice} for the shoes?
- The man at the bus stop used to ask where I'm off to. Now he just says your door. So, {OfferPrice}?
- I've got a favorite step on your stairs now. I rest on it. Does a man with a step get {OfferPrice}?

**Push_LooksSmall** · at the door · v1

- It looks small to me. I've got my good glasses on and everything. Would you take {OfferPrice}?
- I've packed a lot of lunches in my time, and that's a small one. Would {OfferPrice} be fair?
- Next to my hand that isn't much of a bag, and I have ordinary hands. I'd say {OfferPrice}.

**Push_LastWasLight** · at the door · v1

- About the last bag. It was light, and I've been thinking about it since. Could it be {OfferPrice}?
- Last time came up short. I've been very brave about it. I'd like to be brave at {OfferPrice}.
- Not to rake anything up, but the last one was a bit thin. {OfferPrice} today?

**Push_NotAsGood** · at the door · v1

- This isn't the one from last time, is it? Last time's smelled like it had prospects. {OfferPrice}?
- The last one was like a new bus. This one's a bus that's been around. I'd go {OfferPrice}.
- I don't want to hurt its feelings, so I'll whisper. The other one was nicer. {OfferPrice}?

**Push_RoundBills** · at the door · v1

- I've only got tens. The woman at the bank was out of fives and seemed happy about it. {OfferPrice}?
- It's all tens today. I don't care for them. They're fives that think they're better. {OfferPrice}?
- My envelope's nothing but tens, and I can't bring myself to tear one. Call it {OfferPrice}?

**ThinBag** · at the door · v1

- I can see the bottom of this one from the top. I'll pay {OfferPrice} for what made it in.
- There's mostly bag here. I'll give you {OfferPrice} for the part that isn't bag.
- Even my knee can tell this is short, and it mostly does weather. {OfferPrice} for what's here.

**NoExtra** · at the door · v1

- Oh, no, thank you. Just what I ordered. The envelope wasn't told about any more.
- That's kind, but I'll stick to what I asked for. My back and I agreed on it at home.

**GotDiscount** · at the door · v1

- Really? Thank you. I had a whole second argument ready, about my hip. I'll save it.
- Thank you. That's very decent of you. I'm going to tell the soup about this.

**Push_ShortOnCashText** · phone text · v1

- My check comes Friday and today isn't helping. Could it be {OfferPrice}? - Lenny
- Before you fill it, I should say I get paid Friday, not before. Would {OfferPrice} do? - Lenny

**Push_RegularText** · phone text · v1

- I looked back through my phone and it's mostly you. Could that be worth {OfferPrice}? - Lenny
- As someone you no longer have to ask "Lenny who?", may I suggest {OfferPrice}? - Lenny

**Push_LastWasLightText** · phone text · v1

- Thank you for the yes. The last one was light, though. Would {OfferPrice} make us square? - Lenny
- One more thing, typed slowly. Last time's bag was short. I propose {OfferPrice} today - Lenny

**PushMetInMiddle** · phone text · v1

- {MiddlePrice} it is. Halfway suits me. It's where I stop on your stairs anyway - Lenny

**PushHeldPays** · phone text · v1

- All right, what we said. It was worth a bit of thumb. I'll see you at the door - Lenny

**PushHeldLeaves** · phone text · v1

- I'll leave it this time. I've got a can of soup here that has never once held firm - Lenny

**LightBagHome** · phone text · v1

- I put it on the scale at home. Then I took it off and put it on again, gently. Still light - Lenny
- Hello. I've weighed your bag on the kitchen table, under the good lamp. It's short - Lenny
- I read the scale with my reading glasses, then without. It's light both ways. I was rooting for you - Lenny
- At home it came up short. I've checked my pockets and both slippers. It isn't there - Lenny

**HeavyBag** · phone text · v1

- The bag was generous. I noticed. I'm telling everyone at the bus stop - Lenny
- I weighed it. Then I weighed a can of soup to check the scale. The scale is fine. You were generous. Thank you - Lenny
- There was extra in the bag. I assume on purpose. If not, please don't tell me. I've already been pleased - Lenny
- The scale said over. It has never said over. It's been in the family since before the argument - Lenny
- Somebody put in more than I paid for. People have given me extra before, but it was usually advice - Lenny
- The bag was heavy. I'd like to pay the difference in fives. I only have the one five. So thank you instead - Lenny

**NoAnswer** · phone text · v1  
*Sent when a regular gives up knocking because nobody opened the door, so a missed knock is never silent.*

- I knocked. Then I did the knock. Nothing. I'll try another day - Lenny
- I did the knock twice. Then I waited about the length of one bus. Then I went. The knock was fine both times - Lenny
- I was at your door. I told it I'd come back. It's a good listener, your door - Lenny
- I knocked and stood there holding the soup. The soup got heavier. I'll come again when it's lighter - Lenny
- You weren't in. That's allowed. I've written it on the envelope so I don't take it personally - Lenny
- Four flights up, four down, and I didn't see you. My knee would like that noted. I am fine - Lenny

**Waiting** · phone text · v3

- I'm outside. It's cold. I'm not complaining. I'm describing - Lenny

**GaveUp** · phone text · v3

- I waited. Then I went home. Then I watched a show about people who wait - Lenny
- I knocked for a good while. Your neighbor's cat came out to look at me. We agreed it was sad - Lenny

**LowQuality** · phone text · v4

- The {ProductName} was weak. Like decaf. I respect the effort - Lenny

**AsksCredit** · phone text · v3

- Could you put this one on the book? {Amount}, around {Time}. The 1st is coming. It always comes - Lenny
- I'm a little short. Only on money. Otherwise I'm average height. {Amount} around {Time}, on the book? - Lenny

**CreditRefused** · phone text · v3

- Understood. I'll find a way. I'm resourceful. I once fixed a bus with a shoelace - Lenny

**OrderAfterLightBag** · phone text · v3

- Hello it's Lenny. {Amount} around {Time}. I weighed the last one. I'm not saying anything. I'm saying I weighed it - Lenny
- {Amount} around {Time} please. The last one came to {MemoryWeight} on my scale. My scale was a wedding gift. It has never lied to me - Lenny

**OrderAfterLate** · phone text · v3

- {Amount} around {Time} please. I'll bring a folding chair this time. For the hallway. In case - Lenny
- {Amount} around {Time}. Last time you took {MemoryMinutes} minutes to open. I used them to think about my life. Please be quicker - Lenny

**OrderAfterCredit** · phone text · v3

- {Amount} around {Time}? I'm bringing what I owe you too. I counted it twice. Then once more for luck - Lenny

**OrderAfterGoodBag** · phone text · v3

- Hello it's Lenny. The last one was very good. I told my plant about it. I don't have a plant. {Amount} around {Time}? - Lenny

**OrderAfterPriceRise** · phone text · v3

- {Amount} around {Time} please. I see the price went up. Everything goes up. Except me, in the mornings - Lenny

**DoorAfterLightBag** · at the door · v3

- It's Lenny. I brought my own scale. That's a joke. It's in my pocket. That part isn't a joke.
- It's Lenny. I had a light week. I'm hoping for a regular-sized one.

**DoorAfterLate** · at the door · v3

- It's Lenny. Last time I stood out here a long while. I learned a lot about your hallway.

**DoorAfterCredit** · at the door · v3

- It's Lenny. I've got what I owe you. It's mostly fives. I've been saving fives.

**DoorAfterGoodBag** · at the door · v3

- It's Lenny. The last bag was so good I wrote you a review. In my head. Five stars.

**Tip** · at the door · v3

- Keep the change. I don't know how much change there is. Keep it anyway.
- That's a tip. I've always wanted to say that. That's a tip.
- There's a little extra in the envelope. I wrote "extra" on it so you'd know it wasn't an accident.

**OrderWindow** · phone text · v3

- {Amount} please, any time between {WindowStart} and {WindowEnd}. I'll be the one knocking - Lenny

**Order** · phone text · v3

- The bus was late today. I fixed buses for thirty years, so I took it personally. {Amount} around {Time} please - Lenny
- I told myself I'd wait a few more days. I'm not a good listener. {Amount} around {Time} - Lenny

**Order_Wary** · phone text · v3

- Hello. {Amount} around {Time}, if you're in. If you're not in, that's all right too. I'd just like to know which - Lenny
- {Amount} around {Time} please. I'm keeping my hopes at a medium height - Lenny

**Order_Loyal** · phone text · v3

- Hello, friend. I'm allowed to say that now. I checked with myself. {Amount} of the {ProductName} around {Time} please - Lenny
- {Amount} around {Time}? I told the pharmacist about you. Only that you're punctual. She was impressed - Lenny
- Good day. {Amount}, {Time}. I'm bringing you a sandwich. It's not payment. It's a sandwich - Lenny

**DoorHello_Wary** · at the door · v3

- It's Lenny. I did the short knock. The full knock is for when things are good.
- It's Lenny. I brought a magazine, in case I'm out here a while.

**DoorHello_Loyal** · at the door · v3

- Knock knock. Knock. I added a little flourish at the end. You've earned a flourish.
- It's your favorite customer. Or it's Lenny. I'm hoping it's both.

**Thanks_Wary** · at the door · v3

- Thank you. I'll look at it under a good light, if that's all right. It's not personal. It's a little personal.

**Thanks_Loyal** · at the door · v3

- Thank you. My sister asked who my friends are. I said you. She asked for a second one. I'm working on it.
- You're good people. I've met a lot of people. I've been on a lot of buses.

**LightBag_Wary** · at the door · v3

- This is light. I was hoping it wouldn't be. I said so to the stairs on the way up.

**LightBag_Loyal** · at the door · v3

- This one's light. You're usually so good. Are you eating? You can tell me.

**HeavyBag_Wary** · phone text · v3

- The bag was heavy. I weighed it three times. I thought the scale was trying to cheer me up - Lenny

**BadBatch** · phone text · v3

- My chest doesn't feel right. I think it was the bag. I'm running hot. I'm going to lie on the floor for a bit. The floor is cool - Lenny

**StopsTexting** · phone text · v3

- This is Lenny. I won't be coming by anymore. I found a fellow two stops down. He answers the door. I hope you do all right. I mean that - Lenny

**AsksCredit_Loyal** · phone text · v3

- {Amount} around {Time}, on the book? You've never made me feel bad about asking. That's why I'm asking you - Lenny

**CreditRefused_Loyal** · phone text · v3

- That's fair. You've been good to me. I'll ask the couch. The couch has come through before - Lenny

**OrderAfterLightBag_Wary** · phone text · v3

- {Amount} around {Time}. I'm bringing the scale. I've named it Justice. Please don't make me use Justice - Lenny

**OrderAfterLightBag_Loyal** · phone text · v3

- {Amount} around {Time}? The last one was a little light. I know it was an accident. I told the scale it was an accident - Lenny

**DoorAfterLightBag_Wary** · at the door · v3

- It's Lenny. I'd like to hold the bag a minute before I pay. I'm good at holding things.

**DoorAfterLightBag_Loyal** · at the door · v3

- It's Lenny. I forgive you for the light one. I decided on the bus. It was a long bus ride.

**OrderAfterGoodBag_Wary** · phone text · v3

- {Amount} around {Time}. The last bag was very good. I'm still a little nervous. Both things are true - Lenny

**OrderAfterGoodBag_Loyal** · phone text · v3

- {Amount} around {Time} please. I told the whole bus stop about that last bag. One man clapped. It may have been unrelated - Lenny

**OrderAfterSample** · phone text · v3

- The little one you gave me was very good. I had it at home, with a sandwich. {Amount} around {Time} please, the paid kind - Lenny

**OrderAfterSample_Wary** · phone text · v3

- {Amount} around {Time}. Thank you for the free one. I looked for the catch. I'll keep looking - Lenny

**OrderAfterSample_Loyal** · phone text · v3

- {Amount} around {Time}? Nobody gives me free things. My bank gave me a pen once. Yours was better - Lenny

**DoorAfterGoodBag_Wary** · at the door · v3

- It's Lenny. The last bag was good. I'm trying not to get used to it.

**DoorAfterGoodBag_Loyal** · at the door · v3

- It's Lenny. I brought you a tomato. It's from a neighbor. The last bag deserved a tomato.

**OrderAfterLate_Wary** · phone text · v3

- {Amount} around {Time}? My knee can do about ten minutes of hallway. After that it makes its own decisions - Lenny

**OrderAfterLate_Loyal** · phone text · v3

- {Amount} around {Time}. No rush on the door. I know you get busy. Rush a little, though - Lenny

**DoorAfterLate_Wary** · at the door · v3

- It's Lenny. I told the cat next door I'd be out here a while. He didn't look surprised.

**DoorAfterLate_Loyal** · at the door · v3

- It's Lenny. Take your time. I've got a crossword. Seven letters, starts with H. Might be "hallway."

**OrderAfterMissed** · phone text · v3

- I came by last time and nobody answered. I'm going to try again, because I'm an optimist. {Amount} around {Time}? - Lenny
- {Amount} around {Time} please. If you could be home. That's the main thing I'm asking. The bag is second - Lenny

**OrderAfterMissed_Wary** · phone text · v3

- {Amount} around {Time}. Please only say yes if you mean it. I can take a no. I can't take the stairs for nothing - Lenny
- My knee has asked me to check that you'll be in this time. {Amount} around {Time} - Lenny

**OrderAfterMissed_Loyal** · phone text · v3

- You weren't in last time and I worried. Are you all right? If you're all right, {Amount} around {Time} please - Lenny

**DoorAfterMissed** · at the door · v3

- It's Lenny. I'm knocking with low expectations. Surprise me.

**DoorAfterMissed_Wary** · at the door · v3

- It's Lenny. I'll count to a hundred. I've gotten good at it, out here.

**DoorAfterMissed_Loyal** · at the door · v3

- It's Lenny. You missed me last time. I mean you weren't in. I'm hoping the other one is true too.

**OrderAfterNoReply** · phone text · v3

- I sent you a message before. I think it got lost. Or you did. {Amount} around {Time}? - Lenny

**OrderAfterNoReply_Wary** · phone text · v3

- This is Lenny. You didn't write back last time. I'm writing anyway. It's what I do. {Amount} around {Time}? - Lenny

**OrderAfterNoReply_Loyal** · phone text · v3

- You didn't answer last time. I assume the phone was in the couch. Mine is usually in the couch. {Amount} around {Time}? - Lenny

**OrderAfterPriceRise_Wary** · phone text · v3

- {Amount} around {Time}. The new price is a lot of fives. I have a finite number of fives - Lenny

**OrderAfterPriceRise_Loyal** · phone text · v3

- {Amount} around {Time}. I saw the new price. You're worth it. I'm not sure I am, but you are - Lenny

**OrderAfterCredit_Wary** · phone text · v3

- {Amount} around {Time}? I know I still owe you. I haven't forgotten. I forget birthdays, but not this - Lenny

**OrderAfterCredit_Loyal** · phone text · v3

- {Amount} around {Time}. I have your money. It's in its own envelope. I wrote "NOT MINE" on it so I wouldn't spend it - Lenny

**DoorAfterCredit_Wary** · at the door · v3

- It's Lenny. I've got what I owe you. Count it if you like. I would.

**DoorAfterCredit_Loyal** · at the door · v3

- It's Lenny. Here's what I owe you, and thank you. Not a lot of people write my name down and mean it nicely.

**OrderAfterNoCredit** · phone text · v3

- {Amount} around {Time}. Cash this time. I found some in a coat. It was my coat - Lenny

**OrderAfterNoCredit_Wary** · phone text · v3

- {Amount} around {Time}. I won't ask about the book again. I'll ask about the weather. How's the weather - Lenny

**OrderAfterNoCredit_Loyal** · phone text · v3

- {Amount} around {Time}, and I'm paying. You were right to say no. I'd have said no to me - Lenny

**OrderAfterSentAway** · phone text · v3

- {Amount} around {Time}? Last time you sent me home. I assume it was a bad night. I've had those - Lenny

**OrderAfterSentAway_Wary** · phone text · v3

- I'd like {Amount} around {Time}. If you're going to send me home again, tell me now, so I can wear the comfortable shoes - Lenny

**OrderAfterSentAway_Loyal** · phone text · v3

- You sent me home last time, so I figured something was wrong. Is something wrong? If not, {Amount} around {Time} - Lenny

**DoorAfterSentAway** · at the door · v3

- It's Lenny. You sent me home last time. I went. I'm back. I'm like a boomerang with a bad knee.

**DoorAfterSentAway_Wary** · at the door · v3

- It's Lenny. I'll stand where you can see me. I don't want any trouble. I want a bag.

**DoorAfterSentAway_Loyal** · at the door · v3

- It's Lenny. If it's a bad night, just say so. We can do this tomorrow. I'd rather you were all right.

**OrderAfterWorseBag** · phone text · v3

- {Amount} around {Time}. The last one wasn't up to your usual. I didn't say anything. I'm saying it now - Lenny

**OrderAfterWorseBag_Wary** · phone text · v3

- {Amount} around {Time}. The last one tasted like a basement. I've lived in a basement. I know the flavor - Lenny

**OrderAfterWorseBag_Loyal** · phone text · v3

- {Amount} around {Time}? The last one was weak, but everyone has an off day. I had an off decade - Lenny

**OrderAfterBadBatch** · phone text · v3

- That last bag went to my chest. I was on the couch coughing so long I named the ceiling cracks. {Amount} around {Time}, please. A different batch - Lenny

**OrderAfterBadBatch_Wary** · phone text · v3

- {Amount} around {Time}. Please look at it first. I can't be sick like that again. I live alone - Lenny

**OrderAfterBadBatch_Loyal** · phone text · v3

- I was sick from the last one. I haven't told my sister where I got it. {Amount} around {Time}, if you've thrown that batch out - Lenny

**DoorAfterBadBatch** · at the door · v3

- It's Lenny. The cough finally left. It stayed longer than most of my guests.

**DoorAfterBadBatch_Wary** · at the door · v3

- It's Lenny. Before I pay, hold it up to the light for me. Please.

**DoorAfterBadBatch_Loyal** · at the door · v3

- It's Lenny. I know you wouldn't do it on purpose. I've been telling myself that.

**HighQuality** · phone text · v4  
*Shown after a sale of Loud or Exotic. LOL means lots of love.*

- The {ProductName} is very good. I stood in my kitchen and said so out loud. Nobody was there. LOL - Lenny

**NewProduct** · phone text · v4  
*The first time there's a second product to buy.*

- You have a new one. {ProductName}. I'll miss the old one. I said that about buses too - Lenny

**RoomNoticed** · at the door · v5  
*Said through the gap the first time there's something new in sight.*

- You changed something. I can only see four inches of it, but it's a nicer four inches.

**WhileOut** · phone text · v1  
*Waiting for a player who was away a real day, when nobody was going to order (browser game).*

- Hello. No order. I only wanted to report that the number nine was on time. I've written it down - Lenny
- Hello. I sat on the bench across from your building for a bit. It's a very good bench. No need to reply - Lenny
- I found a button on the bus. It isn't yours or you'd have said. I'm keeping it safe - Lenny

**PersonalRare_OwnHarvest** · at the door · v1  
*FirstHarvestSold*

- So you grew this one yourself. In my house the plants never made it. There was a budget and everything.

**Personal** · at the door · v1  
*Step 1 of 7, tell: the knock. At the door after a good sale, once, in order.*

- Two and one. That's the knock. Never one and two. One and two means something else entirely.
- Today's envelope says gas. It isn't gas money. The envelopes are not a reliable source.
- The scale in my pocket is older than you. It was a wedding present. I don't say who from.
- Two and one on the side of a bus means all clear, pull out. I did it every morning. Same bus. Same driver.
- I didn't write plant money. Bernie did. She drove the nine, labeled everything, and killed every plant we had.
- My sister gave us the scale. In '87 she told our mother I'd left school for the depot. I had. That's not the point.
- A man at the stop wanted to talk. I said I couldn't, I was expected. I've waited some time to say that.

**PersonalRare_RentDay** · at the door · v1  
*RentDay*

- I passed your landlord on the stairs with his envelopes. We nodded. Envelope people know each other.

**BudLeafy** · at the door · v4  
*Grow cycle: Rough trim, leaf on the bud*

- There's a lot of leaf on this one. I feel like I'm buying part of a salad.

**BudLoose** · at the door · v4  
*Grow cycle: Loose pale bud*

- It's a bit loose and pale, isn't it. Like me in February. Oh well.

**BudBurnt** · at the door · v4  
*Grow cycle: Brown crisp tips*

- The tips are all brown and crispy. It looks like it had a long afternoon.

**BudNoSmell** · at the door · v4  
*Grow cycle: Crumbles, faint smell*

- It went to crumbs in my fingers. I put my nose right in. Nobody home.

**BudRefused** · at the door · v4  
*Grow cycle: Grey fuzz, musty, bag refused*

- Oh, no. That's gray fuzz, and it smells like my basement. I can't take that one.

**BudSeeded** · at the door · v4  
*Grow cycle: Seeds in the bud*

- There's seeds in it. I found two just standing here. I wasn't even looking.

**BudGood** · at the door · v4  
*Grow cycle: Looks and smells right*

- Oh, look at that. And the smell came right through the gap. That's very nice.

**BudWorthLess** · at the door · v4  
*Grow cycle: Bud is worse than the asking price*

- I've had a good look, and I can do {OfferPrice}. I'm sorry. It's not you, it's the bud.

**BudWeak** · phone text · v4  
*Grow cycle: Cut early*

- I had some after my soup, then washed the pot and waited. I kept waiting. It's a very gentle one. LOL - Lenny

**BudSleepy** · phone text · v4  
*Grow cycle: Cut late*

- I sat down to tell you about it and woke up with the remote on my chest. Not strong. Just heavy - Lenny

**BudHarsh** · phone text · v4  
*Grow cycle: Dried too fast*

- I coughed so long the neighbor knocked on the wall. I knocked back. Then I coughed again - Lenny

**BudUncured** · phone text · v4  
*Grow cycle: Fine, a bit harsh*

- It was perfectly all right. A little scratchy going down. I had a glass of water and then another - Lenny

**BudSmooth** · phone text · v4  
*Grow cycle: Cured well*

- I didn't cough once. I sat by the window expecting to, with the water ready. Very smooth. LOL - Lenny

**BudSeeded** · phone text · v4  
*Grow cycle: Seeds, heard while smoking. About one in every gram or two*

- One popped while I was smoking and I spilled my tea. I've got three of the seeds in a saucer now - Lenny

**BudGreat** · phone text · v4  
*Grow cycle: Everything right*

- I want to say this properly. It smelled lovely, it went down easy, and I've no complaints. None. LOL - Lenny

**BudWeak_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: cut early*

- It's very mild. I let a bus out of the depot a day early once, and it got as far as the gate. Was this one picked early? - Lenny

**BudSleepy_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: left on the plant too long*

- It isn't strong, it's heavy. If I'm left sitting too long I seize up as well. Was this one left on the plant a while? - Lenny

**BudHarsh_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: dried by a lamp or in a hurry*

- My throat has filed a complaint. It tastes green, too. Was this dried next to a lamp, or only in a hurry? - Lenny

**BudNoSmell_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: hung too long*

- Oh, it's gone to crumbs, and there's hardly any smell. Did it hang too long? I have shirts like that.

**BudUncured_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: little or no time in a jar*

- It was all right, only a touch scratchy. My soup's the same on the first day. Did this one get any time in a jar? - Lenny

**BudSmooth_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: the wait in the jar*

- Smooth as a new gearbox, and I've met some gearboxes. Did you leave this in a jar a while? It was worth it - Lenny

**BudSeeded_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night. Goes before any other remark*

- There's seeds in it. Was there a light on it at night? We had a cactus that never forgave us for that.

**BudAiry** · at the door · v4  
*Grow cycle: Nights broken, male flowers picked: airy bud with leaf grown through it*

- It's mostly air, isn't it, with little leaves growing up through it. Like a hedge somebody gave up on.

**BudAiry_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night*

- It's very airy, and there's leaves growing up the middle. Was a light left on at night? I'm no good after that either.

**BudRefused_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: packed together wet*

- Oh dear, that's gray fuzz. Was it packed in together wet? I lost a good coat that way. I'll have to pass.

**BudJarDamp** · at the door · v4  
*Grow cycle: Jarred damp: a sharp smell, ammonia, and not mold yet*

- Ooh, that's sharp. Like window cleaner. I can't see anything wrong with it. It's only my nose that objects.

**BudJarDamp_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: shut away wet*

- That's a sharp smell, like window cleaner. Was it shut in a jar wet? My lunchbox used to do that.

**BudOverfed** · phone text · v4  
*Grow cycle: Overfed: it crackles and tastes of chemicals*

- It crackled away like my old radio, and it tasted the way the depot floor smells. I had a mint - Lenny

**BudOverfed_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: too much from the bottle*

- It crackles, and there's a taste of chemicals. Did it get too much plant food? I'm the same with the salt - Lenny

**BudUsual** · phone text · v4  
*Grow cycle: The usual: the stash jar, or bud that is just like it*

- I got home, sat down and had a little. Same as always. I like things that are the same as always - Lenny

**BudUnderpriced** · at the door · v4  
*Grow cycle: Asked less than the bud is worth to them. Said once the bag is theirs*

- {Price}? I brought more fives than that. I shouldn't have said so, should I. It's a lovely one.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- Hello it's Lenny. Walt and Big Ed want to go in with me. {Amount} at {Time} please. They're good for it. I did their brakes - Lenny

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- Hello. The whole Thursday table is in. That's six people and one Lenny. No. Six with me. {Amount} at {Time} please - Lenny

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- Hello it's Lenny. {Amount} at {Time} this time. The last one came up short when we split it. Big Ed was polite about it. It was awful - Lenny

**Sharing_Half** · at the door · v6  
*Who a half is for: Walt and Big Ed from the depot. Taking the bag, once.*

- I made an envelope for Walt and one for Big Ed. For once the envelopes say what's in them. I don't care for it.

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: the Thursday card table. Taking the bag, once.*

- We'd stopped the Thursday game for a while. It's back. Six of us and seven chairs. Nobody moves the seventh.

**AskedTooMuch** · at the door · v4  
*Asked more than their most: they name their usual price*

- No, no. I know what a bag costs on these stairs. {OfferPrice}. That's the real number.

### Kai

**FirstOrder** · phone text · v1

- yo it's kai. word is you got something now?? we got laid off by the same robot so i get first dibs. one bag, {Time}?

**Order** · phone text · v1

- yo u open? need {Amount}. maybe more. no. {Amount}. {Time}
- is the {ProductName} back. asking for a friend. the friend is me. {Amount}, {Time}
- {Amount} pls. i'll be there at {Time}. or a little after. i'll be there
- u know what i miss. the tape gun. don't tell anybody. {Amount}, {Time}
- it's basically payday. it's this week. that counts. {Amount}, {Time}, before i buy something dumb
- bike chain came off by the viaduct. fixed it with my hands. don't shake my hand. {Amount}, {Time}
- u got anything that smells like fruit. any fruit. i'm not picky i'm just specific. {Amount}, {Time}
- {Amount}, {Time}? i'll knock 3 times so u know it's me. everybody knocks 3 times. i'll knock 3 times better
- yo. {Amount}. {Time}. that's the whole text. i had a joke but i'm saving it for the door

**Declined** · phone text · v1

- all good. tomorrow tho? i can do tomorrow. i can do any tomorrow
- dry?? its ok. text me the SECOND
- no stress. im telling ppl ur worth the wait
- np. i'll go ride around. that's not sad it's cardio
- all good. if u ever need somebody to go get stuff i have a bike and no plans. just saying
- that's fine. even the vending machine at the warehouse ran out. b4 was always out. i loved b4
- ok. i'm not sad. i typed a sad thing and deleted it. this is the second draft
- copy. is copy a thing people say. i'm saying it. copy

**OfferTakes** · phone text · v1

- works. it was gonna be half my friends anyway
- say less. small bag still a W. see u same time
- yea ill take it. some is literally infinity times more than none. i did the math

**OfferWaits** · phone text · v1

- nah ill hold out for a real one
- all love but ill wait for the full one. im practicing patience. day one. going ok
- nah im good for now. hit me when the whole thing's there. no beef, not even a little

**DoorHello** · at the door · v1

- it's kai. the chain thing still gets me. so professional
- it's me. i sat down already. take ur time. the floor out here is actually pretty good
- it's me. took the stairs two at a time. three at a time once. that one was a mistake
- yo it's kai. i'm starving. don't feed me. i'm just reporting it
- it's kai. i ring buzzers all day and nobody talks. so heads up. i'm gonna talk
- open up. i locked the bike to ur railing. and the other railing. it's got trust issues
- it's kai. i practiced a cool way to say hi on the stairs. forgot it on the last step. hi

**Haggle** · at the door · v1

- {OfferPrice}? family discount. we're basically family. we got laid off by the same robot
- {OfferPrice}? i'd say employee discount but neither of us is an employee
- ok hear me out. {OfferPrice}. and i owe u a favor. i'm great at favors. i'm fast and i have a bike
- {OfferPrice}? that's what's left after the bike took its cut. the bike always takes a cut
- {OfferPrice}. i did the math on the stairs. then i did it again and got more. so let's go with the first one
- can u do {OfferPrice}. i'll sit here and look sad. i'm already sitting. so halfway there

**MetInMiddle** · at the door · v1

- {MiddlePrice}. deal. this is how business works right? i've seen movies

**HeldPays** · at the door · v1

- ok ok. full price. for the robot survivors fund

**HeldLeaves** · at the door · v1

- ok no. it's fine. i'm fine. i got another guy. i don't got another guy. bye

**TooExpensive** · at the door · v1

- {Price}?? i got laid off. YOU got laid off. we were there

**Thanks** · at the door · v1

- ur the goat. not a real goat. that would be weird
- W. see u tomorrow. probably not tomorrow. see u tomorrow tho
- W. best part of my day. the rest of my day was somebody yelling a gate code at me
- say less. ok i'm gonna say a little more. thanks. ok that's it
- thanks. gonna go eat tacos about it. u can't leave so i'll describe them later

**Thanks_Again** · at the door · v1

- thanks. u ever notice u never mess up an order. i mess up like one in ten. one in eight
- we're good at this. u at this part. me at the showing up part. that's a team

**LightBag** · at the door · v1

- uh this feels light? not accusing. just vibes. light vibes
- this feels kinda light? i'm gonna laugh so it's not weird. ha. ok it's still weird
- is this light or am i hungry. stuff feels light when i'm hungry. no. it's light
- it's a little under i think. it's cool. you'd tell me if it was on purpose right. you'd tell me
- ok this is light. i'm not mad. i'm doing the thing where i talk fast. u know the thing. anyway
- feels short. it's fine. my scale at home is for pasta so who knows. it knows. it's pretty good

**Push_ShortOnCash** · at the door · v1

- i get paid wednesday and i'm between moneys rn. {OfferPrice}?
- payday's wednesday. i checked a bunch of times. still wednesday. {OfferPrice} for now?
- real talk it's me and a granola bar till wednesday. the bar's not on the table. {OfferPrice}?

**Push_Regular** · at the door · v1

- i'm here so much i know which stair squeaks. squeaky stair price? {OfferPrice}
- who's ur best customer. don't answer. just say {OfferPrice}
- i should have a punch card by now. u don't do punch cards. so {OfferPrice} and we pretend it's full

**Push_LooksSmall** · at the door · v1

- hold on. that's the whole thing? looks small from down here. {OfferPrice}?
- i taped boxes for a year. i know a small one when i see it. {OfferPrice}?
- no offense to the bag but it's kinda tiny. like a sample of a bag. {OfferPrice}?

**Push_LastWasLight** · at the door · v1

- so about last time. it was light. i been rehearsing this on the bike. {OfferPrice}?
- not to bring up history but history weighed less than it should. {OfferPrice}?
- u owe me a little from last time. not a lot. {OfferPrice} and we're even

**Push_NotAsGood** · at the door · v1

- the last one smelled like a fruit cup. this one smells like the cup. {OfferPrice}?
- this isn't last time's stuff. last time's had a whole personality. {OfferPrice} for the new guy?
- it's fine. last one was way better than fine. this is regular fine. {OfferPrice}?

**Push_RoundBills** · at the door · v1

- all i got is tens. the machine only speaks ten. call it {OfferPrice}?
- i only have tens and i don't wanna watch u do subtraction. {OfferPrice} flat?
- it's tens all the way down in this pocket. no little guys. {OfferPrice}?

**ThinBag** · at the door · v1

- there's so much air in this bag. i didn't order air. {OfferPrice} for the rest
- ok even i can see that and i lose stuff in my own hoodie. {OfferPrice} for what's in there
- this bag skipped lunch. i'll pay {OfferPrice} for what's left of it

**NoExtra** · at the door · v1

- nah just what i ordered. my money's already spoken for. it was very clear
- ooh tempting. no. i said one amount and for once i'm sticking to a thing

**GotDiscount** · at the door · v1

- wait fr? that's a yes? i had so much more speech. ok thank u
- ur a legend. i'm gonna tell nobody. ok one guy. the guy is also me

**Push_ShortOnCashText** · phone text · v1

- ok so i looked at my money after. payday's wednesday. could it be {OfferPrice}?
- heads up i don't get paid till wednesday. can we do {OfferPrice}? i'll bring my best knock

**Push_RegularText** · phone text · v1

- scrolled up in our chat. it goes forever. that's history. history gets {OfferPrice} right?
- as ur most regular guy (unconfirmed) i am requesting {OfferPrice}

**Push_LastWasLightText** · phone text · v1

- cool see u. also last one was light so like {OfferPrice} this time?
- oh wait before u fill it. last bag was short. {OfferPrice} and we never speak of it

**PushMetInMiddle** · phone text · v1

- {MiddlePrice} yeah. u moved, i moved. we're basically a moving company

**PushHeldPays** · phone text · v1

- worth a shot. what we said it is. see u at the knock

**PushHeldLeaves** · phone text · v1

- all good i'll skip this one. i got plans. the plan is lying on the floor

**LightBagHome** · phone text · v1

- so i got home and checked it. light. i checked the floor, my sock, the bike. still light
- my scale says ur bag was light. i tared it and everything. i learned tare for this
- weighed it at home. it's under. i asked my neighbor to look too. they agreed and then left
- not mad. weighed it. it's short. i'm typing this slow so u know i'm serious

**HeavyBag** · phone text · v1

- yo this is over. weighed it on the kitchen scale twice. three times. u did that on purpose right
- yo. bag was over. u didn't have to. now i gotta be a better customer. i'll knock nicer or something
- extra?? for me?? i checked the bag for a note. there's no note. i'm counting it as a note
- weighed it. heavy. i stood in my kitchen and said thank you out loud. to nobody. so i'm saying it here
- that bag was fat. i owe u one. put it on my tab. i don't have a tab. start a tab that's just favors
- W bag. big W. this is what i mean when i say us

**NoAnswer** · phone text · v1

- knocked 3 times. then 3 more. that's 6. 7 with the one i did with my foot. text me when ur around
- yo i knocked. then i knocked quieter in case loud was the problem. it wasn't. hit me up
- came by. no answer. waited ten min. twelve. met ur hallway cat. we're not friends yet
- missed u. it's fine. gonna go bring a burrito to somebody who also won't open the door
- no answer so i left. then came back. then left for real. if u heard two sets of knocks that was both me
- you ok? not asking as a customer. just asking. text me

**Waiting** · phone text · v3

- yo i'm outside. ur hallway is spooky

**GaveUp** · phone text · v3

- waited like 20 min. u good? text me
- ok i left. i met ur whole hallway tho. mostly a cat

**LowQuality** · phone text · v4

- ngl this batch is mid. still love u

**Referral** · phone text · v3

- my boy tobes wants ur number. he's like me but taller. i already gave it to him so this is more of an announcement
- so tobes has ur number now. i know. he asks a lot of questions. it's not a cop thing it's a tobes thing

**AsksCredit** · phone text · v3

- {Amount} {Time}? can u spot me til payday. i'm good for it. i'm good for most things

**CreditRefused** · phone text · v3

- fair. the robot took my job and now this. jk. all good

**OrderAfterLightBag** · phone text · v3

- {Amount} {Time}? full weight this time pls. i weighed the last one on my kitchen scale. it's a food scale but still
- {Amount} {Time}. last one was {MemoryWeight} on my scale btw. i wrote it down. i don't write anything down

**OrderAfterLate** · phone text · v3

- {Amount} at {Time}. and maybe open the door in the first five minutes this time lol. ur hallway cat judged me
- {Amount} {Time}? last time it took u {MemoryMinutes} min to get to the door. it's one room. how

**OrderAfterCredit** · phone text · v3

- {Amount} {Time}? got ur money from last time too. told u i'm good for it

**OrderAfterGoodBag** · phone text · v3

- last one was crazy good. {Amount} {Time}? the exact same thing pls

**OrderAfterPriceRise** · phone text · v3

- {Amount} {Time}. saw the price went up. inflation got u too huh

**DoorAfterLightBag** · at the door · v3

- it's kai. not saying anything about last time. ok i'm saying a little
- it's kai. did some math about that last bag. i hate math. that's how light it was

**DoorAfterLate** · at the door · v3

- it's kai. i timed u last time. not mad. i just know the number

**DoorAfterCredit** · at the door · v3

- it's kai. brought what i owe u. we're square after this. square-ish

**DoorAfterGoodBag** · at the door · v3

- it's kai. been thinking about the last bag all week. that's normal right

**Tip** · at the door · v3

- keep a little extra. for the robot survivors fund
- that's for u. don't argue. i had a good route today
- keep it. ur the only place i tip besides the taco truck

**OrderWindow** · phone text · v3

- {Amount}? i'm around like {WindowStart} to {WindowEnd}. after that i'm a pumpkin

**Order** · phone text · v3

- yo. {Amount} at {Time}? i biked four sandwiches across town today and nobody tipped
- {Amount} {Time}? my app gave me a gold star today. it's not worth anything. i asked

**Order_Wary** · phone text · v3

- hey. {Amount} at {Time}? if ur around. no worries if not. some worries
- {Amount} {Time}. keeping it simple today

**Order_Loyal** · phone text · v3

- yoooo it's ur favorite. {Amount} at {Time}. u don't even have to say it
- the robot fired us and now u run a business and i know the owner. who won. {Amount} {Time}?
- {Amount} at {Time} pls. also u up for tacos sometime? no business. just tacos

**DoorHello_Wary** · at the door · v3

- it's kai. just the bag today
- it's kai. u good? we good? ok

**DoorHello_Loyal** · at the door · v3

- it's me. i did lenny's knock. it felt right
- delivery for u. it's me. i'm the delivery

**Thanks_Wary** · at the door · v3

- ok. thanks. i'm gonna weigh it tho

**Thanks_Loyal** · at the door · v3

- ur a real one. i tell everybody. i mean i tell nobody. i tell like two people
- remember when our whole job was tape? look at us now

**LightBag_Wary** · at the door · v3

- nah come on. this is light. i can feel it and i carry bags for a living

**LightBag_Loyal** · at the door · v3

- hey this one's a little light? u never do that. long day?

**HeavyBag_Wary** · phone text · v3

- wait this was heavy. is this an apology. i accept

**BadBatch** · phone text · v3

- yo that bag was BAD bad. i've been coughing since last night. did u look at it before u sold it to me

**StopsTexting** · phone text · v3

- hey. i'm gonna stop coming by for a while. it's not the robot thing. it's the other things. take care of urself ok

**AsksCredit_Loyal** · phone text · v3

- {Amount} {Time}? and can u spot me. ur the only person i'd ask. i asked two other people first but ur the only one i MEANT it with

**CreditRefused_Loyal** · phone text · v3

- no yeah that's fair. i wouldn't spot me either and i love me

**Referral_Loyal** · phone text · v3

- i told tobes ur the best in the building. he said what building. i said exactly. anyway he's gonna text u

**OrderAfterLightBag_Wary** · phone text · v3

- {Amount} {Time}. if it's light again i'm gonna be so normal about it. i'm not gonna be normal about it

**OrderAfterLightBag_Loyal** · phone text · v3

- {Amount} at {Time}? last one was a lil light but i know u. u probably sneezed

**DoorAfterLightBag_Wary** · at the door · v3

- it's kai. i'm gonna check it this time. sorry. not that sorry

**DoorAfterLightBag_Loyal** · at the door · v3

- it's kai. last one was light so u owe me a good one. i'm kidding. i'm like half kidding

**OrderAfterGoodBag_Wary** · phone text · v3

- ok that last bag was actually really good?? {Amount} {Time}. do that again and we're fine

**OrderAfterGoodBag_Loyal** · phone text · v3

- not saying i wrote a song about the last bag. it's called {ProductName}. it's short. {Amount} at {Time}?

**OrderAfterSample** · phone text · v3

- ok the free one was so good i got mad about it. {Amount} {Time}?

**OrderAfterSample_Wary** · phone text · v3

- {Amount} {Time}. the free one was good. i know what ur doing. it's kind of working

**OrderAfterSample_Loyal** · phone text · v3

- that little freebie?? i showed someone the empty bag. {Amount} at {Time} pls

**DoorAfterGoodBag_Wary** · at the door · v3

- it's kai. that last one was good. see? we can do this

**DoorAfterGoodBag_Loyal** · at the door · v3

- it's kai. last bag was legendary. i used the word legendary at work. nobody asked

**OrderAfterLate_Wary** · phone text · v3

- {Amount} {Time}. pls be quick at the door. i leave my bike outside and this street is this street

**OrderAfterLate_Loyal** · phone text · v3

- {Amount} at {Time}. no stress on the door. i'll just be out there being friends with the cat

**DoorAfterLate_Wary** · at the door · v3

- it's kai. starting the timer. i'm kidding. it's started tho

**DoorAfterLate_Loyal** · at the door · v3

- it's kai. take ur time. i got snacks this time

**OrderAfterMissed** · phone text · v3

- {Amount} at {Time}. and actually open the door this time lol. i stood there like a package
- yo u weren't there last time and i had like a whole bit planned. {Amount} {Time}?

**OrderAfterMissed_Wary** · phone text · v3

- {Amount} at {Time}. but like for real this time. i rode across town for a closed door
- be honest are u gonna be there. {Amount} {Time}

**OrderAfterMissed_Loyal** · phone text · v3

- u weren't home last time and i got worried. did the robot get u. {Amount} {Time} if ur alive

**DoorAfterMissed** · at the door · v3

- it's kai. round two

**DoorAfterMissed_Wary** · at the door · v3

- it's kai. i can hear ur fan so i know somebody's in there

**DoorAfterMissed_Loyal** · at the door · v3

- it's kai. if last time was a bit it was a good bit. open up

**OrderAfterNoReply** · phone text · v3

- u left me on read. ME. {Amount} {Time}?

**OrderAfterNoReply_Wary** · phone text · v3

- not gonna take the no reply personally. i took it a little personally. {Amount} {Time}

**OrderAfterNoReply_Loyal** · phone text · v3

- u didn't text back last time so i told everyone u joined a cult. {Amount} {Time}?

**OrderAfterPriceRise_Wary** · phone text · v3

- {Amount} {Time}. ngl the new price hurts. i get paid in gas money and i ride a bike

**OrderAfterPriceRise_Loyal** · phone text · v3

- {Amount} {Time}. price went up and i'm still here. that's called loyalty. put it on a shirt

**OrderAfterCredit_Wary** · phone text · v3

- {Amount} {Time}. i still owe u and i know i still owe u. bringing it

**OrderAfterCredit_Loyal** · phone text · v3

- {Amount} {Time}? got what i owe u. u spotted me when nobody else would so. yeah. anyway

**DoorAfterCredit_Wary** · at the door · v3

- it's kai. ur money first. then the bag. so it's not weird

**DoorAfterCredit_Loyal** · at the door · v3

- it's kai. got what i owe u plus a granola bar. the granola bar is interest

**OrderAfterNoCredit** · phone text · v3

- {Amount} {Time}. got real money this time. paper and everything

**OrderAfterNoCredit_Wary** · phone text · v3

- {Amount} {Time}. paying cash. not gonna ask again. we're good. we're fine

**OrderAfterNoCredit_Loyal** · phone text · v3

- {Amount} {Time}, cash. u were right not to spot me. i would've bought a skateboard

**OrderAfterSentAway** · phone text · v3

- so u sent me home last time?? was it something i said. it's usually something i said. {Amount} {Time}

**OrderAfterSentAway_Wary** · phone text · v3

- {Amount} {Time}. if it's a no just say it in text. the hallway no is rough

**OrderAfterSentAway_Loyal** · phone text · v3

- last time was weird. u ok? u can tell me. also {Amount} {Time}

**DoorAfterSentAway** · at the door · v3

- it's kai. am i allowed in the hallway today

**DoorAfterSentAway_Wary** · at the door · v3

- it's kai. don't do the thing where i walk home with nothing. that thing sucked

**DoorAfterSentAway_Loyal** · at the door · v3

- it's kai. blink twice if the landlord's in there. wait u can't blink through a door. knock twice

**OrderAfterWorseBag** · phone text · v3

- {Amount} {Time}? hoping this one's more like the good ones and less like the last one

**OrderAfterWorseBag_Wary** · phone text · v3

- {Amount} {Time}. last one was not it. i said it. somebody had to

**OrderAfterWorseBag_Loyal** · phone text · v3

- last one was kinda weak but i defended u. nobody was attacking u. {Amount} {Time}?

**OrderAfterBadBatch** · phone text · v3

- ok i'm alive. that last bag wrecked me. {Amount} {Time} but a DIFFERENT batch. please

**OrderAfterBadBatch_Wary** · phone text · v3

- {Amount} {Time}. if it's from that same batch don't even answer. i was sick for two days and i don't get sick days

**OrderAfterBadBatch_Loyal** · phone text · v3

- i know u didn't mean it but i was really sick. check it this time? {Amount} {Time}

**DoorAfterBadBatch** · at the door · v3

- it's kai. i can finish a sentence without coughing again. so that's cool

**DoorAfterBadBatch_Wary** · at the door · v3

- it's kai. show me it first. like actually show me

**DoorAfterBadBatch_Loyal** · at the door · v3

- it's kai. still ur friend. still a little wheezy

**HighQuality** · phone text · v4

- yo. YO. what did you do to it. this is the one people are gonna bring up later

**RightScent** · phone text · v4  
*Sold a scent he likes (PreferredScent in DT\_Customers).*

- this one smells like a candy store that's hiding something. MORE of this one. please

**NewProduct** · phone text · v4

- {ProductName}??? there's a SECOND one?? you have a catalog. you're a brand

**RoomNoticed** · at the door · v5

- wait. is that new. it looks like a person lives in there now

**WhileOut** · phone text · v1

- yo a pigeon followed me six blocks. we're friends now i guess
- no order. just checking the phone still works. it does. W
- made rice. didn't burn it. telling everybody

**PersonalRare_OwnHarvest** · at the door · v1  
*FirstHarvestSold*

- wait you grew this. from dirt. we used to tape boxes. now one of us makes a whole product. i'm so proud of us

**Personal** · at the door · v1  
*Step 1 of 7, tell: see you tomorrow. At the door after a good sale, once, in order.*

- i keep saying see u tomorrow. i'm not coming tomorrow. i just like how it sounds
- don't look at the square on my hoodie. it's a design choice. i designed it with a fork
- fun fact the warehouse gave me a gift card once. for helping. twenty five bucks. thirty. no it was twenty five
- the square was the warehouse logo. picked it off on the bus home. same day. took the whole ride
- the gift card was for wearing gloves with wires in them. they asked who wanted to. my hand just went up
- did u ever watch the robot tape. it does a little tear at the end. i do a little tear at the end. anyway
- the warehouse was the first place that ever gave me a locker. you could give me like a hook. i'd take a hook

**PersonalRare_LateNight** · at the door · v1  
*LateNight*

- it's so late. i was gonna say see u tomorrow but it's basically tomorrow. so. see you today

**PersonalRare_RecordPlaying** · at the door · v1  
*RecordPlaying*

- that record's on again. same one every time. respect. i can't even keep the same couch

**BudLeafy** · at the door · v4  
*Grow cycle: Rough trim, leaf on the bud*

- ok that's a lotta leaf. did it come with the whole bush

**BudLoose** · at the door · v4  
*Grow cycle: Loose pale bud*

- huh. it's kinda fluffy. and pale. ok. sure

**BudBurnt** · at the door · v4  
*Grow cycle: Brown crisp tips*

- why's the ends all crunchy. it looks toasted already

**BudNoSmell** · at the door · v4  
*Grow cycle: Crumbles, faint smell*

- dude it's dust. i can barely smell it

**BudRefused** · at the door · v4  
*Grow cycle: Grey fuzz, musty, bag refused*

- nah. it's got fuzz. smells like a wet towel. i'm not taking that

**BudSeeded** · at the door · v4  
*Grow cycle: Seeds in the bud*

- wait are those seeds. why's there seeds

**BudGood** · at the door · v4  
*Grow cycle: Looks and smells right*

- ok WOW. that smells so good. you did that??

**BudWorthLess** · at the door · v4  
*Grow cycle: Bud is worse than the asking price*

- for this one? {OfferPrice}. that's what i got for it

**BudWeak** · phone text · v4  
*Grow cycle: Cut early*

- ok it's been 20 min and i'm just. sitting here. same guy as before

**BudSleepy** · phone text · v4  
*Grow cycle: Cut late*

- not that strong but my eyelids weigh like. a lot. goodnight

**BudHarsh** · phone text · v4  
*Grow cycle: Dried too fast*

- dude my THROAT. that was like smoking a paper bag

**BudUncured** · phone text · v4  
*Grow cycle: Fine, a bit harsh*

- it's good!! little scratchy tho. like a new sweater

**BudSmooth** · phone text · v4  
*Grow cycle: Cured well*

- ok that was SMOOTH. zero coughs. i checked

**BudSeeded** · phone text · v4  
*Grow cycle: Seeds, heard while smoking. About one in every gram or two*

- something just popped. there's seeds in there. i got 2. no, 4

**BudGreat** · phone text · v4  
*Grow cycle: Everything right*

- dude. DUDE. smells good, goes down easy. that's the one

**BudWeak_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: cut early*

- 5 min, nothing. 20 min, still nothing. did you cut it early?? feels like it wasn't done yet

**BudSleepy_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: left on the plant too long*

- not even strong. just sleepy. i sat down for 1 min and it was 15. was it on the plant too long or something

**BudHarsh_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: dried by a lamp or in a hurry*

- my THROAT. 1 puff, 9 coughs. ok 12. it tastes like a lawn. did you dry it by the lamp??

**BudNoSmell_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: hung too long*

- i can't smell it and it's in 2 pieces. ok now 10. did you forget it was hanging up??

**BudUncured_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: little or no time in a jar*

- it's good!! 7 out of 10. ok 8. little scratchy tho. did it get any jar time

**BudSmooth_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: the wait in the jar*

- 0 coughs. ZERO. did you leave this in a jar for like 1 day. 2?? so smooth

**BudSeeded_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night. Goes before any other remark*

- wait there's a seed. no, 2. did a light get left on at night or something

**BudAiry** · at the door · v4  
*Grow cycle: Nights broken, male flowers picked: airy bud with leaf grown through it*

- this one's like half air. and there's leaves growing out of it. 3. no, 6

**BudAiry_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night*

- it's like half air. there's leaves growing out the middle, like 4. 7?? did its light stay on at night

**BudRefused_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: packed together wet*

- nah that's fuzz. 1 spot. no, 4. was it all squished together wet?? can't take that

**BudJarDamp** · at the door · v4  
*Grow cycle: Jarred damp: a sharp smell, ammonia, and not mold yet*

- looks ok but it smells like a mop bucket. like 2 mop buckets

**BudJarDamp_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: shut away wet*

- ok it smells like cleaning spray. 1 spray. no, 5. did it go in the jar wet??

**BudOverfed** · phone text · v4  
*Grow cycle: Overfed: it crackles and tastes of chemicals*

- it crackles the whole time. and it tastes like a battery. like 2 batteries

**BudOverfed_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: too much from the bottle*

- it's crackling and it tastes like chemicals. how much plant food did this eat. 1 bottle?? 3??

**BudUsual** · phone text · v4  
*Grow cycle: The usual: the stash jar, or bud that is just like it*

- yep that's the usual. same as always. told 3 people. ok 5

**BudUnderpriced** · at the door · v4  
*Grow cycle: Asked less than the bud is worth to them. Said once the bag is theirs*

- only {Price}?? i would've paid more. like, more more. forget i said that

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- yo i'm moving up. {Amount} this time. {Time}. i keep running out on day three and day three is long

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- so the guys on the wall want in. the wall where we wait for orders. {Amount}? {Time}?

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- ok so i told the group chat. there was a vote. {Amount}. {Time}. it was unanimous. nobody's ever unanimous

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- just {Amount} this time. {Time}. last one was light and i was the one splitting it. in front of people

**Sharing_Half** · at the door · v6  
*Who a half is for: the couriers who wait on the same wall. Taking the bag, once.*

- it's for the wall guys. we all wait on the same wall for orders. nobody used to talk. now we talk. mostly snacks

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: everybody the warehouse let go. Taking the bag, once.*

- it's called robot survivors, the chat. you should join. somebody asked who trained the robot. i said brb. that was tuesday

**AskedTooMuch** · at the door · v4  
*Asked more than their most: they name their usual price*

- that's way too high lol. {OfferPrice}. that's me being normal

### Nadia

**FirstOrder** · phone text · v1

- Hello. Kai gave me this number. I'm Nadia. I'll be brief. One bag at {Time}. I'll be on time, and I'd appreciate the same.

**Order** · phone text · v1

- {Amount}. {Time}. If it smells of pine, say so. If it doesn't, don't say it does.
- {Amount}, same as last time, at {Time}. Please be the same person you were last time.
- It's been a long week. Don't respond to that. {Amount}, {Time}.
- {Amount} at {Time}. I'll be on the stairs at one minute to. You won't see me. That's deliberate.
- {Amount}. {Time}. Today I've weighed my mail, my keys and one pear. Yours will be the fourth thing.
- I'd like {Amount} at {Time}. The best you have. I'll know if it isn't, and so will you, which is worse.
- {Amount}, {Time}. This message contains no adjectives on purpose.
- {Amount} at {Time}. I've read other people's handwriting all day. I'd like one thing that is exactly what it says.

**Declined** · phone text · v1

- Understood. A clear no, in writing. I work with attorneys who can't manage that.
- That's fine. I'd rather hear no than get a light bag.
- Noted. I'll ask again in a day or two. Please don't make me ask three times.
- Thank you for the prompt answer. I'll adjust. I'm good at adjusting. It's most of my job.
- No is acceptable. Maybe is not. You chose correctly.
- Understood. I'll tell the person it's for that it's delayed. I won't say why. I never do.
- Received. I won't ask where it all went. That's a courtesy and also a habit.
- All right. When there's more, send one word. I don't need a sentence. I rarely do.

**OfferTakes** · phone text · v1

- That will do. Thank you for saying so before I was on the stairs.
- Accepted, as amended. The time stands.
- That is acceptable. Less and correct is better than more and doubtful.

**OfferWaits** · phone text · v1

- No, thank you. I'll wait for the right amount.
- I'll decline this version and wait for the complete one. No fault is being assigned.
- Not this time. I asked for a particular thing, and I can wait for it. You're still in good standing.

**DoorHello** · at the door · v1

- Nadia. On time.
- Nadia. The hallway's empty. I'd like to be gone while it still is.
- Nadia. I knocked quietly and you heard it. That's the arrangement working.
- Nadia. My watch says I'm on time. Your clock may differ. Mine is the one I'd take to court.
- Nadia. Bag, money, stairs. In that order. Conversation isn't on the list. That's not a judgment.
- It's Nadia. I heard you check the peephole. Good. Keep doing that. Do it for everyone.
- Nadia. Before you ask, I'm well. Before I ask, so are you. Good. That's the small talk.

**Haggle** · at the door · v1

- {OfferPrice}. I worked it out before I left the office. It doesn't go up on the stairs.
- My number is {OfferPrice}. I've been wrong about a number once. I was nine and it was long division.
- {OfferPrice}. You can say no. I'd think no less of you. I'd simply leave, on time.
- {OfferPrice}. That's what it's worth to me, weighed. This is a finding, not a negotiation.
- {OfferPrice}, and I keep coming. More, and I come less often. That's arithmetic, not pressure.
- Would you take {OfferPrice}? That's a real question. I don't ask many.

**MetInMiddle** · at the door · v1

- {MiddlePrice}. Fine. I'll remember that you're flexible. That's a compliment and a warning.

**HeldPays** · at the door · v1

- Fine. Full price. I respect a number that doesn't move when it's pushed.

**HeldLeaves** · at the door · v1

- Then no. I asked once. Asking twice is how people end up agreeing to things.

**TooExpensive** · at the door · v1

- No. I've read contracts with kinder numbers in them, and those were written to hurt people.

**Thanks** · at the door · v1

- Correct weight. Thank you. You'd be surprised how rare that is.
- Thank you. I'll weigh it at home. Not because of you. Because of everybody before you.
- Thank you. It is what you said it was. People underestimate how much I like that sentence.
- Thank you. Exact change, exact bag. If the rest of my week goes like this I'll be suspicious.
- Good. I'm leaving now. If anyone asks, I was never particularly here.

**Thanks_Again** · at the door · v1

- Good. Fifty seconds, door to stairs. We're both improving.
- That's everything. You do one thing and you do it the same each time. Don't let anyone talk you into two.

**LightBag** · phone text · v1

- This is {Weight}. I paid for {BagWeight}. I'm not angry. I'm documenting.
- {Weight} for {BagWeight}. Two grams has cost people more than you'd think. That was a joke. I make very few.
- My scale says {Weight}. I weighed it twice, and then I weighed the test weight. It's you.
- {Weight}. I ordered {BagWeight}. Small numbers are the ones people get away with. Not here, please.
- It came to {Weight}. I'm telling you rather than someone else. Notice that.
- {Weight}, not {BagWeight}. Fix the scale or fix the habit. I don't need to know which it was.

**Push_ShortOnCash** · at the door · v1

- I'm paid Friday. Until then I can do {OfferPrice}.
- Payroll is Friday. I've checked, as I check most things. Today it's {OfferPrice}.
- My pay arrives Friday, and nothing arrives before it. {OfferPrice} would fit.

**Push_Regular** · at the door · v1

- I've been here often enough to have a record. It's a good one. {OfferPrice} would reflect it.
- You know my knock by now. Familiarity should show in the price. {OfferPrice}.
- I keep coming back, which I don't do by accident. I'd put that at {OfferPrice}.

**Push_LastWasLight** · at the door · v1

- The last bag was under. I kept the figure. This one should be {OfferPrice}.
- Last time I paid for more than I received. {OfferPrice} puts it right.
- Your previous bag was light. I'd like the matter closed today, at {OfferPrice}.

**Push_NotAsGood** · at the door · v1

- This isn't the quality of the last one. For this I'd pay {OfferPrice}.
- The last one set a standard, which was your mistake. This one is {OfferPrice}.
- I had the previous one in mind on the way up. This is a lesser bag. {OfferPrice}.

**Push_RoundBills** · at the door · v1

- I have tens and nothing smaller. {OfferPrice} leaves no debt in either direction.
- The bank gave me only tens. I'd like to make it {OfferPrice}.
- Tens only today. I don't leave change owing between people. {OfferPrice}.

**ThinBag** · at the door · v1

- This is short. I can see it from here. {OfferPrice} for what's actually present.
- I won't need my own scale for this one. I'll pay {OfferPrice} for what's in the bag.
- The bag doesn't match the order. {OfferPrice} would match the bag.

**NoExtra** · at the door · v1

- No. I ordered one amount and I'm paying for one amount.
- Only what I asked for, please. Things I didn't ask for become conversations.

**GotDiscount** · at the door · v1

- Thank you. That was reasonable. I'll try not to get used to it.
- Agreed. You're fair when asked. I'll be careful how often I ask.

**Push_ShortOnCashText** · phone text · v1

- An amendment. I'm paid Friday. Can it be {OfferPrice}?
- Before you weigh it: my pay clears Friday. I can manage {OfferPrice}.

**Push_RegularText** · phone text · v1

- I've reviewed our messages. There are many, all of them punctual. I propose {OfferPrice}.
- Steady customers usually earn a rate. I've been steady. Would {OfferPrice} be yours?

**Push_LastWasLightText** · phone text · v1

- One addition. Your last bag was light. This one should be {OfferPrice}.
- You've said yes. So, while we're agreeing: the last bag was under. {OfferPrice} would settle it.

**PushMetInMiddle** · phone text · v1

- {MiddlePrice} is acceptable. Neither of us got our number, so it's probably correct.

**PushHeldPays** · phone text · v1

- Understood. The agreed price stands. I did agree to it, and I can't pretend otherwise.

**PushHeldLeaves** · phone text · v1

- In that case I won't be coming. I'm telling you so you don't wait.

**HeavyBag** · phone text · v1

- This was heavy. I'm not complaining. I am noticing.
- This was {Weight}. Over. Thank you, and don't do it for everyone. Generous people get counted too.
- It weighed over. I looked for an error in your favor and found one in mine. I've noted it as a kindness.
- More than I paid for. I don't accept gifts as a rule. I weighed the rule against the bag and the bag won.
- Over by a little. I'd rather it were exact. But if it has to be wrong, this is the direction.
- Heavy. That's the first number this week that was wrong the right way.

**NoAnswer** · phone text · v1

- I was at your door at {Time}. You weren't. Noted.
- I knocked three times, evenly, at {Time}. I don't knock a fourth. Tell me you're all right. One word will do.
- No answer at {Time}. I waited ninety seconds, which for me is a long time in that hallway.
- You didn't open. I'm choosing the dull explanation. Please confirm it's the dull one.
- At {Time} I was at your door and you weren't behind it. I've left it out of my notes. For now.
- I missed you at {Time}. If something is wrong, say so plainly. If nothing is, please be home next time. Thank you.

**Waiting** · phone text · v3

- It's {Time}. The window is closing. I'm leaving in two minutes.

**GaveUp** · phone text · v3

- Window missed. I've adjusted my expectations. Please adjust your schedule.
- I waited, which I don't do. I've added it to a short list of things I won't do again.

**LowQuality** · phone text · v4

- This was grown badly or handled badly. Either way, it wasn't done right.

**Smell** · at the door · v2

- Your hallway smells like your apartment. That's a problem for both of us.
- I could smell your door from the stairwell. Fix that before I come back.

**Looks** · phone text · v4

- It looked like it was packed in a hurry. Presentation is how I know you're careful.

**Referral** · phone text · v3

- A friend would like your number. Wren. She tends bar, so she keeps late hours. She's discreet, or I wouldn't have asked.

**OrderAfterLightBag** · phone text · v3

- {Amount}. {Time}. The last one was light. I'll be weighing this one.
- {Amount}. {Time}. The last bag was {MemoryWeight}. I'll assume that was a mistake. I only assume once.

**OrderAfterLate** · phone text · v3

- {Amount}. {Time}. Last time I waited. Please don't make it a pattern.
- {Amount}. {Time}. Last time you opened the door after {MemoryMinutes} minutes. I billed you for none of them.

**OrderAfterGoodBag** · phone text · v3

- {Amount}. {Time}. Last time was good. I'd like exactly that again.

**OrderAfterPriceRise** · phone text · v3

- {Amount}. {Time}. Your price went up. I noticed. I'm still texting, for now.

**DoorAfterLightBag** · at the door · v3

- Nadia. I'll be checking the weight before I go.
- Nadia. Same order. Full weight. That's the whole conversation.

**DoorAfterLate** · at the door · v3

- Nadia. On time. Again. One of us is.

**DoorAfterGoodBag** · at the door · v3

- Nadia. Last time was good. I'm hoping that wasn't an accident.

**Tip** · at the door · v3

- There's a little extra in there. For consistency. Don't spend it on being late.
- I rounded up. I don't usually round.

**OrderWindow** · phone text · v3

- {Amount}. Between {WindowStart} and {WindowEnd}. Not before. Not after.

**Order** · phone text · v3

- {Amount} at {Time}. I have a hearing tomorrow. It isn't mine.
- {Time}. {Amount}. If that changes, tell me before I leave, not after.

**Order_Wary** · phone text · v3

- {Amount}. {Time}. I'm reviewing the arrangement.
- {Amount} at {Time}. There's another number I could text. I'd rather not have to train someone new.

**Order_Loyal** · phone text · v3

- {Amount} at {Time}, please. You may notice I said please.
- {Amount}. {Time}. I've stopped double-checking the address. Take that how it's meant.

**DoorHello_Wary** · at the door · v3

- Nadia. I'm on time. I've written down that I was.
- It's Nadia. Let's keep this short and correct.

**DoorHello_Loyal** · at the door · v3

- It's Nadia. I'm two minutes early. Don't make anything of it.
- Nadia. I almost said good evening. Good evening.

**Thanks_Wary** · at the door · v3

- I'll confirm the weight at home. You'll hear from me if you need to.

**Thanks_Loyal** · at the door · v3

- Thank you. I've stopped weighing them in the car. I still weigh them.
- Good. I'd recommend you, if recommending you weren't a conspiracy.

**LightBag_Wary** · phone text · v3

- {Weight}. I paid for {BagWeight}. I've started a folder.

**LightBag_Loyal** · phone text · v3

- This is {Weight}. You don't usually do this. I'm asking before I assume.

**HeavyBag_Wary** · phone text · v3

- This was heavy. If that's an apology, say so next time. I like things in writing.

**BadBatch** · phone text · v3

- I've had a cough and a fever since that bag. I kept what's left of it. I took photographs.

**StopsTexting** · phone text · v3

- I won't be ordering again. You'll want a reason. I kept a list. Goodbye.

**Referral_Loyal** · phone text · v3

- I've given a friend your number. Wren. She tends bar, so she's up late. I don't do this often. I've done it once. This is the once.

**OrderAfterLightBag_Wary** · phone text · v3

- {Amount}. {Time}. I'll weigh it at the door this time. Before the money, not after.

**OrderAfterLightBag_Loyal** · phone text · v3

- {Amount} at {Time}. The last one was short. You've earned one of those. That was it.

**DoorAfterLightBag_Wary** · at the door · v3

- Nadia. I brought a scale. It's calibrated. Are you?

**DoorAfterLightBag_Loyal** · at the door · v3

- It's Nadia. We don't need to discuss the last one. We both know what it weighed.

**OrderAfterGoodBag_Wary** · phone text · v3

- {Amount}. {Time}. The last one was correct, and then some. That's one. I'm counting.

**OrderAfterGoodBag_Loyal** · phone text · v3

- {Amount} at {Time}. The last one was excellent. I don't use that word at work either.

**OrderAfterSample** · phone text · v3

- {Amount}. {Time}. The sample was good. I notice that you noticed I like it.

**OrderAfterSample_Wary** · phone text · v3

- {Amount}. {Time}. The sample was fine. Free is how they start. I'll pay, thank you.

**OrderAfterSample_Loyal** · phone text · v3

- {Amount} at {Time}. The sample was very good. I've mentioned it to someone. That's all I'm going to say.

**DoorAfterGoodBag_Wary** · at the door · v3

- Nadia. The last one was good. I'm told trends start somewhere.

**DoorAfterGoodBag_Loyal** · at the door · v3

- It's Nadia. The last one was excellent. I'm not going to say it again through a door.

**OrderAfterLate_Wary** · phone text · v3

- {Amount} at {Time}. I'll knock once and wait five minutes. That's more than a judge would give you.

**OrderAfterLate_Loyal** · phone text · v3

- {Amount}. {Time}. You were late to your own door last time. It's a short walk. I've decided it's charming, once.

**DoorAfterLate_Wary** · at the door · v3

- Nadia. It is exactly when I said it would be.

**DoorAfterLate_Loyal** · at the door · v3

- It's Nadia. I allowed an extra five minutes for you. I don't do that for the court.

**OrderAfterMissed** · phone text · v3

- {Amount}. {Time}. I kept our last appointment. You didn't. I'm trying this once more.
- {Amount} at {Time}. Confirm that you'll be there. A yes is a commitment. I work with those.

**OrderAfterMissed_Wary** · phone text · v3

- {Amount}. {Time}. If the door doesn't open, I won't text again, and I won't explain why. This is the explanation.
- {Time}. {Amount}. Last time I stood in your hallway for {MemoryMinutes} minutes. Several people saw me. I dislike being seen.

**OrderAfterMissed_Loyal** · phone text · v3

- {Amount} at {Time}. You missed the last one. That isn't like you, so I checked the arrest log first. You weren't in it.

**DoorAfterMissed** · at the door · v3

- Nadia. Second attempt.

**DoorAfterMissed_Wary** · at the door · v3

- Nadia. I'm giving this two minutes.

**DoorAfterMissed_Loyal** · at the door · v3

- It's Nadia. I'm glad you're in. I'm assuming you're in.

**OrderAfterNoReply** · phone text · v3

- My last message went unanswered. I'm resending it. {Amount}. {Time}.

**OrderAfterNoReply_Wary** · phone text · v3

- {Amount}. {Time}. A reply is customary. Even a no.

**OrderAfterNoReply_Loyal** · phone text · v3

- You didn't answer last time. I noticed more than I'd like. {Amount} at {Time}.

**OrderAfterPriceRise_Wary** · phone text · v3

- {Amount}. {Time}. Your price went up and your service didn't. I'd think about the order of those.

**OrderAfterPriceRise_Loyal** · phone text · v3

- {Amount} at {Time}. I saw the new price. You're reliable, and reliable costs more. Don't quote me back to me.

**OrderAfterSentAway** · phone text · v3

- {Amount}. {Time}. Last time I left your door with nothing. I'd like to hear that it won't happen twice.

**OrderAfterSentAway_Wary** · phone text · v3

- I don't get turned away from places. It's happened once. It was you. {Amount}. {Time}.

**OrderAfterSentAway_Loyal** · phone text · v3

- You sent me away last time. I assume you had a reason, and that it was a good one. {Amount} at {Time}.

**DoorAfterSentAway** · at the door · v3

- Nadia. Are we doing this today, or not?

**DoorAfterSentAway_Wary** · at the door · v3

- Nadia. If it's a no, say it now. I'll save us both the minute.

**DoorAfterSentAway_Loyal** · at the door · v3

- It's Nadia. If something's wrong, say "wrong apartment" and I'll keep walking.

**OrderAfterWorseBag** · phone text · v3

- {Amount}. {Time}. The last one was beneath your standard. You have one. I've been keeping track of it.

**OrderAfterWorseBag_Wary** · phone text · v3

- {Amount}. {Time}. The last one was poor. I pay more than the others do. I'd like to be able to tell.

**OrderAfterWorseBag_Loyal** · phone text · v3

- {Amount} at {Time}. The last one wasn't your best. I'd rather tell you than tell someone else.

**OrderAfterBadBatch** · phone text · v3

- {Amount}. {Time}. The last bag made me ill. I expect this one to come from somewhere else entirely.

**OrderAfterBadBatch_Wary** · phone text · v3

- {Amount}. {Time}. I still have what was in that bag. It's labeled and dated. Let's not add to it.

**OrderAfterBadBatch_Loyal** · phone text · v3

- I was ill for two days. I told my office it was the air conditioning. {Amount} at {Time}. Inspect it first.

**DoorAfterBadBatch** · at the door · v3

- Nadia. I'll be looking at it closely. So should you have.

**DoorAfterBadBatch_Wary** · at the door · v3

- Nadia. Show me what's in the bag. Then we'll talk about money.

**DoorAfterBadBatch_Loyal** · at the door · v3

- It's Nadia. I lied to my office for you. Once.

**HighQuality** · phone text · v4

- This was cut on the right day, dried slowly and packed by someone who wasn't in a hurry. I noticed all three.

**RightScent** · phone text · v4  
*Sold a scent she likes (PreferredScent in DT\_Customers).*

- Pine. I never told you I like that. Keep growing this one.

**NewProduct** · phone text · v4

- You've added a product. Keep the labels straight. I will.

**RoomNoticed** · at the door · v5

- You've tidied. Good. I can stop pretending not to look.

**WhileOut** · phone text · v1

- Nothing to order. I've finished a crossword in eleven minutes and there was nobody to tell.
- Nothing to order. The light on my stairs has been out for four days. I mention it for the record.
- Only a note: the corner store now closes at nine. I found this out at four minutes past.

**PersonalRare_OwnHarvest** · at the door · v1  
*FirstHarvestSold*

- You grew this yourself. Then the number on the bag is yours alone. Nobody to blame. I find that reassuring.

**Personal** · at the door · v1  
*Step 1 of 7, tell: gone in under a minute. At the door after a good sale, once, in order.*

- Forty-one seconds, door to stairs. I time it. It isn't about you.
- You haven't asked who it's for. I've noticed. Continue not asking.
- Everyone has a number they can't leave alone. Mine is two grams. You didn't ask. Correct.
- The record through your wall is twenty-one minutes a side. Between sides a door can open. I'm gone by then.
- A report once said thirty grams. The bag was twenty-eight. Nobody weighed it again. I weigh everything again.
- I keep a folder at home with my name on it. It's been empty nineteen years. I still check.
- You're young. Please keep the chain on when it isn't me. I've asked once. I don't ask twice.

**PersonalRare_RecordPlaying** · at the door · v1  
*RecordPlaying*

- Side two has just started. That gives me twenty-one minutes. I've never needed more than one.

**BudLeafy** · at the door · v4  
*Grow cycle: Rough trim, leaf on the bud*

- I'm counting nine leaves on it. I assume they weighed something.

**BudLoose** · at the door · v4  
*Grow cycle: Loose pale bud*

- It's pale and loose. I've looked twice. I don't have more to say.

**BudBurnt** · at the door · v4  
*Grow cycle: Brown crisp tips*

- The tips are brown and crisp. Most of the ones I can see.

**BudNoSmell** · at the door · v4  
*Grow cycle: Crumbles, faint smell*

- It crumbled when I touched it. I've smelled stronger envelopes.

**BudRefused** · at the door · v4  
*Grow cycle: Grey fuzz, musty, bag refused*

- That's gray fuzz, and it smells musty. I won't be buying that bag.

**BudSeeded** · at the door · v4  
*Grow cycle: Seeds in the bud*

- I can see seeds. Two of them, without opening it up.

**BudGood** · at the door · v4  
*Grow cycle: Looks and smells right*

- Good color, clean trim, strong smell. I looked for a problem and didn't find one.

**BudWorthLess** · at the door · v4  
*Grow cycle: Bud is worse than the asking price*

- For this bag, {OfferPrice}. I'm saying it once.

**BudWeak** · phone text · v4  
*Grow cycle: Cut early*

- Eighteen minutes. It's weak. I filled in a tax form afterwards without a single mistake.

**BudSleepy** · phone text · v4  
*Grow cycle: Cut late*

- It's milder than it looked and very sleepy. I reread one paragraph six times.

**BudHarsh** · phone text · v4  
*Grow cycle: Dried too fast*

- It's harsh. I counted nine coughs. It tastes like it was dried in a hurry.

**BudUncured** · phone text · v4  
*Grow cycle: Fine, a bit harsh*

- It's fine. A little scratchy. I'd call it unfinished.

**BudSmooth** · phone text · v4  
*Grow cycle: Cured well*

- No coughing, clean taste. Someone took their time with this. I noticed.

**BudSeeded** · phone text · v4  
*Grow cycle: Seeds, heard while smoking. About one in every gram or two*

- I removed three seeds. I lined them up. I paid for those by weight.

**BudGreat** · phone text · v4  
*Grow cycle: Everything right*

- I looked for something to criticize for twenty minutes. I have nothing to report.

**BudWeak_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: cut early*

- It's weak. At work I can tell when something was filed before it was finished. I'd say this was cut early.

**BudSleepy_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: left on the plant too long*

- Milder than it looked, and very sleepy. I'd guess it was left on the plant past its date. I don't accept late files either.

**BudHarsh_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: dried by a lamp or in a hurry*

- It's harsh, and it tastes of cut grass. I'd guess it was dried in a hurry. Next to a lamp, possibly.

**BudNoSmell_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: hung too long*

- It crumbles, and there's almost no smell. I'd guess somebody hung it up and forgot it.

**BudUncured_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: little or no time in a jar*

- It's fine. A bit scratchy. I'd guess it had very little time in a jar, or none.

**BudSmooth_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: the wait in the jar*

- Smooth, with a clean taste. I'd guess it was given time in a jar. I'll notice if the next one isn't.

**BudSeeded_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night. Goes before any other remark*

- There are seeds in this. I'd guess something lit it up at night. I count those as weight I didn't order.

**BudAiry** · at the door · v4  
*Grow cycle: Nights broken, male flowers picked: airy bud with leaf grown through it*

- It's airy, with leaves growing up through it. It takes up more room than it has earned.

**BudAiry_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: light in its night*

- It's airy, with leaves growing up through it. I'd guess its nights weren't dark.

**BudRefused_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: packed together wet*

- That's mold. I'd guess it was packed together while it was still wet. I won't be buying it.

**BudJarDamp** · at the door · v4  
*Grow cycle: Jarred damp: a sharp smell, ammonia, and not mold yet*

- It smells sharp. Ammonia, faintly. I looked for mold and there isn't any.

**BudJarDamp_First** · at the door · v4  
*Grow cycle: The first time a run meets this cause. Guess: shut away wet*

- It smells of ammonia, and I don't see mold. I'd guess it was shut in a jar while it was still damp.

**BudOverfed** · phone text · v4  
*Grow cycle: Overfed: it crackles and tastes of chemicals*

- It crackles, and it tastes of chemicals. It was put out after four minutes.

**BudOverfed_First** · phone text · v4  
*Grow cycle: The first time a run meets this cause. Guess: too much from the bottle*

- It crackles, and it tastes of chemicals. I'd guess too much plant food. Somebody was generous, and not with me.

**BudUsual** · phone text · v4  
*Grow cycle: The usual: the stash jar, or bud that is just like it*

- It's what I'm used to. No better and no worse. I compare everything else to it.

**BudUnderpriced** · at the door · v4  
*Grow cycle: Asked less than the bud is worth to them. Said once the bag is theirs*

- {Price}. I'd have paid more for this one. That's information, not a tip.

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- {Amount} this time, at {Time}. I've revised how often I'd like to see your hallway.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- {Amount}. {Time}. It isn't all for me. You won't meet the others, and you won't ask. Those are the terms.

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- {Amount} this time, at {Time}. The last one was weighed by three people. We agreed on a number. It wasn't yours.

**Sharing_Half** · at the door · v6  
*Who a half is for: two women from the records room. Taking the bag, once.*

- Two colleagues, in records. That's all you'll ever know about them. It's also most of what I know.

**AskedTooMuch** · at the door · v4  
*Asked more than their most: they name their usual price*

- That price isn't serious. {OfferPrice}. That one is.

### Tobes

**FirstOrder** · phone text · v3

- Hey hey! Tobes. Kai's friend. Kai says you're the one. The one what? The one with {ProductName}. One bag around {Time}?

**FirstOrder_Wary** · phone text · v3

- Hey! Tobes. Kai's friend. He said you're a little hit or miss. I love that. I'm a risk guy. One bag around {Time}?

**FirstOrder_Loyal** · phone text · v3

- Hey hey! Tobes. Kai's friend. Kai won't stop talking about you. I asked him to stop. One bag around {Time}?

**OrderWindow** · phone text · v3

- {Amount}, any time from {WindowStart} to {WindowEnd}! What's your quietest hour? Or your busiest. Either.

**Order** · phone text · v3

- Hey hey! Big fan checking in. {Amount} around {Time}? How's business? Busy? How busy?
- {Amount} of the {ProductName} around {Time}? I'd take more. How much more could I take? Hypothetically.
- It's Tobes! Putting in for {Amount} at {Time}. Do I put in? Is there a form? I love the whole operation.

**Order_Wary** · phone text · v3

- Hey. Tobes. {Amount} around {Time}, if the operation is still operating.

**Order_Loyal** · phone text · v3

- My favorite business in the whole building! {Amount} around {Time}? I've been saying we should get dinner. I've been saying it to Kai.

**Declined** · phone text · v3

- Totally. Totally get it. Supply issue? Is it a supply issue? You can tell me.

**OfferTakes** · phone text · v3

- Yes! I'll take it! Same time! Did the rest all go? Who got it? Lucky them.
- Works for me! Anything from you. Is there a waiting list? Who's at the top of it?
- Deal! Running low is a good sign, right? Business must be booming. Is it booming?

**OfferWaits** · phone text · v3

- No rush! I'll hold out for the full one. I love a limited release. How limited is it, exactly?
- All good, I'll wait! You're worth it. While I've got you, how much do you usually keep around?
- I'll catch the whole one next time! Zero hard feelings. Want a hand with the growing? I've got two.

**DoorHello** · at the door · v3

- Hey hey. It's Tobes. Love the door. Is it a new door?
- Tobes! Wow, you can really hear the fan from out here. Is that one fan?

**DoorHello_Wary** · at the door · v3

- Hey. Tobes. Just the bag. I've only got a couple of questions.

**DoorHello_Loyal** · at the door · v3

- It's Tobes! Your guy! Can I say that? Your guy?

**Haggle** · at the door · v3

- {OfferPrice}? Call it a friends price. We're friends. I told people we're friends.
- Would {OfferPrice} work? I know a place that does {OfferPrice}. I won't say where. Unless you want me to.

**MetInMiddle** · at the door · v3

- {MiddlePrice}. Love it. See, that's a partnership.

**HeldPays** · at the door · v3

- Firm. Respect. Who taught you that? Somebody taught you that.

**HeldLeaves** · at the door · v3

- No worries, no worries. I'll circle back. I always circle back.

**TooExpensive** · at the door · v3

- {Price}! Wow. Okay. And people pay that? How many people, would you say?

**Thanks** · at the door · v3

- Beautiful. Pleasure. Say hi to whoever you work for. Do you work for someone?
- Love it. Same time next week? Is next week a busy week, typically?

**Thanks_Wary** · at the door · v3

- Cool. I'll just hold this up to the hallway light for a second. In front of everybody.

**Thanks_Loyal** · at the door · v3

- You're the best in the building. I've asked around. Not around around.

**LightBag** · at the door · v3

- Is this a little light? Not a complaint. Big fan. It's light, though.

**HeavyBag** · phone text · v3

- Whoa, generous! You must have a LOT in there. How much is in there?

**Waiting** · phone text · v3

- Out front! Well, out door. Take your time. I'm just reading everybody's doormats.

**GaveUp** · phone text · v3

- No answer! All good. I hung around a while. Met your neighbor. She has so many questions. We got along great.

**BadBatch** · phone text · v3

- Not a complaint! Still a big fan. But I've been coughing since that bag, and I once sat downwind of a bonfire all night on a dare.

**StopsTexting** · phone text · v3

- Hey! Going in a different direction, supplier-wise. Nothing personal. Loved the door.

**AsksCredit** · phone text · v3

- {Amount} around {Time}, and could I get you next week? I'm good for it. Ask Kai. Actually, don't ask Kai.

**CreditRefused** · phone text · v3

- Smart. No, that's smart. I'd have said no to me too. How many people do you say yes to?

**Tip** · at the door · v3

- Keep the change. Buy yourself something nice. A second chain, maybe.
- Little extra in there. We're friends now, right? That's how that works.

**Referral** · phone text · v3  
*Not sent yet: in DT\_Customers Mitch still turns up on his own. Setting his ReferredBy to Stranger makes Tobes vouch for him and plays this line.*

- Hey! Gave your number to a buddy. Mitch. Manages a warehouse. Which one? Great question. Never asked.

**OrderAfterLightBag** · phone text · v3

- {Amount} around {Time}? The last one came up a little short. Happens! Does it happen a lot? To everyone, or just me?

**OrderAfterLightBag_Wary** · phone text · v3

- {Amount} around {Time}. Full size this time, yeah? I told a few people about the last one. Just a few.

**OrderAfterLightBag_Loyal** · phone text · v3

- {Amount} around {Time}? Last one was light, but hey, who's counting. I was. I counted. We're good, though.

**DoorAfterLightBag** · at the door · v3

- It's Tobes. Not going to mention the last bag. Kai said don't mention the last bag.

**DoorAfterLightBag_Wary** · at the door · v3

- Hey. Tobes. I'd like to see this one on the scale. I'd like to see the scale, honestly. Can I come in and see the scale?

**DoorAfterLightBag_Loyal** · at the door · v3

- Tobes! Fresh start. New bag. Nobody's bringing up the old bag.

**OrderAfterGoodBag** · phone text · v3

- That last bag! Where do you GET this stuff? Seriously, where? {Amount} around {Time}?

**OrderAfterGoodBag_Wary** · phone text · v3

- Okay, the last one was great. Didn't see that coming. {Amount} around {Time}?

**OrderAfterGoodBag_Loyal** · phone text · v3

- I've told everyone I know about that last bag. Everyone. {Amount} around {Time}?

**OrderAfterSample** · phone text · v3

- That free one! Do you do that for everybody? How many everybodies are there? {Amount} around {Time}?

**OrderAfterSample_Wary** · phone text · v3

- {Amount} around {Time}? The free one was good, which makes me suspicious, which is new for me.

**OrderAfterSample_Loyal** · phone text · v3

- Best free thing I've had since a hotel forgot to charge me. {Amount} around {Time}?

**DoorAfterGoodBag** · at the door · v3

- It's Tobes. That last one? Incredible. Is it the lamp? It's the lamp, isn't it?

**DoorAfterGoodBag_Wary** · at the door · v3

- Hey, Tobes. Last one was a pleasant surprise. I don't get a lot of those.

**DoorAfterGoodBag_Loyal** · at the door · v3

- Tobes! I'd hug you if there wasn't a chain. Is the chain always there?

**OrderAfterLate** · phone text · v3

- {Amount} around {Time}? Took you a while to get to the door last time. Were you hiding something? I'm kidding. Were you?

**OrderAfterLate_Wary** · phone text · v3

- {Amount} around {Time}. Don't leave me standing in that hallway, yeah? I start talking to people.

**OrderAfterLate_Loyal** · phone text · v3

- {Amount} around {Time}! And take your time with the door. I know you've got a lot going on in there. What have you got going on in there?

**DoorAfterLate** · at the door · v3

- Tobes here. I heard a lot of shuffling last time. Love a busy place.

**DoorAfterLate_Wary** · at the door · v3

- It's Tobes. I'm not great at waiting quietly. Ask anyone on this floor.

**DoorAfterLate_Loyal** · at the door · v3

- Tobes! No rush. I'll just describe the hallway to myself.

**OrderAfterMissed** · phone text · v3

- Swung by last time and nobody was home! Or somebody was home. The light was on. {Amount} around {Time}?

**OrderAfterMissed_Wary** · phone text · v3

- {Amount} around {Time}. Be there this time, okay? I ended up chatting with your whole floor.

**OrderAfterMissed_Loyal** · phone text · v3

- Missed you last time! I almost left a note with your neighbor. I thought about it. {Amount} around {Time}?

**DoorAfterMissed** · at the door · v3

- It's Tobes. Take two. I know you're in there. I mean, I hope you're in there.

**DoorAfterMissed_Wary** · at the door · v3

- Tobes. Again. I'll knock until somebody opens a door. It doesn't have to be yours.

**DoorAfterMissed_Loyal** · at the door · v3

- Tobes! You in? Say something only you would say.

**OrderAfterNoReply** · phone text · v3

- Not sure you saw my last text! Or you saw it. {Amount} around {Time}?

**OrderAfterNoReply_Wary** · phone text · v3

- Hey, you didn't write back. People who don't write back are usually busy or nervous. {Amount} around {Time}?

**OrderAfterNoReply_Loyal** · phone text · v3

- You ghosted me! Me! I told Kai, and he laughed for a while. {Amount} around {Time}?

**OrderAfterPriceRise** · phone text · v3

- {Amount} around {Time}. Prices are up, I see. Is that the rent? Is it the power? What's your biggest cost, would you say?

**OrderAfterPriceRise_Wary** · phone text · v3

- {Amount} around {Time}. That new price is a lot of money for a hallway.

**OrderAfterPriceRise_Loyal** · phone text · v3

- {Amount} around {Time}. New price, no problem. You know your worth. What is it, roughly? Per month?

**OrderAfterCredit** · phone text · v3

- {Amount} around {Time}. And I have your money! Most of the bills are great.

**OrderAfterCredit_Wary** · phone text · v3

- {Amount} around {Time}? I know, I know, I owe you. It's handled. It's being handled.

**OrderAfterCredit_Loyal** · phone text · v3

- {Amount} around {Time}, plus what I owe you. You trusted me. People don't, usually. Weird, right?

**DoorAfterCredit** · at the door · v3

- It's Tobes. Got your money. No need to hold it up to anything.

**DoorAfterCredit_Wary** · at the door · v3

- Tobes. I've got what I owe you, or close to it. Let's call it it.

**DoorAfterCredit_Loyal** · at the door · v3

- Tobes! Here's everything I owe you. Count it. I counted it. Count it.

**OrderAfterNoCredit** · phone text · v3

- {Amount} around {Time}. Cash in hand. See? I can be a cash person.

**OrderAfterNoCredit_Wary** · phone text · v3

- {Amount} around {Time}. Paying up front, since that's how we are now.

**OrderAfterNoCredit_Loyal** · phone text · v3

- {Amount} around {Time}, cash. You said no last time, and honestly, I respected it for hours.

**OrderAfterSentAway** · phone text · v3

- {Amount} around {Time}? I went home with nothing last time, which I get, I had a lot of questions. I have fewer now.

**OrderAfterSentAway_Wary** · phone text · v3

- So that was cold, last time. {Amount} around {Time}? I'm not mad. I told Kai I'm not mad.

**OrderAfterSentAway_Loyal** · phone text · v3

- Last time was a no, so this time's a maybe? {Amount} around {Time}. I'll bring zero questions. Two questions.

**DoorAfterSentAway** · at the door · v3

- It's Tobes. No questions today. What's the cat's name, though?

**DoorAfterSentAway_Wary** · at the door · v3

- Tobes. You going to open it this time, or do I tell the hallway my order?

**DoorAfterSentAway_Loyal** · at the door · v3

- Tobes! Let's try that again. I've been practicing being normal.

**OrderAfterWorseBag** · phone text · v3

- {Amount} around {Time}? Last one was a bit different. New batch? New supplier? New plant?

**OrderAfterWorseBag_Wary** · phone text · v3

- {Amount} around {Time}. The last one wasn't great, and I'm a guy who says everything's great.

**OrderAfterWorseBag_Loyal** · phone text · v3

- {Amount} around {Time}! Last one was off, but I told everyone it was me.

**OrderAfterBadBatch** · phone text · v3

- Hey! So I was extremely sick. Not blaming anyone. What was in that? {Amount} around {Time}, if it's a new batch.

**OrderAfterBadBatch_Wary** · phone text · v3

- {Amount} around {Time}, and a different batch. A nurse asked me where I got the last one. I said I'd think about it.

**OrderAfterBadBatch_Loyal** · phone text · v3

- I was sick as a dog and I still like you. {Amount} around {Time}? Maybe look at it first.

**DoorAfterBadBatch** · at the door · v3

- It's Tobes. I've been to a clinic! Nice people. Very curious.

**DoorAfterBadBatch_Wary** · at the door · v3

- Tobes. Show me that one up close. Closer. There's a chain, so, closer.

**DoorAfterBadBatch_Loyal** · at the door · v3

- Tobes! Upright again. Let's do a nice healthy one.

**HighQuality** · phone text · v4

- Okay, wow. This is, like, professional. Do you have a guy? Or is this all you?

**LowQuality** · phone text · v4

- So this one was a little quiet? Compared to last time? I'm not complaining. I just compare things.

**NewProduct** · phone text · v4

- Ooh, {ProductName}. New! How many kinds are you up to now? Ballpark.

**RoomNoticed** · at the door · v5

- Oh, you redecorated! Where'd the other stuff go? Is there a back room?

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- Hey hey! Moving up in the world! {Amount} around {Time}? Do people usually move up this fast? How fast do they move up?

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- {Amount} around {Time}? It's for friends! Four of us. No, five. Do other people buy for friends? How many have they got?

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- {Amount} at {Time}? Same friends! All three of them. Is that a lot, for you? Is that the most anybody gets?

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- Just {Amount} this time, around {Time}? The last one was short and my friends noticed. Both of them. Was it short on purpose?

**Sharing_Half** · at the door · v6  
*Who a half is for: friends. The number is never the same twice. Taking the bag, once.*

- My friends say thanks! They wanted to come up and say it. I said no. Should I have said yes?

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: friends. The number is never the same twice. Taking the bag, once.*

- I told everybody about you! No, I didn't. I didn't tell anybody. So what do you do for dinner? Is it just you, for dinner?

**AskedTooMuch** · at the door · v4  
*Asked more than their most: they name their usual price*

- Whoa. Big number. I've got a smaller one: {OfferPrice}. Same bag!

### Wren

**DoorHello** · at the door · v3

- Hi. Nadia's friend. I'm told I'm supposed to say nothing else.
- Hi. One knock. That was it. That was the knock.

**Thanks** · at the door · v3

- Thank you. She was right about you. She's always right. It's exhausting.
- Thank you. Have a good night. What's left of it.

**FirstOrder** · phone text · v3

- Hi, this is Wren. Nadia gave me your number and a list of rules. Rule one was introduce yourself. One bag around {Time}? I get off late.
- Hi, it's Wren. Nadia's friend. She said text first, knock once, don't chat. One bag after my shift, around {Time}?

**FirstOrder_Wary** · phone text · v3

- Hi, it's Wren, Nadia's friend. She said you're good, but to count everything. One bag around {Time}?

**FirstOrder_Loyal** · phone text · v3

- Hi! It's Wren. Nadia says you're the only person she's never had to correct. One bag around {Time}?

**OrderWindow** · phone text · v3

- Hi. {Amount}, between {WindowStart} and {WindowEnd}? I finish in the middle of that, so I'll walk fast.

**Order** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}, after my shift. I'll be the one who smells like limes.
- Hi. {Amount} around {Time}, please? It was trivia night. I need quiet and a chair.

**Order_Wary** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? Nadia said to ask you to confirm. I'm asking you to confirm.

**Order_Loyal** · phone text · v3

- Hi, it's Wren! I saved your number under "Door." I hope that's all right. {Amount} around {Time}?

**Declined** · phone text · v3

- Okay! That's okay. Nadia said that might happen. She had a whole part about it.

**OfferTakes** · phone text · v3

- Hi. Yes, that's all right. Thank you for telling me first. I'll come when I said.
- Yes, please. Nadia never covered this one, so I had to decide by myself. I've decided yes.
- That's okay! A smaller bag is fine. I hope it wasn't hard to say. It would've been hard for me.

**OfferWaits** · phone text · v3

- Hi. I think I'll wait for the full one, if that's not rude. It isn't meant rudely.
- Would it be all right if I waited? Sorry. I mean I'll wait. Nadia says a no isn't a question.
- I'll hold on for the whole one, thank you. Please don't worry about it. I'm doing enough worrying for two.

**DoorHello_Wary** · at the door · v3

- Hi, it's Wren. I'm supposed to look at it before I pay. I'm sorry. It's on the list.

**DoorHello_Loyal** · at the door · v3

- It's Wren. I'm chatting. I'm not supposed to chat. How are you?

**Haggle** · at the door · v3

- I'm supposed to say {OfferPrice}. Nadia wrote it on my hand.
- Would {OfferPrice} be okay? I'm sorry. I hate this part.

**MetInMiddle** · at the door · v3

- {MiddlePrice}? Yes. Thank you. That was awful. You were very nice about it.

**HeldPays** · at the door · v3

- Okay. Yes. Full price. I don't know why I tried.

**HeldLeaves** · at the door · v3

- Then I think I'm supposed to leave now? I'm going to leave. Sorry. Good night.

**TooExpensive** · at the door · v3

- {Price}? Oh. No. I pour drinks for a living. I know what a markup looks like.

**Thanks_Wary** · at the door · v3

- Thank you. I'll tell Nadia it went fine. It did go fine, right?

**Thanks_Loyal** · at the door · v3

- Thank you. You're the calmest part of my week, and I work next to a karaoke machine.

**LightBag** · phone text · v3

- Hi, sorry. I weighed it, because of the rules, and it's {Weight}. It's supposed to be {BagWeight}. I'm sorry. Why am I sorry?

**HeavyBag** · phone text · v3

- Hi! It's a little over. Did you mean that? I can bring some back. Nadia says don't bring any back.

**Waiting** · phone text · v3

- Hi. I knocked once. I'm only supposed to knock once. I'm still here, though.

**GaveUp** · phone text · v3

- Hi, I went home. It was getting late, and a lady with a cat asked me who I was visiting. I said a friend. I'm not good at this.

**BadBatch** · phone text · v3

- Hi. I'm sorry to write. I coughed all through my shift. I think it was the bag. I haven't told Nadia. I should probably tell Nadia.

**StopsTexting** · phone text · v3

- Hi. Nadia says I don't have to explain, so I won't. Thank you for the times it was fine.

**AsksCredit** · phone text · v3

- Hi. Tips were bad this week. Could I pay next time for {Amount} around {Time}? It's okay if not. Nadia said never ask. Please don't tell her.

**CreditRefused** · phone text · v3

- That's okay. Please don't tell Nadia I asked. I'm going to pretend I didn't.

**Tip** · at the door · v3

- That's a tip. I work for tips. I know what they mean.
- I put a little extra in. Nadia said not to. I think she was testing me.

**OrderAfterLightBag** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? The last one was a little light. I wasn't going to say anything. Nadia said to say something.

**OrderAfterLightBag_Wary** · phone text · v3

- Hi. {Amount} around {Time}. Nadia's lending me her scale. She said you'd know what that means.

**OrderAfterLightBag_Loyal** · phone text · v3

- Hi! {Amount} around {Time}? The last one was light, but I'm sure it was a busy night. I know about busy nights.

**DoorAfterLightBag** · at the door · v3

- Hi. It's Wren. I have to weigh this one. I brought a scale in my purse. It's Nadia's. It's very heavy.

**DoorAfterLightBag_Wary** · at the door · v3

- It's Wren. Could you weigh it where I can see? I'm sorry. I'm not that sorry. I've been practicing that.

**DoorAfterLightBag_Loyal** · at the door · v3

- Hi, it's Wren. I know the last one was an accident. I under-pour sometimes. By accident.

**OrderAfterGoodBag** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? The last one was really nice. I told Nadia. She said "Hm." That's a big one, from her.

**OrderAfterGoodBag_Wary** · phone text · v3

- Hi. {Amount} around {Time}? The last one was good, so I'm a little less nervous. A little.

**OrderAfterGoodBag_Loyal** · phone text · v3

- Hi! {Amount} around {Time}? The last one was perfect. I told one person. It was Nadia. She already knew.

**OrderAfterSample** · phone text · v3

- Hi, it's Wren. The little one was really nice. You didn't have to do that. {Amount} around {Time}?

**OrderAfterSample_Wary** · phone text · v3

- Hi. Thank you for the free one. Nadia says nothing's free. It was good, though. {Amount} around {Time}?

**OrderAfterSample_Loyal** · phone text · v3

- Hi! I saved the free one for after my shift and it was lovely. {Amount} around {Time}? I'd like to pay you this time.

**DoorAfterGoodBag** · at the door · v3

- Hi, it's Wren. The last one was lovely. Is that okay to say through a door?

**DoorAfterGoodBag_Wary** · at the door · v3

- It's Wren. The last one was good. I'm hoping that's just how you are.

**DoorAfterGoodBag_Loyal** · at the door · v3

- It's Wren. I brought you a little dish of olives. They're from work. The last one was that good.

**OrderAfterLate** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? If you could be quick at the door, that'd be great. People look at me in that hallway.

**OrderAfterLate_Wary** · phone text · v3

- Hi. {Amount} around {Time}. Please don't leave me out there again. It's late, and that hallway has one light.

**OrderAfterLate_Loyal** · phone text · v3

- Hi! {Amount} around {Time}? Take the time you need at the door. Not all of it, though. It's late.

**DoorAfterLate** · at the door · v3

- It's Wren. I knocked once and now I'm waiting. I'm doing it right, I think.

**DoorAfterLate_Wary** · at the door · v3

- It's Wren. Please open up. Somebody's door just opened down the hall.

**DoorAfterLate_Loyal** · at the door · v3

- Hi, it's Wren. No hurry. I've been on my feet nine hours. What's one more minute.

**OrderAfterMissed** · phone text · v3

- Hi, it's Wren. You weren't in last time. Should I still come? {Amount} around {Time}?

**OrderAfterMissed_Wary** · phone text · v3

- Hi. {Amount} around {Time}? Could you promise you'll be there? I walked home in the dark last time, with nothing.

**OrderAfterMissed_Loyal** · phone text · v3

- Hi, I hope you're okay. You're always there, and then you weren't. {Amount} around {Time}, if you're all right?

**DoorAfterMissed** · at the door · v3

- Hi. It's Wren. Are you there this time? I can't tell. Nadia said don't knock twice.

**DoorAfterMissed_Wary** · at the door · v3

- It's Wren. I'll give it a minute. Nadia says a minute.

**DoorAfterMissed_Loyal** · at the door · v3

- It's Wren! Please be in. I really like it when you're in.

**OrderAfterNoReply** · phone text · v3

- Hi, it's Wren. I don't know if my last text went through. {Amount} around {Time}?

**OrderAfterNoReply_Wary** · phone text · v3

- Hi. You didn't answer last time, so I asked Nadia if I did something wrong. She said no. She said you did. {Amount} around {Time}?

**OrderAfterNoReply_Loyal** · phone text · v3

- Hi! No answer last time, so I figured you were asleep. I'm jealous. {Amount} around {Time}?

**OrderAfterPriceRise** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? I saw it costs more now. That's okay. I just wanted to say I saw.

**OrderAfterPriceRise_Wary** · phone text · v3

- Hi. {Amount} around {Time}. It's more than it was. I get paid in singles, so it's also thicker than it was.

**OrderAfterPriceRise_Loyal** · phone text · v3

- Hi! {Amount} around {Time}? The new price is fine. We put ours up too. Nobody thanked us either.

**OrderAfterCredit** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}, and I have what I owe you. It's been in my coat for days. It's been terrifying.

**OrderAfterCredit_Wary** · phone text · v3

- Hi. I have your money. I'm bringing it first and asking second. {Amount} around {Time}?

**OrderAfterCredit_Loyal** · phone text · v3

- Hi! {Amount} around {Time}, and I have what I owe you. Thank you for not telling Nadia. You didn't tell Nadia?

**DoorAfterCredit** · at the door · v3

- It's Wren. I have what I owe you. It's all singles. I'm sorry. It was a singles night.

**DoorAfterCredit_Wary** · at the door · v3

- It's Wren. Here's what I owe you. Could you cross me out while I watch?

**DoorAfterCredit_Loyal** · at the door · v3

- It's Wren. I have what I owe you, and a thank-you card. The card's blank. Nadia said don't write anything down.

**OrderAfterNoCredit** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}, and I have the money this time. I shouldn't have asked. Nadia was right.

**OrderAfterNoCredit_Wary** · phone text · v3

- Hi. {Amount} around {Time}. I'll pay. I won't ask again. I've been embarrassed for days.

**OrderAfterNoCredit_Loyal** · phone text · v3

- Hi! {Amount} around {Time}, with money. You were nice about saying no. Most people aren't that nice about saying yes.

**OrderAfterSentAway** · phone text · v3

- Hi, it's Wren. Did I do the knock wrong last time? {Amount} around {Time}, if it's okay to come back?

**OrderAfterSentAway_Wary** · phone text · v3

- Hi. You sent me away last time, and I went over the list twice. I did everything on it. {Amount} around {Time}?

**OrderAfterSentAway_Loyal** · phone text · v3

- Hi, last time seemed like a bad night. I hope this one's better. {Amount} around {Time}?

**DoorAfterSentAway** · at the door · v3

- Hi. It's Wren. Is now okay? I can come back. I'd rather not come back.

**DoorAfterSentAway_Wary** · at the door · v3

- It's Wren. Please just tell me if it's a no. I'll go. I'm good at going.

**DoorAfterSentAway_Loyal** · at the door · v3

- Hi, it's Wren. If tonight's bad too, just cough.

**OrderAfterWorseBag** · phone text · v3

- Hi, it's Wren. {Amount} around {Time}? The last one was a little different. Not bad. Different. I'm being polite.

**OrderAfterWorseBag_Wary** · phone text · v3

- Hi. {Amount} around {Time}. The last one wasn't as good. I'm supposed to say that out loud, so. It wasn't as good.

**OrderAfterWorseBag_Loyal** · phone text · v3

- Hi! {Amount} around {Time}? The last one was a bit off, but every kitchen has a bad night.

**OrderAfterBadBatch** · phone text · v3

- Hi, it's Wren. I'm better now. I was sick for a while. Could it be from a different batch this time? {Amount} around {Time}?

**OrderAfterBadBatch_Wary** · phone text · v3

- Hi. Nadia says I shouldn't buy from you again. I said you'd fix it. Please have fixed it. {Amount} around {Time}?

**OrderAfterBadBatch_Loyal** · phone text · v3

- Hi. I was really sick. I know you'd never mean to. Could you check it first? {Amount} around {Time}?

**DoorAfterBadBatch** · at the door · v3

- It's Wren. Could you look at it before you hand it over? Really look?

**DoorAfterBadBatch_Wary** · at the door · v3

- It's Wren. Nadia's on the phone. She wants to hear you say it's a new batch.

**DoorAfterBadBatch_Loyal** · at the door · v3

- Hi, it's Wren. I missed two shifts. I'm not mad. I'm just telling you the number.

**HighQuality** · phone text · v4

- It's Wren. I'm not supposed to review things. It was really good. That's not a review.

**LowQuality** · phone text · v4

- It's Wren. It was fine. Nadia says people say fine when they're being polite. So. It was fine.

**NewProduct** · phone text · v4

- Nadia says you have a new one. I don't know how she knows. I've stopped asking how she knows.

**RoomNoticed** · at the door · v5

- I'm not looking past the door. But if I were, I'd say it looks nice.

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- Hi, it's Wren. Could it be {Amount} this time, around {Time}? I've read the card twice and I think I'm allowed to ask.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- Hi, it's Wren. {Amount} around {Time}, please? The kitchen asked if I'd ask. Nobody's ever wanted me to be the one who asks.

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- Hi, it's Wren. Everybody who stays to put the chairs up is in. {Amount} around {Time}? I counted the money and then I counted them.

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- Hi, it's Wren. Just {Amount}, around {Time}. The last one was short when we shared it, so I said I didn't want mine. I did, a bit.

**Sharing_Half** · at the door · v6  
*Who a half is for: the kitchen at the Late Shift. Taking the bag, once.*

- It's for the cook, the dishwasher and the man who checks IDs. He still checks mine. I've worked there for years.

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: everybody who's there when the chairs go up. Taking the bag, once.*

- When the chairs are up we all sit on the floor. Nadia hasn't got a rule about floors. I looked.

**AskedTooMuch** · at the door · v4  
*Asked more than their most: they name their usual price*

- I pour drinks, I know a markup. {OfferPrice}, and we're still friends.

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

**OfferTakes** · phone text · v2

- hey no worries!! i'll take it. happy to pay whatever. see you then
- sounds great! that works for me. same time. thank you!
- yes please. whatever you've got is good. i'll be there

**OfferWaits** · phone text · v2

- no problem!! i'll wait for the whole one. let me know when you have it
- totally understand. no hard feelings. another day works great. which day were you thinking?
- that's ok! i'm flexible. i can wait. just text me any time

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

**CallAbout_FoilWindowHour** · at the door · v5

- Evening. Somebody called about a window with foil on it, all day long. You work nights, or does something in there?

**CallAbout_CustomerSick** · at the door · v3

- Evening. Somebody got sick this week, and this address came up when they were asked about it.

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

**Cooking** · phone text · v5  
*The day after a cooked meal. Dinner covers other smells (idea #168).*

- 4B. I SMELL ONIONS. FOR ONCE THAT'S ALL I SMELL. CARRY ON. -MGMT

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

**Comment_FoilWindowHour** · at the door · v5

- Hello, dear. I saw your window from the bus stop. Foil is for leftovers. Curtains are for windows. People will think you've got one or the other mixed up.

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

**Comment_FoilWindowHour** · paper note · v5

- 4B. The sun came off your window and hit me at the bus stop. I carried mail past a lot of foil windows. None of them were kitchens. - D.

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

### Val

**BulkText** · phone text · v1

- Val. House clearances. Kai says you've got more than you can shift. {PerGram} a gram, any condition short of mold. Tonight?
- Val. I've got the trolley and an empty tin. {PerGram} a gram for whatever nobody asked you for. Tonight?
- It's Val. Leftovers, {PerGram} a gram, sold as seen. Do I come up those stairs or not?

**BulkDoor** · at the door · v1

- Don't tidy up for me. I've seen worse, and I've carried it out.
- One tin, one price. Tip in what you won't miss.
- It's Val. Mind the trolley, that wheel's got opinions.

**BulkPaid** · at the door · v1

- Sold as seen.
- That's mine now. Don't ask where it sits on Sunday.
- Nice doing this while you still live here.

**BulkFull** · at the door · v1

- That's my tin full. Keep the rest for somebody who'll thank you.

**BulkEmpty** · at the door · v1

- Nothing? Suit yourself. I've carried lighter.
- Empty tin, empty trip. Next Saturday, then.

**BulkMoldy** · at the door · v1

- That one's grown a coat. I sell dead men's socks and I still won't sell that.

### Plumber

**Checkin** · phone text · v3

- how's the plant. don't send pictures. never send pictures
- you eating? not my business. you're my business
- slow day? slow days are how you know nobody's looking

**Buyback** · phone text · v4

- harvest's in? i'll take it all for {BuybackPrice}. less money, no knocking. offer stands till sundown

**DebtReminder** · phone text · v4

- {Debt} by day {DebtDueDay}. i'm not reminding you. i'm just saying numbers
- tuition. day {DebtDueDay}

**DebtLate** · phone text · v4

- you're late, student. late is a habit. don't start habits

**JarDamp** · phone text · v4  
*Cure.Jar.Damp: opening the jar in time saves the batch. Also the cut: a jar that went in wet, still soft after an airing.*

- still soft after an airing? it went in wet. get it out of there. that's the last free warning a jar gives you

**HarvestEarly** · phone text · v4

- you cut it early. i get it. i was broke once too

**HarvestLate** · phone text · v4

- you waited too long. now it's sleepy. sell it to somebody who can't sleep

**Advice_Hungry** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- it's eating itself from the bottom up. feed it. a little. it's a plant, not a buffet

**Advice_FeedBurn** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- curly tips. you overfed it. love is not a measurement

**Advice_PhLockout** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- twisted new leaves. it's hungry with its mouth taped shut. ask Denise about her little color drops. she'll make it sound fun

**Advice_HeatStress** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- folded leaves means it's cooking. give it some air. you're not making lunch

**Advice_SpiderMites** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- webs. you've got mites. they don't pay rent either. wash every leaf or lose every leaf

**Advice_FungusGnats** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- flies? you're watering too much. the flies just heard about it first

**Advice_PowderyMildew** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- looks like flour. isn't flour. cut those leaves off and get the air moving

**Advice_BudRot** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- gray fuzz. cut it out before it meets the others. don't get sentimental about a bud

**Advice_RootRot** · phone text · v4  
*Sent when the player hasn't met Denise yet, or asks Plumber.*

- limp and wet. that's the roots going. stop watering. walk away from the can

**BranchLeft** · phone text · v4  
*Grow cycle: Day 2: a cut branch on the handle*

- left a branch on your door handle. it's in a bag. it's not a present. ok it's a small present

**BranchHang** · phone text · v4  
*Grow cycle: Teaching: hang it away from the lamp*

- hang it upside down. not by the lamp. near the lamp is how you make toast. dark's nice. ish

**BranchStem** · phone text · v4  
*Grow cycle: Teaching: the stem test*

- bend a stem. if it snaps, it's dry. if it folds, it's not. sometimes it just sulks

**BranchJar** · phone text · v4  
*Grow cycle: Teaching: jarring*

- dry goes in a jar. lid on. a clean one. it can have had pickles. it shouldn't smell like it

**BranchLid** · phone text · v4  
*Grow cycle: Teaching: soft in the jar*

- goes soft again in the jar, that's the sweat. normal. lid off a while. not all week

**SeedsLast** · phone text · v4  
*Grow cycle: The last seed is planted*

- that was your last seed. text me when you want more. or don't. no, do

**SeedsSent** · phone text · v4  
*Grow cycle: Seeds delivered*

- seeds are on your door handle. don't make it weird. ok, a little weird is fine

**PacketSlow** · phone text · v4  
*Grow cycle: Noon on day 3: the slow packet and the timer are on the handle*

- new seed on your door handle, and a timer for the lamp. a slow one, for when the pot's free. homework: read the packet. twice. ok, once

**Label_Cut** · paper note · v4  
*Grow cycle: The stash jar's label, in Plumber's hand. A line comes with its slice*

- cut: when the loupe said cloudy

**Label_Hung** · paper note · v4  
*Grow cycle: The stash jar's label, in Plumber's hand. A line comes with its slice*

- hung: on the line, not by the lamp

**Label_Stems** · paper note · v4  
*Grow cycle: The stash jar's label, in Plumber's hand. A line comes with its slice*

- stems: snapped

**Label_Glass** · paper note · v4  
*Grow cycle: The stash jar's label, in Plumber's hand. A line comes with its slice*

- in glass: two days, aired twice

### Mom

**Missed** · voicemail · v5

- Hi, it's me again. Not calling about anything. Just calling. Call me back.
- It's Mom. I made too much soup. That's the whole message. Love you.
- I'm calling from the bus. A man here is eating a whole rotisserie chicken. That's all. I thought you'd want to know.

### Denise

**Advice_Hungry** · phone text · v4

- Dropping its bottom leaves? It's hungry. Feed it a little, then give it a day to think about it.

**Advice_FeedBurn** · phone text · v4

- Curled tips mean too much food. Plain water next time, and the time after that.

**Advice_PhLockout** · phone text · v4

- Twisted new leaves? The food's in there and it can't get at it. Test the water before you add anything.

**Advice_HeatStress** · phone text · v4

- When the leaves fold up like that, they're hot. Raise the lamp, or get some air moving.

**Advice_SpiderMites** · phone text · v4

- Webs and pale dots? You've got company. Wash the leaves, underneath too, and then do it again. They have cousins.

**Advice_FungusGnats** · phone text · v4

- Little flies mean the top of the soil never dries. Let it, and they'll go and find a wetter tomato.

**Advice_PowderyMildew** · phone text · v4

- White powder on the leaves is mildew. Take those leaves off and get some air through. It loves a shut door.

**Advice_BudRot** · phone text · v4

- Gray and soft is rot, and rot travels. Cut that part out today, and a bit more than you want to. I'm sorry. That one's never good news.

**Advice_RootRot** · phone text · v4

- Limp in wet soil means the roots are drowning. No water until that pot feels light. Sometimes it's too late, and that happens to everybody once.

**Sells_Lamp_SP100** · phone text · v4

- Good choice. Your tomatoes won't know what month it is. Hang it where they can't touch it.

**Sells_GrowTent_2x4** · phone text · v4

- Four tomatoes fit in that, if they get along. Mind your window at night. It glows.

**Sells_Lamp_SP200** · phone text · v4

- That's a lot of lamp for a salad. I noticed, and now I've stopped noticing.

**Sells_Timer_Outlet** · phone text · v4

- It's the cheapest thing on my shelf, and the one people come back to thank me for.

**Sells_Meter_ThermoHygro** · phone text · v4

- Read it before you touch anything. Most people change three things and then look.

**Sells_Kit_pH** · phone text · v4

- Test the water before you blame the tomato. It's usually the water.

**Sells_Filter_Water** · phone text · v4

- City water's fine for people. Tomatoes are fussier than people.

**Sells_Loupe_60x** · phone text · v4

- For looking at tomatoes very, very closely. Everybody needs a hobby.

**Sells_Scale_Jeweler** · phone text · v4

- For weighing tomatoes to the hundredth of a gram. I've heard of stranger recipes.

**Sells_Weight_Calibration** · phone text · v4

- Fifty grams, today and every day. It keeps your scale from fibbing about the tomatoes.

**Sells_DryingLine** · phone text · v4

- Dried tomatoes, how lovely. Leave room between them, so the air gets around.

**Sells_Jars_Cure** · phone text · v4

- Canning jars. Leave some room at the top, open them every day, and don't tell me what's in them.

**Sells_Bags_Mylar_50** · phone text · v4

- Those keep tomatoes fresh on the way to a friend's. I'm glad you have so many friends.

**Sells_RollingPapers_50** · phone text · v4

- Little paper sleeves. For your seed labels, I expect. I've stopped asking what people label.

**Sells_Food_Plant** · phone text · v4

- Half of what the label says, dear. The label wants to sell you another bottle, and so do I.

**Sells_Spray_Leaf** · phone text · v4

- Get under the leaves too. And stop once it's fattening up, dear. Nobody wants spray on their salad.

**Sells_Traps_Sticky** · phone text · v4

- Lay one by the pot. They only catch the flies that can fly, so let the soil dry out as well.

**Sells_Bugs_Helpful** · phone text · v4

- Open the cup by the tomato and let them work. They leave when the food runs out, like most guests.

**Sells_Fixer_Ph** · phone text · v4

- A few drops in the watering can, then wait a day. If the leaves were twisted, watch the new ones and not the old ones.

**Sells_Cleaner_Closet** · phone text · v4

- Scrub it when it's empty, before the next tomato moves in. Trouble likes to wait in the corners.

**Recovered** · phone text · v4

- See? A tomato wants to live. You only have to stop helping it so much.

**Lesson** · phone text · v4  
*A later lesson over the phone, picked at random.*

- Lift the pot. A light pot's thirsty and a heavy one isn't. You don't need a gadget for that. I'll still sell you one.
- If you change something, change one thing. Then wait. Otherwise you'll never know which one of you fixed it.
- Turn the pot a little every day. Everything leans toward the light if you let it. People too.

**ShiftDone** · phone text · v5  
*The evening after a shift (idea #108).*

- You did fine today. You only sold one person the wrong dirt, and they needed humbling.
- A customer asked for the nice one. I said they're all nice. They said the tired one. So that's you.

**ShiftMissed** · phone text · v5

- You weren't here at ten. The soil moved itself, and it did a worse job. Call next time.

**ShiftTired** · phone text · v5  
*The player came to work tired (mechanic M8).*

- You yawned at a customer. They yawned back, so I'll let it go. Sleep more.

### Emmett

**DoorHello** · at the door · v4  
*Kai is a bike courier and one of the player's regulars.*

- Nowish. Box. Four floors. You know how this goes.
- It's Emmett again. The app says we're a match. I told it we just both know where this door is.
- This one's heavy. I'm not asking. I'm telling you for my back's sake.
- A guy on a bike raced me up this street once. He won. I was carrying a couch.

**Thanks** · at the door · v4

- Eight seconds. That's a record. Don't tell anyone, or they'll make it the rule.
- It needs a photo of the box at the door. Smile. Not you. The box.

**SeesGrow** · at the door · v4  
*Any delivery after the first with the grow in sight.*

- The closet's on again. I'm still not asking. The app's still asking.
- I'm looking at the box. I'm only looking at the box. That's a lot of light on the box.

### Nowish

**OrderPlaced** · phone text · v4  
*Automatic texts. The words in capitals are dropped in by a machine.*

- Thanks for your order! EMMETT is on the way and feels GREAT about it.
- Good news! Your order is ALMOST almost there.

**DriverNear** · phone text · v4

- EMMETT is in your building! Please be VISIBLE.

**Delivered** · phone text · v4

- Delivered in NINE seconds! Please rate EMMETT. Anything under five stars makes EMMETT sad.

**NoAnswer** · paper note · v4  
*A slip pushed under the door.*

- SORRY WE MISSED YOU! EMMETT waited NINE seconds. We'll try again tomorrow. Have a NOWISH day!

### Odile Penn

**News_Open** · on the radio · v5  
*Every bulletin is News\_Open, two stories, the weather and News\_Close, about 20 to 30 seconds in all.*

- This is Corvale, at the top of the hour. I'm Odile Penn. Here's what happened, in order.

**News_Close** · on the radio · v5

- That's the news. There'll be more of it.

**News_Bus** · on the radio · v5

- The number nine bus is running eleven minutes late. The county describes this as an average.

**News_Robot** · on the radio · v5

- A local warehouse has named its employee of the month. For the third month in a row, it's the robot.

**News_Goose** · on the radio · v5

- One lane under the viaduct is closed because of a goose. It's expected to move when it's ready.

**News_Rent** · on the radio · v5

- Rents in Kilnside went up again this quarter. Tenants said they'd been expecting it.

**News_TipLine** · on the radio · v5  
*Only after the sheriff's flyer (Heat.Tipline.Posted). The news may say what the block has noticed, never what the player did.*

- The sheriff's office reports a busy week for its tip line. Most of the calls were about parking.

**News_Grid** · on the radio · v5

- The power company says the grid is holding up well, considering.

**News_GardenShow** · on the radio · v5

- The Kilnside garden show opens on Saturday. Organizers are expecting tomatoes.

**News_Dry** · on the radio · v5

- No rain today. The forecast calls it a day.

**News_Rain** · on the radio · v5

- Rain today. The weather service recommends being indoors.

**News_Storm** · on the radio · v5  
*The morning before an outage caused by a storm: the player's one warning.*

- A storm is on its way. The power company asks everyone to put a candle where they can find it in the dark.

**News_Outage** · on the radio · v5  
*The first bulletin after Power.Restored.*

- Power is back on in most of Kilnside. The company blames a squirrel. The squirrel couldn't be reached.

**News_Friendly** · on the radio · v5

- A survey finds Kilnside is the friendliest neighborhood in the county. People drop in. They don't stay long.

**News_NightOwls** · on the radio · v5

- Kilnside residents are staying up later. A sleep expert advises against it. She was reached at one in the morning.

**News_Stairs** · on the radio · v5

- A Tallow Street landlord says his stairs are wearing out early. He has asked people to use them less.

**News_NewFaces** · on the radio · v5

- The county says new people are discovering Kilnside. It's looking into why.

**News_Smell** · on the radio · v5

- Residents of a Tallow Street building reported a smell on the stairs. The gas company came. It isn't gas.

**News_Glow** · on the radio · v5

- Callers asked about a glow over Tallow Street at night. The weather service says it isn't weather.

**News_Hum** · on the radio · v5

- The county sent someone to look into a hum in Kilnside. The inspector agreed that it was a hum.

**News_Meters** · on the radio · v5

- Corvale Power and Light reports record demand in Kilnside. It has thanked its customers and raised its prices.

**News_Bins** · on the radio · v5

- Collectors have named the best-smelling bin in Kilnside. The building it belongs to hasn't come forward.

**News_Drivers** · on the radio · v5

- Delivery drivers reported four hundred unusual things at the door last month. Most of them were dogs.

**News_Landlords** · on the radio · v5

- The landlords' association held its yearly dinner. The main topic was smells. The second was the fish.

**News_Plumbers** · on the radio · v5

- The plumbers' guild has voted against a code of silence. Members said they'd rather not say why.

**News_Bang** · on the radio · v5

- Somebody in Kilnside has finished putting up a shelf. Neighbors on three floors have sent congratulations.

**News_Noodles** · on the radio · v5

- The fire department reminds residents that noodles need water. It didn't say what had brought this on.

**News_Foil** · on the radio · v5

- Drivers on Tallow Street report a blinding light at about noon. The county believes it's a window.

**News_Unwell** · on the radio · v5

- Corvale General says more people than usual came in feeling unwell. Most couldn't say what they'd had.

**News_LookIn** · on the radio · v5

- The retired bus workers' club meets on Thursday. It asks you to look in on anyone you haven't seen lately.

**News_Inspector** · on the radio · v5

- The county is inspecting more buildings in Kilnside. The inspector was described, by everyone, as thorough.

**News_Passed** · on the radio · v5

- A Kilnside apartment passed its county inspection this week. The inspector called it boring, twice.

**News_Patrol** · on the radio · v5

- The sheriff's office has doubled patrols in Kilnside. It's one car, going round twice.

**News_Doors** · on the radio · v5

- Sheriff's deputies knocked on doors in Kilnside this week. Some people weren't in, quite loudly.

**News_QuietWeek** · on the radio · v5

- The sheriff's tip line has had its quietest week of the year. A deputy checked that it was plugged in.

**News_FakeBills** · on the radio · v5

- The bank says counterfeit twenties are going around. It says you can tell them apart by looking.

**News_Prices** · on the radio · v5

- Prices went up again this week. Nobody knows who decided this. Everyone agrees it was somebody else.

**News_Job** · on the radio · v5

- Unemployment in Kilnside has fallen by one. The county is taking the credit.

**News_Tomato** · on the radio · v5

- First prize at the Kilnside garden show went to a tomato. The runner-up was also a tomato.

**News_Pipes** · on the radio · v5

- Heavy rain fell inside a Kilnside building yesterday. The weather service says that one isn't theirs.

**News_Scales** · on the radio · v5

- Sales of kitchen scales are up in Kilnside. A shopkeeper says people just want to be sure.

**News_GoodMood** · on the radio · v5

- Kilnside residents were in a good mood this week. Economists have been sent for.

**Ident_Name** · on the radio · v5

- This is Corvale Radio, one hundred nine point one. The news, and then the weather.

**Ident_Dial** · on the radio · v5

- This is Corvale Radio. If you'd prefer this with shouting, turn the dial slightly to the right.

**Ident_Nobody** · on the radio · v5

- You're listening to Corvale Radio. Nobody is making you.

**Song_AfterRain** · on the radio · v5

- That's all the news until seven. This is Calder Street, After Rain. The label has worn off the rest.

**Song_ThirdShift** · on the radio · v5

- If you're still up, this is Third Shift. If you're working, thank you. If you aren't, good luck.

**News_Pothole** · on the radio · v6

- The pothole on Kiln Street is ten years old today. The county sent a card.

**News_Statue** · on the radio · v6

- Calder's missing statue has been found. It was behind the other statue.

**News_BusOnTime** · on the radio · v6

- The number nine bus arrived on time this morning. Nobody was there.

**News_GooseMoved** · on the radio · v6

- The goose has left its lane under the viaduct. It's now in the other lane.

**News_Brickworks** · on the radio · v6

- The brickworks won't be reopening. It closed forty years ago, and the county has finished its review.

**News_Library** · on the radio · v6

- A library book has come back thirty-one years late. The reader said the ending wasn't worth it.

**News_RobotFridays** · on the radio · v6

- The warehouse robot has asked for Fridays off. The company is considering it. The staff asked first.

**News_Viaduct** · on the radio · v6

- The viaduct has been measured again. It's still there, and it's still the city line.

**News_Elevator** · on the radio · v5

- The courthouse elevator is out of order. People are asked to be innocent on the ground floor.

**News_Meeting** · on the radio · v5

- The council met to discuss how long its meetings are. The meeting continues.

**News_Trumpet** · on the radio · v5

- Lost property at the bus station this week: nine umbrellas, four gloves, and a trumpet.

**News_Clock** · on the radio · v5

- The clock on Market Hall is four minutes slow. The council has asked the city to allow for it.

**News_Survey** · on the radio · v5

- Six in ten Corvale residents say they'd rather not say. The other four weren't home.

**News_Choir** · on the radio · v5

- The choir at St. Brannoc's needs tenors for its next concert. It has enough of everything else.

**News_Tuesday** · on the radio · v5

- The weather service has apologized for last Tuesday. It didn't say what for.

**News_Bench** · on the radio · v6

- A new bench has been put in on Calder Street. It faces the old bench.

**News_Pigeons** · on the radio · v6

- The pigeons are back on the courthouse roof. The net has gone back to the shop.

**News_FreeParking** · on the radio · v6

- Parking on Arch Street will be free from Monday. The spaces are being removed on Sunday.

**News_FunRun** · on the radio · v6

- The Corvale fun run was won by a man who says he was running for the bus.

**News_Recycling** · on the radio · v6

- The county's new guide to recycling is forty pages long. It can't be recycled.

**Ad_Sunup** · on the radio · v6

- Sunup Grocery, on Tallow Street. Bread, batteries, and change for a twenty, for a small fee. The fee is the polite part.

**Ad_Brothwick** · on the radio · v6

- Brothwick Cup Noodles. Three minutes, hot water, and you've had dinner. Brothwick. It counts.

**Ad_Hardware** · on the radio · v6

- Corvale Hardware. Everything but the reason. If you have to ask what it's for, so will we.

**Ad_Nowish** · on the radio · v6

- Nowish. It's on its way. It has been since Tuesday.

**Ad_FreshAlibi** · on the radio · v6

- Fresh Alibi air fresheners. Now in Linen, Meadow, and Nobody Was Here.

**Ad_Mattress** · on the radio · v6

- The Mattress Question, on Quarry Road. Our closing-down sale is in its eleventh year. Everything must go. Nothing has.

**Ad_TillFriday** · on the radio · v6

- Till Friday. Borrow a hundred today. On Friday, we'll talk.

**Ad_BarelyMobile** · on the radio · v6

- Barely Mobile. Coverage across most of Kilnside, if you stand by the window.

**Ad_Pizza** · on the radio · v6

- Pizza Eventually. Thirty minutes, or later than that.

**Ad_SaySomething** · on the radio · v6

- A message from the Corvale County Sheriff's Office. If you see something, say something. If it's parking, say something else.

### Buck Tarrant

**News_Open** · on the radio · v5

- It's the top of the hour, and it's already a bad one. I'm Buck Tarrant. Here's what they did NOW.

**News_Close** · on the radio · v5

- That's the news. I didn't make it up. I wish I HAD.

**News_Bus** · on the radio · v5

- The number nine is late. AGAIN. Eleven minutes! A man could retire at that bus stop. One of them HAS.

**News_Robot** · on the radio · v5

- Employee of the month at the warehouse? The ROBOT. Third time running! It doesn't even come to the lunch!

**News_Goose** · on the radio · v5

- ONE goose has closed a road. One! And nobody at the county has the nerve to TALK to it!

**News_Rent** · on the radio · v5

- Rents in Kilnside are UP again! You know what's coming DOWN? The CEILINGS!

**News_TipLine** · on the radio · v5

- The tip line is ringing off the wall, and what are you people calling about? PARKING!

**News_Grid** · on the radio · v5

- They say the grid is holding up well, CONSIDERING. Considering WHAT?

**News_GardenShow** · on the radio · v5

- The garden show's on Saturday, and they want you to PAY to look at a tomato. I HAVE a tomato!

**News_Dry** · on the radio · v5

- No rain today. Don't get comfortable. That's how they GET you.

**News_Rain** · on the radio · v5

- RAIN! They knew! They always know, and they tell you when you're already WET!

**News_Storm** · on the radio · v5

- BIG storm coming! Find your candles! Find them NOW, while you can still SEE them!

**News_Outage** · on the radio · v5

- The lights are back on, and who are they blaming? A SQUIRREL. It's always the little guy!

**News_Friendly** · on the radio · v5

- Kilnside is the friendliest neighborhood in the county! Everybody visits everybody! I've had the kettle on since NOVEMBER!

**News_NightOwls** · on the radio · v5

- Who is knocking on doors at MIDNIGHT? Somebody is! I know, because I was up! I'm ALWAYS up!

**News_Stairs** · on the radio · v5

- A landlord wants people to walk on his stairs LESS. They're stairs! What do we do instead, CLIMB?

**News_NewFaces** · on the radio · v5

- NEW people in Kilnside! On purpose! Nineteen years I've been here, and nobody's shown me what the appeal IS!

**News_Smell** · on the radio · v5

- There's a smell on Tallow Street, and the gas company says it isn't THEIRS! So whose IS it?

**News_Glow** · on the radio · v5

- There's a GLOW over Tallow Street, and the weather service says it isn't weather! What do we PAY them for?

**News_Hum** · on the radio · v5

- There's a hum in Kilnside, all night! The county sent a man to listen. He says he quite LIKED it!

**News_Meters** · on the radio · v5

- The power company had a record month, and how do they say thank you? They put the price UP!

**News_Bins** · on the radio · v5

- There's an award for the best-smelling BIN! Nineteen years I've done this job, and I've won NOTHING!

**News_Drivers** · on the radio · v5

- Delivery drivers get nine SECONDS at your door, and they're writing REPORTS? Write down where my package went!

**News_Landlords** · on the radio · v5

- The landlords held a DINNER to talk about smells! You know who paid for it? Go and smell your RENT!

**News_Plumbers** · on the radio · v5

- The plumbers VOTED on keeping their mouths shut about what they see! It was close! It was TOO close!

**News_Bang** · on the radio · v5

- Somebody in Kilnside is BANGING. One bang! Then nothing! I can't sleep until I hear the OTHER one!

**News_Noodles** · on the radio · v5

- The fire department is telling grown adults to put WATER in their noodles! We're not going to MAKE it!

**News_Foil** · on the radio · v5

- Somebody on Tallow Street has gift-wrapped a WINDOW! In FOIL! I had to pull over!

**News_Unwell** · on the radio · v5

- People are getting SICK, the hospital asks what they had, and everybody says soup. Who's MAKING this soup?

**News_LookIn** · on the radio · v5

- The bus workers' club wants you to look in on people. No jokes. Go and knock. I'll wait.

**News_Inspector** · on the radio · v5

- The county's coming to look at your building! They'll write down everything that's wrong! Bring them more PAPER!

**News_Passed** · on the radio · v5

- An apartment in Kilnside PASSED an inspection! Frame it! Best news I've read since they HIRED me!

**News_Patrol** · on the radio · v5

- Twice the patrols in Kilnside! It's one car, going round TWICE! I waved! It didn't wave BACK!

**News_Doors** · on the radio · v5

- Deputies are knocking on doors in Kilnside! One of them knocked on MINE! He wanted an AUTOGRAPH!

**News_QuietWeek** · on the radio · v5

- NOBODY called the tip line! A whole week! You people used to CARE what your neighbors were doing!

**News_FakeBills** · on the radio · v5

- Fake twenties are going around! I checked my wallet. I don't have ANY twenties! I'm SAFE!

**News_Prices** · on the radio · v5

- Everything's gone UP! I asked why! They said everything's gone up! That's not a reason, that's an ECHO!

**News_Job** · on the radio · v5

- ONE person got a job, and the county threw a party! They let the ROBOT cut the cake!

**News_Tomato** · on the radio · v5

- The tomato won! Of COURSE the tomato won! There were eleven entries, and they were ALL tomatoes!

**News_Pipes** · on the radio · v5

- It's raining INSIDE a building in Kilnside! And you know what the landlord sent? A BUCKET!

**News_Scales** · on the radio · v5

- Everybody's buying a kitchen SCALE! Nobody trusts anybody! I weighed my sandwich! It was LIGHT!

**News_GoodMood** · on the radio · v5

- People in Kilnside are HAPPY! Smiling! In the street! I don't like it, and nobody will tell me WHY!

**Ident_Name** · on the radio · v5

- This is Corvale LOUDER! One hundred nine point five! The same news, but we MEAN it!

**Ident_Dial** · on the radio · v5

- Corvale Louder! If you want the news read to you like a bedtime story, go LEFT!

**Ident_Nobody** · on the radio · v5

- You're listening to Corvale Louder! GOOD! Somebody has to!

**Song_RentIsDue** · on the radio · v5

- That's it! I've run out of news! Here's Rent Is Due! It IS, by the way! Check the CALENDAR!

**Song_OneRecord** · on the radio · v5

- It's two in the morning, and I've got ONE record! Here it is AGAIN!

**News_Pothole** · on the radio · v6

- The pothole's ten years OLD! They had a cake! They put the cake IN the pothole!

**News_Statue** · on the radio · v6

- They found the statue! It was behind the OTHER statue! We paid a man three WEEKS to look for it!

**News_BusOnTime** · on the radio · v6

- The number nine was on TIME! Everybody missed it! Nobody told us it could DO that!

**News_GooseMoved** · on the radio · v6

- Good news! The goose MOVED! It moved to the other LANE!

**News_Brickworks** · on the radio · v6

- The county took a YEAR to decide not to reopen the brickworks! There's a TREE growing out of it!

**News_Library** · on the radio · v6

- A library book came back thirty-one years late! The fine's bigger than my CAR! He didn't even LIKE it!

**News_RobotFridays** · on the radio · v6

- The ROBOT wants Fridays off! And they'll GIVE it to him! I asked in March!

**News_Viaduct** · on the radio · v6

- They MEASURED the viaduct! It hasn't moved! It's a viaduct! What were they HOPING for?

**News_Elevator** · on the radio · v5

- The courthouse elevator's BROKEN again! Justice is on the third floor, and I've got bad KNEES!

**News_Meeting** · on the radio · v5

- The council's STILL in that meeting! The one about how long the meetings are! Somebody open a WINDOW!

**News_Trumpet** · on the radio · v5

- Somebody left a TRUMPET on the bus! How do you get all the way home and not NOTICE?

**News_Clock** · on the radio · v5

- The Market Hall clock's four minutes SLOW! So I wasn't late! Nobody in this town has EVER been late!

**News_Survey** · on the radio · v5

- They did a SURVEY, and nobody would tell them anything! That's the first good thing I've heard about this town!

**News_Choir** · on the radio · v5

- The choir needs TENORS! So I went! I sang! They said they'd had somebody QUIETER in mind!

**News_Tuesday** · on the radio · v5

- They've APOLOGIZED for last Tuesday! What happened on Tuesday? I was HERE on Tuesday!

**News_Bench** · on the radio · v6

- There's a new bench, and it faces the OLD bench! So now you've got to look at PEOPLE!

**News_Pigeons** · on the radio · v6

- We bought a net to keep the pigeons OFF! Forty feet of it! They're using it as a HAMMOCK!

**News_FreeParking** · on the radio · v6

- Free PARKING on Arch Street! And do you know what they did next? They took away the SPACES!

**News_FunRun** · on the radio · v6

- Some man won the fun run, and he wasn't even IN it! He was after the BUS!

**News_Recycling** · on the radio · v6

- FORTY pages about recycling! I put mine in the bin, and it was the WRONG BIN!

**Ad_Sunup** · on the radio · v6

- Sunup Grocery! They'll change your twenty for a FEE! It's robbery, and it's the NICEST robbery in town!

**Ad_Brothwick** · on the radio · v6

- Brothwick Cup Noodles! Is it dinner? It's HOT! It's in a cup! It COUNTS!

**Ad_Hardware** · on the radio · v6

- Corvale Hardware! They'll ask what you're building! You tell them a SHELF! It's ALWAYS a shelf!

**Ad_Nowish** · on the radio · v6

- Nowish! It'll be there NOWISH! They put it in the NAME! You can't even complain!

**Ad_FreshAlibi** · on the radio · v6

- Fresh Alibi! It smells like NOBODY was here! What does nobody smell like? LINEN!

**Ad_Mattress** · on the radio · v6

- The Mattress Question is closing DOWN! Eleven years! I've bought three mattresses out of PITY! Shut the door, then!

**Ad_TillFriday** · on the radio · v6

- Till Friday! They lend you a hundred today, and on FRIDAY they want it back, and it's brought its FRIENDS!

**Ad_BarelyMobile** · on the radio · v6

- Barely Mobile! Coverage EVERYWHERE! Everywhere you're not STANDING!

**Ad_Pizza** · on the radio · v6

- Pizza Eventually! I ordered at LUNCH! It's dark out! And you know what? It was GOOD!

**Ad_SaySomething** · on the radio · v6

- The sheriff says if you see something, SAY something! I say something every DAY! They changed their number!

### Ash

**OfferLess** · phone text · v1  
*Your own text when you offer a smaller bag (docs/proposals/cheap-buyer-and-offers.md).*

- Short this week. I can do {Amount}.
- Running low. I can do {Amount} if that works.
- Haven't got the lot. I've got {Amount} for you, same time.

**Inspect_Mirror** · looking at something · v5  
*Never describe the character: the player made them.*

- You look like someone with a plan. Nice try, face.
- The mirror has a crack in it. One of us was here first.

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
*Looking at the stash jar in the closet. It holds FrontedProductGrams of ready buds (8 g in version one, free), and its name fills {ProductName} until the player names their own harvest. Nobody says who Plumber is until version 3.*

- A little jar with masking tape on the lid. In marker: PLUMBER'S CHOICE. Whoever Plumber is, they left you a head start.

**Inspect_SeedPacket** · looking at something · v1  
*Shows once for each player, the first time they pick up the seed packet. Northern Lights Auto is the strain's name, so another strain needs its own situation. Auto is short for autoflower: it flowers by age.*

- Northern Lights Auto, says the packet. People fly a long way to see those. Mine are going in a closet.

**Inspect_Soil** · looking at something · v1  
*Shows once for each player, the first time they pick up the potting mix.*

- Somebody paid money for this dirt. There's a whole planet of it outside for free.

**Inspect_Pot** · looking at something · v1  
*Shows once for each player, the first time they fill the pot.*

- A pot made of cloth. It's sturdier than it sounds. Most things here aren't.

**Inspect_Lamp** · looking at something · v1  
*Shows once for each player, the first time they raise or lower the lamp. The company is the player's business.*

- One lamp, pointed at one pot. That's the whole company.

**Inspect_WateringCan** · looking at something · v1  
*Shows once for each player, the first time they pick up the watering can.*

- A watering can. The most legal thing in the apartment.

**Inspect_Scissors** · looking at something · v1  
*Shows once for each player, the first time they pick up the trim scissors.*

- Little scissors. Good for a long evening of very small decisions.

**Inspect_SealedBag** · looking at something · v1  
*Shows once for each player, the first time they pick up a sealed bag of product.*

- It weighs less than my keys, and it's worth more than my coat.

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

**Inspect_Scale** · looking at something · v1  
*Shows once for each player, the first time they step away from the scale.*

- It says POCKET SCALE on the side. Nobody has ever pocketed one for a good reason.

**Inspect_Ledger** · looking at something · v5

- Who owes what. Useful. Also exactly the kind of notebook that ends up in a courtroom.

**Inspect_Window_Foil** · looking at something · v5

- No light gets out. No light gets in. From the street it must look like a baked potato.

**Inspect_Exhaust_FanBox** · looking at something · v5

- Homemade. It sounds homemade.

**Quiet_Morning** · a thought, shown as a subtitle · v4  
*A quiet room in the browser game, once a run, in this order. Only what is true on any day: no weather, no plant, no names you haven't met.*

- Nobody texts this early. The whole trade runs on people who sleep in.
- Somebody downstairs is sawing something. I've decided it's wood.
- The radiator ticks twice and gives up. I respect the routine.
- There's a record playing through the wall. One side, then the other, then the first side again.
- The number nine pulls up outside, late. Nobody at the stop looks surprised.
- Four floors of other people's breakfast come up the stairs. Mine was tap water.
- A door closes on every floor, one after the other. People with jobs.
- The mail's here. Somebody on this floor gets to it before it lands.
- There are two stains on the ceiling. I've started calling them partners.
- Water runs through the wall for a long time. Somebody's having a better start than me.
- I practice my face for the door. It needs work.

**Quiet_Afternoon** · a thought, shown as a subtitle · v4  
*A quiet room in the browser game, once a run, in this order. Only what is true on any day: no weather, no plant, no names you haven't met.*

- The building goes quiet after lunch. Everybody who works is out. Everybody who doesn't is listening.
- A dog barks downstairs, once, like it's filing a complaint.
- I could clean. The room and I look at each other, and we both let it go.
- Somebody stops in the hall. Somebody goes on. I can breathe any time now.
- Rent's a small number if you say it fast.
- Somebody next door laughs at something. I wait to hear whether it's me.
- I add it all up in my head again. The rent hasn't moved.

**Quiet_Evening** · a thought, shown as a subtitle · v4  
*A quiet room in the browser game, once a run, in this order. Only what is true on any day: no weather, no plant, no names you haven't met.*

- Somebody's frying onions downstairs. I hope they never stop.
- A siren, a long way off. It goes the other way. They always sound like they're thinking about it.
- The number nine again, still late. It's the only thing in Corvale you can count on.
- The third stair from the top creaks. I never noticed that before I had something to hide.
- This is the hour other people watch television. I can hear most of it.
- Across the street the windows go dark one by one. Every one of them has a door that locks.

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

**Notebook_FairWeight** · paper note · v3  
*The notebook of who owes what (#228), in Ash's handwriting. It writes a line for each thing a regular will remember: Notebook\_ plus the row of Economy/DT\_TrustEvents. Found in a search, it's evidence.*

- {Customer}. Right weight. Nothing to add.

**Notebook_LightBag** · paper note · v3

- {Customer} got a light one. {Customer} knows.

**Notebook_HeavyBag** · paper note · v3

- {Customer} got extra. On purpose. Mostly.

**Notebook_OnTime** · paper note · v3

- {Customer}. Answered the door like a professional.

**Notebook_Late** · paper note · v3

- Left {Customer} in the hallway too long.

**Notebook_MissedMeeting** · paper note · v3

- {Customer} knocked. Nobody answered. Nobody was me.

**Notebook_BetterThanUsual** · paper note · v3

- Best bag {Customer}'s had from me. Do that again.

**Notebook_WorseThanUsual** · paper note · v3

- {Customer} got a worse one than last time. Didn't mention it. Will.

**Notebook_PriceBelowUsual** · paper note · v3

- Charged {Customer} less. Either friendly or soft.

**Notebook_PriceAboveUsual** · paper note · v3

- Charged {Customer} more. {Customer} did the math out loud.

**Notebook_GaveCredit** · paper note · v3

- {Customer} owes {Owed}. Written down, so it's real.

**Notebook_RefusedCredit** · paper note · v3

- {Customer} asked to go on the book. Said no. Felt like a bank.

**Notebook_SoldBadBatch** · paper note · v3

- {Customer} got sick. That was my bag.

**Notebook_SlowReply** · paper note · v3

- Took too long to text {Customer} back.

**Notebook_NoReply** · paper note · v3

- Never answered {Customer}. That's an answer.

**Notebook_SentAway** · paper note · v3

- Sent {Customer} home with nothing.

**Notebook_LikedSample** · paper note · v3

- {Customer} liked the free one. Free is a kind of advertising.

**Notebook_DislikedSample** · paper note · v3

- Gave {Customer} the bottom of the jar. {Customer} could tell.

**Notebook_BroughtLate** · paper note · v3

- Got to {Customer}'s late. Blamed the road.

**Notebook_NeverBrought** · paper note · v3

- Said I'd bring it to {Customer}. Didn't.

**Notebook_LeftTheirDoor** · paper note · v3

- Went all the way to {Customer}'s and sold nothing. Good walk.

**Notebook_PaidBack** · paper note · v3

- {Customer} paid up. Crossed out. Pressed hard.

**Notebook_StoppedTexting** · paper note · v3

- {Customer} doesn't text anymore.

**Notebook_NobodyOwes** · paper note · v3

- Nobody owes anybody anything. Suspicious.

**NotebookAbout_Lenny** · paper note · v3  
*The first page: a line about each person who has bought here, added after their first visit.*

- Lenny. Two knocks, then one. Pays in fives.

**NotebookAbout_Kai** · paper note · v3

- Kai. Same robot. Brings people.

**NotebookAbout_Nadia** · paper note · v3

- Nadia. Weighs everything. Weighs her mail.

**NotebookAbout_Stranger** · paper note · v3

- Tobes. ???

**NotebookAbout_Referral** · paper note · v3

- Wren. One knock. Late. Nadia's rules.

**NotebookAbout_Undercover** · paper note · v3

- Mitch. Runs a warehouse. Which one?

**CountingCash** · a thought, shown as a subtitle · v3  
*A thought while counting cash note by note at the door (#69).*

- Fives, a ten, another five. It's a lot of paper for not a lot of money.
- Count it once for the total. Count it again because Plumber said so.

**FakeBillNoticed** · a thought, shown as a subtitle · v3  
*When the player looks closer at a fake bill (#179). Speaking up or taking it plays Stranger\_FakeBill.*

- One of these feels wrong. Too smooth. Too proud of itself.

**Trouble_Hungry** · a thought, shown as a subtitle · v4  
*Grow.Trouble.Hungry: the first time the sign can be seen on a plant.*

- It's dropping its lowest leaves, one at a time, like it's paying bills.

**Trouble_FeedBurn** · a thought, shown as a subtitle · v4  
*Grow.Trouble.FeedBurn: the first time the sign can be seen on a plant.*

- The tips of the leaves are curling. I fed it like it was a holiday.

**Trouble_PhLockout** · a thought, shown as a subtitle · v4  
*Grow.Trouble.PhLockout: the first time the sign can be seen on a plant.*

- The new leaves are coming in twisted, like they'd rather not be here.

**Trouble_HeatStress** · a thought, shown as a subtitle · v4  
*Grow.Trouble.HeatStress: the first time the sign can be seen on a plant.*

- The edges of the leaves are folding up. It's making little tacos.

**Trouble_SpiderMites** · a thought, shown as a subtitle · v4  
*Grow.Trouble.SpiderMites: the first time the sign can be seen on a plant.*

- There's webbing on the leaves. Something's been working in here, and it isn't me.

**Trouble_FungusGnats** · a thought, shown as a subtitle · v4  
*Grow.Trouble.FungusGnats: the first time the sign can be seen on a plant.*

- Tiny flies, all over the soil. They don't care about me at all. It's a relief and an insult.

**Trouble_PowderyMildew** · a thought, shown as a subtitle · v4  
*Grow.Trouble.PowderyMildew: the first time the sign can be seen on a plant.*

- White patches on the leaves, like somebody's been baking in here. Nobody has ever baked in here.

**Trouble_BudRot** · a thought, shown as a subtitle · v4  
*Grow.Trouble.BudRot: the first time the sign can be seen on a plant.*

- One of the buds is gray and soft in the middle. It smells like a basement.

**Trouble_RootRot** · a thought, shown as a subtitle · v4  
*Grow.Trouble.RootRot: the first time the sign can be seen on a plant.*

- It's drooping, and the soil's soaking wet. It isn't thirsty. It's the other thing.

**Journal_Hungry** · paper note · v4

- Bottom leaves falling off = hungry. Fed it. Forgot to feed me.

**Journal_FeedBurn** · paper note · v4

- Tips curling = too much plant food. It's not the lamp. Plain water until it forgives me.

**Journal_PhLockout** · paper note · v4

- New leaves twisted = test the water first. Surrounded by food and starving. I've been to weddings like that.

**Journal_HeatStress** · paper note · v4

- Taco leaves = too hot. Moved the lamp, moved some air. Now I want tacos.

**Journal_SpiderMites** · paper note · v4

- Webs under the leaves = mites. Washed it. Washed it again. Itched all night.

**Journal_FungusGnats** · paper note · v4

- Little flies = soil's too wet on top. It wasn't the trash. Apologized to the trash.

**Journal_PowderyMildew** · paper note · v4

- White patches = mildew. Cut those leaves off. Fan on. Did not sneeze.

**Journal_BudRot** · paper note · v4

- Gray fuzz = cut it out and don't look back. I looked back.

**Journal_RootRot** · paper note · v4

- Limp + wet pot = drowning roots. Stop watering. Hid the watering can from myself.

**Recovered** · a thought, shown as a subtitle · v4

- It's standing up again. I've never been so proud of something that can't clap.
- New leaves, and they look right. I didn't kill it. Somebody should make a card for that.
- It's better. I'm not going to say I saved its life. I'm just going to think it.

**JarOpened** · a thought, shown as a subtitle · v4

- It smells less like a lawn and more like a plan.
- Lid off, lid on. I have a routine now, and it's with glass.
- A minute of fresh air, every day. It's better looked after than I am.

**JarDamp** · a thought, shown as a subtitle · v4  
*Also the cut: a jar that went in wet, still soft after an airing.*

- The buds in here are still soft. They should be over that by now.

**Topped** · a thought, shown as a subtitle · v4

- I cut the top off a healthy plant. On purpose. With confidence.

**Trained** · a thought, shown as a subtitle · v4  
*Training: spreading the branches out so the light reaches all of them (#291).*

- I bent the branches down and tied them. Now they all think they're the tallest.

**Seeded** · looking at something · v4

- There are seeds in the buds. Free seeds. The most expensive free seeds I've ever had.

**Graded_Exotic** · a thought, shown as a subtitle · v4  
*The harvest's grade, the first time each one comes up.*

- Who grew this? I did. I checked.

**Graded_Loud** · a thought, shown as a subtitle · v4

- The jar's shut, and I can still tell what's in it.

**Graded_Good** · a thought, shown as a subtitle · v4

- It's good. Nobody's going to write a song about it, but somebody's going to pay for it.

**Graded_Mids** · a thought, shown as a subtitle · v4

- It's all right. That's the kindest thing I've got.

**Graded_Shake** · a thought, shown as a subtitle · v4

- It looks like something you'd sweep up. I did sweep some of it up.

**SkillUp_PostHarvest** · a thought, shown as a subtitle · v4  
*The skill went up a level.*

- My hands knew what that bag weighed before the scale did.
- I trimmed the whole thing and only looked at the clock twice.

**SkillUp_Horticulture** · a thought, shown as a subtitle · v4

- I looked at it and knew it was thirsty. Nobody told me. Well, it told me.
- I used to water it on a schedule. Now I water it when it asks.

**SkillUp_Engineering** · a thought, shown as a subtitle · v4  
*Lenny is a retired bus mechanic.*

- I put that up without losing a screw or blacking out the building.
- I fixed it instead of buying another one. Somewhere, a bus mechanic is proud.

**Journal_FirstPage** · paper note · v4  
*The first page (#293). The journal is in Ash's handwriting and writes a line when something is learned.*

- GROW JOURNAL. If found, this is about tomatoes.

**Journal_Strain_ShortNotice** · paper note · v4

- Northern Lights Auto. Small and quick. Flowers when it feels like it.

**Journal_Strain_QuietNeighbor** · paper note · v4

- Afghan Kush. Smells like a forest floor with pepper on it. Won't flower unless it gets a long, dark night, every night.

**Journal_Strain_QuietNeighborRegular** · paper note · v4

- Afghan Kush, regular. About half turn out male, and a male doesn't pay rent.

**Journal_Strain_RentParty** · paper note · v4

- Maui Wowie. Pineapple, all the way to the stairs. Takes its time, and wants its nights dark.

**Journal_Strain_Bagseed** · paper note · v4  
*Male plants make no buds (#292).*

- Bagseed. No two alike. About half turn out male. Check every one.

**Journal_Topped** · paper note · v4

- Cut the top off. It grew two. No hard feelings.

**Journal_Trained** · paper note · v4

- Tied the branches down flat. More light on more buds. It looks like it's surrendering.

**Journal_Male** · paper note · v4

- Little sacs and no hairs = male. Pull it before the pollen flies.

**Journal_Seeded** · paper note · v4

- Missed a male. Everything has seeds in it now.

**Journal_CloneCut** · paper note · v4

- Cut off a branch and stuck it in dirt. This is science.

**Journal_CloneRooted** · paper note · v4

- The cutting has roots. Same plant, same smell, one less packet to buy.

**Journal_HarvestEarly** · paper note · v4

- Cut it too soon. The hairs were still white. So was the rent notice.

**Journal_HarvestPeak** · paper note · v4

- Resin heads cloudy, the first few going amber. Cut it that day. Do exactly this again.

**Journal_HarvestLate** · paper note · v4

- Gave it one more day to get better. It got worse. There's a lesson there, and it isn't about plants.

**Journal_Dried** · paper note · v4

- Hung it slowly. Little stems snap. No lawn smell.

**Journal_Cured** · paper note · v4

- The jar was worth the wait. I'm as surprised as anybody.

**Journal_JarDamp** · paper note · v4

- Still soft after an airing = went in too damp. Got it out of there. Caught this one.

**Journal_BadBatch** · paper note · v4

- Mold in the jar, all of it. Next time, open the lid every day.

**Journal_Recovered** · paper note · v4

- It got better. Wrote down everything I did, in case it was me.

**Inspect_SeedPacket_QuietNeighbor** · looking at something · v4

- Afghan Kush. From the Hindu Kush. I had to look up where that is.

**Inspect_SeedPacket_QuietNeighborRegular** · looking at something · v4

- Afghan Kush, regular. Half are male. It doesn't say which half.

**Inspect_SeedPacket_RentParty** · looking at something · v4

- Maui Wowie. The closest I'm getting to a beach this year.

**Inspect_SeedPacket_Bagseed** · looking at something · v4

- Seeds from the bottom of somebody else's bag. No packet, no name, no promises.

**Inspect_Lamp_SP100** · looking at something · v4

- A new lamp. The old one's going to hear about this.

**Inspect_GrowTent_2x4** · looking at something · v4

- A tent, in an apartment, in a building. The plants are camping.

**Inspect_Lamp_SP200** · looking at something · v4

- It's the brightest thing in the building, me included.

**Inspect_Timer_Outlet** · looking at something · v4

- It turns the lamp off so I don't have to. It's the most reliable person I know.

**Inspect_Meter_ThermoHygro** · looking at something · v4

- Now I know exactly how uncomfortable the closet is.

**Inspect_Kit_pH** · looking at something · v4

- A few drops and it changes color. The color decides how my week goes.

**Inspect_Filter_Water** · looking at something · v4

- The plant gets filtered water. I drink from the tap.

**Inspect_Loupe_60x** · looking at something · v4

- Sixty times closer. Everything's frosty, and nothing in here is clean.

**Inspect_Scale_Jeweler** · looking at something · v4

- It reads to a hundredth of a gram. I could weigh a regret.

**Inspect_Weight_Calibration** · looking at something · v4

- Fifty grams, no matter who's asking. The most honest thing in this room.

**Inspect_DryingLine** · looking at something · v4

- A clothesline for plants. Everything goes up wet and comes down worth more.

**Inspect_Jars_Cure** · looking at something · v4

- Six glass jars. I wish the rest of the apartment shut this well.

**Inspect_Bags_Mylar_50** · looking at something · v4

- Thick, shiny bags. Nothing gets out of these, not even a rumor.

**Inspect_RollingPapers_50** · looking at something · v4

- Fifty papers. Each one is thinner than my lease, and easier to read.

**Inspect_Food_Plant** · looking at something · v4

- The plant gets three square meals from a bottle. I had crackers.

**Inspect_Spray_Leaf** · looking at something · v4

- It says to shake well and keep away from food. The plant and I are both nervous.

**Inspect_Traps_Sticky** · looking at something · v4

- Five yellow cards covered in glue. It's the first trap in this apartment I set on purpose.

**Inspect_Bugs_Helpful** · looking at something · v4

- I paid for bugs. In this building. Where bugs are free.

**Inspect_Fixer_Ph** · looking at something · v4

- It fixes the dirt, so the plant can eat the food, so I can eat the food.

**Inspect_Cleaner_Closet** · looking at something · v4

- Smells like lemons and denial. The closet has never been this clean, and neither have I.

**Shift** · a thought, shown as a subtitle · v5  
*Plays as the shift is skipped: one line, and it's four o'clock.*

- Six hours of telling people their fern is dead. One of them already knew. They just wanted somebody to say it.
- I moved every bag of soil from one side of the shop to the other. Denise says tomorrow I can move them back.
- A man asked which lamp is best for tomatoes, and then he winked. I told him the tomatoes would know.
- They gave me a paycheck, and it lists everything they took out of it. It's the most honest thing in my week.

**Meal** · a thought, shown as a subtitle · v5

- Noodles. Hot, salty, gone.
- I ate something warm, sitting down. Somebody call my mother.
- It's not green. The packet's green. That counts.

**Hungry** · a thought, shown as a subtitle · v5

- My stomach just made the noise Lenny's truck makes.
- There's a hot plate, a pan and me. One of us should do something.

**SmokeAlarm** · a thought, shown as a subtitle · v5

- That's the noodles. That's the noodles, and now everybody on this floor knows it.

**Street_Rain** · a thought, shown as a subtitle · v5

- Rain on the window. The whole street goes quiet, except for one bus and one puddle.

**Street_Storm** · a thought, shown as a subtitle · v5

- That was close. The lamp blinked. So did I.

**Street_Siren** · a thought, shown as a subtitle · v5  
*Sirens never track heat (docs/audio/README.md), so this one is never about the player.*

- A siren, a long way off, going somewhere else. I counted until it was gone.

**Street_Night** · a thought, shown as a subtitle · v5

- One lit window across the street. I wonder what they're up to. They're probably wondering too.

**Street_Bus** · a thought, shown as a subtitle · v5

- The number nine, eleven minutes late. You could set a clock by how wrong it is.

**Street_Morning** · a thought, shown as a subtitle · v5

- Somebody's walking a dog the size of a couch. Mr. Pruitt's wouldn't stand for it.

**Footsteps_Below** · a thought, shown as a subtitle · v5  
*Footsteps by floor (idea #283): the sound says where, and this only says it out loud the first time.*

- Somebody's on the stairs. A couple of floors down. Taking their time.

**Footsteps_ThisFloor** · a thought, shown as a subtitle · v5

- That's this floor. That's right outside. Keep walking. Please keep walking.

**Footsteps_Leaving** · a thought, shown as a subtitle · v5

- They're going back down. Okay. I can breathe like a normal person.

**Inspect_MirrorChanged** · looking at something · v5  
*After changing something about the character in the mirror (idea #282).*

- Better. Or different. The mirror isn't saying.

**Inspect_GhostDrawing** · looking at something · v5  
*The things people leave in the room, each fired as Room.Gift.&lt;name> by the scene that brings it.*

- A ghost in a closet, in green crayon. It's holding a lamp. He's not that far off.

**Inspect_VendingLabel** · looking at something · v5

- B4, off the old vending machine. It was always empty. It was always worth a try.

**Inspect_Wrench** · looking at something · v5  
*Lenny's (Lenny\_Wrench).*

- A half-inch wrench, worn smooth. It belongs to a man who'd sell it, so it lives here.

**Inspect_BusPhoto** · looking at something · v5

- Eleven people and a bus. One of them has a lot of hair and a wrench. He looks like nothing's ever gone wrong.

**Inspect_Folder** · looking at something · v5

- A folder marked 4B, with nothing in it. From Nadia, that's practically a hug.

**Inspect_IndexCard** · looking at something · v5

- Nadia's rules for coming here, crossed out one at a time. The last one says DON'T GET ATTACHED. That's her pen.

**Inspect_TobesClock** · looking at something · v5

- It's a clock. It has the right time. That's all I know about it.
- I turned it to face the wall. Now it's the wall's problem.

**Inspect_MitchCard** · looking at something · v5

- MITCH. WAREHOUSE MANAGER. No company. No address. The ink's so new it smudged.

**Inspect_Tin** · looking at something · v5

- Doreen's old mail tin. The lid shuts without a sound. She knew exactly what she was giving me.

**Inspect_Tomato** · looking at something · v5

- A real tomato plant. It's legal, it's in the window, and it's doing better than the other one.

**Inspect_NameTag** · looking at something · v5

- HELLO, MY NAME IS {PlayerName}. It's the first thing with my name on it that isn't a bill.

**Inspect_Fridge** · looking at something · v5

- Groceries. Look at me. I'm a household.

**Inspect_FridgeEmpty** · looking at something · v5

- A light, a shelf and half a lemon. I've never bought a lemon.

**Inspect_FrontDoor** · looking at something · v5

- One door, one chain, one peephole. It's doing the work of a whole lobby.

**Inspect_ChainLock** · looking at something · v5

- The chain gives me about four inches of the outside world. Most days that's plenty.

**Inspect_Sink** · looking at something · v5

- It squeaks, then it coughs, then it's water.

**Inspect_Outlet** · looking at something · v5

- One outlet, four plugs and a prayer.

**Inspect_SmokeAlarm** · looking at something · v5

- It blinks once a minute. It's the only thing in here that checks on me.

**Inspect_Table** · looking at something · v5

- It wobbles. There's a folded napkin under one leg that was here before me.

**Inspect_Ceiling** · looking at something · v5

- There's a water stain up there in the shape of the state I'm in.

**Inspect_Candle** · looking at something · v5

- Candles and a lighter. Plumber's idea of a power company.

**Inspect_Flashlight** · looking at something · v5

- It works if you hit it. That's true of most things in here.

**Inspect_PosterBand** · looking at something · v5  
*Posters and clutter (#28). Every band, place and slogan is invented.*

- THE LATE FEES. LIVE. ONE NIGHT ONLY. It was a Tuesday.

**Inspect_PosterTravel** · looking at something · v5

- VISIT CALDER. IT'S RIGHT THERE. You can see it from the window.

**Inspect_PosterCat** · looking at something · v5

- A cat on a branch, over the words YOU'VE GOT THIS. The cat doesn't look sure.

**Inspect_PosterBusMap** · looking at something · v5

- Every bus in Corvale on one map. Lenny could tell me which of these are lies.

**Inspect_Rug** · looking at something · v5  
*Fixing up the studio (#260).*

- A rug. The floor's softer, and I can't see the loose board anymore. Two birds.

**Inspect_Chair** · looking at something · v5

- Somewhere to sit that isn't the mattress. I've gone up in the world by about a foot and a half.

**Inspect_Shelf** · looking at something · v5

- It's level. I checked it with a marble, and then with a better marble.

**Inspect_StringLights** · looking at something · v5

- Little lights around the window. It looks like somebody lives here on purpose.

**Inspect_FreshPaint** · looking at something · v5

- Two coats. The stain's still under there. We both know it.

**Inspect_Mattress_Home** · looking at something · v5  
*Once Room.Feels.Home is set, this replaces the plain line.*

- My mattress. My stain. I've decided it looks like a rabbit.

**Inspect_Window_Home** · looking at something · v5

- Corvale. Four floors down, the bus is late. I'd miss this. That's new.

**Inspect_Mirror_Home** · looking at something · v5

- Oh, it's you. You live here.

**Inspect_Closet_Home** · looking at something · v5

- My closet. The old notice is still taped up in there. I leave it, so I remember to pay.

**Inspect_Radio_Home** · looking at something · v5

- Two stations. I've picked the calm one. I'm angry enough.

**Inspect_CashJar_Home** · looking at something · v5

- My jar. It still smells like pickles. By {RentDay}, so does the rent.

**Inspect_Calendar_Home** · looking at something · v5

- There's some of my handwriting on it now. The red circles look less lonely.

**Inspect_Clock_Home** · looking at something · v5

- Four minutes fast. I've stopped fixing it. I like being early somewhere.

**Inspect_HotPlate_Home** · looking at something · v5

- My kitchen. It's one burner and a lot of confidence.

**Inspect_Peephole_Home** · looking at something · v5

- My hallway. The light by 4C flickers. I'd notice if it stopped.

**Inspect_FrontDoor_Home** · looking at something · v5

- My door. I know every sound it makes, and most of the people who make them.

**Inspect_Closet_Leaving** · looking at something · v6  
*Lines that end in \_Leaving take over once the player says yes to moving up, until the keys go back. Each thing people left in the room has one, for going into a box.*

- An empty closet. It still smells like a secret.

**Inspect_Mattress_Leaving** · looking at something · v6

- The mattress stays. We had an understanding.

**Inspect_Window_Leaving** · looking at something · v6

- Calder's over there. I've been looking at it for free.

**Inspect_Mirror_Leaving** · looking at something · v6

- Well. That's who lived here.

**Inspect_CashJar_Leaving** · looking at something · v6

- The jar rides with me. I'm not putting it in a box marked JAR.

**Inspect_EvictionNotice_Leaving** · looking at something · v6

- TELL PLUMBER, crossed out. I'm leaving it up. Somebody ought to read it.

**Inspect_Clock_Leaving** · looking at something · v6

- Four minutes fast. I've been early to everything in here except the rent.

**Inspect_Calendar_Leaving** · looking at something · v6

- The next red circle isn't mine.

**Inspect_Radio_Leaving** · looking at something · v6

- I'm leaving it on the calm station, for whoever's next.

**Inspect_HotPlate_Leaving** · looking at something · v6

- It stays. It was always the hot plate's apartment.

**Inspect_Peephole_Leaving** · looking at something · v6

- One last look. An empty hallway. My favorite kind.

**Inspect_Floorboard_Leaving** · looking at something · v6

- It still creaks differently from the others. I'm not telling anybody.

**Inspect_FrontDoor_Leaving** · looking at something · v6

- One door, one chain, one peephole. It held.

**Inspect_Fridge_Leaving** · looking at something · v6

- All that's left is half a lemon. I'm not packing it. I'm not throwing it out, either.

**Inspect_SmokeAlarm_Leaving** · looking at something · v6

- It blinked. I'm choosing to call that a goodbye.

**Inspect_Lamp_Leaving** · looking at something · v6

- The lamp goes in the box last, so it comes out first.

**Inspect_WateringCan_Leaving** · looking at something · v6

- Still the most legal thing I own.

**Inspect_Scale_Leaving** · looking at something · v6

- It says POCKET SCALE on the side. Today it's finally going in a pocket.

**Inspect_GhostDrawing_Leaving** · looking at something · v6

- The ghost comes down last. It was here first.

**Inspect_VendingLabel_Leaving** · looking at something · v6

- B4. It's going on something in the new kitchen. Always empty, always worth a try.

**Inspect_Wrench_Leaving** · looking at something · v6

- The wrench is in my coat. It doesn't need anything. I told it where we're going.

**Inspect_BusPhoto_Leaving** · looking at something · v6

- Eleven people and a bus, wrapped in my good shirt.

**Inspect_Folder_Leaving** · looking at something · v6

- Still empty. I packed it flat, so it stays that way.

**Inspect_IndexCard_Leaving** · looking at something · v6

- DON'T GET ATTACHED. It's in my wallet.

**Inspect_TobesClock_Leaving** · looking at something · v6

- The clock's staying. It's seen enough.

**Inspect_MitchCard_Leaving** · looking at something · v6

- Mitch's card. I thought about packing it. Then I thought about why.

**Inspect_Tin_Leaving** · looking at something · v6

- Doreen's tin. The lid still shuts without a sound. I marked the box KITCHEN.

**Inspect_Tomato_Leaving** · looking at something · v6

- The tomato's riding up front.

**Inspect_NameTag_Leaving** · looking at something · v6

- HELLO, MY NAME IS {PlayerName}. It's stuck on the first box, so they know whose it is.

**StickyNote** · paper note · v5  
*Sticky notes in Ash's handwriting (#285), for the wall by the door.*

- CLOSET. FAN. CHAIN. THEN THE DOOR.
- WATER THE PLANT. THEN YOURSELF.
- {RentDay} IS RENT. {RentDay} IS ALWAYS RENT.
- CALL MOM
- CALL MOM (SERIOUSLY)
- THEY'RE TOMATOES. THEY HAVE ALWAYS BEEN TOMATOES.

**LookSmall** · looking at something · v4  
*Grow cycle: Bud cut early*

- Small, a thin bit of frost. It looks like a first draft.

**LookAmber** · looking at something · v4  
*Grow cycle: Bud cut late*

- The frost has gone amber, and the green's turning brown. It looks tired.

**LookLoose** · looking at something · v4  
*Grow cycle: Loose bud*

- Loose and pale. You can see daylight through parts of it.

**LookBurnt** · looking at something · v4  
*Grow cycle: Burnt tips*

- Brown tips, crisp as the bottom of a fry basket.

**LookLeafy** · looking at something · v4  
*Grow cycle: Rough trim*

- More leaf than bud. I trimmed this like I was late for something.

**LookGreenSmell** · looking at something · v4  
*Grow cycle: Green smell*

- Dry on the outside. Smells like a mowed lawn.

**LookCrumbly** · looking at something · v4  
*Grow cycle: Over-dried*

- It crumbles to bits. The smell's mostly a rumor.

**LookMoldy** · looking at something · v4  
*Grow cycle: Mold*

- Gray fuzz in the middle. Smells like a towel left in a gym bag.

**LookSeeds** · looking at something · v4  
*Grow cycle: Seeded bud*

- A few hard little seeds tucked inside. Surprise.

**LookGood** · looking at something · v4  
*Grow cycle: Good bud*

- Tight, frosty, smells loud. Huh. I made that.

**StemBends** · looking at something · v4  
*Grow cycle: Stem on the line, wet*

- The stem just bends. Very flexible. Good for it.

**StemSnaps** · looking at something · v4  
*Grow cycle: Stem on the line, dry*

- Snap. A clean little crack.

**JarSoft** · looking at something · v4  
*Grow cycle: Sweating in the jar*

- The buds were crisp going in. Now they're soft again.

**JarSharpSmell** · looking at something · v4  
*Grow cycle: Sharp smell, jarred too damp. Not mold yet*

- Sharp. It smells like somebody cleaned a window in there.

**JarCrisp** · looking at something · v4  
*Grow cycle: Crisp in the jar*

- They rattle. Dry as crackers.

**JarGreenSmell** · looking at something · v4  
*Grow cycle: Green smell in the jar*

- Smells like grass clippings with a lid on.

**JarGoodSmell** · looking at something · v4  
*Grow cycle: Good smell*

- Opened it and the smell filled the room. The whole room. Hello, neighbors.

**JarMoldy** · looking at something · v4  
*Grow cycle: Mold in the jar*

- Gray fuzz in the jar, and it smells like a flooded basement.

**LoupeClear** · looking at something · v4  
*Grow cycle: Loupe: clear heads*

- Tiny beads on stalks, clear as water. Like very small glass.

**LoupeCloudy** · looking at something · v4  
*Grow cycle: Loupe: cloudy heads*

- The beads have gone milky. A whole tiny frosted field.

**LoupeSomeAmber** · looking at something · v4  
*Grow cycle: Loupe: some amber*

- Mostly milky, with a few gone the color of honey.

**LoupeAmber** · looking at something · v4  
*Grow cycle: Loupe: mostly amber*

- Amber nearly everywhere. A tiny city with all its porch lights on.

**HairsWhite** · looking at something · v4  
*Grow cycle: Hairs white*

- White hairs sticking straight out. It looks surprised.

**HairsTurned** · looking at something · v4  
*Grow cycle: Hairs turned*

- Most of the hairs are orange now and curled in.

**DialLong** · looking at something · v4  
*Grow cycle: Timer at 18*

- The dial says eighteen hours of light. The plant has a longer day than me.

**DialShort** · looking at something · v4  
*Grow cycle: Timer at 12*

- The dial says twelve hours. Half day, half night. Fair.

**NightBroken** · looking at something · v4  
*Grow cycle: Light in the plant's night*

- The room light's spilling into the closet. It's supposed to be night in there.

**MaleSeen** · looking at something · v4  
*Grow cycle: Pollen sacs seen*

- Little round balls in among the buds. Those weren't there before.

**MalePicked** · looking at something · v4  
*Grow cycle: Sac picked off*

- Pinched one off. It's tiny. Weird thing to feel this nervous about.

**BagDamp** · a thought, shown as a subtitle · v4  
*Grow cycle: Refusing to bag damp bud*

- Still damp. Bag it now and it turns into a science project.

**BagMoldy** · a thought, shown as a subtitle · v4  
*Grow cycle: Refusing to bag moldy bud*

- It's moldy. I'm not selling anybody that. Not even on rent week.

**JarNotAired** · on-screen prompt · v4  
*Grow cycle: A jar not yet aired*

- There's a jar I haven't opened since I filled it. It's been in there with itself.

**LookAiry** · looking at something · v4  
*Grow cycle: Bud from broken nights*

- Airy, with little leaves growing right up through it. It changed its mind halfway.

**JarLeftOpen** · on-screen prompt · v4  
*Grow cycle: The mattress's second line, beside JarNotAired*

- One of the jars is standing open. Very relaxed, for a jar.

**Label_Cut** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Cut: day {OnDay}, {Time}

**Label_LoupeClear** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Loupe: mostly clear

**Label_LoupeCloudy** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Loupe: mostly cloudy

**Label_LoupeSomeAmber** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Loupe: cloudy, some amber

**Label_LoupeAmber** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Loupe: mostly amber

**Label_LoupeNotChecked** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Loupe: not checked

**Label_HungLine** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Hung: on the line, {HungFor}

**Label_HungRail** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Hung: on the rail by the lamp, {HungFor}

**Label_StemsSnapped** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Stems: snapped

**Label_StemsBent** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Stems: still bent

**Label_StemsNotChecked** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Stems: not checked

**Label_Glass** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- In glass: {InGlass}

**Label_Aired** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Aired: {TimesAired}

**Label_NotAired** · paper note · v4  
*Grow cycle: A jar's label, in Ash's hand: what was done and what was seen, never how it turned out*

- Aired: not yet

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
- Make two sales to the same person
- Get paid back what you're owed
- Get a regular to bring a friend

**GoalDebt** · goal list · v4

- Pay Plumber {Debt} by day {DebtDueDay}

**GoalMoveUp** · goal list · v6  
*Joins the list when the first rent is paid (MoveUp\_HintPlumber, or MoveUp\_HintPruitt in the short ending).*

- Have {MovingUpSavings} left after day {LastDay}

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

**GaveAway_FoilWindowHour** · end card · v5

- The foil. It kept the light in and told the whole street there was light to keep in.

**GaveAway_CustomerSick** · end card · v3

- A bad batch. Somebody took it home, got sick, and had to tell a stranger with a clipboard where it came from.

**Summary_FirstDay** · end-of-day summary · v1

- Day one. You own a plant, a lamp and a small amount of hope.

**Summary_GoodDay** · end-of-day summary · v1

- Good day. The cash jar is heavier and the hallway is quieter than you deserve.
- Money in. Nothing went wrong. Enjoy it while it lasts.

**Summary_MixedDay** · end-of-day summary · v1  
*Bags sold on a day that lost a customer.*

- Money in. Somebody also left with none of your product. Call it a draw.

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
*The night before rent day with less in the jar than the rent.*

- Rent is due tomorrow. The cash jar knows. The cash jar is worried.

**Summary_RentTomorrowCovered** · end-of-day summary · v1  
*The same night with the whole rent in the jar.*

- Rent is due tomorrow. The cash jar knows. The cash jar has it covered.

**Summary_RentPaid** · end-of-day summary · v1

- Rent paid. One more week at the Halcyon. Congratulations?

**Summary_SavingsOnTrack** · end-of-day summary · v6  
*The night before the last day (DemoLengthDays) in place of RentTomorrowCovered, when the jar holds the rent and MovingUpSavingsUSD too, and nothing is owed.*

- One day left. The jar has tomorrow's rent and a way out in it. Try not to look pleased.

**Summary_SavingsShort** · end-of-day summary · v6  
*The same night with the rent covered and not enough on top. With less than the rent, RentTomorrow still wins.*

- One day left. The jar can keep you here. It can't get you out of here yet.

**Summary_LastDay** · end-of-day summary · v6  
*The last night, in place of RentPaid. The ending comes the next morning.*

- Rent paid, and that was day {LastDay}. In the morning, somebody will want to know what's next.

**Summary_RentLate** · end-of-day summary · v2

- You're behind on rent. Mr. Pruitt owns tape.

**Summary_PlantDied** · end-of-day summary · v1

- The plant died. You had one job, and it was mostly watering.

**Summary_NothingPlanted** · end-of-day summary · v1  
*The plant line of the day summary, beside the money line. Shown on day one when nothing is planted. See docs/demo/first-ten-minutes.md.*

- Day one. You own a lamp, a pot and a packet of seeds that are still seeds.
- Another day, and the seeds are still in the packet. The rent isn't waiting for them.

**Summary_Thirsty** · end-of-day summary · v1  
*At bedtime the pot is drier than its comfort band (WaterComfortMin in DT\_PlantRules).*

- The soil's gone pale and the leaves are hanging. Somebody's thirsty.

**Summary_Soggy** · end-of-day summary · v1  
*More water on a pot that was still soaked: the roots were wetter than the comfort band (WaterComfortMax in DT\_PlantRules) in the morning, the plant was watered again that day, and at bedtime the pot and the roots are still wetter than that. One full pour never gets this line.*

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

**Summary_PlantPastBest** · end-of-day summary · v1  
*The plant is overripe.*

- The plant is past its best and getting further past it. Cut it now.

**Summary_PassedOut** · end-of-day summary · v1  
*The day ended at PassOutHour because nobody went to bed.*

- You fell asleep on the floor. The mattress was right there.

**Goal** · goal list · v4

- Make the next harvest better than the last
- Cure a whole jar without spoiling it
- Grow a second strain

**Goal** · goal list · v5

- Hang something on the wall
- Cook a meal without telling the whole floor
- Pick up when Mom calls

**Calendar_Rent** · on-screen prompt · v3  
*The calendar (#303): one short line per marked day. Rent day comes from DT\_Bills, harvest day from the plant, paydays from DT\_Customers, visits from accepted orders.*

- Rent. {Rent}.

**Calendar_Harvest** · on-screen prompt · v3

- The plant should be ready

**Calendar_PayDay** · on-screen prompt · v3

- {Customer} gets paid

**Calendar_Visit** · on-screen prompt · v3

- {Customer}, {WindowStart} to {WindowEnd}

**Calendar_Inspection** · on-screen prompt · v3

- Inspection. Be boring.

**Calendar_Empty** · on-screen prompt · v3

- Nothing due. It won't last.

**Summary_BadBatchSold** · end-of-day summary · v3  
*A bad batch reached a customer today (#133).*

- Somebody got sick today. The money still counted.

**Summary_BadBatchThrown** · end-of-day summary · v3  
*The batch went in the bin today.*

- You threw a harvest away. Nobody will ever thank you for it.

**Summary_RegularLost** · end-of-day summary · v3  
*Someone's trust fell so low that they said goodbye today.*

- A regular stopped texting. The phone's quieter. So is the jar.

**Summary_CreditGiven** · end-of-day summary · v3  
*A bag went on the book today.*

- One bag went out for a promise. Promises don't pay {RentDay}.

**Summary_CreditRepaid** · end-of-day summary · v3  
*A debt came back today.*

- Somebody paid you back. Mark the date.

**Summary_Trouble_Hungry** · end-of-day summary · v4

- The lowest leaves are fading to yellow. Somebody skipped its dinner.

**Summary_Trouble_FeedBurn** · end-of-day summary · v4  
*Brown tips can be the bottle or the lamp, so it doesn't say which.*

- The leaf tips have gone brown and crisp. That's too much of something.

**Summary_Trouble_PhLockout** · end-of-day summary · v4

- The new leaves are twisted. There's plenty of food in that pot, and the plant can't reach any of it.

**Summary_Trouble_HeatStress** · end-of-day summary · v4

- The leaves folded up like tacos. It's too hot in there for anybody.

**Summary_Trouble_SpiderMites** · end-of-day summary · v4

- Something small has moved in on the plant. It came quickly, and it brought family.

**Summary_Trouble_FungusGnats** · end-of-day summary · v4

- There are tiny flies over the pot. They came for the wet soil and stayed for the company.

**Summary_Trouble_PowderyMildew** · end-of-day summary · v4

- There's white powder on the leaves. It isn't flour, and it isn't finished.

**Summary_Trouble_BudRot** · end-of-day summary · v4

- One bud has gone gray and soft. The ones touching it are fine. So far.

**Summary_Trouble_RootRot** · end-of-day summary · v4

- The plant's gone limp in a wet pot. Down where nobody looks, the roots are giving up.

**Summary_Recovered** · end-of-day summary · v4

- The plant got better. You did that. Nobody else was even looking.

**Summary_JarDamp** · end-of-day summary · v4  
*On the cut: a jar that went in wet, still soft at bedtime after an airing. Not the usual sweat, which one airing settles.*

- One jar was filled too damp, and the buds are still soft. Shut in there, they'll start to smell wrong.

**Summary_Drying** · end-of-day summary · v4

- The harvest is hanging up. It's worth less today than it will be. Try not to stare at it.

**Summary_Cured** · end-of-day summary · v4

- The jars are ready. Some time in the dark, doing nothing, and they came out better. Some of us could learn from that.

**Summary_HarvestEarly** · end-of-day summary · v4

- You cut it early. It'll sell. It won't be anybody's favorite.

**Summary_HarvestPeak** · end-of-day summary · v4

- You cut it on the right day. The plant did the hard part. You were watching.

**Summary_HarvestLate** · end-of-day summary · v4

- You waited too long to cut it. It's sleepy now, and soon your customers will be too.

**Summary_BetterHarvest** · end-of-day summary · v4

- This harvest beat the last one. Write down what you did, before you decide it was luck.

**Summary_WorseHarvest** · end-of-day summary · v4

- The last harvest was better. Somewhere in that journal is the reason.

**Summary_MaleSeen** · end-of-day summary · v4

- One of the plants is male. He won't earn you a cent, and he'll cost you the others.

**Summary_Seeded** · end-of-day summary · v4

- There are seeds in the buds. Somebody met somebody.

**Summary_CloneRooted** · end-of-day summary · v4

- The cutting took. You own two of the same plant and one less reason to call Plumber.

**Summary_DeliverySeesGrow** · end-of-day summary · v4

- A man saw your closet for nine seconds. He'll describe it as a minute.

**Summary_Shift** · end-of-day summary · v5

- Six hours at the garden store. It's the only money in the jar with a receipt.

**Summary_ShiftMissed** · end-of-day summary · v5

- You had a shift today. The ferns had to hear it from Denise.

**Summary_SmokeAlarm** · end-of-day summary · v5

- You burned dinner. The whole floor came out to look at your door. Dinner was not the problem.

**Summary_Outage** · end-of-day summary · v5

- The power went out. For one evening, the whole building used exactly as much as you should.

**Summary_CookedMeal** · end-of-day summary · v5

- You cooked something and ate it. Mom would like this in writing.

**Summary_Gift** · end-of-day summary · v5

- Somebody left something in 4B that they didn't have to.

**Summary_MomMissed** · end-of-day summary · v5

- Mom called. It rang six times.

**WhoYouAre** · on-screen prompt · v5  
*The top of the card where a player makes their character. In solo and co-op each player gets their own.*

- Who's moving into 4B?

**WhoYouAreLater** · on-screen prompt · v5

- You can change any of this later, in the mirror.

**PlayerNameRefused** · on-screen prompt · v5  
*The name is empty, too long or blocked.*

- That won't fit on the mailbox. Try another.

**HarvestMade** · end-of-day summary · v4  
*Grow cycle: Harvest total*

- {HarvestGrams} g off that plant, {PerGram} a gram.

**HeardLeafy** · end-of-day summary · v4  
*Grow cycle: Rough trim remark heard most*

- Heard: leafy.

**HeardLoose** · end-of-day summary · v4  
*Grow cycle: Loose bud remark heard most*

- Heard: loose.

**HeardBurnt** · end-of-day summary · v4  
*Grow cycle: Burnt tips remark heard most*

- Heard: burnt tips.

**HeardNoSmell** · end-of-day summary · v4  
*Grow cycle: Faint smell remark heard most*

- Heard: not much smell.

**HeardSeeds** · end-of-day summary · v4  
*Grow cycle: Seeded remark heard most*

- Heard: seeds.

**HeardWeak** · end-of-day summary · v4  
*Grow cycle: Weak remark heard most*

- Heard: weak.

**HeardSleepy** · end-of-day summary · v4  
*Grow cycle: Heavy remark heard most*

- Heard: sleepy.

**HeardHarsh** · end-of-day summary · v4  
*Grow cycle: Harsh remark heard most*

- Heard: harsh.

**HeardSmooth** · end-of-day summary · v4  
*Grow cycle: Smooth remark heard most*

- Heard: smooth.

**HeardGreat** · end-of-day summary · v4  
*Grow cycle: Great remark heard most*

- Heard: really good.

**RunEndGood** · end-of-day summary · v4  
*Grow cycle: Run done, good bud*

- Two weeks. Both rents paid. People liked what you grew.

**RunEndRough** · end-of-day summary · v4  
*Grow cycle: Run done, rough bud*

- Two weeks. Both rents paid. The bud was rough, and people said so.

**RunEndStillHere** · end-of-day summary · v4  
*Grow cycle: Run done, unsold harvest*

- Two weeks. Part of a harvest is still in the room, unsold.

**Packet_ShortNotice** · paper note · v4  
*Grow cycle: The back of the quick packet. {StrainName} is on the front*

- Quick and small. Flowers when it's old enough, whatever the nights are like. No timer needed. It likes long days under the lamp.

**Packet_RentParty** · paper note · v4  
*Grow cycle: The back of the slow packet. {StrainName} is on the front*

- Slow and heavy. No flowers until the timer gives it long nights: 12 hours of dark, every night, without a break. Grows taller than the quick one, so mind the lamp.

**Label_Food_Plant** · paper note · v4  
*Grow cycle: The bottle's label*

- Plant food. One capful in the can, then water as usual. Fresh soil feeds a young plant by itself.

**Card_Loupe_60x** · paper note · v4  
*Grow cycle: The card in the loupe's case, in view beside the resin heads*

- When to cut: look at the tiny heads on the stalks, not the hairs. Clear: usually too soon. Cloudy: usually at its strongest. Amber: usually more weight, less strength and sleepier.

**Summary_PlantPastBest** · end-of-day summary · v4  
*Grow cycle: A plant a full day past its best. On the cut it takes the place of Summary\_PlantReady*

- The plant's best day has come and gone. The plant is still in the pot.

**Summary_WaitingForNight** · end-of-day summary · v4  
*Grow cycle: From the second night a slow plant old enough to flower has had no long night*

- Big, green, and not one flower. It's waiting for longer nights.

**Summary_NightBroken** · end-of-day summary · v4  
*Grow cycle: The night was judged broken, and the meter is short of full*

- Light got into the plant's night. It lets that go once.

**Summary_NightBrokenAgain** · end-of-day summary · v4  
*Grow cycle: The meter is full: a second broken night costs weight*

- Light got into the plant's night again. This one comes out of the buds.

**HeardJarDamp** · end-of-day summary · v4  
*Grow cycle: Jarred damp remark heard most*

- Heard: smells sharp.

**HeardOverfed** · end-of-day summary · v4  
*Grow cycle: Overfed remark heard most*

- Heard: tastes of chemicals.

**HeardAiry** · end-of-day summary · v4  
*Grow cycle: Airy bud remark heard most*

- Heard: airy.

**HeardUncured** · end-of-day summary · v4  
*Grow cycle: Uncured remark heard most*

- Heard: a little scratchy.

**HeardUsual** · end-of-day summary · v4  
*Grow cycle: The usual remark heard most*

- Heard: the usual.

**Back_Clock** · on-screen prompt · v4  
*Grow cycle: The card on coming back. Its first line, under the day and the hour*

- The clock stopped when you left.

**Back_Pot** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- In the pot since day {OnDay}, {Time}: {StrainName}.

**Back_Line** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- On the line since day {OnDay}, {Time}: {WhichBud}.

**Back_Rail** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- On the rail by the lamp since day {OnDay}, {Time}: {WhichBud}.

**Back_Tray** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- On the tray since day {OnDay}, {Time}: {WhichBud}.

**Back_JarShut** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- In a jar since day {OnDay}, {Time}: {WhichBud}, lid on.

**Back_JarOpen** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- In a jar since day {OnDay}, {Time}: {WhichBud}, lid off.

**Back_Bagged** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- Bagged since day {OnDay}, {Time}: {WhichBud}.

**Back_Handle** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- On your door handle since day {OnDay}, {Time}: something from Plumber.

**Back_LampOff** · on-screen prompt · v4  
*Grow cycle: The card on coming back. One line for each place that holds something*

- The lamp is off on its timer.

**Back_SignLine** · on-screen prompt · v4  
*Grow cycle: The card on coming back. After a real day or more, under a line about the line or the rail*

- Dry stems snap.

**Back_SignJar** · on-screen prompt · v4  
*Grow cycle: The card on coming back. After a real day or more, under a line about a jar*

- Soft buds want air.

**Back_New** · on-screen prompt · v4  
*Grow cycle: The card on coming back. After an update that added a slice: the heading over the objects below*

- New in the room

**Back_New_Line_Dry** · on-screen prompt · v4  
*Grow cycle: The card on coming back. New in the room, once. The place is a guess until it's built*

- A drying line, strung across the room.

**Back_New_Jars_Cure** · on-screen prompt · v4  
*Grow cycle: The card on coming back. New in the room, once. The place is a guess until it's built*

- Empty glass jars, on the shelf.

**Back_New_Loupe_60x** · on-screen prompt · v4  
*Grow cycle: The card on coming back. New in the room, once. The place is a guess until it's built*

- A jeweler's loupe in its case, on the table.

**Back_New_Food_Plant** · on-screen prompt · v4  
*Grow cycle: The card on coming back. New in the room, once. The place is a guess until it's built*

- A bottle of plant food, on the shelf.

### Opal

**FirstOrder** · phone text · v6

- It's Opal, hon. I bake the rolls Kai runs about with. He says you're up when I am. {Amount} at {Time}?

**Order** · phone text · v6

- Good morning, hon. {Amount} at {Time}, and I'll be gone before your toast pops.
- Alarm's just gone and the whole street's frying onions. {Amount} at {Time}, when you've a minute.
- Ray left the kettle filled for me. So I'm up, I'm nice, and I'd like {Amount} at {Time}.
- {Amount} at {Time}. I'm bringing the ends off the rye. Don't argue, they don't sell.
- Put me down for {Amount} at {Time}, hon. There's dough on the phone so that's all you get.
- {Amount}, {Time}. I'm doing my hairnet, so talk among yourselves.

**OrderWindow** · phone text · v6

- {Amount}, hon. Any time {WindowStart} to {WindowEnd}. After that I've got dough up, and it won't wait.

**Declined** · phone text · v6

- That's all right, hon. You keep your door shut when you need to. Eat first, though.
- No? Well. I'll have the curtains and the ceiling, then. We've met.
- Not to worry. I'll go in early. The ovens are always pleased to see me.
- All right. Don't you go fretting that you've let me down. Have you had a vegetable?

**OfferTakes** · phone text · v6

- That'll do me, hon. Some beats an empty pocket. Same time. Put proper socks on, that floor's cold.
- Bless you for saying first. I'll take it, hon. Now drink a glass of water while I've got your attention.
- Go on then, hon. A small loaf still gets sliced. I'll be up when I said. Had your lunch?

**OfferWaits** · phone text · v6

- I'll wait for the full one, hon. Good things want proving. You go and put your feet up.
- No, hang on to it, hon. I'll have the whole one another day. Nobody's cross. Boil yourself a potato.
- Leave it for today, hon. I'll come when you've got the lot. Don't pull that face. Yes, I can hear it.

**DoorHello** · at the door · v6

- Opal. That was my elbow. Hands are full, so don't make it do that twice.
- Good morning, hon. Yes, I know. From my end I've only just done my teeth.
- It's me, hon. Four flights. I've had sacks of flour complain less than these knees.
- Opal. Your whole stair smells of supper. And here's me wanting an egg.
- It's Opal. Is that toast I smell? Is toast all I smell? We'll talk.

**Haggle** · at the door · v6

- {OfferPrice}, hon. I lifted flour sacks for that money, and I remember every one.
- Let's say {OfferPrice} and a bag of yesterday's buns. They're good buns. I made them.
- Oh, listen. {OfferPrice}. I've got lane fees and a husband who eats.

**MetInMiddle** · at the door · v6

- {MiddlePrice}. There, we both gave a little. Now wash your hands, that's money.

**HeldPays** · at the door · v6

- All right, all right, full price. I like somebody who knows what their own bread costs.

**HeldLeaves** · at the door · v6

- No, I'll leave it, hon. I'm not cross. Here. It's onion. Go on, take it.

**TooExpensive** · at the door · v6

- {Price}? Oh, hon. That's a lot of four in the morning. Not this time.

**Thanks** · at the door · v6

- Thank you, hon. Now eat something that didn't come out of a toaster.
- That sits nice. Go on, shut the door, you're letting all your warm out.
- Lovely. That goes in my jacket till the street's off to work and I pull the curtains.
- Thank you. You tie a neat bag. I've watched grown bakers fail to close a sack.
- There. Done before the stair light clicked off. You have a good whatever this is for you.

**LightBag** · at the door · v6

- Hang on. My hand says you're a bit short, hon. My hand's been working longer than you have.
- I weigh dough all night without looking. That's short, hon. Have another go.
- Bounce it. Bounce it again. No, there's a pinch gone. Look down by your foot.

**LightBagHome** · phone text · v6

- Hon, I bounced it again at the kitchen table in case it was the stairs. It wasn't the stairs.
- That bag's light. My palm's not angry, it's just sure. Were you counting on an empty stomach?

**HeavyBag** · phone text · v6

- That sat heavy in my hand, hon. You've gone over. Was that kindness, or are you half asleep?
- You gave me more than I paid for. I felt it on the second landing. There's a rye coming your way.

**NoAnswer** · phone text · v6

- My elbow's been on your door a while, hon. Are you asleep? At this hour? Well, good for you.
- I knocked, hon. Nothing. There's a roll in a paper bag on your knob. That isn't payment.
- No answer. I've got a shift and you've got a chain on. Tell me you're all right in there.

**Waiting** · phone text · v6

- I'm on your landing with my hands full, hon. I'm not rushing you. The dough is.

**GaveUp** · phone text · v6

- I've gone, hon. Dough doesn't wait and it doesn't forgive. Send me a word so I know.

**Tip** · at the door · v6

- Keep the change. It's for something with an egg in it. I will be asking.
- Keep that. Call it night rate. You're up all hours and I don't see anybody else paying it.

**BadBatch** · phone text · v6

- That last bag was bad, hon. I was sick off it. I wouldn't sell a single roll out of that tray.

**StopsTexting** · phone text · v6

- I'm going to stop coming up, hon. No fuss. Have a proper supper now and then, for me.

**WhileOut** · phone text · v6

- Ray left a note on the bread bin. It just says "eggs." I've read it four times, hon.
- Bowled a hundred and ninety at ten in the morning, hon. Ray was at work. So I'm telling you.

**Thanks_Again** · at the door · v6

- You know you've never once made me knock twice? I notice that. My elbow notices.

**Push_ShortOnCash** · at the door · v6

- I'm short till payday, hon. {OfferPrice}, and you get the cinnamon one I was saving for me.

**Push_Regular** · at the door · v6

- My knees know every one of your stairs by now. Say {OfferPrice}, for the knees.

**Push_LooksSmall** · at the door · v6

- That's the lot? It's the little roll from the corner of the tray. {OfferPrice}.

**Push_LastWasLight** · at the door · v6

- Last one was light and I never said boo. This is me saying boo. {OfferPrice}.

**Push_NotAsGood** · at the door · v6

- Last one you could smell through your pocket. This one's being shy. {OfferPrice}, hon.

**Push_RoundBills** · at the door · v6

- The machine by the depot only hands out big flat ones. Call it {OfferPrice} and we'll skip the coins.

**ThinBag** · at the door · v6

- There's more air in that than in my baguettes. {OfferPrice} for what's actually in there.

**NoExtra** · at the door · v6

- No, hon. I buy what sees me through to next time and not a crumb over.

**GotDiscount** · at the door · v6

- Oh, you soft thing. Thank you. Don't do that for just anybody, they'll eat you alive.

**Push_ShortOnCashText** · phone text · v6

- Hon, I've turned my purse out twice. Could you do {OfferPrice}? You're getting a loaf either way.

**Push_RegularText** · phone text · v6

- Look how far up our messages go. That's a lot of suppers. Would you do {OfferPrice} for me?

**Push_LastWasLightText** · phone text · v6

- See you then. And hon, that last one was a pinch short, so I make it {OfferPrice} today.

**PushMetInMiddle** · phone text · v6

- {MiddlePrice}, then. Look at us, sorting it out like two people who've had a proper meal.

**PushHeldPays** · phone text · v6

- All right, what you said. Had to try. I'd have thought less of myself.

**PushHeldLeaves** · phone text · v6

- I'll skip this one, then. No harm done. Don't you sit there chewing on it. Chew food.

**LowQuality** · phone text · v6

- This one's a bit day-old, hon. It'll do. We both know you've got better in you.

**OrderAfterLightBag** · phone text · v6

- {Amount} at {Time}, and a whole one, hon. I'll be bouncing it right there on your mat.

**OrderAfterLate** · phone text · v6

- {Amount} at {Time}. Listen out for my elbow, hon. Last time the rolls went cold on me.

**OrderAfterGoodBag** · phone text · v6

- {Amount} at {Time}. Same as that last one, please. It sat in my hand like a warm egg.

**OrderAfterPriceRise** · phone text · v6

- {Amount} at {Time}. I saw your price. Flour's gone up too, so I'll only look at you a bit.

**DoorAfterLightBag** · at the door · v6

- Opal. Pass it here slow, hon. My palm has a question left over from last time.

**DoorAfterLate** · at the door · v6

- It's me. I've brought my crossword, in case we're doing it like last time.

**DoorAfterGoodBag** · at the door · v6

- It's Opal. That last bag was lovely, so you're getting the end roll with all the cheese on.

**Order_Wary** · phone text · v6

- {Amount} at {Time}. I'll be counting my change, and you won't take it personal.

**Order_Loyal** · phone text · v6

- {Amount} at {Time}, hon. I've got ten minutes spare and I'd just as soon spend them on your landing.

**DoorHello_Wary** · at the door · v6

- It's Opal. Leave the chain on, that's fine. I can do all my looking from here.

**DoorHello_Loyal** · at the door · v6

- It's me. Stick your hand out. There. Poppy seed, still warm. Now we can do business.

**Thanks_Wary** · at the door · v6

- Thank you. I've bounced it once. I'll see how it bounces at home.

**Thanks_Loyal** · at the door · v6

- Thank you, hon. You make a thing with your hands and you don't hurry it. I see that.

**LightBag_Wary** · at the door · v6

- No. That's short, and my hand knows it's short. Don't you go telling me about your scale.

**LightBag_Loyal** · at the door · v6

- Hon, this is light, and that's not like you. When did you last sit down to a meal?

**HeavyBag_Wary** · phone text · v6

- That came out heavy. If it's meant as sorry, I'll take it. You could've just said.

**OrderAfterLightBag_Wary** · phone text · v6

- {Amount} at {Time}. Fill it like it's for somebody who can tell. I can tell.

**OrderAfterLightBag_Loyal** · phone text · v6

- {Amount} at {Time}, hon. Last one was a smidge shy. I expect you were asleep on your feet.

**DoorAfterLightBag_Wary** · at the door · v6

- Opal. I bounce it first and then you see money. That's just the order of things now.

**DoorAfterLightBag_Loyal** · at the door · v6

- It's me, and I'm not sore. Have a bun, and then fill it where I can watch you.

**OrderAfterGoodBag_Wary** · phone text · v6

- {Amount} at {Time}. That last one was right. I noticed, so don't think I didn't.

**OrderAfterGoodBag_Loyal** · phone text · v6

- {Amount} at {Time}. I wrote "good one" on the bread bin about that bag. Ray thinks it's about him.

**OrderAfterSample** · phone text · v6

- That little present, hon! {Amount} at {Time}, and this one I'm paying for, so hush.

**OrderAfterSample_Wary** · phone text · v6

- {Amount} at {Time}. The free one was nice. I've handed out samples. I know what they're for.

**OrderAfterSample_Loyal** · phone text · v6

- {Amount} at {Time}. You didn't have to give me that, hon. There's a braided loaf in it for you.

**DoorAfterGoodBag_Wary** · at the door · v6

- It's Opal. That was a decent bag. There, I've said it. Now do it again.

**DoorAfterGoodBag_Loyal** · at the door · v6

- It's me, hon. Came up those stairs like a woman of twenty. Well. Forty.

**OrderAfterLate_Wary** · phone text · v6

- {Amount} at {Time}. I've a shift to get to. Be at the door when I knock, please.

**OrderAfterLate_Loyal** · phone text · v6

- {Amount} at {Time}, hon. If you're slow I'll sit on the stair and eat your roll.

**DoorAfterLate_Wary** · at the door · v6

- Opal. I've got one knock's worth of waiting in me, and you just heard it.

**DoorAfterLate_Loyal** · at the door · v6

- It's me. No rush, hon. It's nice to stand still somewhere that isn't next to an oven.

**OrderAfterMissed** · phone text · v6

- {Amount} at {Time}. Be in, hon. Last time I knocked till my elbow took it personally.

**OrderAfterMissed_Wary** · phone text · v6

- {Amount} at {Time}. I've done four flights to a shut door for you once. Once is the ration.

**OrderAfterMissed_Loyal** · phone text · v6

- {Amount} at {Time}? You weren't there, and I punched dough all night wondering. Say you're all right.

**DoorAfterMissed** · at the door · v6

- There you are. I had a lovely chat with your door last time. Very good listener.

**DoorAfterMissed_Wary** · at the door · v6

- It's Opal. Oh, you're in. Isn't that nice. Shall we try it with the bag this time?

**DoorAfterMissed_Loyal** · at the door · v6

- It's me. You're here. Good. Hold this. No, it's only bread, just hold it.

**OrderAfterNoReply** · phone text · v6

- Nothing back from you, hon, so I'm asking again. {Amount} at {Time}. A yes or a no will do.

**OrderAfterNoReply_Wary** · phone text · v6

- {Amount} at {Time}. Answer this one, please. I haven't got the hours to watch a phone.

**OrderAfterNoReply_Loyal** · phone text · v6

- {Amount} at {Time}, hon. You went quiet. If it's a bad patch, just send me a dot.

**OrderAfterPriceRise_Wary** · phone text · v6

- {Amount} at {Time}. At the new price I'll be bouncing it twice.

**OrderAfterPriceRise_Loyal** · phone text · v6

- {Amount} at {Time}. Price went up, so I trust some of it's going on groceries. Is it, hon?

**OrderAfterSentAway** · phone text · v6

- {Amount} at {Time}, hon. Last time I walked home empty-handed, and my hands didn't know what to do.

**OrderAfterSentAway_Wary** · phone text · v6

- {Amount} at {Time}. If it's a no, say so before I've got my shoes on.

**OrderAfterSentAway_Loyal** · phone text · v6

- {Amount} at {Time}? You sent me off like somebody who'd skipped supper. I'm not asking. I'm bringing soda bread.

**DoorAfterSentAway** · at the door · v6

- Opal again. Am I coming away with something, or was that just exercise?

**DoorAfterSentAway_Wary** · at the door · v6

- It's Opal. Have a look at me and make your mind up before I get my purse out.

**DoorAfterSentAway_Loyal** · at the door · v6

- It's me. We needn't go into last time. Here, mind your fingers, it's hot.

**OrderAfterWorseBag** · phone text · v6

- {Amount} at {Time}, hon. Last bag wasn't your best. Everybody burns a tray.

**OrderAfterWorseBag_Wary** · phone text · v6

- {Amount} at {Time}. The last one was poor, and I'll be smelling this one first.

**OrderAfterWorseBag_Loyal** · phone text · v6

- {Amount} at {Time}. That last one fell flat. Mine do when I'm fretting. Are you fretting, hon?

**OrderAfterBadBatch** · phone text · v6

- {Amount} at {Time}, and from a different batch, hon. That part isn't a question.

**OrderAfterBadBatch_Wary** · phone text · v6

- {Amount} at {Time}. If it's out of that same batch, don't you dare carry it to the door.

**OrderAfterBadBatch_Loyal** · phone text · v6

- {Amount} at {Time}. I know you didn't mean to make me sick. Smell it first, for me.

**DoorAfterBadBatch** · at the door · v6

- It's Opal. I'm upright again. Open that bag and we'll both have our noses in it.

**DoorAfterBadBatch_Wary** · at the door · v6

- Opal. I'm not paying for anything I haven't had my nose in. Up to the chain with it.

**DoorAfterBadBatch_Loyal** · at the door · v6

- It's me, and I'm mended. Stop fretting and take the loaf.

**HighQuality** · phone text · v6

- Hon. I drew the curtains and didn't hear one garbage truck. What did you do to it?

**NewProduct** · phone text · v6

- {ProductName}? Daybreak's tried one new loaf in all my years there, and you're at it already.

**RoomNoticed** · at the door · v6

- Well, look at it in there. Somebody's making a home. Now get a second chair.

**BudLeafy** · at the door · v6

- That's a lot of leaf, hon. I don't sell a loaf with the flour sack still on it.

**BudLoose** · at the door · v6

- Oh, that's all puff. Big in the bag and nothing in the hand. Pale, too.

**BudBurnt** · at the door · v6

- The tips are brown and crisp. That's the back of the oven, hon. I know that color.

**BudNoSmell** · at the door · v6

- It's going to crumbs in my fingers, and I've got to push my nose right in to find it.

**BudRefused** · at the door · v6

- No. Gray fuzz and a cellar smell. I've put better-looking bread in the bin, hon.

**BudSeeded** · at the door · v6

- Hon, this has seeds in it. I do a seeded roll. People ask for that one. I didn't.

**BudGood** · at the door · v6

- Oh, now smell that. That's somebody who didn't rush. Good for you.

**BudWorthLess** · at the door · v6

- I've had it in my hand and up my nose. I'll go {OfferPrice}, and that's me being fond of you.

**BudWeak** · phone text · v6

- I had some an hour ago, hon, and I've since done the kitchen floor. All that happened is the floor.

**BudSleepy** · phone text · v6

- Not strong, but I sat down to take my shoes off and I've managed one. Night night, hon.

**BudHarsh** · phone text · v6

- That scratched all the way down, hon. Like swallowing a dry crust with no tea.

**BudUncured** · phone text · v6

- It's nice, hon. Just catches a bit at the back, like a loaf cut before it's cooled.

**BudSmooth** · phone text · v6

- Went down like warm milk. Not one cough, and I sat there waiting for it.

**BudSeeded** · phone text · v6

- Something just went pop and nearly had my eyebrow. There's seeds in this, hon.

**BudGreat** · phone text · v6

- Oh, hon. Smells right, goes down easy, and that ceiling has never looked so friendly.

**BudAiry** · at the door · v6

- It's all holes, with little leaves coming up through the middle. Looks like a loaf that proofed too long.

**BudJarDamp** · at the door · v6

- Whew. That's a sourdough starter somebody forgot in the fridge. No mold. Just sharp.

**BudOverfed** · phone text · v6

- It spits like water in hot fat, hon, and it tastes like I licked the oven cleaner.

**BudUsual** · phone text · v6

- That's your usual, all right. Same as ever. I like knowing what's coming out of the oven.

**BudUnderpriced** · at the door · v6

- Only {Price}? You silly thing, it's worth more. Too late, it's in my jacket.

**Personal** · at the door · v6  
*Step 1 of 6, tell: good morning. At the door after a good sale, once, in order.*

- I said good morning to your neighbor and got a look. Well, it is. I got up at five this afternoon.
- We get an hour a day, me and Ray. His coffee, my supper, one table. I put lipstick on for it.
- The rest of it's notes on the bread bin. Today's has a heart on it. I think it's a heart. It might be an egg.
- I went to hide a box of Ray's old notes, and there was a box there already. It was all mine. He'd kept them.
- I did a sum on a flour sack. Twenty-two years married. Both of us awake at once, it comes to fourteen months.
- They offered me days, two years ago. I said no, and I never told Ray they asked. What if we don't get on, hon?

**PersonalRare_LateNight** · at the door · v6  
*LateNight*

- Look at the hour. I'm off to work, hon. What's your excuse?

**PersonalRare_OwnHarvest** · at the door · v6  
*FirstHarvestSold*

- You started this from nothing and you didn't rush it. That's all bread is. Now you know my whole job.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- {Amount} at {Time}, hon? The Gutter Saints have all chipped in. That's my bowling team, before you go calling a priest.

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- {Amount} at {Time}, hon. It's my team and the other team. Nineteen years, and it's the first thing we've agreed on.

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- Just {Amount} at {Time}, hon. The last one was short, and five women who bowl can all tell you what a thing weighs.

**Sharing_Half** · at the door · v6  
*Who a half is for: the Gutter Saints, who bowl at ten in the morning. Taking the bag, once.*

- Joyce drives an ambulance, Lou cleans the courthouse and the twins sort mail. And me. We're a terrible team, hon.

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: the Saints and the other team. Taking the bag, once.*

- We've hated that other team for nineteen years. Turns out they're lovely. I don't know what to do with my mornings.

**AskedTooMuch** · at the door · v6  
*Asked more than their most: they name their usual price*

- Oh, hon, not at that. {OfferPrice} is what I've got sense enough to pay.

### Dusty

**FirstOrder** · phone text · v6

- evening boss. Lenny off the stairs gave me your number. gave me soup and all. {Amount} around {Time}, if that's no bother. i got it counted

**Order** · phone text · v6

- evening boss. {Amount}, around {Time}. it's in ones. sorry about the ones
- rain by nine, so i'll come before. {Amount}, {Time}, if you're in... it'll be from the west
- {Amount} around {Time} boss. the crew paid out. half of it, anyway
- just {Amount}. {Time}. i don't need more than that... i never do
- {Amount} at {Time}, if it's all the same to you. it's counted. i counted it again to pass the time
- wind's dropped. good night for stairs. {Amount}, {Time}, boss

**OrderWindow** · phone text · v6

- {Amount} boss. some time from {WindowStart} to {WindowEnd}... i don't have a watch. i got a good idea of the light

**Declined** · phone text · v6

- that's all right boss. thanks for saying
- no trouble. it'll keep... so will i
- okay boss. i'll put the ones back in the sock
- fair enough. it's coming in to rain anyway

**OfferTakes** · phone text · v6

- that'll do boss. some is plenty... same time
- yes please boss. i've made do with a lot less than less... i'll come when i said
- that's fine. good of you to say before the climb... i'll be up

**OfferWaits** · phone text · v6

- i'll wait for the whole one boss. i'm a fair hand at waiting
- no thank you boss... i'll hang on till there's all of it. no bother
- leave it for now. another day's as good as this one... sometimes better

**DoorHello** · at the door · v6

- Evening, boss. It's Dusty. I'm standing back here so you can see me.
- It's Dusty. Don't rush... I got nowhere it'd be late for.
- It's me, boss. You want to watch that gutter on the corner. It's holding water.
- Dusty. I knocked low. My shoulder doesn't go up like it did.
- Evening. It's Dusty... It's stopped raining, if you were wondering. Half an hour or so.

**Haggle** · at the door · v6

- Would {OfferPrice} do it, boss? It's what there is. I'm not being clever.
- I got {OfferPrice} here. I could tell you I got more, but you'd see me count.
- {OfferPrice}... I worked for less, some days. On taller things.

**MetInMiddle** · at the door · v6

- {MiddlePrice}. Okay, boss. That's fair on both ends.

**HeldPays** · at the door · v6

- No, you're right. It's a fair price... Hold on. The rest is in the other sock.

**HeldLeaves** · at the door · v6

- Then I'd better leave it, boss. No hard feelings... Mind that top step. It moves.

**TooExpensive** · at the door · v6

- {Price}? No... That's three days of somebody else's roof, boss. I can't.

**Thanks** · at the door · v6

- Thanks, boss. That's me all right till tomorrow.
- Thank you. I'll go down quiet.
- Appreciate it... You always say good night. I noticed that.
- Thanks. Keep that window shut tonight. It's turning.
- That's kind of you, boss. I know it's only business. It's still kind.

**Thanks_Again** · at the door · v6

- Same as last time. Good. I like a thing that's the same as last time.

**LightBag** · at the door · v6

- It's a bit under, boss... I'm not saying anything. I'm just saying it's under.
- I've carried a lot of nails. This is light... It might be me.
- That's short, I think. You'd want to know. I'd want to know.

**LightBagHome** · phone text · v6

- it was light boss. i thought so on the stairs and i didn't like to say
- had it weighed. it's short... i'd counted right my end, so i checked

**HeavyBag** · phone text · v6

- there's too much in here boss. i can bring some back up
- you went over. i'm not used to that... thank you

**NoAnswer** · phone text · v6

- knocked, boss. sat on the stairs a bit. it's dry on the stairs. went on after
- you weren't in. that's all right... i looked at your ceiling from the hall while i waited. it's holding
- i came by. no answer. hope you're somewhere warm

**Waiting** · phone text · v6

- i'm outside boss. no rush. i'm in out of the wind

**GaveUp** · phone text · v6

- heading off now. i don't like to stand too long in a hallway... people call people

**Tip** · at the door · v6

- There's a couple extra in there, boss. Don't make a thing of it.
- I rounded it up. I had a good day... It was four hours, but they were good ones.

**BadBatch** · phone text · v6

- that last one made me bad boss. i know what bad is, so i'm not guessing. don't sell the rest

**StopsTexting** · phone text · v6

- i'll leave it there boss. you were decent mostly. i'll go another way round

**WhileOut** · phone text · v6

- nothing needed boss. there's a slate loose across from you, second chimney. don't walk under it
- just to say, it'll freeze tonight. run your tap a little... that's all

**Push_ShortOnCash** · at the door · v6

- They pay us Monday, boss. This is what's left of the last one... {OfferPrice}?

**Push_Regular** · at the door · v6

- I've come a fair few times now. I never asked. I'm asking. {OfferPrice}?

**Push_LooksSmall** · at the door · v6

- It looks small, that... It might be the light in here. {OfferPrice}?

**Push_LastWasLight** · at the door · v6

- The last one was short, boss. I let it go. {OfferPrice} on this one, and it's gone.

**Push_NotAsGood** · at the door · v6

- It's not what the last one was... You'd know better than me. {OfferPrice}?

**Push_RoundBills** · at the door · v6

- If I break this one I'm all coins, and coins you can hear. {OfferPrice}, boss?

**ThinBag** · at the door · v6

- You can see that's short from here, boss. {OfferPrice} for what's in it.

**NoExtra** · at the door · v6

- No. Just what I asked for... If I have more than that, I have more than that.

**GotDiscount** · at the door · v6

- Yeah? ...You sure? Okay. I'll not forget that, boss.

**Push_ShortOnCashText** · phone text · v6

- i counted wrong boss. first time for that. monday's payday. would {OfferPrice} be all right?

**Push_RegularText** · phone text · v6

- i was thinking on the walk. i'm here most weeks... {OfferPrice}, would you? no's fine

**Push_LastWasLightText** · phone text · v6

- on my way later. last one was a bit under, so... {OfferPrice}?

**PushMetInMiddle** · phone text · v6

- {MiddlePrice}. that's decent. see you later boss

**PushHeldPays** · phone text · v6

- that's fair. what we said then. i shouldn't have asked

**PushHeldLeaves** · phone text · v6

- i'll have to miss this one then boss. it's all right. it's one night

**LowQuality** · phone text · v6

- it wasn't much, that one. i've no complaints... it's just it wasn't much

**OrderAfterLightBag** · phone text · v6

- {Amount}, {Time}, boss. last one came up short. i'm only mentioning it one time

**OrderAfterLate** · phone text · v6

- {Amount} around {Time}... if you hear me knock, it's me. i was out there a good while last time

**OrderAfterGoodBag** · phone text · v6

- {Amount} around {Time}? that last one was good. i slept and it was still dark when i woke. i mean i slept that long

**OrderAfterPriceRise** · phone text · v6

- {Amount}, {Time}. i got the new price counted... it's a taller stack. i don't mind. everything's up

**DoorAfterLightBag** · at the door · v6

- Evening, boss. Could you put it on the scale where I can see... I hate to ask.

**DoorAfterLate** · at the door · v6

- It's Dusty. I'll sit on the top step this time, if it's going to be a while.

**DoorAfterGoodBag** · at the door · v6

- It's Dusty. That last one was all right, boss. That was better than all right.

**Order_Wary** · phone text · v6

- {Amount}. {Time}. i'll have it counted. you have yours weighed

**Order_Loyal** · phone text · v6

- {Amount} around {Time} boss. you're about the only appointment i got... it's nice having one

**DoorHello_Wary** · at the door · v6

- Dusty. I'll stay back here tonight, if it's the same to you.

**DoorHello_Loyal** · at the door · v6

- It's Dusty, boss. I fixed that step. The one that moved. It was only a wedge.

**Thanks_Wary** · at the door · v6

- Okay. Thanks... I'll check it on the landing. I'm sorry. I have to.

**Thanks_Loyal** · at the door · v6

- Thank you, boss. Most days you're the only door that opens. I'm not saying it to be sad.

**LightBag_Wary** · at the door · v6

- It's under again. I said it nice the first time, boss.

**LightBag_Loyal** · at the door · v6

- Bit short, that. You'll have been tired. Fix it next time and we'll say no more.

**HeavyBag_Wary** · phone text · v6

- you've put more in than i paid for. i don't owe you for it, do i boss. i'd want to know now

**OrderAfterLightBag_Wary** · phone text · v6

- {Amount}, {Time}. fair weight this time. i don't have the slack for it not to be

**OrderAfterLightBag_Loyal** · phone text · v6

- {Amount} around {Time}. last one was a shade under. we all have a day like that. i fell off a roof on mine

**DoorAfterLightBag_Wary** · at the door · v6

- Before I pass the money in, boss. Hold it up. Let me see it hang.

**DoorAfterLightBag_Loyal** · at the door · v6

- Evening. I'm not bringing up the last one... I suppose I just did.

**OrderAfterGoodBag_Wary** · phone text · v6

- {Amount}, {Time}. the last one was right. i hope that's how it's going to be now

**OrderAfterGoodBag_Loyal** · phone text · v6

- {Amount} around {Time} boss. told a fella in the soup line about the last one. not where. just that it was good

**OrderAfterSample** · phone text · v6

- that free one was good of you boss. i'd sooner pay though. {Amount}, {Time}

**OrderAfterSample_Wary** · phone text · v6

- {Amount} around {Time}. thanks for the free one... somebody gave me free ones before. i'd rather pay you

**OrderAfterSample_Loyal** · phone text · v6

- i shared the free one. it went further than you'd think. {Amount}, {Time}, paid for

**DoorAfterGoodBag_Wary** · at the door · v6

- Dusty. Last one was decent, boss... I'm not going to make a speech till there's two.

**DoorAfterGoodBag_Loyal** · at the door · v6

- Evening, boss. Good one, last time. I sat and looked at the weather. That's all I did.

**OrderAfterLate_Wary** · phone text · v6

- {Amount}, {Time}. be quick with the door if you can. i get asked questions when i stand still

**OrderAfterLate_Loyal** · phone text · v6

- {Amount} around {Time}. don't fret about last time. i've waited on worse than you... mostly concrete

**DoorAfterLate_Wary** · at the door · v6

- It's Dusty. I heard you moving about, boss. Just so you know I'm here.

**DoorAfterLate_Loyal** · at the door · v6

- It's only me. Finish what you're doing. I'm out of the wet.

**OrderAfterMissed** · phone text · v6

- you weren't there last time. {Amount}, {Time}, if you're there this time... i'll come up and see

**OrderAfterMissed_Wary** · phone text · v6

- {Amount} around {Time}. say if you won't be in. it's a lot of stairs for a shut door

**OrderAfterMissed_Loyal** · phone text · v6

- was worried when you didn't open boss. people don't open for all sorts of reasons. {Amount}, {Time}?

**DoorAfterMissed** · at the door · v6

- It's Dusty... You there tonight?

**DoorAfterMissed_Wary** · at the door · v6

- Dusty. I'll knock one time. If it's no, it's no.

**DoorAfterMissed_Loyal** · at the door · v6

- Ah. There you are. Good... No, nothing. I just like to see a light on.

**OrderAfterNoReply** · phone text · v6

- don't know if my last one got to you. it's an old phone. {Amount} around {Time}, boss?

**OrderAfterNoReply_Wary** · phone text · v6

- {Amount}, {Time}. a no's fine, you know. it's the nothing i can't plan around

**OrderAfterNoReply_Loyal** · phone text · v6

- you went quiet boss. that's allowed. {Amount} around {Time} if you're back with us

**OrderAfterPriceRise_Wary** · phone text · v6

- {Amount}, {Time}. it's gone up. i'll manage it... i'd not manage it twice

**OrderAfterPriceRise_Loyal** · phone text · v6

- {Amount} around {Time}. saw the price. you've a roof to keep over you. i know what those cost

**OrderAfterSentAway** · phone text · v6

- you sent me off last time. if i did something, say, and i won't do it again. {Amount}, {Time}?

**OrderAfterSentAway_Wary** · phone text · v6

- {Amount} around {Time}. if you don't want me up there, tell me here. it's easier to read than to hear

**OrderAfterSentAway_Loyal** · phone text · v6

- bad night, was it, last time. i get them. {Amount}, {Time}, if this one's better

**DoorAfterSentAway** · at the door · v6

- It's Dusty. I can go if it's not a good time... You'd only have to nod.

**DoorAfterSentAway_Wary** · at the door · v6

- Dusty. I'm on the stairs already, boss. I'll stay on them till you say.

**DoorAfterSentAway_Loyal** · at the door · v6

- Only me. If you need the quiet, I'm good at it.

**OrderAfterWorseBag** · phone text · v6

- {Amount} around {Time}. the last one wasn't up to the one before... weather, maybe. things take weather different

**OrderAfterWorseBag_Wary** · phone text · v6

- {Amount}, {Time}. last one was poor boss. it's a lot of ones for poor

**OrderAfterWorseBag_Loyal** · phone text · v6

- {Amount} around {Time}. last one was a bit flat. i've laid a bad row myself. you do the next one right

**OrderAfterBadBatch** · phone text · v6

- i'm on my feet again. took a few days. {Amount}, {Time}, and not out of that same jar, please boss

**OrderAfterBadBatch_Wary** · phone text · v6

- {Amount} around {Time}. i was sick with nobody about. i need to know you looked at this one

**OrderAfterBadBatch_Loyal** · phone text · v6

- i'm better boss. i know you didn't mean it. {Amount}, {Time}... smell it first, for me

**DoorAfterBadBatch** · at the door · v6

- Would you put the light on it, boss? I'd like to see it in the light.

**DoorAfterBadBatch_Wary** · at the door · v6

- Dusty. Break one open so I can see the inside... I'll wait.

**DoorAfterBadBatch_Loyal** · at the door · v6

- Evening. I'm all right now. I've had practice at getting better.

**HighQuality** · phone text · v6

- that's the best i've had in a long while boss. i didn't have it all. i wanted there to be some tomorrow

**NewProduct** · phone text · v6

- Lenny says there's a new one. i'll stick with what i know... unless you'd say otherwise

**RoomNoticed** · at the door · v6

- It's looking like somebody lives there, boss... It's a good feeling, that. I remember it.

**BudLeafy** · at the door · v6

- There's a fair bit of leaf on this, boss. That's the bit you sweep up, usually.

**BudLoose** · at the door · v6

- It's gone a bit thin, this. You could blow it off a ledge.

**BudBurnt** · at the door · v6

- The ends have caught it. I've seen felt go like that, too close to the torch.

**BudNoSmell** · at the door · v6

- It's gone to crumbs... I can't get any smell off it. It might be my nose. It isn't, though.

**BudRefused** · at the door · v6

- No, boss. That's mold. I've pulled up enough boards to know it. Don't you keep it in there with you.

**BudSeeded** · at the door · v6

- There's seeds in it... I'd not turn it down, boss. I'm only saying there's seeds.

**BudGood** · at the door · v6

- Now that's nice work. You can always tell when somebody took their time.

**BudWorthLess** · at the door · v6

- For this one, {OfferPrice}. I'd feel foolish paying more, and I haven't got it to feel foolish with.

**BudWeak** · phone text · v6

- it's not doing much boss. i'm sitting here same as before... still, i'm sitting

**BudSleepy** · phone text · v6

- heavy, that one. i shut my eyes to listen to the rain and it had stopped by the time i opened them

**BudHarsh** · phone text · v6

- that's rough on the way down. like a day of old insulation

**BudUncured** · phone text · v6

- it's decent. catches a bit at the back... i've had worse for breakfast

**BudSmooth** · phone text · v6

- went down easy, that. never coughed. somebody left it alone long enough

**BudSeeded** · phone text · v6

- it popped boss. a seed. made me jump, and i don't jump much now

**BudGreat** · phone text · v6

- i don't know what you did, but don't change it. it was just... it was quiet, for a bit

**BudAiry** · at the door · v6

- It's more air than anything. You'd not want to stand on it.

**BudJarDamp** · at the door · v6

- That smells like an attic nobody's opened. It's got the damp in it, boss.

**BudOverfed** · phone text · v6

- it spits when it burns. tastes like the stuff we'd clean the brushes in

**BudUsual** · phone text · v6

- same as always boss. that's what i like about it

**BudUnderpriced** · at the door · v6

- {Price}? You sure? ...I'd have found more, for that. You should know that, boss.

**Personal** · at the door · v6  
*Step 1 of 7, tell: the ceiling. He never says how he knows. At the door after a good sale, once, in order.*

- That corner by your window's dry. The rest of this floor isn't. Keep your good things in that corner, boss.
- It's ones because that's how they pay you, off the back of a truck. It's all there. I counted it till it was.
- I don't go up anymore. I came off one... People ask how high. It's only ever the last foot that matters.
- That seam over your window's mine. I laid it the week before I fell. It's the last good one I did.
- Boiler comes on at ten to five. It knocks twice before it does... You'd have to be standing near it to know that.
- Four hundred and twelve days. You never asked, so I can say it. I'll only say it the one time, boss.
- It wasn't four hundred and twelve, what I told you. It was eleven. I'd counted that day before it was done... I do that.

**PersonalRare_RentDay** · at the door · v6  
*RentDay*

- Your landlord went by me on the stairs. He looked at the wall till I was past... I thought that was decent of him.

**PersonalRare_RecordPlaying** · at the door · v6  
*RecordPlaying*

- That record's got a scratch near the end. I listen for it... You get to know a building by what's broken in it.

**PersonalRare_OwnHarvest** · at the door · v6  
*FirstHarvestSold*

- You grew that? In there, in that corner? ...Well. Good. I'm glad it kept the rain off something.

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- could i do {Amount} this time boss. {Time}. i had a bit left over. i didn't know what to do with it, i just kept looking at it

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- there's five of us in on {Amount} boss. {Time}. they're by the viaduct. it all went in a hat, so it's mostly coins

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- {Amount}, {Time}, boss. it's eleven of us now. word got round that it's always the right weight. it's a good word to have get round

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- just {Amount} boss. {Time}. it didn't go round last time. i said i'd had mine

**Sharing_Half** · at the door · v6  
*Who a half is for: five people who sleep under the viaduct. Taking the bag, once.*

- I take theirs down first. Mine's what's left... It's a good way to do it. You don't think about it on the stairs.

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: eleven people under the viaduct, and then ten. Taking the bag, once, in order.*

- Eleven ways, this goes. I do it under the lamp by the bridge, so they can all see it's even.
- So that's eleven ways, that's... No. It's ten. It's ten, now. ...Here, boss. It's all there.

**AskedTooMuch** · at the door · v6  
*Asked more than their most: they name their usual price*

- That's more than I make sense of, boss. {OfferPrice}. I counted it out already.

### Winslow

**FirstOrder** · phone text · v6

- Good evening. My name is Winslow. Wren was good enough to give me your number. Might I call at {Time}, for {Amount}?

**Order** · phone text · v6

- Good evening. Might I trouble you for {Amount} at {Time}? There is no hurry on my side.
- I should like to arrange {Amount}. I can be on your stairs at {Time}, if that suits the household.
- This is Winslow. {Amount}, if you have it to spare. I would call at {Time} and not stay.
- I have a collection shortly, and after that I am free. {Amount} at {Time}, if you would be so kind.
- I have a quiet hour, and I would not care to fill it badly. {Amount} at {Time}, if you can.
- With your permission, {Amount} at {Time}. I shall leave the long car round the corner.

**OrderWindow** · phone text · v6

- {Amount}, if I may. I expect to be free from {WindowStart} until {WindowEnd}, unless I am rung for.

**Declined** · phone text · v6

- I quite understand. Please do not give it another thought. I will inquire another evening.
- Of course. Thank you for letting me know so promptly. I was only sitting by the telephone.
- That is perfectly all right. I shall take the long way back and look at the gardens.
- Not at all. You have your own arrangements, and they must come first.

**OfferTakes** · phone text · v6

- That would be most acceptable. Please do not apologize. I shall call at the hour we agreed.
- A modest one will do very well. Some of the most dignified occasions are small. I will be there as arranged.
- Yes, thank you. It was considerate of you to prepare me. I shall come at the same time, quietly.

**OfferWaits** · phone text · v6

- If it is all the same to you, I will wait for the full amount. Nothing is lost by it. Please be easy.
- I believe I shall defer. These things ought not to be rushed. I have never had a client complain of a delay.
- Another day, then, with my thanks. You were right to tell me, and there is nothing to forgive.

**DoorHello** · at the door · v6

- Good evening. It is Winslow. Please take as long as you need with the chain.
- It is only Winslow. I have wiped my feet already, on the way up.
- Good evening. I knocked softly, on account of your neighbors.
- Winslow. I am sorry to call while you are occupied. I can wait to one side.
- Good evening. How nice to see a light on under a door.

**Haggle** · at the door · v6

- Might we say {OfferPrice}? I ask quietly, and I shall not ask twice.
- Would {OfferPrice} be acceptable to you? Please feel entirely free to disappoint me.
- I have {OfferPrice} folded in my glove. I hesitate to unfold anything further.

**MetInMiddle** · at the door · v6

- {MiddlePrice}. That is a very dignified place for us both to arrive.

**HeldPays** · at the door · v6

- Then the full sum, and gladly. It is not a thing one should raise in a hallway.

**HeldLeaves** · at the door · v6

- Then I will not press you. Please stay where you are. I can see myself down.

**TooExpensive** · at the door · v6

- {Price}. I see. I shall need to sit with that, though not in your hallway.

**Thanks** · at the door · v6

- Thank you. You have been very good. I will wipe my feet on the way out.
- Thank you. It is a pleasant thing to be handed something and thanked for coming.
- Most kind. I shall carry it level.
- Thank you. People are seldom ready for me, and you had it waiting.
- That is very handsomely done. You folded the top of the bag over twice.

**LightBag** · at the door · v6

- Forgive me. I carry things for a living, and this is a little less than {Amount} ought to be.
- I would not mention it for the world, but the bag appears to be somewhat under.
- It sits rather lightly in the glove. Might we look at it together? There is no hurry.

**LightBagHome** · phone text · v6

- I have weighed it at home, twice, without my gloves. It is a little short. I thought you would wish to know.
- The bag was under weight. I mention it gently, as I expect you have had a long day.

**HeavyBag** · phone text · v6

- The bag was over. I have considered it, and I cannot in conscience say nothing. Thank you.
- You gave me more than I paid for. It is some time since anyone rounded in my favor.

**NoAnswer** · phone text · v6

- I knocked twice, softly, and waited to one side. Perhaps another time would be better.
- I called at your door and did not like to knock a third time. I hope all is well with you.
- There was no answer, which is quite all right. I straightened your mat and came away.

**Waiting** · phone text · v6

- I am in your hallway. Please do not rush. I have stood in far narrower ones.

**GaveUp** · phone text · v6

- I waited as long as seemed proper. I have gone down now. I do hope you are only asleep.

**Tip** · at the door · v6

- Please keep the difference. It is what one does for a person who is kind on the stairs.
- There is a little extra there, folded separately so as not to embarrass either of us.

**BadBatch** · phone text · v6

- I regret to inform you that the last bag did not agree with me at all. I passed the night on a kitchen chair.

**StopsTexting** · phone text · v6

- I shall not be calling again. Please accept my thanks for your past kindness. I wish you well. Winslow.

**WhileOut** · phone text · v6

- A lady gave me her late husband's umbrella stand this evening. I could not refuse. I do not own an umbrella.
- There were very good dahlias outside the corner store. I stood with them for some minutes. That is all.

**Thanks_Again** · at the door · v6

- Thank you again. It is the same door, the same chain and the same good manners. I value that.

**Push_ShortOnCash** · at the door · v6

- The firm pays on a Wednesday, and I am somewhat before it. Could you manage {OfferPrice}?

**Push_Regular** · at the door · v6

- I no longer need to read the number on your door. Might a familiar caller say {OfferPrice}?

**Push_LooksSmall** · at the door · v6

- It is a very modest one. I do not wish to offend it. Would {OfferPrice} be nearer?

**Push_LastWasLight** · at the door · v6

- The last one was under, as you may recall. Would {OfferPrice} this evening put matters right?

**Push_NotAsGood** · at the door · v6

- The last had a lovely scent. This one is more like the second day of an arrangement. {OfferPrice}?

**Push_RoundBills** · at the door · v6

- I have only crisp bills this evening, and no coins. Shall we let it be {OfferPrice}?

**ThinBag** · at the door · v6

- There is a great deal of room in this bag. Might I offer {OfferPrice} for what is in attendance?

**NoExtra** · at the door · v6

- No, thank you. There is only the one of me, and what we arranged is ample.

**GotDiscount** · at the door · v6

- You will? Thank you. I had prepared some further remarks, and I shall put them away.

**Push_ShortOnCashText** · phone text · v6

- I have now counted what I have until pay. Might it be {OfferPrice}? Please reply at your leisure.

**Push_RegularText** · phone text · v6

- I see that our correspondence has grown quite long. May an old correspondent ask for {OfferPrice}?

**Push_LastWasLightText** · phone text · v6

- While I have you, the last was a little short. Could this one be {OfferPrice}, to settle the matter?

**PushMetInMiddle** · phone text · v6

- {MiddlePrice}, then. We have each given a little, and neither of us need mention it again.

**PushHeldPays** · phone text · v6

- Very well, as first arranged. Please think no more of my asking. I shall try to do likewise.

**PushHeldLeaves** · phone text · v6

- In that case I will leave it for this evening. No ill feeling whatever. Good night.

**LowQuality** · phone text · v6

- The bag was perfectly presentable. I have said that of many things in my work. Thank you for it.

**OrderAfterLightBag** · phone text · v6

- {Amount} at {Time}, if convenient. Perhaps we might see it on the scale together, for your peace of mind.

**OrderAfterLate** · phone text · v6

- {Amount} at {Time}. I will allow a few minutes for the door. Please do not feel you must run.

**OrderAfterGoodBag** · phone text · v6

- I wish to say that the last was beautifully done. {Amount} at {Time}, if there is more of the same.

**OrderAfterPriceRise** · phone text · v6

- I have noted the new price, and I make no remark upon it. {Amount} at {Time}, please.

**DoorAfterLightBag** · at the door · v6

- Good evening. About last time, I shall say nothing further. I have brought my reading glasses.

**DoorAfterLate** · at the door · v6

- Good evening. Please do not apologize about last time. I had the stairs to look at.

**DoorAfterGoodBag** · at the door · v6

- Good evening. I thought of your last bag all through a very long drive, and it was company.

**Order_Wary** · phone text · v6

- Good evening. {Amount} at {Time}, if that is still agreeable to you. I shall bring the exact money.

**Order_Loyal** · phone text · v6

- My friend. I hope I may put it so. {Amount} at {Time}, and do tell me how you have been.

**DoorHello_Wary** · at the door · v6

- Good evening. Only the collection tonight. I will not take up your time.

**DoorHello_Loyal** · at the door · v6

- It is Winslow. I thought of this landing more than once tonight, and here it is.

**Thanks_Wary** · at the door · v6

- Thank you. I shall look at it at home, as is only prudent.

**Thanks_Loyal** · at the door · v6

- Thank you. I have never once had to check, and I want you to know that I have noticed.

**LightBag_Wary** · at the door · v6

- I had hoped not to say this again. It is under. I will wait while you attend to it.

**LightBag_Loyal** · at the door · v6

- This is a shade light, and that is not like you. Was it a difficult day?

**HeavyBag_Wary** · phone text · v6

- I find the bag was over. I take it as it was meant, and I think the better of us both.

**OrderAfterLightBag_Wary** · phone text · v6

- {Amount} at {Time}. I shall wish to see it weighed. I ask it with every respect.

**OrderAfterLightBag_Loyal** · phone text · v6

- {Amount} at {Time}, please. As to the last, anyone may have an unsteady night. I have had several.

**DoorAfterLightBag_Wary** · at the door · v6

- Good evening. I have folded my gloves early, so that I may hold the bag properly this time.

**DoorAfterLightBag_Loyal** · at the door · v6

- Good evening. The last was a little under. It is quite forgotten, or will be by the next landing.

**OrderAfterGoodBag_Wary** · phone text · v6

- The last bag was most creditable. {Amount} at {Time}. I am pleased to be able to say so.

**OrderAfterGoodBag_Loyal** · phone text · v6

- {Amount} at {Time}, of the same if possible. I spoke of it at the bar, and I do not usually speak.

**OrderAfterSample** · phone text · v6

- Your little gift was most thoughtful. People seldom give me anything small. {Amount} at {Time}?

**OrderAfterSample_Wary** · phone text · v6

- You were good enough to include a sample. I have accepted it in that spirit. {Amount} at {Time}.

**OrderAfterSample_Loyal** · phone text · v6

- I kept your little gift in my breast pocket all through a long evening. {Amount} at {Time}, please.

**DoorAfterGoodBag_Wary** · at the door · v6

- Good evening. The last was very nicely done. I thought that ought to be said in person.

**DoorAfterGoodBag_Loyal** · at the door · v6

- Good evening. I have brought you a carnation. The family did not want it, and the last bag deserved one.

**OrderAfterLate_Wary** · phone text · v6

- {Amount} at {Time}. I would be grateful for a prompt door. A man waiting in a black coat is remarked upon.

**OrderAfterLate_Loyal** · phone text · v6

- {Amount} at {Time}. Take your time with the door. It is a restful hallway, once one is used to it.

**DoorAfterLate_Wary** · at the door · v6

- Good evening. I waited rather long last time. I should be glad not to make a habit of it.

**DoorAfterLate_Loyal** · at the door · v6

- It is Winslow. Do finish what you are doing. I am very practiced at standing.

**OrderAfterMissed** · phone text · v6

- I believe I knocked too softly last time. It is a habit. {Amount} at {Time}, and I will try to be heard.

**OrderAfterMissed_Wary** · phone text · v6

- {Amount} at {Time}. Please only say yes if you expect to be in. I would prefer a plain no to a closed door.

**OrderAfterMissed_Loyal** · phone text · v6

- You did not answer last time, and it was on my mind all night. {Amount} at {Time}, if you are well.

**DoorAfterMissed** · at the door · v6

- Good evening. I have knocked a shade louder. I trust it was not alarming.

**DoorAfterMissed_Wary** · at the door · v6

- Good evening. I am pleased to find you at home. I did wonder whether I would.

**DoorAfterMissed_Loyal** · at the door · v6

- There you are. I will not ask where you were. It is enough that the chain is moving.

**OrderAfterNoReply** · phone text · v6

- My last message may have gone astray. {Amount} at {Time}, should this one reach you.

**OrderAfterNoReply_Wary** · phone text · v6

- {Amount} at {Time}. A single word in reply would do. I find silence difficult to interpret.

**OrderAfterNoReply_Loyal** · phone text · v6

- I did not hear from you, and I expect you were tired. Do rest. And then, {Amount} at {Time}?

**OrderAfterPriceRise_Wary** · phone text · v6

- {Amount} at {Time}. The price has risen. I have adjusted my arrangements, though not without thought.

**OrderAfterPriceRise_Loyal** · phone text · v6

- {Amount} at {Time}. The price is higher, I see. You have your rent to find, and I would sooner you found it.

**OrderAfterSentAway** · phone text · v6

- I fear I called at an awkward moment before. {Amount} at {Time}, if this one is less so.

**OrderAfterSentAway_Wary** · phone text · v6

- {Amount} at {Time}, please. If it cannot be done, a line beforehand would spare us both the stairs.

**OrderAfterSentAway_Loyal** · phone text · v6

- Last time you were not able to oblige, and you sounded tired. {Amount} at {Time}, or merely a good evening.

**DoorAfterSentAway** · at the door · v6

- Good evening. I have come again. Please do say at once if it is not a good time.

**DoorAfterSentAway_Wary** · at the door · v6

- Good evening. I shall not take my gloves off until I know that you have something for me.

**DoorAfterSentAway_Loyal** · at the door · v6

- It is Winslow. You may send me away again if you need to. I shall still think well of you.

**OrderAfterWorseBag** · phone text · v6

- {Amount} at {Time}. The last was not quite up to your usual standard. I expect this one will be.

**OrderAfterWorseBag_Wary** · phone text · v6

- {Amount} at {Time}. I must be frank. The last was poor, and I would ask to see this one first.

**OrderAfterWorseBag_Loyal** · phone text · v6

- {Amount} at {Time}. The last was tired, I thought. I mention it only as one would mention a loose button.

**OrderAfterBadBatch** · phone text · v6

- I have recovered. {Amount} at {Time}, from a different batch, if you would be so very good.

**OrderAfterBadBatch_Wary** · phone text · v6

- {Amount} at {Time}, and nothing from that last batch. I was obliged to ask a colleague to drive.

**OrderAfterBadBatch_Loyal** · phone text · v6

- I know you did not intend it. {Amount} at {Time}. Please look it over first, as you would for a friend.

**DoorAfterBadBatch** · at the door · v6

- Good evening. I am quite restored, thank you. I have even managed some toast.

**DoorAfterBadBatch_Wary** · at the door · v6

- Good evening. Might I see it before we settle anything? The last one stayed with me.

**DoorAfterBadBatch_Loyal** · at the door · v6

- It is Winslow, much improved. Please do not reproach yourself. I came back, you see.

**HighQuality** · phone text · v6

- I have seen a great deal of careful work. This was careful work. Please accept my compliments.

**NewProduct** · phone text · v6

- I understand there is now {ProductName}. It is a handsome name. I said it over on the stairs.

**RoomNoticed** · at the door · v6

- You have made a change in there. It looks like a room where somebody is expected.

**BudLeafy** · at the door · v6

- There is rather a lot of leaf. It is like a spray that is mostly fern.

**BudLoose** · at the door · v6

- It is very pale and soft. It has not quite filled its own shoulders.

**BudBurnt** · at the door · v6

- The tips are brown and brittle. It is how lilies look beside a radiator.

**BudNoSmell** · at the door · v6

- It crumbles in the glove, and there is scarcely any scent. It is like silk flowers.

**BudRefused** · at the door · v6

- I must decline this one. There is a gray fur on it, and a cellar smell. Please do not keep it near the others.

**BudSeeded** · at the door · v6

- There are seeds in it. Several. I do not think they were meant to be part of the arrangement.

**BudGood** · at the door · v6

- Oh. That is lovely. I would not be ashamed to put that in front of a family.

**BudWorthLess** · at the door · v6

- For this particular one I could offer {OfferPrice}. I say it with the greatest possible regard.

**BudWeak** · phone text · v6

- I have waited a polite interval, and then another. Nothing has called. I remain exactly as I was.

**BudSleepy** · phone text · v6

- It was very mild, and then very heavy. I woke in the armchair with my shoes still on.

**BudHarsh** · phone text · v6

- It was severe on the throat. I coughed at length, quite alone, and still begged pardon.

**BudUncured** · phone text · v6

- Very pleasant, with a slight scratch at the back. Like a new collar.

**BudSmooth** · phone text · v6

- That was exceedingly smooth. It went down like a well oiled hinge, and nobody was disturbed.

**BudSeeded** · phone text · v6

- Something gave a small crack as I sat. I have found two seeds, and set them on a saucer.

**BudGreat** · phone text · v6

- A fine scent, and very easy on the chest. I polished a second pair of shoes simply for the pleasure.

**BudAiry** · at the door · v6

- There is more air than flower here, and small leaves growing out through it, like an arrangement left too long.

**BudJarDamp** · at the door · v6

- It has a sharp smell, like a vase that has not been emptied. Not spoiled yet, I think. Only shut up damp.

**BudOverfed** · phone text · v6

- It crackled throughout, and tasted of something from under a sink. I put it out before it was finished.

**BudUsual** · phone text · v6

- It was the usual, and I mean that as high praise. Very little in my week is the same twice over.

**BudUnderpriced** · at the door · v6

- Only {Price}? I would not like you to be out of pocket through shyness. It is worth more than you ask.

**Personal** · at the door · v6  
*Step 1 of 6, tell: he does not sleep. At the door after a good sale, once, in order.*

- The telephone goes at three, as a rule. When it does not, I am awake at three in any case, in case it does.
- I leave the long car round the corner. If I stop it at a door, people begin to telephone one another.
- I keep some cards in the glove box. Sixty-one of them, each with a name and two dates. I never had the pleasure.
- I have carried a great many people down stairs like yours, and nobody woke. I am rather proud of that.
- Some people have nobody to come. So I put on my good coat and sit at the back. That makes one. I have been one sixty-one times.
- Are you ever free on a weekday morning? It would not take long. Only so that there was somebody. Forgive me. Good night.

**PersonalRare_LateNight** · at the door · v6  
*LateNight*

- It is late to call, I know. I would only have been sitting by the telephone. This is a great deal better.

**PersonalRare_RecordPlaying** · at the door · v6  
*RecordPlaying*

- What a lovely record. In my work one only ever hears the first two minutes.

**PersonalRare_OwnHarvest** · at the door · v6  
*FirstHarvestSold*

- You grew this yourself? Then somebody has given me flowers. I did not expect to be able to say that.

**OrderStepUp_Quarter** · phone text · v6  
*The first time they ask for a quarter, after two fair bags in a row.*

- I find I should like {Amount} this time, at {Time}. I have been sleeping, and I would not wish to run out of it.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- Might it be {Amount} at {Time}? There are four of us in the back row now, and we thought we might sit together afterward.

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- Only {Amount}, at {Time}, if you please. The last did not stretch to four. Nobody remarked upon it, which is how I knew.

**Sharing_Half** · at the door · v6  
*Who a half is for: the back row: an organist, a florist, the man who digs, and him. Taking the bag, once.*

- An organist, a florist, the gentleman who digs, and myself. It began as one chair.

**RightScent** · phone text · v6  
*Sold a scent he likes (PreferredScent in DT\_Customers).*

- That was rain in the pines. I drove home with the window down, and it was not a warm night. If there is more of that one, I should be grateful.

**AskedTooMuch** · at the door · v6  
*Asked more than their most: they name their usual price*

- I fear your figure is ambitious. Might we say {OfferPrice}? I shan't go higher.

### Midge

**FirstOrder** · phone text · v6

- Man gave me his spot in the supper line. Then your number. I'm Midge. {Amount}, {Time}?

**Order** · phone text · v6

- {Amount}, {Time}. Money's counted. Counted it again.
- Midge. {Amount} at {Time}. Four flights. I know the number.
- {Amount}. {Time}. I bang twice. Don't jump.
- {Amount}, {Time}. Long night behind me. I'll still be on the minute.
- {Amount} for {Time}, if you're in. I'll take the stairs steady.
- Voice is bad. Typing instead. {Amount}. {Time}. Thank you.

**OrderWindow** · phone text · v6

- {Amount}. Gate's open {WindowStart} to {WindowEnd}. Catch me inside that.

**Declined** · phone text · v6

- Ride's closed. Understood. I'll come round again.
- All right. Don't sell what you haven't got.
- No bag. Got it. Thanks for saying it straight.
- Fine. I'll wait for the next one. Standing's no trouble.

**OfferTakes** · phone text · v6

- Small one's fine. I'll take it. Same time, chief.
- That'll hold me. Time still stands. Watch your step.
- Yes to that. Light load, fine. Use the handrail.

**OfferWaits** · phone text · v6

- I'll wait, chief. Want it whole. No harm done.
- Not this one. Next full one. Stay buckled in.
- Staying in line. Text when full. Mind that cord.

**DoorHello** · at the door · v6

- Two bangs. That's me. Safe to open.
- Midge. Fingers clear of that chain.
- It's Midge. No, I'll stand. Thank you.
- Midge. Top hinge is working loose. Quarter turn does it.
- Just me, chief. One on the stairs. Nobody behind.

**Haggle** · at the door · v6

- {OfferPrice}? Asking once. You say, I'll listen.
- {OfferPrice}. Last ride of the night always went cheaper.
- Would {OfferPrice} go, chief? It's counted and in my hand.

**MetInMiddle** · at the door · v6

- {MiddlePrice}. Halfway up. Good view from there. Done.

**HeldPays** · at the door · v6

- Full price. Right. No arguing with the height stick.

**HeldLeaves** · at the door · v6

- Not this time, then. Shut that easy. Mind your fingers.

**TooExpensive** · at the door · v6

- {Price}. I'm not tall enough for that one. Next rider.

**Thanks** · at the door · v6

- Count's straight. You could run a gate.
- Thanks, chief. Lock it after me. Both locks.
- Thank you. You looked before you opened. Good.
- That's all of it. Thanks. Get something to eat.
- Obliged. Shut it behind me. Drafts get in.

**LightBag** · at the door · v6

- {Weight}. Paid for {BagWeight}. That's a bolt missing.
- Hand says light. Weigh it again. I'll wait.
- It's under. Don't let it go out like that, chief.

**LightBagHome** · phone text · v6

- {Weight} at home. Paid for {BagWeight}. See your scale sits level.
- Bag's short. Weighed it three times. Telling you so you know.

**HeavyBag** · phone text · v6

- Bag's over. {Weight}. Meant or not, now you know.
- You put extra in. If that's a mistake, I'll walk it back up.

**NoAnswer** · phone text · v6

- Banged twice. Waited. Banged twice. Going down now.
- No answer. Left your mat straight. It was a trip hazard.
- I was up. You weren't. Stairs are fine. I'm fine.

**Waiting** · phone text · v6

- At your door. Not banging again. People sleep.

**GaveUp** · phone text · v6

- Going down. Wind's at fifteen. You all right in there?

**Tip** · at the door · v6

- Keep that. Buy oil. Your chain squeals.
- Extra's yours, chief. Gate hand gets a bit.

**BadBatch** · phone text · v6

- Pull that batch. All of it. Chest's gone tight. Check the jars now.

**StopsTexting** · phone text · v6

- Midge. I'm stepping off here. Wind's at twenty. Keep your chain on. Look after yourself.

**WhileOut** · phone text · v6

- Wind's thirty, gusting. Shut your window. Anything on the sill, bring it in.
- Saw a tarp tied off with a bow. Redid it. Couldn't walk past.

**Thanks_Again** · at the door · v6

- Same as last time. Dead on. That's how nothing comes loose.

**Push_ShortOnCash** · at the door · v6

- I'm light till I'm paid. {OfferPrice}. Telling you straight.

**Push_Regular** · at the door · v6

- Frequent rider. Know your stairs by feel. {OfferPrice}?

**Push_LooksSmall** · at the door · v6

- Looks small. Wouldn't clear the height line. {OfferPrice}?

**Push_LastWasLight** · at the door · v6

- Last one ran under. Not making noise. {OfferPrice} squares it.

**Push_NotAsGood** · at the door · v6

- Not the same as last one. Smell's thinner. {OfferPrice}, chief?

**Push_RoundBills** · at the door · v6

- Belt's out of coins. Tens only. {OfferPrice}?

**ThinBag** · at the door · v6

- One rider in a six-seat car. {OfferPrice} for who's aboard.

**NoExtra** · at the door · v6

- No. What I said. You never overload a car.

**GotDiscount** · at the door · v6

- That's a yes? Good. Thank you. Watch that step.

**Push_ShortOnCashText** · phone text · v6

- Counted up. I'm under. {OfferPrice} before I climb?

**Push_RegularText** · phone text · v6

- Been up plenty. Never missed a step. Would you do {OfferPrice}?

**Push_LastWasLightText** · phone text · v6

- One more thing. Last bag was light. {OfferPrice} levels it.

**PushMetInMiddle** · phone text · v6

- {MiddlePrice}. Split it. Balanced load. See you at the door.

**PushHeldPays** · phone text · v6

- Price holds. Fine. Good if something does. See you shortly.

**PushHeldLeaves** · phone text · v6

- Passing on this one. Nobody's fault. Latch your door.

**LowQuality** · phone text · v6

- Not complaining. Reporting. This batch is weak.

**OrderAfterLightBag** · phone text · v6

- {Amount}, {Time}. Last one was under. Set your scale level first.

**OrderAfterLate** · phone text · v6

- {Amount}, {Time}. I'm allowing five extra for your door.

**OrderAfterGoodBag** · phone text · v6

- That was a good one. I don't say that much. {Amount}, {Time}?

**OrderAfterPriceRise** · phone text · v6

- Seen the new price. Tickets went up too. {Amount}, {Time}.

**DoorAfterLightBag** · at the door · v6

- Midge. Watching the scale this time. Nothing personal.

**DoorAfterLate** · at the door · v6

- Midge. Banged louder this time. In case you missed it.

**DoorAfterGoodBag** · at the door · v6

- It's Midge. That last one was sound. Tight as a new bolt.

**Order_Wary** · phone text · v6

- {Amount}. {Time}. Weigh it where I can see, please.

**Order_Loyal** · phone text · v6

- {Amount}, {Time}, chief. Bringing something for that hinge.

**DoorHello_Wary** · at the door · v6

- Midge. Money's here. Bag where I can see it.

**DoorHello_Loyal** · at the door · v6

- Midge. Leave the chain on, even for me. That's it.

**Thanks_Wary** · at the door · v6

- Thanks. I'll go over it before it goes anywhere.

**Thanks_Loyal** · at the door · v6

- Thanks, chief. I'd trust you with the last car of the night.

**LightBag_Wary** · at the door · v6

- Light again. {Weight}. Can't pass that. Fix it.

**LightBag_Loyal** · at the door · v6

- Bit light. Not like you. You getting any sleep?

**HeavyBag_Wary** · phone text · v6

- Weighed it. It's over. I noticed. All right, then.

**OrderAfterLightBag_Wary** · phone text · v6

- {Amount}, {Time}. I'll have my own count. Make yours match.

**OrderAfterLightBag_Loyal** · phone text · v6

- {Amount} at {Time}. Last was light. Everybody drops a washer once.

**DoorAfterLightBag_Wary** · at the door · v6

- Midge. Show me the bag. Then the money. That order.

**DoorAfterLightBag_Loyal** · at the door · v6

- It's Midge. Last one ran light. No fuss. Just look twice.

**OrderAfterGoodBag_Wary** · phone text · v6

- That one was right. {Amount}, {Time}. Same again, exactly.

**OrderAfterGoodBag_Loyal** · phone text · v6

- Best in a long while, chief. {Amount}, {Time}. Change nothing.

**OrderAfterSample** · phone text · v6

- Tried the free one. It passes. {Amount}, {Time}. Paying.

**OrderAfterSample_Wary** · phone text · v6

- Free has hooks in it. Tried it anyway. {Amount}, {Time}.

**OrderAfterSample_Loyal** · phone text · v6

- That little one held up fine. {Amount} at {Time}. I've got cash.

**DoorAfterGoodBag_Wary** · at the door · v6

- Midge. Last one passed. Don't get careless on me.

**DoorAfterGoodBag_Loyal** · at the door · v6

- Midge. Good one last time. Slept right through the trains.

**OrderAfterLate_Wary** · phone text · v6

- {Amount}, {Time}. Open quick. Standing on a landing gets noticed.

**OrderAfterLate_Loyal** · phone text · v6

- {Amount} at {Time}. Take your time. I'll look over your hinges.

**DoorAfterLate_Wary** · at the door · v6

- Midge. Quick as you like. A landing's no place to stop.

**DoorAfterLate_Loyal** · at the door · v6

- It's Midge. No rush. I've stood in worse wind.

**OrderAfterMissed** · phone text · v6

- Missed you. {Amount}, {Time}. I'll bang harder.

**OrderAfterMissed_Wary** · phone text · v6

- {Amount}, {Time}. Only say yes if somebody's going to open.

**OrderAfterMissed_Loyal** · phone text · v6

- You weren't in. Not like you. All right? {Amount}, {Time}.

**DoorAfterMissed** · at the door · v6

- Midge. Going round again. Anybody aboard?

**DoorAfterMissed_Wary** · at the door · v6

- Midge. I hear floorboards. Open up or say no.

**DoorAfterMissed_Loyal** · at the door · v6

- It's Midge. Had me counting heads. Good to see yours.

**OrderAfterNoReply** · phone text · v6

- Nothing came back. Asking again. {Amount}, {Time}?

**OrderAfterNoReply_Wary** · phone text · v6

- Didn't hear from you. One word does it. {Amount}, {Time}?

**OrderAfterNoReply_Loyal** · phone text · v6

- Heard nothing. You're a missing rider till I do. {Amount}, {Time}?

**OrderAfterPriceRise_Wary** · phone text · v6

- {Amount}, {Time}. Price went up. Weight better not go down.

**OrderAfterPriceRise_Loyal** · phone text · v6

- {Amount}, {Time}. New price is all right. Put some by for a deadbolt.

**OrderAfterSentAway** · phone text · v6

- Got waved off. Fine. Your gate. {Amount}, {Time}?

**OrderAfterSentAway_Wary** · phone text · v6

- {Amount}, {Time}. If it's a no, say before I'm up four flights.

**OrderAfterSentAway_Loyal** · phone text · v6

- You shut up shop last time. Bad night? {Amount}, {Time}, if you're able.

**DoorAfterSentAway** · at the door · v6

- Midge. Gate open today, or do I head down?

**DoorAfterSentAway_Wary** · at the door · v6

- Midge. Money's out. Do I put it away again?

**DoorAfterSentAway_Loyal** · at the door · v6

- It's Midge. Bad night, say the word. I'll go quiet.

**OrderAfterWorseBag** · phone text · v6

- {Amount}, {Time}. Last one wasn't up to your mark. Check this one.

**OrderAfterWorseBag_Wary** · phone text · v6

- {Amount}, {Time}. Last bag was poor. Look hard before you hand it over.

**OrderAfterWorseBag_Loyal** · phone text · v6

- {Amount}, {Time}. Last was weak. Some nights the motor drags.

**OrderAfterBadBatch** · phone text · v6

- That last bag got in my chest. {Amount}, {Time}. Different jar.

**OrderAfterBadBatch_Wary** · phone text · v6

- {Amount}, {Time}. Not that batch. Inspect it first, top to bottom.

**OrderAfterBadBatch_Loyal** · phone text · v6

- Chest's cleared. {Amount}, {Time}. Give the jar a hard look for me.

**DoorAfterBadBatch** · at the door · v6

- Midge. Cough's quit. Voice is same as before. That's not yours.

**DoorAfterBadBatch_Wary** · at the door · v6

- Midge. Hold it to the light. All sides.

**DoorAfterBadBatch_Loyal** · at the door · v6

- It's Midge. Good crews miss things. We'll look at it together.

**HighQuality** · phone text · v6

- Top car, motor off, nobody talking. That's what this batch is.

**NewProduct** · phone text · v6

- {ProductName}. That's new. Been checked over? Put me down to try it.

**RoomNoticed** · at the door · v6

- Something's different in there. Good. Is it bolted down?

**BudLeafy** · at the door · v6

- Lot of leaf on that. I'm paying for flower, chief.

**BudLoose** · at the door · v6

- Soft. Pale. Gives when I squeeze. Nothing holding it together.

**BudBurnt** · at the door · v6

- Tips are brown. Snaps off. Something sat too hot.

**BudNoSmell** · at the door · v6

- Gone to crumbs. Can't smell it past my own mints.

**BudRefused** · at the door · v6

- No. Gray fuzz. Smells like wet canvas. Pull it. Don't sell that.

**BudSeeded** · at the door · v6

- Seeds. See them? Hard little things. That's weight I can't use.

**BudGood** · at the door · v6

- Oh. Smell that. Tight and sticky. That's sound work.

**BudWorthLess** · at the door · v6

- Not at that price. {OfferPrice}. Look at it yourself.

**BudWeak** · phone text · v6

- Gave it an hour. Never left the ground.

**BudSleepy** · phone text · v6

- Heavy one. Caught myself eyeing a chair. Didn't use it.

**BudHarsh** · phone text · v6

- Rough going down. Not much throat left to spare, chief.

**BudUncured** · phone text · v6

- Does the job. Scratches some. Like new rope.

**BudSmooth** · phone text · v6

- Smooth all the way round. No jolts. No cough.

**BudSeeded** · phone text · v6

- Heard a pop. Then another. Stand clear. Seeds in that bag.

**BudGreat** · phone text · v6

- Smells right. Goes down easy. Passed every check, chief.

**BudAiry** · at the door · v6

- Half of this is air. Little leaves poking out the middle. Five of them.

**BudJarDamp** · at the door · v6

- Sharp. Stings, like the back of a pony truck. No fuzz yet. Check it.

**BudOverfed** · phone text · v6

- It crackles and spits. Tastes like sucking a bolt.

**BudUsual** · phone text · v6

- Same as always. Good. Same is what you want.

**BudUnderpriced** · at the door · v6

- {Price}? You're under, chief. Would've paid over. Bag's mine now.

**Personal** · at the door · v6  
*Step 1 of 6, tell: the tattoo. At the door after a good sale, once, in order.*

- That's the wheel. Back of my hand. Sixteen cars. Real one had eighteen. Ask me another time.
- No, I'll keep it on. Always do. Might have to leave quick.
- Room eleven, the Palomar. I do the sheets upstairs. You learn who's in. You learn who's not all right.
- Those other two cars. Ran out of hand. That's all it was. I let people think worse.
- They're only late. Seasons run long. Nobody'd put that wheel up without me on the gate.
- Wheel's up. Across the river. See it from the ice machine. Nine nights now. Eighteen cars. I count them.

**PersonalRare_LateNight** · at the door · v6  
*LateNight*

- Late, this. Last ride's always the quiet one. Best riders, though. They look out, not down.

**PersonalRare_RentDay** · at the door · v6  
*RentDay*

- Rent day. Pay that first. A roof's a safety bar, chief.

**PersonalRare_OwnHarvest** · at the door · v6  
*FirstHarvestSold*

- Built it from the ground up. Kept it standing. That's rigging, chief. That's all rigging is.

**OrderStepUp_Half** · phone text · v6  
*The first time they ask for a half, after two fair bags in a row.*

- {Amount}, {Time}. Four doors on my landing want in. I've got their money. Every name. Every dollar.

**OrderStepUp_Ounce** · phone text · v6  
*The first time they ask for an ounce, after two fair bags in a row.*

- {Amount}, {Time}. Whole upstairs wants on. Two to a room. I've got a line again, chief.

**OrderStepDown** · phone text · v6  
*After a thin bag they noticed: one size smaller than last time.*

- {Amount} this time. {Time}. Last one ran short. Had to turn a rider away. Don't like doing that.

**Sharing_Half** · at the door · v6  
*Who a half is for: four doors on the upstairs landing of the Palomar. Taking the bag, once.*

- Nine, ten, twelve, fourteen. That's the four doors. No thirteen. There's never a thirteen.

**Sharing_Ounce** · at the door · v6  
*Who an ounce is for: the whole upstairs of the Palomar. Taking the bag, once.*

- I take it round myself. Bang twice. Count them in, count them out. Nobody rides alone.

**AskedTooMuch** · at the door · v6  
*Asked more than their most: they name their usual price*

- Too tall for me. {OfferPrice} gets on the ride.

## Words the game fills in

- **{Amount}** How much the customer wants, as a bag count or weight. *From: the order.*
- **{BagWeight}** What one bag should weigh. *From: DT_PackageSizes.*
- **{Bribe}** What Sal wants to forget the closet. *From: DT_GameRules.*
- **{BuybackPrice}** What Plumber pays for the whole harvest. *From: the harvest weight times ContactBuysPerGramUSD in DT_GameRules.*
- **{Customer}** The name of the regular a note or a calendar line is about. *From: DisplayName in DT_Customers (version 3).*
- **{DaysSurvived}** Days played before the ending. *From: the clock.*
- **{Debt}** What Ash owes Plumber for the front. *From: FrontedDebtUSD in DT_GameRules.*
- **{DebtDueDay}** The day the debt is due. *From: DT_GameRules.*
- **{DebtLate}** The debt plus the late charge. *From: DT_GameRules.*
- **{EvictionDeadline}** The day Ash has to be out. *From: DT_Bills.*
- **{GraceDay}** The last day late rent is accepted. *From: DT_Bills.*
- **{HarvestGrams}** What the finished harvest weighed, in grams. *From: the harvest.*
- **{HungFor}** How long it hung, with its unit, such as 13 hours. *From: the harvest.*
- **{InGlass}** How long it has been in a jar, with its unit, such as 9 hours or 2 days. *From: the harvest.*
- **{InspectionDay}** The day of the building inspection. *From: the event that announces it.*
- **{JarAtEnd}** What was left in the jar when the last day ended, after any rent. *From: CashAtEnd in the economy's day ledger.*
- **{LastDay}** The last day of the demo. Its ending comes the next morning. *From: DemoLengthDays in DT_GameRules.*
- **{LateFee}** Pruitt's late fee. *From: DT_Bills.*
- **{LessonPrice}** What Denise charges for a lesson over the phone. *From: LessonCostUSD in DT_Contacts (version 4).*
- **{MemoryMinutes}** How many minutes the regular stood outside the last time they were kept waiting. *From: the detail of the memory the line is about (version 3).*
- **{MemoryWeight}** What the bag a regular still remembers weighed. *From: the detail of the memory the line is about (version 3).*
- **{MiddlePrice}** Halfway between the player's price and the customer's offer. *From: the haggle.*
- **{MovingUpSavings}** What has to be left in the jar after the last day for the moving-up ending. *From: MovingUpSavingsUSD in DT_GameRules.*
- **{OfferPrice}** The customer's counter-offer. *From: the customer's row in DT_Customers.*
- **{OnDay}** The day of the run a line is about, as a number: when a plant was sown or cut, a branch hung or a jar filled. *From: the plant, the drying line or the jar.*
- **{Owed}** What a regular owes for bags on the book. *From: the regulars' credit (version 3).*
- **{PackageFee}** What Plumber pays for holding the box. *From: DT_GameRules.*
- **{PerGram}** What that harvest sold for, per gram, as money. *From: the harvest's tally.*
- **{PlayerName}** The player character's name: Ash unless the player picks another. *From: The character card (version 5); Ash until then.*
- **{PowerCharge}** What Pruitt adds to rent for the electric bill. *From: DT_Bills.*
- **{PowerIncrease}** How much the electric bill went up, as a percent. *From: DT_Bills.*
- **{Price}** The player's asking price for this order. *From: the price set on the phone.*
- **{PriceHigh}** The top of the usual street price for a bag. *From: DT_Customers.*
- **{PriceLow}** The bottom of the usual street price for a bag. *From: DT_Customers.*
- **{ProductName}** The name on the bag: the strain's own, or the one the player gave a cross they bred. Product from the stash jar in the closet is always Plumber's Choice: version one's free 8 g, and Plumber's fronted ounce from version 4. *From: DisplayName in DT_Seeds, or the naming box for a cross.*
- **{Rent}** Weekly rent. *From: Rent in DT_Bills.*
- **{RentDay}** The day of the week rent is due. *From: DT_Bills.*
- **{RentIncrease}** How much rent goes up after Pruitt sees something new. *From: DT_Bills.*
- **{RentOwed}** Rent owed at eviction, with fees. *From: the rent system.*
- **{StrainName}** The name on a seed packet. *From: DisplayName in DT_Seeds.*
- **{Time}** A time of day, such as 8 p.m. *From: the order or event.*
- **{TimesAired}** How often a jar's lid has been off, such as once or 3 times. *From: the jar.*
- **{VisitorsToday}** How many people knocked today. *From: the heat system.*
- **{Weight}** What the bag actually weighed. *From: the scale.*
- **{WhichBud}** Which bud a place holds, such as Plumber's branch or your first harvest. *From: the harvest.*
- **{WindowEnd}** End of the customer's meeting window. *From: the order (version 3).*
- **{WindowStart}** Start of the customer's meeting window. *From: the order (version 3).*
