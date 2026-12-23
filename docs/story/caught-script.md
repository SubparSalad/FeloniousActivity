# Felonious Activity: the arrest and court script

*Made by `python3 Tools/story.py build` from [DT_CaughtScenes](../../Data/Story/DT_CaughtScenes.csv), [DT_CaughtLines](../../Data/Story/DT_CaughtLines.csv) and [DT_CaughtCast](../../Data/Story/DT_CaughtCast.csv). Don't edit this file: change the tables and run the build again.*

Everything said in stage 2 from the first sign that somebody's asking about the player to the last day of a sentence. The story it tells, and why, is [the arrest and court story](caught-story.md). **Smallest** marks what the first, four-week build of it needs, and **full** the rest of stage 2. Words in braces, like {RentDay}, are filled in by the game.

| Build | Scene lines | Single lines |
| --- | --- | --- |
| Stage 2, smallest | 210 | 78 |
| Stage 2, full | 273 | 61 |
| Stage 3, full | 20 | 4 |

## New people

**Ms. Abara**, 36 · `Defender`  
The public defender. Free, good at the job, and carrying this file under six others. What she hasn't got is time.  
*Quick, exact and kind. Says the hard part first. Signs texts "- R.A." and does her best thinking on the bus.*

**Mr. Loring**, 58 · `HiredLawyer`  
The lawyer the player can pay for. Better odds, more questions, a clean desk.  
*Unhurried, courteous, a little vain. Long sentences that land on their feet. Every joke is about the bill.*

**Hollis**, 66 · `Investigator`  
The lawyers' investigator. Knocks on the neighbors' doors so the player doesn't have to, because the player isn't allowed to.  
*Mild and patient. Thirty years on the census. Reports what people said, and what they were cooking.*

**Detective Pike**, 49 · `Detective`  
Wrote the file. Fair, patient, and still working. Not a villain: the player and Pike are reading the same pages from two sides of the table.  
*Soft, friendly, exact. Means the kindness and writes down the answer. Holds a coffee without drinking it.*

**Judge Whitlow**, 61 · `Judge`  
Sets the bail by video, rules on the weak spots and reads the sentence.  
*Dry, brisk, humane. Does the arithmetic out loud. Half a second behind her own picture.*

**Grant Sewell**, 44 · `Prosecutor`  
The county prosecutor's office. Makes the offers, and isn't cruel about any of it.  
*Overworked and plain. Talks like someone with eleven other folders. Honest about what he won't tell you.*

**Dot**, 55 · `BookingClerk`  
The booking clerk at Corvale County Jail: the tray, the prints, the photo, the phone and the bag at the end.  
*Flat, funny, unshockable. Names every object out loud. Kinder than she sounds.*

**Norris**, 63 · `CellQuiet`  
The quiet one in the holding cell. In for parking tickets. Gives the best advice in the building if somebody sits down next to him.  
*Slow, short, worth waiting for. Never asks what anybody did.*

**Denny**, 28 · `CellFriendly`  
The friendly one in the holding cell. He's fishing for a story he can trade.  
*Cheerful, quick, always one question too many. Sounds like Mitch on purpose.*

**The night desk**, 33 · `NightDesk`  
Answers the public defender's phone all night.  
*Calm and tired. Finds the good news in every number.*

**Maxine**, 59 · `Bondsman`  
Night Heron Bail Bonds. She never sleeps, and she calls every day.  
*Warm, raspy, all business. Calls everybody sweetheart. The friendliness is real and so is the paperwork.*

**Somebody else**, 71 · `WrongNumber`  
Whoever answers when the player misdials the one call.  
*Gentle and pleased to be rung. Making soup.*

**Officer Lusk**, 52 · `CheckInOfficer`  
Check-ins and probation. Ninety cases, and usually the wrong folder.  
*Cheerful, distracted, encouraging. Very interested in a boat that doesn't exist.*

**Gene**, 57 · `ClassLeader`  
Runs the evening class and the first-offender program.  
*Relentlessly positive. Exclamation marks. Claps.*

**Murray**, 50 · `BunkNeighbor`  
Lends soup in county jail, two for one.  
*Pleasant and patient, like a shopkeeper. Never threatens. He just keeps standing there.*

**The one from 2C**, 41 · `BlockFace`  
Somebody from the Halcyon who turns up in county with news from home. It may be true.  
*Fast, friendly, a bit too well informed.*

**County fines office**, 38 · `FinesOffice`  
Calls when a part of a fine is late.  
*Polite and reading from a card.*

## Scenes

Scenes that start on the same event play one after the other, in this order. **▸** marks a choice the player picks; **→** jumps to a numbered line. A scene plays again on a later arrest unless it says **once**.

**The signs are different.** On a `Case.Whisper.` event only one scene plays: the first one here that fits, from somebody who's still around, that hasn't played for 28 days. If none is left, nothing comes.

### Asking_Lenny

*smallest · phone text · on `Case.Whisper.AskingAround`*

> *Nobody ever says who was asking. A false sign plays the same words as a true one, so no line here can know it was the police.*

**Lenny:** Somebody at the bus stop asked me if you are a nice person. I said very - Lenny

**Lenny:** Then I thought, who asks that - Lenny


### Asking_DoreenWarm

*smallest · at the door · on `Case.Whisper.AskingAround` · only if `Doreen.Friend`*

> *Three polite knocks, in the evening. Sergeant is under one arm and looks at the stairs the whole time.*

**Doreen:** It's only me, dear. Somebody rang my bell about you. Very polite. I don't care for very polite.

- ▸ *What did they ask?* → `02`
- ▸ *Who was it?* → `03`
- ▸ *Thank you, Doreen* → `04`

`02` **Doreen:** What you do all day. I said you're always very tired. I say that about everybody. It's always true.

`03` **Doreen:** They didn't leave a card. People leave a card, or they leave a feeling.

`04` **Doreen:** I didn't do anything. I only talked about my hip until they had to go.


### Asking_DoreenCold

*smallest · paper note · on `Case.Whisper.AskingAround` · only if `Doreen.Cold`*

> *Slid under the door on the back of an envelope.*

**Doreen:** 4B. Somebody asked me which door is yours. I said it's the one with the number on it. - D.


### Asking_DoreenNew

*smallest · paper note · on `Case.Whisper.AskingAround` · only if `Doreen.Stranger`*

> *Slid under the door on flowered stationery.*

**Doreen:** 4B. Somebody in a good coat asked me what you're like, and I had nothing to tell them. I found that embarrassing for both of us. I'm in 4A. - D.


### Asking_Kai

*smallest · phone text · on `Case.Whisper.AskingAround`*

**Kai:** ok so a person asked me if i know anybody in your building

**Kai:** i panicked and said lenny. lenny doesn't even live there

**Kai:** they wrote down lenny

- ▸ *What did they look like?* → `04`
- ▸ *Good work* → `05`

`04` **Kai:** like somebody's uncle at a wedding. the uncle who drove

`05` **Kai:** thank you. i was so calm. i dropped my taco


### Asking_Pruitt

*smallest · phone text · on `Case.Whisper.AskingAround`*

**Mr. Pruitt:** 4B. A PERSON ASKED ME IF YOU PAY ON TIME. I SAID ASK ME ON {RentDay}. -MGMT


### Asking_Nadia

*smallest · phone text · on `Case.Whisper.AskingAround`*

**Nadia:** I was asked about your building today. I said it has stairs. I thought you should know that I was asked.


### Car_Window

*smallest · a thought, shown as a subtitle · on `Case.Whisper.SameCarTwice`*

> *At the window. A plain dark car stands across the street for two nights running, whether or not anybody looks. It's never the patrol car. If the player hasn't looked out by bedtime, the next scene of this sign comes instead, so nobody misses it.*

**Ash:** That car was there last night. Same spot. I know every car on this street. There are six, and that isn't one.


### Car_Lenny

*smallest · phone text · on `Case.Whisper.SameCarTwice`*

**Lenny:** There is a car across from your building with very clean tires. I know tires - Lenny

**Lenny:** It was there yesterday too. Nobody on that street has clean tires. I mean that kindly - Lenny


### Car_DoreenWarm

*smallest · paper note · on `Case.Whisper.SameCarTwice` · only if `Doreen.Friend`*

> *Slid under the door on flowered stationery.*

**Doreen:** 4B. The dark car across the street isn't anybody's. I've asked everybody. Sergeant has looked at it for two days, and he says it blinked first. - D.


### Car_DoreenCold

*smallest · paper note · on `Case.Whisper.SameCarTwice` · only if `Doreen.Cold`*

**Doreen:** 4B. There's been a car across the street for two nights. It isn't here for me. I'd know. - D.


### Car_DoreenNew

*smallest · paper note · on `Case.Whisper.SameCarTwice` · only if `Doreen.Stranger`*

**Doreen:** To 4B. Does the dark car across the street belong to a friend of yours? It's been there two nights. I'm in 4A. I only like to know. - D.


### Car_Kai

*smallest · phone text · on `Case.Whisper.SameCarTwice`*

**Kai:** theres a car across from your building thats been there since yesterday

**Kai:** i waved at it

**Kai:** it didn't do anything. it's a car. but it didn't do anything in a WEIRD way


### Car_Nadia

*smallest · phone text · on `Case.Whisper.SameCarTwice`*

**Nadia:** The same dark car has been opposite your building two nights running. I walked past it at the same speed both times. I suggest you do that too.


### Records_Bill

*smallest · a thought, shown as a subtitle · on `Case.Whisper.RecordsPulled` · only if `Case.Has.UtilityRecords`*

> *Looking at the power bill on the table. The line is really printed on it from today. If the player has no bill to look at, or never looks, the next scene of this sign comes instead.*

**Ash:** There's a new line at the bottom of the power bill. "Copy sent." It doesn't say who to.


### Records_Pruitt

*smallest · phone text · on `Case.Whisper.RecordsPulled` · only if `Case.Has.UtilityRecords`*

**Mr. Pruitt:** 4B. SOMEBODY WANTED TO SEE YOUR POWER BILLS. THE POWER COMPANY ASKED ME IF THAT'S NORMAL. IS THAT NORMAL. -MGMT

- ▸ *It's normal* → `02`
- ▸ *Who wanted them?* → `03`

`02` **Mr. Pruitt:** I DON'T THINK IT IS. BUT NOW I'VE ASKED. -MGMT

`03` **Mr. Pruitt:** THEY DIDN'T SAY. THEY SAID PLEASE. I DIDN'T LIKE IT. -MGMT


### Records_Nadia

*smallest · phone text · on `Case.Whisper.RecordsPulled` · only if `Case.Has.UtilityRecords`*

**Nadia:** Do you keep your power bills? You should. It's awkward when somebody else has a better set.


### Records_DoreenBins

*smallest · paper note · on `Case.Whisper.RecordsPulled` · only if `Case.Has.TrashPull`*

> *The same note whatever she thinks of the player. She would tell anybody this.*

**Doreen:** 4B. Somebody took one bag out of the bins this morning and left all the others. In thirty-one years I've never seen anybody choose. - D.


### Records_PruittBins

*smallest · phone text · on `Case.Whisper.RecordsPulled` · only if `Case.Has.TrashPull`*

**Mr. Pruitt:** 4B. THE TRUCK CAME AND THE BIN WAS ALREADY LIGHT. NOBODY STEALS TRASH FROM MY BUILDING WITHOUT ASKING. -MGMT


### Records_LennyBins

*smallest · phone text · on `Case.Whisper.RecordsPulled` · only if `Case.Has.TrashPull`*

**Lenny:** Two people were at your bins very early. They said good morning - Lenny

**Lenny:** I started at five for thirty years. The men who take the trash do not say good morning - Lenny


### Keen_Thought

*smallest · a thought, shown as a subtitle · on `Case.Whisper.NewCustomerTooKeen`*

> *Right after Mitch leaves with a bag. If he has stopped coming, the next scene of this sign comes instead. Nobody ever says his name, or what he is.*

**Ash:** Everybody I sell to talks about themselves. He only ever asks.


### Keen_Mitch

*smallest · phone text · on `Case.Whisper.NewCustomerTooKeen`*

> *He answers at once, at any hour.*

**Mitch:** hey buddy!! quick one. if somebody needed ten times the usual, is that a phone call or is that like a meeting

- ▸ *Who needs ten times the usual?* → `02`
- ▸ *(Leave it)* → ends

`02` **Mitch:** nobody! me! i just like knowing how things work!! warehouses!!


### Keen_DoreenWarm

*smallest · paper note · on `Case.Whisper.NewCustomerTooKeen` · only if `Doreen.Friend`*

**Doreen:** 4B. One of your visitors asked me how many rooms you've got. He held the door for me, so I gave him a long answer about my hip instead. - D.


### Keen_DoreenCold

*smallest · paper note · on `Case.Whisper.NewCustomerTooKeen` · only if `Doreen.Cold`*

**Doreen:** 4B. One of your visitors counts the doors on his way out. So do I, but I live here. - D.


### Keen_DoreenNew

*smallest · paper note · on `Case.Whisper.NewCustomerTooKeen` · only if `Doreen.Stranger`*

**Doreen:** 4B. One of your visitors introduced himself to me on the stairs and asked how I like the building. You and I have never said a word. I'm in 4A. - D.


### Keen_Lenny

*smallest · phone text · on `Case.Whisper.NewCustomerTooKeen`*

**Lenny:** A friendly fellow bought me a sandwich and asked how much you keep in there. It was a good sandwich - Lenny

**Lenny:** I said I only know about the door. Then he didn't want his half - Lenny


### Keen_Kai

*smallest · phone text · on `Case.Whisper.NewCustomerTooKeen`*

**Kai:** some guy asked me who YOUR guy is

**Kai:** i said you're the guy. he said no but who's above you

**Kai:** i said 5B


### Friend_Kai

*smallest · phone text · on `Case.Whisper.FriendOnTheForce`*

> *The only sign that is never false, from the people who are wrong most often. It comes on the morning a judge has signed something, so there is one day left.*

**Kai:** ok so my cousin fills the vending machines at the sheriff's office

**Kai:** he says there's a paper on a desk with a judge's name on it and your street

**Kai:** he ALSO said the bridge was closing in march and that turned out to be a dream he had. so idk

- ▸ *Which street exactly?* → `04`
- ▸ *Did he say when?* → `05`

`04` **Kai:** tallow. or taylor. he was carrying a lot of chips

`05` **Kai:** he said they asked him to fill the coffee one early tomorrow. he was mad about it


### Friend_DoreenWarm

*smallest · at the door · on `Case.Whisper.FriendOnTheForce` · only if `Doreen.Friend`*

> *Three polite knocks, quieter than usual.*

**Doreen:** Only me, dear. My niece answers the phones for the county. She says somebody on this street has visitors in the morning.

- ▸ *Is she sure?* → `02`
- ▸ *Thank you for telling me* → `03`

`02` **Doreen:** She's hardly ever right. In the spring they were coming for the man in 3C. It turned out he'd ordered a ladder.

`03` **Doreen:** I'm not telling you anything, dear. I'm telling you about my niece.


### Friend_DoreenCold

*smallest · paper note · on `Case.Whisper.FriendOnTheForce` · only if `Doreen.Cold`*

**Doreen:** 4B. I've set my alarm for half past five. I wouldn't want to miss anything. - D.


### Friend_DoreenNew

*smallest · paper note · on `Case.Whisper.FriendOnTheForce` · only if `Doreen.Stranger`*

**Doreen:** 4B. My niece answers the phones for the county. She says somebody on this floor has visitors in the morning. It won't be me. I'm never that lucky. I'm in 4A. - D.


### Friend_Pruitt

*smallest · phone text · on `Case.Whisper.FriendOnTheForce`*

**Mr. Pruitt:** 4B. THE COUNTY CALLED ABOUT MY FRONT DOOR. THEY ASKED IF IT STICKS. IT'S STUCK SINCE 1998. WHY DOES THE COUNTY CARE. -MGMT


