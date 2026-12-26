# To review: jumping and using things in the studio (26 December 2026)

Each pick is easy to change. The code is in `Source/FeloniousActivity`; the level's wiring is `wire()` in `Tools/build-studio-level.py`.

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| The first things to use | Closet door, ceiling light switch, grow lamp, peephole, front door, the pot | They fill the room and start the seed-to-sale loop with rules FeloniousSim already tests | Sink and tap, fridge, cash jar or phone first |
| One key | E on whatever the dot is on; no inventory | Nothing to learn, and it maps to one tap on a phone later | Pick up the soil bag, seed packet and can, and carry each to the pot |
| Front door | Opens 8 degrees, as far as the chain | You can't walk into a hallway that isn't finished, and trading through the chain is the design | Open it fully |
| Ceiling light | Works now, though [the studio layout](../level/studio-layout.md) planned the switch for version 5 | The switch was already on the wall | Leave it dead until version 5 |
| Jump | About 45 cm (`JumpSpeed=300` in `Config/DefaultGame.ini`) | Unreal's own 90 cm jump puts your head in the ceiling | Higher, or a bigger jump outdoors only |
| Plant speed | 5 real seconds is one game hour: a seedling in seconds, ripe in minutes | A playtest can see it grow. Speed is a game choice | The 15-minute day, once the day's clock is in |
| Watering | Each E pours a quarter of the pot | Four pours fill an empty pot; too many and it shows "soaked" | Hold E and pour from the can |

Not built yet: harvest (the ripe plant only says it is ripe), sleep, and visitors at the door.
