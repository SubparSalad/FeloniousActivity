# Felonious Activity: the radio script

*Made by `python3 Tools/story.py build` from [DT_RadioItems](../../Data/Radio/DT_RadioItems.csv), [DT_RadioLines](../../Data/Radio/DT_RadioLines.csv) and [DT_Barks](../../Data/Story/DT_Barks.csv). Don't edit this file: change the tables and run the build again.*

**Status:** none of this is in the game yet. How the news chooses what to say is in [the radio](../audio/radio.md).

**Odile** reads the news on Corvale Radio, 109.1. **Buck** reads the same news on Corvale Louder, 109.5.

A bulletin is the opening, 2 stories, the weather and the close. With these lines the shortest takes 18 seconds and the longest 31, at 170 words a minute.

## Three bulletins

**An ordinary dry morning**

- **Odile**, 22 seconds: This is Corvale, at the top of the hour. I'm Odile Penn. Here's what happened, in order. The Kilnside garden show opens on Saturday. Organizers are expecting tomatoes. One lane under the viaduct is closed because of a goose. It's expected to move when it's ready. No rain today. The forecast calls it a day. That's the news. There'll be more of it.
- **Buck**, 29 seconds: It's the top of the hour, and it's already a bad one. I'm Buck Tarrant. Here's what they did NOW. The garden show's on Saturday, and they want you to PAY to look at a tomato. I HAVE a tomato! ONE goose has closed a road. One! And nobody at the county has the nerve to TALK to it! No rain today. Don't get comfortable. That's how they GET you. That's the news. I didn't make it up. I wish I HAD.

**A wet day, after somebody on the stairs smelled something**

- **Odile**, 24 seconds: This is Corvale, at the top of the hour. I'm Odile Penn. Here's what happened, in order. Residents of a Tallow Street building reported a smell on the stairs. The gas company came. It isn't gas. The number nine bus is running eleven minutes late. The county describes this as an average. Rain today. The weather service recommends being indoors. That's the news. There'll be more of it.
- **Buck**, 30 seconds: It's the top of the hour, and it's already a bad one. I'm Buck Tarrant. Here's what they did NOW. There's a smell on Tallow Street, and the gas company says it isn't THEIRS! So whose IS it? The number nine is late. AGAIN. Eleven minutes! A man could retire at that bus stop. One of them HAS. RAIN! They knew! They always know, and they tell you when you're already WET! That's the news. I didn't make it up. I wish I HAD.

**The day after a customer got into trouble**

- **Odile**, 26 seconds: This is Corvale, at the top of the hour. I'm Odile Penn. Here's what happened, in order. A local warehouse has named its employee of the month. For the third month in a row, it's the robot. The retired bus workers' club meets on Thursday. It asks you to look in on anyone you haven't seen lately. No rain today. The forecast calls it a day. That's the news. There'll be more of it.
- **Buck**, 28 seconds: It's the top of the hour, and it's already a bad one. I'm Buck Tarrant. Here's what they did NOW. Employee of the month at the warehouse? The ROBOT. Third time running! It doesn't even come to the lunch! The bus workers' club wants you to look in on people. No jokes. Go and knock. I'll wait. No rain today. Don't get comfortable. That's how they GET you. That's the news. I didn't make it up. I wish I HAD.

## Every bulletin

The opening, the weather and the close.

**Open**

- **Odile:** This is Corvale, at the top of the hour. I'm Odile Penn. Here's what happened, in order.
- **Buck:** It's the top of the hour, and it's already a bad one. I'm Buck Tarrant. Here's what they did NOW.

**Close**

- **Odile:** That's the news. There'll be more of it.
- **Buck:** That's the news. I didn't make it up. I wish I HAD.

**Dry** · a dry day

- **Odile:** No rain today. The forecast calls it a day.
- **Buck:** No rain today. Don't get comfortable. That's how they GET you.

**Rain** · a wet day

- **Odile:** Rain today. The weather service recommends being indoors.
- **Buck:** RAIN! They knew! They always know, and they tell you when you're already WET!

**Storm** · a storm on the way

- **Odile:** A storm is on its way. The power company asks everyone to put a candle where they can find it in the dark.
- **Buck:** BIG storm coming! Find your candles! Find them NOW, while you can still SEE them!