### Friend_Lenny

*smallest · phone text · on `Case.Whisper.FriendOnTheForce`*

**Lenny:** A fellow I know from the buses drives for the county now. He has to be up at five tomorrow - Lenny

**Lenny:** He thinks it's a parade. I looked, and there is no parade - Lenny


### Raid_Morning

*smallest · a thought, shown as a subtitle · on `Case.Search.Started` · only if `Case.Searched.Never`*

> *Stage 2's search, on a judge's warrant. It wakes a sleeping player and there are no thirty seconds. Gray light, the hallway's tubes on, blue and red turning slowly on the ceiling. Kept at news level: no tactics, no procedure. The evening version, Deputy\_Raid, is the demo's.*

**Ash:** Six in the morning. That isn't a knock. That's a lot of knocks.

**Deputy Coombs:** Corvale County Sheriff's Office! It's Coombs, 4B. We have a warrant. Open the door, please.

- ▸ *(Open the door)* → `04`
- ▸ *What time is it?* → `03`

> *The door opens after this too.*

`03` **Deputy Coombs:** Six. I didn't pick it.

`04` **Deputy Coombs:** Morning, 4B. Hallway, please. Take a blanket. We're going to be here a while.

> *He holds out one sheet of paper. It can be read, now or later: the address, the date, what they may look for and a signature.*

**Deputy Coombs:** That's your copy. It says what we can look for, and who said we could.

- ▸ *(Read it)* → `06`
- ▸ *Can I put some socks on?* → `07`

`06` **Ash:** A judge read about my door. She had to spell Halcyon.

`07` **Deputy Coombs:** I'll wait for socks.


### Raid_MorningAgain

*smallest · a thought, shown as a subtitle · on `Case.Search.Started` · only if `Case.Searched.Before`*

> *The second search in a run, and every one after it. The same morning, shorter.*

**Ash:** Six in the morning. I know that knock. I know all of them.

**Deputy Coombs:** It's Coombs, 4B. There's a new paper. You know where the hallway is.

- ▸ *(Open the door)* → `03`

`03` **Deputy Coombs:** I said the same thing when they gave it to me. Six. Again. Take the blanket.


### Search_Nothing

*smallest · at the door · on `Case.Search.Empty`*

> *They leave as politely as they came. Every drawer stays open.*

**Deputy Coombs:** That's everything. There's nothing here, so I write "nothing," and you sign next to it.

- ▸ *(Sign it)* → `02`
- ▸ *Do you put it all back?* → `03`

`02` **Deputy Coombs:** Thank you. It's the shortest form we have. I don't get to use it much.

→ `04`

`03` **Deputy Coombs:** No. I've never liked that part.

`04` **Ash:** Every drawer I own is open. I own three drawers.


### Search_NothingWarm

*smallest · at the door · on `Case.Search.Empty` · only if `Doreen.Friend`*

> *On her chain, in her robe, as soon as they're on the stairs.*

**Doreen:** I counted them in and I counted them out, dear. Nobody was carrying anything. I nearly clapped.


### Search_NothingCold

*smallest · paper note · on `Case.Search.Empty` · only if `Doreen.Cold`*

**Doreen:** 4B. They came with boxes and they left with the same boxes. I've written that down. I've underlined it. I don't know yet how I feel about it. - D.


### Search_NothingNew

*smallest · paper note · on `Case.Search.Empty` · only if `Doreen.Stranger`*

**Doreen:** 4B. I've now seen you in the hallway at six in the morning in a blanket. I think that counts as meeting. I'm Doreen, in 4A. - D.


### Arrest_Raid

*smallest · a thought, shown as a subtitle · on `Custody.Scene.Arrest` · only if `Arrest.Raid`*

> *Follows Raid\_Morning, once the search is over. The camera stays on the player's own things while strangers pick them up. Nobody is thrown to the floor.*

**Ash:** Six people in one room. It was never built for two.


### Arrest_Door

*smallest · a thought, shown as a subtitle · on `Custody.Scene.Arrest` · only if `Arrest.Door`*

> *Follows Deputy\_Caught.*

**Ash:** He isn't looking at me anymore. He's looking past me.


### Arrest_Warrant

*smallest · at the door · on `Custody.Scene.Arrest` · only if `Arrest.Warrant`*

> *Nobody searched the room. This is the arrest that comes from the sales alone, so the grow is still sitting there behind the player.*

**Deputy Coombs:** It's Coombs, 4B. No thirty seconds this time. I've got a piece of paper with a name on it.

**Deputy Coombs:** {PlayerName}. I had to read it twice. You've always been 4B to me.


### Arrest_Gate

*smallest · face to face · on `Custody.Scene.Arrest` · only if `Arrest.Gate`*

> *Outside county, on the morning the player leaves. Something they sold before court has caught up with them.*

**Deputy Coombs:** Morning, 4B. I've got another piece of paper. I'd sooner have brought it any other day than this one.


### Arrest_Card

*full · at the door · on `Custody.Scene.Arrest` · only if `Arrest.First`*

> *He has the card out and doesn't look at it.*

**Deputy Coombs:** I have to read you this part. I've read it to a lot of people. It works better if you listen to it.

**Deputy Coombs:** You have the right to remain silent. That's the one people forget first.

- ▸ *(Say nothing)* → `03`
- ▸ *It isn't mine* → `04`
- ▸ *Can I put my shoes on?* → `06`

`03` **Deputy Coombs:** That's the one. You'd be surprised how few.

`04` **Deputy Coombs:** "It isn't mine." Okay. I write down everything people say, so I'm writing that down.

**Ash:** It looks worse in his handwriting.

`06` **Deputy Coombs:** Go ahead. That doesn't count as a statement. That's just feet.


### Arrest_CardAgain

*full · at the door · on `Custody.Scene.Arrest` · only if `Arrest.Again`*

**Deputy Coombs:** Here we are, 4B. You know this part. I still have to read it.

- ▸ *(Say nothing)* → `02`
- ▸ *Read it slowly. I missed it* → `03`

`02` **Deputy Coombs:** You've gotten good at that.

> *He does read it slowly. He seems to hear it, too.*

`03` **Deputy Coombs:** ...Nobody's ever asked for it slowly.


### Arrest_HallWarm

*full · at the door · on `Custody.Scene.Arrest` · only if `Doreen.Friend`*

> *She's in the hallway in her robe, holding Sergeant like a clipboard.*

**Doreen:** Mind the door frame, Deputy. That's a person, not a sofa.

**Doreen:** Chin up, dear. I'll see to the lock.


### Arrest_HallCold

*full · a thought, shown as a subtitle · on `Custody.Scene.Arrest` · only if `Doreen.Cold`*

**Ash:** Her peephole goes dark. Then it's light again. She's gone to find a pen.


### Ride_Window

*full · a thought, shown as a subtitle · on `Custody.Scene.Ride`*

> *The first arrest only: DT\_CustodyScenes gives this no minutes later on.*

**Ash:** The van has one small window. My street goes past it like the street's the one leaving.

**Ash:** The radio's on up front. It's a song I like. That's going to be hard on the song.

**Ash:** Somebody's walking a dog. It's that kind of day for them.


### Property_Tray

*full · face to face · on `Custody.Scene.Property` · only if `Arrest.First`*

> *Then her Tray lines, one for each thing the player was really carrying.*

**Dot:** Everything out of your pockets and into the tray. I say it, you nod, I write it down.


### Property_TrayAgain

*full · face to face · on `Custody.Scene.Property` · only if `Arrest.Again`*

**Dot:** Same tray. I mean it, it's the same one. It's got your scratch on it.


### Property_Sheet

*full · face to face · on `Custody.Property.Listed`*

> *The sheet is on the counter, one page, and readable.*

**Dot:** That's the lot. Sign at the bottom.

- ▸ *Read it first* → `02`
- ▸ *(Sign it)* → `03`

`02` **Ash:** It's one page. I read it like it's about somebody else.  
<sub>event `Story.Sheet.Read`</sub>

`03` **Dot:** Quickest signature this week. I'm not saying that's a prize.


### Property_SheetWrong

*full · a thought, shown as a subtitle · on `Story.Sheet.Read` · only if `Case.Paperwork.Gap`*

**Ash:** The bag says 9:40. The sheet says 8:15. One of them's guessing.

> *The rules already know about the gap, and the lawyer finds it for free either way. Reading the sheet lets the player see it first.*

**Dot:** Huh. That's not my handwriting. If I were you, I'd remember that until there was a lawyer in the room.  
<sub>event `Story.Sheet.Wrong`</sub>


### Property_SheetRight

*full · a thought, shown as a subtitle · on `Story.Sheet.Read` · only if `Case.Paperwork.Whole`*

**Ash:** Everything on it is true. That's the worst thing about it.

**Dot:** Nobody reads it. I spend a long time on those. Thank you.


### Prints_Glass

*full · face to face · on `Custody.Scene.Fingerprints` · only if `Arrest.First`*

**Dot:** One finger at a time, slow and even. Don't help me. Everybody helps.


### Prints_GlassAgain

*full · face to face · on `Custody.Scene.Fingerprints` · only if `Arrest.Again`*

> *Two fingers on a later arrest, and no more.*

**Dot:** Just the two today. The machine remembers the other eight. So do I.


### Prints_Done

*full · face to face · on `Custody.Prints.Done` · only if `Arrest.First`*

**Dot:** Ten for ten. That's a steady hand. What did you say you do?

- ▸ *(Say nothing)* → `02`
- ▸ *I'm good with small things* → `03`

`02` **Dot:** Good. I'm only making conversation. You'd be amazed what people tell somebody who's making conversation.

`03` **Dot:** I bet you are. That's not a question I'm meant to ask, and it's not one you're meant to answer. Look at us.


### Photo_Feet

*smallest · face to face · on `Custody.Scene.Mugshot`*

> *Two painted feet on the floor, worn through at the heels.*

**Dot:** Feet on the feet. Face front.

> *The player holds one of four faces for the count.*

**Dot:** On three. Whatever face you pick is the one you're keeping, so have a think.


### Photo_Blank

*smallest · face to face · on `Custody.Photo.Blank`*

**Dot:** Very good. You could be anybody. That's not always a help.


### Photo_Tired

*smallest · face to face · on `Custody.Photo.Tired`*

**Dot:** That's an honest one. I've got a whole wall of those.


### Photo_Smiling

*smallest · face to face · on `Custody.Photo.Smiling`*

**Dot:** You're smiling. You know a judge looks at these. ...No, it's done now. That's you.


### Photo_Sorry

*smallest · face to face · on `Custody.Photo.Sorry`*

**Dot:** You look sorry. That's somebody else's job, deciding if you are.


### Questions_Open

*full · face to face · on `Custody.Scene.Questions` · only if `Arrest.First`*

> *"I want a lawyer" stays on the screen, first, from here to the last question. It isn't one of the choices, so it never moves.*

**Detective Pike:** I'm Detective Pike. That's a folder, this is a coffee, and I've got as long as it takes.

**Detective Pike:** It's three questions. You can have a lawyer any time you like. Hardly anyone asks. I've always wondered about that.  
<sub>event `Custody.Questions.Ready`</sub>


### Questions_OpenAgain

*full · face to face · on `Custody.Scene.Questions` · only if `Arrest.Again`*

**Detective Pike:** You again. Me again. Same three questions, newer folder.  
<sub>event `Custody.Questions.Ready`</sub>


### Questions_One

*full · face to face · on `Custody.Questions.Ready`*

**Detective Pike:** Let's start with an easy one. Who lives in 4B?

- ▸ *Just me* → `02`
- ▸ *Why do you ask?* → `03`
- ▸ *Me and my cousin* → `04`

`02` **Detective Pike:** Just you. Thank you. That's a short line. I like a short line.  
<sub>event `Custody.Answer.Answer`</sub>

→ `05`

> *Then one of the Reveals\_ lines: a dodge shows the strongest thing in the file the player hasn't heard about yet, but never the one the guess is about.*

`03` **Detective Pike:** Fair question.  
<sub>event `Custody.Answer.Dodge`</sub>

→ `05`

`04` **Detective Pike:** A cousin. What's your cousin's name? ...Take your time. I'll leave a gap.  
<sub>event `Story.Lie.Cousin`</sub>

`05` **Ash:** The pen stops. It waits for me.  
<sub>event `Custody.Questions.One`</sub>


### Questions_Two

*full · face to face · on `Custody.Questions.One`*

**Detective Pike:** What do you do for work?

- ▸ *I'm between jobs* → `02`
- ▸ *This and that* → `03`
- ▸ *Deliveries* → `04`

`02` **Detective Pike:** That's hard. I'm sorry. I'd still have to ask what pays the rent.  
<sub>event `Custody.Answer.Answer`</sub>

→ `05`

`03` **Detective Pike:** This and that. I'll tell you why I'm asking.  
<sub>event `Custody.Answer.Dodge`</sub>

→ `05`

`04` **Detective Pike:** Deliveries. Which app? ...Any of them. I've got all four on my phone.  
<sub>event `Story.Lie.Deliveries`</sub>

`05` **Ash:** The coffee hasn't gone down at all.  
<sub>event `Custody.Questions.Two`</sub>


### Questions_Three

*full · face to face · on `Custody.Questions.Two`*

**Detective Pike:** Last one. If I knocked on every door on your floor, what would they tell me?

- ▸ *That I'm quiet* → `02`
- ▸ *Which doors?* → `03`
- ▸ *Nobody ever comes to mine* → `04`

`02` **Detective Pike:** Quiet. I'll write that down as "quiet," in quotation marks.  
<sub>event `Custody.Answer.Answer`</sub>

→ `05`

`03` **Detective Pike:** That's what I'd ask, too.  
<sub>event `Custody.Answer.Dodge`</sub>

→ `05`

`04` **Detective Pike:** Nobody. All right. That's a very exact number.  
<sub>event `Story.Lie.Visitors`</sub>

`05` **Detective Pike:** That's three. You did fine. "Fine" isn't a legal word, so don't lean on it.


### Questions_Lawyer

*full · face to face · on `Custody.Answer.Lawyer`*

> *The folder closes. It's a nice sound.*

**Detective Pike:** Then we're done.

**Detective Pike:** That was the right answer, by the way. I'm not supposed to say so.

**Detective Pike:** Do you want this coffee? I don't drink it. I only hold it.


### Call_Phone

*full · face to face · on `Custody.Scene.PhoneCall` · only if `Arrest.First`*

**Dot:** One call. Your phone's in the tray and the tray's closed, so it'll have to be a number that's in your head.

> *Two numbers are painted on the wall. A sign over the phone: ALL CALLS ARE RECORDED, EXCEPT TO YOUR LAWYER.*

**Ash:** I know everybody's name. I don't know anybody's number.


### Call_PhoneAgain

*full · face to face · on `Custody.Scene.PhoneCall` · only if `Arrest.Again`*

**Dot:** One call. I'd tell you the numbers on the wall, but you've met.


### Call_PublicDefender

*full · phone call · on `Custody.Call.PublicDefender`*

**The night desk:** Office of the Public Defender. You're ninth. That's good. Ninth is good.

- ▸ *Is ninth really good?* → `02`
- ▸ *What do I do until then?* → `03`

`02` **The night desk:** Last night somebody was thirty-first. Ninth gets a person before breakfast.

→ `04`

`03` **The night desk:** Nothing. That's the legal advice. Say nothing, sign nothing, and sleep on your side.

`04` **The night desk:** If you've got nobody else, you've got Ms. Abara. You'll like her. She'll have read it by the time she sits down.


### Call_Bondsman

*full · phone call · on `Custody.Call.Bondsman`*

**Maxine:** Night Heron, we never sleep. How much are they asking, sweetheart, and who's your mother?

- ▸ *They haven't said yet* → `02`
- ▸ *Why my mother?* → `03`

