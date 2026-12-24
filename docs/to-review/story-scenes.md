# To review: playing the written scenes, on the PC

The rules are in `Plugins/FeloniousSim` (`Story/ScenePlayer.h`, and `OpenUp` in `Story/LinePicker.h`). Nothing you
can see changes yet. Work carries on with these picks, so nothing waits on this.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| A text is waiting for your answer and somebody knocks | **Both stay open,** each where it was | An unanswered text shouldn't stop the door | **One at a time:** nothing else plays until you answer |
| A scene's OnlyIf isn't true when its event happens | **It gets another chance** the next time the event happens | Plumber's strain texts wait for a morning after your first harvest | **Gone for good** |
| You close the game in the middle of a scene | **It goes on from the same line** | Nothing is said twice or skipped | **Start the scene again** |
| Which hours are "late" and "the record is playing" | **The game hands them in.** The browser game had 9 PM and 6 to 10 PM | No PC data table holds them yet | **Rows in `DT_GameRules`,** added when the door is built |

Not built yet, and needed before it shows on screen: the Unreal component that loads the tables and sends the
events, the phone and door screens, stopping other scenes once an ending starts, and keeping a turned-down question
(`Denise_Offer`, `Denise_Job`) open for another day.