## Stories that answer something

Each one waits for something to happen. It never says who did it.

**TipLine** · the day after `Heat.Tipline.Posted`

- **Odile:** The sheriff's office reports a busy week for its tip line. Most of the calls were about parking.
- **Buck:** The tip line is ringing off the wall, and what are you people calling about? PARKING!

**Outage** · right after `Power.Restored`

- **Odile:** Power is back on in most of Kilnside. The company blames a squirrel. The squirrel couldn't be reached.
- **Buck:** The lights are back on, and who are they blaming? A SQUIRREL. It's always the little guy!

**Friendly** · the day after `SaleAtDoor`: a sale at your door

- **Odile:** A survey finds Kilnside is the friendliest neighborhood in the county. People drop in. They don't stay long.
- **Buck:** Kilnside is the friendliest neighborhood in the county! Everybody visits everybody! I've had the kettle on since NOVEMBER!

**NightOwls** · the day after `VisitorAtNight`: a visitor late at night

- **Odile:** Kilnside residents are staying up later. A sleep expert advises against it. She was reached at one in the morning.
- **Buck:** Who is knocking on doors at MIDNIGHT? Somebody is! I know, because I was up! I'm ALWAYS up!

**Stairs** · the day after `ExtraVisitor`: too many visitors

- **Odile:** A Tallow Street landlord says his stairs are wearing out early. He has asked people to use them less.
- **Buck:** A landlord wants people to walk on his stairs LESS. They're stairs! What do we do instead, CLIMB?

**NewFaces** · the day after `NewFaceAtDoor`: a new face at the door

- **Odile:** The county says new people are discovering Kilnside. It's looking into why.
- **Buck:** NEW people in Kilnside! On purpose! Nineteen years I've been here, and nobody's shown me what the appeal IS!

**Smell** · the day after `SmellLeak`: smell in the hallway

- **Odile:** Residents of a Tallow Street building reported a smell on the stairs. The gas company came. It isn't gas.
- **Buck:** There's a smell on Tallow Street, and the gas company says it isn't THEIRS! So whose IS it?

**Glow** · the day after `LightLeakHour`: grow light seen from the street

- **Odile:** Callers asked about a glow over Tallow Street at night. The weather service says it isn't weather.
- **Buck:** There's a GLOW over Tallow Street, and the weather service says it isn't weather! What do we PAY them for?

**Hum** · the day after `NoiseHour`: fans running at night

- **Odile:** The county sent someone to look into a hum in Kilnside. The inspector agreed that it was a hum.
- **Buck:** There's a hum in Kilnside, all night! The county sent a man to listen. He says he quite LIKED it!

**Meters** · the day after `PowerBillSpike`: a climbing electric bill

- **Odile:** Corvale Power and Light reports record demand in Kilnside. It has thanked its customers and raised its prices.
- **Buck:** The power company had a record month, and how do they say thank you? They put the price UP!

**Bins** · the day after `GrowWasteInTrash`: grow waste in the trash

- **Odile:** Collectors have named the best-smelling bin in Kilnside. The building it belongs to hasn't come forward.
- **Buck:** There's an award for the best-smelling BIN! Nineteen years I've done this job, and I've won NOTHING!

**Drivers** · the day after `DeliverySeesGrow`: the delivery driver saw something

- **Odile:** Delivery drivers reported four hundred unusual things at the door last month. Most of them were dogs.
- **Buck:** Delivery drivers get nine SECONDS at your door, and they're writing REPORTS? Write down where my package went!

**Landlords** · the day after `LandlordSmellsGrow`: the landlord smelled it

- **Odile:** The landlords' association held its yearly dinner. The main topic was smells. The second was the fish.
- **Buck:** The landlords held a DINNER to talk about smells! You know who paid for it? Go and smell your RENT!

**Plumbers** · the day after `RepairmanSeesGrow`: the repairman saw the closet

- **Odile:** The plumbers' guild has voted against a code of silence. Members said they'd rather not say why.
- **Buck:** The plumbers VOTED on keeping their mouths shut about what they see! It was close! It was TOO close!

