A path to the door with no real length, such as no path at all, gave a meaningless walk time. Nothing in the game makes such a path today. Now it counts as no walk at all.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/223
Commit: ef98819d9d08
Title: A door path with no real length gave a nonsense walk time
Page: people-and-words

## What was broken

```diff
@@ HallwayModel.cpp @@
- if (Speed <= 0.0 || Centimetres <= 0.0)

  const double RealSeconds = Centimetres / Speed;

- return static_cast<FMinute>(std::ceil(RealSeconds * MinutesPerRealSecond));
```

This turns a walk to the door, measured in centimetres, into minutes of game time. The first line was there to turn nonsense away, but "not a number", which a computer gets from a broken sum, is neither more nor less than anything, so `<= 0.0` let it through. The biggest number there is, which the code expects for "no path", got through too. `static_cast<FMinute>` turns the result into a whole number, and neither of those can become one, so C++ makes no promise about what comes out. In practice, the visitor was then planned to set off absurdly long before knocking.

## What fixed it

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
