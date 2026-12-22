# Felonious Activity: the crew script

*Made by `python3 Tools/story.py build` from [DT_CrewScenes](../../Data/Story/DT_CrewScenes.csv), [DT_CrewLines](../../Data/Story/DT_CrewLines.csv) and [DT_CrewCast](../../Data/Story/DT_CrewCast.csv). Don't edit this file: change the tables and run the build again.*

Everything the people who work for you say, one person at a time. Who they are, and how to tell that one of them is about to leave, is in [the crew's story](crew-story.md). Words in braces, like {Raise}, are filled in by the game.

| Who | Job | Lines |
| --- | --- | --- |
| [Kai](#kai) | Runner | 36 |
| [Lenny](#lenny) | Handyman | 36 |
| [Doreen](#doreen) | Lookout | 33 |
| [Wren](#wren) | Runner | 35 |
| [Tobes](#tobes) | Runner | 35 |
| [Sal](#sal) | Handyman | 34 |
| [Mitch](#mitch) | Runner | 21 |
| [Juno](#juno) | Runner | 36 |
| [Tansy](#tansy) | Trimmer | 36 |
| [Ivo](#ivo) | Grower | 36 |
| [Odell](#odell) | Lookout | 34 |
| [Bonnie](#bonnie) | Shop attendant | 35 |
| [Ansel](#ansel) | Bookkeeper | 32 |
| [Rhonda](#rhonda) | Handyman | 34 |
| [Cabot](#cabot) | Driver | 35 |
| [Dario](#dario) | Cook | 35 |
| [Etta](#etta) | Breeder | 34 |
| [Clement](#clement) | Enforcer | 33 |
| [Family (a spare voice)](#family-a-spare-voice) | Any | 29 |
| [Grumble (a spare voice)](#grumble-a-spare-voice) | Any | 29 |
| [Student (a spare voice)](#student-a-spare-voice) | Any | 29 |

## Kai

The old coworker, now with a route. The easiest person to like and the hardest one to keep a secret near. The one a manager can grow out of.  
*Lowercase, fast, a joke in front of anything that matters. Never puts a full stop at the end of a text.*  
**When it's slipping:** He starts ending his texts with a full stop.

### Being hired: Kai

**Kai:** ok so i heard you need somebody who knows everybody. hi

**Kai:** i'd need {UpFront} up front. i asked around what you're supposed to say, and that's what you're supposed to say

- ▸ *(Pay {UpFront})* → `04`
- ▸ *You tell everybody everything* → `03`
- ▸ *Not yet* → `05`

`03` **Kai:** i tell everybody everything about ME. nobody's ever gotten one thing out of me about you. ok one. it was a nice thing

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Kai:** yo. YO. ok. i'm being professional. do we shake hands? is there a form?  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Kai:** say less. i'll be around. i'm always around. it's kind of my whole thing

### Something that isn't work: Kai

> *He asks in person, looking at anything but the player.*

**Kai:** so this isn't work. it's the old work. they're doing a reunion for everybody the robot replaced

**Kai:** the robot's invited. i'm not kidding. it sent the invitation

- ▸ *I'll come with you* → `03`
- ▸ *I can't* → `04`

`03` **Kai:** W. ok. we stand by the wall where the vending machine was, for six minutes, and then we leave. that's the whole plan  
<sub>event `Crew.Favor.Done`</sub>

`04` **Kai:** no yeah. that's fair. i'll wave at the wall for you

### On the job: Kai

| When | What they say |
| --- | --- |
| `FirstShift` | first day done. nobody asked what was in the bag. one guy asked if i was the pizza. i let him believe |
| `GoodShift` | every door opened. every single one. do you know how rare that is. i rode home with no hands |
| `GoodShift` | somebody tipped me a mango. i don't know what the rules are on mangos. i ate it |
| `GoodShift` | yo a lady on the top floor says i'm punctual. ME. i made her say it again |
| `GoodShift_Warm` | i used to deliver sandwiches for a gold star. this is better. don't tell the app. don't tell the star |
| `GoodShift_Cold` | done. everybody got theirs. |
| `NoShow` | ok so i didn't go today. i had a flat, and then i had a nap about the flat. i'm sorry. it won't be a thing |
| `NoShow` | so today got away from me. i was ready. i had the shoes on. i don't have a better version of this |
| `AsksRaise` | ok so everybody i know makes more than me, and i know everybody. {Raise} a shift? |
| `AsksRaise_Cold` | it should be {Raise} a shift. you know it should. |
| `RaiseGiven` | W. big W. i told my bike. i'm getting it a bell |
| `PayCut` | oh. ok. i mean. is it me or is it the money. you can say if it's the money |
| `PayLate` | hey so friday came and went. {WagesOwed}. i'm not worried. i've told like four people how not worried i am |
| `PaidLate` | got it. we're good. you could've just said tho. i'd have waited if you said |
| `Guilty` | ...yeah. ok. yeah. it was a little, and then it was a little again. i was gonna put it back. i don't know with what |
| `Innocent` | me? you think i... i tell everybody everything. how would i even keep that a secret |
| `Arrested` | it's me. they got me. it's {CrewBail}. they gave me a sandwich and i rated it out of habit |
| `BailedOut` | you got me out. i told the guy next to me you would and he said nobody ever does. i wish you'd seen his face |
| `LawyerSent` | i'm home. the lawyer you sent has a briefcase with nothing in it. i looked. i said zero words in there. me. zero |
| `LeftInside` | i kept telling them somebody was coming. every day. i had a whole speech about you. anyway. i'm home. |
| `OutEarly` | they let me go. just like that. some guy said "you're done" and gave me my shoelaces. so. hi. what'd i miss |
| `TurnedDownOffer` | some people offered me more than you pay. i said i already have a job. i've never gotten to say that before |
| `Quit` | i'm gonna go back to the sandwiches. it's not one thing. you're still {PlayerName}. i just can't work for you. |
| `Scared` | there's cruisers everywhere and i keep riding past them with my face like this. i can't do it. i'm sorry. i'm really sorry |
| `Poached` | i took another job. i wanted you to hear it from me. usually everybody hears it from me |
| `Fired` | so that's it? like the robot, except the robot called after to ask how i felt. ...ok. i'll leave the bag by the door |
| `Fired_Paid` | a whole week? the robot didn't give us anything. ...ok. ok. see you around. i mean it. i'm around |
| `CaughtLeft` | i hope you're ok. i mean that. but i gotta not be near this for a while. it's not you. it's like seventy percent not you |
| `CaughtStayed` | everybody asked if i was quitting. i said quitting what. i don't have a job. i have a friend with errands |
| `Promoted` | me. in charge. of people. do i get a chair? i don't need a chair. ...can it spin? |
| `GoodShift_Manager` | i made a schedule. it has colors. nobody's read it. i've read it like six times. it's beautiful |
| `Mistake_Runner_LightBags` | two people say theirs was light. i didn't weigh them because i didn't think i was a person who had to. that's on me |
| `Mistake_Runner_BroughtFriend` | so a guy came along for some of it. he's cool. he's from the taco truck. ok i heard it as i typed it |
| `Mistake_Runner_LostChange` | i messed up the change on a big one. i was doing the math and a dog looked at me |
| `Mistake_Manager_DoubleBooked` | i put two people on one thing and nobody on the other thing. the schedule had colors. i got distracted by the colors |
| `Mistake_Any_CameBack` | i know it was midnight. i left my charger. i was at 2%. what if you needed me |

## Lenny

The regular with the bad back, back at a job he's good at. Careful, proud and easily moved. A bad week is a bad week and never a joke.  
*Whole, polite sentences that describe exactly what happened. Signs every text "- Lenny".*  
**When it's slipping:** He signs "- Leonard", the way he'd sign a letter to a company.

### Being hired: Lenny

**Lenny:** I heard you've got things that need fixing. I've got hands that need something to do. It seemed like somebody should introduce us.

**Lenny:** I'd need {UpFront} before I start. I don't own as many wrenches as I used to.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *How's the back?* → `03`
- ▸ *Not yet* → `05`

`03` **Lenny:** Bad. It's been bad since the number nine bus. It's better when it's bent over something that can be fixed.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Lenny:** Thank you. I'll be on time. If I'm not, it won't be because I forgot. I don't forget this kind of thing.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Lenny:** That's all right. I'll be at the bus stop. I'm not waiting for a bus. I just like to see how they're doing.

### Something that isn't work: Lenny

> *The two answers both help him. There is no wrong one.*

**Lenny:** This isn't about the job. It's a form from the bus pension. I've had it on the table since spring.

**Lenny:** It asks who to call if something happens. I wrote "the bus." I don't think they'll take the bus.

- ▸ *Put me down* → `03`
- ▸ *Put Marjorie down* → `04`

`03` **Lenny:** There's a box for what you are to me. It's a small box. ...I'll write small.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Lenny:** She'd say yes before I asked. That's why I haven't asked. ...Would you hold the pen? No. No, I can hold it. Just stay there.  
<sub>event `Crew.Favor.Done`</sub>

### On the job: Lenny

| When | What they say |
| --- | --- |
| `FirstShift` | I fixed what you asked, and one thing you didn't. The hinge was upset. No charge for the hinge - Lenny |
| `GoodShift` | Everything works that didn't. I stood and listened to it for a while. That's the good part of the job - Lenny |
| `GoodShift` | I had a screw left over. I went back and found where it lives. A younger man would have kept quiet - Lenny |
| `GoodShift` | My hands woke up before I did today. I just followed them around - Lenny |
| `GoodShift_Warm` | I told my sister I'm working. She asked who for. I said a friend. She wrote it on her calendar - Lenny |
| `GoodShift_Cold` | The work is finished. I put everything back where it was - Leonard |
| `NoShow` | I didn't come today. It was a bad one. I won't dress it up. Next time I'll be there, and I'll be shaved - Lenny |
| `NoShow` | It was my back today. I got as far as the stairs, and we talked it over. The stairs won - Lenny |
| `NoShow` | I wasn't there. I didn't like the sound of my own excuse, so I've left it out - Lenny |
| `NoShow` | It was another one of those days. I'm not going to promise anything. I've put the alarm clock where I can see it - Lenny |
| `AsksRaise` | I've written this four times. {Raise} a shift. There. The first three had an apology in them - Lenny |
| `AsksRaise_Cold` | {Raise} a shift would be the going rate. I expect you know that - Leonard |
| `RaiseGiven` | Thank you. I sat in the truck a minute. It's been a long time since a number went the right way - Lenny |
| `PayCut` | I understand. Things go down. I've been under enough buses to know which way things go - Lenny |
| `PayLate` | It's about Friday's money. {WagesOwed}. I don't like to ask. I've asked you for enough things through that door - Lenny |
| `PaidLate` | It came. I paid the gas company before I could think about it. The gas company says hello - Lenny |
| `Innocent` | No. I've sold things of mine I shouldn't have. I never took a thing of yours. I'd like that written down somewhere, even if it's only in your head. |
| `Arrested` | Hello, kid. It's Lenny. They've got me. It's {CrewBail}. I'm not asking. I'm describing. ...It's the same blanket. |
| `BailedOut` | I told the man at the desk a friend was coming. He said they all say that. Then it was true. I wish you'd been there to see me be right - Lenny |
| `LawyerSent` | I'm home. Your lawyer did the talking. I sat there like a coat. I've never been so glad to be a coat - Lenny |
| `LeftInside` | I'm home. I had time to think. I worked out who I'd have called, if it was you in there. It didn't take long - Leonard |
| `OutEarly` | They let me out early. I asked why, and the fellow said don't ask why. So I'm telling you, because you'd ask why - Lenny |
| `TurnedDownOffer` | A fellow offered me more money. Nice shoes. I said I already work for somebody who opens the door - Lenny |
| `Quit` | I won't be coming in. I kept hoping it would be like it was, and I'm too old to hope on an empty stomach - Leonard |
| `Scared` | There's a police car on every street I know, and I know all of them. My hands shake enough as it is. I'm sorry - Lenny |
| `Poached` | I've taken another position. It's more money, and they don't know me. I'll miss being known - Lenny |
| `Fired` | Well. I've been let go by better garages. ...That's not true. You were the best one. I'll get my coat. |
| `Fired_Paid` | That's a week's money for no work. I ought to argue. ...I'm not going to argue. You take care of your hands. |
| `CaughtLeft` | My sister heard. She's standing next to me while I type this. I have to stop. I'm sorry - Lenny |
| `CaughtStayed` | I'm still here. I've been left by enough people to know how it's done, and I don't care for it - Lenny |
| `Promoted` | In charge? Of other people? I can't tell the dishes what to do. ...I'd be honored. I'll wear the good shirt. |
| `GoodShift_Manager` | I went round and asked if everybody had what they needed. One of them asked me the same thing. I wasn't ready for it - Lenny |
| `Mistake_Handyman_Loud` | I drilled at dinner time. I heard a whole family stop chewing. I finished the hole, because half a hole is worse - Lenny |
| `Mistake_Handyman_Redo` | I fixed it wrong. It's a special kind of wrong, where it works until you leave. I'll come and do it over - Lenny |
| `Mistake_Manager_DoubleBooked` | I sent two people to the same job. They got on well. The other job is still waiting. It's very patient - Lenny |
| `Mistake_Any_CameBack` | I came back for my charger. It was midnight. I took my shoes off so nobody would hear, and then I dropped them - Lenny |

## Doreen

The neighbor in 4A, finally asked to do what she's always done. Files the player under 4B for life, whatever the address is now.  
*Notes on flowered stationery that start with 4B and end "- D." Dry, exact, a little lonely.*  
**When it's slipping:** She signs "- 4A", as if the two of them had never met.

### Being hired: Doreen

**Doreen:** I've got a chair, a thermos and a notebook, dear. I've been doing this job for thirty-one years. I'd only like somebody to do it for.

**Doreen:** {UpFront} to begin with. I looked up what a night watchman gets, and I took off a bit for the uniform.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *What do you write down?* → `03`
- ▸ *Not yet* → `05`

`03` **Doreen:** Everything. But there are two kinds of notebook, dear. The kind you show people, and the kind you don't. You'd be getting the second kind.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Doreen:** Then it's settled, 4B. I don't care how many addresses you've got now. That's how you're filed.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Doreen:** As you like. I'll be watching either way. It's only a question of who I tell.

### Something that isn't work: Doreen

> *The box has holes in it, and two eyes.*

**Doreen:** This isn't about the window, dear. Sergeant has the vet on Thursday, and he can't know.

**Doreen:** Would you carry the box? He thinks well of you. I'd sooner he was angry with both of us.

- ▸ *I'll carry him* → `03`
- ▸ *I can't on Thursday* → `04`

`03` **Doreen:** Bless you. He won't forgive either of us until Sunday. It's so much nicer to be not forgiven with somebody.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Doreen:** Of course, dear. I'll tell him it was your idea.

### On the job: Doreen

| When | What they say |
| --- | --- |
| `FirstShift` | 4B. My first day. Two dog walkers, one jogger who wasn't dressed for it, and a van that turned around. I've given the van its own page. - D. |
| `GoodShift` | 4B. Nothing happened, and I watched all of it. - D. |
| `GoodShift` | 4B. A man stood on the corner for seven minutes. He was waiting for his wife. She was worth it. - D. |
| `GoodShift` | 4B. I took Sergeant along. He's very good. He looks at people until they remember somewhere to be. - D. |
| `GoodShift_Warm` | 4B. I carried the mail for twenty-six years, and nobody once asked me what I'd seen. It's nice to be asked, dear. - D. |
| `GoodShift_Cold` | 4B. The hours were done. There is nothing you need to know. - 4A |
| `NoShow` | 4B. I missed today. My hip wouldn't hear of it. I watched the hallway through my peephole instead, to keep my hand in. - D. |
| `AsksRaise` | 4B. I've looked up what a night watchman gets, and he's allowed a television. {Raise} a shift, please. - D. |
| `AsksRaise_Cold` | 4B. {Raise} a shift. I've written down the date I asked. - 4A |
| `RaiseGiven` | 4B. Thank you, dear. Sergeant is having the good tin tonight. - D. |
| `PayCut` | 4B. I saw the new figure. A man did that to me once, in 1983. I still write to him about it. - D. |
| `PayLate` | 4B. {WagesOwed}, and Friday's gone. I delivered a great many late bills in my time. I know what they look like from the outside. - D. |
| `PaidLate` | 4B. Received, with thanks. I've turned the page over. The other side's blank. - D. |
| `Innocent` | I have a notebook that says what time you buy milk, dear. If I'd taken something, I'd have written it down. |
| `Arrested` | It's Doreen, dear. I'm being held, if you please. It's {CrewBail}. I've told them their clock is four minutes slow. |
| `BailedOut` | 4B. Thank you for the bail. I've bought Sergeant a piece of fish and told him who it's from. - D. |
| `LawyerSent` | 4B. I'm home. Thank you for the lawyer. We got on. I corrected two spellings on the form, and we left it at that. - D. |
| `LeftInside` | 4B. I'm home. Nobody had fed the cat. - 4A |
| `OutEarly` | 4B. They sent me home early. They said I'd been very helpful. I'd only asked for a cushion. - D. |
| `TurnedDownOffer` | 4B. A young man offered me money to watch the street for somebody else. I said no. I've described him on the back. - D. |
| `Quit` | 4B. I'll be watching for myself from now on. I was always going to look anyway. - 4A |
| `Scared` | 4B. There are more of them than there are of us, dear. I'm going to draw my curtains. I've never done that before. - D. |
| `Poached` | 4B. I've accepted another window. They asked very nicely, and I'd got out of the habit of being asked. - D. |
| `Fired` | I see. ...I did it for thirty-one years for nothing. I don't know why I ever charged. |
| `Fired_Paid` | A week's pay. That's manners, dear. The post office gave me a pen. |
| `CaughtLeft` | 4B. I won't be keeping watch any more. Somebody came with a badge and a list, and I found I didn't care to be on it. - D. |
| `CaughtStayed` | 4B. I should have seen them coming. I've gone over it every night, with the notes. I'm still at my post, dear. - D. |
| `Promoted` | In charge, dear? I've been running this floor for thirty-one years. It'll be nice to have it in writing. |
| `GoodShift_Manager` | 4B. Everyone was where they said they'd be. I checked twice, the second time from behind a newspaper. - D. |
| `Mistake_Lookout_Asleep` | 4B. I closed my eyes to listen better. I listened until supper. I'm mortified. - D. |
| `Mistake_Lookout_Loud` | 4B. I'm told one doesn't shout "police, dear" down a hallway. I've made a note of it. - D. |
| `Mistake_Manager_DoubleBooked` | 4B. I sent two people to one address. In twenty-six years I never once put a letter in the wrong box. I've had to lie down. - D. |
| `Mistake_Any_CameBack` | 4B. I came back at midnight for my charger. I've written myself down under suspicious persons. Fair is fair. - D. |

## Wren

Nadia's friend from the bar. Honest to a fault, on time and frightened, in that order. Would sooner carry a tray than a secret.  
*Starts with Hi. Apologizes for things that aren't her doing, and then says something lovely by accident.*  
**When it's slipping:** There's no Hi, and nothing to apologize for.

### Being hired: Wren

**Wren:** Hi. I've practiced this. I'm good with cash, I'm good with people who've had a long night, and I'm awake anyway.

**Wren:** It's {UpFront} to start. I wrote it on my hand, so I wouldn't say "whatever you think is fair."

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Does Nadia know?* → `03`
- ▸ *Not yet* → `05`

`03` **Wren:** I haven't told her. She sent me a list anyway. It's called "If you do it." It has twelve things on it.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Wren:** Thank you. Okay. I'm going to go outside and breathe, and then I'm going to be very good at this.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Wren:** Okay. That's okay. I'll un-practice it.

### Something that isn't work: Wren

> *She has clearly written this down first.*

**Wren:** Hi. This isn't work. There's karaoke at the bar, and nobody's signed up, and then the staff have to go first.

**Wren:** Could you come and clap? You don't have to sing. You don't even have to mean it.

- ▸ *I'll clap* → `03`
- ▸ *I can't make it* → `04`

`03` **Wren:** Thank you. I'm going to sing extremely quietly, so you'll have to clap on trust.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Wren:** That's okay. I'll clap for myself. I've seen it done.

### On the job: Wren

| When | What they say |
| --- | --- |
| `FirstShift` | Hi. I did it. I said "here you go" every time, like it was a drink. One person said "cheers." I think that was right. |
| `GoodShift` | Hi. Everybody was nice. A man held a door for me and I nearly told him everything. I told him it was cold. |
| `GoodShift` | Hi. All done, and my change is right. I counted at every corner. People think I'm looking for a bus. |
| `GoodShift` | Hi, it went fine. I've started saying "it went fine" before anyone asks. Is that suspicious? |
| `GoodShift_Warm` | Hi. I've had seven bosses, and you're the first one who's never thrown a towel at me. I just wanted to say that. |
| `GoodShift_Cold` | Done. The money's right. You can count it. |
| `NoShow` | Hi. I didn't come. I got as far as the corner, and there was a man in a parked car. He was eating soup. I know that now. |
| `AsksRaise` | Hi. I've been told nobody gives you what you don't ask for. So. {Raise} a shift? I'm pressing send with my eyes shut. |
| `AsksRaise_Cold` | It should be {Raise} a shift. I'm not going to say sorry for asking. |
| `RaiseGiven` | Hi. Thank you. I'd written a whole second message for when you said no. It was very dignified. I'll keep it. |
| `PayCut` | Hi. I saw it's less now. I went back over everything to find what I did. If you know what it was, could you tell me? |
| `PayLate` | Hi. It's about Friday. {WagesOwed}. I told my landlord you're usually so good about it. He said, "Who is?" |
| `PaidLate` | Hi. It came. Thank you. I can breathe out now. I'd been doing it in small bits. |
| `Guilty` | Yes. I'm sorry. Yes. I've been waiting for you to ask. Do you want it back? I've still got it. I couldn't spend it. |
| `Innocent` | No. I... no. I count everything three times because I'm scared of exactly this. ...I'd like to go home now, please. |
| `Arrested` | Hi. It's Wren. They've got me, and it's {CrewBail}, and they keep offering me water. Nobody's this nice about water. Please hurry. |
| `BailedOut` | Hi. I'm out. I said my name and nothing else. It was the longest conversation of my life. Thank you. Thank you. |
| `LawyerSent` | Hi. I'm home. The lawyer told me that saying nothing is allowed. I held on to it like a rail. |
| `LeftInside` | I'm out. You don't have to explain. I work in a bar. I know what it looks like when nobody's coming. |
| `OutEarly` | Hi. They let me go early. I don't know what I did. I didn't do anything. Is it worse if I say that twice? |
| `TurnedDownOffer` | Hi. Somebody offered me more money. I said no thank you. Then I said sorry. Then I ran a little. |
| `Quit` | I'm stopping. I've written it on a card, so I can't change my mind. It only has the one rule on it. |
| `Scared` | Hi. Two of them were outside, and I dropped my keys, and one picked them up and said "careful." I can't. I'm sorry. |
| `Poached` | Hi. I've got other work. I didn't say no fast enough, and then it had been a yes for a while. I'm sorry. |
| `Fired` | Oh. Okay. ...I knew it when you said my name. People only say my name for two reasons. |
| `Fired_Paid` | You didn't have to do that. ...I'm going to say thank you, and go before I make it strange. Thank you. |
| `CaughtLeft` | Hi. I can't come back. I'm sorry. I wrote you a long one, and then I crossed it all out, and this is what's left. |
| `CaughtStayed` | Hi. I'm still here. I'm terrified, but I was terrified before, so nothing's really changed. |
| `Promoted` | Me? I apologize to chairs. ...I'd write everyone a card. Can I write everyone a card? |
| `GoodShift_Manager` | Hi. Everyone did their jobs. I stood near them looking worried, and it seems to help. |
| `Mistake_Runner_LightBags` | Hi. Two of them were light, and people noticed. I said I'd look into it, and then I went and stood in an alley. I'm fine now. |
| `Mistake_Runner_BroughtFriend` | Hi. I'm so sorry. Somebody from work walked with me. I said I was dropping off keys. That's a lot of keys. |
| `Mistake_Runner_LostChange` | Hi. I got the change wrong on a big order. I do this for a living. I'd like to be told off, please. |
| `Mistake_Manager_DoubleBooked` | Hi. I sent two people to one job and nobody to the other. I've made a rule about it. It's rule four. The first three are "check." |
| `Mistake_Any_CameBack` | Hi. I came back at midnight for my charger. I stood outside for a long time deciding if I was allowed. |

## Tobes

Kai's friend with all the questions. Good company and good at the job, and nobody can say what he wants. The game never answers that, and neither may a line.  
*Hey hey! Exclamation marks, and a question in every text. The second one is the real one.*  
**When it's slipping:** He stops asking.

### Being hired: Tobes

**Tobes:** Hey hey! So I hear you're hiring! How many people? Is it a team? Is there a team name?

**Tobes:** I could start for {UpFront}! Is that what everybody starts for? Who else started?

- ▸ *(Pay {UpFront})* → `04`
- ▸ *What did you do before this?* → `03`
- ▸ *Not yet* → `05`

`03` **Tobes:** Oh, this and that! Mostly that. What did you do before this?

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Tobes:** Amazing! You won't regret it! Have you ever regretted one? What happened to that one?  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Tobes:** Totally fair! What would change your mind? Is it the questions? It's the questions, isn't it?

### On the job: Tobes

| When | What they say |
| --- | --- |
| `FirstShift` | Hey hey! First one done! Is it always that many people? How many people is it, would you say, in total? |
| `GoodShift` | Everybody loved me! Is there a second route? I could learn the second route. Where does the second route start? |
| `GoodShift` | Great day! A guy asked who I work for, and I said "who's asking?" Was that good? He was just making conversation. |
| `GoodShift` | All done! Quick one. Who does the days I don't? Are they taller than me? |
| `GoodShift_Warm` | Best job I've had! My last one never told me anything either, but it was a colder kind of nothing. You know? |
| `GoodShift_Cold` | All done. Nothing to ask. |
| `NoShow` | Couldn't make it! Long story. Did anything happen while I wasn't there? Anything at all? |
| `AsksRaise` | Could we do {Raise} a shift? What does everybody else get? I'm not comparing. What do they get, though? |
| `AsksRaise_Cold` | {Raise} a shift. That's the number. |
| `RaiseGiven` | Amazing! You didn't even argue! Is it going that well? It's going that well, isn't it? |
| `PayCut` | Less! Okay! Is it the money, or is it where the money comes from? Where does the money come from? |
| `PayLate` | Hey! {WagesOwed}, from Friday. No stress! Where do you keep it, out of interest? Is it far? |
| `PaidLate` | There it is! I knew it! Was it a cash thing? Is there a cash thing I should know about? |
| `Guilty` | What? No. How much do you think? ...Okay, it was less than that. Who told you? |
| `Innocent` | Me? No! Wow. Okay. Who else handles it? I'm only asking because it isn't me. |
| `Arrested` | Hey hey! It's Tobes. I'm in a cell! It's {CrewBail}! Have you been in here before? What did you tell them? |
| `BailedOut` | You got me out! So who handles the money for that? Do you just have that lying around? |
| `LawyerSent` | I'm out! Great lawyer! I asked fourteen questions, and the answer was always "don't." Is that what you pay for? |
| `LeftInside` | Home. I had plenty of time to think up questions. I won't be asking them. |
| `OutEarly` | They just let me go! I know. I'd be suspicious too. Are you suspicious? You can say. |
| `TurnedDownOffer` | Somebody tried to hire me away! I asked them everything. Do you want to know what they pay? Do you want to know where they sit? |
| `Quit` | I'm off. Nothing to ask. Take care of the door. |
| `Scared` | A lot of police about, isn't there? More than usual? I'll be somewhere else for a while. Don't ask where. Funny, me saying that. |
| `Poached` | I got a better offer! You'd like them. Do you know them? You might know them. |
| `Fired` | Is it something I asked? ...It's something I asked. |
| `Fired_Paid` | That's generous! What's it for, really? ...Right. It's for not asking. |
| `CaughtLeft` | Hey. I'm going to go and be curious about something else for a while. No hard feelings? |
| `CaughtStayed` | I heard! What was it like? What did they ask? What did you say? I'm only asking as a friend. And as staff. |
| `Promoted` | So I get to see everything now? Everything everything? ...I mean, great! When do I start seeing everything? |
| `GoodShift_Manager` | Great day! Did you know people just tell you things if you stand there with a pen? Who knew that? |
| `Mistake_Runner_LightBags` | So two of them were light! Weird, right? Who packs those? Not blaming! I'd just love to meet whoever packs those. |
| `Mistake_Runner_BroughtFriend` | I brought a buddy along! He just likes to see how things work. Is that a problem? He's very quiet about it. Is that a problem? |
| `Mistake_Runner_LostChange` | I got the change wrong on the big one! Do you keep a record of those? Could I see the record? |
| `Mistake_Manager_DoubleBooked` | So I put two people on one job and nobody on the other. Is there a list of all the jobs? Could I have the list of all the jobs? |
| `Mistake_Any_CameBack` | Popped back at midnight for my charger! Everything looks different at midnight, doesn't it? What was that humming? |

## Sal

The real plumber. The best hands in the county, cheerful, and loyal to the money. Says so on the first day.  
*Short, blunt and pleased with himself. Whatever he saw, he didn't. Forgetting is on the bill.*  
**When it's slipping:** He starts remembering things.

### Being hired: Sal

**Sal:** Sal. The real plumber. We've met, or we haven't. You decide. It's your money.

**Sal:** {UpFront} before I open the bag. I'm loyal to whoever paid me last. I like to say that early.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *What if somebody pays more?* → `03`
- ▸ *Not yet* → `05`

`03` **Sal:** Then you'll hear it from me, nicely, on my way out. You want love, get a dog. You want the pipe to hold, get me.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Sal:** Pleasure. I've already forgotten why I'm here.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Sal:** No problem. When it floods, and it floods, you know who I am. You're the only one who does.

### On the job: Sal

| When | What they say |
| --- | --- |
| `FirstShift` | Fixed it. Fixed the thing next to it. Didn't see the thing next to that. |
| `GoodShift` | It was under the sink. I know. I'm as tired of it as you are. |
| `GoodShift` | That's sealed now. A submarine should be that sealed. Don't ask how I know about submarines. That's another customer. |
| `GoodShift` | Whoever did this before me used tape and hope. I took out the tape. |
| `GoodShift_Warm` | You don't hover. I've had doctors hover. I forgot three things today, and I'm only charging you for two. |
| `GoodShift_Cold` | Job's done. Funny thing. I've started remembering things. |
| `NoShow` | Didn't make it. Somebody's ceiling came down. They were under it, and they had cash. |
| `NoShow` | Wasn't there. I'd tell you why, but I've forgotten, and that one wasn't on purpose. |
| `AsksRaise` | {Raise} a shift. I'm not asking because I like you. I like you fine. I'm asking because it's {Raise}. |
| `AsksRaise_Cold` | {Raise} a shift. My memory's getting better every day, and I'd hate for that to catch on. |
| `RaiseGiven` | Pleasure. I've already forgotten what I used to make. |
| `PayCut` | Less money. Okay. Then you get less forgetting. I don't make the rules. I do make the rules. |
| `PayLate` | {WagesOwed}, and it was Friday. I can hold a pipe shut for a while. I can't do it for free. |
| `PaidLate` | Paid up. I'm going to forget it was late, and that one's complimentary. |
| `Innocent` | No. When I take money off somebody, they get a receipt. I overcharge people to their faces. |
| `Arrested` | It's Sal. I'm in the box. It's {CrewBail}. They asked what I do. I said pipes. They asked what else. I said more pipes. |
| `BailedOut` | You paid. Good. I'd started looking at the plumbing in there, and somebody ought to be arrested. |
| `LawyerSent` | I'm out. Good lawyer. Charges by the hour and says nothing. I've never felt so close to another professional. |
| `LeftInside` | I'm out. Nobody came. Landlords have stood me up before, but never next to that toilet. And I remember every minute. |
| `OutEarly` | They cut me loose early. I fixed their sink. You can believe that or not. It's a very good sink now. |
| `TurnedDownOffer` | Somebody offered me more. I told them what you pay and what I charge to move. They're still doing the math. |
| `Quit` | I'm done here. I've got my tools and I've got my memory, and only one of those was ever free. |
| `Scared` | Too many badges. I can't fix a pipe with a badge looking at it. The pipe gets nervous. |
| `Poached` | Better money across town. I told you what I was the first day. I put it in the price. |
| `Fired` | Your call. You'll call me when it leaks. It'll leak. |
| `Fired_Paid` | A week's money for nothing. Cleanest job I ever did. Never heard of you. |
| `CaughtLeft` | I saw your name where I don't like to see names. I'm out. It's not personal. It's never personal. That's why I'm good. |
| `CaughtStayed` | I heard you got pinched. Happens to good buildings. You still paying? Then I'm still here. |
| `Promoted` | I already tell people what to do. You mean now they have to do it? |
| `GoodShift_Manager` | Everybody worked. I told them I'd notice if they didn't. Then I noticed nothing. That's how you know. |
| `Mistake_Handyman_Loud` | I went through a wall at dinner time. The wall had it coming. The neighbors didn't. That one's on me. |
| `Mistake_Handyman_Redo` | I fixed it wrong. First time since '09. I'm going to fix it again, and neither of us is going to see it happen. |
| `Mistake_Manager_DoubleBooked` | I put two people on one job and none on the other. In my trade that's called a leak. I found it. It was me. |
| `Mistake_Any_CameBack` | I went back at midnight for my charger. Thirty years of never being seen anywhere, and I knocked over a bucket. |

## Mitch

The buyer with the warehouse, now on the payroll. An undercover officer from the first day, which no screen may say. Cheap, never late, never short.  
*Small letters, two exclamation marks and buddy, in every text. Face to face he makes do with one.*  
**When it's slipping:** He never changes, whatever the player does. That's the tell.

### Being hired: Mitch

**Mitch:** Hey, buddy! Heard you need people! I'm people!

**Mitch:** {UpFront}? That's plenty! Honestly, that's more than I... that's plenty!

- ▸ *(Pay {UpFront})* → `04`
- ▸ *What about the warehouse?* → `03`
- ▸ *Not yet* → `05`

`03` **Mitch:** The warehouse! Right! It's closed! It's... seasonal! It's a seasonal warehouse!

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Mitch:** You got it, buddy! So who else works here? First and last names is fine!  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Mitch:** No rush, buddy! I'm not going anywhere! I've got all the time in the budget!

### On the job: Mitch

| When | What they say |
| --- | --- |
| `FirstShift` | first one done buddy!! smooth as anything!! who do i see about doing more |
| `GoodShift` | all done!! not a single problem!! there's never a single problem!! |
| `GoodShift` | done already!! if you ever need somebody to carry something bigger i'm right here!! what's the biggest thing |
| `GoodShift` | great day buddy!! everybody was so nice!! wrote all their names down so i'd remember!! |
| `AsksRaise` | hey buddy!! somebody told me i should be asking for {Raise}!! is that normal?? do people ask for that?? |
| `RaiseGiven` | wow thanks buddy!! you didn't have to!! i'd do this for free!! i mean not for free |
| `PayCut` | no problem buddy!! money's not why i'm here!! |
| `PayLate` | no worries about the {WagesOwed} buddy!! i get by!! my other thing always pays on time!! |
| `PaidLate` | got it buddy!! you really didn't have to rush!! |
| `Innocent` | No way, buddy! Count it again! Count it in front of me! What else do you count? |
| `Arrested` | Hey, buddy! They got me! It's {CrewBail}! Don't rush! They're being really nice about it! |
| `BailedOut` | you came through buddy!! i told everyone in here you would!! i mean in there |
| `LawyerSent` | out!! great lawyer buddy!! didn't really need one!! but great lawyer!! |
| `LeftInside` | out!! no hard feelings buddy!! the coffee's good!! i mean the coffee was bad!! |
| `OutEarly` | out already buddy!! they lost my paperwork or something!! ready to work!! |
| `TurnedDownOffer` | somebody tried to hire me buddy!! i said no way!! i've put too much time into you!! |
| `Fired` | Oh! Okay, buddy! No problem! ...Is it okay if I finish the week? I'd just really like to finish the week. |
| `Fired_Paid` | A whole week! Wow! I'm not sure I'm allowed to... thanks, buddy! |
| `CaughtStayed` | so sorry to hear it buddy!! total surprise!! i'm not going anywhere!! |
| `Promoted` | Manager! Of all of it? The books and everything? Buddy. My boss is going to... you're my boss! You're going to love it! |
| `GoodShift_Manager` | everybody's doing great buddy!! i've got it all written down!! like ALL of it!! |

## Juno

The runner the old head vouches for. Ran the 800 for the county until a knee ended it, and has been looking for a finish line since.  
*Numbers, always as digits. Short, competitive and hard on nobody but herself.*  
**When it's slipping:** There are no numbers.

### Being hired: Juno

**Juno:** Juno. I run. The old head said you want somebody who's never late. I've been late 3 times in my life. I can tell you about each one.

**Juno:** {UpFront} first, then 5 days a week. I timed the walk here. It was 9 minutes. It'll be 8.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Why not run for real?* → `03`
- ▸ *Not yet* → `05`

`03` **Juno:** I did. The 800, for the county. Then 1 knee, and then 0 phone calls. ...It's fine on stairs.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Juno:** Good. What's the record? ...There's no record? Okay. There's about to be a record.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Juno:** Okay. I'm going to time how long it takes you to change your mind.

### Something that isn't work: Juno

> *The first time Juno isn't standing ready to leave.*

**Juno:** This isn't a work thing. There's a race on Sunday, 5 kilometers, for the hospital. I signed up before I told my knee.

**Juno:** Would you stand at the end? You don't have to cheer. If there's 0 people there, it isn't a finish. It's just stopping.

- ▸ *I'll be there* → `03`
- ▸ *I can't on Sunday* → `04`

`03` **Juno:** Okay. I'll be 1st or I'll be 200th, and I'd like you to make the same face for both.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Juno:** Okay. It's fine. I've finished with 0 before.

### On the job: Juno

| When | What they say |
| --- | --- |
| `FirstShift` | First day. 0 late, 1 wrong stairwell, 1 dog. The dog and I are 1 and 1. |
| `GoodShift` | New best time on the long block: 4 minutes 10. It'd be 3:50, but somebody was getting a couch out of a door. |
| `GoodShift` | 0 late, 0 light, 0 chats. The old head says chats count for me. I disagree by about 6 minutes. |
| `GoodShift` | Blisters: 2. Late: 0. I'd take that deal every day. |
| `GoodShift_Warm` | I used to run the 800 for the county, and there was never anybody at the end. Here there's 1 person at the end of every flight. |
| `GoodShift_Cold` | Finished. |
| `NoShow` | 0 for 1 today. I overslept. I'm not going to make it sound like an injury. |
| `NoShow` | Missed it. That's 1 more than I ever wanted to have. I've set 4 alarms. |
| `AsksRaise` | I made a chart. It has 1 bar. The bar is {Raise} a shift. I can bring the chart. |
| `AsksRaise_Cold` | {Raise} a shift. You've got the numbers. |
| `RaiseGiven` | Personal best. Thank you. I ran 1 lap of the block. Nobody saw. |
| `PayCut` | So I went from that number to this one. I've lost by less and cried in a gym bag. I'm 22. I'm fine. |
| `PayLate` | Friday was the finish line. {WagesOwed}. I'm still standing at it. |
| `PaidLate` | Got it. I've put you down as a late finish. It still counts as 1 finish. |
| `Guilty` | Yes. 1 time. ...More than 1. I had a number I was going to stop at, and then I was past it. |
| `Innocent` | No. I count my own steps. You think I wouldn't count that? |
| `Arrested` | It's Juno. They've got me. It's {CrewBail}. I could have outrun him. I want you to know I thought about it, and I stood still. |
| `BailedOut` | Out. The ceiling had 212 tiles. Nobody ever turned up to my races, and you turned up for that. Thank you x 212. |
| `LawyerSent` | Home. The lawyer said 2 words: "Don't answer." I answered 0 questions. That's a shutout. |
| `LeftInside` | Out. The ceiling has 212 tiles. I had time to check my work. |
| `OutEarly` | Home early. 0 reasons given. When they stop a race early, it's because somebody's hurt. Is somebody hurt? |
| `TurnedDownOffer` | I got an offer. It was a bigger number. I said no in under 1 second. Nobody was timing it. I was. |
| `Quit` | I'm out. I don't quit things. That's how you know. |
| `Scared` | I counted 5 patrol cars before the first door. I've never pulled out of anything. I'm pulling out. |
| `Poached` | I'm changing teams. It's a bigger number. You knew that about me by day 1. |
| `Fired` | Cut from the team. ...I've had this talk before. Theirs had a whiteboard. |
| `Fired_Paid` | A week's pay for 0 shifts. That's a medal. You don't have to give me a medal. |
| `CaughtLeft` | I'm stopping here. When the 1 in front falls, you go around. The old head told me that. I didn't think it'd be you. |
| `CaughtStayed` | Still in. You fell. People fall. It's the last 200 that counts. |
| `Promoted` | Captain. That's what it's called. ...I'm going to call it captain. |
| `GoodShift_Manager` | Everybody finished. I had 1 clipboard and 0 reasons to use it. I used it anyway. |
| `Mistake_Runner_LightBags` | 2 bags were light. I carried them the whole way and didn't notice. I'd notice a shoe that was 2 grams off. |
| `Mistake_Runner_BroughtFriend` | I brought 1 friend. She wanted to see if she could keep up. She couldn't. That isn't the point. I know what the point is. |
| `Mistake_Runner_LostChange` | Wrong change on 1 big order. I was ahead, and I rushed. My coach said that to me about 400 times. |
| `Mistake_Manager_DoubleBooked` | 2 people on 1 job, 0 on the other. I ran over to do it myself, so then there were 0 managers. |
| `Mistake_Any_CameBack` | 12:00, back for my charger. 12:01, gone. That's the fastest I've ever been stupid. |

## Tansy

The trimmer who has done a harvest or two for Plumber. Sweet, vague and hard to pin down, which is awkward in somebody whose job is grams.  
*Sort of, kind of, maybe, or two, -ish. Every number has a cushion under it.*  
**When it's slipping:** She becomes exact.

### Being hired: Tansy

**Tansy:** Hi. I'm Tansy. I've done a harvest or two for Plumber. It was two. Or three, if you count the small one.

**Tansy:** It's {UpFront} to start, roughly. No, that one's not roughly. He told me to say it and then stop talking.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *How much is a harvest or two?* → `03`
- ▸ *Not yet* → `05`

`03` **Tansy:** I don't know it in grams. I know it in podcasts. It was about five podcasts.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Tansy:** Oh, good. I'd sort of already told my roommate yes.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Tansy:** That's okay. I'm sort of free whenever. I'm always sort of free.

### Something that isn't work: Tansy

> *She's holding a catering company's apron. It still has the price on it.*

**Tansy:** So my mom's sort of visiting? And she sort of thinks I work in catering. I maybe told her that a few times.

**Tansy:** Could you come to dinner and be my boss? My catering boss?

- ▸ *What do we cater?* → `03`
- ▸ *I can't* → `04`

`03` **Tansy:** Weddings! Or, funerals. I might have said both. You're called Robin. She already kind of loves you.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Tansy:** That's okay. I'll say you're at a wedding. Or a funeral.

### On the job: Tansy

| When | What they say |
| --- | --- |
| `FirstShift` | Done! It's all trimmed, or mostly all. There's a bit of it in my hair, which is sort of yours, I guess. |
| `GoodShift` | That's today's pile done. My scissors stuck together about an hour ago, and I just kept going. |
| `GoodShift` | It went well, I think? The pile got smaller and the jars got fuller. That's sort of the whole job. |
| `GoodShift` | I listened to an album or two. I couldn't tell you which. My hands know some of the words. |
| `GoodShift_Warm` | My mom asked if I like my job, and I said "kind of." From me that's a parade. |
| `GoodShift_Cold` | {CameBack}. I weighed it twice. That's the number. |
| `NoShow` | I was going to come, and then it was sort of three o'clock. I don't know how it gets to be three o'clock. |
| `NoShow` | I didn't come in. I sort of thought it was Sunday? It wasn't even close to Sunday. |
| `AsksRaise` | Could it maybe be {Raise} a shift? That one isn't an ish. I took the ish off. |
| `AsksRaise_Cold` | {Raise} a shift. Exactly {Raise}. |
| `RaiseGiven` | Really? Okay! I thought you'd say maybe. I'd have said maybe. |
| `PayCut` | Oh. So it's sort of less. How much is sort of? ...I looked. It's exactly less. |
| `PayLate` | I think I was meant to be paid on Friday? {WagesOwed}. I'm fairly sure about that one. |
| `PaidLate` | It came! I'd sort of stopped looking. Then I looked. |
| `Guilty` | I took some. A bit. It was... it was more than a bit. I say "a bit" so I don't have to hear the number. |
| `Innocent` | I didn't. I know I'm vague. I'm vague about everything. I'm not vague about that. |
| `Arrested` | Hi, it's Tansy. I'm sort of arrested. It's {CrewBail}. ...No. It's all the way arrested. |
| `BailedOut` | You got me out. I cried a bit. It was a lot. It was a lot, and I'm saying so. |
| `LawyerSent` | I'm home! The lawyer mostly just said "no." I've been trying it here. No. No. It's kind of great. |
| `LeftInside` | I'm out. I can tell you exactly how long I was in there, if you want to know. |
| `OutEarly` | They let me go, sort of early? Nobody said why. I said some things, I think. Nothing things. I'm almost sure. |
| `TurnedDownOffer` | Some people offered me more to go and work for them. I said maybe, and then I said no. I think the no was louder. |
| `Quit` | I'm leaving. Today. I'm sure. |
| `Scared` | There's sort of police everywhere? My hands won't do it when I'm like this. I'm going to go. Probably for good. |
| `Poached` | I'm going to work for some other people. It's a bit more money. It's a lot more money. I'm sorry, sort of. I am, actually. |
| `Fired` | Fired, or sort of fired? ...Okay. The first one. |
| `Fired_Paid` | That's a whole week. I've never had a whole anything. Thanks. I'll be around. Not here, but around. |
| `CaughtLeft` | I think I'm going to stop? My mom sort of heard a thing about you. I said I kind of knew you. |
| `CaughtStayed` | I'm staying, I think. Everybody said I should go, and I was about to, and then I sort of wasn't. |
| `Promoted` | Me? In charge of about how many people? ...All of them. Okay. Okay! Ish! |
| `GoodShift_Manager` | Everybody was sort of where they should be. I walked around looking like I knew. One or two of them believed it. |
| `Mistake_Trimmer_TooClose` | I went a bit close on some of them. They look sort of shaved. The good part's in with the leaves. Some of the good part. |
| `Mistake_Trimmer_WrongBin` | I put the trimmings in the building's bin. I thought a bin was sort of a bin. |
| `Mistake_Trimmer_MixedJars` | Two kinds might have gone in one jar. I think it's a new kind now? Maybe? |
| `Mistake_Manager_DoubleBooked` | I sent two people to one thing and maybe nobody to the other. Not maybe. |
| `Mistake_Any_CameBack` | I came back around midnight for my charger. Somebody said hi on the stairs. I said hi. I maybe said my name. |

## Ivo

The grower Denise sends. Gentle, a little odd, and wonderful with plants. Lives alone with a fern.  
*Passes on what the plants said, asked or thought. They are always she.*  
**When it's slipping:** The plants have nothing to say anymore.

### Being hired: Ivo

**Ivo:** I'm Ivo. Denise says you have some tomatoes that could use company. I'm told I'm good company.

**Ivo:** It's {UpFront} before I start. I don't like to talk about money in front of them. Could we step over here?

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Do they talk back?* → `03`
- ▸ *Not yet* → `05`

`03` **Ivo:** Not in words. ...Sometimes in words. Denise told me not to open with that.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Ivo:** Thank you. Which one's been here the longest? I'll say hello to her first. It's only manners.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Ivo:** I understand. Would you tell them I came? They'll have heard a voice.

### Something that isn't work: Ivo

> *By phone, in the evening.*

**Ivo:** It's Ivo. This isn't about the job. The fern at home isn't well, and I've said everything I know how to say.

**Ivo:** Would you talk to her? I'd hold the phone up. She's never heard anybody but me.

- ▸ *Hello, fern* → `03`
- ▸ *Is this a joke?* → `04`

`03` **Ivo:** ...She's thinking about it. That's the most she's moved all week. Thank you. Good night.  
<sub>event `Crew.Favor.Done`</sub>

`04` **Ivo:** No. ...I know how it sounds. I live alone, and she's a good listener. Good night.

### On the job: Ivo

| When | What they say |
| --- | --- |
| `FirstShift` | I've met everybody. The one by the wall says the draft isn't her fault. I said nobody thinks it is. |
| `GoodShift` | Everyone's had a drink. The big one says she isn't thirsty, and then she drinks the most. I know people like that. |
| `GoodShift` | The small one at the back asked for more light, so I moved her. The others said it was about time. |
| `GoodShift` | Very calm in there today. I told them a story about a hedge. They said it was slow. They like slow. |
| `GoodShift_Warm` | I told them who you are. I said you're the reason the water comes. They asked me to say thank you, so. Thank you. |
| `GoodShift_Cold` | The plants are watered. |
| `NoShow` | I didn't come in. I was ill. Could you go and say hello to them? Don't say I was ill. They worry. |
| `NoShow` | I wasn't in. The fern at home had a bad night, and I sat up with her. Tell the others I asked after them. |
| `AsksRaise` | I'd like to ask for {Raise} a shift. I said it to them first, for practice. They all thought it was reasonable. |
| `AsksRaise_Cold` | {Raise} a shift, please. It's only me asking. |
| `RaiseGiven` | Thank you. I told them. One of them dropped a leaf, but I think that was about something else. |
| `PayCut` | I saw it. I haven't told them. They'd only ask what they did. |
| `PayLate` | It's {WagesOwed}, from Friday. I told them you'd be along. They said that's what people say about rain. |
| `PaidLate` | It came. I told them you said sorry. You didn't, but they like an ending. |
| `Guilty` | Yes. They saw me do it. I asked them not to say anything, and they didn't, and that was worse. |
| `Innocent` | No. Ask them. ...I know you can't. I'd still like you to ask them. |
| `Arrested` | It's Ivo. I'm at the station, and it's {CrewBail}. Never mind me. Is anybody doing the watering? |
| `BailedOut` | Thank you. There was a plant in the waiting room, and nobody had ever said a word to it. I said I'd write. |
| `LawyerSent` | I'm home. The lawyer told me not to talk, so I listened instead. The lights in there say more than you'd think. |
| `LeftInside` | I'm out. I kept asking who was doing the watering. They thought I was asking about myself. |
| `OutEarly` | They let me go early. Nobody said why. The fern at home hadn't even had time to sulk. She asked me, and I couldn't tell her either. |
| `TurnedDownOffer` | Somebody asked me to come and work for them. I went to look at the room. Nobody had ever said a kind word in it. I said no. |
| `Quit` | I'm going. I've said goodbye to them. I'll say it to you too. Goodbye. |
| `Scared` | The police were outside for so long that I'd started to whisper. The fern at home says I should stop. She's right. I'm sorry. |
| `Poached` | I'm going to another garden. It's more money, and they asked me how I was. Water the big one first. She'll say she isn't thirsty. |
| `Fired` | I see. May I have five minutes with them? ...Thank you. I won't say it was you. |
| `Fired_Paid` | That's kind. I'll tell them I'm on vacation. They don't know about money, and I'd like to keep it that way. |
| `CaughtLeft` | I can't come back. I told the fern at home everything, and she said that's enough excitement for one fern. |
| `CaughtStayed` | I'm still here. Somebody has to say good morning. |
| `Promoted` | People? I've only really done plants. ...Do they like to be talked to? |
| `GoodShift_Manager` | I went round and said something kind to everybody. They stood up a bit straighter. It works on anything. |
| `Mistake_Grower_DeadFan` | A fan stopped, and I missed it. They'd said it was close in there, and I said it's summer somewhere. The hallway told me in the end. |
| `Mistake_Grower_LampLeftOn` | I left the lamp on with the curtain open. They'd asked for one more chapter. That's no excuse. The whole street could see in. |
| `Mistake_Grower_ForgotRow` | I forgot to water a row. Nobody in it said a word. That's what's so awful. They just let me walk past. |
| `Mistake_Manager_DoubleBooked` | I sent two people to one job and nobody to the other. The fern says I'm overwatering. |
| `Mistake_Any_CameBack` | I went back at midnight for my charger. Everybody was asleep. I said sorry to the whole room in a whisper. |

## Odell

The lookout who doesn't sleep. Worked nights until the job ended, and the nights didn't.  
*A ship's log. Fragments, one thing after the other, and a small kindness hidden in the list.*  
**When it's slipping:** The log has one word in it.

### Being hired: Odell

**Odell:** Odell. The old head sent me. I don't sleep. People say that. I mean it.

**Odell:** {UpFront}. Then eight hours a shift, eyes open. They were going to be open anyway.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Why don't you sleep?* → `03`
- ▸ *Not yet* → `05`

`03` **Odell:** Worked nights for a long while. Then the job stopped. The nights didn't.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Odell:** Good. Which corner? ...No, don't walk me there. I've got until morning to find it.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Odell:** Fine. I'll be up.

### On the job: Odell

| When | What they say |
| --- | --- |
| `FirstShift` | Quiet. Cat. Quiet. Same cat. I think I'm going to like it here. |
| `GoodShift` | Quiet. A bus. Nobody got off. The bus looked sad. Quiet. |
| `GoodShift` | Couple arguing. Couple making up. Couple arguing about the making up. No police. |
| `GoodShift` | Fox. A real one. We looked at each other. One of us was working. |
| `GoodShift_Warm` | Quiet. I've been awake since 2011. First time it's been any use to anybody. |
| `GoodShift_Cold` | Quiet. |
| `NoShow` | Missed it. Set an alarm, so I'd know when to go. First night in years I slept through one. |
| `NoShow` | Wasn't there. Sat down for a minute. It wasn't a minute. |
| `AsksRaise` | Long night. Did some sums. {Raise} a shift. Did them again. Still {Raise}. |
| `AsksRaise_Cold` | {Raise} a shift. |
| `RaiseGiven` | Good news. Read it twice. Went for a walk at four in the morning. Smiled at the fox. |
| `PayCut` | Less now. Right. I'd lie awake over it, but I was going to anyway. |
| `PayLate` | Friday. Nothing. Saturday. Nothing. {WagesOwed}. I've got a lot of hours to notice in. |
| `PaidLate` | Money. Late. Here. Crossing it off. |
| `Innocent` | No. I was awake for all of it. I'd remember. |
| `Arrested` | Odell. In a cell. It's {CrewBail}. No window. That's the part I mind. |
| `BailedOut` | Out. Sky. I'd forgotten how much of it there is. Thank you. |
| `LawyerSent` | Home. Good lawyer. Talked, so I didn't have to. I never do, but it's nice to have help. |
| `LeftInside` | Out. The light never goes off in there. I know what time it was, every time it wasn't you. |
| `OutEarly` | Out. Early. No reason given. I'll be up all night with that one. |
| `TurnedDownOffer` | Man. Nice coat. Wanted me to watch a different street. Said no. I don't know that street's fox. |
| `Quit` | Last one. No more after this. That's all. |
| `Scared` | Police. Police. Police. I ran out of page. I'm going in. I'm sorry. |
| `Poached` | New street. Better money. There's a bench. I'm sorry. It's a good bench. |
| `Fired` | Right. ...What do I do with the nights? |
| `Fired_Paid` | A week's pay. I'll spend it on curtains. The thick kind. Can't hurt to try. |
| `CaughtLeft` | Didn't see it coming. Seeing it coming was the job. I'd better stop. |
| `CaughtStayed` | Still here. Same corner. I owe you one I should have seen. |
| `Promoted` | Me. Days? ...What do people do in the day? |
| `GoodShift_Manager` | Everybody in. Everybody out. Daylight the whole time. Very strange. |
| `Mistake_Lookout_Asleep` | Asleep. Me. Most of the shift. I haven't slept like that in years. I'm sorry. It was beautiful. |
| `Mistake_Lookout_Loud` | Slow car. Police, maybe. I shouted it down the hallway. Everybody knows now. Everybody everybody. |
| `Mistake_Manager_DoubleBooked` | Two people. One job. Other job, nobody. I saw it happen. I was the one doing it. |
| `Mistake_Any_CameBack` | Midnight. Suspicious person outside. Looking for a charger. It was me. |

## Bonnie

The attendant who answered the card in the window. Believes in the shop with her whole heart and has no idea what it's for.  
*Exclamation marks! Everything is good news! Loves the counter, the sign and the customers!*  
**When it's slipping:** The exclamation marks go.

### Being hired: Bonnie

**Bonnie:** Hi! I'm Bonnie! I saw the card in the window! I've brought two references and a photo of my last counter!

**Bonnie:** It says a week's pay up front! That's {UpFront}! I've never heard of a shop doing that! You must really care!

- ▸ *(Pay {UpFront})* → `04`
- ▸ *What do you think we do here?* → `03`
- ▸ *Not yet* → `05`

`03` **Bonnie:** Laundry! Is that a trick question? ...Did I get it right?

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Bonnie:** Yes! Thank you! I'm going to learn all the machines' names! Do they have names? They will!  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Bonnie:** Oh! That's okay! I'll keep an eye on the window! From the outside!

### On the job: Bonnie

| When | What they say |
| --- | --- |
| `FirstShift` | First day done! Somebody asked if we do curtains, and I said I'd find out! Do we do curtains? |
| `GoodShift` | Somebody left us a review! It says "open"! That's all it says, but it's true! |
| `GoodShift` | I sorted the lost property! There are seventeen socks, and none of them know each other! |
| `GoodShift` | Good day! I said "have a lovely day" to everybody, and two of them said it back! |
| `GoodShift_Warm` | I told my dad I work somewhere with a future! He asked what kind of business it is, and I said a clean one! |
| `GoodShift_Cold` | I locked up. It's all on the counter. |
| `NoShow` | I missed my shift! I'm so sorry! I stayed up making a new sign for the counter, and then I slept through the counter! |
| `NoShow` | I got on the wrong bus! It was a very nice bus! By the time I'd found my way back, it was all over! I'm so sorry! |
| `AsksRaise` | There's a card in a window down the street, and it says {Raise} a shift for my job! I like our window better! I just thought I'd mention it! |
| `AsksRaise_Cold` | I think it should be {Raise} a shift. I've thought so for a while. |
| `RaiseGiven` | Thank you! I'm going to frame it! Not the money, the envelope! |
| `PayCut` | Oh! Okay! Is the shop all right? I can bring my own pens! |
| `PayLate` | Hi! I think payday got lost in the mail! It's {WagesOwed}! I've checked under the counter! |
| `PaidLate` | It's here! I knew it was only the paperwork! |
| `Guilty` | I borrowed it. From the till. I was going to put it back on Monday. I don't know how many Mondays ago that was. |
| `Innocent` | No! I've never... I give people the penny back. I run after them with the penny. |
| `Arrested` | Hi! It's Bonnie! There's been a mix-up, and it's {CrewBail}! They keep asking what the shop really is! I said it's a shop! |
| `BailedOut` | Thank you! I told them you'd sort it out! They wrote that down! |
| `LawyerSent` | I'm home! Your lawyer was lovely! I didn't know we had a lawyer! That's so professional! |
| `LeftInside` | I'm home. I gave them the shop's number. It rang and rang. |
| `OutEarly` | They let me go early! They said there'd been some sort of mix-up! That's what I'd told them! |
| `TurnedDownOffer` | Somebody asked me to come and work for them! I said I'm already somewhere! It felt wonderful! |
| `Quit` | I've left my badge by the till. I did like it here, for a while. |
| `Scared` | There are police outside all the time now! I don't think they're customers! I'm going to stay home! I'm so sorry! |
| `Poached` | I've got a new job! It has a break room! I'm sorry! I'll miss my counter! |
| `Fired` | Was it the sign? ...It's all right. I'll just water the plant on my way out. It's plastic. I like to. |
| `Fired_Paid` | That's so kind! I've never been let go with a bonus! Could I put you down as a reference? |
| `CaughtLeft` | My dad heard about you. He told me sitting down. I don't think I can come back. I'd only just learned everybody's names. |
| `CaughtStayed` | I'm still here! People still need somewhere to go with their bags! And there's a new sign! |
| `Promoted` | Manager! Of the shop? ...What do you mean, "and the rest of it"? |
| `GoodShift_Manager` | I understand the business so much better now! I went home and sat on the floor for a while! I'm fine! |
| `Mistake_Attendant_ShortTill` | The till's a bit out! I gave the wrong change all morning! In my defense, everyone was so happy about it! |
| `Mistake_Attendant_ClosedEarly` | I closed early! There was nobody in, and it got very quiet, and I thought we'd finished! I should have asked! |
| `Mistake_Manager_DoubleBooked` | I put two people on one job and nobody on the other! I made a sign about it! Then I realized we can't have a sign about it! |
| `Mistake_Any_CameBack` | I came back at midnight for my charger! The sign said closed, and I knocked anyway, in case! |

## Ansel

The bookkeeper the accountant trained. Precise, discreet and lonelier than he lets on.  
*Full, formal sentences without a single contraction, and never a question. He notices, he notes, he mentions.*  
**When it's slipping:** He asks a question.

### Being hired: Ansel

**Ansel:** Ansel. The accountant trained me. I have been told what sort of books these are, and I have chosen not to retain it.

**Ansel:** The terms are {UpFront} in advance. I notice a great many receipts from a garden store. That was not a question.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Don't you want to know more?* → `03`
- ▸ *Not yet* → `05`

`03` **Ansel:** I would like to know a good deal more. That is precisely why I never ask.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Ansel:** Very good. You will not know that I am here. Nor, I hope, will anybody who comes looking.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Ansel:** As you wish. I was never here. I find that is usually simplest.

### On the job: Ansel

| When | What they say |
| --- | --- |
| `FirstShift` | The first set is done. I noticed several things. I have not written any of them down. |
| `GoodShift` | The books balance. They also look as though they always have, which is the harder half. |
| `GoodShift` | I found four dollars. They were not lost, merely unsupervised. |
| `GoodShift` | Everything adds up. I went home and thought about nothing, as advised. |
| `GoodShift_Warm` | I have kept books for six people. Yours are the only ones I take my jacket off for. |
| `GoodShift_Cold` | The books are done. Did you want something else? |
| `NoShow` | I was absent today. There is an explanation. It is dull, and I am prepared to give it. |
| `AsksRaise` | The correct figure for my work is {Raise} a shift. I mention it the way one mentions rain. |
| `AsksRaise_Cold` | Is {Raise} a shift something you intend to pay? |
| `RaiseGiven` | Thank you. I entered it myself. It was the most enjoyable line on the page. |
| `PayCut` | I see the new figure. I would have advised against it, and I note that I was not consulted. |
| `PayLate` | Wages outstanding: {WagesOwed}, due Friday. I dislike being on that side of the page. |
| `PaidLate` | Settled in full. I have ruled a line under it. A single line. Two would be a comment. |
| `Innocent` | I have had every opportunity. It would have taken me an afternoon, and you would never have known. That is how you may be certain. |
| `Arrested` | This is Ansel. I am being held. The figure is {CrewBail}. I have been asked a great many questions, and I found them badly put. |
| `BailedOut` | I am out, and obliged to you. I kept the receipt for an hour, to look at. Then I did what one does with receipts. |
| `LawyerSent` | I am home. Your lawyer and I sat in silence for some time. It was the best meeting I have had this year. |
| `LeftInside` | I am home. I kept an account of who came. It is a very short document. |
| `OutEarly` | I was released ahead of schedule. No reason was entered. I dislike an unexplained figure, particularly when it is me. |
| `TurnedDownOffer` | I was approached by a competitor. Their offer was generous, and their arithmetic was wrong. I corrected it and declined. |
| `Quit` | I resign. The books are in order. Did you ever read a single page? |
| `Scared` | I have been counting patrol cars. It is not a column I wish to keep. You have my apologies and my keys. |
| `Poached` | I have accepted another position. The sum was larger. You will understand that I could not argue with a sum. |
| `Fired` | Very well. You will find everything in order. You may find it suspiciously in order. That is the work. |
| `Fired_Paid` | A full week, in exchange for nothing. I would call that a gift, if I were the sort to write it down. |
| `CaughtLeft` | In view of events, I have closed my account with you. It balanced, at the end. I wanted you to know that. |
| `CaughtStayed` | I remain. I have seen worse years than this one. They were better documented. |
| `Promoted` | You wish me to manage people. In my experience they do not add up. ...I accept. |
| `GoodShift_Manager` | All staff accounted for. One of them told me about a divorce. I did not know which column. |
| `Mistake_Accountant_Decimal` | I slipped a decimal. One. Half the week will have to be done again. I have told nobody but you and the decimal. |
| `Mistake_Manager_DoubleBooked` | I assigned two people to one task and none to another. On paper it balances. That is the only good thing I can say for it. |
| `Mistake_Any_CameBack` | I returned at midnight for a telephone charger. I would have preferred it to go unrecorded. |

## Rhonda

The handyman the electrician sends. All her own tools, most of a van, and a good heart in between.  
*Loud, warm and off by hours. It's always twenty minutes, or it's the van.*  
**When it's slipping:** She says how long it really takes, and doesn't mention the van.

### Being hired: Rhonda

**Rhonda:** Rhonda! The electrician sent me. I've got all my own tools and most of a van!

**Rhonda:** It's {UpFront} to start. That's a week's work and a new clutch. Not in that order.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Most of a van?* → `03`
- ▸ *Not yet* → `05`

`03` **Rhonda:** She's missing a door, the radio, and whatever was holding the radio. She's all there where it counts.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Rhonda:** Lovely! I'll get started. Twenty minutes!  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Rhonda:** No problem! I'll be outside. I'm not waiting. She won't start.

### On the job: Rhonda

| When | What they say |
| --- | --- |
| `FirstShift` | All done! I said twenty minutes, and it took the day. That's the van's fault. She won't turn left. |
| `GoodShift` | Fixed. Twenty minutes, if you don't count the ones before lunch. |
| `GoodShift` | Done, and I only needed one part off the van. She doesn't need a glove box. Nobody needs a glove box. |
| `GoodShift` | That's working again. If it hums, that's good. If it whistles, call me. I'm twenty minutes away. I'm always twenty minutes away. |
| `GoodShift_Warm` | The van passed her inspection! Don't ask who inspected her. You're in my will now, by the way. You get the van. |
| `GoodShift_Cold` | It's fixed. It took all day. That's how long it takes. |
| `NoShow` | Didn't make it! The van got to the end of my road and had a think. I've been twenty minutes away since eight. |
| `NoShow` | I never made it. The van did. I'd left the brake off. I'm sorry, and she's fine. |
| `AsksRaise` | I'll be quick. {Raise} a shift. The van needs a door. I've been using a picture of a door. |
| `AsksRaise_Cold` | {Raise} a shift. I've got rent like anybody. |
| `RaiseGiven` | You're a gem! The van's getting a door! An actual one, with the handle on the inside! |
| `PayCut` | Right. Well. The van's had parts taken off her before, and she still starts. Some mornings. |
| `PayLate` | I say twenty minutes, and you say Friday. One of us is closer. It's {WagesOwed}. |
| `PaidLate` | Got it! Half of it went straight in the tank. The van says thanks, or that's the exhaust. |
| `Innocent` | Search the van. Go on. You'll find four left gloves and a kettle. You won't find anything of yours. |
| `Arrested` | It's Rhonda! They've got me, and it's {CrewBail}. That's just me. Nobody will tell me what it is for the van. |
| `BailedOut` | You got me out! I'd told them somebody would be along in twenty minutes. First time I've ever been close. |
| `LawyerSent` | Home! The lawyer said don't tell them anything, so I told them about the van. Turns out that counts as nothing. |
| `LeftInside` | I'm out. I told them somebody would be along in twenty minutes. I said it every morning. |
| `OutEarly` | They let me go! Nobody said why. I'd started explaining the van, and a man with a headache opened the door. |
| `TurnedDownOffer` | Somebody offered me more money and a newer van. I said no. You don't say that about a person's van. |
| `Quit` | I'm finishing up. I'll get my ladder. I won't be long this time. |
| `Scared` | There's police everywhere, and one look at the van and we're both done for. I can't chance it. I'm sorry. |
| `Poached` | I've got other work. They've got a garage, with a roof. I had to think of the van. |
| `Fired` | Oh. Right. ...Give me twenty minutes. I'll be out of your way. |
| `Fired_Paid` | A whole week's money! You're a soft touch. I'll name a bit of the van after you. A good bit. |
| `CaughtLeft` | I'm going to park somewhere else for a while. I'd say twenty minutes, but it's longer than that. |
| `CaughtStayed` | You all right? I'm still here. The van's been in pieces on my lawn three times, and she still goes. You'll go. |
| `Promoted` | Me? Managing? I'll have it running in twenty minutes! ...A week. ...Let's say a month. |
| `GoodShift_Manager` | Gave everybody a lift today! One at a time. The van's only got the one spare seat. |
| `Mistake_Handyman_Loud` | The whole floor came out to look. I'd promised them twenty minutes and no noise. That was a wall ago. |
| `Mistake_Handyman_Redo` | I fixed it wrong. I know. The part came off the van, so now you've both got the same problem. |
| `Mistake_Manager_DoubleBooked` | I put two people on one job and nobody on the other. I said I'd pop over and do it myself in twenty minutes. That was this morning. |
| `Mistake_Any_CameBack` | I came back at midnight for my charger. The van's horn went off. She does that when she's pleased. |

## Cabot

The driver the mechanic knows. Says little, knows every street in the county, and minds a wasted minute.  
*Directions. Lefts, rights and street names, also for things that aren't streets.*  
**When it's slipping:** He leaves out the way he went.

### Being hired: Cabot

**Cabot:** Cabot. The mechanic sent me. I came round by the viaduct. You'd have come by Tallow. That's six minutes you don't get back.

**Cabot:** {UpFront} before the first run. After that I don't need to know what it is. Only where it starts and where it stops.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Ever been lost?* → `03`
- ▸ *Not yet* → `05`

`03` **Cabot:** Once. I was married at the time. ...We'd taken the bridge.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Cabot:** Good. I'll learn your streets tonight, while they're empty. They're honest when they're empty.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Cabot:** All right. I know the way out.

### On the job: Cabot

| When | What they say |
| --- | --- |
| `FirstShift` | Left on Tallow, right at the viaduct, and a long look at the river. Delivered. The look wasn't on the way. |
| `GoodShift` | Every light on Quarry Road was green. All eleven. I've told everyone I know, and now I've told you. |
| `GoodShift` | Delivered. Tallow Street's dug up again. There's a man there who waves his sign like he's sorry. Go by the viaduct. |
| `GoodShift` | Over Merrow Bridge and back, with nobody on it. It wasn't on the way. It's my only vice. |
| `GoodShift_Warm` | Everybody I've worked for gets a route. Yours goes past the water. It isn't the quick one. It's the nice one. |
| `GoodShift_Cold` | Dropped off. No trouble. |
| `NoShow` | Didn't drive today. The car's fine. I took a left at breakfast, in my head, and couldn't find the way back. |
| `NoShow` | I didn't make it. There was a detour, and then a detour off the detour. I know these streets. I should've known. |
| `AsksRaise` | There's a long way round to this, and I'm not taking it. {Raise} a shift. |
| `AsksRaise_Cold` | {Raise} a shift. You know the address. |
| `RaiseGiven` | Appreciated. I drove out over the bridge and back tonight, with the windows down. |
| `PayCut` | That's a turn I didn't see a sign for. I'll take it. I won't say I like it. |
| `PayLate` | Friday was the stop, and you drove right past it. {WagesOwed}. There's a place to turn around just ahead. |
| `PaidLate` | Got it. You took the scenic route, but you got there. |
| `Guilty` | I took a wrong turn with some of it. ...No. It was an exit, and I knew it was an exit. |
| `Innocent` | No. I get things from here to there. It's the only thing I've ever been any good at. Don't take that off me. |
| `Arrested` | It's Cabot. They've got me. It's {CrewBail}. They drove me here the slow way, right through the roadworks on Tallow. I didn't say anything. It hurt. |
| `BailedOut` | Thank you. I walked out, turned left, and didn't care where it went. That's a first. |
| `LawyerSent` | Home. Good lawyer. Knows when to go around. I said nothing all the way there and all the way back. |
| `LeftInside` | I'm out. There are four ways into that building. I listened to all of them. |
| `OutEarly` | They let me go early. No sign, no reason. When a road opens up like that, I slow down. |
| `TurnedDownOffer` | Somebody offered me more to go and work for them. I looked at their map. It still had the old bridge on it. |
| `Quit` | This is my stop. |
| `Scared` | There's a car in every mirror. I've run out of ways round. I'm parking it. Sorry. |
| `Poached` | I'm with somebody else now. Better money, worse roads. I'll wave if I see you. |
| `Fired` | End of the line. All right. ...You'll want to stay off Tallow in the mornings. |
| `Fired_Paid` | A week's money. That's a good road out. Not everybody gives you one. |
| `CaughtLeft` | I'm taking the next exit. It was a good run. I mean the drive, not the job. |
| `CaughtStayed` | You took a bad turn. I've taken that one. It comes out somewhere. I'm still here. |
| `Promoted` | Off the road? ...You'd want me to sit still. In a building. I can try it. |
| `GoodShift_Manager` | Everybody got where they were going, and I did it from a chair. I steered a bit, out of habit. I still say take the viaduct. |
| `Mistake_Driver_Lost` | I took a wrong turn. Me. There's a street in Ropewalk that I'd swear wasn't there last year, and it goes nowhere for an hour. |
| `Mistake_Driver_LateArrival` | I got there after everybody was asleep. I took Quarry Road, and so did everybody else. The car and I came in like a brass band. |
| `Mistake_Manager_DoubleBooked` | Two people on one job, and nobody on the other. That's a pileup on one street and an empty road on the next. I was the lights. |
| `Mistake_Any_CameBack` | Midnight, back for my charger. Twelve minutes by the viaduct. It should've been ten. I was annoyed both ways. |

## Dario

The cook who learned from the retired one. Twenty years of restaurant kitchens, and the manners to go with it. What's made is invented, and he never says how.  
*Kitchen talk. Calls the player chef, and says it like a handshake.*  
**When it's slipping:** He stops saying chef.

### Being hired: Dario

**Dario:** Dario. I did twenty years in kitchens. Then I met the old cook, and now nobody's allowed to say they liked it.

**Dario:** {UpFront} first, chef. I bring my own apron. I won't wear another cook's apron.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Why leave the kitchens?* → `03`
- ▸ *Not yet* → `05`

`03` **Dario:** A kitchen closes. Then the next one closes. This kind never closes. I'm not proud of that, chef. I'm only good at it.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Dario:** Yes, chef. Show me the station. Then go away, please. I'm shy until it's hot.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Dario:** Heard, chef. I'll keep my knives sharp. It's the only way I know to wait.

### On the job: Dario

| When | What they say |
| --- | --- |
| `FirstShift` | Service is over, chef. The station's clean. I cried once, and that was the onions. There were no onions. |
| `GoodShift` | Everything went out, chef. Nothing came back. That's the only review I trust. |
| `GoodShift` | Good one today, chef. You could hear it was good. Twenty years in kitchens, and you still listen first. |
| `GoodShift` | I wiped down twice, chef. The first time is for the station. The second time is for my grandmother. |
| `GoodShift_Warm` | I've said "chef" to a lot of people because they made me, chef. I thought you'd like to know the difference. |
| `GoodShift_Cold` | It's done. It's on the side. |
| `NoShow` | I missed service, chef. There's no good way to say it. In my first kitchen they'd have thrown a pan, and I'd have thanked them. |
| `NoShow` | I wasn't on today, chef. I burned my hand making toast. Twenty years, and it was toast. |
| `AsksRaise` | {Raise} a shift, chef. You never ask for money hungry, so I ate first, and I still think so. |
| `AsksRaise_Cold` | {Raise} a shift. That's what it costs. |
| `RaiseGiven` | Thank you, chef. I bought a knife. I don't need a knife here. It's just what we do. |
| `PayCut` | Yes, chef. ...I said that because it's what you say. I heard the number. |
| `PayLate` | The kitchen eats last, chef, but it does eat. {WagesOwed}, from Friday. |
| `PaidLate` | Received, chef. All is forgiven. I've worked for people who paid in soup. |
| `Guilty` | Yes, chef. I took some home. Every cook takes something home. ...It's supposed to be bread. |
| `Innocent` | No, chef. Look in my bag. Look in my shoes. I was taught by somebody who counted the lemons. |
| `Arrested` | Chef. It's Dario. They've got me, and it's {CrewBail}. You heard that right. That's what I cost now. |
| `BailedOut` | You paid that for me, chef. I've worked weddings that cost less. I don't know where to put my hands. |
| `LawyerSent` | I'm home, chef. Your lawyer sat down, touched nothing and said nothing. I'd hire that person tomorrow. |
| `LeftInside` | I'm out. I used to cook for sixty people a night, and none of them ever asked who was back there either. |
| `OutEarly` | They sent me home before the end, chef. In a kitchen that means you're very good or very bad. Nobody said which. |
| `TurnedDownOffer` | Somebody tried to buy me, chef. More money, bigger kitchen. I looked at their floor. I said no to the floor. |
| `Quit` | I've hung up my apron. It's the only thing in there that was mine. |
| `Scared` | I can't cook with sirens, chef. My hands listen to the wrong thing. I'm sorry. I'm going before I drop something. |
| `Poached` | I've taken another kitchen, chef. You taught me a lot. Mainly what I'm worth. |
| `Fired` | Yes, chef. ...Sorry. Habit. |
| `Fired_Paid` | A week's pay, chef? Most places just change the lock. |
| `CaughtLeft` | When the owner goes down, the kitchen goes home, chef. It's the oldest rule there is. Good luck to you. |
| `CaughtStayed` | Still here, chef. A kitchen goes dark for a night. Then somebody lights something, and it's a kitchen again. |
| `Promoted` | You want me running the floor, chef? Then who's chef? ...No. You're chef. I just shout it now. |
| `GoodShift_Manager` | I ran the whole floor today, chef. Nobody cried, and nobody dropped a tray. It was eerie. |
| `Mistake_Cook_Burnt` | I burned one, chef, and the alarm went. The whole building knows. I threw out the spoon. It wasn't the spoon's fault. |
| `Mistake_Cook_OpenWindow` | I opened a window, chef. It was close in there. I know. The street doesn't need to hear about the menu. |
| `Mistake_Manager_DoubleBooked` | Two cooks on one pot, chef, and nobody on the other. My fault. I wrote the board. |
| `Mistake_Any_CameBack` | Midnight, chef. I came back for my charger, and I straightened the towels. You can't unsee a crooked towel. |

## Etta

The breeder's hands. Labels everything, lunch included, because of all the things that got lost without one.  
*Every text is a row of labels in capitals, and the last one is ME.*  
**When it's slipping:** There's no ME on the list.

### Being hired: Etta

**Etta:** I'm Etta. I made you a label, but I didn't know what you're called, so it says "boss, maybe."

**Etta:** It's {UpFront} before I start. I've brought an envelope. I already wrote the number on it. I was hopeful.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Do you label everything?* → `03`
- ▸ *Not yet* → `05`

`03` **Etta:** Everything I ever lost, I lost because nobody had written on it. ...I was talking about jars. I think I was talking about jars.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Etta:** Thank you. I'll cross out the "maybe."  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Etta:** That's all right. I'll peel it off. They come off clean. I checked.

### On the job: Etta

| When | What they say |
| --- | --- |
| `FirstShift` | MOTHERS: all alive. CUTTINGS: in. LUNCH: labeled. ME: happy to be here. |
| `GoodShift` | TRAY ONE: rooting. TRAY TWO: thinking about it. ME: not allowed to poke them. |
| `GoodShift` | MOTHERS: fine. LABELS: straight. THE ONE IN THE CORNER: dramatic. ME: fine. |
| `GoodShift` | TODAY: good. MY SANDWICH: gone by ten. SUSPECT: known. ME: sorry. |
| `GoodShift_Warm` | THIS JOB: the longest I've ever kept a label on anything. ME: staying, if that's all right. |
| `GoodShift_Cold` | TRAYS: done. |
| `NoShow` | SHIFT: missed. REASON: a bad day, no label for it. ME: working on the label. |
| `NoShow` | SHIFT: missed. ALARM: set for the wrong day. ME: labeling the alarm. |
| `AsksRaise` | ENVELOPE: {Raise} a shift. STATUS: imaginary so far. ME: hopeful. |
| `AsksRaise_Cold` | WAGE: should be {Raise} a shift. |
| `RaiseGiven` | ENVELOPE: real. ME: also real, it turns out. |
| `PayCut` | WAGE: smaller. REASON: blank. ME: not good with a blank. |
| `PayLate` | FRIDAY: empty. STILL TO COME: {WagesOwed}. ME: checking the label again. |
| `PaidLate` | WAGES: arrived. CONDITION: late, undamaged. ME: relieved. |
| `Guilty` | Yes. I labeled it "broken" and took it home. It wasn't broken. That's the only false label I've ever written. |
| `Innocent` | No. If I'd taken any, there'd be a gap with a label on it saying "gap." I can't help it. That's who I am. |
| `Arrested` | It's Etta. They've taken my pen. It's {CrewBail}. I'm in a room with nothing written on anything. |
| `BailedOut` | DOOR: open. YOU: a good person. I'm going to put that on something. ME: out. |
| `LawyerSent` | LAWYER: excellent. THINGS I SAID: none. ME: home, and labeling the cat. |
| `LeftInside` | VISITORS: none. MESSAGES: none. LAWYER: none. That's the whole list. |
| `OutEarly` | RELEASED: early. REASON: not given. ME: I don't like it either. |
| `TurnedDownOffer` | OFFER: more money. ANSWER: no. ME: surprised how fast I said it. |
| `Quit` | KEYS: on the shelf. BADGE: on the hook. LABEL: former. |
| `Scared` | POLICE: everywhere. HANDWRITING: gone. ME: going home. Sorry. Really sorry. |
| `Poached` | NEW JOB: yes. WHERE: can't say. ME: sorry. MY LABELS: please read them. They're all true. |
| `Fired` | Oh. ...Can I finish the labels? It's only half of them that know who they are. |
| `Fired_Paid` | A week? I don't have a label for that. ...Thank you. That'll do for now. |
| `CaughtLeft` | ETTA: leaving. REASON: scared. ME: not proud of it. |
| `CaughtStayed` | WHO LEFT: not me. WHO'S FRIGHTENED: also me. ME: here anyway. |
| `Promoted` | People don't hold still for a label. ...I could do badges. Everybody could have a badge. |
| `GoodShift_Manager` | STAFF: present. BADGES: made. BADGES WORN: one. ME: wearing it. |
| `Mistake_Breeder_Labels` | TRAY THREE: actually tray four. TRAY FOUR: actually tray three. ME: lying on the floor. FLOOR: labeled. |
| `Mistake_Manager_DoubleBooked` | JOB ONE: two people. JOB TWO: no people. ME: the cause. |
| `Mistake_Any_CameBack` | MIDNIGHT: visitor. REASON FOR VISIT: charger. ME: the visitor. Sorry. |

## Clement

The one at the door. Large, polite and rarely asked twice. Knits. Never lays a hand on anybody.  
*Good evening. Slow, courteous and exact, and a little sad about how he looks to other people.*  
**When it's slipping:** There's no good evening.

### Being hired: Clement

**Clement:** Good evening. My name is Clement. I'm told you have a door.

**Clement:** I'd need {UpFront} first, please. Then I stand there, and I'm polite, and that's generally the end of it.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *And if polite doesn't work?* → `03`
- ▸ *Not yet* → `05`

`03` **Clement:** Then I'm polite again, from slightly closer. I've never needed a third one.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Clement:** Thank you. ...Would you mind if I sat down? I make people nervous, talking down at them.  
<sub>event `Crew.Hire.Yes`</sub>

**Ash:** Of course.

`05` **Clement:** Of course. Thank you for seeing me. Good evening.

### On the job: Clement

| When | What they say |
| --- | --- |
| `FirstShift` | Good evening. A quiet first shift. I held the door for fourteen people, and twelve thanked me. I remember the two. |
| `GoodShift` | Good evening. A gentleman wished to come in, and I wished him not to. We agreed in the end. He thanked me. |
| `GoodShift` | Good evening. Somebody called me "sir" and then dropped his keys. I picked them up for him, and he called me "sir" again. |
| `GoodShift` | Good evening. Nothing to report. I finished a scarf. |
| `GoodShift_Warm` | Good evening. People see the size and stop there. You said "of course" when I asked to sit down. I haven't forgotten it. |
| `GoodShift_Cold` | The door was fine. |
| `NoShow` | Good evening. I wasn't there, and I'm sorry. I've no excuse that would fit through the door. |
| `NoShow` | Good evening. I missed my shift. My mother had a fall. She's quite all right. I ought to have sent word, and I'm sorry. |
| `AsksRaise` | Good evening. I wonder if I might ask for {Raise} a shift, please. I'll only ask the once. |
| `AsksRaise_Cold` | {Raise} a shift. I don't usually have to ask. |
| `RaiseGiven` | Good evening. Thank you. I've bought my mother a chair. A proper one. She says thank you too. |
| `PayCut` | Good evening. I've seen the new figure. I'd have been grateful to hear it in person. I'd have sat down for it. |
| `PayLate` | Good evening. It's about Friday: {WagesOwed}. I ask people for what they owe for a living. Please don't make me good at this one. |
| `PaidLate` | Good evening. Received, with thanks. I never doubted it out loud. |
| `Innocent` | No. ...People have always thought it of me, on account of the size. I hadn't known you did. I beg your pardon. I need a minute. |
| `Arrested` | Good evening. It's Clement. I'm being held, and it's {CrewBail}. They sent six of them. I said one would have been plenty. |
| `BailedOut` | Good evening. Thank you. I apologized to the bench on my way out. It had done its best. |
| `LawyerSent` | Good evening. I'm home. Please thank the lawyer for me. I'm told I was a pleasure to represent. |
| `LeftInside` | I'm out. I kept my good shirt buttoned, in case somebody came. |
| `OutEarly` | Good evening. They sent me home early, with an apology. I've never had an apology from them before. I don't know what to do with it. |
| `TurnedDownOffer` | Good evening. I was offered a better-paid door. I said no, thank you. They asked twice. I said it again, and they went. |
| `Quit` | I won't be on the door again. I'd say it had been a pleasure, but I was brought up not to lie. |
| `Scared` | Good evening. There's a great deal of police about, and I'm easy to describe. I'm sorry. I have to be indoors for a while. |
| `Poached` | Good evening. I've accepted another door. I looked for a polite way to tell you, and there isn't one, so I'm only telling you. Sorry. |
| `Fired` | I see. Thank you for telling me standing up. ...I'll show myself out. I know where the door is. |
| `Fired_Paid` | That's very decent of you. I'll hold it for you one last time. After you. |
| `CaughtLeft` | Good evening. I'm sorry for your trouble. My mother has asked me to find a quieter door, and I've never refused her. |
| `CaughtStayed` | Good evening. I'm on the door, the same as ever. I should like to see somebody try it. Please don't tell anybody I said that. |
| `Promoted` | You'd like me to tell people what to do? ...I generally just stand there, and they work it out. |
| `GoodShift_Manager` | Good evening. I asked everybody how they were, and they all said "fine" very quickly. I'd like to find a kinder chair to ask from. |
| `Mistake_Enforcer_Scene` | Good evening. I made a scene on the stairs. I raised my voice. I've written to everybody on the landing to apologize. |
| `Mistake_Manager_DoubleBooked` | Good evening. I sent two people to one job and nobody to the other. I've apologized to both jobs. |
| `Mistake_Any_CameBack` | Good evening. I came back at midnight for my charger. I tried to be quiet. I'm not the right shape for it. Sorry. |

## Family (a spare voice)

A spare voice, for the second person of a kind and everybody after. Works for a houseful of relatives who all think it's storage.  
*Plain and warm. Every story has a relative in it.*  
**When it's slipping:** There's nobody in the story.

### Being hired: Family

**Family:** I come from a big family, and somebody in it always needs shoes. It's {UpFront} up front, if that's all right.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Family:** Thank you. That's a lot of shoes.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Family:** No trouble. They've got feet for a while yet.

### On the job: Family

| When | What they say |
| --- | --- |
| `FirstShift` | First day went fine. My aunt called twice. I told her I work in storage. She said, "Storing what?" She's quick. |
| `GoodShift` | Good day. My cousin says I've got a calling. He thinks it's storage, but I took it. |
| `GoodShift` | All done. There are ten people coming for supper, so wish me luck. |
| `GoodShift_Cold` | It's done. Good night. |
| `NoShow` | I didn't make it in. Somebody's always got a fever in this house, and today it was everybody. |
| `NoShow` | I missed it. Four of us share one alarm, and it turns out none of us was in charge of it. |
| `AsksRaise` | There's another baby on the way. Not mine. It's never mine. {Raise} a shift would help. |
| `RaiseGiven` | Thank you. My grandmother's lighting a candle for you, and she doesn't even know what you're called. |
| `PayCut` | All right. We've done less on less. I'd rather not find out how much less. |
| `PayLate` | My rent is four people's rent. It's {WagesOwed}, from Friday. I've told them all it's coming. |
| `PaidLate` | It came. Everybody's eaten. Nobody knows it was close, except you and me. |
| `Guilty` | Yes. It was a birthday, and then it was another birthday. There are a lot of birthdays. |
| `Innocent` | No. My mother would know. She'd know from the stairs. |
| `Arrested` | It's me. They've got me. It's {CrewBail}. Please don't call the house. Somebody always picks up. |
| `BailedOut` | You got me out. I told them at home I'd been working late. It's the first time that sounded restful. Thank you. |
| `LawyerSent` | I'm home. The lawyer said I didn't have to say a word. In my family nobody had ever suggested that. |
| `LeftInside` | I'm out. My uncle was waiting at the door. He doesn't drive. He walked. |
| `OutEarly` | They let me go early. My aunt says that's luck. My grandmother says there's no such thing. They're still at it. |
| `TurnedDownOffer` | Somebody offered me more to go and work for them. I said I've got enough people to get used to already. |
| `Quit` | I'm stopping. They need me at home, and they say thank you. |
| `Scared` | There's police everywhere, and I've got too many people waiting up for me. I'm sorry. I have to be boring now. |
| `Poached` | I've found something that pays more. I've got too many mouths to be loyal. I'm sorry. |
| `Fired` | All right. ...I'll tell them it was the economy. |
| `Fired_Paid` | A whole week? That's the gas bill and a cake. Thank you. I mean it. |
| `CaughtLeft` | My mother heard about you. She's hidden my shoes. I won't be back. |
| `CaughtStayed` | I'm staying. In my family you don't leave people. You just bring it up every Christmas. |
| `Promoted` | I grew up with thirteen cousins and one bathroom. I can manage. |
| `GoodShift_Manager` | Everyone's where they should be. I counted heads. I always count heads. |
| `Mistake` | I got something wrong today. I've got a brother who never admits anything, so I'm admitting it. |

## Grumble (a spare voice)

A spare voice. Complains about everything and means none of it.  
*Moans, happily and in detail.*  
**When it's slipping:** No complaints.

### Being hired: Grumble

**Grumble:** That's a terrible street, and those were terrible stairs, and I want {UpFront} up front. When do I start?

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Grumble:** Finally. Something to complain about.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Grumble:** Fine. I'll go home. It's awful there.

### On the job: Grumble

| When | What they say |
| --- | --- |
| `FirstShift` | Well, that was dreadful. My feet hurt, the light's bad, and nobody offered me a chair. Same time again? |
| `GoodShift` | Everything went right today. I don't trust it. |
| `GoodShift` | Done. I'd give it three out of ten, and I've never given anything four. |
| `GoodShift_Cold` | It's done. No complaints. |
| `NoShow` | I didn't come in. I had a whole list of reasons, and then I lost the list. That's the kind of day it was. |
| `NoShow` | I didn't come. I looked out at the weather, and the weather won. I'd like it noted that I also lost. |
| `AsksRaise` | {Raise} a shift. I'd still moan, but I'd moan in better shoes. |
| `RaiseGiven` | Well. Now I've got nothing to say. That's cruel, that is. Thank you. |
| `PayCut` | I've been practicing for this my whole life, and now it's here, I can't think of a thing to say. |
| `PayLate` | Friday came, and {WagesOwed} didn't. That's a real complaint, that one. I'd been saving it. |
| `PaidLate` | It's here. I counted it twice, hoping to be annoyed. It's all there. |
| `Guilty` | Yes. And before you start, I've already said all of it to myself, and I was worse. |
| `Innocent` | No. I tell you when the soap's the wrong soap. You think I'd keep that to myself? |
| `Arrested` | I've been arrested, and the coffee's cold. It's {CrewBail}. I've asked to speak to somebody about the coffee. |
| `BailedOut` | You paid it. I had a whole speech ready about how nobody would. You've ruined it. Thank you. |
| `LawyerSent` | I'm out. The lawyer told me not to say anything at all. Hardest thing I've ever done. |
| `LeftInside` | I'm out. I didn't complain once in there. I want you to think about that. |
| `OutEarly` | They let me go early. I'd only just got used to how bad it was. Nobody said why, so now I've got that to moan about as well. |
| `TurnedDownOffer` | Somebody offered me more money and a chair. I said no. I don't know what's wrong with me. |
| `Quit` | I'm going. I won't give you reasons. I gave you reasons every day. |
| `Scared` | Police everywhere. I've said there was something wrong with this street since I got here, and I'd rather have been wrong. I'm off. |
| `Poached` | I'm going somewhere with more money and a chair. I'll hate it there too. |
| `Fired` | I knew it. I say that about everything, but this time I really did. |
| `Fired_Paid` | A full week? Now I can't even be angry. That's the meanest thing you've ever done. |
| `CaughtLeft` | I said this would happen. I say that about everything, but I'm not staying to be right twice. |
| `CaughtStayed` | So you got caught. The pay's bad, the hours are bad, and now this. Same time as usual? |
| `Promoted` | So people would come to me with their complaints. ...To ME. When do I start? |
| `GoodShift_Manager` | Everybody did their job. I went round looking for something wrong. I'll have another look later. |
| `Mistake` | I made a mess of something today. I'd like to blame the chair. There still isn't a chair. |

## Student (a spare voice)

A spare voice. Studying for a realtor's exam, and only here for now.  
*Quotes the book. Everything is a property with a bit of character.*  
**When it's slipping:** No quotes and no chapters.

### Being hired: Student

**Student:** I'm studying for my realtor's exam, so this is only for now. It's {UpFront} to start. That covers the good highlighters.

- ▸ *(Pay {UpFront})* → `04`
- ▸ *Not yet* → `05`

`04` **Student:** Great. I'll bring my flash cards. You won't mind them. They're very quiet.  
<sub>event `Crew.Hire.Yes`</sub>

`05` **Student:** No problem. That gives me time for chapter four.

### On the job: Student

| When | What they say |
| --- | --- |
| `FirstShift` | First shift done. I went through my flash cards in my head. Question: what's an easement? Don't tell me. |
| `GoodShift` | Good one today. I said definitions under my breath the whole time. Somebody thought I was praying. |
| `GoodShift` | All done. This is a cozy little operation with a lot of character. That means small. I'm on chapter six. |
| `GoodShift_Cold` | Done. I have to study. |
| `NoShow` | I missed my shift. I was at a practice exam. I failed it, if that helps. |
| `NoShow` | I missed my shift. I fell asleep on chapter two. It's the one about being on time. |
| `AsksRaise` | Comparable positions in this area go for {Raise} a shift. That's the phrase. It's in bold, so you know it works. |
| `RaiseGiven` | Thank you! "Motivated owner." That's a real phrase. I'm going to use it about you. |
| `PayCut` | Okay. "Priced to move." I know what that one means, too. |
| `PayLate` | Hi. "Payment is due on closing." Closing was Friday. It's {WagesOwed}. |
| `PaidLate` | Received. The book calls that "a short delay," and there's a whole page on not mentioning it. |
| `Guilty` | I did. I needed the exam fee. ...I've paid it now, and I can't even look at the book. |
| `Innocent` | No. There's a form that asks if I've ever taken anything. I've been looking forward to that form. |
| `Arrested` | It's me. I've been arrested. It's {CrewBail}. There's a question about this on the exam form. I just thought of it. |
| `BailedOut` | You paid. Thank you. "Needs some work, good bones." That's you. I decided that in there. |
| `LawyerSent` | I'm home. The lawyer used three words I have cards for. I nearly put my hand up. |
| `LeftInside` | I'm out. I knew every card by the end. I ran out of cards before I ran out of days. |
| `OutEarly` | They let me go early. No reason given. In the book that's "subject to change without notice." |
| `TurnedDownOffer` | Somebody made me an offer. I asked for it in writing, like the book says. They left. |
| `Quit` | I'm going. It's not the exam. I'd like you to know it's not the exam. |
| `Scared` | There's police on every corner. The book would say "excellent security." I can't make that one sound good. I'm out. |
| `Poached` | I've had a better offer, and I've accepted it. The book says to be brief. |
| `Fired` | Okay. "Vacant possession." That's when everybody's gone. ...Sorry. It helps. |
| `Fired_Paid` | A week's pay? That's the exam, the retake, and the second retake. Thank you for believing in all three. |
| `CaughtLeft` | I can't have this on the form. I'm sorry. I really did like it here. |
| `CaughtStayed` | I'm still here. The market goes down, and it comes back up. That's chapter one. It's the only chapter I'm sure of. |
| `Promoted` | Management. Is there an exam? ...There's no exam? I'm in. |
| `GoodShift_Manager` | All good today. I graded everybody. They all passed. I've never been on that side of it. |
| `Mistake` | I got one wrong today. In the book, the right answer's upside down at the bottom of the page. I could've used that. |

## When each line plays

| Situation | When |
| --- | --- |
| `FirstShift` | their first shift is done, with no mistake in it |
| `GoodShift` | a later shift with work in it and no mistake, now and then |
| `GoodShift_Warm` | the same, once they think more of the player than on the first day |
| `GoodShift_Cold` | the same, once they think less. It's said once, and then they stop writing about good shifts until it's mended |
| `NoShow` | a shift they missed |
| `AsksRaise` | payday, and their wage is under what they're worth |
| `AsksRaise_Cold` | the same, once they think less of the player |
| `RaiseGiven` | the player pays what they asked |
| `PayCut` | the player lowers their wage, by any amount |
| `PayLate` | the day after payday has gone by too, and they're still owed |
| `PaidLate` | everything late is paid |
| `Guilty` | the player says they took some, and they did |
| `Innocent` | the player says they took some, and they didn't |
| `Arrested` | police have them. It's their call from the station |
| `BailedOut` | the player paid the bail |
| `LawyerSent` | they were held to the end, with a lawyer the player paid for |
| `LeftInside` | they were held to the end, and nobody did anything |
| `OutEarly` | they're out before the end, and nobody says why. It's this line whether they talked or were only lucky |
| `TurnedDownOffer` | a rival offered them more, and they said no (OfferFromRival gives OutLeaves False) |
| `Quit` | they leave because they've had enough |
| `Scared` | they leave because there are too many police about |
| `Poached` | they leave for a rival's offer |
| `Fired` | the player lets them go with less than a week's pay, or with wages still owed |
| `Fired_Paid` | the player lets them go with a week's pay and nothing owed |
| `CaughtLeft` | the player was caught, and they leave |
| `CaughtStayed` | the player was caught, and they stay |
| `Promoted` | the player makes them the manager |
| `GoodShift_Manager` | a good shift as the manager, whatever their old job was. A manager who has gone cold says nothing about it |
| `Mistake_` and a row of DT_CrewMistakes | something went wrong on a shift. The day's summary says what, and this is how they put it |
| `Mistake` | the same, from a spare voice |

| Event | What it does |
| --- | --- |
| `Crew.Meet.` and a voice | the player sits down with somebody they could hire |
| `Crew.Favor.` and a voice | they ask for something that isn't work |
| `Crew.Hire.Yes` | sent by the dialogue: the player pays the week up front: `Hire` |
| `Crew.Favor.Done` | sent by the dialogue: the player helps with something that isn't work: `HelpOut` |