**Bang** · the day after `LoudWork`: loud work in the apartment

- **Odile:** Somebody in Kilnside has finished putting up a shelf. Neighbors on three floors have sent congratulations.
- **Buck:** Somebody in Kilnside is BANGING. One bang! Then nothing! I can't sleep until I hear the OTHER one!

**Noodles** · the day after `SmokeAlarm`: the smoke alarm went off

- **Odile:** The fire department reminds residents that noodles need water. It didn't say what had brought this on.
- **Buck:** The fire department is telling grown adults to put WATER in their noodles! We're not going to MAKE it!

**Foil** · the day after `FoilWindowHour`: foil over the window

- **Odile:** Drivers on Tallow Street report a blinding light at about noon. The county believes it's a window.
- **Buck:** Somebody on Tallow Street has gift-wrapped a WINDOW! In FOIL! I had to pull over!

**Unwell** · the day after `CustomerSick`: a bad batch made a customer sick

- **Odile:** Corvale General says more people than usual came in feeling unwell. Most couldn't say what they'd had.
- **Buck:** People are getting SICK, the hospital asks what they had, and everybody says soup. Who's MAKING this soup?

**LookIn** · the day after `CustomerInTrouble`: a customer in visible trouble · read straight, and no ad after it

- **Odile:** The retired bus workers' club meets on Thursday. It asks you to look in on anyone you haven't seen lately.
- **Buck:** The bus workers' club wants you to look in on people. No jokes. Go and knock. I'll wait.

**Inspector** · the day after `Building.Inspection.Announced`

- **Odile:** The county is inspecting more buildings in Kilnside. The inspector was described, by everyone, as thorough.
- **Buck:** The county's coming to look at your building! They'll write down everything that's wrong! Bring them more PAPER!

**Passed** · the day after `Building.Inspection.Passed`

- **Odile:** A Kilnside apartment passed its county inspection this week. The inspector called it boring, twice.
- **Buck:** An apartment in Kilnside PASSED an inspection! Frame it! Best news I've read since they HIRED me!

**Patrol** · the day after `Heat.Patrol.Slowed`

- **Odile:** The sheriff's office has doubled patrols in Kilnside. It's one car, going round twice.
- **Buck:** Twice the patrols in Kilnside! It's one car, going round TWICE! I waved! It didn't wave BACK!

**Doors** · the day after `Heat.Knock.Passed`

- **Odile:** Sheriff's deputies knocked on doors in Kilnside this week. Some people weren't in, quite loudly.
- **Buck:** Deputies are knocking on doors in Kilnside! One of them knocked on MINE! He wanted an AUTOGRAPH!

**QuietWeek** · the day after the heat drops back to calm

- **Odile:** The sheriff's tip line has had its quietest week of the year. A deputy checked that it was plugged in.
- **Buck:** NOBODY called the tip line! A whole week! You people used to CARE what your neighbors were doing!

**FakeBills** · the day after `Cash.Fake.Found`

- **Odile:** The bank says counterfeit twenties are going around. It says you can tell them apart by looking.
- **Buck:** Fake twenties are going around! I checked my wallet. I don't have ANY twenties! I'm SAFE!

**Prices** · the day after `Supply.PriceRaise`

- **Odile:** Prices went up again this week. Nobody knows who decided this. Everyone agrees it was somebody else.
- **Buck:** Everything's gone UP! I asked why! They said everything's gone up! That's not a reason, that's an ECHO!

**Job** · the day after `Job.Accepted` · only once in a game

- **Odile:** Unemployment in Kilnside has fallen by one. The county is taking the credit.
- **Buck:** ONE person got a job, and the county threw a party! They let the ROBOT cut the cake!

**Tomato** · the day after `Room.Gift.Tomato` · after GardenShow has been read · only once in a game

- **Odile:** First prize at the Kilnside garden show went to a tomato. The runner-up was also a tomato.
- **Buck:** The tomato won! Of COURSE the tomato won! There were eleven entries, and they were ALL tomatoes!

**Pipes** · the day after `Room.Pipe.Burst`

- **Odile:** Heavy rain fell inside a Kilnside building yesterday. The weather service says that one isn't theirs.
- **Buck:** It's raining INSIDE a building in Kilnside! And you know what the landlord sent? A BUCKET!

