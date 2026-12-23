The browser game runs better on old phones. In a test that plays a slow phone and connection, the title screen
comes in 2.6 s instead of 3.8 s, and waiting at the table no longer keeps the processor busy almost half of every second: the ring that
points at the next thing now fades as one piece. A new check, part of `bash Tools/test-prototype.sh`, fails when
the download before the title screen, the wait for it, or the pictures and sounds grow past a budget.

Players: the game starts sooner on a slow phone or connection, and drains less battery.
