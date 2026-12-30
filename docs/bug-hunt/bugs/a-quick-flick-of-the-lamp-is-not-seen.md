In the PC room, the plant only looks at the lamp as each game hour ends. Switch it on in a flowering plant's night
and off again before the hour is out, and the night counts as whole, where one a moment longer breaks it. A game
hour is a few seconds on the room's test clock. The place to fix it is `PlantGrowthComponent.cpp`: when `SetLamp`
takes the lamp from off to on, after the plant has been told about its lamp once, remember that for the hour. In
`AdvanceGameHours`, give a remembered hour that reads dark a trace of light (an intensity of 0.001), then forget it.

Found: 2026-12-30
Where: game rules
