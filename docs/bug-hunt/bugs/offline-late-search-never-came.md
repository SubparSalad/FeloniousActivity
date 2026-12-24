A search signed late in the police week could be forgotten, because the server stopped asking
what police should do about it. Now the server asks on every tick, so it isn't missed.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
Title: A search signed late in the police week never came
Page: police

## What was broken

```diff
@@ AwayModel.h @@
- //   3. After every hour of a case file, … it calls Step for that
```

This comment is the header's set of instructions for the server: when to call which function. `Step` is the one that says whether police come now. The server was told to ask only after an hour of police work. Police stop working after a week away, and a search waits a day after it is signed. One signed near the end of the week was still waiting when the asking stopped, and nobody asked again.

A later review found another way to put a search off for good:

```diff
@@ AwayModel.cpp @@
- && !CountsOnline(Away, Rules, Now) && Away.Online == 0 && …
```

A crew still counts as on for 15 minutes after the last one leaves, and a search of an empty home waited for that to end. Stepping in for a second every quarter of an hour started those 15 minutes again, every time.

## What fixed it

```diff
@@ AwayModel.h @@
+ //   3. On every tick, … and after every case hour it runs, it
+ //      calls Step, which says when police come: … Every tick, not
+ //      only after a case hour: police stop working after the window, …
+ //      late in it is still served.
```

The code inside `Step` was right. The mistake was the assumption that nothing about a case can change once police stop working. The instruction now says to call it on every tick, which is each small step of the server's clock. A test signs a search late in the week and asks the same way:

```diff
@@ AwayExploitTests.cpp @@
+ bCame = Step(…) != EServe::Wait || bCame; // every tick, …
```

`!=` means "is not". `bCame` turns true once police have come, and the test fails if it never does.

The line that put searches off for the first 15 minutes changed too:

```diff
@@ AwayModel.cpp @@
+ && Away.Online == 0 && Away.LeftAt > 0 && Since(Held.SignedAt, Now) >= …
```

A waiting search no longer asks whether the crew still counts as on. It asks that nobody is on and that its day is up. `&&` means "and". Stepping in for a moment no longer starts another 15 minutes of safety. A later change (commit 8faf36b54ed1) put one case back: if somebody was home since the warrant began waiting, and their ten minutes weren't up, police wait until the crew counts as away, so a dropped connection isn't treated as an empty home.