**Scales** · the day after `LightBag`

- **Odile:** Sales of kitchen scales are up in Kilnside. A shopkeeper says people just want to be sure.
- **Buck:** Everybody's buying a kitchen SCALE! Nobody trusts anybody! I weighed my sandwich! It was LIGHT!

**GoodMood** · the day after `HeavyBag`

- **Odile:** Kilnside residents were in a good mood this week. Economists have been sent for.
- **Buck:** People in Kilnside are HAPPY! Smiling! In the street! I don't like it, and nobody will tell me WHY!

## Everyday stories

These fill the bulletin the rest of the time.

**Bus**

- **Odile:** The number nine bus is running eleven minutes late. The county describes this as an average.
- **Buck:** The number nine is late. AGAIN. Eleven minutes! A man could retire at that bus stop. One of them HAS.

**Robot**

- **Odile:** A local warehouse has named its employee of the month. For the third month in a row, it's the robot.
- **Buck:** Employee of the month at the warehouse? The ROBOT. Third time running! It doesn't even come to the lunch!

**Goose**

- **Odile:** One lane under the viaduct is closed because of a goose. It's expected to move when it's ready.
- **Buck:** ONE goose has closed a road. One! And nobody at the county has the nerve to TALK to it!

**Rent**

- **Odile:** Rents in Kilnside went up again this quarter. Tenants said they'd been expecting it.
- **Buck:** Rents in Kilnside are UP again! You know what's coming DOWN? The CEILINGS!

**Grid**

- **Odile:** The power company says the grid is holding up well, considering.
- **Buck:** They say the grid is holding up well, CONSIDERING. Considering WHAT?

**GardenShow** · only once in a game

- **Odile:** The Kilnside garden show opens on Saturday. Organizers are expecting tomatoes.
- **Buck:** The garden show's on Saturday, and they want you to PAY to look at a tomato. I HAVE a tomato!

**Pothole** · only once in a game

- **Odile:** The pothole on Kiln Street is ten years old today. The county sent a card.
- **Buck:** The pothole's ten years OLD! They had a cake! They put the cake IN the pothole!

**Statue** · only once in a game

- **Odile:** Calder's missing statue has been found. It was behind the other statue.
- **Buck:** They found the statue! It was behind the OTHER statue! We paid a man three WEEKS to look for it!

**BusOnTime** · only once in a game

- **Odile:** The number nine bus arrived on time this morning. Nobody was there.
- **Buck:** The number nine was on TIME! Everybody missed it! Nobody told us it could DO that!

**GooseMoved** · after Goose has been read · only once in a game

- **Odile:** The goose has left its lane under the viaduct. It's now in the other lane.
- **Buck:** Good news! The goose MOVED! It moved to the other LANE!

**Brickworks** · only once in a game

- **Odile:** The brickworks won't be reopening. It closed forty years ago, and the county has finished its review.
- **Buck:** The county took a YEAR to decide not to reopen the brickworks! There's a TREE growing out of it!

**Library** · only once in a game

- **Odile:** A library book has come back thirty-one years late. The reader said the ending wasn't worth it.
- **Buck:** A library book came back thirty-one years late! The fine's bigger than my CAR! He didn't even LIKE it!

**RobotFridays** · after Robot has been read · only once in a game

- **Odile:** The warehouse robot has asked for Fridays off. The company is considering it. The staff asked first.
- **Buck:** The ROBOT wants Fridays off! And they'll GIVE it to him! I asked in March!

**Viaduct**

- **Odile:** The viaduct has been measured again. It's still there, and it's still the city line.
- **Buck:** They MEASURED the viaduct! It hasn't moved! It's a viaduct! What were they HOPING for?

**Elevator**

- **Odile:** The courthouse elevator is out of order. People are asked to be innocent on the ground floor.
- **Buck:** The courthouse elevator's BROKEN again! Justice is on the third floor, and I've got bad KNEES!

**Meeting**

- **Odile:** The council met to discuss how long its meetings are. The meeting continues.
- **Buck:** The council's STILL in that meeting! The one about how long the meetings are! Somebody open a WINDOW!