`02` **Maxine:** Then they haven't met you yet. I'll have the paper warm for the minute they do.

→ `04`

`03` **Maxine:** Because people skip out on a judge. Nobody skips out on their mother.

`04` **Maxine:** I'm Maxine. I'll be calling you every day, so you may as well like me.


### Call_Kai

*full · phone call · on `Custody.Call.Kai`*

**Kai:** ok. OK. ok. where's the key

- ▸ *With Mr. Pruitt. Water the tomato* → `02`
- ▸ *With Mr. Pruitt. Water the plant* → `03`
- ▸ *Don't go in. Just get the mail* → `04`

`02` **Kai:** the tomato. right. the, yeah. i love that tomato

→ `05`

`03` **Kai:** the, uh. the PLANT. your one normal plant. ok so i just heard the beep that means they're recording this  
<sub>event `Custody.Statement.Phone`</sub>

→ `05`

`04` **Kai:** mail only. i respect it. i'll hold it up to the light and not read it

`05` **Kai:** i'm telling everybody you're sick. i haven't decided what with. don't worry about it. it's handled


### Call_Mom

*from stage 3 · full · phone call · on `Custody.Call.Mom`*

> *She has said none of the things she could have said.*

**Mom:** Are you eating? Tell me you're eating. How much is it.

- ▸ *I'm okay. I wanted to hear you* → `02`
- ▸ *You don't have to do anything* → `03`

`02` **Mom:** Well, here I am. I sound like this at every hour. Listen to me, now.

→ `04`

`03` **Mom:** I know I don't have to, baby. I've never had to. Listen to me, now.

> *How much she sends is DT\_PhoneCalls, MoneyOffer.*

`04` **Mom:** There's {CallMoney} in the good envelope. It was for the gas. The gas is used to waiting.

- ▸ *(Take it)* → `05`
- ▸ *Keep it, Mom. Please* → `06`

`05` **Mom:** Good. That's what an envelope's for.  
<sub>event `Custody.Call.TookMoney`</sub>

→ `07`

`06` **Mom:** Then I'll leave it in there with your name on it, and we'll both know where it is.

`07` **Mom:** You haven't said you didn't do it. I noticed. We'll do that at my table. Drink some water.


### Call_Nadia

*full · phone call · on `Custody.Call.Nadia`*

**Nadia:** Don't say anything else on this line. Which courtroom?

- ▸ *I don't know yet* → `02`
- ▸ *(Say nothing)* → `03`

`02` **Nadia:** Then somebody will tell you in the morning. I'm going to talk now, and you're going to listen.

→ `04`

`03` **Nadia:** Good. You're better at this than most of my clients.

`04` **Nadia:** Ask how long they looked. Ask who wrote the time on the bag. Those are questions. Anyone may ask a question.

**Nadia:** I won't be buying for a while. You called me from there. I'd like you to see that from where I'm standing.


### Call_Lenny

*full · phone call · on `Custody.Call.Lenny`*

**Lenny:** Ah, kid. I did a night in '89. The blanket's worse than the room. You want me to stay on?

- ▸ *Yes* → `02`
- ▸ *You don't have to* → `03`
- ▸ *What did you do in '89?* → `04`

`02` **Lenny:** Good. I've got nowhere to be until Thursday.

→ `05`

`03` **Lenny:** I know. That's what makes it a nice thing to do.

→ `05`

`04` **Lenny:** I borrowed a bus. It was my bus. It just wasn't my shift.

`05` **Lenny:** I'll tell you what I can see. There's a chair. There's the other chair. The light over the stove's on. I leave it on.

**Lenny:** That beep means it's nearly done. I'm not going to hang up first. It'll have to do it.


### Call_Plumber

*from stage 3 · full · phone call · on `Custody.Call.Plumber`*

**Plumber:** wrong number

**Ash:** Two words. He was awake, though.


### Call_Pruitt

*full · phone call · on `Custody.Call.Pruitt`*

> *On this phone he's as loud as his texts. In person he never is.*

**Mr. Pruitt:** THIS NUMBER IS FOR EMERGENCIES. IS THE UNIT ON FIRE? THEN IT IS NOT AN EMERGENCY.

- ▸ *The rent's going to be late* → `02`
- ▸ *I'm in jail, Mr. Pruitt* → `03`

`02` **Mr. Pruitt:** I KNOW WHERE YOU ARE. THERE IS A CAMERA IN THE LOBBY. IT IS THE NEWEST THING IN THE BUILDING.

→ `04`

`03` **Mr. Pruitt:** I KNOW. YOU LEFT THE HALL LIGHT ON.

`04` **Mr. Pruitt:** YOU HAVE {RentWaitDays} EXTRA {RentWaitDays}|plural(one=DAY,other=DAYS). THIS IS NOT KINDNESS. PAINTERS ARE EXPENSIVE.

**Mr. Pruitt:** THE DOG IS WELL. THANK YOU FOR ASKING.

**Ash:** I didn't ask. I should have asked.


### Call_WrongNumber

*full · phone call · on `Custody.Call.WrongNumber`*

**Somebody else:** Hello? ... No, no Kai here. Are you all right? You sound like you could use a minute.

- ▸ *I got the number wrong* → `02`
- ▸ *Could you just talk for a bit?* → `03`

`02` **Somebody else:** That's all right. I've had this number nineteen years and nobody's ever needed it before.

→ `04`

`03` **Somebody else:** I can do that. I've been told it's my main fault.

`04` **Somebody else:** I'm making soup. So far it's mostly an onion.

**Somebody else:** You'll be all right. I said the same to the onion, but I mean it about you.


### Cell_Evening

*full · a thought, shown as a subtitle · on `Custody.Scene.CellEvening` · only if `Arrest.First`*

**Ash:** Two benches, one bunk and a light that doesn't go off. There are two people in here already. One of them's pleased to see me.

**Denny:** Hey! Come in, sit down. I'm Denny. What'd they get you for?

- ▸ *What did they get you for?* → `03`
- ▸ *They found something of mine* → `07`
- ▸ *(Sit by the quiet one)* → `09`

`03` **Denny:** Me? Oh, you know. A misunderstanding. At a place. So how much did they find?

- ▸ *Which place?* → `04`
- ▸ *Not that much* → `07`
- ▸ *(Sit by the quiet one)* → `09`

> *Word for word what Mitch says about his warehouse. Players who remember it will sit down somewhere else.*

`04` **Denny:** The big one. Ha. You know the one.

**Ash:** Everybody in here knows what they're in here for. He had to think about it.

→ `09`

`07` **Denny:** Right, right. Like what, though? Ballpark. Just between us.  
<sub>event `Custody.Statement.Cell`</sub>

**Norris:** Hey. New one. He's not in for anything. He's in here most weeks.

`09` **Norris:** Good seat, this. You can't see the clock from it.

**Norris:** Norris. Parking tickets, eleven of them. I park like I'm late, because I'm late.

- ▸ *Any advice?* → `11`
- ▸ *(Lie down)* → `12`

> *The best advice in the jail, and it's how the whole week works.*

`11` **Norris:** When they show you the file, don't read what it says about you. Read who's saying it.  
<sub>event `Story.Norris.Advice`</sub>

`12` **Norris:** Bunk's yours. I don't sleep. I just wait with my eyes shut.


### Cell_EveningAgain

*full · face to face · on `Custody.Scene.CellEvening` · only if `Arrest.Again`*

**Norris:** Look at that. Same light, same bench. I've got more tickets.

**Ash:** There are marks on the wall by the bunk. I find mine, and put another one next to it.


### SmallHours_Light

*smallest · a thought, shown as a subtitle · on `Custody.Scene.CellSmallHours`*

> *The first arrest only. Then a Memory\_ line for each thing in the file, and one or two that aren't in it.*

**Ash:** It's three in the morning. The light has a sound.

**Ash:** I go back over the last few weeks. Somewhere in there, somebody looked at my door and picked up a pen.  
<sub>event `Custody.Guess.Open`</sub>


### SmallHours_Guess

*smallest · on-screen prompt · on `Custody.Guess.Open`*

**:** What gave you away? You get one guess.


### SmallHours_Guessed

*smallest · a thought, shown as a subtitle · on `Custody.Guess.Made`*

**Ash:** That's the one. I'd put money on it, but it's in a tray.


### Cell_Dawn

*full · a thought, shown as a subtitle · on `Custody.Scene.CellDawn` · only if `Arrest.First`*

**Ash:** Breakfast comes through a slot. It's an orange and something that used to be toast.

**Norris:** Are you going to eat that?

- ▸ *It's yours* → `03`
- ▸ *Halves* → `04`
- ▸ *(Eat the orange)* → `05`

`03` **Norris:** ...Huh. People mostly say no, and then they don't eat it. Thank you.  
<sub>event `Story.Norris.Orange`</sub>

`04` **Norris:** Halves. All right. I've got a thumbnail for that.  
<sub>event `Story.Norris.Orange`</sub>

`05` **Norris:** Good. Eat. It's a long day on toast.


### Cell_DawnAgain

*full · a thought, shown as a subtitle · on `Custody.Scene.CellDawn` · only if `Arrest.Again`*

**Ash:** Breakfast is an orange again. Norris's already looking at it. I've got half of it across the bench before he can ask.  
<sub>event `Story.Norris.Orange`</sub>

**Norris:** You're all right, you know.


### File_Meet

*smallest · face to face · on `Custody.Scene.LawyerVisit` · only if `Custody.Lawyer.Defender`*

> *She puts it on the table and turns it round to face the player.*

**Ms. Abara:** Ruth Abara, public defender. I've read your file twice, once at my desk and once on the bus. It's better on the bus.

**Ms. Abara:** This is everything they have. You're allowed to see it. Some people laugh at this part and some cry. Both are normal.


### File_MeetHired

*full · face to face · on `Custody.Scene.LawyerVisit` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Conrad Loring. Don't get up. We have all the time you've paid for, which is a very comfortable amount.

**Mr. Loring:** This is the case against you. I'd like you to look at it the way you'd look at a used car.


### File_Open

*smallest · a thought, shown as a subtitle · on `Custody.Scene.LawyerVisit`*

**Ash:** It's so thin. I thought it'd be thicker. There's a whole month of me in there, held together with a paper clip.


### File_Norris

*full · a thought, shown as a subtitle · on `Custody.Scene.LawyerVisit` · only if `Story.Norris.Advice`*

> *This is how the week works: every line is somebody, and somebody can be asked a second question.*

**Ash:** Read who's saying it, Norris said. So I do. It isn't one person who knows all about me. It's a few people, and each of them only saw a bit.


### File_GuessRight

*smallest · a thought, shown as a subtitle · on `Custody.Guess.Checked` · only if `Case.Guess.Right`*

**Ash:** There it is, in print. I knew. I get to be pleased about it for about a second.

> *The GaveAway line for the biggest cause can sit under this.*

**:** You guessed right. You know where to start, so you have an extra appointment on your first day out.


### File_GuessWrong

*smallest · a thought, shown as a subtitle · on `Custody.Guess.Checked` · only if `Case.Guess.Wrong`*

**Ash:** That's hardly in here. I was angry at the wrong thing.

**Ash:** It was this one. I never even thought about this one.


### File_GuessBuyer

*smallest · a thought, shown as a subtitle · on `Custody.Guess.Checked` · only if `Case.Guess.Buyer`*

**Ash:** He's in here. He's the biggest thing in here. There isn't one soft word on the page.

**:** You were right about him, but there's nothing to work on. Look at who else is in the file.


### File_Questions

*smallest · face to face · on `Custody.File.Open` · only if `Custody.Lawyer.Defender`*

> *Then an Explains\_ line for each one picked.*

**Ms. Abara:** I have time to go through {Questions} {Questions}|plural(one=line,other=lines). Pick the ones that scare you.


### File_QuestionsHired

*full · face to face · on `Custody.File.Open` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Pick any {Questions}. We'll go through them slowly. I find slowly helps.


### File_Sheet

*full · a thought, shown as a subtitle · on `Custody.File.Open` · only if `Story.Sheet.Wrong`*

**Ash:** I tell them about the bag. 9:40 on the bag, 8:15 on the sheet.

**:** The two times on the property sheet don't match. Your lawyer will raise it for free.


### File_Home

*smallest · face to face · on `Custody.File.Closed` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** It goes home with you. Put it on the table. Not in the closet. Please, use a table.

**Ms. Abara:** Here's the good news. They've finished writing, and we haven't started.


### File_HomeHired

*full · face to face · on `Custody.File.Closed` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Take the copy. It's on good paper. Paper is only a story with page numbers, and we have a week to edit it.


### Hearing_Open

*smallest · face to face · on `Custody.Scene.BailHearing`*

> *On a screen, half a second behind her own voice. Then her Bail\_ lines, one for each line of the sum.*

**Judge Whitlow:** Can you hear me? I can see you nodding. That's the picture. I need the sound.

**Judge Whitlow:** There you are. I have ninety seconds and a whole person. Let's see how we do.


### Hearing_Smiling

*full · face to face · on `Custody.Scene.BailHearing` · only if `Custody.Photo.Smiling`*

**Judge Whitlow:** I have your photograph here. You're smiling. I'm going to assume somebody told you a joke.


### Hearing_Speak

*smallest · face to face · on `Custody.Bail.Added`*

**Judge Whitlow:** Is there anything you'd like to say? You don't have to. Most people could have stopped a sentence sooner.

- ▸ *(Let the lawyer talk)* → `02`
- ▸ *I'll be there* → `03`
- ▸ *It was only a little* → `04`

`02` **Judge Whitlow:** Good. That's what they're for. ...Yes, Counselor, I heard the part about the bus.

→ `05`

`03` **Judge Whitlow:** Three words. I'm writing down all three.

→ `05`

> *She means it kindly. It costs the player nothing.*

`04` **Judge Whitlow:** I'm going to say the sound dropped out just then. It's been doing that all morning.

`05` **Judge Whitlow:** Bail is {Bail}. Court is {CourtDay}, nine o'clock. My nine o'clock is five to nine.


### Ways_Open

*smallest · face to face · on `Custody.Scene.WaysOut` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** Every door, side by side. They all lead to the same courtroom. Money buys you fewer rules. It doesn't buy you a better case.


### Ways_OpenHired

*full · face to face · on `Custody.Scene.WaysOut` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Your ways out. I'm bound to tell you the expensive one isn't better. It's only quieter.


### Out_PayInFull

*full · face to face · on `Custody.Out.PayInFull`*

**Dot:** All of it? I'll need the big envelope. You get it back if you show up, so show up.


### Out_Bondsman

*smallest · face to face · on `Custody.Out.Bondsman`*

**Maxine:** There you are. Sign there, and there. That one says you'll pick up when I call. That's the one that matters.

**Maxine:** {BondNow} today, {BondLater} by {BondDue}. You'll never see it again, sweetheart. I will. I'll think of you.


### Out_Supervised

*smallest · face to face · on `Custody.Out.Supervised`*

**Deputy Coombs:** So that's me, then. A couple of evenings this week I'll knock, and this time you have to let me in. You signed for it.

**Deputy Coombs:** You can still have your thirty seconds. It's four floors. I'll need them too.


### Out_WaitInside

*smallest · face to face · on `Custody.Out.WaitInside`*

**Dot:** Staying with us. All right. There's a deck of cards somewhere. It's short one.


### Out_Today

*full · face to face · on `Custody.Deal.Today`*

> *The deal is signed and nobody opens the file again. The sentence follows at once.*

**Grant Sewell:** Then that's that. Some people need it over more than they need it better. There's no shame in it.


### Back_Bag

*full · face to face · on `Custody.Scene.PropertyBack`*

**Dot:** One bag, everything in it. Check it against the sheet. I'll wait. I like it when people check.

**Ash:** My phone starts up. It takes a long breath, and then everything arrives at once.  
<sub>event `Custody.Phone.Back`</sub>


### Back_Kai

