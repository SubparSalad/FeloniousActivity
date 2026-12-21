# Content rules

Realism goes into the systems, never into real-world instructions. These ten rules keep Felonious Activity on Steam everywhere and on course for an R18+ rating in Australia, the strictest big market. Expected ratings: R18+ in Australia, PEGI 18 in Europe and ESRB Mature 17+ in the US (the ESRB rating is an estimate).

Check every feature, asset, line of dialogue and data entry against this list before it's committed. The background and sources for each rule are in the [design doc's realism line](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y).

## The rules

1. **Plants are deep and real.** Genetics, climate, pests, harvest timing and curing behave like the real thing. The game teaches its own systems, not a real-world grow manual.
2. **Cooked products use fictional chemistry.** Invented compounds, equipment and steps. The authentic feel comes from heat, timing, hazards and visuals. No real reagents, steps or quantities appear in the game, the docs, the guides, the code or commit messages.
3. **Drug use never pays.** The player never gains a stat, perk or advantage from using product. The recommendation is no player use at all, with customers using off screen.
4. **Gambling uses game money only.** Nothing bought with real money can be staked, and nothing cashes out.
5. **Adults only.** The main character is 18 or older, and no minors buy, sell or carry.
6. **The world is fictional.** A fictional county, police agencies, brands and gangs.
7. **No crypto, NFTs or real-money trading.**
8. **Get rated before launch.** Complete Steam's content survey and get an Australian rating before release.
9. **Disclose AI dialogue.** If NPCs use live AI dialogue, the Steam content survey describes it, with its guardrails.
10. **Tactics and hiding spots stay at news level.** Police tactics, street tactics and compartments work as mechanics the way news reports describe them, never as a real-world how-to.

## Checklist for a new feature

Copy this into the pull request or commit notes for anything that adds content.

- [ ] Nothing in it works as real-world instructions (rules 1, 2 and 10)
- [ ] The player gains nothing from using product (rule 3)
- [ ] Any betting uses game money only, with no cash-out (rule 4)
- [ ] Everyone who buys, sells or carries is an adult (rule 5)
- [ ] Names, brands, agencies and places are invented (rule 6)
- [ ] No crypto, NFTs or real-money trading (rule 7)
- [ ] Any live AI dialogue is noted for the Steam content survey (rule 9)
