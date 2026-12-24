# To review: the command that scores the browser game

The command and what it measures are on [the quality page](../browser/mobile-quality.md#how-the-score-was-taken). These are the choices
made on the way. Work carries on with the picks, so nothing waits on this.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| Lines a machine can't judge | **The page keeps what the last person wrote,** and the command counts them apart as "not measured" | A guess isn't a score, and a person's look isn't worth nothing | **Count them all as not passed** until somebody looks again: a lower number that says less |
| The scale's beep (S3) | **It may keep one pitch.** Every other sound you hear often changes a little each time | A real scale beeps the same every time | **Vary the beep too:** one number in `web/sound-picks.js` |
| A browser that crashes in the middle of a pour or a lamp drag (V1) | **Doesn't fail the line.** The command says what is lost: the last pour, or the lamp's last move | The line is about closing and reloading, and those lose nothing. A crash gives the game no warning | **Fail it,** and save after every command, which costs the phone a little work each time |
| The goal strip switched off in Settings (F5) | **Doesn't fail the line,** though the goal is then written nowhere | It's the player's own switch, and it goes back on | **Fail it** until the pause card shows the goal too |
| A tap during the fade to black (M5) | **Fails the line.** The game drops a tap while the screen is dark, for a third of a second | The line says a tap during any movement | **Leave fades out,** because there's nothing on screen to tap |
| Is a low score an error? | **No.** GitHub doesn't run the full score, only a quick test of its bookkeeping | It takes 12 minutes and needs the pictures, which GitHub's checks don't fetch | **Run it every night on GitHub:** more minutes, and the pictures count against the free download allowance |
| When does a press "show" (T2)? | **At the first change of the thing you press.** If it doesn't change, when what it opens is there | That's what a thumb notices | **Always wait for what it opens:** a slower number, which L6 measures already |
| How long does a card take to slide in (M4)? | **The time the game itself gives the movement,** once film shows that it moves | The last bit of a slide is too small to see on film, so film alone says it's shorter | **Film alone:** cards would seem to arrive too fast |
