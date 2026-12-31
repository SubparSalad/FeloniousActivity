On the PC game, if the offered bag stopped being there to hand over while a haggle was open, the choice would close but
the order would stay haggling. The customer would take no other bag until the door was shut or their wait ran out. The
place to fix it is `TickComponent` in `HaggleComponent.cpp`: put the order back to waiting at the door, with the offer
cleared, as `SaveSim::BeforeTheOffer` does. No normal way to get there is known. Read from the code, not seen on screen.

Found: 2026-12-30
Where: game rules
