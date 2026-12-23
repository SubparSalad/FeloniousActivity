A path to the door with no real length, such as no path at all, gave a meaningless walk time and knocks out of order. Nothing in the game makes such a path today. Now it counts as no walk, and the knocks stay in order.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/223
Commit: ef98819d9d08
Title: A door path with no real length gave a nonsense walk time
Page: door-and-phone

## What was broken

```diff
@@ HallwayModel.cpp @@
- if (Speed <= 0.0 || Centimetres <= 0.0)

  const double RealSeconds = Centimetres / Speed;

- return static_cast<FMinute>(std::ceil(RealSeconds * MinutesPerRealSecond));
```

This turns a walk to the door, measured in centimetres, into minutes of game time. The first line was there to turn nonsense away, but "not a number", which a computer gets from a broken sum, answers no to every comparison, so `<= 0.0` let it through. Unreal, the engine the game is made with, reports "no path" as the biggest number it has. `static_cast<FMinute>` turns the result into a whole number, and one that big doesn't fit, so C++ makes no promise about what comes out. The walk-in then got a meaningless time, and the knocks could come out of order.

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
