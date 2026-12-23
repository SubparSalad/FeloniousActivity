A change to the browser prototype would have stopped a run saved in the middle of a haggle from opening: the page would have gone round in circles. A second look caught it before anybody met it. Such a run now opens, and the haggle goes on.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/111
Commit: 91e9f10e5926
Title: A run saved in the middle of a haggle would not open
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
- if (Order != nullptr && !Order->bDoorAnswered)
  {
      Greet(OrderId);

  void FGame::Greet(int OrderId)
  {
      …
-     EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events);
-     Handle(Events);

  void FGame::Handle(const EconomySim::FEvents& Events)
  {
      …
!     UpdateDoor();
```

The first lines are from `UpdateDoor`, which runs when something may have changed at the door. With the door open, it greeted any customer whose order was not yet marked as having seen you. `Greet` asked the selling rules to set that mark, but they refuse once a haggle has begun, and `Greet` never checked their answer. It then called `Handle`, which ends by running `UpdateDoor` again. The mark was still missing, so the three kept calling each other and never finished.

The earlier page had noted down whom it had greeted in a place of its own, so an order in its saves had no mark.

## What fixed it

```diff
@@ Game.cpp @@
+ EconomySim::FEvents Events;
+ if (EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events))
  {
+     Log(SessionSim::DoorAnswered(OrderId));
+     Handle(Events);
      Greet(OrderId);
```

`UpdateDoor` now does the asking itself, and `if` lets the greeting happen only when the answer is yes. `AnswerDoor` says yes only the first time, for a customer waiting at the door, so somebody already haggling is left alone and there is no circle. An automated test keeps a real save from the earlier page, opens it, finishes the haggle and plays two more days.
