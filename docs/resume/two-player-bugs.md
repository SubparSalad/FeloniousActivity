# Open two-player and later-version bugs (thread "Fix the open two-player bugs")

- **Status:** five fixes written, checked and on `claude/project-thread-6jfmt2`; testing and review next, then one pull request.
- **Decisions:** one offer at a time (`AnswerFirst`) instead of bag ids; an arrest with somebody home keeps the served customer and tonight's order (`bSomebodyStillHome`, an assumption the developer can reverse; jar, bags, rent and hold-offs still shared); nobody takes a sample while sick-to-be or remembering a bad batch; scale pan settles on every grab and `ReadPan`.
- **Done:** failing test then fix for each; docs and bug files.
- **Open:** who pays for an arrest (stage 3); nothing in the game sets `bSomebodyStillHome` yet.
- **Next 3:** 1. Merge main, run the tests. 2. Helpers attack, test and review. 3. Pull request, merge when checks pass.
- **Risks:** nothing tried in Unreal; drying thread ("Make drying and curing matter") was told about the `TakeFromPan` signature.
