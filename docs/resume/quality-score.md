# Resume: score the browser game with one command

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (24 December 2026):** built: `Tools/prototype/build/quality.mjs`, with its measures in `build/quality/`. It scores 63 of the 79 lines on [the quality page](../browser/mobile-quality.md) and writes them there with `--write`.
**Decisions:** never guess (null means "a person has to say"); the page is the record of the last score; parts that time things run alone. The rest is in [the review list](../to-review/quality-score.md).
**Done:** a pretend phone without Playwright (`phone.mjs`), a robot that brings the game to any moment (`stages.mjs`), six measuring files, each shown to say both pass and fail on broken and mended copies of the game, and a test of the bookkeeping (`quality.test.mjs`).
**Since then:** F6 passes: the strip has [two rescue lines](../browser/mobile-game.md#the-two-rescue-lines) for a hanging or overripe plant. F4 passes: a quiet room has [thoughts](../browser/mobile-game.md#thoughts-in-a-quiet-room), and bigger ideas that change the balance are in [the review list](../to-review/quiet-stretches.md).
**Open questions:** none that block.
**Next 3 actions:** 1. the daily play test runs it with `--write`. 2. a job that lands runs it with `--only` for its own lines. 3. measure on a real phone what this can't: L5, U8, X6 and S7.
**Risks:** a rebuilt screen can move what a measure looks for. Then the measure says it broke, and the command answers 1. L4, L6 and T2 sit close to their limits, so a busy computer can flip them: run nothing beside it.
