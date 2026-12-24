# Legal drafts

Three texts for the people who play: a privacy notice, a player license, and credits for work that isn't ours. They're written ahead, in plain words, from what the code really does.

**These are drafts, not legal advice.** Claude wrote them from public sources, and no lawyer has read them. Nothing here has been published, signed or sent.

| Page | What it is | Can you use it today? |
| --- | --- | --- |
| [Privacy notice](privacy-notice.md) | What is kept about testers and players, where, and how to get it deleted. In three parts: testers, the browser version, the game | **The tester part, yes,** once its blanks are filled in. The other two wait |
| [Player license](player-license.md) | What somebody may do with a copy of the game | **The short one for test builds, yes.** The full one waits for a lawyer and the Steam page |
| [Credits](credits.md) | Whose work is inside the game, and the notices they ask for. The text that goes in a build is [`credits.txt`](credits.txt) | Yes. `Tools/package-game.sh` puts it in every build |

The [LICENSE](../../LICENSE) file at the top of the repository is a different thing. It tells people who find the source code that they can't reuse it. Since 24 December 2026 it also says that everything comes as it is, with no promises. Its words about reuse stay as they are.

The [notice](../../DISCLAIMER.md) beside it is different too, because it's already in use. It says the game is made up, for adults and not advice, and the browser version shows it on its title screen and under **Settings**, **About**. The laws behind both, and what a notice can't do, are in [laws to know](../research/laws-and-legal-protection.md).

## What to do, and when

