# Resume: price haggling

**Status (24 December 2026): done.** All the steps of [the price at the door](../mechanics/16-the-price-at-the-door.md) are built. Steps 7 to 11 merged in pull request 463.
**Decisions:** the developer picks the price of a bag that's off as it's handed over (card, 22:59 UTC). The other picks are in [To review](../to-review/price-haggling.md).
**Where it is:** `Economy/Haggle` and `EconomyModel`; `core/Game.cpp` (`reply`, `offer N weighed`), `GameView.cpp`, `web/parts/haggle.js`, `web/phone.js`; tests `HaggleLaterTests` and `haggle.test.mjs`.
**Check Unreal code here with** `python3 Tools/check-unreal.py` (stand-in headers, so the editor still has the last word).
**Left over, a job of its own:** the browser's price lesson (`core/Lessons.cpp`) should come when the harvest is ready to sell.
