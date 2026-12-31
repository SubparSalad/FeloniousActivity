# Regulars at the door: resume

**Status (31 December 2026): built and played in Unreal; every play test passes.** Local branch `claude/regulars`, with the finished phone, lamp height and scale-and-bags branches merged in. Not pushed.
**Decisions:** the selling model says who comes and when; `Hallway/DoorLine.h` says who stands where; `UDoorVisitsComponent` on the front door moves the bodies, knocks and talks; nothing new is saved. The rest is in [the choices](../to-review/regulars-at-the-door.md).
**Done:** reviewed and the fixes checked; `DoorLine` and its tests; spoken lines (`SayAtDoor`); `Source/FeloniousActivity/*/Door`; captions (`UI/Captions`); `Tools/studio/door.py`; `DoorPlayTest.cpp` and the sale in `TwoPlayerTest.cpp`; `fa.NextVisitor` takes a name.
**Open questions:** none.
**Next:** hand over for `claude/combined`. Prices and the cash jar (`claude/price-and-jar`) build on this branch and add a haggle step to `DoorPlayTest.cpp`.
**Risks:** none known. The visitors are gray boxes until real models come.
