On the PC, starting a new run without opening the level again leaves the old run's texts and open cards on the phone.
Nothing in the game does that yet, but a Blueprint can call `StartNewRun` on the money side a second time. The place to
fix it is there, in `EconomyComponent.cpp`: tell the phone a new run began, so it can empty its log. Read from the
code, not seen on screen.

Found: 2026-12-30
Where: game rules