**Trumpet**

- **Odile:** Lost property at the bus station this week: nine umbrellas, four gloves, and a trumpet.
- **Buck:** Somebody left a TRUMPET on the bus! How do you get all the way home and not NOTICE?

**Clock**

- **Odile:** The clock on Market Hall is four minutes slow. The council has asked the city to allow for it.
- **Buck:** The Market Hall clock's four minutes SLOW! So I wasn't late! Nobody in this town has EVER been late!

**Survey**

- **Odile:** Six in ten Corvale residents say they'd rather not say. The other four weren't home.
- **Buck:** They did a SURVEY, and nobody would tell them anything! That's the first good thing I've heard about this town!

**Choir**

- **Odile:** The choir at St. Brannoc's needs tenors for its next concert. It has enough of everything else.
- **Buck:** The choir needs TENORS! So I went! I sang! They said they'd had somebody QUIETER in mind!

**Tuesday**

- **Odile:** The weather service has apologized for last Tuesday. It didn't say what for.
- **Buck:** They've APOLOGIZED for last Tuesday! What happened on Tuesday? I was HERE on Tuesday!

**Bench** · only once in a game

- **Odile:** A new bench has been put in on Calder Street. It faces the old bench.
- **Buck:** There's a new bench, and it faces the OLD bench! So now you've got to look at PEOPLE!

**Pigeons** · only once in a game

- **Odile:** The pigeons are back on the courthouse roof. The net has gone back to the shop.
- **Buck:** We bought a net to keep the pigeons OFF! Forty feet of it! They're using it as a HAMMOCK!

**FreeParking** · only once in a game

- **Odile:** Parking on Arch Street will be free from Monday. The spaces are being removed on Sunday.
- **Buck:** Free PARKING on Arch Street! And do you know what they did next? They took away the SPACES!

**FunRun** · only once in a game

- **Odile:** The Corvale fun run was won by a man who says he was running for the bus.
- **Buck:** Some man won the fun run, and he wasn't even IN it! He was after the BUS!

**Recycling** · only once in a game

- **Odile:** The county's new guide to recycling is forty pages long. It can't be recycled.
- **Buck:** FORTY pages about recycling! I put mine in the bin, and it was the WRONG BIN!

## The stations' own voices

Between things, and before each record at night.

**Name**

- **Odile:** This is Corvale Radio, one hundred nine point one. The news, and then the weather.
- **Buck:** This is Corvale LOUDER! One hundred nine point five! The same news, but we MEAN it!

**Dial**

- **Odile:** This is Corvale Radio. If you'd prefer this with shouting, turn the dial slightly to the right.
- **Buck:** Corvale Louder! If you want the news read to you like a bedtime story, go LEFT!

**Nobody**

- **Odile:** You're listening to Corvale Radio. Nobody is making you.
- **Buck:** You're listening to Corvale Louder! GOOD! Somebody has to!

**AfterRain** · only on Corvale Radio

- **Odile:** That's all the news until seven. This is Calder Street, After Rain. The label has worn off the rest.

**ThirdShift** · only on Corvale Radio

- **Odile:** If you're still up, this is Third Shift. If you're working, thank you. If you aren't, good luck.

**RentIsDue** · only on Corvale Louder

- **Buck:** That's it! I've run out of news! Here's Rent Is Due! It IS, by the way! Check the CALENDAR!

**OneRecord** · only on Corvale Louder

- **Buck:** It's two in the morning, and I've got ONE record! Here it is AGAIN!

## Ads

Every shop and brand is invented. They're in [DT_Brands](../../Data/World/DT_Brands.csv).

**Sunup** · Sunup Grocery

- **Odile:** Sunup Grocery, on Tallow Street. Bread, batteries, and change for a twenty, for a small fee. The fee is the polite part.
- **Buck:** Sunup Grocery! They'll change your twenty for a FEE! It's robbery, and it's the NICEST robbery in town!

**Brothwick** · Brothwick

- **Odile:** Brothwick Cup Noodles. Three minutes, hot water, and you've had dinner. Brothwick. It counts.
- **Buck:** Brothwick Cup Noodles! Is it dinner? It's HOT! It's in a cup! It COUNTS!

