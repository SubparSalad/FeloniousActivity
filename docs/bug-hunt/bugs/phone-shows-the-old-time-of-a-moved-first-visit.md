On the PC game's phone, say yes to the very first order less than an hour before the visit, and the customer comes
later than the card says. After loading, the card also leaves its text and hangs under an empty entry of its own. It
can't happen yet: it needs rules that bring the first visit forward (`FirstVisitHoursAfterText`, 2 in the `Phone` row
of the game rules), and the room plays by `VersionOne`, where it is 0. The place to fix it is `PhoneComponent.cpp`:
after a yes, copy the order's visit time onto its open card, then save. Seen in the rules with that number set to 2,
not on screen.

Found: 2026-12-30
Where: game rules
