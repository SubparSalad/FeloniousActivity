The data check turned a time such as 22.875 o'clock into minutes a little differently from the game, so near a
neighbor's bedtime it could pass a visit the game refuses, or refuse one the game takes. It now rounds as the game does.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: a048f8d54513
Title: The data check and the game disagreed about half a minute
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
- return round(num(row, "FromHour") * 60) - slack, round(num(row, "ToHour") * 60) + slack
```

The tables write times in hours, and both checks multiply by 60 to get minutes. Python's `round` sends a value
exactly halfway to the even number, so 1372.5 became 1372. The game always sends a half up, to 1373.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ return math.floor(single(single(single(hour) * 60) + 0.5))
```

`floor` drops everything after the point, so adding 0.5 first rounds halves up. `single` keeps only as many digits as
the game's smaller kind of number holds, so both arrive at the same minute.