*full · phone text · on `Custody.Phone.Back` · only if `Story.Kai.Visited`*

**Kai:** ok i have like forty questions but i've decided you're fine

**Kai:** i put your bin out. i don't know why. it's the only thing i could think of


### Back_Lenny

*full · phone text · on `Custody.Phone.Back`*

**Lenny:** There was a deputy on your stairs this morning. He asked if I knew you. I said I know everybody. I hope that was right - Lenny


### Back_Mom

*from stage 3 · full · phone text · on `Custody.Phone.Back`*

**Mom:** I stayed up. It's all right. I watched the late show, and then I watched whatever comes after the late show.

- ▸ *I'm okay. I'm on my way home* → `02`
- ▸ *I'll call you tonight. I promise* → `03`

`02` **Mom:** The first two words would have done. Eat something before you explain anything.

`03` **Mom:** I'm going to hold on to that with both hands. One and a half hands. The shoulder says hi.


### Back_Plumber

*from stage 3 · full · phone text · on `Custody.Phone.Back` · only if `Feature.Front` · **once***

**Plumber:** heard you were sick. you talk in your sleep?

- ▸ *I didn't say anything* → `02`
- ▸ *You said wrong number* → `03`
- ▸ *They have a file* → `04`

`02` **Plumber:** good. that's rule zero. there was always a rule zero. nobody needs it until they do

`03` **Plumber:** it was. for one night. it's the right number again

`04` **Plumber:** everybody's got a file, student. it's who's in it with you. don't tell me. rule zero


### Back_Bus

*smallest · a thought, shown as a subtitle · on `Custody.Out.Arrived`*

> *Until the walk home is built in stage 3, the game cuts to here.*

**Ash:** The bus stop on Tallow Street, right outside the Halcyon. It's early. Nobody looks at me. I look like somebody coming home from work.


### LetGo_Hall

*smallest · face to face · on `Custody.LetGo`*

> *Seen through the door, and nothing sold, found or taken: a file with no crime in it.*

**Deputy Coombs:** Turns out there's nothing to charge you with. That's not the same as nothing.

**Deputy Coombs:** You're free to go, 4B. I'll walk you to the door. I'd have liked it to be a shorter walk for both of us.

**Ash:** They keep the folder. I see them put it back in the drawer, near the front.


### Home_Searched

*smallest · a thought, shown as a subtitle · on `Custody.Home.Arrived` · only if `Arrest.Searched`*

**Ash:** They were neat about it. Everything I own is on the floor, in rows.

**Ash:** There's one boot print, on an envelope that says FINAL REMINDER. I'd been meaning to do that myself.


### Home_Seed

*smallest · looking at something · on `Custody.Home.Arrived` · only if `Case.Has.GrowSeized`*

> *Every raid misses something. This is how a grow starts again with nothing.*

**Ash:** Under the radiator, one seed. Nobody looks under the radiator. I only looked because I was down here anyway.  
<sub>event `Room.Seed.Found`</sub>


### Home_Untouched

*smallest · a thought, shown as a subtitle · on `Custody.Home.Arrived` · only if `Arrest.Warrant`*

**Ash:** Nobody's been in. The lamp's on and the fan's going. It all just carried on without me.


### Home_File

*smallest · a thought, shown as a subtitle · on `Custody.Home.Arrived`*

**Ash:** I put the file on the table and stand there a while, in case it does something.

**:** Take the file apart before {CourtDay}


### Home_Later

*smallest · a thought, shown as a subtitle · on `Custody.Home.Later`*

> *For anybody who had no week out: waited inside, or took the deal at the hearing.*

**Ash:** The key still works. I stand inside the door for a minute, just being on this side of it.


### Home_SeedLater

*smallest · looking at something · on `Custody.Home.Later` · only if `Case.Has.GrowSeized`*

**Ash:** Under the radiator, one seed. It's been waiting longer than I have.  
<sub>event `Room.Seed.Found`</sub>


### News_Pruitt

*full · phone text · on `Custody.Week.NewsTravels`*

**Mr. Pruitt:** 4B. THE POLICE WERE IN MY BUILDING. THEY ASKED WHAT I KNOW ABOUT YOU. I SAID I KNOW RENT IS DUE {RentDay}. THIS REMAINS TRUE. -MGMT


### News_Kai

*full · phone text · on `Custody.Week.NewsTravels` · only if `Story.Kai.Visited` · **once***

**Kai:** i told people you were sick. six of them want to know what with. what do i say

- ▸ *Say it was my throat* → `02`
- ▸ *Say I was visiting family* → `03`
- ▸ *Tell them the truth* → `04`

`02` **Kai:** throat. got it. you were very brave. you couldn't even say so

`03` **Kai:** so you were sick AT your family. which side. people will ask. i'm saying your mom's side

`04` **Kai:** ok. ok. thank you for just saying it. i'm still saying throat but now i'm saying it FOR you


### News_Lenny

*full · phone text · on `Custody.Week.NewsTravels` · **once***

**Lenny:** I'm not going to ask. If I did ask, I'd ask if they gave you the scratchy blanket - Lenny

- ▸ *They did* → `02`
- ▸ *I don't know what you mean, Lenny* → `03`

`02` **Lenny:** They've had it since '89. I'm sorry. I'd hoped they'd washed it - Lenny

`03` **Lenny:** Me neither. Neither of us has ever seen a blanket - Lenny


### News_Nadia

*full · phone text · on `Custody.Week.NewsTravels` · **once***

**Nadia:** I hear there was some noise on your floor. I'm not asking about it. I'd like that noted.


### Doreen_NotesWarm

*full · a thought, shown as a subtitle · on `Custody.Week.DoreenKnows` · only if `Doreen.Friend` · **once***

**Ash:** Somebody's outside my door. They aren't knocking. I can hear them deciding.

**Doreen:** It's only me, dear. I saw everything, and I'm not judging. I have notes.

- ▸ *(Take the chain off)* → `03`
- ▸ *Not tonight, Doreen* → `06`

`03` **Doreen:** Well. The tall one came first, and he asked about visitors. The second one asked about "foot traffic." I expect he's been to college.

**Doreen:** Nobody asked if you were nice. I told them anyway. They didn't write it down. I watched the pen.

**Doreen:** Sergeant sat on the tall one's hat. I'm not saying I asked him to.  
<sub>event `Story.Doreen.LetIn`</sub>

> *The notes are the same ones: who came asking, and when. Saying no tonight costs nothing.*

`06` **Doreen:** Of course, dear. I'll slide them under the door. They're in order.


### Doreen_Caller

*full · at the door · on `Story.Doreen.LetIn` · only if `Case.Has.NeighborTip` · **once***

> *The file only ever says "a caller". The caller had a cat.*

**Doreen:** There's one more page. I nearly left it at home.

**Doreen:** One of the calls was me. I listen to a great many podcasts. I frightened myself, and by the time I'd stopped, somebody had typed it up.

- ▸ *Why are you telling me?* → `03`
- ▸ *I might have called too* → `04`
- ▸ *I think you should go, Doreen* → `05`

`03` **Doreen:** Because it's in that folder, and it doesn't say who. I'd sooner you were angry at the right door.  
<sub>event `Story.Doreen.Told`</sub>

→ `06`

`04` **Doreen:** That's kind, and I don't believe it for a minute. I'm keeping it, though.  
<sub>event `Story.Doreen.Told`</sub>

→ `06`

`05` **Doreen:** Yes. I thought you might. I'll be across the hall, dear. I'm always across the hall.

> *She's right, and it's a rule: nobody leans on a witness. What helped was being decent to her before any of this.*

`06` **Doreen:** Now, don't tell me what to say to that investigator. I'll say what I saw. I saw people. That's all I ever did see.


### Doreen_NotesCold

*full · a thought, shown as a subtitle · on `Custody.Week.DoreenKnows` · only if `Doreen.Cold` · **once***

**Ash:** Somebody's outside my door. They aren't knocking. I can hear them deciding.

**Doreen:** 4B. I saw everything, and I have notes. They're staying in the notebook.

- ▸ *What do they say?* → `03`
- ▸ *Good night, Doreen* → `04`

`03` **Doreen:** They say what happened. That's what notes are for.

→ `05`

`04` **Doreen:** You remembered my name. I'll put that in.

`05` **Doreen:** You look tired. That one isn't a note. That's just what I see.


### Doreen_NotesNew

*full · a thought, shown as a subtitle · on `Custody.Week.DoreenKnows` · only if `Doreen.Stranger` · **once***

**Ash:** Somebody's outside my door. They aren't knocking. I can hear them deciding.

**Doreen:** We haven't properly met. I'm 4A. I know a great deal about you, and I thought I should say hello before I learned any more.

- ▸ *Hello* → `03`
- ▸ *What do you know?* → `04`

`03` **Doreen:** There. That wasn't so hard for either of us.

`04` **Doreen:** You're eleven pages, dear. The man in 3C is only nine.


### Doreen_NotesAgain

*full · at the door · on `Custody.Week.DoreenKnows` · only if `Doreen.NotesGiven`*

**Doreen:** New dates, same door. I've started using a ruler.


### Offer_Call

*smallest · phone call · on `Custody.Week.TheOffer`*

> *The terms are on the screen with the file: one rung off, and where that lands today. The button to take it stays there until the offer ends.*

**Grant Sewell:** Grant Sewell, county prosecutor's office. I'm in the car, so if I go quiet, it's a tunnel. It's not a tactic.

**Grant Sewell:** I can make this smaller. It's good until {OfferEnds}. After {OfferEnds}, it's a different conversation.

- ▸ *What if I wait?* → `03`
- ▸ *What if you lose?* → `04`
- ▸ *I'll think about it* → `05`

`03` **Grant Sewell:** Then you're betting your week against my folder. Sometimes that's a good bet. I'm not going to tell you when.

`04` **Grant Sewell:** Then I lose one, and I've got eleven others. You've only got the one. That's the whole difference between us.

`05` **Grant Sewell:** Everybody should. Talk to your lawyer first. I mean that. It saves me doing it.


### Offer_Defender

*smallest · phone call · on `Custody.Week.TheOffer` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** He called you? He's all right, he's just got a lot of folders. It's a fair offer for the file as it is today.

**Ms. Abara:** The question is what the file looks like on {RulingsDay}. I don't bet. You're allowed to.


### Offer_Hired

*full · phone call · on `Custody.Week.TheOffer` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Mr. Sewell's been in touch, I gather. He opens low when he's busy, and he's always busy. Look at your weak spots before you look at his number.


### Offer_Taken

*smallest · phone call · on `Custody.Deal.Midweek`*

> *Then straight to the paper and the sentence. There is no court morning, and nothing left on the calendar.*

**Grant Sewell:** Good. I'll have it drawn up for the morning. Read it before you sign it, even though it's me.


### Box_Plumber

*from stage 3 · full · phone text · on `Custody.Week.OneBox` · only if `Feature.Front`*

> *Feature.Front is on once Plumber is in the game. Until then the stranger below asks instead.*

**Plumber:** need a box kept warm one night. {BoxPay}. you're the last place they'd look. think about it

- ▸ *Bring it over* → `02`
- ▸ *You told them "wrong number"* → `03`
- ▸ *Not this week* → `05`

`02` **Plumber:** good student. don't shake it. don't name it  
<sub>event `Custody.Box.Kept`</sub>

`03` **Plumber:** i did. and you had one phone call and you never said my name on it. who else would i ask

- ▸ *Bring it over* → `02`
- ▸ *Not this week* → `05`

`05` **Plumber:** smart. that was the right answer. it was also a real question  
<sub>event `Custody.Box.Refused`</sub>


### Box_Unknown

*full · phone text · on `Custody.Week.OneBox` · only if `Feature.ShortEnding`*

**Unknown number:** 4B. need a box kept warm one night. {BoxPay}. you're the last place they'd look

- ▸ *Bring it over* → `02`
- ▸ *Who is this?* → `03`
- ▸ *Not this week* → `05`

`02` **Unknown number:** already on your mat  
<sub>event `Custody.Box.Kept`</sub>

`03` **Unknown number:** somebody who read about you

- ▸ *Bring it over* → `02`
- ▸ *Not this week* → `05`

`05` **Unknown number:** noted  
<sub>event `Custody.Box.Refused`</sub>


### Box_Night

*full · a thought, shown as a subtitle · on `Custody.Box.Kept`*

> *If a deputy stops by tonight and finds it, that's a new arrest.*

**Ash:** It's the size of a shoebox. I've put it where I can't see it, and it's all I can see.


### Box_Gone

*full · a thought, shown as a subtitle · on `Custody.Box.Collected`*

**Ash:** The box is gone and there's an envelope where it was. I never heard the door.


### Rulings_Call

*smallest · phone call · on `Custody.Week.RulingsCall` · only if `Custody.Lawyer.Defender`*

> *Then one Ruling\_ line for each kind of evidence with an answer, the smallest change first.*

**Ms. Abara:** It's me. I've got her rulings. I'm on the bus, so I'm going to say this quietly.


### Rulings_CallHired

*full · phone call · on `Custody.Week.RulingsCall` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** The judge has read our papers. I have her answers here, and I'll take them in order, because I enjoy order.


### Rulings_SearchFell

*smallest · phone call · on `Custody.Search.Fell` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** There's one more. With those lines cut down, she went back and looked at the warrant.

**Ms. Abara:** And without them, she wouldn't have signed it. The search is gone. Everything they found is gone.

**Ms. Abara:** A man just changed seats. I may have said that last part loudly.


### Rulings_SearchFellHired

*full · phone call · on `Custody.Search.Fell` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** And the warrant. It was built out of those lines, and it doesn't stand up without them. So the search falls, and what they found falls with it.

**Mr. Loring:** I've closed my office door. I'm going to sit here and be pleased for a full minute.


### Rulings_Left

*smallest · a thought, shown as a subtitle · on `Custody.Rulings.Done` · only if `Case.Cut.Some`*

**Ash:** I read what's left. It's shorter. It's still got my name on it, but it's shorter.


### Rulings_Same

*smallest · a thought, shown as a subtitle · on `Custody.Rulings.Done` · only if `Case.Cut.None`*

**Ash:** It's the same folder, with a newer date on it.


### Rulings_Dropped

*smallest · phone call · on `Custody.Dropped` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** Are you sitting down? Sit on something. There isn't enough left. They're dropping it.

**Ms. Abara:** There's no court on {CourtDay}. There's just a {CourtDay}.


### Rulings_DroppedHired

*full · phone call · on `Custody.Dropped` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** They've withdrawn it. I had such a good speech, too. I'll say it to the dog.


### Dropped_Pike

*full · phone call · on `Custody.Dropped` · only if `Case.Search.Fell` · **once***

**Detective Pike:** It's Pike. You took my file apart in a week. I'm not angry. I'm taking notes.


### Dropped_Kai

*full · phone text · on `Custody.Dropped` · only if `Story.Kai.Visited` · **once***

**Kai:** somebody on your stairs said it's over. is it over. are you open


### Lie_Found

*full · phone call · on `Custody.Lie.Found`*

**Detective Pike:** It's Pike. I've been going through my notes from the night we talked.


### Lie_Cousin

*full · phone call · on `Custody.Lie.Found` · only if `Story.Lie.Cousin`*

**Detective Pike:** I looked for your cousin. I looked quite hard. I got a bit fond of them.


### Lie_Deliveries

*full · phone call · on `Custody.Lie.Found` · only if `Story.Lie.Deliveries`*

**Detective Pike:** I called the delivery apps, all four of them. They'd love to meet you.


### Lie_Visitors

*full · phone call · on `Custody.Lie.Found` · only if `Story.Lie.Visitors`*

**Detective Pike:** You told me nobody comes to your door. I've got a whole page of people who'd be surprised to hear that.


### Lie_Close

*full · phone call · on `Custody.Lie.Found`*

**Detective Pike:** I have to send it to the judge. I'm not cross. People tell me things all night, and most of them are cousins.


