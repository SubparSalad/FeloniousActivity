On the PC game, with `bDiscountTries` switched on, a haggle left unanswered can end in a sale inside the selling rules,
and nothing takes the bag out of the room: you would keep both the cash and the bag. It cannot happen now, as the rules
row the room uses has it off and no Haggle Rules row is set. Before switching it on, hand the bag over in
`HaggleComponent.cpp` when the open haggle's order reports a completed sale. Read from the code, not seen on screen.

Found: 2026-12-30
Where: game rules
