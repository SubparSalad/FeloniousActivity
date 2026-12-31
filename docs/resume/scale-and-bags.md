# Scale and bags: resume

**Status (31 December 2026): finished, tested in Unreal and handed over.** Local branch `claude/scale-and-bags`, based on `claude/combined` with the phone in it, not pushed.
**Decisions:** the scale's component keeps the pan, the bags and the baggies, and saves them as one change with the buds; players are sent only what the screen shows; a load finds the pan empty, because its buds never left their tray or jar. The rest is in [the choices](../to-review/scale-and-bags.md).
**Done:** `UWeighingComponent`; the scale, bags and stash jar (`Source/FeloniousActivity/*/Products`); the keys (`UScaleUserComponent`) and panels (`ScaleStationView.cpp`); the table's and closet's levels. One review and one check of its fixes. All 37 editor tests, `WeighPlay` with real keys, the two-player test, carrying, the phone and the harvest pass.
**Open questions:** none.
**Next:** 1. The regulars job takes a bag with `ABaggie::CanHandOver` and `HandOver` when a sale is made. 2. After the fun check: a baggie taken from the box, and real art for the tray and scissors.
**Risks:** `DT_*.uasset` files are saved again whenever the levels are rebuilt: put back the ones whose CSV didn't change. `check-all.py` has two checks that fail in a folder with a space in its name ([the bug](../bug-hunt/bugs/tools-in-a-folder-with-a-space.md)).
