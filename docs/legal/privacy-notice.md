# Privacy notice, a draft

*Written on 22 December 2026 from what the code does that day. Not legal advice, and not published. [What it's for and when](README.md).*

Three parts, because three different things exist: people who test, a version that runs in a browser, and a game that isn't built yet. The text in a quote block (with a bar down its left side) is the notice. Everything else is a note for you.

## Part 1: for testers

This one matters first. Testers' names, words and crash files are the first personal information this project will handle.

Fill in the three blanks on your own copy, then print it or send it with the invitation. The [session script](../playtest/running-a-session.md#what-to-say-first) says the short version out loud.

> **What I keep when you test my game**
>
> I'm `[THE NAME YOU GO BY]`, and I'm making a game called Felonious Activity. You can reach me at `[CONTACT EMAIL]`. Testing is for adults only.
>
> **What I write down**
>
> - **Your name,** and when you're free. It's on one list on my own PC. Everywhere else you're a label, such as F2.
> - **What you did and said** while you played, and your answers on the question sheet. It's on paper, and I take photos of the sheets.
> - **A list the game makes** of what happened in it and when, such as "watered the plant, 4 minutes in". It has your label on it. The name you type for your product is left out, in case you type your own.
> - **Your saved game,** if you play on my computer. It has that product name in it. I delete it after the session, unless you're coming back to play on.
> - **Crash files.** If you play on your own computer, I only get them if you send them. They hold your saved game and your settings, and they can also hold your computer's name, the name you log in with, and folder names.
>
> I don't film you or record your voice. If I ever want to, I'll ask you first, separately.
>
> **Why**
>
> To make the game better, and because you said yes. You can say no to being quoted, to the game's list, or to Claude reading your notes, and still test.
>
> **Who sees it**
>
> - **The list with your name:** only me.
> - **Notes, answers, photos of the sheets, the game's list and crash files:** me, and Claude, an AI made by the company Anthropic, which helps me sort them. If a crash file shows your login name, Claude sees that too.
> - **Anthropic** gets what Claude reads, and keeps it until I delete that chat, then for up to 30 days. It can keep it longer if its safety checks flag something or the law asks it to. [Its own page](https://privacy.claude.com/en/articles/10023548-how-long-do-you-store-my-data) has the details.
> - **Everybody:** what I learned, without your name. The project's pages are public, and they may say something like "two of three testers never touched the lamp". I may quote you without saying who said it.
>
> I don't sell any of it or use it for ads.
>
> **How long**
>
> Your name, any crash files, and the chats where Claude read your things: until `[THREE MONTHS AFTER THIS ROUND OF TESTS]`. Notes without your name: until the first version of the game is finished.
>
> **What you can ask for**
>
> A copy of what I have about you, a correction, or that I delete it. Write to me and I'll do it, and you don't have to say why. That includes deleting the chats where Claude read your things. If you live in the EU or the UK, you can also complain to your country's data protection authority.

**For you:**

- **Keep the promise about names.** Don't give Claude the list, and black out a name before you photograph a sheet.
- **When somebody asks you to delete,** or the three months are over, go through all of these:
  1. Their line in your list.
  2. Their sheets, and the photos of them.
  3. Their log, save and crash files in `~/Dev/Playtests/`, and in your own backup of that folder.
  4. Their label in the round's `findings.md`.
  5. The Claude chat that read their things. On claude.ai, open it, click its name at the top, and choose **Delete**. If you used Claude Code on your PC, also go to **Settings** on claude.ai, search for **Delete sessions stored by Anthropic**, and click **Delete**. That removes every session from your PC, not only this one.
  6. Claude Code's own copies on your PC. In Dolphin press **Ctrl+H**, then go to **Home**, `.claude`, `projects`, and open the folder named after the project. The files ending in `.jsonl` are past chats: delete the ones from the days Claude read testers' things. Leave a folder called `memory` alone. Most of these go by themselves after 30 days.
- **A bug report on GitHub is public.** Before you paste part of a log, take out the computer's name, the login name and folder paths. A log somebody posted on Epic's forum had all three in it.

## Part 2: for the browser version

For the page made from [`Tools/prototype`](../../Tools/prototype/README.md). Its link is private today, so this waits until more people get it.

> **What this page keeps**
>
> This is a small test version of Felonious Activity. It's for adults only.
>
> **It keeps your game in this browser, on this device.** It sends nothing to me. There's no account, no ads, and nothing that follows you to other pages.
>
> What it keeps:
>
> - **Your run,** so you can continue. That includes the name you typed for your product.
> - **Your sticker book,** with every name you typed for a product. It stays when you start a new run.
> - **What you were in the middle of,** such as a half-typed name.
> - **That you've seen the picture for the first sale of your own bud.**
> - **A list of what happened each time you played,** with the date and time you started. It keeps the last 20, and makes the report under Settings, About, For testers. The name you typed isn't in it.
> - **Your settings,** which hints you've already seen, and the numbers you set in the Sandbox.
> - **When a regular last wrote because you were away,** and how many days you've dropped in.
>
> **I only see any of it if you send it to me.** "Copy the report", "Copy the save" and "Copy my numbers" put it on your clipboard, and you decide where to paste it. A copied save has the name you typed in it.
>
> **To delete it,** open **Settings**, then **About**, and press **Delete everything**. Clearing this site's data in your browser's settings does the same.
>
> **The page itself is on claude.ai,** which belongs to the company Anthropic. Like any website, it can see that a device opened the page, and it may use cookies of its own. If a new version comes out while you have the page open, claude.ai reloads it and carries your run over, the name you typed included. Its [privacy policy](https://www.anthropic.com/legal/privacy) covers that part.
>
> Questions: `[CONTACT EMAIL]`. Last changed: `[DATE]`.

### On its own website, with the counter on

*Written on 24 December 2026 for the day the game has [a website of its own](../research/ads-and-visitor-counts.md#your-own-website-the-picked-route). Nothing is online, and the counter is switched off.*

It takes the place of the notice above. `Tools/package-web.sh` makes the page `privacy.html` from these words and fills in the two blanks, so there's nothing to copy. Change the words here and nowhere else. The game says the short version under **Settings**, **About**, with a link to that page.

> **Privacy in Felonious Activity, the browser game**
>
> I'm `[THE NAME YOU GO BY]`, and I make this game. You can reach me at `[CONTACT EMAIL]`. The game is for adults only. There's no account, and there are no ads from other companies.
>
> **What's counted**
>
> To see whether anybody plays, and where people stop, the page counts six moments:
>
> - the page was opened
> - a run was started or continued
> - a first harvest
> - a first sale
> - a day in the game ended
> - somebody came back on another day
>
> The game sends only the moment's name. Your own name isn't sent, and neither is anything you type or anything that happens in a Sandbox run. Your browser adds what it tells every website: its name and version, whether you're on Android, Windows or something else, and your language. Nothing is counted until you've said that you're an adult.
>
> To tell a first time from a second, the page looks at your sticker book and at how many days you've played. The game keeps both on your device anyway, and neither is sent. The page for playing with friends keeps a sticker book of its own, so it counts on its own too.
>
> **Who does the counting**
>
> GoatCounter, a counting service run from Ireland, on computers in Finland and Germany. Like any website, it sees your internet address and what your browser tells it. It says that it remembers your address for up to 8 hours, so one visit isn't counted twice, then forgets it, and never writes it down.
>
> What it keeps is totals: how many visits reached each moment, hour by hour, and how many came from each country, kind of browser, kind of device and language. I can't tell from them who you are. I keep the totals for as long as the game is online. [GoatCounter's own privacy page](https://www.goatcounter.com/help/privacy) says more.
>
> **To switch it off**
>
> Open **Settings**, then **Controls**, and switch off **Count my visits**. Nothing is counted from then on in this browser, until you switch it on yourself. If your device has no storage left, the page may forget your choice when it closes. **Delete everything** deletes your choice too. The next time you open the page, it asks again whether you're an adult, and counts after a yes.
>
> **What stays on your device**
>
> - **Your run,** so you can continue. If you named what you grew, the name is in it.
> - **Your sticker book,** with every name you gave what you grew. It stays when you start a new run.
> - **A list of what happened each time you played,** with the date, the time you started and how long you played. It keeps the last 20. The names aren't in it.
> - **What you were in the middle of,** such as a half-typed name.
> - **That you've seen the picture for the first sale of your own bud.**
> - **Your settings,** which hints you've already seen, and the numbers you set in the Sandbox.
> - **The days you've played:** how many, and the last one. And when a customer last wrote to you because you were away.
> - **That you said you're an adult.**
> - **More runs, each with a sticker book and a list of its own,** if you use the page for playing with friends. Up to three saves that the players chose not to go on with are kept there too. Also the name you typed there and a key for each room you were let into. The others in the room see your name, and the computer that runs the room keeps it, with your key scrambled.
>
> Apart from the totals above, I only see any of it if you copy it and send it to me. The page sets no cookies, the small files that websites use to know you again.
>
> To delete it all, close any other tab that has the game open. Then open **Settings**, **About** on the game's main page and press **Delete everything**. On the page for playing with friends, that button leaves your own run and what goes with it.
>
> **The website itself**
>
> Cloudflare, an American company, keeps the page and sends it to you. Each time the page loads something, it sees your internet address and what your browser tells it. [Its privacy policy](https://www.cloudflare.com/privacypolicy/) covers that part.
>
> **Why I may do this, and what you can ask**
>
> I want to know whether the game works, and counting totals does you no harm. The law calls a reason like that a "legitimate interest". You can say no at any time with the switch.
>
> You can ask what I have about you, and ask me to correct it, delete it or stop. The totals don't say which visit was yours, so I can't find you in them. If you write to me, I use your message to answer you, and delete it when we're done. If you live in the EU or the UK, you can also complain to the office in your country that looks after privacy, called the data protection authority.
>
> Last changed: 24 December 2026.

**For you, when the counter goes on:**

- In GoatCounter, leave the option that collects **individual pageviews** off. It's off when you start. With it on, every visit gets a line of its own, and the notice above isn't true any more.
- Look at whether it counts places by state as well as by country. If so, switch that off, or say it in the notice.
- If the page ends up somewhere else than Cloudflare, that paragraph has to change.
- Whether "legitimate interest" holds is [a question for the lawyer](README.md#what-to-ask-a-lawyer).
- **Your name.** The name you go by is what goes in. Whether the law where you live wants your legal name there, or an address, is on the lawyer's list too.

### When Google's ads are on

A draft, so we know what's coming. No page is made from it. Google's rules have to be read again on that day, and the game needs a place to change the answer, which isn't built. Four things in the notice above stop being true on that day, and have to change there and in the game: that there are no ads from other companies, that only a moment's name is sent, that there are no cookies, and that **Delete everything** deletes it all, because the page can't delete Google's cookies. This comes in:

> **Ads**
>
> After a day in the game ends, you may see an ad from Google. That's once per day in the game at most, and never on the first.
>
> To show ads, to count them and to catch cheating, Google and the companies it works with may store cookies on your device, read them, and use your internet address. [How Google uses what it gets](https://policies.google.com/technologies/partner-sites) says more.
>
> If you're in the EU, the UK or Switzerland, a question comes first, and a no is as easy as a yes. You can change your answer at any time under `[WHERE THE BUTTON IS]`.
>
> I ask Google for ads that aren't picked for you by what you did elsewhere. **Delete everything** doesn't remove Google's cookies. Your browser's settings do.

### Before the browser version goes public

1. **The lists of what happened.** They're for your playtests, not for the player. EU rules let a page keep what a visitor asked for, such as a saved game, without a consent question. A log made for the developer is less clear, even if it never leaves the device. The simple way out is to switch it on only for testers.
2. **What claude.ai does with a run it carries over.** The page hands it the whole save, and I couldn't find out whether that stays on the device. Check it on the real link. If nobody can say, take it out: `keepAcrossUpdates()` in `Tools/prototype/web/main.js`. The save in the browser survives a reload anyway.

Already on the page, under **Settings, About**: the button that deletes everything, and [its libraries' notices](credits.md#the-browser-version).

## Part 3: for the game

There's no Unreal game yet. This is what the code written for it does, so [check it](#check-it-on-the-first-build) on the first real build.

> **Privacy in Felonious Activity**
>
> **The game sends nothing to us.** There's no account, no ads, and nothing that counts what you do.
>
> **It saves these on your own computer:**
>
> - **Your run,** and a backup of it. The name you give your product is in it.
> - **Your settings.**
> - **Crash files,** if the game crashes. They stay on your computer unless you send them to somebody.
>
> On Linux and the Steam Deck they're in `~/.config/Epic/FeloniousActivity/Saved/`. Windows: `[FOLDER, ONCE THERE'S A WINDOWS BUILD]`. Delete that folder and it's all gone, your run included.
>
> **If you write to us** or send crash files, we use them to answer you and fix the problem, and delete them within `[THREE MONTHS]`. Claude, an AI made by the company Anthropic, may help us read them.
>
> **If you got the game on Steam,** Valve handles your account, your payment and your Steam profile, under [its own privacy policy](https://store.steampowered.com/privacy_agreement/). We don't get your payment details.
>
> **You can ask** what we have about you, and ask us to correct or delete it. If you live in the EU or the UK, you can also complain to your country's data protection authority.
>
> The game is for adults, and we don't knowingly keep anything about children.
>
> If this changes, the new version will say so before anything new is collected.
>
> `[LEGAL NAME OR COMPANY]`, `[CONTACT EMAIL]`, `[POSTAL ADDRESS, IF THE LAWYER SAYS IT'S NEEDED]`. Last changed: `[DATE]`.

### Check it on the first build

Do this once with the first Shipping build, then again whenever a plugin is added. It takes ten minutes. It writes down every time the game reaches for a network, from the moment it starts until you quit. The commands were tried on a small test program, not on the game.

1. Press the **Super** key (the Windows key), type `Konsole`, and press Enter.
2. Install the tool that writes it down, once: `sudo pacman -S strace`
3. Start the game through it, with your build's number in place of `0.1.0`. It's all one line:

   ```fish
   strace -f -e trace=%net -o ~/net.txt ~/Dev/Builds/0.1.0/Linux/FeloniousActivity.sh
   ```

4. Play for five minutes, then quit from the game's menu. It runs slower than usual, and that's fine.
5. Type `grep AF_INET ~/net.txt` and press Enter.
6. **Nothing printed** means it never reached for a network in those five minutes. That's a good sign and not a proof: something that happens once a day, or only after a crash, wouldn't show.
7. **Any line at all:** copy it and ask Claude which part of the game did it and how to turn it off. A line with `127.0.0.1` is the PC talking to itself, and still worth asking about.
8. In Dolphin press **Ctrl+H**, then go to **Home**, `.config`, `Epic`, `FeloniousActivity`, `Saved`. Look through the folders. Anything the notice doesn't mention goes in the notice.

In a *test* build, Unreal can open connections of its own for its tools. Only the Shipping build counts here.

## Where each claim comes from

| Claim | How it was checked |
| --- | --- |
| The browser version sends nothing to you and sets no cookies | Played in Chromium on 22 December 2026, from a new run through a harvest to a named bag, with every request recorded. It asked only for its own files. One thing in its source hands data to somebody else: `keepAcrossUpdates()`, which gives claude.ai the save so it can carry a run over to a new version. It does nothing outside claude.ai, so this test couldn't try it. This was a copy on a PC, not the claude.ai link, so what that site adds, and whether clearing its data works on a phone, is still to try |
| The website's counter sends only a moment's name, with no cookie and no page address | On 24 December 2026 a trial copy of the game with the counter on was played in Chromium against a pretend counter on the same PC, and every request was written down. [Its test](../../Tools/prototype/build/count.test.mjs) checks the same without a browser. It wasn't tried with GoatCounter itself, because that needs an account |
| What GoatCounter sees, keeps and for how long, and where | Its own [privacy page](https://www.goatcounter.com/help/privacy), [how it tells visits apart](https://www.goatcounter.com/help/sessions) and [terms](https://www.goatcounter.com/help/terms), read on 24 December 2026. It's their word, and nobody outside can check it |
| The product name is in the save and never in the logs | In that run the bag was named "Zebra Quilt". It was in the save, and not in the log or the report |
| It keeps 20 logs (one for each time somebody starts or continues), the settings, the numbers tried and a summary of the last run | `Tools/prototype/core/core.js`, and `settings.js`, `sliders.js` and `main.js` in `Tools/prototype/web`, and what the browser held after the run |
| **Delete everything** leaves nothing behind | Pressed in Chromium on 22 December 2026, in the middle of a run with other numbers, other settings and three logs. The browser held nothing for the page afterwards |
| The game's save stays on the PC | The [saving page](../../Plugins/FeloniousSim/Saving.md) and the simulation plugin's source, which has nothing that contacts a website or a server of ours. **Not checked in a running game** |
| The playtest log holds a label and no name | [The log's privacy rules](../playtest/session-log.md#privacy) and its tests. It's off unless you start it, and the game's half isn't built yet |
| Epic gets no crash reports from a packaged game | [Epic's page](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) says so, and that the crash sender isn't included by default |
| Crash files and logs can hold a computer's name and a login name | A log from Unreal's editor that somebody posted on Epic's forum has both (not linked here, to spare them). Not seen yet in a packaged build of ours |
| Claude reads testers' notes and crash files | The kit tells you to ask it, in [findings](../playtest/findings.md#writing-one-down) and [making a build](../guides/making-a-build.md#part-6-when-it-crashes-for-somebody-else) |

[What would change this notice](README.md#what-would-change-these-pages) is on the overview page.
