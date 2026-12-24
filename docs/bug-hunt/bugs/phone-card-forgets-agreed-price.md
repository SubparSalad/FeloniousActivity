In Unreal's phone log, an order you said yes to that ended with no sale, because you sent them away or they gave up knocking, showed today's price on its card instead of the price you agreed. Change your price in between and the old card showed the new number. Each event about an order now says what you agreed (`FEvent::Asked`), and the phone writes that on the card. An order you never said yes to still shows what the bag costs when it ends.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Commit: b7d115377a32
Title: The phone's card forgot the price you agreed on
Page: money

## What was broken

```diff
@@ PhoneLog.cpp @@
! End(Card, How, bTheirPrice ? Event.Amount : AskingPrice(Card, Setup, PricePerGram));
```

This line writes the ending on an order's card. `a ? b : c` means "if `a`, then `b`, otherwise `c`". With a sale or a walk-out the card took the event's amount. With any other ending it took `AskingPrice`, which works the price out from your price per gram right now. The price you had said yes to was never looked at, so changing your price also changed what old cards said.

## What fixed it

```diff
@@ PhoneLog.cpp @@
+ const FCents Asked = Event.Asked > 0 ? Event.Asked : AskingPrice(Card, Setup, PricePerGram);
+ End(Card, How, bTheirPrice ? Event.Amount : Asked);
@@ RegularsModel.cpp @@
+ Event.Asked = Order->AskPrice;
```

`Event.Asked` is the price the selling model kept when you said yes, sent along with the event. It is 0 when you never did, and only then does the phone work today's price out. The event for somebody who got too sick to come is built by hand in another file, so it needed the price put in too. The test's own player expected today's price as well, which is why no test had noticed.
