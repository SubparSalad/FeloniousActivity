# Age ratings and store rules: working notes

*Paused on 22 December 2026, about half finished. These are notes, not the finished document. It's research, not legal advice.*

Pages were opened on 21 and 22 December 2026, many as stored copies up to three months old and read through a summarizing tool. **Recheck every quote against its page before relying on it.**

## Where this stopped

**Done:** Australia, Russia, Germany, Indonesia, Brazil's 2021 guide, the ESRB and PEGI wording, the closest comparable game, and what Steam's survey says about AI.

**Still to do:**

- Steam: the survey's actual questions about drugs, customer content filters, payment processor rules.
- Other stores: Epic, GOG, itch.io, Microsoft Store, PlayStation, Nintendo, Google Play, Apple.
- Marketing: YouTube, Twitch, TikTok, Reddit, Meta and Google ads.
- AI rules outside Steam: other stores, EU AI Act Article 50, South Korea's AI law, YouTube and TikTok labels.
- Online play: duties that come with chat, voice and community servers, such as the UK Online Safety Act.
- Korea's and Japan's detailed drug criteria, New Zealand, and the drug pages of Brazil's 2025 guide.
- The finished document: recommendations, a checklist per release milestone, and small fixes to the pages listed at the end.

## What it suggests so far

Early conclusions, to be tested by the rest of the research.

1. **Expect the adult rating everywhere.** The nearest comparable game got ESRB Mature 17+, PEGI 18 and R 18+ in Australia. Growing and selling as the core of the game is enough by itself for 16 in Brazil.
2. **The line that gets games refused is a reward for using drugs, not growing or selling them.** That's Australia's rule, and it refused a game for it in July 2026. "The player never uses product, and nothing calms or strengthens them through it" is the most valuable rating decision already made (content rule 3, and [Nerve](../mechanics/09-nerve.md)).
3. **Consequences count.** Germany's reasons for giving GTA 6 an 18 include drugs shown positively and crime shown uncritically. Brazil lists negative consequences for the trafficker or user as a mitigating factor. The arrest, the case file and customers who visibly struggle all help.
4. **The teen prologue needs care.** Brazil lists a child or teenager in unsuitable content as an aggravating factor. Keeping the prologue free of product, dealing and use is the safe version.
5. **"On Steam everywhere" isn't a promise anyone can make.** The comparable game disappeared from Steam in Russia, and Russia's law got stricter in March 2026.
6. **Steam's AI disclosure covers writing, not only art and sound.** Dialogue and other text made with AI and shipped in the game has to be disclosed.

## The closest comparable: Schedule I

