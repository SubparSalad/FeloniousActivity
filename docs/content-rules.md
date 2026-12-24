# Content rules

Realism goes into the systems, never into real-world instructions. These eleven rules keep Felonious Activity on Steam in as many countries as possible and on course for an R 18+ rating in Australia, the strictest big market. Expected ratings: R 18+ in Australia, PEGI 18 in Europe and ESRB Mature 17+ in the US, which is what the three closest games hold. Russia can't be counted on: Schedule I left Steam there in 2025. The evidence, country by country, is in [age ratings and store rules](research/age-ratings-and-stores.md).

Check every feature, asset, line of dialogue and data entry against this list before it's committed. The background and sources for each rule are in the [design doc's realism line](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y).

## The rules

1. **Plants are deep and real.** Genetics, climate, pests, harvest timing and curing behave like the real thing. The game teaches its own systems, not a real-world grow manual. The test: nobody could put the game down and follow its words, step by step, to grow a real plant. What a plant is and does is fine, and so are the game's own numbers. A real grower's recipe isn't (amounts, mixes, temperatures, lamp distances, product names, day-by-day schedules), nor is a tips page that reads apart from the story, nor saying anywhere that the game teaches growing. [Why](research/laws-and-legal-protection.md#the-real-risk-growing-instructions).
2. **Cooked products use fictional chemistry.** Invented compounds, equipment and steps. The authentic feel comes from heat, timing, hazards and visuals. No real reagents, steps or quantities appear in the game, the docs, the guides, the code or commit messages.
3. **Drug use never pays.** The player never gains a stat, perk or advantage from using product. The recommendation is no player use at all, with customers using off screen. This is the rule that gets games refused in Australia, and an invented drug doesn't excuse it.
4. **Gambling uses game money only.** Nothing bought with real money can be staked, and nothing cashes out.
5. **Adults only.** The main character is 18 or older, and no minors buy, sell or carry.
6. **The world is fictional.** A fictional county, police agencies, brands and gangs. Cannabis strains are the exception: they are real ones, with their real parents, smells and reported effects, and no seed company's name or logo.
7. **No crypto, NFTs or real-money trading.**
8. **Get rated before launch.** Complete Steam's content survey before the store page goes live, and get an Australian rating before the public demo.
9. **Disclose AI content.** Steam's content survey says what AI made that players see, read or hear, writing included. If NPCs use live AI dialogue, the survey describes it, with its guardrails.
10. **Tactics and hiding spots stay at news level.** Police tactics, street tactics and compartments work as mechanics the way news reports describe them, never as a real-world how-to.
11. **Nobody pays to be in the game.** No sponsorship, paid placement, gifts or affiliate links from anybody who sells cannabis, seeds or growing gear, and no links to such sellers from the game, its pages or its videos. A paid mention turns a story into an advert, and several countries ban adverts for cannabis. [Why](research/laws-and-legal-protection.md#real-strain-names).

## Checklist for a new feature

Copy this into the pull request or commit notes for anything that adds content.

- [ ] Nothing in it works as real-world instructions (rules 1, 2 and 10)
- [ ] The player gains nothing from using product (rule 3)
- [ ] Any betting uses game money only, with no cash-out (rule 4)
- [ ] Everyone who buys, sells or carries is an adult (rule 5)
- [ ] Names, brands, agencies and places are invented, and cannabis strains are real (rule 6)
- [ ] No crypto, NFTs or real-money trading (rule 7)
- [ ] Anything AI made that players see, read or hear, and any live AI dialogue, is noted for the Steam content survey (rule 9)
- [ ] Nobody paid, gave or was promised anything to be named, shown or linked (rule 11)
