# The five open save bugs

- **Status:** all five are fixed and tested, with a sixth found on the way. Two independent readers found the code safe to merge, and their smaller points are answered.
- **Heat:** `NewHeat` takes the run's time, and `SaveSim::HeatWhenMissing` is what a save without heat gets.
- **Pot and tray:** once saving has stopped, the look and the view say so (`bNotBeingSaved`), so a guest's PC knows. Ask **Can Harvest** and the tray's **Can Take Harvest** before offering a cut, and **Can Take Product** before offering buds.
- **Journal:** the file layout is now 2. The journal starts with its snapshot's mark, a checksum of what the snapshot holds. Layout 1 is still read. A game from before this refuses a layout 2 save as newer.
- **Door:** the hallway follows **Get Visitors At Door**, asked on Begin Play and on every **On View Changed**. The Visitor Arrived event only plays the knock.
- **Phone:** `PhoneSim` (`Phone/PhoneLog.h`) keeps the newest 60 texts, read marks and endings, and section 4 saves them. **Economy** keeps its save action open while it sends its events, so an order and its text are saved in one go.
- **Decided:** a journal whose mark is itself damaged is still used, because its changes have checksums of their own. A log from before section 4 opens with its open orders only.
- **Checked how:** every new test was seen failing with its fix taken out. The in-editor tests ran on the project's stand-in engine, which is not Unreal.
- **Known, open:** another copy's `Run.fasave.next` still wins over a good save (`docs/bug-hunt/bugs/other-copys-next-file-wins.md`).
- **Waits for Unreal:** the hallway figure (week 15), `BP_Phone` (week 14) and saving switched on (week 20). Run the in-editor save tests there.
- **Follow-ups, not started:** week 33's visitor tree starts everybody in Walking In; version 3 needs a screen word for an order that was called off; the browser prototype could use `PhoneSim`.
- **Open question:** none for the person.
