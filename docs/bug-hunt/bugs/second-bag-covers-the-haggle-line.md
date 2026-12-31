On the PC game, if the other player offers a bag while somebody is deciding a haggle, "Somebody is still waiting for an
answer." replaces the customer's line on the chooser's screen for a few seconds. The price stays on the panel, so nothing
is lost. The place to fix it is `HandBag` in `DoorVisitsComponent.cpp`: show that refusal only to the player who offered
the bag. Read from the code, not seen on screen.

Found: 2026-12-30
Where: game rules