| Where | Result | Source |
| --- | --- | --- |
| US (Xbox listing) | ESRB Mature 17+: Violence, Use of Drugs, Language, Simulated Gambling | [Xbox, US](https://www.xbox.com/en-US/games/store/schedule-i-game-preview/9nj383m4k6zl) |
| Europe (Belgian Xbox listing) | PEGI 18. The only descriptor shown is simulated gambling | [Xbox, Belgium](https://www.xbox.com/nl-be/games/store/schedule-i-game-preview/9nj383m4k6zl) |
| Australia | R 18+: "High impact drug themes, interactive drug use and simulated gambling, online interactivity" | [Classification Board](https://www.classification.gov.au/titles/schedule-i) |
| Australia, earlier | Off Australian Steam from 12 May 2025 only because it was unrated. Owners could keep playing | [Vice](https://www.vice.com/en/article/schedule-1-developer-responds-after-drug-dealing-sim-is-banned-temporarily-in-australia), [GamesRadar](https://www.gamesradar.com/games/open-world/schedule-1-has-disappeared-from-steam-in-australia-but-the-dev-behind-the-game-assures-players-it-isnt-banned) |
| Russia | Gone from Russian Steam around 14 May 2025, hours after a report of a drug-propaganda check. Who removed it was never confirmed | [DTF](https://dtf.ru/gameindustry/3766557-kriminalnyj-simulator-schedule-i-ubraly-iz-prodazhi-v-rossii), [Lenta](https://lenta.ru/news/2025/05/14/v-rossii-snyali-s-prodazhi-igru-pro-narkobarona/) |

Its Steam page's mature content text is one plain sentence about "the simplified production, distribution and sale of illegal drugs", plus a note on violence ([Steam](https://store.steampowered.com/app/3164500/Schedule_I/?l=german)). Its player character uses drugs, which ours never does, and it has casino games, which ours would only get in a later update. So its descriptors are the worst case for our Early Access version.

## Rating systems

### United States: ESRB

From the [ratings guide](https://www.esrb.org/ratings-guide/):

- **Drug Reference:** "Reference to and/or images of illegal drugs". **Use of Drugs:** "The consumption or use of illegal drugs".
- **Simulated Gambling:** "Player can gamble without betting or wagering real cash or currency."
- **Mature 17+** is "generally suitable for ages 17 and up". **Adults Only 18+** mentions prolonged intense violence, graphic sexual content and gambling with real money. Drugs aren't in that list.
- There's no descriptor for crime. "Users Interact" is a notice for online play and doesn't change the rating.

With no player use, Drug Reference is likely. Use of Drugs depends on what customers do on screen (a guess).

### Europe: PEGI

- The label page says illegal drug use can appear at 16, and that glamorising drug use or simulated gambling belongs at 18 ([PEGI](https://www.pegi.info/what-do-the-labels-mean)).
- An old but detailed handbook gives the reasoning: 16 for illegal drug use in any circumstances and for crime with no negative consequences ("crime pays"); 18 for "detailed descriptions of techniques that could be used in criminal offences" and for drug users who succeed because of it ([2007 handbook](https://dera.ioe.ac.uk/8338/3/PEGIHandbook2007.pdf)). The current questions weren't found.
- New in June 2026: paid random items are at least 16, time-limited paid offers 12, NFTs 18, punishing players for missing a day 12, and **online play with no way to block or report is 18** ([Reed Smith](https://www.reedsmith.com/articles/pegi-launches-interactive-risk-categories-overhauls-age-ratings-for-loot-boxes-in-game-spending-and-communication-features/), [PEGI slides](https://better-internet-for-kids.europa.eu/sites/default/files/2026-06/PEGI%2025th%20June.pdf)). Co-op voice and community servers need mute, block and report either way.

### Germany: USK

- Steam has hidden games with no German rating since 15 November 2024. Steam's own survey can give one. A USK rating may be entered only if USK reviewed that exact version, and ratings from other stores' forms don't count ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/germany?language=german)).
- USK's criteria look at whether drugs are shown as improving performance or bringing success, and check real drug names and icons "especially" ([criteria, section 4.15](https://usk.de/wp-content/uploads/2022/12/USK-Leitkriterien-2022-1.pdf)). Invented products help here. Cannabis is real, so it counts.
- Its reasons for rating GTA 6 at 18 in October 2026: drastic violence, drugs shown positively or often, and criminal acts shown uncritically or played down ([GameStar](https://www.gamestar.de/artikel/gta-6-ab-18-usk-gruende,3461297.html)).

### Australia

- The [2023 guidelines](https://www.infrastructure.gov.au/sites/default/files/documents/guidelines-for-the-classification-of-computer-games-2023-may2023.pdf) at R 18+: "Drug use related to incentives and rewards is not permitted", and interactive drug use that is "detailed and realistic" isn't either. A game is refused for "detailed instruction or promotion in matters of crime or violence" or for promoting drug use. Simulated gambling is R 18+ only.
- **Halloween: The Game** was refused in July 2026 because smoking a joint gave the player an advantage ([Press Start](https://press-start.com.au/news/playstation/2026/08/14/halloween-the-game-classification-board-statement/), [Refused Classification](https://www.refused-classification.com/censorship/game/banned-20/)).
- Older refusals over drugs were often fixed by an edit or a review: Fallout 3, State of Decay, Wasteland 3 and Saints Row IV changed; We Happy Few, RimWorld, Disco Elysium and Katana Zero won a second look ([list](https://en.wikipedia.org/wiki/List_of_banned_video_games_in_Australia)).
- **Fees:** A$1,210 (Level 1) or A$890 (Level 2), A$2,460 if the Board needs a demonstration, A$420 more for priority ([fees](https://www.classification.gov.au/for-industry/apply-for-classification/classify-computer-game)). The comparable game went through as Level 2.
- **A cheaper route to check:** *accredited classifiers* can rate games from G to R 18+. Training, exam and submissions are free, and anyone 18 or older can enrol ([accredited classifiers](https://www.classification.gov.au/for-industry/accredited-classifiers)). Not verified: whether someone living outside Australia qualifies.
- One decision covers every platform if the game is the same ([classify once](https://www.classification.gov.au/for-industry/classify-once)). Updates that add levels, characters or modes are exempt unless they're likely to change the rating ([modifications](https://www.classification.gov.au/for-industry/exemptions-and-modifications/modifications)). Cooked products, prison and gambling are the updates to check.
- Steam hides R 18+ games from Australian accounts that haven't passed an age check, in force from 9 September 2026 ([ScreenHub](https://www.screenhub.com.au/news/industry-news/steam-age-verification-eased-in-australia-provided-youre-a-long-time-user-2710755/)).

### Brazil

The 2021 [audiovisual guide](https://www.gov.br/mj/pt-br/assuntos/seus-direitos/classificacao-1/paginas-classificacao-indicativa/CLASSINDAUDIOVISUAL_Guia_27042022versaofinal.pdf) is the clearest of all on growing and selling:

| Age | What triggers it |
| --- | --- |
| 14 | Implied use, or a character describing use or trafficking |
| 16 | **Production or trafficking at any stage, from planting to sale**; illegal drug use; persuading someone to use |
| 18 | Glorifying drug use |

- **Lowers it:** negative consequences for the trafficker or user, low importance to the story, a humorous or fantasy setting.
- **Raises it:** interaction, high importance to the story, a child or teenager involved, crime or drugs shown as paying off.

A 5th edition came out in 2025 ([PDF](https://www.gov.br/mj/pt-br/assuntos/seus-direitos/classificacao-1/classind-audio-visual-2025-vs-10-nova-faixa.pdf)). Its drug pages couldn't be read yet.

### South Korea

- The board that rated GTA 6 in October 2026 said it had no grounds to refuse a game over crime or drugs. The near-refusal was about nudity, and the result was adults only ([Inven Global](https://www.invenglobal.com/articles/28517/gta6-came-close-to-rating-refusal-in-korea)).
- The state board asks Steam to block an unrated game when it both supports Korean and couldn't pass a Korean review ([Yonhap, January 2024](https://v.daum.net/v/20240112070019945)). So a Korean translation changes the risk.
- On the Microsoft Store, a 19+ result is blocked until a Korean certificate is uploaded ([Microsoft](https://learn.microsoft.com/en-us/gaming/game-publishing/concepts/age-ratings-guidance)).

### Japan

CERO groups narcotics, crime and illegal gambling under antisocial acts, and gives no rating to content above its limit ([CERO](https://www.cero.gr.jp/en/smarts/index/17/)). The limits themselves aren't on that page. On the Microsoft Store, trailers and demos for 18+ games aren't allowed in Japan ([Microsoft](https://learn.microsoft.com/en-us/gaming/game-publishing/concepts/age-ratings-guidance)).

### Indonesia

Steam says it "may no longer be able to display games" without a valid rating "in the near future". Its own survey can give one, and ratings from other stores' forms must not be entered ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/indonesia)). Drug content sits at 18+, while real-money gambling and pornography are refused ([Wikipedia](https://en.wikipedia.org/wiki/Indonesia_Game_Rating_System)). The government paused its own system on 17 April 2026 and said no games were blocked ([Bisnis](https://teknologi.bisnis.com/read/20260417/101/1967406/sistem-rating-igrs-ditunda-sementara-komdigi-tidak-ada-blokir-game)). Not checked: whether it has restarted.

### Russia

From 1 March 2026 the law has a wider definition of drug propaganda, a warning and an 18+ mark for artistic works, and fines up to 1.5 million rubles. The page doesn't mention games ([explainer](https://mmdc.ru/blog/2026/03/24/propaganda-narkotikov-v-smi-i-internete-rasskazyvaem-chto-izmenilos/)). Don't count on Russian sales, even with a Russian translation.

### Elsewhere, from Microsoft's country guide

New Zealand follows Australia. Saudi Arabia joined the shared IARC form in 2026. Taiwan needs its rating registered ([Microsoft](https://learn.microsoft.com/en-us/gaming/game-publishing/concepts/age-ratings-guidance)). IARC is the free form that phone and console stores share. Nothing found so far says Steam uses it, and Steam's pages for Germany and Indonesia say not to enter IARC results.

## Steam

- The [content survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey) produces the regional ratings, and official ones can be entered next to them. Everything adult in the uploaded builds must be declared, even if players can't reach it. After approval, answers change only through Steam Support, so each update that adds a new kind of content needs time for that.
- The [list of banned content](https://partner.steamgames.com/doc/gettingstarted/onboarding) doesn't name drugs. It does include content that's unlawful where it's sold, content that exploits children, crypto and NFTs, and anything that breaks payment processors' rules.
- **AI:** since January 2026 the survey covers content "that ships with your game", including "artwork, sound, narrative, localization, etc." AI tools used only to work faster are "not the focus" ([GamingOnLinux](https://www.gamingonlinux.com/2026/01/valve-tweak-steam-ai-disclosure-form-for-developers-to-clarify-its-for-content-consumed-by-players/)). Anything AI makes while the game runs also needs its guardrails described.

## Pages to fix when this is finished

- [Content rules](../content-rules.md): "on Steam everywhere" needs the Russia caveat, and the expected ratings can now cite evidence: a harsher game got ESRB Mature, PEGI 18 and R 18+.
- [Steam store page draft](../marketing/steam-store-page.md): "Nothing AI-made is in the game today" doesn't match Steam's wording, because AI-written dialogue and text count as narrative.
- [Docs index](../README.md): reword this page's row, which says the notes are unfinished.

## Leads not opened yet

- **Marketing a cannabis game in 2019:** Weedcraft Inc's videos lost their ads and Facebook limited its promotion ([Engadget](https://www.engadget.com/2019/04/12/weedcraft-youtube-facebook-ads-legal-marijuana-violence/), [Vice](https://www.vice.com/en/article/facebook-and-youtube-clamped-down-on-weedcraft-inc-a-game-about-selling-weed), [TechCrunch](https://techcrunch.com/2019/04/15/chilly-reception-for-marijuana-tycoon-game-shows-games-industrys-backwards-stance-on-drugs/), [Kotaku](https://kotaku.com/advertising-a-game-about-weed-is-hard-1834060307)). From headlines only.
- **Age checks by country and store:** [Devrunners' guide](https://devrunners.com/blog/game-store-age-verification-guide), read once, to be compared with official pages.
- **Steam mislabeling a PEGI 12 game:** [GamesRadar](https://www.gamesradar.com/au/games/this-has-been-the-most-humiliating-and-surreal-experience-in-20-years-of-game-making-dev-pleads-with-valve-as-steam-brands-his-pegi-12-game-as-pornography/).
- **More drug games:** Drug Dealer Simulator 1 and 2, Weed Shop 3, Cartel Tycoon, and Weed Firm on phones.
- **Bans by country:** [Wikipedia's list](https://en.wikipedia.org/wiki/List_of_banned_video_games_by_country).
