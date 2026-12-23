# Resume: fix what the third play test found

**Status (23 December 2026):** all 17 bugs, the two older ones and Lenny's "loyal customer" fixed. Part 1 (goal strip, money pill, unread texts, seal) is pull request 280; part 2 (rules and end-of-day lines, closet, trimming, small screens, pressable labels) follows it.
**Decisions:** what was picked, and what is left for the developer, is in [the review list](../to-review/play-test-3.md). The price is fixed at the knock, in the order's own saved price, so the save format didn't change.
**Next 3 actions:** 1. merge part 2 once its checks pass. 2. update the private play page from main, after checking its live version. 3. the daily play checks each fix by hand.
**Open questions:** the "yours to decide" half of the review list.
**Risks:** other threads change `goals.js`, `room.js`, `closet.js` and `Game.cpp`; merge `main` before merging. The scripts that press every label are in the project folder, `prototype-checks/play-test-3/` (`labels.cjs`, `repro.cjs`, `evict.cjs`).
