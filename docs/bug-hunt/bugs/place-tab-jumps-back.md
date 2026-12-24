Press a place's tab just as the room finishes sliding to another place, and the lit tab jumps back to the place before for about 0.4 seconds, then forward again. The room itself goes the right way. A timer waits 90 thousandths of a second after the last movement and then lights the tab of the place the room stands at, even when a newer press is already under way (`web/room.js`, the `scroll` listener). Seen with presses 330 and 360 thousandths of a second apart.

Found: 2026-12-24
Where: browser prototype
