<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# People, texts and the game's words

The rules for who knocks, who texts and when, and lines that said the wrong thing.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**37 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A greyed out resolution could be changed](#a-greyed-out-resolution-could-be-changed)
- [A third press called off a confirmed seal](#a-third-press-called-off-a-confirmed-seal)
- [Captions would have shrunk when their own size setting arrived](#captions-would-have-shrunk-when-their-own-size-setting-arrived)
- [Defaults wiped settings the screen did not show](#defaults-wiped-settings-the-screen-did-not-show)
- [The settings screen couldn't learn the real window after a restart](#the-settings-screen-couldnt-learn-the-real-window-after-a-restart)
- [The window arrows skipped "Keep these settings?"](#the-window-arrows-skipped-keep-these-settings)
- ["Nothing went wrong" above a lost customer](#nothing-went-wrong-above-a-lost-customer)
- [A door path with no real length gave a nonsense walk time](#a-door-path-with-no-real-length-gave-a-nonsense-walk-time)
- [A knock on the wall that came with no heat](#a-knock-on-the-wall-that-came-with-no-heat)
- [A missed delivery could wait forever](#a-missed-delivery-could-wait-forever)
- [A regular took every moldy free sample you handed over](#a-regular-took-every-moldy-free-sample-you-handed-over)
- [A regular who almost never orders texted every day](#a-regular-who-almost-never-orders-texted-every-day)
- [A visitor on the way gave up at the first knock](#a-visitor-on-the-way-gave-up-at-the-first-knock)
- [Lenny asked for a loyalty discount on the first visit](#lenny-asked-for-a-loyalty-discount-on-the-first-visit)
- [Lenny said "as always" the first time he bought](#lenny-said-as-always-the-first-time-he-bought)
- [Lenny's years on the buses didn't add up](#lennys-years-on-the-buses-didnt-add-up)
- [Nadia blamed all weak bud on the day it was cut](#nadia-blamed-all-weak-bud-on-the-day-it-was-cut)
- [Opening the door twice could have sent the game round in circles](#opening-the-door-twice-could-have-sent-the-game-round-in-circles)
- [Regulars could still change their minds after you were evicted](#regulars-could-still-change-their-minds-after-you-were-evicted)
- [The bus stop's description got the checkpoint backwards](#the-bus-stops-description-got-the-checkpoint-backwards)
- [The day-length choices left out the full demo's own day](#the-day-length-choices-left-out-the-full-demos-own-day)
- [The midweek deal would have shown the wrong day](#the-midweek-deal-would-have-shown-the-wrong-day)
- [The neighbor's follow-up visits came hours late](#the-neighbors-follow-up-visits-came-hours-late)
- [The visit check forgot midnight and the note under the door](#the-visit-check-forgot-midnight-and-the-note-under-the-door)
- [Three lab texts disagreed with their own numbers](#three-lab-texts-disagreed-with-their-own-numbers)
- [Two of Plumber's lines shared one name](#two-of-plumbers-lines-shared-one-name)
- [Wren was said to knock later than the game ever lets her](#wren-was-said-to-knock-later-than-the-game-ever-lets-her)
- [An ending could depend on a door you never opened](#an-ending-could-depend-on-a-door-you-never-opened)
- [Billie came to your old street after you had moved](#billie-came-to-your-old-street-after-you-had-moved)
- [Phone tips could come a day late, or not be true](#phone-tips-could-come-a-day-late-or-not-be-true)
- [Regulars could leave for good, and reloading held off a rival](#regulars-could-leave-for-good-and-reloading-held-off-a-rival)
- [The radio news could give away a secret call to the police](#the-radio-news-could-give-away-a-secret-call-to-the-police)
- [The rent reminder was skipped when rent was due on day 2](#the-rent-reminder-was-skipped-when-rent-was-due-on-day-2)
- [The rules took an opened door for one nobody answered](#the-rules-took-an-opened-door-for-one-nobody-answered)
- [A regular who got no answer at the door left without a word](#a-regular-who-got-no-answer-at-the-door-left-without-a-word)
- [Plumber's debt reminder could say "1 days"](#plumbers-debt-reminder-could-say-1-days)
- [When a regular texted depended on how often the clock ticked](#when-a-regular-texted-depended-on-how-often-the-clock-ticked)

## A greyed out resolution could be changed

In the PC game's settings rules, the greyed out resolution could still be changed and then asked whether to keep it. Now it can't be changed.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- if (!Set(Setup, Values, Name, Value))
```

Nothing asked whether the row was greyed out before writing to it.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ if (!IsEnabled(Setup, Values, Name) || !Set(Setup, Values, Name, Value))
```

`!` means "not" and `||` means "or": give up if the row is greyed out, or if the value doesn't fit.

## A third press called off a confirmed seal

With "Press on and off", a third press would have called off a seal, sleep or count that was already confirmed. Now it carries on.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- return bToggle ? LetGo(Hold) : EHoldResult::Nothing;
```

`bToggle` means press on and off is chosen. Any press while something was in use stopped it, which is right for pouring and wrong for a seal the player had already said yes to.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ return bToggle && Hold.Kind == EHoldKind::Long ? LetGo(Hold) : EHoldResult::Nothing;
```

`&&` means "and". A press now stops only a long hold such as pouring. The hold remembers which kind it is in `Hold.Kind`.

## Captions would have shrunk when their own size setting arrived

In the PC game's settings rules, a player with the largest text would have found captions small again once they got a size setting of their own. Now captions keep their size until it's picked.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- return Setting->Default;
```

A new setting that nobody has touched reads as its default, which here is Normal, whatever Text size said.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ if (Name == "CaptionSize" && Accept(Setup, *Setting, Get(Setup, Values, "TextSize"), Fits))
+     return Fits;
```

While nobody has picked a caption size, it reads as the Text size.

## Defaults wiped settings the screen did not show

In the PC game's settings rules, "Defaults" also wiped settings this version doesn't show, such as one saved by a newer build. Now it leaves them.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- if (Setting.Tab == Tab)
```

Every row on the tab was forgotten, the hidden ones included.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ if (Setting.Tab == Tab && Setting.Version <= Setup.DemoVersion)
```

Only rows that this demo version shows are forgotten now.

## The settings screen couldn't learn the real window after a restart

In the PC game's settings rules, the window, resolution and frame limit had no way back in after a restart, so the screen would have shown defaults the PC wasn't running. Now they are read from the PC.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- // nothing: values came only from our own settings save
```

Unreal saves the window settings in its own file, so our save rightly leaves them out. Nothing put them back into the list the screen reads.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ FValues Load(const FSetup& Setup, const FValues& Saved, const FValues& FromPc)
```

`Load` builds the starting list from two places: our save for our settings, and what Unreal reports for its own.

## The window arrows skipped "Keep these settings?"

In the PC game's settings rules, changing the window with the ‹ › arrows didn't ask "Keep these settings?", so a window that showed nothing would have stayed. Now the arrows ask too.

*Fixed 24 December 2026.* [Pull request 456](https://github.com/SubparSalad/FeloniousActivity/pull/456), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/50ab104159a1).

**What was broken**

```diff
@@ SettingsModel.cpp @@
- return Set(Setup, Values, Name, Offered[...]);
```

`Set` only writes the value down. The ten second countdown that puts a window back lives in another function, `Change`, and the arrows never called it.

**What fixed it**

```diff
@@ SettingsModel.cpp @@
+ return Change(Setup, Values, Trial, Name, Offered[...], NowSeconds);
```

The arrows now go through `Change`, the same door the rest of the screen uses, which writes the value and starts the countdown.

## "Nothing went wrong" above a lost customer

The end-of-day card could say "Money in. Nothing went wrong." right above "Customers lost: 1", because any sale after the first day made it a good day. Now a day with both sales and a lost customer has its own line, which says that somebody left without any.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fce2af0a5b5b).

**What was broken**

```diff
@@ DayModel.cpp @@
  if (Day.BagsSold > 0 && (Day.Day > 1 || bNoPlant))
  {
-     return EMoneyLine::GoodDay;
```

This picks the line about money. `Day.BagsSold > 0` asks whether anything sold, and that was all it took to call
the day good. The same record of the day also counts `CustomersLost`, and nothing here looked at it.

**What fixed it**

```diff
@@ DayModel.cpp @@
+ return Day.CustomersLost > 0 ? EMoneyLine::MixedDay : EMoneyLine::GoodDay;
```

`a ? b : c` reads as "if `a`, then `b`, otherwise `c`". A day with sales and a lost customer is now a `MixedDay`,
which has words of its own in the dialogue table, and only a day that lost nobody is a `GoodDay`.

## A door path with no real length gave a nonsense walk time

A path to the door with no real length, such as no path at all, gave a meaningless walk time. Nothing in the game makes such a path today. Now it counts as no walk at all.

*Fixed 23 December 2026.* [Pull request 223](https://github.com/SubparSalad/FeloniousActivity/pull/223), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ef98819d9d08).

**What was broken**

```diff
@@ HallwayModel.cpp @@
- if (Speed <= 0.0 || Centimetres <= 0.0)

  const double RealSeconds = Centimetres / Speed;

- return static_cast<FMinute>(std::ceil(RealSeconds * MinutesPerRealSecond));
```

This turns a walk to the door, measured in centimetres, into minutes of game time. The first line was there to turn nonsense away, but "not a number", which a computer gets from a broken sum, is neither more nor less than anything, so `<= 0.0` let it through. The biggest number there is, which the code expects for "no path", got through too. `static_cast<FMinute>` turns the result into a whole number, and neither of those can become one, so C++ makes no promise about what comes out. In practice, the visitor was then planned to set off absurdly long before knocking.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ if (!(Speed > 0.0) || !(Centimetres > 0.0))

+ const double Minutes = std::ceil(RealSeconds * MinutesPerRealSecond);

+ if (!(Minutes < MaxWalkMinutes))
+ {
+     return 0;
+ }
+ return static_cast<FMinute>(Minutes);
```

`!` means "not". `!(Centimetres > 0.0)` is true for anything that isn't clearly more than zero, so "not a number" is now turned away. The minutes are also checked before they become a whole number, and anything past `MaxWalkMinutes`, far longer than any game lasts, counts as no walk at all. An automated test tries several impossible distances.

## A knock on the wall that came with no heat

Only noise louder than the night limit makes the neighbor knock on the wall, and the same noise adds heat. At exactly the limit she used to knock although no heat was added; now that gets neither. No machine is rated at the limit today (the nearest are 35 and 44 decibels), so nobody would have seen it.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a292514f526c).

**What was broken**

```diff
@@ HallwayModel.cpp @@
! && Value(Reaction.Trigger, Scene) >= Reaction.AtLeast
```

A sign is something a person does to show they noticed. This line asks whether there is enough to notice: `>=` means "this much or more". For noise, `AtLeast` is the night limit, 40 decibels. The heat rules ask a different question of the same number: they use `>`, which means "more than". So at exactly 40 the neighbor knocked on the wall, and the police heard nothing. The player was warned about heat they never got.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ bool IsEnough(ETrigger Trigger, float Noticed, float AtLeast)
+ {
+   return Trigger == ETrigger::Noise ? Noticed > AtLeast : Noticed >= AtLeast;
+ }
  …
+ && IsEnough(Reaction.Trigger, Value(Reaction.Trigger, Scene), Reaction.AtLeast)
```

`IsEnough` is a small new function, a named piece of code that answers one question. `a ? b : c` reads "if `a`, then `b`, otherwise `c`". Noise now has to be more than its number, as in the heat rules. Every other sign still shows at its number, because some sit exactly on a line that counts: the inspector writes at the very smell that fails you. Changing `>=` to `>` for all of them would have broken those.

## A missed delivery could wait forever

A delivery that was never made could stay on the road for good. Its customer gives up an hour after they stopped expecting you, but the rules only noticed when the clock stood on that exact minute. A game loaded with the clock already past it never gave the delivery up, so that customer couldn't be brought anything again. No player could meet this: driving belongs to a later update and isn't in the game yet.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9e481335c1ab).

**What was broken**

```diff
@@ RoadModel.cpp @@
- const bool bGaveUp = Next == Delivery.Until + Data.Rules.LateMinutes + 1;
```

This runs through the deliveries whenever the road's clock moves. `Next` is the minute the clock has reached, and the right side is the minute the customer gives up. `==` means "is exactly the same as". If the clock ever went past that minute without stopping on it, the answer was no, and it stayed no for good.

The cause was an assumption: that the clock always stops on every minute that matters. It does while you play. It doesn't have to after loading.

**What fixed it**

```diff
@@ RoadModel.cpp @@
+ const bool bGaveUp = Next >= Delivery.Until + Data.Rules.LateMinutes + 1;
```

`>=` means "is the same as or later than". A minute that was passed now counts too, so the delivery is given up at the next look. Asking "is it time yet, or past it?" is safer than "is it exactly time?" wherever a clock can jump.

## A regular took every moldy free sample you handed over

A regular used to take every moldy free sample handed over in one visit, twelve of twelve. Now they take one. They take no other while it's still going to make them sick, or while they remember that it did. Samples belong to demo version 3, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 255](https://github.com/SubparSalad/FeloniousActivity/pull/255), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/370afc405caf).

**What was broken**

```diff
@@ RegularsModel.cpp @@
  const bool bRemembersOne = std::any_of(Regular.Memories.begin(), …
-   { return Memory.Event == ETrustEvent::LikedSample || Memory.Event == ETrustEvent::DislikedSample; });
- if (Regular.SampleMinute > 0 || bRemembersOne)
  …
  if (Sample.Safety < Setup.Trust.Rules.SickBelowSafety)
  {
!   OnProductSold(Economy, Setup, Customer, Sample.Safety);
    return true;
```

This decides whether a customer takes a free sample. `SampleMinute` is when they will try the one they have, and `any_of` asks whether any of their memories is about a sample. A moldy sample took a different path. `OnProductSold` booked the sickness it would cause, and `return true`, which means "taken", left before `SampleMinute` was ever set. So the next one found nothing waiting and nothing remembered, and they took that too.

**What fixed it**

```diff
@@ RegularsModel.cpp @@
+ { return … || Memory.Event == ETrustEvent::SoldBadBatch; });
+ if (Regular.SampleMinute > 0 || Regular.SickMinute > 0 || bRemembersOne)
  {
    return false;
```

`SickMinute` is set while a sickness is on its way, and `SoldBadBatch` is the memory left once it arrives. Either one now means `return false`, so you keep your sample. An automated test hands over one moldy sample and then eleven more, and none of the eleven is taken.

## A regular who almost never orders texted every day

A regular whose order rate in the table is a hair above zero should hardly ever order. Instead they texted every day, because the wait until their next order was too big for a whole number to hold. The game's own regulars can't reach it. Now, once they have their first bag, such a regular waits.

*Fixed 23 December 2026.* [Pull request 223](https://github.com/SubparSalad/FeloniousActivity/pull/223), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ef98819d9d08).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- Ready = From + static_cast<FMinute>(std::ceil((1.0 - State.Urge) / Rate …
  }
  Ready = std::max(Ready, WindowStart);
```

This works out when a regular next wants to order. `State.Urge` is how much they want a bag, and at 1 they're ready to order. `Rate` is how fast it grows, set by `OrdersPerWeek`, so what's still missing divided by the rate is the wait. `static_cast<FMinute>` turns it into whole minutes, but C++ makes no promise about a number too big for that. Here it came out hugely negative, putting `Ready` long in the past, so `std::max`, which takes the later of two times, moved it up to the start of today's texting hours, and they texted every day they could afford to.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ const double Wait = std::ceil(…);
+ if (!(Wait < static_cast<double>(WindowEnd - From)))
+ {
+     continue;
+ }
+ Ready = From + static_cast<FMinute>(Wait);
```

The wait is now held as a `double`, a kind of number that can be enormous. `!` means "not". If the wait doesn't end before today's texting hours do, `continue` skips this regular for today. Only a wait that fits is ever turned into whole minutes.

## A visitor on the way gave up at the first knock

A visitor who was still on the way to the door was planned to knock and give up on the same minute, with no second knock. Their wait only starts once they reach the door, and the plan took the missing wait for no wait at all. Now someone on the way only walks in and knocks, and the later knocks and the giving up are left until they reach the door. This only touched planned visits, which can't be played yet. Version one's customers were never affected.

*Fixed 23 December 2026.* [Pull request 229](https://github.com/SubparSalad/FeloniousActivity/pull/229), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d05c32024664).

**What was broken**

```diff
@@ HallwayModel.cpp @@
  std::vector<FCue> Cues = {
      { ECue::WalksIn, KnockMinute - WalkMinutes(Setup, Person, WalkCentimetres) },
      { ECue::Knocks, KnockMinute },
  };
  const FMinute Again = Setup.People[static_cast<size_t>(Person)].KnockAgainMinutes;
! for (FMinute Next = KnockMinute + Again; Again > 0 && Next < LeaveMinute; Next += Again)
  {
      Cues.push_back({ ECue::KnocksAgain, Next });
  }
! Cues.push_back({ ECue::GivesUp, std::max(KnockMinute, LeaveMinute) });
```

This writes the list of what a visitor does at your door: walk in, knock, knock again every few minutes, give up. `LeaveMinute` is the minute they give up. Somebody still on the way has no such minute yet, because their wait only starts at the door. The game writes "not yet" down as the number -1, and this code never asked about it. It took -1 for a real minute, one long gone. So the loop that adds the later knocks never ran, and the last line put giving up on the same minute as the first knock.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ if (LeaveMinute == Never)
+ {
+     // A planned visit on its way: its wait only starts when it steps up, so there is
+     // no minute to give up on yet. Plan again after StepUp for the rest.
+     return Cues;
+ }
  const FMinute Again = Setup.People[static_cast<size_t>(Person)].KnockAgainMinutes;
```

`Never` is the name for that -1. Now the code looks for it first. If it's there, the plan is only "walk in and knock", and `return` hands that back. Once they are at the door and their wait has started, the game is meant to ask for the plan again, and that one has the later knocks and the giving up in it.

## Lenny asked for a loyalty discount on the first visit

Lenny could ask for a discount "for a loyal customer" on the very first visit, before buying anything. It happened on 22 of 60 first visits. Now that line waits until Lenny's second knock, and a first visit only gets a haggle line that makes sense from a stranger.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fce2af0a5b5b).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Lenny_Haggle_02,Lenny,Haggle,Door,{OfferPrice}? For a loyal customer? …
@@ Game.cpp @@
- if (Row.Speaker == Speaker && Row.Situation == Situation)
```

The first line is a row of the dialogue table. Its third column, `Haggle`, says when it can be said. The second
line is how the game picks: it takes every row with the right speaker and the right moment, and then one of
them at random. Nothing there asked how often the speaker had been, so both of Lenny's haggling lines were fair
game on day one.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Lenny_Haggle_02,Lenny,Haggle_Again,Door,{OfferPrice}? For a loyal customer? …
@@ Game.cpp @@
+ bBeenBefore = bBeenBefore || (Setup().Customers[Index].Name == Speaker && R.Economy.Customers[Index].Visits > 1);
  …
+ if (Row.Speaker == Speaker && (Row.Situation == Situation || (bBeenBefore && Row.Situation == Situation + "_Again")))
```

The row now says `Haggle_Again`. `Visits` counts a customer's knocks, the one going on included, so `> 1` means
they have been here before. `||` means "or" and `&&` means "and": a row joins the pick when it is the plain
moment, or when the customer has been before and it is that moment with `_Again` on the end. It isn't written
for Lenny, so any line that only fits a returning customer can be marked the same way.

## Lenny said "as always" the first time he bought

Lenny could thank you with "Pleasure as always. Same knock next time." for the very first bag you sold him. Now that line waits until his second knock, and the first sale gets the thank-you that fits somebody new.

*Fixed 23 December 2026.* [Pull request 296](https://github.com/SubparSalad/FeloniousActivity/pull/296), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3ce1b050e21a).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Lenny_Thanks_02,Lenny,Thanks,Door,Pleasure as always. Same knock next time.,1,,
```

This is a row of the dialogue table. The third column, `Thanks`, says when the line can be said: after any sale.
Nothing in it says that the line only fits somebody who has been here before, so the game could pick it on day one.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Lenny_Thanks_02,Lenny,Thanks_Again,Door,Pleasure as always. Same knock next time.,1,,
```

`Thanks_Again` is the same moment, but only from a customer's second visit on. The game already knew that ending:
it was added for ["For a loyal customer?"](../bugs/loyal-customer-on-the-first-visit.md), which went wrong in the same way.
So this fix is one word in a table, and no code changed.

## Lenny's years on the buses didn't add up

Lenny's hiring description said forty years of bus engines, while the lines Lenny says earlier in the story say thirty. Now both say thirty.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_CrewHires.csv @@
- Lenny,…"Forty years of bus engines. Good hands, bad back, bad weeks.",…
```

This row holds what the game knows about hiring Lenny, including a short description for the player to read.
Lines in the story tables already counted thirty years, such as a text order where Lenny says "I fixed buses
for thirty years".

**What fixed it**

```diff
@@ DT_CrewHires.csv @@
+ Lenny,…"Thirty years of bus engines. Good hands, bad back, bad weeks.",…
```

The description now matches the older lines. When the same fact is written in two places, changing one of them
has to mean looking for the other.

## Nadia blamed all weak bud on the day it was cut

Nadia's text about weak bud said it was cut too early or too late, whatever had gone wrong with it, so a rough trim, poor care or a fast dry got the same blame. Now she says it was grown or handled badly. The words that name each cause are written, and will show once the grow cycle is built.

*Fixed 23 December 2026.* [Pull request 249](https://github.com/SubparSalad/FeloniousActivity/pull/249), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/548c29f771a9).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Nadia_LowQuality_01,…"This was cut too early or too late. Either way, it wasn't cut right.",…
```

`LowQuality` names the moment this line answers, and the guide to the story tables says it is for either of the
two lower grades of bud. A grade doesn't say why the bud came out that way, so naming one cause was a guess.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Nadia_LowQuality_01,…"This was grown badly or handled badly. Either way, it wasn't done right.",…
```

The new words are true whatever the cause was. A line can only blame something the game knows when it picks the
line.

## Opening the door twice could have sent the game round in circles

Opening the door to a customer who had already seen it open told the whole game that something had changed, although nothing had. A hallway that answers its open door every time something changes would have gone round in circles until the game crashed. Now only the first time counts as a change. Nobody ran into it: a test did, before that hallway is built.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3e65c12ad4e7).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
      const bool bAnswered = EconomySim::AnswerDoor(Model, Setup, OrderId, Events);
-     Publish(Events);
```

`AnswerDoor` opens the door to a customer and answers yes or no, which is what a `bool` holds. It is no when they had already seen the door open, because then nothing changes. `Publish` tells the whole game that something on the money side changed, and here it ran every time, also after a no. Now think of a hallway that opens to whoever is there each time it hears of a change: it opens, hears of a change, opens again, and never gets to the end.

**What fixed it**

```diff
@@ EconomyComponent.cpp @@
+     if (bAnswered)
+     {
+         Publish(Events); // only then: a room that answers its open door on every On View Changed would never be done
+     }
```

`if` runs what is between its curly brackets only when the answer was yes. The first opening is a change and everybody hears of it. The second one isn't, so it is quiet, and the circle stops there.

## Regulars could still change their minds after you were evicted

After eviction, when the run is over, another part of the game could still change what a customer remembers and how much they trust you. Now nothing new is recorded.

*Fixed 23 December 2026.* [Pull request 255](https://github.com/SubparSalad/FeloniousActivity/pull/255), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/370afc405caf), [2](https://github.com/SubparSalad/FeloniousActivity/commit/06eb795f263b).

**What was broken**

```diff
@@ RegularsModel.cpp @@
  double RecordTrustEvent(FEconomy& Economy, …
  {
-   if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || …
```

`RecordTrustEvent` is how other parts of the game make a customer remember something, which can raise or lower their trust. This first line decides whether to refuse. It asked whether trust is switched on and whether the customer is real, but never whether you had been evicted, which ends the run.

**What fixed it**

```diff
@@ RegularsModel.cpp @@
+ if (Economy.bEvicted || !Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || …
@@ CaughtKeeps.cpp @@
+ if (Economy.bEvicted || !Setup.Trust.bEnabled || Share >= 1.0)
```

`bEvicted` is the yes or no note that the run is over, and `||` means "or", so it is now enough on its own to leave without changing anything. A second change in the same pull request added the check to two more places: a regular going over to a rival crew or coming back, and an arrest scaring regulars off. Automated tests evict the player and then check that the customers stay as they were.

## The bus stop's description got the checkpoint backwards

The Ropewalk bus stop's description said a checkpoint also stops the bus, but the travel table says the bus is never stopped at one. Now the description says so too. The bus and the checkpoint come with a later update.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_Places.csv @@
- BusStop_Ropewalk,…"The bus over the bridge, which a checkpoint also stops.",
```

This is the description of the bus stop. The table of ways to travel, `DT_TravelModes`, has a yes or no column
for being stopped at a checkpoint, and for the bus it says `False`, which means no.

**What fixed it**

```diff
@@ DT_Places.csv @@
+ BusStop_Ropewalk,…"The bus over the bridge, which a checkpoint never stops.",
```

One word changed, from "also" to "never". The description now agrees with the travel table.

## The day-length choices left out the full demo's own day

The settings plan offered a day of 15, 22 or 30 real minutes, but the full demo's rules make a day 24 minutes, so the length it starts with wasn't one of the choices. Now the choices are 15, 24 or 30. Picking a day length isn't built yet.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ settings-and-accessibility.md @@
- | Day length | 15, 22 or 30 real minutes |…
@@ DT_ScreenText.csv @@
- Pace_Minutes,…15 or 22 or 30. Always more than one.
```

These lines are the settings plan and the note beside the words for a day length, and both listed 22. The rules
table `DT_GameRules` gives the full demo a day of 24 minutes, so no choice matched the day a full demo player would start with.

**What fixed it**

```diff
@@ settings-and-accessibility.md @@
+ | Day length | 15, 24 or 30 real minutes |…
@@ DT_ScreenText.csv @@
+ Pace_Minutes,…15 or 24 or 30. Always more than one.
```

The middle choice is now 24 in both places, the same number the rules table holds. A list of choices that
repeats a number from somewhere else has to be checked against it.

## The midweek deal would have shown the wrong day

The midweek plea deal's screen text had `{Day}` where it meant the offer's last day, so it would have shown the wrong day. Now it uses `{OfferEnds}`, like the matching phone call. Arrests aren't in the game yet.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_Deals.csv @@
- Midweek,…"This is good until {Day}. After {Day} it's a different conversation.",…
```

A word in braces is a gap that the game fills in before it shows the sentence. Other screen texts use `{Day}` for
the number of the day you are on, but this sentence is about the day the offer runs out.

**What fixed it**

```diff
@@ DT_Deals.csv @@
+ Midweek,…"This is good until {OfferEnds}. After {OfferEnds} it's a different conversation.",…
```

The list of gaps, `Data/Story/Tokens.csv`, says `{OfferEnds}` is the last day the midweek offer is good, taken
from the deal's own row. The screen and the phone call now use the same gap.

## The neighbor's follow-up visits came hours late

The neighbor's follow-up visits came hours late. Her knock about too many visitors, her note after the deputy has gone and her visit in a power cut were meant to come five or ten minutes after what set them off. They came at any time before her evening ended, often more than an hour later. Now each comes its few minutes after its cause. These visits belong to demo version 2 and later, which can't be played yet.

*Fixed 23 December 2026.* [Pull request 229](https://github.com/SubparSalad/FeloniousActivity/pull/229), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d05c32024664).

**What was broken**

```diff
@@ HallwayModel.cpp @@
  const FMinute Soonest = CauseMinute + Row.AfterMinutes;

- const FMinute Opens = std::max(StartOfDay(Day) + Row.FromMinute, Soonest);
- return Between(Roll(Seed, Day, Row.Name), Opens, StartOfDay(Day) + Row.ToMinute);
```

This picks the minute for a visit. `Soonest` is the minute of the cause plus the delay written in the table, such as ten minutes. `Roll` throws the game's dice for the day, and `Between` turns that throw into a minute between two others. So the delay was only the earliest a visit could happen, and the real minute could be anywhere from there to the end of that visit's hours.

**What fixed it**

```diff
@@ HallwayModel.cpp @@
+ const FMinute Opens = StartOfDay(Day) + Row.FromMinute;
+ if (Row.AfterMinutes > 0 && Soonest >= Opens)
+ {
+     return Soonest;
+ }
+ return Between(Roll(Seed, Day, Row.Name), std::max(Opens, Soonest), …);
```

If the row names a delay, and the visit's hours have opened by then, `return Soonest` hands back exactly that minute and no dice are thrown. `&&` means both things have to be true. Visits with no delay still get their minute from the dice, and so does a visit whose delay runs out before its hours open. An automated test checks that the rows with a delay keep to it, whatever the dice say.

## The visit check forgot midnight and the note under the door

The check that refuses tables sending someone to your door while they're asleep or out had gaps. It didn't follow a wait past midnight, and it treated the minute a note is slid under the door as free. Both the game's check and the data check now count them, so a later change to the tables can't slip through there. Not tried in Unreal.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/1311a338ea57), [2](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Hallway/HallwayModel.cpp @@
- Check(!bTheirs || !IsAway(Row.Place) || Row.FromMinute - Row.VaryMinutes >= Visit.ToMinute + Visit.WaitMinutes
-     || Row.ToMinute + Row.VaryMinutes <= Visit.FromMinute, Where,
```

The game counts time in minutes after midnight, so each day starts again at 0. This line compared a visit with one
day's sleep or errand only. A wait that ran to minute 1,460 never met a bedtime at minute 0. A note has a wait of 0,
so sliding it took no time at all.

**What fixed it**

```diff
@@ Hallway/HallwayModel.cpp @@
+ const int AtTheEnd = Visit.IfNoAnswer == ENoAnswer::Note || Visit.IfNoAnswer == ENoAnswer::OwnKey ? 1 : 0;
+ const int Until = Visit.ToMinute + std::max(Visit.WaitMinutes + AtTheEnd, 1);
  …
+ const bool bNextDay = Earliest + DayMinutes < Until;
```

`a ? 1 : 0` means "1 if `a` is true, otherwise 0", here for a visitor who leaves a note or uses their key when nobody
answers. `std::max` picks the larger number, so even a bare note takes one minute. Adding `DayMinutes` to a bedtime
asks about tomorrow's: a `bool` is a plain yes or no.

## Three lab texts disagreed with their own numbers

Three texts about the later lab didn't match their own numbers: the ones for a double batch, a jammed press and a spill. Now each agrees with its numbers. The lab isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73), [2](https://github.com/SubparSalad/FeloniousActivity/commit/32e56ea6ee00).

**What was broken**

```diff
@@ DT_LabBatches.csv @@
- Double,…2,0.6,1.5,2.4,"Half the time for each one, half the room for a mistake, and twice as much to find.",…
@@ DT_LabHazards.csv @@
- JammedPress,…"Two thumps and a squeak, and forty cards folded in half.",…
```

The double batch's own numbers make twice as much for one and a half times the work, which is three quarters of
the time for each one, and they keep six tenths of the room for a mistake, not half. The jammed press loses 20
percent of a batch while its words counted forty cards, and a note about a spill didn't match its row either.

**What fixed it**

```diff
@@ DT_LabBatches.csv @@
+ Double,…"Three quarters of the time for each one, six tenths of the room for a mistake, and more than twice as much to find.",…
@@ DT_LabHazards.csv @@
+ JammedPress,…"Two thumps and a squeak, and a fifth of the cards folded in half.",…
```

The words now follow the numbers, and the spill's note and the products page were put right too. The press first
got a new count of cards, then "a fifth" in a second change, because a share stays true however big the batch is.

## Two of Plumber's lines shared one name

Two different lines were both named `Plumber_Buyback_01`, one among the repeating texts and one in a story scene, so anything that looked a line up by name alone could have found the wrong one. Now the scene's line is called `Plumber_Buyback_04`.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Buyback_01,Plumber_Buyback,…
```

The first cell of a row is its name, and the table of repeating lines, `DT_Barks`, already had a
`Plumber_Buyback_01`. The check for repeated names looks at one table at a time, so it didn't see two tables
using the same one.

**What fixed it**

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Buyback_04,Plumber_Buyback,…
```

The scene's line got the next free number, since 02 and 03 were taken. Only the name changed, and the words
stayed the same.

## Wren was said to knock later than the game ever lets her

A character description and two notes said Wren, Nadia's friend, mostly comes after 10 p.m., which the neighbors notice, but the game never picks a knock later than 9 p.m. Now they say Wren knocks between 6 and 9 p.m., like the other regulars. Wren arrives in a later version.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_Characters.csv @@
- Referral,…Works late, so most visits come after 10 p.m., which the neighbors notice.…
@@ DT_Customers.csv @@
- Referral,…Works late, so most visits come after 10 p.m., which neighbors notice."
```

These rows describe one customer, and they promised late knocks that no code makes. The code that picks a knock
time chooses a whole hour from 6 p.m. up to an hour before night starts at 10 p.m., so 9 p.m. is the latest.

**What fixed it**

```diff
@@ DT_Characters.csv @@
+ Referral,…Works late, but knocks between 6 and 9 p.m., like the other regulars.…
@@ DT_Customers.csv @@
+ Referral,…Works late, but knocks between 6 and 9 p.m., like the other regulars."
```

The words changed and the knock times stayed as they were. In this round of fixes, when a text and the numbers
disagreed and both could be right, the text was the one to change.

## An ending could depend on a door you never opened

The written rules for endings, which can't be played yet, had gaps. An ending could hang on a door you never opened, a police raid could get tangled up with it, and money earned after the last day could still count towards moving. Now an ending waits for you, you only get one, and the jar is counted as the last day ends.

*Fixed 22 December 2026.* [Pull request 164](https://github.com/SubparSalad/FeloniousActivity/pull/164), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/27cff0b9c8d1).

**What was broken**

```diff
@@ Story/README.md @@
- 3. `Demo.Ending.MoveUp`: …and the jar holds `MovingUpSavingsUSD` or more.
  …
- …When one starts, every other visit and order is called off. The four end scenes at the door start from these events,…
```

This is from the guide that says how endings must work, which the game's code will have to follow. The first line judged moving up by the jar as it was on the morning of the choice. If your last rent was late you would play on for a few more days, and money from those days would count too. Some ending scenes play at your front door, and the guide never said what happens if you never open it. Nor did it say to stop the clock or the heat, which is how much suspicion you've drawn, or to look for a raid already due that morning.

```diff
@@ Tokens.csv @@
- Cash,What's in the jar.,the economy
```

A token is a blank in a sentence that the game fills in. One ending's card used `{Cash}`, which is whatever is in the jar right now. Yet the story itself says that what counts is the jar when the last day ends.

**What fixed it**

```diff
@@ Story/README.md @@
+ 1. **None today:** the heat model picked the raid this morning …
  …
+ …The clock stops, and with it the plant, the rent, the orders and the heat,…
+ **An ending waits for the player.** This game teaches people not to open the door, so an ending can't depend on it.…
```

A morning with a police raid already on its way no longer starts a different ending first. Once an ending starts, time stops and nothing else can happen. In an ending scene at your door, the visitor now keeps knocking, and after the third time talks through the closed door.

```diff
@@ Tokens.csv @@
+ JarAtEnd,"What was left in the jar when the last day ended, after any rent.",CashAtEnd in the economy's day ledger
```

The new token, `{JarAtEnd}`, reads a number that the game's money rules already write down as each day ends. The ending is now judged on that same number, so the card shows what you were judged on. The same change gave one ending a last moment of its own, and taught the story checking script to catch a run that could get two endings.

## Billie came to your old street after you had moved

If you had moved out of 4B, Billie still came looking for you at the stop outside your old home, and a deal made in person had you getting your half of its paper ticket twice. Now the talk fits where you live and the ticket arrives once. These scenes are for a later stage and can't be played yet.

*Fixed 22 December 2026.* [Pull request 175](https://github.com/SubparSalad/FeloniousActivity/pull/175), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6839a53b2228).

**What was broken**

```diff
@@ DT_RivalScenes.csv @@
- Billie_Trouble_01,…,BusStop_Tallow,Trouble,,Story.Billie.Met,…
```

This table is the story's script, with one row for each line somebody says. Near the end of a row are the columns that decide who hears it. The place between the two commas before `Story.Billie.Met` is the "only if" column, and nothing is in it, so this talk didn't care where you lived. It always happened at the stop on Tallow Street, right outside your first home.

```diff
@@ DT_RivalScenes.csv @@
- SitDown_TroubleAgain_02,…,I'll get the ticket. Don't get up.…,Rival.Answer.Sign,…
```

`Rival.Answer.Sign` is how a row tells the game that you said yes. Your half of the ticket then comes in a scene of its own, a day later. These words had it fetched there and then as well, and the line for a yes at your first sit-down did much the same.

**What fixed it**

```diff
@@ DT_RivalScenes.csv @@
+ Billie_Trouble_01,…,BusStop_Tallow,Trouble,Rival.Home.Halcyon,…
+ Billie_AtTheCorner_01,…,BusStop_Calder,Trouble,Rival.Home.Elsewhere,…
```

The first row now has a condition, and `Rival.Home.Halcyon` means you still live in 4B. The second row starts a copy of the talk for a player who has moved out, which is what `Rival.Home.Elsewhere` means. That copy happens at a stop on Calder Street instead.

```diff
@@ DT_RivalScenes.csv @@
+ SitDown_TroubleAgain_02,…,I'll send it over tomorrow. Don't get up.…,Rival.Answer.Sign,…
```

The words now match the rules, since the ticket arrives the next day. The line for a yes at your first sit-down now says who will bring it. Two other lines about the ticket were fixed to match, and one passing remark now plays only in the situation it fits.

## Phone tips could come a day late, or not be true

Phone tips aren't in the game yet, but under their rules one could come a day late, tell you to buy something you already had, or come from somebody who couldn't know. When another crew tried to win over one regular, three different regulars could each text that it had happened to them. Now a tip that can't wait comes within the hour. Every tip comes from somebody who could know, and none tells you to buy what you own.

*Fixed 22 December 2026.* [Pull request 173](https://github.com/SubparSalad/FeloniousActivity/pull/173), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f91c28dfbdb9).

**What was broken**

```diff
@@ phone.py @@
- if item["OnlyIf"] != "None" and item["OnlyIf"] not in true:
      return False
  …
- since = happened.get((item["ReactsTo"], item["Trigger"]))
- return since is not None and 0 <= day - since - …
```

This script picks a day's messages the way the game is meant to. These lines ask whether a message can come: whether the story has got far enough, and whether the thing it answers happened lately. `is not None` means "there is something there". Nothing asked who it happened to, or what you already owned. So Lenny could tell you to buy a filter you had, and several regulars could report the same offer as their own.

```diff
@@ phone.md @@
- The server picks each morning, once, for everybody.
```

This sentence in the design page is the rule the game will be built from. Picking only in the morning meant that anything happening later in the day had to wait for the next one.

**What fixed it**

```diff
@@ phone.py @@
+ if item["Who"] == "Them":
+     return what.who == item["Contact"]
+ if item["Who"] == "CameByToday":
+     return item["Contact"] not in player.stayed_away
  …
+ if item["OnlyIf"] … or item["Unless"] in player.owns:
      return False
```

Each message now has a rule for whether its sender could know (`Who`), and can name a thing that makes it pointless once you own it (`Unless`). `return` hands back an answer, and `==` asks whether two things are the same. `Them` means it happened to the sender, and `CameByToday` means they were at your door that day.

```diff
@@ phone.md @@
+ **During the day,** when something happens … send that one within the hour. …
```

Something that can't wait now skips the morning queue. The same change also made the data check refuse phone numbers and web addresses that somebody real could answer, such as a number written with dots.

## Regulars could leave for good, and reloading held off a rival

The rival crew isn't in the game yet, but under its rules a regular who left might never come back, a deal you were keeping could break over sales from before you signed it, and reloading often enough put off the crew's next move for ever. Now regulars try you again in the end, old sales can't break the deal, and a move waits after loading only once.

*Fixed 22 December 2026.* [Pull request 174](https://github.com/SubparSalad/FeloniousActivity/pull/174), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/963268beb5a2).

**What was broken**

```diff
@@ RivalModel.cpp @@
- if (Rivals.bFolded || (Tie.DaysAway >= Data.Rules.AwayDays && bBetter))
```

A regular who left came back if the crew went under, or after a while if you were now at least as reliable a seller as the crew (`bBetter`). `||` means "or" and `&&` means "and". You show you're reliable on visits, so with your regulars gone there might be nobody left to show.

```diff
@@ RivalModel.cpp @@
- Rivals.QuietUntil = std::max(Rivals.QuietUntil, Rivals.Minute + …);
```

This ran on every load, to give you a few quiet minutes before the crew's next move. `std::max` keeps the later of two times, so loading again before the quiet ran out pushed its end further away, every time.

```diff
@@ RivalModel.cpp @@
- const bool bOver = 100.f * SalesShareOfAll(Rivals, Data) > …
```

A deal lets you sell up to a set share of the neighborhood. This counted the last two weeks, including what you sold before you signed, so customers you had already given up could break it.

**What fixed it**

```diff
@@ RivalModel.cpp @@
+ if (… || Tie.DaysAway >= Data.Rules.SecondChanceDays)
  …
+ if (… && !Next.bPutOff && Next.At < Quiet)
+ {
+     Next.At = Quiet;
+     Next.bPutOff = true;
+ }
  …
+ const bool bOver = 100.f * ShareUnderDeal(…) > …
```

After `SecondChanceDays`, which is 28 days, a regular tries you again whatever they've heard. A move due during the quiet time waits until it ends. `bPutOff` notes that it has, and `!` means "not", so it can't wait twice. The deal now counts days before you signed as no more than its limit. The same change also made anybody about to leave over bad visits say so first, had the crew offer a deal only when they'd sign it, and stopped a few tiny cheap bags from making your prices look low.

## The radio news could give away a secret call to the police

The radio news could give things away. A rival's secret tip to the police had a story of its own, and the sheriff's tip line or a building inspection could be on the air before the player had seen the flyer or the notice. Now the secret tip never makes the news, and those two stories wait at least a day. The radio arrives in demo version 5 and isn't built yet, so nobody has heard it.

*Fixed 22 December 2026.* [Pull request 152](https://github.com/SubparSalad/FeloniousActivity/pull/152), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/aec77e6d2c3f).

**What was broken**

```diff
@@ DT_RadioItems.csv @@
- News_TipLine,…,Heat.Tipline.Posted,0,4,…
- News_Inspector,…,Building.Inspection.Announced,0,2,…
- News_Tipped,…,RivalMove,CallItIn,1,3,…
```

Each row is one thing the radio can say. The first number in each row is `WaitDays`, how many days the radio sits on a story once something happens. With 0, the very next bulletin could read it. The last row is a news story for `CallItIn`, a rival's secret call to the police, so hearing it would have told the player that somebody had called.

**What fixed it**

```diff
@@ DT_RadioItems.csv @@
+ News_TipLine,…,Heat.Tipline.Posted,1,4,…
+ News_Inspector,…,Building.Inspection.Announced,1,1,…

@@ check-data.py @@
+ ("RivalMove", "CallItIn"): "it's only a tip, …",
  …
+ if reacts == "StoryEvent" and trigger not in RADIO_AT_ONCE_TAGS and not wait:
+     problem(f"{where}, WaitDays", "has to be at least 1, …")
```

The two rows now wait a day, and the row about the call is gone, along with its words. The inspection's second number, how many days it stays news after that, went from 2 to 1, so it still goes out of date on the same day. The data check, a script that reads every table, got rules so they can't come back. The call is on its list of things the news can never say. `not wait` is true when the wait is 0, so the check also complains about a story event that would be read at once, apart from the power coming back on.

## The rent reminder was skipped when rent was due on day 2

If the first rent had been due on day 2 instead of day 7, the landlord's reminder would never have come. It is sent at wake-up the day before, and a new game starts at that very minute, so it would have been skipped. Now it arrives as the game starts.

*Fixed 22 December 2026.* [Pull request 94](https://github.com/SubparSalad/FeloniousActivity/pull/94), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/54178c55deb3).

**What was broken**

```diff
@@ EconomyModel.cpp @@
  const FMinute Previous = Economy.Minute;

! if (Reminder > Previous && Reminder <= Economy.Minute && …)
```

This runs each time the game's clock moves on. `Previous` is where the clock was and `Economy.Minute` is where it is now, and the reminder goes out when its minute falls between them. `&&` means "and". Because `>` means "later than", the minute the clock starts on never counts. A new game starts at wake-up, the very minute of a day 2 reminder, so that one would have been lost.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ if (…NextDueDay == DayOf(Economy.Minute) + 1 && ReminderMinute(…) <= Economy.Minute)
+ {
+     OutEvents.push_back(ReminderFor(Economy, Setup, static_cast<int>(Index)));
+ }
```

Making a new game now asks its own question: is a bill due tomorrow, and has its reminder time already come? If so, the reminder is sent straight away. `==` means "is the same as", and `<=` means "at or before", so a game that starts on the reminder's own minute or later gets it. An automated test starts a game before, at and after that minute, and expects one reminder each time.

## The rules took an opened door for one nobody answered

If you opened the door to a customer and left them standing there, the game rules still had them text that nobody answered. The browser prototype, the only version anybody could play then, hid that text by itself, so nobody saw it there. Now the rules know the door was opened, and somebody who has seen you leaves without that text.

*Fixed 22 December 2026.* [Pull request 111](https://github.com/SubparSalad/FeloniousActivity/pull/111), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/774afc0945d1).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- const bool bNeverOpened = Order.Status == EOrderStatus::AtDoor;
  …
  OutEvents.push_back(… EEventType::VisitorLeft,
      bNeverOpened ? ELine::NoAnswer : ELine::None));
```

This runs when somebody at your door gives up and goes. `Status` is how far their order has got, and `AtDoor` means they're waiting outside. The code took that to mean nobody had ever opened the door, but if you opened it and sold nothing, say with a bag that was too light, the order stayed `AtDoor`. In the last line, `? :` picks the first of two things when the answer is yes and the second when it is no. Here `bNeverOpened` was yes, so the rules picked the "nobody answered" text.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ Order.bDoorAnswered = true;
  …
+ const bool bHaggling = Order.Status == EOrderStatus::Haggling;
+ const bool bNeverOpened = !bHaggling && !Order.bDoorAnswered;

@@ EconomyModel.h @@
+ bool AnswerDoor(FEconomy& Economy, … FEvents& OutEvents);
```

`bDoorAnswered` is a yes or no note on each order that says you have opened the door to them. `!` means "not" and `&&` means "and", so "never opened" now means there is no haggle going on and the note isn't set. `AnswerDoor` is a new step for the game to run as soon as the door opens. It writes the note, and offering a bag now writes it too. Before, only the trust rules of later demo versions ever wrote it.

## A regular who got no answer at the door left without a word

In versions one and two of the demo, a regular who knocked and got no answer left without a word. Their text for that moment was already written, but the selling code never asked for it. Now they send it, while someone you send away, or who leaves in the middle of a haggle, still says nothing. It was fixed before either version could be played.

*Fixed 21 December 2026.* [Pull request 65](https://github.com/SubparSalad/FeloniousActivity/pull/65), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b5f482456f24).

**What was broken**

```diff
@@ EconomyModel.cpp @@
  const bool bNeverOpened = Order.Status == EOrderStatus::AtDoor;

- OutEvents.push_back(EventFor(Economy, Order, EEventType::VisitorLeft, ELine::None));
```

This runs when somebody's wait at your door runs out, while they're still knocking or halfway through a haggle. It adds an event to the game's list, saying a visitor left, and the last part says which line of text goes with it. `ELine::None` means no line at all. `==` asks whether two things are the same, so the code had already noted in `bNeverOpened` whether they were still `AtDoor`, waiting outside with no haggle begun. It didn't use that note here.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ OutEvents.push_back(EventFor(Economy, Order, EEventType::VisitorLeft,
+     bNeverOpened ? ELine::NoAnswer : ELine::None));

@@ EconomyDataRows.cpp @@
+ case ELine::NoAnswer:      return TEXT("NoAnswer");
```

`a ? b : c` means use `b` if `a` is true, and `c` if not. So somebody still waiting outside now asks for the `NoAnswer` text. The last line tells the game what that text is called in `DT_Barks`, the table of short lines. An automated test checks that every regular has one. The name `bNeverOpened` promised more than the code checked: if you opened the door and offered a bag that was too light, they stayed `AtDoor` and could later text that nobody answered, a second bug that was fixed the next day.

## Plumber's debt reminder could say "1 days"

Plumber can no longer text "tuition. 1 days": his reminder names the day instead. These reminders belong to demo version 4, which can't be played yet.

*Fixed 21 December 2026.* [Pull request 59](https://github.com/SubparSalad/FeloniousActivity/pull/59), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/aafd9207ba97).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Plumber_DebtReminder_02,…,tuition. {DaysLeft} days,4,
```

This row is one of Plumber's reminders about money you owe him. A word in curly brackets is a blank that the game fills in, and `{DaysLeft}` is the number of days left to pay. The word after it was always "days", so with one day left the text would read "tuition. 1 days".

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Plumber_DebtReminder_02,…,tuition. day {DebtDueDay},4,
```

`{DebtDueDay}` is the number of the day the money is due. Nothing is being counted any more, so no word has to change with the number. No other line used `{DaysLeft}`, so the same change took it off the story's list of blanks.

## When a regular texted depended on how often the clock ticked

A regular could text at a different time depending on nothing but how often the game's clock had ticked, so the same week didn't always play out the same way. Now the same choices give the same week, to the minute.

*Fixed 21 December 2026.* [Pull request 70](https://github.com/SubparSalad/FeloniousActivity/pull/70), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/dbd8e205d6c8).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- Ready = From + static_cast<FMinute>(std::ceil((1.0 - State.Urge) / Rate));
```

This works out when a regular next wants to order. `Urge` creeps from 0 towards 1 in as many small steps as the clock takes, and `std::ceil` rounds what's left of the wait up to a whole minute. A computer doesn't add up fractions perfectly. Lenny wants a bag every 4032 minutes, but it could come out a billionth of a minute over, and rounding up made it 4033. That one minute could move his text to another time.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ constexpr double WholeMinuteSlack = 1e-6;
  …
+ Ready = From + static_cast<FMinute>(std::ceil(… - WholeMinuteSlack));
```

`1e-6` means a millionth. Taking that much of a minute off before rounding swallows the leftover, and it is far too small to matter to a real wait. An automated test now plays three weeks of selling both ways, tick by tick and in big jumps, and expects the same result.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