### LastNight_Room

*full · a thought, shown as a subtitle · on `Custody.Week.LastNight`*

> *No timer and no knock tonight, on purpose. Let it be quiet.*

**Ash:** Tomorrow's clothes are on the chair. The bag's packed, or there's a bag with three things in it.

**Ash:** Nobody's knocked for a while. I keep noticing it.


### LastNight_Key

*full · a thought, shown as a subtitle · on `Custody.Week.LastNight` · only if `Kai.Near`*

**Ash:** Somebody should have a key, just in case.

- ▸ *(Give it to Kai)* → `02`
- ▸ *(Give it to Doreen)* → `03`
- ▸ *(Keep it)* → `04`

`02` **Ash:** I leave it with a note that says WATER ANYTHING GREEN, and how much, and NO MORE THAN THAT.  
<sub>event `Story.Key.Kai`</sub>

`03` **Ash:** I knock on 4A. It feels like the wrong way round.  
<sub>event `Story.Key.Doreen`</sub>

`04` **Ash:** I water everything, and I put the key back in my pocket.  
<sub>event `Story.Key.Kept`</sub>


### LastNight_KeyNoKai

*full · a thought, shown as a subtitle · on `Custody.Week.LastNight` · only if `Kai.Away`*

**Ash:** Somebody should have a key, just in case. It's a short list of somebodies.

- ▸ *(Give it to Doreen)* → `02`
- ▸ *(Keep it)* → `03`

`02` **Ash:** I knock on 4A. It feels like the wrong way round.  
<sub>event `Story.Key.Doreen`</sub>

`03` **Ash:** I water everything, and I put the key back in my pocket.  
<sub>event `Story.Key.Kept`</sub>


### Key_Kai

*full · phone text · on `Story.Key.Kai`*

**Kai:** i'm honored. i'm terrified. do plants like music. asking for all plants


### Key_DoreenWarm

*full · at the door · on `Story.Key.Doreen` · only if `Doreen.Friend`*

**Doreen:** I carried other people's keys for twenty-six years, dear. I know exactly what this is. Good night.


### Key_DoreenCold

*full · at the door · on `Story.Key.Doreen` · only if `Doreen.Cold`*

**Doreen:** Me? You don't even like me, 4B.

- ▸ *You'd notice if something was wrong* → `02`
- ▸ *You're the only one who's home* → `03`

`02` **Doreen:** ...I would. I'd notice before anybody.

→ `04`

`03` **Doreen:** ...I'm always home. People say it like it's a small thing.

> *The player can be on bad terms with her for the whole game and still mend it here.*

`04` **Doreen:** I'll start a new page. A nicer one. Good night.  
<sub>event `Story.Doreen.Thawed`</sub>


### Key_DoreenNew

*full · at the door · on `Story.Key.Doreen` · only if `Doreen.Stranger`*

**Doreen:** Your key? We've hardly said good morning.

- ▸ *You'd notice if something was wrong* → `02`
- ▸ *Good morning, Doreen* → `03`

`02` **Doreen:** I would. I'd notice before anybody. ...All right, 4B. Give it here.  
<sub>event `Story.Doreen.Thawed`</sub>

`03` **Doreen:** It's nine at night. ...Good morning, 4B. Give it here.  
<sub>event `Story.Doreen.Thawed`</sub>


### CourtDay_Bus

*smallest · a thought, shown as a subtitle · on `Custody.Week.CourtDay`*

> *An hour until nine. Leaving now is on time; finishing something first might not be.*

**Ash:** The bus is late. It's always late. Today it feels personal.


### Pike_Friendly

*full · phone call · on `Custody.Week.DetectiveSaysHi`*

**Detective Pike:** It's Pike. This isn't official. I only wanted to see how you're holding up.

**Detective Pike:** I do mean it. I can mean it and still have a pen in my hand.

- ▸ *I'm all right* → `03`
- ▸ *Please talk to my lawyer* → `04`
- ▸ *(Hang up)* → `05`

`03` **Detective Pike:** Good. Sleeping? Eating? Anybody new at the door?

- ▸ *Just the usual people* → `06`
- ▸ *Good night, Detective* → `04`

`04` **Detective Pike:** That's fair. I'll do that. Look after yourself.

`05` **Ash:** The phone's warm. I was holding it harder than I thought.

`06` **Detective Pike:** The usual people. Okay. Thank you. That's a nice way to put it.  
<sub>event `Custody.Statement.Detective`</sub>


### Boat_File

*full · face to face · on `Custody.Week.WrongFile` · **once***

> *His folder is thick, and it's somebody else's.*

**Officer Lusk:** Sit, sit. Let's have a look at you. So! How's the boat?

- ▸ *I don't have a boat* → `02`
- ▸ *She needed some work, but she's good* → `04`

`02` **Officer Lusk:** It says here you've been very good about the boat.

**Officer Lusk:** ...So who's got yours? No, don't get up. I'll get up. This is going to take the morning.  
<sub>event `Story.Boat.No`</sub>

`04` **Officer Lusk:** That's what I like to hear. Same mooring? Don't tell me. I'll put "same."

**Officer Lusk:** You're doing very well, you know. I've got people who can't keep a canoe.  
<sub>event `Story.Boat.Yes`</sub>


### List_Kai

*full · phone text · on `Custody.Week.OnTheList` · only if `Case.Talked.Kai` · **once***

**Kai:** did you tell them it was me. i mean. it was me. a cop asked if i knew you and i was SO normal about it

- ▸ *It's okay, Kai* → `02`
- ▸ *(Leave it on read)* → `03`

`02` **Kai:** we're not supposed to text are we. this is a wrong number. hi stranger. sorry stranger  
<sub>event `Custody.List.Answered`</sub>

`03` **Ash:** Three dots. Then no dots. Then three dots.  
<sub>event `Custody.List.Ignored`</sub>


### List_Lenny

*full · phone text · on `Custody.Week.OnTheList` · only if `Case.Talked.Lenny` · **once***

**Lenny:** A person with a badge asked me about you on a bad night. I don't know all of what I said. I'd want to be told, so I'm telling you - Lenny

- ▸ *It's all right, Lenny* → `02`
- ▸ *(Leave it on read)* → `03`

`02` **Lenny:** It isn't, but thank you. I'll stay away till they say. I'll wave from the bus - Lenny  
<sub>event `Custody.List.Answered`</sub>

`03` **Ash:** He waits up for an answer. I know, because he never does turn that light off.  
<sub>event `Custody.List.Ignored`</sub>


### List_Nadia

*full · phone text · on `Custody.Week.OnTheList` · only if `Case.Talked.Nadia` · **once***

**Nadia:** I was asked a direct question by an officer, and I answered it. I would do it again. I thought you should hear that from me and not from a file.

- ▸ *I understand* → `02`
- ▸ *(Leave it on read)* → `03`

`02` **Nadia:** You shouldn't have answered this. Your list has my name on it. Read your conditions.  
<sub>event `Custody.List.Answered`</sub>

`03` **Ash:** I leave it. I get the feeling that was the test.  
<sub>event `Custody.List.Ignored`</sub>


### PageSix_Read

*full · a thought, shown as a subtitle · on `Custody.Week.BriefFame`*

**Ash:** I'm on page six, between the weather and a lost cat. They gave the cat more room.


### PageSix_Lenny

*full · phone text · on `Custody.Week.BriefFame` · **once***

**Lenny:** You're on page six. It's the photograph they took. I cut you out with the good scissors - Lenny

- ▸ *Please take it down, Lenny* → `02`
- ▸ *Do you want me to sign it?* → `03`

`02` **Lenny:** It's only on the refrigerator. I'll turn you around, so you're facing the milk - Lenny

`03` **Lenny:** Would you? "To Lenny." Just that. I'll bring a pen that works - Lenny


### Spot_NeighborTip

*smallest · face to face · on `Custody.Spot.NeighborTip`*

**Hollis:** Hollis. I'm the investigator on your case. I did the census for thirty years, so I'm good at doors.

**Hollis:** You can't come along, and you can't tell anybody what to say. You can tell me which nights to ask about.


### Spot_SmellComplaint

*smallest · a thought, shown as a subtitle · on `Custody.Spot.SmellComplaint`*

**Ash:** Every drain, every bin, every floor, one picture each. I've now smelled this whole building. I think I owe my own hallway an apology.


### Spot_WitnessStatement

*smallest · a thought, shown as a subtitle · on `Custody.Spot.WitnessStatement`*

**Ash:** Door, hello, hand it over, gone. Then I do it again with a stopwatch. Then I do it slower, to be fair to them.


### Spot_UtilityRecords

*smallest · a thought, shown as a subtitle · on `Custody.Spot.UtilityRecords`*

**Ash:** The electrician takes the cover off, looks for a long time, and puts it back very gently, like a lid on a sleeping thing.


### Spot_TrashPull

*smallest · a thought, shown as a subtitle · on `Custody.Spot.TrashPull`*

**Ash:** I count the apartments. Then I count the bins. It doesn't take long to count the bins.


### Spot_PatrolSighting

*smallest · a thought, shown as a subtitle · on `Custody.Spot.PatrolSighting`*

**Ash:** I stand where the car was and look up four floors. I've never seen my own window from out here.


### Spot_CustomerTalks

*smallest · a thought, shown as a subtitle · on `Custody.Spot.CustomerTalks`*

**Ash:** Who owes me money, how much, and since when. It's the most honest list I've ever made.


### Spot_PlainView

*smallest · a thought, shown as a subtitle · on `Custody.Spot.PlainView`*

**Ash:** I put the chain on, reach round, go and stand in the hallway, and look in at my own life through four inches of door.


### Spot_PhoneSeized

*smallest · a thought, shown as a subtitle · on `Custody.Spot.PhoneSeized`*

**Ash:** I read the warrant with a pencil. The unit, the closet, any container, any container inside a container. I'm looking for one word.


### Work_OddJob

*full · on-screen prompt · on `Custody.Work.OddJob`*

> *Then one of the DayWork lines.*

**:** Day work. It's honest, it's boring, and it's paid today.


### Work_AskForALetter

*full · a thought, shown as a subtitle · on `Custody.Work.AskForALetter`*

> *Then the LetterYes line of whoever the player picked. Only people who'd say yes are on the list.*

**Ash:** I've never asked anybody to say something nice about me before. I type it four times.


### Work_EveningClass

*full · face to face · on `Custody.Work.EveningClass`*

> *Folding chairs in a circle, a flip chart, and more coffee than people.*

**Gene:** Welcome! There are no wrong answers in this room!

- ▸ *Seven?* → `02`
- ▸ *What's the question?* → `03`

`02` **Gene:** ...That was a wrong answer, but I loved how you said it!

→ `04`

`03` **Gene:** THAT is the question!

`04` **Ash:** Gene claps when I finish a page. I want to hate it. I do two more pages.


### Work_HelpOut

*full · a thought, shown as a subtitle · on `Custody.Work.HelpOut`*

**Ash:** Some of the graffiti in the stairwell is about me. The spelling's good.

> *Lawsuit sits on a dry stair and watches, for once without comment.*

**Mr. Pruitt:** That's the wrong gray. ...Keep going. It's all been the wrong gray since 1994.


### Work_CourtClothes

*full · a thought, shown as a subtitle · on `Custody.Work.CourtClothes`*

**Ash:** One decent jacket. It was somebody's before. There's a mint in the pocket. I'm saving the mint.


### Work_WriteAStatement

*full · a thought, shown as a subtitle · on `Custody.Work.WriteAStatement`*

**Ash:** Something to say, if they ask. I need a last line first. Everything else can lean on it.

- ▸ *I'm sorry* → `02`
- ▸ *I'm not going to make excuses* → `03`
- ▸ *I'd like to go home* → `04`

`02` **Ash:** I say it to the wall. It sounds true. I hadn't been sure it would.  
<sub>event `Story.LastWord.Sorry`</sub>

`03` **Ash:** I say it to the wall. The wall's heard excuses. It seems relieved.  
<sub>event `Story.LastWord.Plain`</sub>

`04` **Ash:** I say it to the wall, in the room, which is a strange place to say it.  
<sub>event `Story.LastWord.Home`</sub>


### Rule_Visit

*smallest · at the door · on `Custody.Rule.DeputyVisits` · **once***

> *The first visit. The player has had thirty seconds. He takes his hat off to come in.*

**Deputy Coombs:** So this is the inside, on a quiet night.

- ▸ *Do you want some tea?* → `02`
- ▸ *(Say nothing)* → `03`

`02` **Deputy Coombs:** I'm not allowed. ...What kind is it?

`03` **Deputy Coombs:** I'm not here to be rude about the decorating. I've been in houses with a room just for coats, and they were sadder than this.


### Rule_VisitSeen

*smallest · at the door · on `Custody.Visit.Found`*

> *The visit found a grow or product. That's a new arrest, straight back inside until the same court day.*

**Deputy Coombs:** Ah, 4B.

**Deputy Coombs:** You had a week. I'd have looked at the kettle for as long as you needed me to.


### Rule_NothingNew

*smallest · face to face · on `Custody.Rule.NoNewArrests` · only if `Custody.Lawyer.Defender`*

> *The only warning there is, so it comes with the rules, before the player can sell to anybody.*

**Ms. Abara:** One rule's bigger than the others: nothing new. If you sell this week, it doesn't end at your door. It can find you in court. It can find you after.


### Rule_NothingNewHired

*full · face to face · on `Custody.Rule.NoNewArrests` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Of all these rules, mind the first: nothing new. A sale this week may take its time, but it does arrive. It could arrive in court, or on the day you walk out.


### Rule_Curfew

*full · a thought, shown as a subtitle · on `Custody.Rule.Curfew` · **once***

**Ash:** Ten o'clock, and I'm home. I've never been this early to anything.


### Rule_CheckIn

*smallest · face to face · on `Custody.Rule.CheckIn`*

**Officer Lusk:** Name? ...No, I've got it. Sit anywhere. That one's the warm one.


### Rule_CheckInLater

*smallest · face to face · on `Custody.CheckIn.Later`*

**Officer Lusk:** Still here? Good. That's most of the test. Sit down, stand up, sign there.


### Rule_CheckInBoat

*full · face to face · on `Custody.CheckIn.Later` · only if `Story.Boat.Yes` · **once***

**Officer Lusk:** I told my wife about your boat. She says a person should have a hobby on land as well. For balance.


### Rule_CheckInNoBoat

*full · face to face · on `Custody.CheckIn.Later` · only if `Story.Boat.No` · **once***

**Officer Lusk:** I found your folder. It was under the boat.


### Rule_Class

*smallest · face to face · on `Custody.Rule.Classes`*

**Gene:** Look who came! Let's have a hand for coming!

**Ash:** Nine people clap for me because I walked in. I have to look at the flip chart for a while.


### Rule_StayAway

*full · on-screen prompt · on `Custody.Rule.StayAway` · **once***

**:** You can't talk to anybody who's named in the case. It's a short list. You know everyone on it.


### Strike_First

*smallest · a thought, shown as a subtitle · on `Custody.Strike.First`*

**Ash:** One strike. They tell me one's a warning, in the voice people use for warnings.


### Strike_Second

*smallest · a thought, shown as a subtitle · on `Custody.Strike.Second`*

**Ash:** Two strikes. The paper says what three is. I read that line twice.


### Strike_Revoked

*smallest · at the door · on `Custody.Revoked`*

**Deputy Coombs:** Get your coat, 4B. It's only until {CourtDay}. I'll wait while you water something.


### Strike_Payment

*full · phone call · on `Custody.PaymentMissed`*

**Maxine:** The second half never came, sweetheart. So now you've got my rules and the county's. I like mine better, too.


### Rearrested

*smallest · face to face · on `Custody.ArrestedAgain`*

**Dot:** Oh, no. ...No, don't explain it. Feet on the feet.


### Charges_Added

