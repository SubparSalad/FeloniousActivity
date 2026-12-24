# Resume: watering can cutting the plant

- Status: fixed and tested, pull request and review next. Builds on PR 434 (hint placing), which merges first.
- Decision: the pot's words hang under y 504 (`CHIP_UNDER` in web/closet.js), see docs/to-review/watering-can.md.
- Done: reproduced by touch, build/harvest-tag.test.mjs failed then passed, real taps on can and food pick them up.
- Open: nothing for the developer. Warning text clipped at largest text is filed as its own bug.
- Next: 1. Open PR. 2. One review. 3. Merge after PR 434.
- Risk: the two-pots job also edits web/closet.js; the change here is two lines.
