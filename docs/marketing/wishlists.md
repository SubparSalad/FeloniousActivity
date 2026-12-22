# Wishlists and festivals

*Written on 22 December 2026. Nothing has been signed up for, submitted or paid. Steam changes these rules about once a year, so read the linked page again before you act on a row.*

**The short version.** **There's nothing to enter in 2027.** Every festival wants a store page or a demo, and you'll have neither until demo version 2 at the earliest. When the time comes, four things do most of the work: a page that's up long before the demo, a demo that's out long before Next Fest, one Next Fest entered at the right moment, and a release date you announce two months ahead and never move. Everything on this page can be done for free except Steam's own fee and the Australian rating.

- [What a wishlist does](#what-a-wishlist-does)
- [What the numbers mean](#what-the-numbers-mean)
- [Step by step, from the page to launch](#step-by-step-from-the-page-to-launch)
- [The festival calendar](#the-festival-calendar)
- [Before you enter anything](#before-you-enter-anything)
- [What costs money](#what-costs-money)
- [Once a month, twenty minutes](#once-a-month-twenty-minutes)

## What a wishlist does

Somebody presses **Add to your wishlist** on your page. After that, Steam writes to them for you ([Valve](https://partner.steamgames.com/doc/marketing/wishlist)):

| When | Does Steam send it by itself? |
| --- | --- |
| The game comes out in Early Access | Yes |
| It leaves Early Access | Yes, a second time |
| The free demo goes live | **Only if you press the button,** once, within two weeks |
| A discount of 20% or more | Yes |

Steam waits two weeks between two of these to the same person. So never press the demo button, or start a sale, in the two weeks before a launch.

Some of Steam's lists of coming games also use wishlists to choose what to show. Asking for a wishlist is asking for a reminder, and it costs the player nothing. That's why it's fair to ask.

**Until the page is up, don't ask for one.** Say "follow along" instead.

## What the numbers mean

Your goals, with dates, are in the private marketing plan. These public figures help you judge them.

| What | The figure | From |
| --- | --- | --- |
| The middle game going into Next Fest | About 200 wishlists | [A look at 4,175 games, June 2026](https://recognizingpatterns.substack.com/p/steam-next-fest-june-2026-communities) |
| Gained at one Next Fest, starting under 1,000 | 322 for the middle game | [Survey, February 2026](https://howtomarketagame.com/2025/03/26/benchmarks-how-many-wishlists-can-i-get-from-steam-next-fest/), 71 games |
| Starting with 1,000 to 9,999 | 1,006 | The same, 60 games |
| Starting with 10,000 or more | 5,215 | The same, 36 games |
| People who play the demo and then wishlist | 19.3% for the middle game | [June 2026](https://howtomarketagame.com/2026/06/30/nobody-plays-demos-and-that-is-ok/) |
| A good launch | 7,000 to 20,000 | [One marketer's scale](https://howtomarketagame.com/2022/09/26/how-many-wishlists-should-i-have-when-i-launch-my-game/) |
| Steam's *Popular Upcoming* list | Once about 7,000. **Now about 100,000,** by estimates | [GamesRadar](https://www.gamesradar.com/games/valve-made-it-roughly-15-times-harder-for-indie-games-to-reach-a-coveted-steam-ranking-but-one-expert-says-an-understated-new-steam-feature-is-doing-gods-work/) |

**What to take from it:**

- **A festival multiplies what you bring.** It rarely rescues a game nobody has heard of. The survey's author suggests at least 2,000 before you enter.
- **Don't plan around Popular Upcoming.** Old advice says to reach 7,000 and get on it. That stopped being true in 2026. The [personal calendar](#6-announce-the-date-and-leave-it-alone) replaced it for games your size.
- **These are games whose makers answered a survey,** so the true middle is probably lower.
- **A wishlist isn't a sale.** The [similar games research](../research/similar-games.md) has a game that turned under 2% of 94,000 into buyers, and one that sold 100,000 copies in a week from 42,000.

**To see if a goal is realistic,** work out how many a day it takes. In the terminal, with your goal, what you have, and the days left:

```fish
math "(2000 - 640) / 90"
```

That's about 15 a day. If you're getting 3, more posts won't fix it. Change the [page or the demo](#once-a-month-twenty-minutes), or move the date.

## Step by step, from the page to launch

The [calendar](calendar.md#working-back-from-the-day-the-demo-goes-live) has the work-back table for demo day. This is what to do about wishlists at each point. Whether the page goes up **early** or **late** is [still your decision](calendar.md#when-does-the-steam-page-go-up), and the steps are the same.

### 1. Before the page

- Post the weekly clip. Follow the [community plan](community.md).
- Make sure your name and the game's name are the same everywhere, so people can find it later.

### 2. The day the page goes live

1. Put the link everywhere at once: YouTube's channel page and every video, Bluesky, the last line of the devlogs.
2. **Give each place its own link,** so you can see which one works. Add a tag to the end, with your own number in place of `APPID`:

   ```text
   https://store.steampowered.com/app/APPID?utm_source=youtube&utm_campaign=knock_clip
   ```

   Steam then shows visits and wishlists for each, under **Marketing & Visibility → UTM** ([Valve](https://partner.steamgames.com/doc/marketing/utm_analytics?l=english)). It misses people who watch inside a phone app and open Steam later, so read it as "which is better", not as a total.
3. Set the release date to show no date, or only a year you're sure of.
4. Post on Steam itself about once a month from now on. The devlog does double duty.

### 3. The demo

1. Put it out **long before** Next Fest: months, not days. In the survey, games whose demo was out much earlier gained about 2.5 times more. The author says the link is weak, but it costs nothing and gives you time to fix things.
2. **Press the notification button** on the demo's own page in Steamworks, when you've watched ten strangers play without a disaster and at least one fix is in. You have two weeks. It works once.
3. Ask at the right moment: on the demo's last screen, after the best thing that happens. One button, no pop-ups while playing. (It's idea #306.)
4. Send the [creator emails](press-pitch.md#three-emails). One mid-sized video beats a month of posts.

### 4. Between the demo and Next Fest

- One event on Steam a month, and an update to the demo when there's something new in it.
- Fix the first ten minutes before you fix anything else.
- Enter free showcases that fit, [one at a time](#before-you-enter-anything).

### 5. Next Fest, once

**A game gets one, ever,** and changing the name doesn't get you another ([Valve](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest)). Enter the last one before Early Access, and only if all of these are true:

- [ ] The demo has been out for months, and the common bugs are gone.
- [ ] You have about 2,000 wishlists or more. If you don't, wait for the next one if the plan allows it.
- [ ] Cut C of the trailer is up.
- [ ] You can be at the PC every evening for a week.
- [ ] Early Access starts **after** the festival ends. A game that's already out can't enter.
- [ ] No Playtest is running at the same time. Valve advises against it.

| Before it starts | Do |
| --- | --- |
| About 2 months | Sign up. For June 2027 it closed on 25 April. |
| 5 weeks | Demo in for review, if you want it live for the press preview, which starts 11 days ahead |
| 3 weeks | The demo in for review at the latest. For June 2027 Valve allowed one week more on both, but plan on the shorter time. |
| 3 weeks | Announce the Early Access date, exactly. See the next step. |
| The first two days | Steam shows games more or less at random, then learns who likes what. Be there and answer people. |
| The day after it ends | Say thanks, and post the date again |

### 6. Announce the date, and leave it alone

Since 2026 Steam shows each player a **personal calendar** of what's coming that suits them. It's open to small games, but only with a **specific day** on the page ([Valve](https://partner.steamgames.com/doc/marketing/visibility/personalcalendar?l=english)).

1. Set the exact day **at least 60 days ahead.** Three weeks is the least that gets you onto Steam's front page.
2. Choose a Tuesday to Thursday, two weeks clear of a seasonal sale. That part is my advice, not a Steam rule.
3. **In the last two weeks, don't move it by more than a day.** The game drops off the calendar and doesn't come back until it's out.
4. So set it only when the build is finished, not when it's nearly finished.

Valve's page talks about full releases and about leaving Early Access. **It doesn't say whether a first Early Access launch counts.** Ask Valve's support about two months before you'd set the date. If the answer is no, do it anyway: the date helps, and 1.0 will count.

### 7. Launch

- Steam writes to everybody on the list. Make sure the first build is the one you'd want them to open.
- Be free for the whole week. Fix, answer, sleep.

## The festival calendar

### 2027: skip all of it

| When | What | Why not |
| --- | --- | --- |
| Until 4 Jan | Winter Sale | Sales are for games that are out |
| Closes 10 Jan | [GAMES.GG Indie Fest](https://games.gg/news/indie-game-showcase-submissions-2027/), free | Needs a Steam page and a demo |
| 25 Jan to 1 Feb | Steam's Shop Keeper Fest | The nearest thing to us in the first half, and there's no page yet. It's also for [games about running a store](https://gamineai.com/blog/steam-shop-keeper-fest-2027-prep-worksheet-lock-before-jan-25), and we're a case with a shop in it. |
| February | Next Fest | **Cancelled by Valve** on 30 November 2026, because its review team was behind |
| Late Feb | [itch.io's own event](https://www.gamingonlinux.com/2026/12/after-steam-next-fest-cancellation-indie-store-itch-io-is-going-to-run-their-own/) | Needs something to play. It asks every game to say what was made with AI. |
| 18 to 25 Mar | Spring Sale | |
| 14 to 21 Jun | [Next Fest](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest/june_2027) | You only get one. Sign-up closes 25 April. |
| 24 Jun to 8 Jul | Summer Sale | |
| October | Next Fest, planned | You only get one |
| July onward | Steam's list for the second half | Not published yet |

The other 2027 festivals so far are about sheep, dinosaurs, racing, witches, mountains and other things we aren't ([the full list](https://partner.steamgames.com/doc/marketing/upcoming_events?l=english)). **No Steam festival in 2026 or early 2027 is about committing crimes.** A game must be ["primarily about the theme"](https://partner.steamgames.com/doc/marketing/upcoming_events/themed_sales?l=english), so don't bend it to fit. If Detective Fest comes back after stage 2, when reading the police file is in the game, that one's worth a try.

### From the day there's a page and a demo

The months are what's usual, not a promise: February 2027 shows how fast that changes.

| Usually | What | When to act | Good for us? |
| --- | --- | --- | --- |
| **February, June, October** | Next Fest | Look up the dates a year ahead, sign up 2 months ahead | **Yes, once.** On today's roadmap, Early Access is around early 2030, which makes it October 2029 or February 2030. |
| January and July | Valve publishes the next half-year of themed festivals | Read the list that week, about ten minutes. Entry is one tick box, around 6 weeks ahead. | If the theme is truly ours |
| January to March | Sign-ups for spring and June showcases: Six One Indie, Future Games Show, INDIE Live Expo, IGN | The [list of showcases](https://howtomarketagame.com/festivals) shows who's open | The free ones. A trailer nobody has seen helps most. |
| April to June | Showcases air | Have the page ready that day | |
| Any time | Linux and Steam Deck round-ups | When the demo runs well on a Deck | Yes, where they accept games made with AI |
| March, June, autumn, December | Seasonal sales | Once the game is out | Not before |

**Don't build a demo for somebody else's Steam event.** In December 2026 Valve said it won't approve demo events on Steam run by others in place of the cancelled one ([Inven Global](https://www.invenglobal.com/articles/30233/valve-will-not-approve-third-party-steam-demo-events-to-replace-cancelled-next-fest)).

**Put two reminders in your own calendar now,** for the first Monday of January 2028 and of July 2028: *"Read Steam's festival list."* Nothing before that needs you.

## Before you enter anything

Six questions. One "no" is enough to skip it.

1. **Is it free?** If it isn't, it goes on the [money list](#what-costs-money).
2. **Do they take games made with AI?** We haven't checked any showcase's rules on this. Look for it in their terms, and tick every box about it truthfully. Being thrown out later is worse than not entering.
3. **Do they take games about drugs?** Some stream to all ages. Offer the footage with no product in it.
4. **What do they want, and is it ready?** Most ask for a trailer, five pictures and a playable build.
5. **Do they want something only for them?** A first look is fine. A demo that can't be anywhere else isn't.
6. **Does the entry take less than two hours?** If not, spend the evening on the game.

**About AI and festivals, plainly.** At June 2026's Next Fest, about one demo in eight carried Steam's AI tag, and only one of the ten most played did ([PC Gamer](https://pcgamer.com/gaming-industry/steam-next-fests-top-played-games-include-only-1-of-over-500-demos-with-an-ai-disclosure/)). Some players will skip the game for it. Say it anyway, and expect to do a little worse than the figures above.

## What costs money

**Nothing here gets bought without your yes.** None of it is needed before the page. What the whole launch costs is in the [budget](../business/budget-and-timeline.md).

| What | Price | When | My recommendation |
| --- | --- | --- | --- |
| Steam's fee | $100 | Two months before the page | Yes. There's no way around it. |
| Australian rating | A$890 with footage | Before the public demo | Yes, or leave Australia out at first ([how](../research/age-ratings-and-stores.md#australia-step-by-step)) |
| An artist for the main capsule | Ask three for a price | Before the page | Worth considering. It's the one picture everybody sees. |
| Paid showcases: The MIX (Spring) $600, Independent Games Festival $75, Capital Creative Showcase $35 | As listed for 2027 | After every free one | No |
| A stand at a fair, such as Indie Arena Booth | EUR 3,337 to 5,337 | Never, for one person | No |
| Ads | Roughly $1 for each wishlist, by one marketer's rule of thumb | | No. Google and Meta ban ads that promote drugs and make no exception for games. |
| Buying wishlists, followers or reviews | | | **Never.** They aren't people, and they don't buy the game. |

If somebody writes to offer you "10,000 wishlists", a paid spot on a stream, or asks for a pile of keys to review the game, delete it. That starts the day the page goes up.

## Once a month, twenty minutes

From the day the page is up. Put it on the same evening as the [monthly ten minutes](calendar.md#once-a-month-ten-minutes).

1. Make a sheet once, in LibreOffice Calc, and save it as `~/Dev/Marketing/wishlists.ods`. **Not in the repository,** which is public.
2. Seven columns: *month, wishlists added, removed, total, page visits, demo players, what we did*.
3. Steamworks shows the numbers under **Sales & Activation Reports → Wishlists**, and visits under **Marketing & Visibility → Traffic Breakdown**. They run up to yesterday.
4. Fill in one row. Then use this table, and change **one thing** at a time:

| You see | It's probably | Change |
| --- | --- | --- |
| Few visits | Nobody has heard of it, or the small picture doesn't make them click | More clips of the one that worked. Then the capsule, then the first five [tags](steam-store-page.md#tags-in-order). |
| Visits, but few wishlists | The page doesn't show what's fun | The first four [screenshots](screenshots.md#the-stores-screenshots), the first five seconds of the trailer, the short description |
| Wishlists, but few play the demo | The button is easy to miss, or it asks for too much | Say how long it takes, near the top of the page |
| People play for a few minutes and stop | The game, not the marketing | Watch three people start it. Stop posting until it's better. |
| Many removed in one month | You surprised them, or they waited too long | Read what they wrote. Post something real. |
| One day much higher than the rest | Somebody covered you | Find out who, thank them, and write to two more like them |

Don't look every day. The numbers jump around, and a bad Tuesday means nothing.

## What we couldn't check

- Any showcase's rules on games made with AI or about drugs
- Whether a first Early Access launch appears in Steam's personal calendar
- Festival dates after October 2027. Nobody has published them.
- The wishlist figures come from people who sell marketing advice and from surveys, not from Valve.

## Sources

Read on 22 December 2026. Some were copies stored in late October.

- Valve: [wishlists](https://partner.steamgames.com/doc/marketing/wishlist), [Next Fest rules](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest) and [June 2027](https://partner.steamgames.com/doc/marketing/upcoming_events/nextfest/june_2027), [themed festivals](https://partner.steamgames.com/doc/marketing/upcoming_events/themed_sales?l=english), [all events](https://partner.steamgames.com/doc/marketing/upcoming_events?l=english), [personal calendar](https://partner.steamgames.com/doc/marketing/visibility/personalcalendar?l=english), [release dates](https://partner.steamgames.com/doc/store/release_dates?l=english), [coming soon pages](https://partner.steamgames.com/doc/store/coming_soon?l=english), [tagged links](https://partner.steamgames.com/doc/marketing/utm_analytics?l=english)
- The cancelled festival: [Shacknews](https://shacknews.com/article/151510/steam-next-fest-feb-2027-canceled)
- Dates for early 2027: [PC Gamer](https://www.pcgamer.com/games/steam-reveals-all-the-sale-dates-and-themed-events-for-the-first-half-of-2027/). For 2026: [GamingOnLinux](https://www.gamingonlinux.com/2026/01/valve-reveal-all-the-steam-events-scheduled-for-2026)
- How To Market A Game: [the personal calendar](https://howtomarketagame.com/2026/06/25/how-the-steam-personal-calendar-affects-your-launch/), [June 2026's Next Fest](https://howtomarketagame.com/2026/07/13/did-ai-slop-ruin-steam-next-fest-june-2026/), and the pages linked in the table