*smallest · face to face · on `Custody.ChargesAdded` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** They've added a page. It's a sale, and it's only just caught up with you. It's the same case, with a longer list.


### Charges_AddedHired

*full · face to face · on `Custody.ChargesAdded` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** The file has grown, I'm sorry to say. A sale has caught up with it. I'd hoped to be the only one adding pages.


### Inside_Week

*smallest · a thought, shown as a subtitle · on `Custody.Inside.Waiting`*

**Ash:** The week happens somewhere else. In here, it's cards, and lights out, and then it's cards.


### Court_Bench

*smallest · a thought, shown as a subtitle · on `Custody.Scene.CourtMorning`*

**Ash:** A bench, a clock and a door. Everybody on the bench is pretending to read.


### Court_Coombs

*full · face to face · on `Custody.Scene.CourtMorning`*

> *He's in a tie, and holding his hat as if it belongs to somebody else.*

**Deputy Coombs:** Morning, 4B. The elevator's out. I'm told that's nobody's fault.


### Court_Kai

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Custody.Speaks.Kai`*

**Kai:** i wore the shirt with the collar. it's from the warehouse. i put tape over the logo. can you tell


### Court_Lenny

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Custody.Speaks.Lenny`*

**Lenny:** I haven't done nine in the morning since the buses. It's a lovely time. I'd forgotten they still had it.


### Court_Nadia

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Custody.Speaks.Nadia`*

**Nadia:** I'm not here. I'm walking to the file room. I left a letter with the clerk. It's one page, and I weighed every word of it.


### Court_DoreenWarm

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Doreen.Friend`*

**Doreen:** I've brought a cushion, dear. These benches are a disgrace. I've written to them about it.


### Court_DoreenTold

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Story.Doreen.Told` · **once***

**Doreen:** I've been on both sides of this one now, dear. I prefer yours. The company's better.


### Court_DoreenThawed

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Story.Doreen.Thawed` · **once***

**Doreen:** Don't get ideas, 4B. I'm only here to see how it comes out. ...I brought two sandwiches by mistake.


### Court_Norris

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Story.Norris.Orange` · **once***

**Norris:** Is this seat taken? Courtroom two, tickets. I'm early. Don't tell anybody.

> *He takes an orange out of his coat. For a player nobody else came for, he's the one who sits down.*

**Norris:** Here. I owe you half.


### Court_Mitch

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Case.Has.UndercoverBuy` · **once***

> *Mitch, in a suit, with a badge on his belt. He's as friendly as ever. He can't help it.*

**Mitch:** Hey!! Oh. Right. Hi.

- ▸ *Which warehouse?* → `02`
- ▸ *(Look at the clock)* → `03`

`02` **Mitch:** County storage, unit nine. It's... honestly, it's pretty big.

`03` **Mitch:** I liked your door, for what it's worth. That was a nice door.


### Court_Defender

*smallest · face to face · on `Custody.Scene.CourtMorning` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** You're here. I always say it like that. I've had mornings.


### Court_Hired

*full · face to face · on `Custody.Scene.CourtMorning` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** Good morning. Breathe out. You look like somebody who reads instructions. That's exactly right.


### Court_Late

*smallest · face to face · on `Custody.Court.Late`*

**Judge Whitlow:** You're late. I'm not going to ask about the bus. I take that bus.


### Court_Missed

*smallest · a thought, shown as a subtitle · on `Custody.Court.Missed`*

**Ash:** Nine o'clock goes by. It doesn't make any noise at all.


### Court_Brought

*smallest · at the door · on `Custody.Court.Brought`*

**Deputy Coombs:** It was yesterday, 4B. I kept looking at the door for you. ...Come on. She's waiting.


### Steps_Weak

*smallest · face to face · on `Custody.Scene.LastOffer` · only if `Case.Weak`*

> *He sits on the bench beside the player with the folder on his knee.*

**Grant Sewell:** I have twelve of these before lunch, so help me out. I can take a lot off this.

**Grant Sewell:** It isn't my heaviest folder. The elevator's out, so I'd know.


### Steps_Strong

*smallest · face to face · on `Custody.Scene.LastOffer` · only if `Case.Strong`*

**Grant Sewell:** I'd like to have something for you. I don't. I think I win this one, and I think you know it.


### Steps_NoOffer

*smallest · face to face · on `Custody.Scene.LastOffer` · only if `Case.NoOffer`*

> *Court was missed, so there's no last offer.*

**Grant Sewell:** I sat beside an empty seat yesterday. I don't get to do this part twice.


### Steps_Odds

*smallest · face to face · on `Custody.Scene.LastOffer` · only if `Custody.Lawyer.Defender`*

> *Then the screen: sign, plead guilty, or make them prove it, each with where it lands.*

**Ms. Abara:** You want my real number? It's {GuiltyPercent} percent that we lose if we make him prove it. I'm usually close. I don't enjoy being close.


### Steps_OddsHired

*full · face to face · on `Custody.Scene.LastOffer` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** {GuiltyPercent} percent that it goes against us. I've had worse odds in better suits.


### Steps_Signed

*smallest · face to face · on `Custody.Deal.CourthouseSteps`*

**Grant Sewell:** Thank you. Read it before you sign it. ...You really are reading it. Nobody reads it.


### Plead_Guilty

*smallest · face to face · on `Custody.Plead`*

**Judge Whitlow:** Then I'll take you at your word. It's the shortest way to do this. It isn't always the worst.


### Verdict_Wait

*smallest · a thought, shown as a subtitle · on `Custody.Scene.Verdict`*

> *The odds stay on the screen while she reads.*

**Ash:** She reads it to herself first. Her lips move a little. I try to work out the words.


### Verdict_Won

*smallest · face to face · on `Custody.Verdict.Won`*

**Judge Whitlow:** Mr. Sewell, I've read this twice, looking for the page where you prove it.

**Judge Whitlow:** Not guilty. You can go home. ...You can go now. That's what it means.


### Verdict_Lost

*smallest · face to face · on `Custody.Verdict.Lost`*

**Judge Whitlow:** I read it twice. I'd hoped the second time would go differently. Guilty.


### Sentence_Ladder

*smallest · face to face · on `Custody.Scene.Sentencing`*

> *Each step moves the marker and says its own line: YouRead in DT\_SentenceFactors, JudgeLine in DT\_DefenseWork.*

**Judge Whitlow:** I'm going to go up and down this ladder out loud, so you can check my adding.


### LastWord_Sorry

*full · face to face · on `Custody.LastWord.Written` · only if `Story.LastWord.Sorry`*

**Judge Whitlow:** I hear that word all day, and I've gotten good at it. That was a real one.


### LastWord_Plain

*full · face to face · on `Custody.LastWord.Written` · only if `Story.LastWord.Plain`*

**Judge Whitlow:** Good. You've saved us both a story.


### LastWord_Home

*full · face to face · on `Custody.LastWord.Written` · only if `Story.LastWord.Home`*

**Judge Whitlow:** Yes. So would I. Let's see what we can do for one of us.


### LastWord_None

*full · a thought, shown as a subtitle · on `Custody.LastWord.Unwritten`*

**Ash:** She asks if I want to say anything. I open my mouth and it's just air. She waits for it to finish.


### Sentence_FirstOffender

*smallest · face to face · on `Custody.Sentence.FirstOffender`*

**Judge Whitlow:** There's a program. You do {SentenceDays} days of rules, and if you finish it, this never happened. That's a real thing I'm allowed to say.


### Sentence_TimeServed

*smallest · face to face · on `Custody.Sentence.TimeServed`*

**Judge Whitlow:** You've already done the night, so I'm going to count the night. It goes on your record, and you go home.


### Sentence_Fine

*smallest · face to face · on `Custody.Sentence.Fine`*

**Judge Whitlow:** A fine. {FineAmount}, in parts if you need it. If you're late, somebody will telephone. Pick up.


### Sentence_Probation

*smallest · face to face · on `Custody.Sentence.Probation`*

**Judge Whitlow:** Probation. You go home, and somebody keeps an eye on you. He has ninety other people to keep it on, so do help him.


### Sentence_CountyWeekend

*smallest · face to face · on `Custody.Sentence.CountyWeekend`*

**Judge Whitlow:** A weekend in county. It's a long weekend. They all are, in there. Then it's done.


### Sentence_CountyTen

*smallest · face to face · on `Custody.Sentence.CountyTen`*

**Judge Whitlow:** {SentenceDays} days. I've looked for a smaller number I could defend, and I couldn't find one.


### Sentence_CountyThirty

*smallest · face to face · on `Custody.Sentence.CountyThirty`*

**Judge Whitlow:** {SentenceDays} days. It's the most I give for this, and I don't like giving it. Somebody should water your plants. Whatever they are.


### After_Defender

*smallest · face to face · on `Custody.Court.Over` · only if `Custody.Lawyer.Defender`*

**Ms. Abara:** Don't take this the wrong way, but I hope I never see you again.

- ▸ *Same to you* → `02`
- ▸ *Thank you, Ms. Abara* → `03`

`02` **Ms. Abara:** That's the nicest thing anybody says to me. I get it about twice a week.

`03` **Ms. Abara:** ...All right. You can have one of those. My bus is here.


### After_Hired

*full · face to face · on `Custody.Court.Over` · only if `Custody.Lawyer.Hired`*

**Mr. Loring:** A pleasure. The bill will be along. It'll be on good paper.


### After_Pike

*full · face to face · on `Custody.Court.Over` · only if `Case.Search.Fell` · **once***

**Detective Pike:** You took my file apart in a week. I'm not angry. I'm taking notes.


### After_Home

*smallest · a thought, shown as a subtitle · on `Custody.Court.Home`*

> *Everybody who walks out of court: any end but county. Then the week carries on where it was.*

**Ash:** The bus home is on time. Of course it is.


### After_HomeKai

*full · phone text · on `Custody.Court.Home` · only if `Story.Kai.Visited` · **once***

**Kai:** so. are you open or are you like. reflecting


### Program_Done

*smallest · face to face · on `Custody.Served.FirstOffender`*

**Gene:** You did it! It never happened! Officially!

**Ash:** It happened. I've got the certificate.


### Probation_Done

*smallest · face to face · on `Custody.Served.Probation`*

**Officer Lusk:** That's your last one. Sign here, and I'll stop knowing you.


### Probation_DoneBoat

*full · face to face · on `Custody.Served.Probation` · only if `Story.Boat.Yes` · **once***

**Officer Lusk:** Take care of her. Get her out of the water by winter. ...I've never had one, you know. I only read about yours.


### Served_Broken

*smallest · face to face · on `Custody.Broken`*

**Judge Whitlow:** We had an arrangement, and I liked it. Now it's a weekend in county.


### Fine_Late

*smallest · phone call · on `Custody.Fine.Call`*

**County fines office:** This is the county fines office, about a part of a fine. Nobody's in trouble. We only ever call.


### Fine_Taken

*smallest · phone text · on `Custody.FineCollected`*

**County fines office:** County fines office. The late part of your fine has been collected. You don't need to do anything. It has already happened.


### Court_Costs

*smallest · phone call · on `Custody.CourtCosts`*

> *Every case ends with this one, a dropped one too.*

**County fines office:** This is the county fines office, about court costs. It's {CourtCosts}. It's the same for everybody, whichever way it went.


### Bond_Owed

*smallest · phone call · on `Custody.BondOwed`*

**Maxine:** So it's over, sweetheart, and there's still {BondLater} between us. I'm not worried. I know your number by heart.


### Fine_Paid

*smallest · a thought, shown as a subtitle · on `Custody.Fine.Paid`*

**Ash:** That's the last of it. They send a receipt. It's the only thing I've ever framed in my head.


### County_In

*smallest · face to face · on `Custody.County.Arrived`*

**Dot:** Bring nothing. We'll keep it for you. Meals are at five, eleven and four, and none of those is a joke.


### County_Cart

*full · a thought, shown as a subtitle · on `Custody.Routine.CountyCart`*

**Ash:** One tray through each slot, no spilling. By the second floor, people are telling me things. It's the coffee. It could be anybody holding it.


### County_Phone

*full · a thought, shown as a subtitle · on `Custody.Routine.CountyCall`*

**Ash:** Four minutes. I spend the first one saying I'm fine, and the last one trying to remember what I called about.


### County_Bunk

*full · a thought, shown as a subtitle · on `Custody.Routine.CountyBunk`*

**Ash:** I turn to the wall. Somebody's written 11 TICKETS on it, very small, with a date.


### County_Soup

*full · face to face · on `Custody.County.SoupLoan` · **once***

> *Murray. Soup is money in here.*

**Murray:** You hungry? I've got a store. Take one soup now, and it's two on Friday.

- ▸ *One, please* → `02`
- ▸ *I'll wait for canteen* → `03`
- ▸ *What if I haven't got two?* → `04`

`02` **Murray:** Chicken. Good choice. It's all chicken.  
<sub>event `Custody.Soup.Borrowed`</sub>

`03` **Murray:** Look at that. Discipline. I hate it.

`04` **Murray:** Then it's three, and I'm standing here on Saturday. I'm always standing here. That's the whole business.


### County_SoupDue

*full · face to face · on `Custody.Soup.Due` · **once***

**Murray:** Friday. Two soups. ...There we go. See? Nobody shouted. It's a good system, if you never think about it.


### County_Cards

*full · a thought, shown as a subtitle · on `Custody.County.CardGame`*

**Ash:** Four people, one deck, fifty-one cards. It's the seven of hearts that's missing. Everybody knows. Everybody keeps saying they've got it.


### County_Mail

*full · a thought, shown as a subtitle · on `Custody.County.MailCall`*

> *Then the Letter line of whoever the player called.*

**Ash:** An envelope, already opened. They've taped it shut again, very neatly, which is worse.


### County_Block

*full · face to face · on `Custody.County.SomeoneFromTheBlock` · **once***

**The one from 2C:** 4B, right? I'm from 2C. That's my bike on the stairs. Everybody's met my bike.

- ▸ *What's been going on?* → `02`
- ▸ *You've got the wrong person* → `03`

`02` **The one from 2C:** Mr. Pruitt's been showing people your door. The little dog barks at every one of them. He's on your side, that dog.

`03` **The one from 2C:** Sure, sure. Well, if you see 4B, tell them the dog says hi.


### County_Out

*smallest · face to face · on `Custody.Served.County`*

**Dot:** One bag. Check it against the sheet. ...Go on. Get out of here. I mean that nicely.


### Home_Pruitt

*smallest · phone text · on `Custody.Home.FromInside`*

**Mr. Pruitt:** A TENANT WAS PLACED IN YOUR UNIT. HE IS GONE NOW. MOSTLY. YOU OWE {RentOwed}, BY {GraceDay}. -MGMT


### Home_KeyKai

*full · phone text · on `Custody.Home.FromInside` · only if `Story.Key.Kai`*

**Kai:** ok so everything green is still GREEN. there was a guy in your bed. i told him i'm the plant guy


### Home_KeyDoreen

*full · paper note · on `Custody.Home.FromInside` · only if `Story.Key.Doreen`*

**Doreen:** 4B. Watered. The tenant was polite about it. Sergeant wasn't. I didn't look in the closet. I watered as if I had. - D.


### Home_KeyKept

*full · a thought, shown as a subtitle · on `Custody.Home.FromInside` · only if `Story.Key.Kept`*

**Ash:** Nobody's watered anything. Whatever's still standing did its best, and I tell it so.


## Single lines

Lines the game picks when it needs one. When a situation has several, it never picks the same one twice running.

### Dot

**Tray_Phone** · full · face to face  
*The tray, one line for each thing the player was really carrying.*

- One phone. It's ringing. They always ring for the whole first hour.

**Tray_Keys** · full · face to face

- Keys, two. One of these has been copied so often it's more of a suggestion.

**Tray_Cash** · full · face to face

- Cash, {CashCarried}. I count it twice, and you watch me do it both times.

**Tray_Bag** · full · face to face

