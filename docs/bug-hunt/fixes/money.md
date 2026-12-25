<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Money, crew and rivals

The rules for cash, the bank, the people you pay and the crew across town. Most of this is for later versions.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**24 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A crash just after joining could put rent off for weeks](#a-crash-just-after-joining-could-put-rent-off-for-weeks)
- [A moved bill could still count as late](#a-moved-bill-could-still-count-as-late)
- [A price one dollar too high lost every sale to the biggest buyer](#a-price-one-dollar-too-high-lost-every-sale-to-the-biggest-buyer)
- [Looking in without selling kept every regular](#looking-in-without-selling-kept-every-regular)
- [The good ending asked for more money than anybody could have](#the-good-ending-asked-for-more-money-than-anybody-could-have)
- [The phone's card forgot the price you agreed on](#the-phones-card-forgot-the-price-you-agreed-on)
- [Visiting once a day stopped the rent](#visiting-once-a-day-stopped-the-rent)
- [You could be evicted while you were away](#you-could-be-evicted-while-you-were-away)
- [A giant deposit could wrap the bank balance below zero](#a-giant-deposit-could-wrap-the-bank-balance-below-zero)
- [A manager who never worked still did the whole job](#a-manager-who-never-worked-still-did-the-whole-job)
- [A raise given and taken back beat giving no raise at all](#a-raise-given-and-taken-back-beat-giving-no-raise-at-all)
- [A wrong table row could have turned street cash clean](#a-wrong-table-row-could-have-turned-street-cash-clean)
- [Cutting a wage to one cent made firing cost five cents](#cutting-a-wage-to-one-cent-made-firing-cost-five-cents)
- [Money spent after an arrest went unnoticed for the rest of the day](#money-spent-after-an-arrest-went-unnoticed-for-the-rest-of-the-day)
- [Padded takings hid spending from the money investigator](#padded-takings-hid-spending-from-the-money-investigator)
- [Paying wages a few cents at a time cost no tax](#paying-wages-a-few-cents-at-a-time-cost-no-tax)
- [Settling one tax letter wiped an earlier finding too](#settling-one-tax-letter-wiped-an-earlier-finding-too)
- [Signing a deal and breaking it cancelled every rival move](#signing-a-deal-and-breaking-it-cancelled-every-rival-move)
- [The money investigator got three sums wrong](#the-money-investigator-got-three-sums-wrong)
- [Two huge piles of cash counted as no cash at all](#two-huge-piles-of-cash-counted-as-no-cash-at-all)
- [Two loopholes let extra street money through the laundromat](#two-loopholes-let-extra-street-money-through-the-laundromat)
- [You could pay to answer a case that had already gone cold](#you-could-pay-to-answer-a-case-that-had-already-gone-cold)
- [A late court bill could take the rent money out of the jar](#a-late-court-bill-could-take-the-rent-money-out-of-the-jar)
- [The crew had one excuse each, and a one-seat van gave lifts](#the-crew-had-one-excuse-each-and-a-one-seat-van-gave-lifts)

## A crash just after joining could put rent off for weeks

If the server crashed just after you joined, before it had noted the day again, your rent could be put off for weeks. Now the day is noted the moment you join.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- FCameBack Joined(… FSec Now, bool bDealers)
  …
- Away.SeenAt = Now;
```

`Joined` runs when a member logs in. It noted the time, in `SeenAt`, but not the in-game day, in `SeenDay`, because nobody gave it the day. After a crash, whoever was on counts as having left, and `SeenDay` is taken as the day they left. So the server had a new time with an old day, and thought you left weeks before you did. The rent, which was moved according to that day, was then pushed along by all those weeks.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ FCameBack Joined(… FSec Now, int Day, bool bDealers)
  …
+ Beat(Away, Now, Day);
```

`Joined` now takes the day, `int Day` (an `int` is a whole number). It hands it to `Beat`, the function that notes "the server is up, and this is the time and the day". The two are always written together, so one can't be older than the other.

The way rent is moved has been rewritten since. How far it moves is now measured on the crew's own game clock. The day you left still has to be right, because it decides which rent was already late then:

```diff
@@ AwayModel.cpp @@
+ bWaited[Index] = Back.LeftDay <= 0 || Economy.Bills[Index].NextDueDay >= Back.LeftDay;
```

`LeftDay` is the day you left. `>=` means "is at least" and `||` means "or". A bill due on that day or later wasn't late yet, so it waits for you. With a day weeks too old, rent you really had left unpaid would look as if it wasn't late.

## A moved bill could still count as late

A bill that was moved because you were away could still be counted as late. Now a bill that wasn't late when you left isn't late when you get back.

*Found 23 December 2026, fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- if (Bill.NextDueDay >= LeftDay)
- Bill.NextDueDay = ReturnDay + …
```

A bill keeps two numbers: the day it is next due, and `DaysLate`, how many nights it has gone unpaid. While you were away the game clock ran and `DaysLate` went up. This code moved the due day and never touched `DaysLate`. So a bill could be due in the future and still be marked late.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ std::vector<bool> bWaited(Economy.Bills.size(), false);
  …
+ bWaited[Index] = … || Economy.Bills[Index].NextDueDay >= Back.LeftDay;
  …
+ if (bWaited[Index])
  …
+ Economy.Bills[Index].DaysLate = 0; // due the day you're back, and not late
```

The function that moves bills is now `BringEconomyBack`. Before anything moves, it writes down which bills weren't late when you left. `std::vector<bool>` is a list of yes-or-no answers, one for each bill. `>=` means "is at least", so a bill due on the day you left or later gets a yes. Once the crew's clock has caught up, every bill with a yes has its late count set back to 0.

A bill that was already late when you left gets a no, and the nights that ran while you were away count against it. The first fix took those nights off again. A later review changed that rule, so that leaving can't be a way to never pay.

## A price one dollar too high lost every sale to the biggest buyer

Asking $12 a gram, one dollar over the best price, could lose the second rent. Lenny, who buys the most, pays at most $11, and he walked away from the door every single time. Now a regular who's asked too much says so and names a price of their own, to take or leave.

*Fixed 24 December 2026.* [Pull request 447](https://github.com/SubparSalad/FeloniousActivity/pull/447), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/2a588f38872d), [2](https://github.com/SubparSalad/FeloniousActivity/commit/0f4076d3a2fd).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- if (!Setup.Rules.bPriceFollowsScore || Usual <= 0 || Order->AskPrice > UsualBudLimit)
- {
-     Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
-     return EOfferResult::WalkedAway;
- }
```

`AskPrice` is what you asked for the bag, and `UsualBudLimit` is the most this person ever pays for ordinary
bud. `||` means "or". So being one cent over their most was enough for `Walk`, which sends them off with
nothing sold. Ask $12 a gram and Lenny, whose most is $11, left at every knock. Nothing on screen made it
clear that one dollar less would have worked every time.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ const double MostAsk = static_cast<double>(std::max(Limit, UsualBudLimit))
+     * (1.0 + static_cast<double>(Setup.Haggle.Rules.NamesPriceUpToShare));
+ if (!(Setup.Haggle.Rules.NamesPriceUpToShare > 0.f) || static_cast<double>(Order->AskPrice) > MostAsk)
+ {
+     Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
+     return EOfferResult::WalkedAway;
+ }
+ bAskedTooMuch = true;
```

`MostAsk` is how far you can go before they give up on you. `NamesPriceUpToShare` comes from
`DT_HaggleRules`, and at 1 it means double their most. Under that line the code carries on to the part that
makes a final offer. The offer is nine tenths of their usual price (`NamedPriceShare`), so asking high is
never the clever thing to do. The review also found that a bag weighed short kept its full price in that final
offer, so it now comes off by weight.

## Looking in without selling kept every regular

Looking in for a moment every few days, without selling anything, kept every regular customer, because the three days they wait started over each time. Now looking in doesn't start them over.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- const FSec Unserved = Absence.Away - (bDealers ? Absence.Business : 0);
```

Regular customers wait three days without being served, then start going to rivals. This line worked out how long they had gone unserved from the absence that just ended, and nothing earlier. Six absences of two days each were six short waits, none long enough to lose anybody.

**What fixed it**

```diff
@@ AwayModel.h @@
+ FSec Unserved = 0; …
@@ AwayModel.cpp @@
+ const FSec Waited = std::clamp<FSec>(Away.Unserved, 0, Most);
+ const FSec WaitedOn = … (bServed ? Absence.Vacation : Absence.Away), Most);
+ double Kept = Remaining(Rules, WaitedOn) / Remaining(Rules, Waited); …
+ Away.Unserved = WaitedOn;
  …
+ void ServedRegulars(FAway& Away)
+ Away.Unserved = 0;
```

`Unserved` is now kept with the crew and saved, so it grows from one absence to the next, even a very short one. `Waited` is what it was, and `WaitedOn` adds this absence. `Remaining` says how many of every 100 regulars are still yours after a wait that long, so dividing one by the other gives the share who stay this time.

If dealers you left behind served the regulars (`bServed`), only vacation time is added, and the count starts again from when your businesses shut. It also goes back to 0 when you sell to a regular, which is what `ServedRegulars` is for. Logging in alone doesn't touch it.

## The good ending asked for more money than anybody could have

In the full demo, which can't be played yet, moving out for good asked for $300 left in the jar after the last rent. Nobody could have managed it. A careful player with every upgrade is left with about $186, and $289 was the most in 500 tries. The test that was meant to catch this stopped just before day 14's rent was taken, so it counted $160 the player no longer had. The test now pays that rent, and moving out takes $140.

*Fixed 24 December 2026.* [Pull request 357](https://github.com/SubparSalad/FeloniousActivity/pull/357), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9ae7e7daaa37).

**What was broken**

```diff
@@ DemoPlaythroughTests.cpp @@
! 			for (Now = WakeUpHour * MinutesPerHour; EconomySim::DayOf(Now) <= Days && !Economy.bEvicted; Now += StepMinutes)
```

This loop plays the two weeks, ten game minutes at a time, and goes on while the day is 14 or less. The game takes
the rent at midnight, as a day ends. The midnight that ends day 14 is already the first minute of day 15, so the
loop stopped one step before it. Every simulated player kept the last rent, and nothing in the test counted how
many rents were paid, so it said "both rents are paid" when only one was. The good ending's $300 was chosen from
those numbers.

**What fixed it**

```diff
@@ DemoPlaythroughTests.cpp @@
+ 			if (!Economy.bEvicted)
+ 			{
+ 				Now = EconomySim::StartOfDay(Days + 1);
+ 				LetTimePass();
+ 			}
```

After the loop, the test now moves the clock to that midnight and lets the game take the rent. `!` means "not", so
this is skipped for a player who has already lost the room.

```diff
@@ DemoPlaythroughTests.cpp @@
+ 				Result.RentsPaid += Event.Type == EconomySim::EEventType::BillPaid ? 1 : 0; // rent is the only bill in Selling()
```

The game reports each paid bill as an event, and this line counts them. `A ? 1 : 0` reads "1 if A is true,
otherwise 0". The test can now ask whether both rents were really paid, and not only whether nobody was thrown out.
The new sum is $300 less the $160 that was never taken: as hard to reach as it was meant to be. In the test's 50
runs, every careful player with the upgrades gets there and no plain player does.

## The phone's card forgot the price you agreed on

In Unreal's phone log, an order you said yes to that ended with no sale, because you sent them away or they gave up knocking, showed today's price on its card instead of the price you agreed. Change your price in between and the old card showed the new number. Each event about an order now says what you agreed (`FEvent::Asked`), and the phone writes that on the card. An order you never said yes to still shows what the bag costs when it ends.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b7d115377a32).

**What was broken**

```diff
@@ PhoneLog.cpp @@
! End(Card, How, bTheirPrice ? Event.Amount : AskingPrice(Card, Setup, PricePerGram));
```

This line writes the ending on an order's card. `a ? b : c` means "if `a`, then `b`, otherwise `c`". With a sale or a walk-out the card took the event's amount. With any other ending it took `AskingPrice`, which works the price out from your price per gram right now. The price you had said yes to was never looked at, so changing your price also changed what old cards said.

**What fixed it**

```diff
@@ PhoneLog.cpp @@
+ const FCents Asked = Event.Asked > 0 ? Event.Asked : AskingPrice(Card, Setup, PricePerGram);
+ End(Card, How, bTheirPrice ? Event.Amount : Asked);
@@ RegularsModel.cpp @@
+ Event.Asked = Order->AskPrice;
```

`Event.Asked` is the price the selling model kept when you said yes, sent along with the event. It is 0 when you never did, and only then does the phone work today's price out. The event for somebody who got too sick to come is built by hand in another file, so it needed the price put in too. The test's own player expected today's price as well, which is why no test had noticed.

## Visiting once a day stopped the rent

Dropping in once a day stopped your rent from ever coming due, because less than a full day away counted as no days of rent. Now rent keeps coming while you make short visits.

*Found 23 December 2026, fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.cpp @@
- Back.BillDays = static_cast<int>(Absence.Business / SecondsPerDay);
  …
- Bill.NextDueDay = ReturnDay + std::max(… - LeftDay - BillDays, 0);
```

`BillDays` was how many days of rent ran while you were gone, and a function called `PushBills` moved your rent later for the rest. Dividing whole numbers throws away the remainder, so 23 hours divided by a day is 0. Each daily visit then moved the rent along as if no time had passed, so its due day never arrived.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ const std::int64_t Behind = ServerMinute - Economy.Minute;
  …
+ const int Days = … Behind / EconomySim::MinutesPerDay, MaxDay)) : 0;
+ Economy.Minute += Days * EconomySim::MinutesPerDay;
  …
+ Bill.NextDueDay = … Bill.NextDueDay) + Days, MaxDay));
  …
+ if (Economy.Minute < ServerMinute)
  …
+ EconomySim::AdvanceTo(Economy, …, ServerMinute, OutEvents);
```

`PushBills` is gone. When you join, `BringEconomyBack` compares the crew's game clock with the server's, and `Behind` is the minutes between them. The whole days in it are skipped, and every bill's due day moves by the same number, so those days cost nothing. This division throws away the remainder too, but now the rest of the day isn't lost: `AdvanceTo` plays the crew's world through it, midnight and all. The hours your crew's world ran while you were gone are never taken back, so the due day gets nearer even if you drop in every day.

## You could be evicted while you were away

If rent came due while you were away and your money jar was empty, you could be thrown out without being there to do anything about it. Now the only rent that can get you thrown out while you're away is rent that was already overdue when you left.

*Found 23 December 2026, fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/93aa05ce0911), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b8c18cdaf803).

**What was broken**

```diff
@@ AwayModel.h @@
! int TakeBusinessHours(FAway& Away, const FRules& Rules, FSec Now);
```

This says how many hours of your businesses and bills the server should run while you're gone. The server ran them with the same rules as when you're there, eviction included. Rent comes out of the jar, and money in the bank or hidden away doesn't pay it by itself. With nobody there to fill the jar, the rent stayed unpaid until you lost the home.

**What fixed it**

```diff
@@ AwayModel.cpp @@
+ EconomySim::FSetup SetupForAwayHours(const EconomySim::FSetup& Setup)
+ EconomySim::FSetup Out = Setup;
+ Out.Rules.EvictionDaysLate = std::numeric_limits<int>::max(); …
+ return Out;
```

This function makes a copy of the game's setup, the bundle of rules and numbers the money code reads. In the copy only, the number of days late that gets you evicted is the biggest number an `int` (a whole number) can hold, so it is never reached. `const … &` means the original can be read but not changed.

A later review found that this went too far. Somebody with an empty jar who only looked in now and then might never pay, and never lose the home. So rent that was already overdue when you left gets no shelter:

```diff
@@ AwayModel.cpp @@
+ bool OwedOnLeaving(const EconomySim::FEconomy& Economy, int LeftDay)
  …
+ [LeftDay](…) { return Bill.NextDueDay < LeftDay; });
  …
+ const bool bSheltered = Back.bWasAway && !OwedOnLeaving(Economy, Back.LeftDay);
  …
+ EconomySim::AdvanceTo(Economy, bSheltered ? SetupForAwayHours(Setup) : Setup, …
```

`OwedOnLeaving` answers yes or no: was any bill due before the day the crew left? The server is to ask it before each batch of away hours, and use the ordinary rules, eviction and all, while the answer is yes. The last two lines are what happens when you join. `!` means "not", and `a ? b : c` means "if a, use b, otherwise c". So the gentle copy is only for a crew that was away and owed nothing.

## A giant deposit could wrap the bank balance below zero

The bank's rules took a deposit or a cash payment of any size. A deposit so large that the total couldn't be counted made the balance wrap around, and a smaller amount that was still more than a save holds made a game that wouldn't load again. Now the bank, and each list it adds up, holds at most a million billion dollars, and a deposit or payment that would go past that is refused before anything changes. Money that comes back from court stops there too, and the rest comes back as cash. No honest game comes near it. This is the bank of the front businesses, which isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/4c7f1200bc26), [2](https://github.com/SubparSalad/FeloniousActivity/commit/de09166a7e30).

**What was broken**

```diff
@@ LaunderingModel.cpp @@
  EResult DepositCash(…)

-     if (Amount <= 0)

!     Money.Bank += Amount;
```

This is the part of the bank that takes a cash deposit. It turned away zero and amounts below zero, and no other amount. `+=` adds the amount to what is already there, and the computer only has so much room for one number. A total too big for that room can wrap around to far below zero. A total that still fit, but was more than a save accepts, was kept and then refused the next time the game was loaded.

**What fixed it**

```diff
@@ LaunderingModel.h @@
+ inline constexpr FCents MostOnTheBooks = 1000 * MostInAWeek;

@@ LaunderingModel.cpp @@
+ if (Amount <= 0 || Money.Bank > MostOnTheBooks - Amount || …)
  {
      return EResult::BadAmount;
  }
```

`MostOnTheBooks` is the new ceiling, a million billion dollars. The check takes the amount away from the ceiling and compares that with the balance, because adding first is the very thing that breaks. `||` means "or", so any one of these reasons turns the amount away before anything changes. Cash payments, money drawn out of the bank and what a business pays in each week are held to the same ceiling, and a second change the same day did that for money coming back from court.

## A manager who never worked still did the whole job

A manager stops most of the stealing, keeps work moving while you're away and hires people who never meet you. All of that came from holding the job, not from doing it: a manager given no work days was paid nothing and still did all three. Now a manager manages only on the days they work, for a day from the hour each shift begins, and a shift they're in the middle of can't be called off. This is the crew of Update 2, which isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f5e9ab28cf82).

**What was broken**

```diff
@@ CrewModel.cpp @@
-     SkimChance *= HasManager(Crew) && … ? Rules.ManagerSkimShare : 1.f;

-     if (Met == 0 && !HasManager(Crew))
```

The first line makes stealing less likely when there is a manager (`*=` multiplies the chance, `&&` means "and", and `? :` picks one of two numbers). The second turns down a hire that no player met, unless there is a manager (`!` means "not"). Both asked `HasManager`, which means "does somebody hold the job?", and the speed of work while you're away asked the same thing another way. None of them asked whether that person works, though a manager with no work days is paid nothing.

**What fixed it**

```diff
@@ CrewModel.cpp @@
+ return Start >= Worker.AvailableFrom && (Worker.WorkDays >> … & 1) != 0;

+ if (Met == 0 && !ManagerAtWork(Crew, Data))

+ if (bAtWork && !bGoesOn && Found->Role == ERole::Manager)
+ {
+     return EResult::NotNow;
+ }
```

`Start` is the last time the manager's shift hour came round. The first line asks whether that shift counts: it has to fall on a work day, after their hours were last set (`return` hands the answer back, and `>>` and `& 1` pick that weekday out of `WorkDays`). All three perks now ask whether the manager is at work in this sense. In the last lines, `bAtWork` means a shift is under way right now, and `bGoesOn` that the change would keep it. Those lines refuse a change of hours or days that would call off a manager's shift. A shift that's called off is never paid, and the others would already have had the good of the manager.

## A raise given and taken back beat giving no raise at all

Someone who asks for a raise minds being ignored, a little more every week. Giving the raise and cutting the wage back a minute later made them glad once, cost no wages, and wiped the slate: their next ask counted as a first one, which costs nothing. Done every time they asked, it left them fonder of you after half a year than saying nothing would have. Now the cut that takes someone from what they're worth to under it costs two weeks of being ignored at once, so a raise given and taken back is no better than no raise at all. One narrow way round is left: teach them so much between the ask and the raise that they're still underpaid after it, and taking it back skips that charge. This is the crew of Update 2, which isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f5e9ab28cf82).

**What was broken**

```diff
@@ CrewModel.cpp @@
!     if (Worker.Asking > 0)
      {
          ChangeLoyalty(Crew, Data, Worker, ELoyalty::Underpaid);
      }

  if (Found->Asking > 0 && PerShift >= Found->Asking)
  {
!     Found->Asking = 0;
      ChangeLoyalty(Crew, Data, *Found, ELoyalty::RaiseGiven);
```

`Asking` holds the new wage somebody has asked for, and 0 means they aren't asking. On payday, only a person who was already asking minds being underpaid, so the first ask costs nothing. Giving the raise set `Asking` back to 0, and cutting the wage right after cost only about what the raise had earned. The next payday was a first ask all over again.

**What fixed it**

```diff
@@ CrewModel.cpp @@
+ else if (bCut && Found->Asking == 0 && PaidUnderWorth(Data, *Found))
+ {
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+     ChangeLoyalty(Crew, Data, *Found, ELoyalty::Underpaid);
+ }
```

`else if` means "otherwise, if", `&&` means "and", and `bCut` is true when the new wage is lower. In this change, a cut that leaves somebody who wasn't asking paid under what they're worth costs two weeks of being ignored on the spot, one for this week and one for the free first ask to come. `PaidUnderWorth` is the payday's own test, moved into a function so both places use it. A later change in the same pull request limited this to the cut that takes them under, so a wage lowered in steps pays it once.

## A wrong table row could have turned street cash clean

A place remembers whether it was bought with street money by the way it was bought, and one bought with street money sells for street money ([buying never washes money](../../world/README.md)). If a table row had let a paper purchase take either kind of money, you could have paid cash from the jar and got clean money back at the sale. No place in today's tables is like that, and the table check let such a row through. Now it refuses one: buying with papers has to ask for clean money and buying for cash for street money.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4c7f1200bc26).

**What was broken**

```diff
@@ PropertyModel.cpp @@
! Place->bStreetMoney = Out.Money == EMoney::Dirty;

@@ PropertyModel.h @@
! Route(Row.Buy, Where);
! Route(Row.BuyCash, Where);
```

When you buy a place, the game notes whether it was street money, and a later sale pays you back the same way. It goes by the kind of money the tables ask for, not by where your cash really came from. `==` asks whether two things are the same, and a row that said "either" is not "dirty", so the place was noted as clean even if you paid from the jar. `Route` is the table check for each way of getting a place. It looked at things like the price, and never at which kind of money the way takes.

**What fixed it**

```diff
@@ PropertyModel.h @@
+ Require(!Row.Buy.bActive || Row.Buy.Money == EMoney::Clean, …
+ Require(!Row.BuyCash.bActive || Row.BuyCash.Money == EMoney::Dirty, …
```

`Require` reports a mistake in the tables when what is in its first part isn't true. The first line reads "paper buying is switched off for this place, or it asks for clean money", with `!` meaning "not" and `||` meaning "or". The second does the same for cash and street money. The automated tests spoil a row on purpose to make sure the check speaks up.

## Cutting a wage to one cent made firing cost five cents

Letting someone on your crew go with a full week's pay, and nothing still owed, means they don't leave angry. That week was counted at whatever their wage was that minute, so cutting the wage to one cent first made five cents enough. Now the week is counted at their wage or at the wage they would ask for, whichever is more. This is the crew of Update 2, which isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f5e9ab28cf82).

**What was broken**

```diff
@@ CrewModel.cpp @@
- const bool bSoftened = Severance >= Found->Wage * …TiredAfterShifts;
```

Severance is the money you hand somebody when you let them go. `bSoftened` notes, yes or no, whether it was enough to keep them from leaving angry, and enough meant five shifts at `Found->Wage`, their wage at that moment. Nothing stopped you from cutting that wage to one cent first. Five cents then passed the test.

**What fixed it**

```diff
@@ CrewModel.cpp @@
+ const FCents Worth = AskedWage(Data, Worker);
+ return (Worker.Wage > Worth ? Worker.Wage : Worth) * …TiredAfterShifts;

+ const bool bSoftened = Severance >= FullSeverance(Data, *Found);
```

A new function, `FullSeverance`, works out a week's pay. `AskedWage` is what they'd ask at their skill today, and `A ? B : C` picks B when A is true and C when it isn't, here the bigger of that wage and the one they have now. So however far you cut the wage on the way out, a week never costs less than five shifts at what they'd ask. Somebody paid more than that has their week counted at the higher wage, though cutting it back to what they'd ask still lowers the week.

## Money spent after an arrest went unnoticed for the rest of the day

After an arrest, the money investigator ignored everything you spent for the rest of that day. Spending flags about money from before the arrest, even money you had already settled, could also turn up again in the next case. Now only what was spent before the investigator hears of the arrest is set aside. The investigator is switched off until a later stage.

*Fixed 23 December 2026.* [Pull request 252](https://github.com/SubparSalad/FeloniousActivity/pull/252), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6d7f81edf72c).

**What was broken**

```diff
@@ InvestigatorModel.cpp @@
  if (Case.CaseNumber != File.CaseNumber)
  {
    …
-   File.UsedThroughDay = Today;
-   File.SettledMinute = 0;
```

This runs when the investigator sees that the case has a new number, which is how they learn of an arrest. `UsedThroughDay` means that days up to this one are dealt with and aren't counted again, so setting it to `Today` wrote off the whole day, including hours that hadn't happened yet. `SettledMinute` remembers that some money is already dealt with while the Cover meter, the game's tally of unexplained spending, still shows it. Setting it to 0 forgot that, so old money could be flagged again.

**What fixed it**

```diff
@@ InvestigatorModel.cpp @@
+ if (File.TrailCount > 0 && File.Trail[File.TrailCount - 1].Day == Today)
+ {
+   File.Trail[File.TrailCount - 1].Shown = 0;
+   File.Trail[File.TrailCount - 1].Pay = 0;
+ }
+ File.UsedThroughDay = Today - 1;
+ // The Cover meter still shows that money for a month, and it mustn't come back.
+ File.SettledMinute = std::max<std::int64_t>(File.Minute, 1);
```

The trail is the investigator's list of days, and `TrailCount - 1` is its last line, because counting starts at 0. If that line is today's, what is on it so far is wiped, and today stays open for anything spent later. The arrest is now remembered in `SettledMinute`, so for a month, while nothing new worth a case shows, flags about the old money are taken back out of the case file. An automated test arrests the player, buys three cars the same day and checks that the money counts.

## Padded takings hid spending from the money investigator

Takings a front business declared that it could never have earned still counted as honest pay, so padding the books also hid spending from the money investigator. Only takings the business could have earned count now. The investigator is switched off until a later stage.

*Fixed 23 December 2026.* [Pull request 252](https://github.com/SubparSalad/FeloniousActivity/pull/252), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6d7f81edf72c).

**What was broken**

```diff
@@ InvestigatorModel.cpp @@
  ReadNew(Money.Salary, File.PayRead, …
  {
    …
!   Line.Pay = AddUp(Line.Pay, Entry.Amount);
  });
```

The investigator keeps a line for each day, with the money you were seen to spend or bank, and the honest pay that explains it. This adds what your front businesses paid you to the pay side. A front's books can declare sales it never made, if you put extra cash through the till, and that was paid out to you too. Nothing here asked whether the business could have earned that much, so the padding explained your spending like real pay.

**What fixed it**

```diff
@@ InvestigatorModel.cpp @@
+ for (const LaunderingSim::FFront& Front : Money.Fronts)
  …
+ const FCents Over = std::max<FCents>(0, Books.Reported - Books.Believable);
+ const FCents Kept = Percent(Over, std::max(0.f, 100.f - MoneySetup.Laws.IncomeTaxPercent), false);
  …
+ Line.Pay = std::max<FCents>(0, Line.Pay - Kept);
```

`for` goes through your fronts one at a time and reads each one's last week of books. `Reported` is what the books declared and `Believable` is the most the business could have taken, so `Over` is the padding. `Kept` is what is left of it after income tax, and that now comes off the day's honest pay. `std::max` with a 0 stops a number going below nothing. An automated test puts far more cash through a laundromat than it could earn, buys cars, and checks that a letter still comes.

## Paying wages a few cents at a time cost no tax

Wages paid through a front cost 8% tax on top, worked out on each payment and rounded to the nearest cent. On a payment of six cents that rounds to nothing, so a week's wages paid six cents at a time cost no tax at all. Now the tax on each payment is rounded up, and paying in pieces never costs less than paying at once. This is the crew of Update 2, which isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f5e9ab28cf82).

**What was broken**

```diff
@@ CrewModel.cpp @@
  if (How == EPay::Payroll)
  {
-     OutTax = static_cast<FCents>(std::llround(static_cast<double>(OutPaid) * …
  }
```

This works out the tax on one payment, and `std::llround` rounds it to the nearest whole cent. 8% of six cents is under half a cent, which rounds down to nothing. Every payment was rounded on its own, so paying in tiny pieces repeated that over and over until a whole week's wages carried no tax.

**What fixed it**

```diff
@@ CrewModel.cpp @@
+ const FCents Rate = …PayrollTaxPercent)) * 10000.0));
+ OutTax = OutPaid / 10000 * Rate + (OutPaid % 10000 * Rate + 9999) / 10000;
```

`Rate` is the tax in ten-thousandths, 800 for 8%, so the sum needs whole numbers only. Dividing whole numbers throws away the remainder, so adding 9999 before dividing by 10000 rounds any leftover up to a whole cent. `%` gives what is left after a division, and it is used here to split a huge payment so that no step grows too big. Six cents now carries one cent of tax.

## Settling one tax letter wiped an earlier finding too

Settling a later tax letter also removed an earlier net worth analysis the investigator had already filed, so a player could clear a finding by paying for the next letter. Settling now takes only the money meter's spending flags, never a filed analysis. The investigator is switched off until a later stage.

*Fixed 23 December 2026.* [Pull request 252](https://github.com/SubparSalad/FeloniousActivity/pull/252), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6d7f81edf72c).

**What was broken**

```diff
@@ InvestigatorModel.cpp @@
- bool IsLifestyle(CaseSim::EEvidence Kind)
  …
- return Kind == CaseSim::EEvidence::NetWorthGap || Kind == CaseSim::EEvidence::NetWorthAnalysis;
  …
- WithdrawLifestyle(Case, [Sent, bNothingNew](…
```

The case file is the police's pile of evidence against you. A `NetWorthGap` in it is a flag that you spend more than you can explain. A `NetWorthAnalysis` is the investigator's written finding, filed when a letter went unanswered. `IsLifestyle` said yes to both kinds (`||` means "or"). So settling withdrew both kinds, for everything already in the file when the new letter went out, and an earlier finding was always in there by then.

**What fixed it**

```diff
@@ InvestigatorModel.cpp @@
+ if (Item.Kind == CaseSim::EEvidence::NetWorthGap && !Item.bWithCourt && … && Which(Item))
  …
    CaseSim::WithdrawItem(Case, Item.Id);
```

The rule now names one kind only. A piece of evidence is taken out when it is a spending flag (`&&` means "and"), isn't with a court yet (`!` means "not"), belongs to this case and passes the test that was handed in, `Which`. A finding that was already filed stays, since nobody paid for that money. An automated test leaves one letter unanswered, settles a later, smaller one, and checks that the first finding is still there.

## Signing a deal and breaking it cancelled every rival move

A rival crew shows a sign the day before each move. Signing the "keep to your side" deal called that move off for good, and nothing stopped you from breaking the deal a minute later and signing again at the next sign. In twelve weeks of that, none of their moves landed, and it cost no money. Now a deal only puts the move aside: keep the deal for its whole term and it's forgotten, break it and the move is on again, at its hour or at once, and once that hour has come they won't sign anything new until it has landed. These are the rivals of stage 3, which aren't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f5e9ab28cf82).

**What was broken**

```diff
@@ RivalModel.cpp @@
  EResult SignDeal(…)

-     Rivals.Pending = FPending(); // whatever they had planned for tomorrow is off
```

A rival crew's next move waits in a slot called `Pending`, and `FPending()` is an empty one. So signing a deal threw the planned move away for good. Breaking the deal a minute later brought nothing back, because nothing was left to bring. The code assumed that whoever signs a deal means to keep it.

**What fixed it**

```diff
@@ RivalModel.cpp @@
+ const bool bPending = … != EMove::Count && !Rivals.Deal.bOn; …

+ if (How != EEvent::DealBroken || bByThem)
+ {
+     Rivals.Pending = FPending();
+ }

+ if (… != EMove::Count && Rivals.Pending.At <= Rivals.Minute)
+ {
+     return EResult::NotNow;
+ }
```

Signing now leaves the move in `Pending`. `EMove::Count` stands for "no move", so `bPending` now means a move is waiting and no deal is holding it back (`!=` means "is not", `!` means "not", `&&` means "and" and `||` means "or"). When a deal ends, the move is forgotten unless you were the one who broke it. And once a waiting move's hour has come, signing answers `NotNow` until it has landed. A later change in the same pull request also forgets the move when a deal that renews itself has been kept for a whole term.

## The money investigator got three sums wrong

The money investigator got three sums wrong. Paying a settlement or an accountant from old savings still excused new unexplained money, any stay in a cell gave a waiting letter its full answer time all over again, and one shop's padded books could cancel another shop's honest pay. All three are fixed. The investigator is switched off until a later stage.

*Fixed 23 December 2026.* [Pull request 252](https://github.com/SubparSalad/FeloniousActivity/pull/252), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/03938bb1822b).

**What was broken**

```diff
@@ InvestigatorModel.cpp @@
! const FCents Covered = std::min(Paid, std::max<FCents>(0, Shown - Pay));
  …
- const int Days = File.Stage == EStage::Asking ? Data.Rules.AnswerDays : 0;
- const std::int64_t Back = LaunderingSim::StartOfDay(HomeDay) + … Days …
- File.DueMinute = std::max(File.DueMinute, Back);
  …
- const FCents Kept = Percent(Over, std::max(0.f, 100.f - MoneySetup.Laws.IncomeTaxPercent), false);
```

The first line decides how much new money to excuse because it went on the settlement or the accountant, at most the price, `Paid`. It never asked where the payment came from, so paying from old savings excused new money too. The next three run after a stay in a cell, and moved a waiting letter's date to a full answer time after you got home, however short the stay. The last is the padding taken off a day's pay. That pay is all your shops added together, so taking off more than the padded shop had paid in ate into the others.

**What fixed it**

```diff
@@ InvestigatorModel.cpp @@
+ Paid = std::min(Paid, std::max<FCents>(0, Deposited - Money.Bank));
  …
+ const int Held = std::max(0, HomeDay - LaunderingSim::DayOf(File.Minute));
+ File.DueMinute += static_cast<std::int64_t>(Held) * MinutesPerDay;
  …
+ const FCents Earned = std::max<FCents>(0, Books.Profit - Books.Tax - Books.PaidToSeller);
+ const FCents Kept = std::min(Earned, Percent(Over, …
```

`Deposited` adds up the recent cash deposits made since the letter, and `Money.Bank` is what is left after paying. So only the part of the price that old savings couldn't cover is excused. `Held` counts the days away, and `+=` adds them to the date the letter already had. `Earned` is what that one shop really paid you, and `std::min` picks the smaller number, so a shop can't cancel more than its own pay. Nothing calls the part for a stay in a cell yet, which waits for stage 3.

## Two huge piles of cash counted as no cash at all

A search adds up the cash it finds in the car, the bag and your pockets. With more in two places than the counter can hold together, the sum wrapped around to less than nothing, so the search found no cash at all. Now the sum stops at a ceiling far past any player's money. These are the traffic stops of stage 3, which aren't in the game yet.

*Fixed 23 December 2026.* [Pull request 239](https://github.com/SubparSalad/FeloniousActivity/pull/239), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4c7f1200bc26).

**What was broken**

```diff
@@ RoadModel.cpp @@
  if (Held.Cash > 0)
  {
      CashIn |= PlaceBit;
-     Cash += Held.Cash;
  }

! if (FoundIn != 0 || Cash > Data.Rules.CashQuestion)
```

This is how a search counts money. `+=` adds what is in one hiding place to a running total called `Cash`, and that total only has so much room. Two enormous piles together ran past the end of it. C++ makes no promise about what comes out then, and here it was a negative number. The last line keeps the money only when something else turned up, or when the cash alone is big enough to raise questions. A negative total is never big enough, so with nothing else to find, the search came up empty.

**What fixed it**

```diff
@@ RoadModel.cpp @@
+ inline constexpr FCents MostCash = 100'000'000'000'000'000; …

+ Cash = std::min(MostCash, Cash + std::min(MostCash, Held.Cash));
```

`MostCash` is a ceiling far above anything a player could own. `std::min` picks the smaller of two numbers, so each pile is cut down to the ceiling, added, and the total cut down again. With both numbers held that low, their sum always fits. An automated test puts the biggest amount the counter can hold in the bag and again in the trunk, and checks that the cash is still found.

## Two loopholes let extra street money through the laundromat

In the laundromat of stage 3, which isn't in the game yet, you could buy a second one on installments, and a week's page that added up when you wrote it still passed after more cash went through the till. The investigator could also turn up while you were locked up and couldn't answer. Now only one can be bought that way, a page that added up is trusted only while the till holds exactly what you wrote, and the investigator waits until you're home.

*Fixed 23 December 2026.* [Pull request 195](https://github.com/SubparSalad/FeloniousActivity/pull/195), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/76593b03fba9).

**What was broken**

```diff
@@ LaunderingModel.cpp @@
      return EResult::NoSuchFront;
  }
! const FFrontType& Row = Setup.FrontTypes[static_cast<size_t>(Type)];
! const FCents Now = bOnTerms && … ? Row.DownPayment : Row.Price;
```

This is the purchase of a business, where `Now` is what you pay today. It checked that such a business exists and, further down, that the bank can pay, but never whether you already had one. On installments you pay only a small amount now, so each extra laundromat cost one down payment and gave your cash more room on the books.

```diff
@@ FrontModel.cpp @@
-     if (Shop.bPageWritten && Shop.bPageFits)
      {
!         Size = 0.f; // it was fine when you wrote it, …
```

`bPageFits` is a note made while you wrote the week's page, saying it added up then. When the week closed, that old note still let the page through, without looking at what had gone into the till since.

```diff
@@ FrontModel.cpp @@
-     if (Shop.Visit.Step == EVisitStep::Planned && Day >= Shop.Visit.LetterDay)
```

The investigator announces a visit by letter. This asked only whether the day for the letter had come, never where you were.

**What fixed it**

```diff
@@ LaunderingModel.cpp @@
+ if (bOnTerms && std::any_of(Money.Fronts.begin(), Money.Fronts.end(), …
+ {
+     return EResult::AlreadyOwned;
+ }
```

`std::any_of` goes through a list and says whether any item passes a test, here whether you own this kind of business already. `&&` means "and", so this check stops a purchase only when it's on installments and you own one already. `return` leaves before any money moves. Paying the whole price still works.

```diff
@@ FrontModel.cpp @@
+ if (… && Here.Books->LastWeek.CashThroughTill == Shop.WrittenIn)
```

`CashThroughTill` is all the cash put through the till that week, and `WrittenIn` is what your page put there. When the week closes, the old note now counts only if the two are the same, and the seller's comment on the page goes by the till too.

```diff
@@ FrontModel.cpp @@
+ if (… && Day >= Shop.Visit.LetterDay && Day >= Fronts.AwayUntilDay)
```

`AwayUntilDay` is the day you get out, which the arrest code now passes on, and no letter goes out before it. A visit that was announced for a day you'll miss is put off, and one already under way goes on. The same change also makes a damaged save, where the shop's clock and the bank's disagree, go by the bank's.

## You could pay to answer a case that had already gone cold

The accountant and the tax settlement took money even when the case had already gone cold, so a player could pay for nothing. Both now need the case to be open. The investigator is switched off until a later stage.

*Fixed 23 December 2026.* [Pull request 252](https://github.com/SubparSalad/FeloniousActivity/pull/252), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6d7f81edf72c).

**What was broken**

```diff
@@ InvestigatorModel.cpp @@
- EAnswer HireAccountant(FFile& File, const FData& Data, LaunderingSim::FMoney& Money, …
  …
- if (File.Stage != EStage::Asking)
  …
- if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber)
```

These lines belong to the two ways of paying to answer the investigator's letter, an accountant and a settlement. `Stage` says how far the inquiry has got, and `Asking` means a letter is out (`!=` means "is not"). The investigator only closes the inquiry on a cold case at their next look, so until then the stage still said `Asking`. The accountant's code was never even handed the case. The settlement checked which case it was, but not whether that case was still open.

**What fixed it**

```diff
@@ InvestigatorModel.cpp @@
+ EAnswer HireAccountant(FFile& File, const FData& Data, const CaseSim::FCase& Case, …
  …
+ if (File.Stage != EStage::Asking || Case.CaseNumber != File.CaseNumber || Case.State != CaseSim::ECaseState::Open)
  {
    return EAnswer::NothingAsked;
```

The accountant's code is now given the case, so it can ask. `||` means "or", so any one of these three is enough to leave with "nothing asked", before any money moves. A case that has gone cold is not `Open`. An automated test lets a case go cold, tries to settle, and checks that the bank keeps every cent.

## A late court bill could take the rent money out of the jar

The court is meant to leave you your last $260, so that collecting a late bill doesn't cost you the rent. But it counted your bank money when working that out, then took the payment from your jar first, so the rent money could go while the bank stayed full. Now a collected payment comes from the bank first, then the stash, and from the jar last. This is what happens after an arrest, from stage 2, which isn't in the game yet.

*Fixed 22 December 2026.* [Pull request 170](https://github.com/SubparSalad/FeloniousActivity/pull/170), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3647630558f0).

**What was broken**

```diff
@@ CustodyModel.cpp @@
! const FCents Spare = Cash > Data.Rules.BrokeBelow ? Cash - … : 0;

@@ CaughtKeeps.cpp @@
! const FCents FromJar = std::clamp<FCents>(Has.Economy->Cash, 0, Amount);

-     PayFrom(Has, Now - std::max<FCents>(Purse, 0), OutSignals);
```

`Spare` is what the court may take, everything above $260 (`A ? B : C` picks B when A is true and C when it isn't). `Cash` there is all your money added together, bank included, so the bank counted toward the $260. The taking happened somewhere else, in `PayFrom`, which dips into the jar first, and the rent comes out of the jar. `std::clamp` holds a number between two limits, so `FromJar` is what the jar has, but no more than the amount. With plenty in the bank and little in the jar, a late payment came out of the rent.

**What fixed it**

```diff
@@ CustodyModel.cpp @@
+ Custody.Collected += Taken;

@@ CaughtKeeps.cpp @@
+ const FCents FromBank = std::min(InBank(Has), Collected);
+ const FCents FromStash = std::min(InStash(Has), Collected - FromBank);
+ Hand(Has, Collected - FromBank - FromStash, FromStash, FromBank, OutSignals);
```

The court code now writes down what it collected, in `Collected`, so the paying code can tell it apart from money you hand over yourself. For that money, `std::min` picks the smaller of what the bank holds and what was collected, so the bank goes first. The stash covers what it can of the rest, and only what is still missing comes out of the jar. An automated test tries several mixes of jar, stash and bank.

## The crew had one excuse each, and a one-seat van gave lifts

The crew of Update 2, which isn't in the game yet, had one text each for missing a shift, so somebody who is often out would have sent the same words over and over. One of them, as manager, also joked about giving lifts in a van with only one seat. Now most of the crew have two texts for a missed shift, and Lenny, who misses the most, has four. The van also has a spare seat now.

*Fixed 22 December 2026.* [Pull request 177](https://github.com/SubparSalad/FeloniousActivity/pull/177), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9d824954c671).

**What was broken**

```diff
@@ crew_story.py @@
! needed = {name: 1 for name in SITUATIONS if …}

@@ DT_CrewLines.csv @@
- OddJobs_GoodShift_Manager_01,…The van's only got the one seat.,Update2,
```

This script makes sure everybody on the crew has words for the situations they can be in, and `name: 1` starts each situation off at one line. That works for things that happen now and then. Somebody like Lenny misses about twenty shifts in half a year, and would have sent the same apology each time. And a van with one seat has none left over for a passenger.

**What fixed it**

```diff
@@ crew_story.py @@
+ def no_show_lines(hire: …
+   in_half_a_year = (1 - float(hire["Reliability"]) / 100) * … * 26
+   return 1 if in_half_a_year < 5 else 2 if in_half_a_year < 15 else 4

@@ DT_CrewLines.csv @@
+ OddJobs_GoodShift_Manager_01,…The van's only got the one spare seat.,Update2,
```

A new function, `no_show_lines`, works out from how reliable somebody is how many shifts they're likely to miss in half a year. It asks for one line under five misses, two under fifteen and four beyond that. The lines were written to match, and the design now says that once somebody's are used up, only the day's summary mentions a missed shift. The same change reworded other lines too, among them ones about routes through town and some that didn't fit what their speaker would know.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
