In Unreal's phone log, an order you said yes to that ends with no sale, because you sent them away or they gave up knocking, shows today's price on its card instead of the price you agreed. Change your price in between and the old card shows the new number. The event that ends the order carries no price, so the log works one out from the price on the phone (`AskingPrice` in `Private/Phone/PhoneLog.cpp`). It is to be fixed with step 5 of the price at the door, which already changes the phone log. The phone's own tests expect the wrong price too (`Asking` in `Tests/PhonePlays.h`), so they have to change with it.

Found: 2026-12-24
Where: game rules
