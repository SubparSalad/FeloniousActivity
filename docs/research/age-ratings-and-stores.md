# Age ratings and store rules: where this game can be sold

*Researched on 21 and 22 December 2026. This is research, not legal advice. Before money or a launch date depends on an answer here, ask the rating office, Valve or a lawyer.*

**The short version.** A game about growing and selling drugs can be sold in most big markets, as an adults-only title. The three closest games all hold the same ratings: ESRB Mature 17+ in the US, PEGI 18 in Europe and R 18+ in Australia. Selling drugs isn't what gets a game refused. **Rewarding the player for using them is**, and our rules already forbid that. Four things still need care:

- the teen prologue
- an Australian rating before the public demo
- Steam's AI disclosure, which covers the game's writing and not only its art
- Russia, where a game like this can't be counted on

Rule numbers below are the [content rules](../content-rules.md). Numbers like #242 are idea numbers in the design doc.

## Decisions for you

None of these blocks stage 1. Each has a recommendation, and the plan follows it until you say otherwise.

| | Question | Recommendation | Why |
| --- | --- | --- | --- |
| 1 | How far does the teen prologue go? | Keep it, with no product, selling, carrying or use in it, and nothing romantic or sexual. | It's the biggest open risk in the plan. See [the teen prologue](#the-teen-prologue). |
| 2 | Who rates the game for Australia? | The Classification Board, once, for A$890, before the public demo. | A Board decision is the firmest one, and other stores can use it in place of their own automatic result. See [Australia](#australia-step-by-step). |
| 3 | Do we say that AI helped write the game? | Yes, on the first Steam page. | Steam asks about writing by name. The [draft text](../marketing/steam-store-page.md#ai-disclosure) is ready. |
| 4 | Does co-op get its own voice or text chat? | Not in stage 3. Friends can talk through Steam or Discord. | Chat of our own brings legal duties and a harder rating. See [chat, voice and servers](#chat-voice-and-servers). |
| 5 | Russian and Korean translations? | Neither at launch. | Russia may remove the game, and Korean text invites a Korean rating check. See [country by country](#country-by-country). |
| 6 | Gambling minigames? | Leave them in Later. | They don't raise a rating that's already 18, but they add rules, most of all once players can hand each other money. |

## The ratings to expect

| System | Expect | How sure | Why |
| --- | --- | --- | --- |
| ESRB, US | **Mature 17+** | High | All three close games got it. Adults Only is described with extreme violence, graphic sex and real-money gambling, not drugs ([ESRB](https://www.esrb.org/ratings-guide/)). |
| PEGI, Europe | **PEGI 18** | High | Illegal drug use can sit at 16, and glamorizing it is 18 ([PEGI](https://www.pegi.info/what-do-the-labels-mean)). Contrabandist got 18 for drugs alone. |
| Australia | **R 18+** | High, if rule 3 holds | All three close games got it. Break rule 3 and the likely answer is refusal. |
| USK, Germany | **18** | Medium | It weighs whether drugs are shown as paying off ([criteria, 4.15](https://usk.de/wp-content/uploads/2022/12/USK-Leitkriterien-2022-1.pdf)). |
| Brazil | **18** | High | "Production or trafficking" at any stage starts at 16 ([2021 guide](https://www.gov.br/mj/pt-br/assuntos/seus-direitos/classificacao-1/paginas-classificacao-indicativa/CLASSINDAUDIOVISUAL_Guia_27042022versaofinal.pdf)), and Schedule I got 18. |
| IARC, much of the rest | **18+** | Medium | Drug Dealer Simulator 2 shows it in [Qatar](https://store.playstation.com/en-qa/concept/10014022) and [Indonesia](https://store.playstation.com/en-id/concept/10014022). |

**On Steam alone you won't hold an ESRB or PEGI rating.** Steam's [content survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey) makes ratings for "several regional rating boards", and you can add official ones. ESRB and PEGI ratings for download games come free through a shared form called IARC, once the game is also on a store that uses it ([ESRB](https://www.esrb.org/ratings/ratings-process/), [IARC](https://globalratings.com/faq/)). Until then, say "expected", and don't put a rating logo on anything.

### The three closest games

| Game | US | Europe | Australia |
| --- | --- | --- | --- |
| **Schedule I** (Steam March 2025, Xbox December 2026) | [Mature](https://www.xbox.com/en-US/games/store/schedule-i-game-preview/9nj383m4k6zl): Violence, Use of Drugs, Language, Simulated Gambling | [PEGI 18](https://www.xbox.com/nl-be/games/store/schedule-i-game-preview/9nj383m4k6zl): simulated gambling | [R 18+](https://www.classification.gov.au/titles/schedule-i): "High impact drug themes, interactive drug use and simulated gambling, online interactivity" |
| **Drug Dealer Simulator 2** (PlayStation, June 2026) | [Mature](https://store.playstation.com/en-us/concept/10014022): Blood, Simulated Gambling, Strong Language, Use of Drugs and Alcohol, Violence | [PEGI 18](https://store.playstation.com/en-ie/concept/10014022/): simulated gambling | [R 18+](https://store.playstation.com/en-au/concept/10014022): high impact drug use, online interactivity and chat, simulated gambling |
| **Contrabandist** (PlayStation, December 2025) | [Mature](https://store.playstation.com/en-us/concept/10012496): Use of Drugs | [PEGI 18](https://store.playstation.com/en-gb/concept/10012496): drugs | [R 18+](https://store.playstation.com/en-au/concept/10012496): high impact drug use |

Schedule I also holds an [18 in Brazil](https://www.xbox.com/pt-br/games/store/schedule-i-pr%C3%A9via-do-jogo/9nj383m4k6zl) for violence, drugs and criminal acts.

Our Early Access version should be milder than all three, because the player never uses product. In the US that points to "Drug Reference" instead of "Use of Drugs". [Call of Juarez: The Cartel](https://www.esrb.org/ratings/31270/), where players can sell drugs for money, carries it, and so does [Narcos: Rise of the Cartels](https://www.esrb.org/ratings/36552/). Both are still Mature, so plan for the adult rating anyway.

## What gets games refused

Each of these games was refused, removed or hidden. The last column is the reason this document exists.

| Game | What happened | What we take from it |
| --- | --- | --- |
| Halloween: The Game | Refused in Australia in July 2026, because using a drug "provides a gameplay advantage to the player" ([Classification Board](https://www.classification.gov.au/about-us/media-and-news/news/statement-halloween-game)) | Rule 3 is the most valuable rating decision in the project. One helpful joint sank a big release. |
| We Happy Few | Refused in Australia in 2018 because taking its **invented** pill made the game easier. Passed at R 18+ on review ([Wikipedia](https://en.wikipedia.org/wiki/We_Happy_Few)) | Inventing the drug doesn't excuse a reward. |
| Disco Elysium: The Final Cut | Refused in Australia in 2021, then passed at R 18+ because its drugs also do harm ([list](https://en.wikipedia.org/wiki/List_of_banned_video_games_in_Australia)) | Consequences count. |
| Fallout 3, State of Decay, Wasteland 3 | Refused or at risk in Australia over drugs, then edited and passed ([list](https://en.wikipedia.org/wiki/List_of_banned_video_games_in_Australia)) | A refusal is often a small edit away, if there's time left before launch. |
| RimWorld | A console version was refused in Australia in 2022, and the **PC version left Steam there** too ([PC Gamer](https://www.pcgamer.com/rimworld-has-been-removed-from-steam-in-australia-after-all)) | One decision hits every store. |
| Life is Strange 2 | The automatic form refused the Switch version in Australia days after release in 2023. The government called it an error and removed it ([GamesRadar](https://www.gamesradar.com/life-is-strange-2s-nintendo-switch-release-was-almost-banned-in-australia-due-to-new-rating)) | Don't let an automatic form make the first Australian decision. |
| Schedule I, Australia | Left Steam there in May 2025 only because it had no rating yet ([GamesRadar](https://www.gamesradar.com/games/open-world/schedule-1-has-disappeared-from-steam-in-australia-but-the-dev-behind-the-game-assures-players-it-isnt-banned)) | Get rated before launch (rule 8). |
| Schedule I, Russia | Left Steam there in May 2025, hours after a report of a drug-propaganda check. Who removed it was never confirmed ([DTF](https://dtf.ru/gameindustry/3766557-kriminalnyj-simulator-schedule-i-ubraly-iz-prodazhi-v-rossii), [Lenta](https://lenta.ru/news/2025/05/14/v-rossii-snyali-s-prodazhi-igru-pro-narkobarona/)) | Don't count on Russian sales. |
| HORSES | Steam refused it over "sexual conduct involving a minor" in the build it reviewed, and wouldn't look again after changes ([Engadget](https://www.engadget.com/gaming/an-indie-studio-says-its-at-risk-of-closure-after-valve-banned-its-game-from-steam-210047830.html)). Epic pulled it about a day before launch ([PC Gamer](https://www.pcgamer.com/games/horror/they-have-effectively-ghosted-us-publisher-of-delisted-art-game-horses-lambasts-epic-games-store-after-executive-claims-we-love-that-studio/)) | Nothing sexual anywhere near the prologue. The first build Valve sees matters. |
| Drink & Drive Simulator | Pulled from Nintendo's store in 2023 after a wrong PEGI 3 ([TechRadar](https://techradar.com/gaming/nintendo-switch/drink-and-drive-simulator-pulled-from-switch-eshop-after-releasing-with-a-pegi-3-age-rating)) | Answer rating forms honestly, even when the answer costs you. |
| Weed Firm | Apple removed this growing game in 2014 while it was number one ([GameSpot](https://gamespot.com/articles/apple-removes-game-about-growing-marijuana-from-app-store/1100-6419864/)) | Apple can pull a growing game even when it sells. Others are on sale there today ([the browser game as a mobile game](../browser/mobile-game.md#what-the-phone-stores-allow)). |

Australia's rule, from the [2023 guidelines](https://www.infrastructure.gov.au/sites/default/files/documents/guidelines-for-the-classification-of-computer-games-2023-may2023.pdf), at R 18+: "Drug use related to incentives and rewards is not permitted." Interactive drug use that is "detailed and realistic" isn't either. A game is also refused for detailed instruction in crime or in using drugs, for promoting drug use, and for exploitative depictions of anyone who is, or appears to be, under 18.

## What each design choice does to the rating

| Choice | Effect | What to do |
| --- | --- | --- |
| **The player never uses product** (rule 3) | Lowers the risk more than anything else. Keeps us clear of Australia's line. | Keep it absolute: no buff, no calm, no unlock, no joke exception. |
| **Nerve** calms through sleep, food, music and people, never product ([design](../mechanics/09-nerve.md)) | Good. This is exactly where other games slipped. | Done: the data check refuses a product as a calming item. |
| **Money from growing and selling** | Sets the adult rating. Not a reason for refusal: Australia's rule is about *use*, and three selling games passed. | Nothing. |
| **Real, detailed plants** (rule 1) | The one place we go further than the close games. Australia refuses "detailed instruction" in crime, and YouTube pays nothing for "cannabis farming" tips. | Keep growing times, doses and strains the game's own. Never describe it as "learn to grow", on the page or in a video. |
| **Invented cooked products** (rule 2, Update 1) | Helps in Germany, which looks closely at real names and symbols. Doesn't help in Australia by itself. | Check each name against real drugs, slang and brands. |
| **A main character who is 18** | Fine. Australia's rule covers anyone who "appears to be" under 18, so looks matter as well as the number. | Keep every starting look and voice clearly adult, as the character tables already require. |
| **The teen prologue** (#192, stage 4) | Raises the risk most. | [Limits below](#the-teen-prologue). |
| **Consequences**: the case, arrest, customers who struggle | Helps. Brazil's guide lowers a rating when trafficking or use has bad results. Germany's reasons for GTA 6's 18 include crime shown without criticism ([GameStar](https://www.gamestar.de/artikel/gta-6-ab-18-usk-gruende,3461297.html)). | Keep Lenny's trouble serious. Never make someone's addiction a sales bonus. |
| **Police, searches and hiding** (rule 10) | Neutral at news level. PEGI's old handbook puts "detailed descriptions of techniques that could be used in criminal offences" at 18 ([2007](https://dera.ioe.ac.uk/8338/3/PEGIHandbook2007.pdf)). | Keep to news level, for the deputy test and player cops too. |
| **Jail and prison** (stage 2, Update 3) | Fine as designed: no strip search, sexual violence or beatings for laughs. | Keep that line in [After the arrest](../design/after-the-arrest.md). |
| **Gambling** | "Simulated gambling" has meant R 18+ in Australia since September 2024 ([McCullough Robertson](https://mccullough.com.au/2026/11/18/regulating-video-games-as-technology-products-in-australia/)). Ours is 18 already. | **It starts sooner than Later:** the county jail card game in stage 2 is played for soup ([row `CardGame`](../../Data/Custody/DT_CustodyEvents.csv)). Declare it. |
| **Winnings that pass between players** | Australia defines simulated gambling as a closed loop, where rewards can't be "traded to other players in-game". Co-op cash might not fit. | Ask the Board before gambling meets co-op. |
| **Violence and guns** (Later) | Mature and R 18+ allow it. Germany rates up for drastic violence. | Declare it when it arrives. |
| **Chat, voice, community servers** | PEGI gives 18 to online play with no way to block or report. Laws add more. | [Chat, voice and servers](#chat-voice-and-servers). |
| **AI characters who talk live** (#242, Later) | Steam wants the guardrails described. | [AI disclosure](#ai-disclosure). |

### The teen prologue

You chose a main character who is 18, with a teen prologue. That can work. Life is Strange 2 sets an episode at an illegal cannabis farm, where the older brother can smoke and a child tries it ([Destructoid](https://www.destructoid.com/reviews/review-life-is-strange-2-episode-3-wastelands/)). It holds an [R 18+](https://www.classification.gov.au/titles/life-strange-2) in Australia and wasn't refused by the Board.

But everything gets stricter when a minor is on screen. Brazil's guide raises a rating when a child or teenager is involved. Steam bans content that exploits children, and HORSES shows it judges by how a scene looks and may not look twice. So the safe version is:

1. **No product, selling, carrying or use** while the character is under 18. Rules 3 and 5 already say so. Someone older in the family can be in trouble, off screen.
2. **Nothing romantic or sexual**, no undressing, no jokes about it.
3. **No violence against the teenager** on screen.
4. **No reward carried forward from crime.** The prologue can give a memory, a contact or a debt, never a head start in dealing.
5. **Describe it to Valve in plain words** in the content survey, before they find it.

The cheaper fallback is to start at 18 and tell those years through Mom's calls, photos and what's in the closet. It carries no rating risk at all, and it's less to build.

## Country by country

What each place means for a Steam release.

| Country | What we found | What to do |
| --- | --- | --- |
| **Australia** | Needs a rating before sale. Since 9 September 2026 Steam hides R 18+ games from accounts that haven't passed an age check ([ScreenHub](https://www.screenhub.com.au/news/industry-news/steam-age-verification-eased-in-australia-provided-youre-a-long-time-user-2710755/)). | [Steps below](#australia-step-by-step). Expect fewer sales there. |
| **Germany** | Games with no German rating are hidden. Steam's survey gives one. Ratings made by other stores' forms must not be entered ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/germany)). | Finish the survey. |
| **Indonesia** | Steam may stop showing unrated games "in the near future", and its survey gives a rating ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/indonesia)). The government paused its own system in April 2026 ([Bisnis](https://teknologi.bisnis.com/read/20260417/101/1967406/sistem-rating-igrs-ditunda-sementara-komdigi-tidak-ada-blokir-game)). | Finish the survey. |
| **Brazil** | Growing to selling starts at 16. Schedule I got 18. | Finish the survey. |
| **New Zealand** | Usually only boxed games need its rating, and Halloween was sold there as a download after Australia refused it ([Classification Office](https://classificationoffice.govt.nz/classification-info/what-we-classify/video-games), [Dread Central](https://www.dreadcentral.com/gaming/585251/halloween-the-game-finds-a-way-into-new-zealand-after-australian-classification-ban/)). | Nothing extra. |
| **South Korea** | The state board asks Steam to block a game that supports Korean, has no Korean rating and couldn't pass one ([Yonhap, 2024](https://v.daum.net/v/20240112070019945)). The board that rated GTA 6 said crime and drugs weren't grounds to refuse it ([Inven Global](https://www.invenglobal.com/articles/28517/gta6-came-close-to-rating-refusal-in-korea)). | Don't add Korean until someone has looked into a Korean rating. |
| **Japan** | The console rating board bans approving of drug misuse and praising crime ([CERO, 2025](https://www.cero.gr.jp/relays/download/3/43/93/319/?file=%2Ffiles%2Flibs%2F319%2F202506241008217053.pdf)). Found nothing that applies it to Steam. | Only matters for a console version. |
| **Russia** | The drug-propaganda law got stricter on 1 March 2026 ([explainer](https://mmdc.ru/blog/2026/03/24/propaganda-narkotikov-v-smi-i-internete-rasskazyvaem-chto-izmenilos/)). A games law with content labels is still a draft ([VGTimes](https://vgtimes.ru/articles/174758-zablokiruyut-li-steam-v-rossii.html)). | Don't pay for a Russian translation, though about 10% of Steam players use Russian. |
| **China** | About 22% of Steam players use Simplified Chinese. Searches found nothing about Schedule I being blocked there, which isn't proof it's safe. | Look again before paying a translator. |
| **Türkiye** | Since 1 November 2026 stores must show ratings, and unrated games count as the highest age ([CMS](https://cms.law/en/tur/legal-updates/tuerkiye-s-amends-internet-law-with-new-framework-for-digital-game-platforms-and-enhanced-obligations-for-social-network-providers)). | Nothing extra found. |
| **Gulf states and Iraq** | The UAE's drug agency warned parents about GTA 6's drug scenes but left it on sale at 21+ ([Khaleej Times](https://www.khaleejtimes.com/uae/uae-warns-parents-against-negative-effects-of-drug-related-content-gta-6)). Iraq banned it on 9 December 2026 ([Khaleej Times](https://www.khaleejtimes.com/gaming/iraq-bans-grand-theft-auto-6-over-harmful-content)). | Expect gaps. Don't build plans on these countries. |

## Australia, step by step

Schedule I showed that being on Steam isn't enough here: with no Australian rating, it came off sale within two months.

1. **Rate the build that will launch.** It needs everything Early Access will have, prologue included. Demos aren't on the list of [exempt games](https://www.classification.gov.au/for-industry/exemptions-and-modifications/films-and-computer-games-exempt-classification), so do it before the public demo.
2. **Apply to the Classification Board.** A$890 with a written description and up to 30 minutes of footage that includes the strongest content. A$1,210 with writing alone, A$2,460 if the Board needs a demonstration, and A$420 more to go first ([fees](https://www.classification.gov.au/for-industry/apply-for-classification/classify-computer-game)). The legal limit is 20 business days, or 5 with priority ([annual report](https://www.classification.gov.au/sites/default/files/documents/classification-board-and-classification-review-board-annual-reports-2024-25.pdf)). Schedule I used the A$890 level.
3. **Say it first.** Write down that the player never uses product and gets nothing from anyone else's use, and point to the footage that shows it.
4. **Enter the rating in Steam** once it's in the national database.
5. **Only then fill in any other store's rating form.** A game the Board has already rated can upload its certificate instead of taking the automatic result, but only if the Board's decision came first ([IARC tool](https://www.classification.gov.au/for-industry/develop-and-use-classification-tool/use-iarc-global-rating-tool)). In 2024-25 the automatic tool made 394,619 decisions, refused 605 games, and had 3,841 decisions revoked ([annual report](https://www.classification.gov.au/sites/default/files/documents/classification-board-and-classification-review-board-annual-reports-2024-25.pdf)).
6. **Check every big update.** New levels, characters, missions and modes keep the old rating unless they're likely to change it ([modifications](https://www.classification.gov.au/for-industry/exemptions-and-modifications/modifications)). Update 1's cooked products, Update 3's prison and any gambling are the ones to check.

**The free route.** *Accredited classifiers* can also rate games up to R 18+. The training, exam and submissions cost nothing, and anyone 18 or older can enroll ([accredited classifiers](https://www.classification.gov.au/for-industry/accredited-classifiers)). It's a good way to handle later updates. For the first rating the Board is worth the fee, because the game sits close to the drug rule and the Board can revoke a classifier's decision. The official page doesn't say whether someone living outside Australia qualifies, so ask before starting the course.

**Ads before the rating.** Advertising an unrated game in Australia needs an assessment of its likely rating, and the words "Check the Classification" on the ad ([advertising](https://www.classification.gov.au/for-industry/advertise-show-and-sell/advertise-unclassified-film-or-computer-game)). The page doesn't say how that applies to a Steam page. Ask when the page is about to go up.

The rules may loosen before our launch. A review of Australia's guidelines took comments until 4 May 2026, and the games industry asked for games to be treated like films ([consultation](https://infrastructure.gov.au/have-your-say/modernising-and-harmonising-classification-standards)). Check the result before applying.

## Stores

| Store | Its position on a game like ours | For us |
| --- | --- | --- |
| **Steam** | The [list of banned content](https://partner.steamgames.com/doc/gettingstarted/onboarding) doesn't name drugs. It does ban content that's illegal where it's sold, content that exploits children, crypto and NFTs, and anything that breaks payment processors' rules. | Home. Schedule I, both Drug Dealer Simulators and Weed Shop 3 sell there. |
| **Xbox and Microsoft Store** | No content that "facilitates or glamorizes" excessive drug use or real illegal activity ([policies 11.6 and 11.8](https://learn.microsoft.com/en-us/windows/apps/publish/store-policies)). Schedule I passed and joined Game Pass on 10 December 2026 ([The Click](https://www.theclick.gg/schedule-i-game-pass/)). | Open, if a console version ever happens. |
| **PlayStation** | Sells Drug Dealer Simulator 2 and Contrabandist. | Open, same condition. |
| **Epic** | Drugs and gambling are allowed on the store but not in places the general public sees. No Adults Only games ([guidelines](https://legal.epicgames.com/epicgames/content-guidelines?lang=ja)). | Possible second PC store. |
| **Nintendo** | Pulls a game whose rating turns out to be more than one step wrong ([TechRadar](https://techradar.com/gaming/nintendo-switch/drink-and-drive-simulator-pulled-from-switch-eshop-after-releasing-with-a-pegi-3-age-rating)). | Not looked at further. |
| **itch.io** | Asks for an AI tag. It's required for asset packs and encouraged for games ([itch.io](https://itch.io/t/4309690/generative-ai-disclosure-tagging?before=39)). | Fine for a small test build. |
| **Apple and Google Play** | Apple bans apps that encourage illegal drugs ([1.4.3](https://developer.apple.com/app-store/review/guidelines/)). Google bans helping to sell marijuana ([policy](https://support.google.com/googleplay/android-developer/answer/9878810)) and lists growing instructions under illegal activities ([policy](https://support.google.com/googleplay/android-developer/answer/9878877)). Both sell growing games rated 18+ today, such as Weed Inc and Hempire (checked 23 December 2026). | Not for the PC game. The browser game could go there as an adults-only game, with the risk of being pulled: [the browser game as a mobile game](../browser/mobile-game.md#what-the-phone-stores-allow). |

Things to know about Steam:

- **Declare everything in the uploaded build,** even content players can't reach. After approval, some answers change only through Steam Support, so give an update that adds a new kind of content extra time ([content survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey)).
- **Leave time.** Submit the page at least 7 business days ahead ([review process](https://partner.steamgames.com/doc/store/review_process)). Reviews have recently taken up to 12 ([GameMeca](https://www.gamemeca.com/en/view.php?gid=1782970)). Plan on three weeks.
- **A wrong label is hard to shake.** Steam tagged a PEGI 12 game as adult sexual content in 2026, hid it from most users, and kept the label after edits ([GamesRadar](https://www.gamesradar.com/au/games/this-has-been-the-most-humiliating-and-surreal-experience-in-20-years-of-game-making-dev-pleads-with-valve-as-steam-brands-his-pegi-12-game-as-pornography/)). Having no sexual content at all is worth more than any one scene.
- **The payment-company rule of July 2025** hit sexual content. We found nothing about drugs or violence ([PC Gamer](https://www.pcgamer.com/software/platforms/steam-introduces-new-rule-prohibiting-certain-kinds-of-adult-content-that-might-make-visa-or-mastercard-unhappy-financial-deplatforming-in-action)).

## AI disclosure

Steam's form asks about AI-made content that ships with the game, sits on the store page or is used in its marketing. It names artwork, sound, **narrative** and localization. AI that only helps you work, such as a coding helper, isn't its focus ([Steamworks](https://partner.steamgames.com/doc/gettingstarted/contentsurvey), [GamingOnLinux](https://www.gamingonlinux.com/2026/01/valve-tweak-steam-ai-disclosure-form-for-developers-to-clarify-its-for-content-consumed-by-players/)).

| Part of the game | Made with AI today? | Disclose? |
| --- | --- | --- |
| Dialogue, phone texts, story, names | Yes, written with Claude | **Yes.** It's narrative, and players read it. |
| Code | Yes | Not required. |
| Placeholder sounds, music and gray-box models | No AI generator. They come from scripts in `Tools/` that Claude wrote ([how](../../SourceArt/README.md)). | A gray area. One honest sentence settles it. |
| Final art, voices and music (demo versions 5 and 6) | Not chosen | Yes, for anything that comes from an AI tool. |
| Capsule, trailer and screenshots | [Drafts of the capsule](../marketing/logo-and-capsules.md), drawn by a script Claude wrote | Yes, if any of it goes on the page. |
| A machine translation | Not planned | Yes. |
| Characters who write their own lines as you play (#242) | Later | Yes, in the form's second box, with the guardrails. |

Hiding it is the bigger risk. Demos in Steam's February 2026 festival were called out over undisclosed AI key art ([Kotaku](https://kotaku.com/steam-next-fest-feb-2026-gen-ai-art-demos-2000673280)).

### The text to use

The draft is in the [store page draft](../marketing/steam-store-page.md#ai-disclosure), so there's only one copy to keep true. It says plainly that the dialogue, texts and story were drafted with an AI assistant. Before submitting it:

- Add "and edited by the developer" once you've been through the script yourself.
- When final art, voices or music are chosen, say what was really used.

### Beyond Steam

- **EU.** Since 2 August 2026 people must be told when they're talking to an AI ([Goodwin](https://www.goodwinlaw.com/en/insights/publications/2026/08/alerts-technology-dpc-eu-ai-act-transparency-obligations-now-in-force)). That matters for live AI characters, not for dialogue written ahead of time.
- **South Korea.** Its 2026 AI law puts the duty on companies that offer AI services, and leaves out people who use AI as a creative tool ([Asia Business Daily](https://view.asiae.co.kr/en/article/2026012112451263037)).
- **Microsoft Store.** Live AI needs a notice and a way to report what it says (policy 11.16).

## Videos, streams and ads

The big change is recent. In 2019 the weed-business game Weedcraft Inc had its YouTube videos stripped of ads, and Facebook approved none of its ads until reporters asked ([Engadget](https://www.engadget.com/2019/04/12/weedcraft-youtube-facebook-ads-legal-marijuana-violence/)). **Since September 2026 YouTube lets "gaming and scripted content featuring the use, sale, and promotion of recreational drugs" earn ad money** ([YouTube](https://support.google.com/youtube/answer/9725604?hl=en)). That should make the game easier for creators to cover than Schedule I was in 2025.

| Platform | The rule | For us |
| --- | --- | --- |
| **YouTube** | Drug deals in gameplay can earn. Videos about drug use earn less. Growing tips earn nothing. Graphic game violence in the first 7 seconds earns nothing ([ad guidelines](https://support.google.com/youtube/answer/6162278?hl=en), [changes](https://support.google.com/youtube/answer/9725604?hl=en)). | The best place for trailers and devlogs. Show the case and the close calls. Never title a video as a growing guide. |
| **Twitch** | Games rated Mature by the ESRB get a label automatically, and it doesn't hide the stream from the front page. The Drugs label is about the streamer's real life. Adults Only games are banned ([labels](https://help.twitch.tv/articles/en_US/Knowledge/content-classification-labels), [rules](https://safety.twitch.tv/articles/en_US/Knowledge/Community-Guidelines)). | Schedule I reached 225,417 viewers at once ([Streams Charts](https://streamscharts.com/news/schedule-i-twitch-success)). Without an ESRB rating, ask streamers to set the mature label themselves. |
| **TikTok** | The 2024 text bans "showing, possessing, or using drugs", with no exception for games ([rules](https://www.tiktok.com/community-guidelines/en/regulated-commercial-activities)). Ads can't show drugs or drug words ([ads](https://ads.tiktok.com/help/article/tiktok-ads-policy-dangerous-products-or-services)). | Risky. Clips of the knock, the scale and the evidence, with no product in frame. |
| **Google and Meta ads** | Ban promoting drugs and don't mention games ([Google](https://support.google.com/adspolicy/answer/16489299?hl=en), [Meta](https://transparency.meta.com/policies/ad-standards/restricted-goods-services/drugs-pharmaceuticals/)). | Don't plan a launch around paid ads. |
| **Discord** | Ads can't show drug use ([ads policy](https://support.discord.com/hc/en-us/articles/25516720403223-Ads-Policy)). | A community server is a separate matter and fine to plan. |

**The case is also the safest marketing.** The [similar games research](similar-games.md#what-this-means-for-the-plan) already says to lead with the case that builds against you, because no competitor has it. Here's a second reason: a door, a badge and a wall of evidence can go anywhere, and a jar of buds can't.

## Chat, voice and servers

The [multiplayer plan](../multiplayer.md) has friends joining by Steam invite and no chat of our own. Keep it that way in stage 3. Once we run chat, voice or public servers:

- **PEGI** gives 18 to online play with no way to block or report, for games sent in since June 2026 ([Reed Smith](https://www.reedsmith.com/articles/pegi-launches-interactive-risk-categories-overhauls-age-ratings-for-loot-boxes-in-game-spending-and-communication-features/)). The same rules set 16 for paid random items, 12 for limited-time offers and 18 for NFTs. We sell none of those.
- **The UK's Online Safety Act** covers voice, text chat, matchmaking and content players make. It asks for a written risk assessment and records, and Ofcom's page gives no exemption for small developers ([Ofcom](https://www.ofcom.org.uk/online-safety/the-online-safety-act-and-gaming-know-the-risks-know-the-rules-know-how-to-comply)). Fines go up to £18 million or 10% of revenue ([Lewis Silkin](https://www.lewissilkin.com/insights/2026/03/13/digital-commerce-creative-101-online-safety-act-navigation-for-the-video-games-industry)).
- **Names players type are content too.** Friends see your product's name, so the block list in the multiplayer plan is worth keeping.

So mute, block and report come **before** the first public server in Update 4, not after. They belong with the moderation tools (#224).

## Checklist for each release

### Builds for testers (stages 1 to 3)

- [ ] Every tester is an adult, as the [playtest guide](../playtest/README.md) says. There's no store form to file for a build you hand to a friend.
- [x] The data check refuses any product as a calming item for Nerve (demo version 2).
- [ ] The deputy test shows searches and warrants at news level (rule 10).
- [ ] Customers' use stays off screen when people get routines in stage 3.
- [ ] Co-op uses Steam invites only, the host can remove a player, and typed names go through the block list.
- [ ] Keep one list of everything a rating form would ask about: drugs, crime, violence, betting, minors, chat and AI. It becomes the survey and the Australian application.

### The Steam page

- [ ] The content survey is finished and matches the build, hidden content included.
- [ ] The [mature content text](../marketing/steam-store-page.md#mature-content-description) is true for that build.
- [ ] The [AI disclosure](../marketing/steam-store-page.md#ai-disclosure) is filled in and true.
- [ ] The first screenshots and the capsule show no product.
- [ ] Submitted three weeks before you need it live.
- [ ] Australia's "Check the Classification" question is asked before any ad runs there.

### The public demo

- [ ] The Australian rating is in hand, made from the Early Access build.
- [ ] Someone who didn't write the prologue has read it against the [five limits](#the-teen-prologue).
- [ ] No other store's rating form has been sent before the Board's decision.
- [ ] Germany's and Indonesia's ratings show up in Steamworks.

### Early Access

- [ ] Everything new since the demo is in the survey, the jail card game included.
- [ ] The Australian rating covers what's in the launch build.
- [ ] The press note tells streamers that the player sells but never uses, and to set the mature label.
- [ ] The [content rules checklist](../content-rules.md#checklist-for-a-new-feature) passes on the whole build.

### Each update

- [ ] **Update 1, cooked products and smuggling:** "invented drugs" added to the mature content text, names checked against real ones, survey updated through Steam Support, Australian rating checked.
- [ ] **Update 2, fronts and crew:** laundering stays at news level. Nobody under 18 can be hired (already in the data check).
- [ ] **Update 3, prison:** new violence and betting declared, Australian rating checked.
- [ ] **Update 4, community servers:** mute, block, report and server rules working before the first public server. UK risk assessment written. PEGI answers updated if the game is on a store that uses them.
- [ ] **Update 5, player cops:** players can report abuse by other players in uniform.
- [ ] **Later:** the Board asked about winnings that pass between players. Live AI described with its guardrails, with an in-game notice and a report button.

### If a second store or a console ever comes up

- [ ] Upload the Australian certificate instead of taking the automatic result.
- [ ] Fill in the IARC form with the same answers as Steam's survey.
- [ ] Only then use the ESRB and PEGI logos.

## What we couldn't confirm

- **Many pages were read as stored copies,** some up to three months old, and through a tool that sums pages up. Check any quote on its page before using it in an application.
- The questions inside Steam's survey and the IARC form. We found no public copy of either.
- Whether someone outside Australia can become an accredited classifier.
- How Australia treats a free demo or a Steam page for an unrated game. The official pages don't say.
- Brazil's 2025 guide: its drug pages wouldn't load, so the 2021 one is used here.
- TikTok's current drug wording. It was updated in 2025 and 2026, and the new section wouldn't load.
- Reddit's official ad rules and GOG's content rules. Neither page loaded.
- Whether Indonesia has restarted its own rating system, and how Australia's review ended.
- Anything about China beyond a quick search.

## Sources

Every link in this document was opened on 21 or 22 December 2026 and sits next to the claim it supports. These are the ones to open again before filing anything:

- **Australia:** [guidelines](https://www.infrastructure.gov.au/sites/default/files/documents/guidelines-for-the-classification-of-computer-games-2023-may2023.pdf), [fees](https://www.classification.gov.au/for-industry/apply-for-classification/classify-computer-game), [updates to a rated game](https://www.classification.gov.au/for-industry/exemptions-and-modifications/modifications), [accredited classifiers](https://www.classification.gov.au/for-industry/accredited-classifiers), [one rating for every platform](https://www.classification.gov.au/for-industry/classify-once)
- **Steam:** [content survey](https://partner.steamgames.com/doc/gettingstarted/contentsurvey), [banned content](https://partner.steamgames.com/doc/gettingstarted/onboarding), [Germany](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/germany), [Indonesia](https://partner.steamgames.com/doc/gettingstarted/contentsurvey/indonesia), [review times](https://partner.steamgames.com/doc/store/review_process)
- **Ratings elsewhere:** [ESRB](https://www.esrb.org/ratings-guide/), [PEGI](https://www.pegi.info/what-do-the-labels-mean), [IARC](https://globalratings.com/faq/), [Microsoft's country guide](https://learn.microsoft.com/en-us/gaming/game-publishing/concepts/age-ratings-guidance)
- **YouTube:** [policy changes](https://support.google.com/youtube/answer/9725604?hl=en), [ad guidelines](https://support.google.com/youtube/answer/6162278?hl=en)

Related pages here: [content rules](../content-rules.md), [Steam store page draft](../marketing/steam-store-page.md), [similar games](similar-games.md), [roadmap](../roadmap.md), [translation](../translation/README.md).
