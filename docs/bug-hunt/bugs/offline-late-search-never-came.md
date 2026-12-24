A search signed late in the police week could be forgotten, because the server stopped asking
what police should do about it. Now the server asks on every tick, so it isn't missed.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: A search signed late in the police week never came
Page: police

## What was broken

```diff
@@ AwayModel.h @@
- //   3. After every hour of a case file, … it calls Step for that
```

This comment is the header's set of instructions for the server: when to call which function. `Step` is the one that says whether police come now. The server was told to ask only after an hour of police work. Police stop working after a week away, and a search waits a day after it is signed. One signed near the end of the week was still waiting when the asking stopped, and nobody asked again.

## What fixed it

```diff
@@ AwayModel.h @@
+ //   3. On every tick, … it calls Step, which says when police
+ //      come: … Every tick, not only after a case hour: police stop
+ //      working after the window, … signed late in it is still served.
```

The code inside `Step` was right. The mistake was the assumption that nothing about a case can change once police stop working. The instruction now says to call it on every tick, which is each small step of the server's clock. A new test signs a search late in the week and asks the same way:

```diff
@@ AwayExploitTests.cpp @@
+ bCame = Step(…) != EServe::Wait || bCame; // every tick, …
```

`!=` means "is not". `bCame` turns true once police have come, and the test fails if it never does.
