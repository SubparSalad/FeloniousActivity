# The browser game's own web page

*Drafted on 23 December 2026, for the day the game goes public on an address of its own. Nothing has been put online and no account was made. On hold: the browser game was closed on 24 December 2026.*

**The short version.** Here are the words, the pictures and the lines of code for that page, and the same words cut to size for itch.io. It is step 7 of [the groundwork](../research/ads-and-visitor-counts.md#groundwork-that-can-be-built-now). Read it, change what doesn't sound like you, and say so.

Everything in a quote block (with a bar down its left side) is copy, ready to paste. It only says what the game does today. **The browser game has no police yet,** so unlike the [Steam page](steam-store-page.md), nothing here promises a case that builds against you. It leads with the door instead.

## The words

**The browser tab's title** (55 characters):

> Felonious Activity: a crime sim in your phone's browser

**One line for search and shared links** (138 characters):

> A free crime sim for adults. Grow a plant in your closet, weigh and bag it by hand, haggle through the door chain and make rent by Sunday.

**Two sentences for the top of the page:**

> One rented room, one plant and rent due on Sunday. Grow it, weigh it and bag it by hand, then haggle through the chain on your door with regulars who text.

**The line about adults:**

> For adults. This is a made-up story about growing and selling cannabis, not advice, and its people and places are invented.

**Who makes it, and what AI made:**

> One person makes this game, and designs, directs and tests it. Claude, an AI made by the company Anthropic, writes the code and drafted the story, the text messages and the words on this page. The pictures and the logo were drawn by programs Claude wrote. The sounds are cut from free public domain recordings and from sounds made by such programs. Nothing is written or drawn by AI while you play.

It agrees with the Steam page's [AI disclosure](steam-store-page.md#ai-disclosure), with what the browser game really uses ([its sounds](../../Tools/prototype/web/sounds/CREDITS.md), [its pictures](../../Tools/browser-art/README.md)).

## The card a shared link shows

| Part | What it says |
| --- | --- |
| Title | Felonious Activity |
| Text | Someone's at the door. A crime sim for adults: grow, weigh, haggle and make rent. |
| Picture | The share picture below, 1200 x 630 |

<img src="phone-page/share.png" width="600" alt="Felonious Activity in red and blue letters with slats cut through them. Under it, Someone's at the door, and A crime sim for adults, in your phone's browser. Beside it, lit by a warm glow, the game's front door open on its chain with an old man holding a paper bag.">

The logo is the [blinds](logo-and-capsules.md). The door is cut from the screenshot below. It leads with the door and not the plant, as [house rule 3](README.md#house-rules-for-anything-you-publish) asks, so it can be posted in more places.

## The screenshots

Taken from the game as it was on 23 December 2026, on a phone screen of 390 x 844. Put them on the page in this order. **They're stand-ins:** the game's new, rendered look is being built, and today only the closet has it. Take all of them again once the door and the table have it too, and the share picture with them.

<p>
  <img src="phone-page/door.png" width="240" alt="The front door open on its chain. Lenny, an old man with a white mustache and a paper bag, says: It's Lenny. Knock knock. Knock. That was the knock, but out loud.">
  <img src="phone-page/phone.png" width="240" alt="The game's phone showing a text from Lenny that asks for one bag around 1:15 PM, with the order for a quarter and buttons to accept or decline.">
  <img src="phone-page/scale.png" width="240" alt="Buds in the pan of a small scale that reads 7.0 grams, the target, with buttons to add, take back and seal.">
  <img src="phone-page/closet.jpg" width="240" alt="An open closet with a leafy plant in a pot under a hanging lamp, a watering can, a bag of soil, seeds and a jar. A bar at the top shows 60 of 160 dollars toward rent.">
  <img src="phone-page/title.png" width="240" alt="The title screen: Felonious Activity, Suspected of everything, Convicted of nothing, and buttons for New run, Sandbox, Settings and Use a copied save.">
</p>

**The title screen still says it's a prototype** with gray boxes, at the bottom. That's true today. Decide whether it should still say so on the day, and take this picture again if it changes.

## For an itch.io page

What is said here about itch.io comes from stored copies of its pages, so check it against the real form. Keep the page a draft until we've both looked.

**Title:**

> Felonious Activity

**Short description** (91 characters):

> A free crime sim for adults. Grow it, weigh it, haggle through the door chain, make rent.

**Text:**

> One rented room, one plant and rent due on Sunday. Grow it in the closet, weigh and bag it by hand, answer your regulars' texts and haggle with them through the chain on your door. Miss the rent and you're out.
>
> It's an early version, made to be played on a phone held upright. Nothing to install and no sign-up.
>
> For adults. This is a made-up story about growing and selling cannabis, not advice, and its people and places are invented.
>
> One person makes this game, and designs, directs and tests it. Claude, an AI made by the company Anthropic, writes the code and drafted the story, the text messages and the words on this page. The pictures and the logo were drawn by programs Claude wrote. The sounds are cut from free public domain recordings and from sounds made by such programs. Nothing is written or drawn by AI while you play.

**Genre:** Simulation.

**Tags:** weed, crime, management, economy, farming, singleplayer, dark-humor. Where itch.io suggests its own spelling of one, take that. Only "weed" was checked, in [the research](../research/ads-and-visitor-counts.md#which-game-sites-would-take-it).

**Its AI question** ("Generative AI disclosure"): answer **Yes**, and tick **Graphics**, **Sound**, **Text & Dialog** and **Code**. No AI picture or sound generator was used, but Claude wrote the programs that made them, so ticking all four is the safe answer. The question and its four boxes come from [an itch.io forum thread](https://itch.io/t/4309690/generative-ai-disclosure-tagging?before=39).

**Its adult question** (under **Metadata**, then **Classification**): I'd mark it. itch.io says games with [strong adult themes must be labeled](https://itch.io/docs/creators/quality-guidelines), and may delist a page that isn't. The catch is that only people who have switched adult content on will see the game. Whether this game counts is a judgment, so it's your call.

## The lines for the page's head

You don't have to touch these. They're in [head.html](phone-page/head.html): the title, the description, the card for shared links and the icon. Once the game has an address in [website.json](../../Tools/prototype/website.json), [`package-web.sh`](../../Tools/package-web.sh) puts them into the folder you upload, with the address filled in, and adds [share.png](phone-page/share.png) and [icon.png](phone-page/icon.png) (the eye from the logo). Until then the folder keeps today's plain title.

If you change the title, the one line or the card's text above, change it in that file too. The game's own `index.html` never gets them: the test that keeps [the switches](../../Tools/prototype/web/online.js) off also fails when a page we build holds a web address.

## Choices for you

- **"Free".** You picked a free game. If that changes, take the word out of the one line and the short description.
- **"For adults",** with no number. Say if you want "18 and over" or "21 and over".
- **The plant.** The page shows it, in the fourth picture. The shared card doesn't.
- **The word "cannabis".** It's in the line about adults so nobody is surprised. Some places that show links may hold it back.

## Check on the day

- Play a new run and read this page beside it. Cut any line the game no longer does.
- Read itch.io's rules again, as [house rule 7](README.md#house-rules-for-anything-you-publish) says.
- Send the address to yourself and look at the card. That can only be tried once the page is online.
