# Open two-player and later-version bugs (thread "Fix the open two-player bugs")

- **Status:** five fixes plus what four reviewers found, on `claude/project-thread-6jfmt2`; pull request next, merge when GitHub's checks pass.
- **Decisions:** one offer at a time (`AnswerFirst`) instead of bag ids. An arrest with somebody home keeps the served customer and today's orders already texted, and doesn't scare those customers off (`bSomebodyStillHome`, an assumption the developer can reverse; jar, bags, rent and hold-offs still shared). Nobody takes a sample while sick-to-be or remembering a bad batch (about 75 days). The scale pan settles on every grab and in `ReadPan`. After eviction nothing changes a regular.
- **Done:** failing test, then fix, for each; docs, bug files, change notes; second read by Opus, two attackers, one run of the other checks (browser game tests pass with Emscripten).
- **Open:** who pays for an arrest (stage 3). An arrest before the day's texts go out still loses that day's orders. Nothing in the game sets `bSomebodyStillHome` yet. The browser page shows the raw pan (`GameView.cpp:147`, `Game.cpp:580`): switch to `ReadPan` when drying reaches it.
- **Next 3:** 1. Merge when checks pass. 2. Tell "Play the demo with friends" what is in and what is weak. 3. The hand-over in Unreal must keep a haggled bag out of `FHoldings::Bags`.
- **Risks:** nothing tried in Unreal or with a real second player.
