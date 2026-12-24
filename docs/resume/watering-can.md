# Resume: watering can cutting the plant

- Status: fixed, tested and reviewed. Builds on PR 434 (hint placing), which merges first.
- Decision: the pot's words hang under y 504 (`CHIP_UNDER` in web/closet.js) and are touched under every other thing, see docs/to-review/watering-can.md.
- Done: reproduced by touch, build/harvest-tag.test.mjs failed then passed, real taps on can and food pick them up.
- Open: nothing for the developer. Warning text clipped at largest text is filed as its own bug.
- PR 438, reviewed once (one case left, holding food at largest text: fixed). Next: merge after PR 434.
- Risk: the two-pots job also edits web/closet.js; the change here is two lines.
