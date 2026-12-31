On the PC game's phone, a text you hadn't read when you quit lights the phone after loading, but it never buzzes
again. The place to fix it is `LoadSave` in `PhoneComponent.cpp`: it only turns the light on, and should call
`DaySim::WokeUp`, as `DayModel.h` asks of a save that keeps only the light, and buzz if that says so. Read from the
code, not seen on screen.

Found: 2026-12-30
Where: game rules