**Hardware** · Corvale Hardware

- **Odile:** Corvale Hardware. Everything but the reason. If you have to ask what it's for, so will we.
- **Buck:** Corvale Hardware! They'll ask what you're building! You tell them a SHELF! It's ALWAYS a shelf!

**Nowish** · Nowish

- **Odile:** Nowish. It's on its way. It has been since Tuesday.
- **Buck:** Nowish! It'll be there NOWISH! They put it in the NAME! You can't even complain!

**FreshAlibi** · Fresh Alibi

- **Odile:** Fresh Alibi air fresheners. Now in Linen, Meadow, and Nobody Was Here.
- **Buck:** Fresh Alibi! It smells like NOBODY was here! What does nobody smell like? LINEN!

**Mattress** · The Mattress Question

- **Odile:** The Mattress Question, on Quarry Road. Our closing-down sale is in its eleventh year. Everything must go. Nothing has.
- **Buck:** The Mattress Question is closing DOWN! Eleven years! I've bought three mattresses out of PITY! Shut the door, then!

**TillFriday** · Till Friday

- **Odile:** Till Friday. Borrow a hundred today. On Friday, we'll talk.
- **Buck:** Till Friday! They lend you a hundred today, and on FRIDAY they want it back, and it's brought its FRIENDS!

**BarelyMobile** · Barely Mobile

- **Odile:** Barely Mobile. Coverage across most of Kilnside, if you stand by the window.
- **Buck:** Barely Mobile! Coverage EVERYWHERE! Everywhere you're not STANDING!

**Pizza** · Pizza Eventually

- **Odile:** Pizza Eventually. Thirty minutes, or later than that.
- **Buck:** Pizza Eventually! I ordered at LUNCH! It's dark out! And you know what? It was GOOD!

**SaySomething** · the day after `Heat.Tipline.Posted`

- **Odile:** A message from the Corvale County Sheriff's Office. If you see something, say something. If it's parking, say something else.
- **Buck:** The sheriff says if you see something, SAY something! I say something every DAY! They changed their number!

## Stage 2

Not in the one-room demo.

**Sweeping**

- **Odile:** The county will sweep Tallow Street on Monday. Any car left on it will be swept around.
- **Buck:** They're sweeping Tallow Street! Move your car! Or DON'T! They'll just go ROUND it!

## Stage 3

Not in the one-room demo.

**WetWeek** · right after `Rain`: rain all week

- **Odile:** Rain until Friday. After that, more rain.
- **Buck:** Rain until FRIDAY! And after Friday? MORE of it! I've got one dry shoe!

**Heatwave** · right after `Heatwave`: a heatwave

- **Odile:** A hundred degrees by Thursday. The county has opened a cooling center. It's the bus.
- **Buck:** A HUNDRED by Thursday! Don't go outside! Don't stay IN, either!

**Payday** · right after `Payday`: payday

- **Odile:** It's payday for most of Corvale. The shops would like to thank you in advance.
- **Buck:** It's PAYDAY! Enjoy it! It's gone by SUNDAY, and you know it!

**Boiler** · the day after `BoilerOut`: no hot water at the Towers

- **Odile:** The Towers have no hot water until further notice. Residents describe the notice as overdue.
- **Buck:** TWO hundred apartments and no hot water! You know who's got hot water? The man who OWNS them!

**Bug** · the day after `StomachBug`: a stomach bug

- **Odile:** A stomach bug is going round. The hospital's advice is to wash your hands, your sheets, and your hands.
- **Buck:** There's a BUG going round! Stay home! Wash your sheets! Don't shake my HAND, I know where you've been!

**Fair** · the day after `StreetFair`: the street fair

- **Odile:** The street fair is on in Calder. Police have confiscated a quantity of mustard.
- **Buck:** The street fair's BACK, and you can't park, you can't walk, and a hot dog's nine DOLLARS!

**NewTerm** · the day after `NewTerm`: the college is back

- **Odile:** The college is back. Six hundred adults have arrived in Calder with one saucepan each.
- **Buck:** The students are BACK! Grown adults! Six hundred of them! And not one of them knows what a BIN is!

**Digging** · the day after `StreetWorks`: the street is dug up