| When | What you do |
| --- | --- |
| **Before the first tester** (about build week 9) | Fill in the three blanks in the [tester notice](privacy-notice.md#part-1-for-testers), then print it or send it. Settle L1 to L3 below |
| **Before a build leaves your PC** | Send the [test build terms](player-license.md#for-a-test-build) with it. Epic's license asks for this, even when the build is free |
| **With the first packaged build** | Do the [ten-minute check](privacy-notice.md#check-it-on-the-first-build) that the game sends nothing |
| **Before the browser version gets a public link** | Decide whether it keeps its lists of what happened for everybody, and check what claude.ai does with a run ([why](privacy-notice.md#before-the-browser-version-goes-public)) |
| **Before the Steam page** (stage 4) | Take the [questions below](#what-to-ask-a-lawyer) to the lawyer hour that's already planned for the company and contracts |

All the other business steps, with prices, are in the [business checklist](../business/checklist.md).

Blanks look like `[CONTACT EMAIL]`. **Fill them in on the copy you give people, never in this repository.** It's public, and your name, email and address don't belong in it.

## Decisions for you

Nothing is held up by these. The drafts follow the recommendations until you say otherwise.

| | Question | Recommendation | Why |
| --- | --- | --- | --- |
| L1 | Which email address do testers and players write to? | A new one, only for the game, before the first tester you don't know well. | It goes on every notice, and it keeps your own address private. The [marketing calendar](../marketing/calendar.md) asks for one too. |
| L2 | May Anthropic train its AI on what you show Claude? | Turn it off before the first tester: on claude.ai, **Settings → Privacy**, the switch about helping improve the models. | You ask Claude to read testers' notes and crash files. With the switch on, Anthropic may keep them for up to 5 years to train on ([its page](https://privacy.claude.com/en/articles/10023548-how-long-do-you-store-my-data)). Off or on, a chat stays until you delete it, so delete the ones that read a tester's things. |
| L3 | How long do you keep a tester's things? | Names, crash files and the Claude chats that read them: three months after the round. Notes and logs without names: until version one is finished. | A notice has to say, and old crash files are no use once the bug is fixed. |
| L4 | May people earn money from videos of the game? | Yes, without asking. | Videos are how a small game gets found. |
| L5 | May players change the game, with mods? | Leave it out of the license for now, and decide before the Steam page. [Mods, cheats and security](../design/mods-cheats-and-security.md#decisions-for-you) recommends yes to mods made of tables, pictures and sounds, and says what Epic's license allows. | Saying yes later is easy. Taking it back isn't. |

## What to ask a lawyer

My suggestion is **no lawyer for stages 1 and 2**: a few adults you know, who agreed to it, no money, and nothing that leaves the PC by itself. That's a judgement, not a legal opinion.

**Before the Steam page (stage 4),** in the lawyer hour already planned:

1. **The license.** Do we need our own on top of [Steam's agreement](https://store.steampowered.com/subscriber_agreement/)? Is our wording about Unreal enough for Epic's license, section 4, when consumer law limits what we can disclaim?
2. **Who it's from.** You or the company? The name on the license, the notice and the store page should match.
3. **Which country's or state's law** the license names, and whether that holds for players elsewhere.
4. **The privacy notice.** Which laws apply to a developer this small who sells worldwide? What is the legal reason for each thing we keep: the person's yes, or our own good reason? Do we need [a representative in the EU](https://www.legislation.gov.uk/eur/2016/679/article/27/2020-01-31/data.html), and one in the UK?
5. **Buying or licensing.** California makes some sellers of digital goods say that you're buying a license. The first lawsuits [have reached games](https://advertisinglaw.fkks.com/post/102me0x/class-actions-under-californias-digital-goods-disclosure-law-reach-video-games). Does Steam's wording cover us?
6. **Parts made with AI.** What can the license protect, if some of the code and dialogue may not count as ours to own?
7. **Real strain names.** May the game call its plants Northern Lights, Maui Wowie and Afghan Kush? Afghan Kush replaced Master Kush, which is registered for seeds in the Benelux countries. Bring [what the registers say](../research/strain-name-trademarks.md), which also lists what wasn't searched.
8. **Growing words.** Does anything in the game or the repository count as instructions for growing under the laws of Queensland, South Australia or the UK? Bring [what the laws say and what was checked](../research/laws-and-legal-protection.md#the-real-risk-growing-instructions). This one comes early, before a public link, if you live in Australia, Singapore or France.
9. **Countries to leave out.** France, Singapore, the United Arab Emirates and Russia: sell there, or switch them off? Bring [the country table](../research/laws-and-legal-protection.md#showing-drugs-and-crime-in-a-game).
10. **If somebody copies the game in real life.** Does the EU's new product law reach a game like this one, and do insurance and a company change the answer? Bring [what was found](../research/laws-and-legal-protection.md#if-somebody-copies-the-game-in-real-life).
11. **Your own country.** What does it ask of somebody who publishes this game from there: a rating, a name and address on the website, a registration? [Why it depends on the country](../research/laws-and-legal-protection.md#it-depends-on-where-you-live).

**Before something new starts collecting data,** whichever comes first: co-op over Steam (stage 3), a crash service or a public browser version (stage 4), or community servers with chat (Update 4). Ask about that one thing, with the [list of what would change](#what-would-change-these-pages) in hand.

## What would change these pages

Whoever builds one of these updates the page in the same pull request.

| Change | Stage | Privacy notice | License | Credits |
| --- | --- | --- | --- | --- |
| The first packaged build | 1 | Check part 3 against the real game | | Add Unreal's own list of other people's code |
| A session is recorded on video or sound | Any | Ask for a separate yes, and say so in part 1 | | |
| Bought or free assets, or voices from a service such as ElevenLabs | Any | | | A line for each, and its license |
| Co-op over Steam: a player's name and Steam ID go into the host's save ([plan](../multiplayer.md)) | 3 | Yes. The host has other people's data on their PC, and friends see the names players type | Rules for playing together, and for typed names. The block list in the plan has to work first | Steam's software |
| Characters with a name and pronouns the player picks | 3 | Yes, both are in the save and other players see them | | |
| Saves kept in Steam's cloud | 4 | Yes, copies sit with Valve | | |
| Crash reports sent by a service, such as Sentry | 4 | Yes, and the game asks first. Unreal's own crash sender [starts out set to send on Linux](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) once it's included, so turn that off | | The service's code |
| Anything that counts what players do | Not planned | A new decision, with its own screen where players choose | | |
| A mailing list, a website or a Discord server | 4 | Yes, each keeps names or addresses | | |
| Community servers, chat, reports and bans | Update 4 | Yes, and online safety rules start to apply ([ratings page](../research/age-ratings-and-stores.md#chat-voice-and-servers)) | Rules of conduct, and what a ban means | |
| Characters who write their own lines with live AI (#242) | Later | Yes, what players type goes to an AI company | | |

## Sources

Read on 22 December 2026. A few came as stored copies up to a few weeks old, so look again in the month you use a page.

- **Epic:** the [Unreal Engine license](https://www.unrealengine.com/eula/unrealengine), updated 10 December 2026, sections 2, 4 and 9, and [crash reporting](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine).
- **Valve:** the [Steam Subscriber Agreement](https://store.steampowered.com/subscriber_agreement/), updated 10 September 2026, and [privacy policy](https://store.steampowered.com/privacy_agreement/). I found no public Steamworks page on what a game's own license or privacy notice must hold, so check in Steamworks when you sign up.
- **What a privacy notice has to say:** the UK regulator's [list](https://ico.org.uk/for-organisations/uk-gdpr-guidance-and-resources/individual-rights/the-right-to-be-informed/what-privacy-information-should-we-provide), and a summary of [California's law](https://termly.io/resources/articles/caloppa/), which has no minimum size.
- **What Anthropic keeps:** its pages on [how long](https://privacy.claude.com/en/articles/10023548-how-long-do-you-store-my-data) and on [Claude Code](https://code.claude.com/docs/en/data-usage). They describe it differently: 30 days in all on one, and until you delete it plus 30 days on the other. The notice uses the longer one.
- **Whether a hobby counts:** the EU's exception for private households [doesn't cover](https://dataprotection.ie/en/faqs/general/what-household-exemption) "a professional or commercial activity". Testing a game you mean to sell probably is one.
- **Keeping things in a visitor's browser:** the [2012 opinion](https://www.hunton.com/privacy-and-cybersecurity-law-blog/2012/06/articles/article-29-working-party-issues-opinion-cookie-consent-exemption/) EU regulators work from. New EU rules are [still being negotiated](https://cookiecrumbs.eu/blog/digital-omnibus-cookies.html), for 2027 at the earliest.
- **What a license can't take away:** the UK's [Consumer Rights Act, section 47](https://www.legislation.gov.uk/ukpga/2015/15/part/1/chapter/3/crossheading/can-a-trader-contract-out-of-statutory-rights-and-remedies-under-a-digital-content-contract).
