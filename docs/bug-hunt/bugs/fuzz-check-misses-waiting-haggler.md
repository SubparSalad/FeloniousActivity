The test that plays thousands of random games called a correct answer a mistake. While one customer at the door is still thinking about your price, a bag offered to somebody else is refused with "answer them first". The test didn't know that answer and reported a broken rule. The few games GitHub plays never ran into it. A wider run did, in 4 of 100 games. The game itself was right all along.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Commit: 9e481335c1ab
Title: A test took a correct refusal for a bug
Page: checks-and-scripts

## What was broken

```diff
@@ FuzzSellTests.cpp @@
- [&] { if (Tracks[Id].Stage != EStage::Ended) { Tracks[Id].bOpened = true; } });
```

The test keeps its own notes on every customer, in `Tracks`, and compares them with the game's. `bOpened` is its note that you opened the door to this one. It wrote that down for every bag you offered. But when somebody else is waiting on your answer, the game doesn't open the door yet. From then on the two disagreed, and the test blamed the game.

## What fixed it

```diff
@@ FuzzSellTests.cpp @@
+ [&] { if (!bSomebodyHaggles && Tracks[Id].Stage != EStage::Ended) { Tracks[Id].bOpened = true; } });
+ RULE((Result == EOfferResult::AnswerFirst) == bSomebodyHaggles, "a bag was offered past somebody waiting on an answer, or refused with nobody waiting");
```

The test now looks first if anybody else is waiting, and leaves its note alone if so. `!` means "not". The second line is a new rule: the game must say "answer them first" when somebody is waiting, and never when nobody is. So what used to be a blind spot is now something the test checks.