- One small bag, plant material. I'm writing "plant material." Please don't tell me what it's called.

**Tray_Card** · full · face to face  
*Only with Mitch's card (version 5) in a pocket.*

- A business card. "Mitch, warehouse." That's all it says. Hm.

**Tray_Nothing** · full · face to face

- Nothing? You travel light. People who travel light mostly left in a hurry.

**Tray_Again** · full · face to face  
*On a later arrest, once, somewhere in the list.*

- You had one of these last time.

**Prints_Smudge** · full · face to face  
*A finger that went too fast or pressed too hard.*

- That's a smudge. Again. You're pressing. Everybody presses.
- Again. It's only glass. It's not going to tell on you any faster.

### Detective Pike

**Reveals_NeighborTip** · full · face to face  
*After a dodge: the strongest kind of evidence the player hasn't heard about yet. This is what a dodge is for.*

- I ask because somebody on your floor is worried about you, and whoever it is has a cat.

**Reveals_SmellComplaint** · full · face to face

- I ask because there's a smell in that hallway, and three people have described it to me, and one of them did it very well.

**Reveals_WitnessStatement** · full · face to face

- I ask because somebody came to your door to do a job, and saw more than the job.

**Reveals_UtilityRecords** · full · face to face

- I ask because the power company sent me a graph. I don't usually get a graph.

**Reveals_TrashPull** · full · face to face

- I ask because I've been through your building's trash. It's a glamorous job.

**Reveals_PatrolSighting** · full · face to face

- I ask because one of our cars drove past your window at night. It's a very memorable color.

**Reveals_CustomerTalks** · full · face to face

- I ask because somebody who knows you had a bad week, and wanted to talk to someone.

**Reveals_UndercoverBuy** · full · face to face

- I ask because I've got a tape. I'm not supposed to be proud of a tape.

**Reveals_PlainView** · full · face to face

- I ask because a deputy looked through your door, and he'd like to know what he was looking at.

### Ash

**Memory_NeighborTip** · smallest · a thought, shown as a subtitle  
*The small hours. One for each lead in the file, mixed with one or two that aren't in it. The player's guess is one of these.*

- A door across the hall, closing very gently. Nobody closes a door that gently by accident.

**Memory_SmellComplaint** · smallest · a thought, shown as a subtitle

- Somebody on the stairs, stopping. Breathing in. Then walking on, a bit faster.

**Memory_WitnessStatement** · smallest · a thought, shown as a subtitle

- Somebody at the door with a job to do, looking over my shoulder for one second too long.

**Memory_UtilityRecords** · smallest · a thought, shown as a subtitle

- The electric bill, face up on the counter. I remember thinking it was a lot. I remember putting a mug on it.

**Memory_TrashPull** · smallest · a thought, shown as a subtitle

- The bin downstairs. The lid wouldn't close. I pushed it, and I looked around, and I walked away like a person walks away from a bin.

**Memory_PatrolSighting** · smallest · a thought, shown as a subtitle

- My window at night. I only ever saw it from in here. From out there, it must have looked like an aquarium.

**Memory_CustomerTalks** · smallest · a thought, shown as a subtitle

- One of the regulars, not quite looking at me. Counting the money out slowly, like an apology.

**Memory_UndercoverBuy** · smallest · a thought, shown as a subtitle

- A buyer who never haggled. Everybody haggles. Lenny haggles with vending machines.

**Memory_PlainView** · smallest · a thought, shown as a subtitle

- The door, open a little wider than it needed to be. It was only a second. A second's a long time.

**Found_SmellComplaint** · smallest · a thought, shown as a subtitle

- Every floor smells of something. None of it proves anything, but there's a lot of it, and that helps a little.

**Found_SmellComplaint_Helped** · smallest · a thought, shown as a subtitle

- And there it is, in a text from the landlord, in capitals. The pipe leaked. He told me so himself. He signed it.

**Found_WitnessStatement** · smallest · a thought, shown as a subtitle

- Nine seconds. The slow one was eleven. The statement says "about a minute." I'd like to know what they did with the rest of it.

**Found_UtilityRecords** · smallest · a thought, shown as a subtitle

- The whole letter is one line long. "This wiring is older than I am." It isn't proof, but it's on headed paper.

**Found_UtilityRecords_Helped** · smallest · a thought, shown as a subtitle

- Half this floor runs through my meter. It's written down from the night the lights went out. I've been paying for 4C's record player.

**Found_TrashPull** · smallest · a thought, shown as a subtitle

- Nine apartments, one bin. I write it down as a fraction. It's the first time a fraction's ever been on my side.

**Found_PatrolSighting** · smallest · a thought, shown as a subtitle

- It really does look like an aquarium. But you can't see a plant. You can only see purple. I take the picture of purple.

**Found_PatrolSighting_Helped** · smallest · a thought, shown as a subtitle

- With the curtains shut, it's only a window. I take eleven pictures of nothing. They all come out perfect.

**Found_CustomerTalks** · smallest · a thought, shown as a subtitle

- Nobody owes me anything. It's very good business, and it's no help at all. I write it down anyway.

**Found_CustomerTalks_Helped** · smallest · a thought, shown as a subtitle

- I look at when they started owing me, and then at when they started talking. It's the same week. I wish it weren't.

**Found_PlainView** · smallest · a thought, shown as a subtitle

- With the chain on, you can see a coat, some cord and about a third of a chair. "Open" is doing a lot of work in that report.

**Found_PhoneSeized** · smallest · a thought, shown as a subtitle

- It never says "phone." I go through it again, and then I put the pencil down very carefully, like it might go off.

**DayWork** · full · a thought, shown as a subtitle  
*Day work: one each time, never the same one twice running.*

- I carry a couch up five floors for a couple who are breaking up. On the fifth floor they decide not to. I carry it back in.
- I hand out flyers dressed as a tooth. A child salutes me. I salute back. We both mean it.
- I stock shelves until the cans all face the same way. For about a minute, everything in the world is where it goes.
- I hold a sign on a corner. It's an arrow. People go where I point. I haven't had that before.
- I move forty boxes from one side of a warehouse to the other. The robot watches. The robot's on its break.
- I paint a fence. Nobody talks to me for six hours. I could write to that fence.

**CountyDays** · full · a thought, shown as a subtitle  
*As the days slide past, one between each pair of moments.*

- Tuesday. It's got the same furniture as Monday.
- Somebody laughs in his sleep, two doors down. The whole corridor's jealous.
- They count us. I've never been so sure of a number.
- It rains. I can't see it, but everybody stops talking to listen.
- A man folds the same letter up every night, very small. In the morning he unfolds it again.

### Ms. Abara

**Explains_NeighborTip** · smallest · face to face  
*The file on the table: what each line is, and whether it has a weak spot. The line in the file itself is FileNote in DT\_WeakSpots.*

- A caller. "Lots of visitors" is all it says. It doesn't say what they were visiting for, and that's your way in. I'll send Hollis to talk to the floor.

**Explains_SmellComplaint** · smallest · face to face

- A smell. In that building! Show me every other thing it could have been. If the landlord ever put a leak in writing, I want that most of all.

**Explains_WitnessStatement** · smallest · face to face

- Somebody saw something for "about a minute." Nobody's ever seen anything for a minute. Time it.

**Explains_UtilityRecords** · smallest · face to face

- Your power bill. It proves you used power. An electrician can tell us who else was using it on your meter.

**Explains_TrashPull** · smallest · face to face

- Leaves, from a bin. Whose bin? If it's everybody's, then so are the leaves.

**Explains_PatrolSighting** · smallest · face to face

- An officer, a moving car, four floors up. How long did he look? Could he see a plant, or only a color?

**Explains_CustomerTalks** · smallest · face to face

- "CI-1" means one of your customers talked. Don't guess who out loud. Ask yourself who'd be better off with you gone, and since when.

**Explains_UndercoverBuy** · smallest · face to face

- Him. It's on tape, and there's no soft side to it. I'll check the paperwork, because I always do. Spend your week on the others.

**Explains_PlainView** · smallest · face to face

- A deputy saw it through your door. "Open," he says. How open? Go and find out what you can really see from there.

**Explains_SearchRecord** · smallest · face to face

- This one's the search, and everything they found is hanging off it. You can't push on it. You push on the lines the judge read before she signed.

**Explains_ProductSeized** · smallest · face to face

- The bags. They weighed them twice. We don't fight the bags. We fight the door they came in through.

**Explains_GrowSeized** · smallest · face to face

- Your plant. Nine photographs. If the search falls, so does this. If it doesn't, at least it photographs well.

**Explains_PackagingSeized** · smallest · face to face

- A scale and some bags. On their own, that's a kitchen. Next to everything else, it's why they wrote "with intent."

**Explains_CashSeized** · smallest · face to face

- Your money. It's hardly worth a line, in here. Getting it back is a different room and a different form.

**Explains_PhoneSeized** · smallest · face to face

- Your phone. They had a warrant for the room. Did anybody have one for the phone? Read it. Take a pencil.

**Ruling_NeighborTip** · smallest · phone call  
*The rulings: one line for each kind of evidence with an answer. Ms. Abara has one for each weak spot; Mr. Loring uses Ruling\_Cut and Ruling\_Out for all of them.*

- The caller: cut down. Hollis got "a lot of people" to become "some people." You'd be surprised what that's worth.

**Ruling_NeighborTip_Helped** · smallest · phone call

- The caller: out! Your neighbor told Hollis what she really saw, which was people. The judge has seen people. It's gone.

**Ruling_SmellComplaint** · smallest · phone call

- The smell: cut down. She liked the pictures. She said she'd like to never see them again.

**Ruling_SmellComplaint_Helped** · smallest · phone call

- The smell: cut to nearly nothing. It was the pipe! Your landlord wrote it down! In capitals! I'm keeping my voice down!

**Ruling_WitnessStatement** · smallest · phone call

- The witness: cut in half. Nine seconds. I made the whole room sit through nine seconds, and then through a minute.

**Ruling_UtilityRecords** · smallest · phone call

- The power bill: cut down. She read the electrician's letter twice, and then she asked if you were safe in there.

**Ruling_UtilityRecords_Helped** · smallest · phone call

- The power bill: cut right down. Half the floor's on your meter. You should honestly be sending people invoices.

**Ruling_TrashPull** · smallest · phone call

- The trash: cut down. Nine apartments, one bin. She did the division herself, out loud.

**Ruling_PatrolSighting** · smallest · phone call

- The light: cut in half. He saw purple. Purple isn't a crime. I got to say that in a room with a flag in it.

**Ruling_PatrolSighting_Helped** · smallest · phone call

- The light: out. You had curtains up. I showed her your picture of nothing, and she said, "I don't see anything," and I said, "Exactly."

**Ruling_CustomerTalks** · smallest · phone call

- CI-1: cut down. A person having the worst week of their life isn't always a good witness to somebody else's.

**Ruling_CustomerTalks_Helped** · smallest · phone call

- CI-1: cut right down. They owe you money. She wrote the date down and drew a little circle around it.

**Ruling_PlainView** · smallest · phone call

- The door: cut in half. A coat and a third of a chair. I think you may have the best-measured door in the county.

**Ruling_PhoneSeized** · smallest · phone call

- The phone: mostly out. It never says "phone"! I asked them to show me where it says "phone," and we all just sat there.

**Ruling_NotArgued** · smallest · phone call  
*Worked, but there was only time to argue the best ones.*

- I had the other one ready, too. She gives me so many minutes, so I took the best ones in. I'm sorry. It was good work.

**Ruling_PaperworkGap** · smallest · phone call  
*Thrown out for a break in the chain of custody, worked on or not.*

- And a free one! Two times on one bag, and they don't match. It's out. I love a clock.

**Ruling_Stands** · smallest · phone call  
*Everything nobody worked on, and everything with no weak spot, said once for all of them.*

- The rest stands as it was. It's better you hear that from me than from the folder.

**Ruling_AllStands** · smallest · phone call  
*In place of Ruling\_Stands, when nothing in the file changed.*

- Nothing's moved. It all stands, just as it was. It's better you hear that from me than from the folder.

**MailFrom** · full · paper note  
*After a call to the public defender's office.*

- I haven't forgotten you. You're third on the pile now, and it's a good pile to be third on. - R.A.

### Mr. Loring

**Explains_NeighborTip** · full · face to face

- An anonymous caller. I'm fond of those. They're brave until somebody asks a second question, and I employ a man for second questions.

**Explains_SmellComplaint** · full · face to face

- An odor. One can't photograph an odor, so let's photograph everything that might have made it.

**Explains_WitnessStatement** · full · face to face

- A witness who saw it for "about a minute." I once held my breath for a minute, for a jury. They never forgot how long it was.

**Explains_UtilityRecords** · full · face to face

- Electricity. The wiring in that building is a scandal, and for once a scandal is on our side. Hire an electrician who writes legibly.

**Explains_TrashPull** · full · face to face

- Refuse, from a shared bin. I shall enjoy the word "shared." I may say it four or five times.

**Explains_PatrolSighting** · full · face to face

- A purple light, seen from a car. Go and stand where the car was. If you see less than he did, bring me the picture.

**Explains_CustomerTalks** · full · face to face

- A confidential informant. Confidential, until one looks at who owes whom. Do you keep a list? Of course you do.

**Explains_UndercoverBuy** · full · face to face

- The officer who bought from you. I've seen the tape. He's very good, and you're very polite. I can do nothing with it, and I'd sooner say so now.

**Explains_PlainView** · full · face to face

- What the deputy saw through the door. I'd like to know what a door like that allows a person to see. Measure it.

**Explains_SearchRecord** · full · face to face

- The search itself. Think of it as a shelf. We don't lift things off the shelf. We see about the brackets.

**Explains_ProductSeized** · full · face to face

- The product, weighed twice. They've been careful, which I admire and regret.

**Explains_GrowSeized** · full · face to face

- One plant, nine portraits. It goes if the search goes. Until then, it's the star of the file.

**Explains_PackagingSeized** · full · face to face

- A scale and small bags. They call it equipment. In my house it would be called baking, but I do see the difficulty.

**Explains_CashSeized** · full · face to face

- The cash. Set it aside. Money has its own hearing, its own forms and its own very dull judge.

**Explains_PhoneSeized** · full · face to face

- Your telephone. A telephone generally wants a warrant to itself. Do read theirs, and look for the word.

**Ruling_Cut** · full · phone call

- That one's been cut down. She read it, she sighed, and she cut it. I live for the sigh.
- Cut down, and handsomely. Whatever you did this week, you did it properly.

**Ruling_Out** · full · phone call

- That one's out altogether. I'm looking at the space where it was.

**Ruling_NotArgued** · full · phone call

- One of yours I kept in my pocket. One doesn't show a judge everything. She starts to look for the pattern.

**Ruling_PaperworkGap** · full · phone call

- And one came free: a time on a bag that no clock could agree with. No charge for that. Well. Some charge.

**Ruling_Stands** · full · phone call

- The rest stands. I won't dress it up. I've dressed up everything else.

**Ruling_AllStands** · full · phone call

- It all stands, I'm afraid. She read every word and moved nothing. We still have the morning itself.

### Judge Whitlow

**Bail_Charges** · smallest · face to face  
*The bail, added up out loud: one line for each step of the sum on the screen.*

- The charges come to {BailCharges}. That's from a table. I don't get to have feelings about the table.

**Bail_Prior** · smallest · face to face

- You've been here before, so it goes up. I didn't invent the arithmetic. I only do it.

**Bail_MissedCourt** · smallest · face to face

- You've missed a court day before. I waited for you. I had a sandwich, and I waited. That goes on here.

**Bail_TieRent** · smallest · face to face

- Rent on time, every week, in that building. That's worth something. It comes down for that.

**Bail_TieJob** · smallest · face to face

- You have work. Good. It comes down.

**Bail_TieSpeaker** · smallest · face to face

