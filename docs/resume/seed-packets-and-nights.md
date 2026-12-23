Status: part 1 (night rules, closet, retuned Rent Party) built, reviewed and in its pull request; parts 2 and 3 next.
Frozen decisions touched: Growing (broken nights version 3, Rent Party's height and hardiness).
Decisions: docs/to-review/seed-packets-and-nights.md. Numbers of the cut kept as designed: they measure 10.9 to 16.3% for the first two nights.
Done: PlantModel (light from the room, first night's count, slower buds, long days, leaf and hairs), DaySim::FCloset saved in the Day section, two DT_PlantRules columns, BrokenNightsTests.cpp, Unreal's Let Room Light In and fa.RoomLight.
Open questions: none.
Next 1: part 2: DT_GameRules columns for the second packet (day 3, noon, two seeds, the timer with it), RentParty's slice in DT_Seeds.
Next 2: part 3: DT_GeneticsRules row GrowersCut, seeds true to their packet, one call an hour that seeds a plant from its own open flowers.
Next 3: two weeks at the real prices (first slow sale by day 10, both rents paid), then the dollars in perfect-weed-simulator.md.
Risks: DT_GameRules columns can collide with pull request 268; the Unreal lines are not compiled here; Rent Party's journal line in DT_Barks ("Gets sick if you look at it wrong") is no longer true and belongs to the teaching lines.