- **Odile:** Laundry corner has been dug up. The city expects to find out why within the week.
- **Buck:** They've dug up Laundry corner! Nobody knows what they're LOOKING for! I don't think THEY know!

**Holiday** · the day after `HolidayWeek`: a holiday

- **Odile:** It's a quiet week in Corvale. The bus is running a holiday service, which is the same service.
- **Buck:** It's a holiday! Who's working? ME! Me and the ROBOT!

**ShopShut** · only once in a game

- **Odile:** Another shop has closed on the Market side. The sign says it's moving to better premises, but not where.
- **Buck:** ANOTHER shop's shut on the Market side! Soon there'll be nothing left to buy but the SIGNS!

**BestService**

- **Odile:** A Calder dry cleaner has won the customer service award for a sixth year. There were no other entries.
- **Buck:** That dry cleaner won the award AGAIN! Nobody else entered! I asked why! Nobody would TELL me!

**BrightSide** · Bright Side Laundry

- **Odile:** Bright Side Laundry, on Calder Street. Every machine works, except the ones with a sign.
- **Buck:** Bright Side Laundry! You put DIRTY things in, and CLEAN things come out! I wish everything worked like that!

**NeverHappened** · Never Happened

- **Odile:** Never Happened stain remover. Wine, grass, ink, regret. Never Happened.
- **Buck:** Never Happened stain remover! What stain? There was NO stain! PROVE there was a stain!

**LikelyInsurance** · Likely Insurance

- **Odile:** Likely Insurance. You'll probably be fine. We've done the sums.
- **Buck:** Likely Insurance! PROBABLY fine! That's the slogan! They're betting against you, and they're GOOD at it!

## Stage 4

Not in the one-room demo.

**ParkSign** · only once in a game

- **Odile:** Calder Green has a new sign about what you can't do there. It's taller than the tree.
- **Buck:** There's a sign in the park with SEVENTEEN rules on it! I broke four of them READING it!

## Update 1

Not in the one-room demo.

**Bridge** · right after `Checkpoint`: the checkpoint

- **Odile:** Police have put cones on Merrow Bridge. Drivers can expect delays and questions.
- **Buck:** CONES on the bridge! One road in, one road out, and they've put a man in the MIDDLE of it!

**Cheap** · the day after `UndercutBlock`: a price war

- **Odile:** Prices have fallen across the city for no clear reason. Shoppers are advised to wonder.
- **Buck:** Everything's CHEAP all of a sudden! Nothing's cheap for no REASON!

**QuietDocks** · the day after `SupplySqueeze`: close the tap

- **Odile:** Fewer ships than usual are unloading. The port blames paperwork. The paperwork blames the port.
- **Buck:** NOTHING'S coming in at the docks! The cranes are just standing there! I know the FEELING!

**BreakIn** · the day after `StashRobbery`: rob a stash

- **Odile:** There's been a break-in. The owner says nothing was taken, and has asked the police to leave.
- **Buck:** Somebody got BROKEN into, and they say nothing's missing! So what are they CRYING about?

**SomewhereElse** · Somewhere Else Storage

- **Odile:** Somewhere Else Storage, in Ropewalk. We don't ask what's in the box. We'd rather not know.
- **Buck:** Somewhere Else Storage! Where's your stuff? Somewhere ELSE! That's the whole BUSINESS!

**Halfshaft** · Halfshaft Motors

- **Odile:** Halfshaft Motors. We'll tell you what's wrong with your car. You may want to sit down.
- **Buck:** Halfshaft Motors! No PAPERWORK! They write the price on your HAND!

**MovingOn** · The Moving On Motel

- **Odile:** The Moving On Motel, by the truck stop. Stay as long as you like. Nobody does.
- **Buck:** The Moving On Motel! Clean sheets! Thin WALLS! I know everybody in there now! LOVELY people!

## Update 2

Not in the one-room demo.

**Complaints** · the day after `FileComplaints`: file a complaint · only once in a game

- **Odile:** The Pellmoor Residents' Association has filed its thousandth complaint. It was about the party for the last one.
- **Buck:** A THOUSAND complaints from Pellmoor! Two hundred people live there! That's five each! Who's got the TIME?