- Somebody rang my clerk to say they'd speak for you. They rang twice, in case we'd lost it. It comes down.

**Bail_NoTies** · smallest · face to face

- Is there anybody who'd be surprised if you left town? ...All right. I do have to ask.

### Hollis

**Found_NeighborTip** · smallest · phone text  
*After the work on a weak spot: what it turned up. The \_Helped one plays when something from before the arrest helps.*

- Your neighbor gave me dates, times and a floor plan. It's a very good floor plan. I'll see what I can do. Hollis

**Found_NeighborTip_Helped** · smallest · phone text

- Your neighbor talked for an hour. There was cake. She only ever said "visitors." I asked what sort. She said, "People." Hollis

### Kai

**LetterYes** · full · phone text  
*Asked to speak for the player in court. Only people who trust them are on the list.*

- a character witness?? i have SO much character. what time. what do i wear. am i under oath right now

**MailFrom** · full · paper note  
*Mail call in county: a note from whoever the player's one call was to, two days old.*

- it's a LETTER. i bought a stamp. did you know they're just out there. ok so your door is still there and i'm good and that's all my news

### Lenny

**LetterYes** · full · phone text

- I was going to offer. The shirt's already ironed. I've been waiting for you to ask so I'd have a reason to have ironed it - Lenny

**MailFrom** · full · paper note

- There's been a new chair at the bus stop. It isn't very comfortable, but I thought you'd like to know something changed - Lenny

### Nadia

**LetterYes** · full · phone text

- I can't stand up in that room. I work down the hall from it. I can write one page, and it will be a very good page.

**MailFrom** · full · paper note

- They read these. So: the weather has been mild. I hope you are asking questions. Sincerely, N.

### Tobes

**LetterYes** · from stage 3 · full · phone text

- oh wow. me? yes. a hundred percent. i'll say we go way back. how far back do we go

### Wren

**LetterYes** · from stage 3 · full · phone text

- Yes. I'd have to leave before my shift. I've practiced it already. Is it okay that I practiced it?

### Maxine

**BondCall** · smallest · phone call  
*Once a day at a random hour, four rings. During a sale more often than seems fair.*

- It's Maxine. You picked up. That's all I wanted. Go on back to your life.
- Night Heron, sweetheart. I just like to hear it ring and then stop.
- Two rings! You're getting quicker. I'm putting a star next to you.
- Did I interrupt something? I always interrupt something. It's a gift.
- You sound like you're standing in a doorway. Go on, finish up with them. I never heard a thing.
- Eat something with a color in it. That isn't in the contract. I just say it.
- Still in town? Still in town. Good. I'd miss this.

**BondMissed** · smallest · phone text

- Four rings and no you, sweetheart. I'm writing it down in pencil. Next time it's pen.

**BondStrike** · smallest · phone text  
*A miss that makes a strike. BondMissed is for one that doesn't.*

- You didn't pick up, sweetheart. I'm sorry. This one's in pen.

**MailFrom** · full · paper note  
*After a call to Night Heron.*

- I can't call you in there, and it's thrown my whole day off. You'd better pick up when you're out, sweetheart. Maxine

### Deputy Coombs

**VisitKnock** · smallest · at the door  
*Supervised release: he's coming in either way. The thirty seconds start here.*

- It's Coombs, 4B. It's one of my evenings.
- Same knock as before, 4B. Only this time I come in at the end of it.
- Sheriff's office. I'm going to count the stairs again, from the bottom. Then I'm coming in.

**VisitClean** · smallest · at the door

- A kettle, a bed and that file on the table. You're doing the reading. Good.
- I sign here to say I looked. I looked. Good night, 4B.
- That's the tidiest closet in the building. I've seen a few now. I don't say it to everybody.

### Mr. Pruitt

**MailFrom** · full · paper note

- THE RENT IS NOT LATE YET. THIS IS A LETTER BECAUSE THEY WOULD NOT LET ME CALL. THE DOG CHOSE THE STAMP. -MGMT

### Somebody else

**MailFrom** · full · paper note  
*Addressed to "Whoever called on Tuesday". It got there.*

- I don't know your name, so I've put "whoever called." The soup came out well. I made too much. It's in the freezer, if you ever get the number wrong again.

### Mom

**MailFrom** · from stage 3 · full · paper note

- They said no food, so this is a drawing of soup. The orange bits are carrots. I love you. Call me on a number that lets me talk.

### Plumber

**MailFrom** · from stage 3 · full · paper note

- wrong address

## What the game tells the story

Every scene starts on an event. Most are named after a row of a table in [Data/Custody](../../Data/Custody/):

| Event | Rows of |
| --- | --- |
| `Custody.Scene.`… | DT_CustodyScenes |
| `Custody.Week.`… | DT_CustodyEvents |
| `Custody.County.`… | DT_CustodyEvents |
| `Custody.Call.`… | DT_PhoneCalls |
| `Custody.Out.`… | DT_ReleaseRoutes |
| `Custody.Rule.`… | DT_Conditions |
| `Custody.Spot.`… | DT_WeakSpots |
| `Custody.Work.`… | DT_DefenseWork |
| `Custody.Deal.`… | DT_Deals |
| `Custody.Sentence.`… | DT_SentenceLadder |
| `Custody.Routine.`… | DT_InsideRoutines |

The rest are these.

| Event | When it comes |
| --- | --- |
| `Case.Whisper.AskingAround` | a sign: somebody has been asking about the player. True while a case is open and still thin, and now and then false |
| `Case.Whisper.SameCarTwice` | a sign: the same car, two nights running. True once police may follow the player, and now and then false |
| `Case.Whisper.RecordsPulled` | a sign: the power bills or the trash. Only once one of those is in the file |
| `Case.Whisper.NewCustomerTooKeen` | a sign: a customer who asks too much. Only once the player has sold to him |
| `Case.Whisper.FriendOnTheForce` | a sign: a judge has signed a warrant, and it's for tomorrow morning. Never false |
| `Case.Search.Started` | six in the morning, with a search warrant for the player's home |
| `Case.Search.Empty` | the search found nothing, and what's left in the file isn't enough for an arrest, so they leave |
| `Custody.Property.Listed` | the last thing is in the tray |
| `Custody.Prints.Done` | the tenth finger is clean |
| `Custody.Photo.Blank` | the photo is taken with the blank face |
| `Custody.Photo.Tired` | the photo is taken with the tired face |
| `Custody.Photo.Smiling` | the photo is taken with the smiling face |
| `Custody.Photo.Sorry` | the photo is taken with the sorry face |
| `Custody.Answer.Lawyer` | the player presses "I want a lawyer", the first button on screen from the first question to the last |
| `Custody.Guess.Made` | the player has picked the memory they think gave them away |
| `Custody.Guess.Checked` | the file has shown which line it really was: the strongest lead that has a weak spot, so a right guess is a place to start |
| `Custody.File.Open` | the whole file is on the table |
| `Custody.File.Closed` | the lawyer's questions are used up, or the player closes the file |
| `Custody.Bail.Added` | the last step of the bail sum is on screen |
| `Custody.Out.Arrived` | the player is outside the Halcyon again |
| `Custody.Home.Arrived` | in through the player's own door with the week ahead, whatever time it is |
| `Custody.Home.Later` | in through the player's own door for the first time since the latest arrest, after no week out: they waited inside, or took the deal at the hearing |
| `Custody.LetGo` | there isn't enough for a charge, so the player goes home before the phone call |
| `Custody.Box.Collected` | the morning after the box was kept |
| `Custody.Search.Fell` | the rulings threw out the search, straight after the weak spots are read out |
| `Custody.Rulings.Done` | every ruling has been read out and there is still a case |
| `Custody.Dropped` | every ruling has been read out and there is no case left |
| `Custody.Lie.Found` | the rulings are over, there is still a case, and something the player said in the questions wasn't true |
| `Custody.Visit.Found` | a deputy's visit ends with something seen |
| `Custody.CheckIn.Later` | the second check-in, and each one after it |
| `Custody.Strike.First` | the first rule is broken |
| `Custody.Strike.Second` | the second rule is broken |
| `Custody.Revoked` | the third strike, when it came from a broken rule: the rest of the week is spent inside. Not after an arrest on bail or a missed court, which have their own scenes |
| `Custody.PaymentMissed` | the rest of the bond money is late |
| `Custody.ArrestedAgain` | an arrest while already out on bail |
| `Custody.ChargesAdded` | a sale from the week catches up while the player is waiting inside, in court or in county: the same case, with more in it |
| `Custody.Inside.Waiting` | the week starts in county, because the player waited inside. The moments in county can play in this week too |
| `Custody.Court.Late` | the player gets to court after nine |
| `Custody.Court.Missed` | court is over for the day and the player never came |
| `Custody.Court.Brought` | the next morning, after a missed court |
| `Custody.Court.Over` | still at the courthouse, after a verdict or a sentence that lets the player walk out |
| `Custody.Court.Home` | on the way home from the courthouse |
| `Custody.Plead` | the player pleads guilty without a deal |
| `Custody.Verdict.Won` | the player made them prove it, and they couldn't |
| `Custody.Verdict.Lost` | the player made them prove it, and they did |
| `Custody.LastWord.Written` | the sentence comes next, and the player wrote something in the week |
| `Custody.LastWord.Unwritten` | the sentence comes next, and the player wrote nothing |
| `Custody.Served.FirstOffender` | the last day of the program |
| `Custody.Served.Probation` | the last day of probation |
| `Custody.Served.County` | the last morning of a county stay |
| `Custody.Broken` | too many rules broken on a program or probation, so county after all. Not when a new arrest ended it |
| `Custody.Fine.Call` | part of a fine is late |
| `Custody.FineCollected` | a late part of a fine is taken from the bank or the jar |
| `Custody.CourtCosts` | a case has ended, a dropped one too, and the court costs are owed |
| `Custody.BondOwed` | a case has ended with some of the bondsman's fee still to pay |
| `Custody.Fine.Paid` | the last part of a fine is in |
| `Custody.County.Arrived` | a county sentence starts |
| `Custody.Soup.Due` | Friday, with a soup still owed |
| `Custody.Home.FromInside` | home after a county stay |

And a scene can ask about these. Besides them there are `Case.Has.` with a kind of evidence that is in the file, `Case.Talked.` with a regular who talked to the police, `Custody.Speaks.` with a regular who will speak for the player, and every `Story.` flag the dialogue has set.

| Asks | True when |
| --- | --- |
| `Arrest.Raid` | it was a raid |
| `Arrest.Door` | a deputy saw too much at the door |
| `Arrest.Warrant` | nobody searched the room: the arrest comes from the sales alone |
| `Arrest.Gate` | it came on the morning the player left county, for a sale from before court |
| `Arrest.First` | it is the player's first arrest |
| `Arrest.Again` | the player has been arrested before |
| `Case.Searched.Never` | nobody has searched the player's home in this run |
| `Case.Searched.Before` | somebody has, whatever they found |
| `Custody.Lawyer.Defender` | the public defender has the case |
| `Custody.Lawyer.Hired` | the player's own lawyer has it |
| `Case.Guess.Right` | the player guessed the strongest lead that has a weak spot |
| `Case.Guess.Wrong` | the player guessed something else |
| `Case.Guess.Buyer` | the player guessed the undercover buyer: true, and nothing to work on |
| `Arrest.Searched` | the police searched the room at this arrest, not on an earlier day |
| `Case.Paperwork.Gap` | two times on one bag don't match |
| `Case.Paperwork.Whole` | the paperwork is right |
| `Case.Weak` | there is a last offer, and less than beyond a reasonable doubt is left when court opens |
| `Case.Strong` | there is no missed court, and the case is still beyond a reasonable doubt |
| `Case.NoOffer` | court was missed yesterday, so there is no last offer, and neither of the two above is true |
| `Case.Cut.Some` | the rulings took something out of the file or made it count for less |
| `Case.Cut.None` | the rulings changed nothing |
| `Case.Search.Fell` | the rulings threw out the search |
| `Doreen.Friend` | `Story.Doreen.Friendly` is set |
| `Doreen.Cold` | `Story.Doreen.Cold` is set |
| `Doreen.Stranger` | neither: the two of them never got that far |
| `Doreen.NotesGiven` | her day 2 scene for what she is now has already played, on an earlier arrest |
| `Kai.Near` | Kai has been to the door, still comes round, and isn't on the stay-away list |
| `Kai.Away` | one of those isn't true |

## What the story tells the game

| Event | What it means |
| --- | --- |
| `Custody.Questions.Ready` | the first question can be asked |
| `Custody.Questions.One` | the first question has its answer |
| `Custody.Questions.Two` | the second question has its answer |
| `Custody.Answer.Answer` | the player answered |
| `Custody.Answer.Dodge` | the player dodged, so Pike says one of his Reveals lines |
| `Custody.Guess.Open` | the memories are over: show them side by side and let the player pick |
| `Custody.Phone.Back` | the phone is on again, and everything arrives |
| `Custody.Call.TookMoney` | the player let Mom send the money |
| `Custody.Box.Kept` | the player keeps the box for a night |
| `Custody.Box.Refused` | the player says no to the box |
| `Custody.List.Answered` | the player answered somebody on the stay-away list |
| `Custody.List.Ignored` | the player didn't |
| `Custody.Soup.Borrowed` | the player borrowed a soup |
| `Custody.Statement.Detective` | the player told Pike something real |
| `Custody.Statement.Phone` | the player said something real on the recorded phone |
| `Custody.Statement.Cell` | the player told Denny something real |

## Words the game fills in

- **{Bail}** The bail the judge has just set. *From: the bail sum, from DT_CaseCharges and DT_CustodyRules (stage 2).*
- **{BailCharges}** The bail for the charges alone, before anything is added or taken off. *From: DT_CaseCharges (stage 2).*
- **{BondDue}** The day the rest of the bondsman's fee is due. *From: the bail week's calendar (stage 2).*
- **{BondLater}** What is still to pay on the bondsman's fee. *From: PayLaterPercent in DT_ReleaseRoutes, of the bail (stage 2).*
- **{BondNow}** What the bondsman wants today. *From: PayNowPercent in DT_ReleaseRoutes, of the bail (stage 2).*
- **{BoxPay}** What keeping the box for a night pays. *From: PaysUSD of OneBox in DT_CustodyEvents (stage 2).*
- **{CallMoney}** What Mom offers to send. *From: EffectAmount of Mom in DT_PhoneCalls (stage 2).*
- **{CashCarried}** The cash the player had on them at the arrest. *From: the arrest (stage 2).*
- **{CourtCosts}** What the court charges when a case ends. *From: the event that says it's owed (stage 2).*
- **{CourtDay}** The day of the week court is. *From: the bail week's calendar (stage 2).*
- **{FineAmount}** The whole fine. *From: FineUSD in DT_SentenceLadder (stage 2).*
- **{GraceDay}** The last day late rent is accepted. *From: DT_Bills.*
- **{GuiltyPercent}** The chance of a guilty verdict, as a percent. *From: the odds the screen shows before the choice (stage 2).*
- **{OfferEnds}** The last day the midweek offer is good. *From: ExpiresDay of Midweek in DT_Deals (stage 2).*
- **{PlayerName}** The player character's name: Ash unless the player picks another. *From: The character card (version 5); Ash until then.*
- **{Questions}** How many questions the lawyer has time for. *From: QuestionsAtVisit in DT_Lawyers (stage 2).*
- **{RentDay}** The day of the week rent is due. *From: DT_Bills.*
- **{RentOwed}** Rent owed at eviction, with fees. *From: the rent system.*
- **{RentWaitDays}** How many more days Mr. Pruitt waits for the rent after the call. *From: EffectAmount of Pruitt in DT_PhoneCalls (stage 2).*
- **{RulingsDay}** The day the judge's rulings come. *From: the bail week's calendar (stage 2).*
- **{SentenceDays}** How many days the sentence runs. *From: DaysOutside in DT_SentenceLadder (stage 2).*
