In the PC room, once a plant's male flowers have opened, `fa.Nights` still only speaks of the slowdown from full
night trouble. It can say the buds grow at 60% when they grow at about 39%, and after a whole night it mentions no
slowdown though they stay at 65% until harvest. The words come from `DebugDescribeNights` in
`PlantGrowthComponent.cpp`, which should add the `OpenMaleFlowersBudGrowth` share.

Found: 2026-12-30
Where: game rules