**Window** · the day after `SmashFront`: break a window

- **Odile:** A shop window was broken in the night. The glass has been swept up. Nobody has asked about it.
- **Buck:** Somebody put a brick through a shop window! A BRICK! We used to MAKE those here!

**Lawn** · only once in a game

- **Odile:** A Pellmoor lawn has been named lawn of the year. Its owner asks for privacy at this time.
- **Buck:** LAWN of the year! You know what my lawn is? It's a window BOX!

**PellmoorHomes** · Pellmoor Homes

- **Odile:** Pellmoor Homes. A garage that shuts, a street that sleeps, and neighbors who wave.
- **Buck:** Pellmoor Homes! You want neighbors who WAVE? They're not waving! They're taking down your PLATE!

**WishYouWere** · Wish You Were Travel

- **Odile:** Wish You Were Travel, on the Market side. Somewhere warm. Ask us where. Please don't ask us when.
- **Buck:** Wish You Were Travel! I went in! I said, where can I GO? They said, home! And they LOCKED the door!

## Update 3

Not in the one-room demo.

**Hearing** · right after `Announced`: in the paper · only once in a game · read straight, and no ad after it

- **Odile:** A driver was hurt on the county road. Police found a Passenger card. A hearing is in two weeks.
- **Buck:** They found one of those mirror cards in a wreck. There's a hearing in two weeks. I'd go to it.

**Vote** · right after `Voted`: voted · only once in a game

- **Odile:** The state has voted nine to two to ban Passenger. It's a crime from midnight on Sunday.
- **Buck:** NINE to two! Passenger's a crime from midnight on Sunday! If it's on your mirror, take it DOWN!

**Counters** · right after `Listed`: listed · only once in a game

- **Odile:** Passenger is now illegal. Shops were asked to clear their counters. Most were already empty.
- **Buck:** Passenger's BANNED! I went to look! Every counter in town was empty by seven! Where did it all GO?

**GoodBehavior** · Good Behavior Suits

- **Odile:** Good Behavior Suits, on Courthouse Square. Look like you didn't.
- **Buck:** Good Behavior Suits! Court's at nine! They open at EIGHT! They know EXACTLY who they're for!

## Update 4

Not in the one-room demo.

**Raffle** · the day after `TaxTheBlock`: collect street tax

- **Odile:** Every shop in the Arcade has bought a raffle ticket from the Bellwether Club. The prize is another year.
- **Buck:** The whole Arcade's bought RAFFLE tickets from the bingo club! Nobody's won! Nobody's even ASKED!

**Cameras**

- **Odile:** The council will vote on cameras that read license plates. The public gallery was full. Nobody gave a name.
- **Buck:** The council wants cameras that read your PLATES! Let them read my bumper STICKER!

**Bingo** · The Bellwether Social Club

- **Odile:** Bingo at the Bellwether Social Club, every Thursday. You'll be invited to enjoy yourself.
- **Buck:** Bingo at the Bellwether! Every THURSDAY! Don't win! I'm just saying! Nobody WINS!

## Update 5

Not in the one-room demo.

**Hiring** · only once in a game

- **Odile:** Corvale City Police is hiring. Applicants should be observant, and should find the form themselves.
- **Buck:** The police are HIRING! Good eyes, good shoes, and nothing on your record! So that's ME out!

## One day

Not in the one-room demo.

**Shots** · the day after `Shooting`: shots fired · read straight, and no ad after it

- **Odile:** Shots were fired last night. One person is in the hospital. If you saw something, please tell someone.
- **Buck:** Shots were fired last night. I'm not going to shout about this one. Somebody's sitting by a bed.

**Grange** · only once in a game

- **Odile:** The Harrow Valley grange met on Tuesday. The motion carried. Nobody has said what it was.
- **Buck:** Harrow Valley VOTED on something, and they won't say what! It's a barn! What are you hiding in a BARN?

**HarrowFeed** · Harrow Feed & Nearly Everything

- **Odile:** Harrow Feed and Nearly Everything. If we don't have it, we've heard of it.
- **Buck:** Harrow Feed and NEARLY Everything! I asked for the one thing they don't have! They KNEW what it was!
