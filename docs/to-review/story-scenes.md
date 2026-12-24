# To review: playing the written scenes, on the PC

The rules are in `Plugins/FeloniousSim` (`Story/ScenePlayer.h`, and `OpenUp` in `Story/LinePicker.h`). Nothing you
can see changes yet. Work carries on with these picks, so nothing waits on this.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| A text is waiting for your answer and something else happens | **Everything else still plays,** and the text keeps its buttons. Somebody at the door or on a live call does wait for you | An unread text shouldn't stop the door, or an ending | **One at a time:** nothing else plays until you answer |
| A scene's OnlyIf isn't true when its event happens | **It gets another chance** the next time the event happens | Plumber's strain texts wait for a morning after your first harvest | **Gone for good** |
| You close the game in the middle of a scene | **It goes on from the same line** | Nothing is said twice or skipped | **Start the scene again** |
| Which hours are "late" and "the record is playing" | **The game hands them in.** The browser game had 9 PM and 6 to 10 PM | No PC data table holds them yet | **Rows in `DT_GameRules`,** added when the door is built |

Not built yet, and needed before it shows on screen: the Unreal component that loads the tables and sends the
events, the phone and door screens, the waits between lines (such as Mom's text an hour after her call), stopping
other scenes once an ending starts, keeping a turned-down question (`Denise_Offer`, `Denise_Job`) open for another
day, and leaving `MoveUp_HintPlumber` out of a run with no last day (the player can do it; nothing asks it to yet).
