# Resume: ads and visitor counts

- **Status:** research done, in docs/research/ads-and-visitor-counts.md. On hold by the owner's word (23 December 2026): get the groundwork ready, go later. No account made, nothing online. Groundwork steps 1 (web/online.js), 4 (web/privacy.js and docs/legal/privacy-notice.md), 6 (Tools/package-web.sh, Tools/prototype/website.json) and 7 (docs/marketing/phone-game-page.md) are done, everything off. The pieces of steps 2 (web/adspot.js), 3 (web/count.js) and 5 (web/age.js) are built and tested, and not in the game yet.
- **Decisions:** the owner picked free, a link to the PC game, and real ads, then "own website, count, then Google ads" (both 23 December 2026). My smaller picks are in docs/to-review/ads-and-visitor-counts.md.
- **Done:** ad companies, game sites, counters, hosting, privacy and earnings, with the quoted rules found again on the live pages.
- **Open:** the owner reads the page's words; its pictures are taken again when the rendered look is in. When to go public. That needs the quality bar and the owner's yes.
- **Next 3,** once the coordinator says web/main.js is free (tried out in a copy of the game on 24 December 2026; the lines are in the project's files, website-pieces/main-js-lines.diff):
  1. **Age:** `screens.age`. At boot, in `quit()` and in `follow()`, show it and not the title while `due()`.
  2. **Ad spot:** `screens.adspot`. `wake()` shows it first while `due(view)`, and Close calls `wake()` again. `follow()` has to take it down once it's morning, or the player is stuck on it. `comeBack()` treats it like the summary.
  3. **Counter:** `allowed` is `settings.mayCount() && !screens.age.due()`, so nothing is counted before the Yes. `opened(…)` in `show('title')`, with the days `welcome()` will count, never 0 for a returning player, and in `welcome()`. Straight after that one, `note('played', view.book)`, and nowhere else. Then `harvested()`, the cue `Cash`, and awake to summary or evicted in `take()`.
- **Risks:** Google may refuse the theme; going public waits for the quality bar and the owner's yes; rules change, so read them again before signing up.
