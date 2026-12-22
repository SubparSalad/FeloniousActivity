# Privacy notice, a draft

*Written on 22 December 2026 from what the code does that day. Not legal advice, and not published. [What it's for and when](README.md).*

Three parts, because three different things exist: people who test, a version that runs in a browser, and a game that isn't built yet. The text in a quote block (with a bar down its left side) is the notice. Everything else is a note for you.

## Part 1: for testers

This one matters first. Testers' names, words and crash files are the first personal information this project will handle.

Fill in the four blanks on your own copy, then print it or send it with the invitation. The [session script](../playtest/running-a-session.md#what-to-say-first) says the short version out loud.

> **What I keep when you test my game**
>
> I'm `[THE NAME YOU GO BY]`, and I'm making a game called Felonious Activity. You can reach me at `[CONTACT EMAIL]`. Testing is for adults only.
>
> **What I write down**
>
> - **Your name,** and when you're free. It's on one list on my own PC. Everywhere else you're a label, such as F2.
> - **What you did and said** while you played, on paper, and your answers on the question sheet.
> - **A list the game makes** of what happened in it and when, such as "watered the plant, 4 minutes in". It has your label on it. The name you type for your product is left out, in case you type your own.
> - **Crash files, only if you send them to me.** They hold your saved game, with that product name in it, and your settings. They can also hold your computer's name, the name you log in with, and folder names.
>
> I don't film you or record your voice. If I ever want to, I'll ask you first, separately.
>
> **Why**
>
> To make the game better, and because you said yes. You can say no to being quoted, to the game's list, or to Claude reading your notes, and still test.
>
> **Who sees it**
>
> - **Your name:** only me.
> - **Notes, answers, the game's list and crash files:** me, and Claude, an AI made by the company Anthropic, which helps me sort them. What Claude reads is sent to Anthropic, which normally keeps it for `[30 DAYS, WITH THE SWITCH IN L2 OFF]`. Its [privacy policy](https://www.anthropic.com/legal/privacy) says more.
> - **Everybody:** what I learned, without your name. The project's pages are public, and they may say something like "two of three testers never touched the lamp". I may quote you without saying who said it.
>
> I don't sell any of it or use it for ads.
>
> **How long**
>
> Your name and any crash files: until `[THREE MONTHS AFTER THIS ROUND OF TESTS]`. Notes without your name: until the first version of the game is finished.
>
> **What you can ask for**
>
> A copy of what I have about you, a correction, or that I delete it. Write to me and I'll do it, and you don't have to say why. What Anthropic already received goes on its own schedule, above. If you live in the EU or the UK, you can also complain to your country's data protection authority.

**For you:**

- **Keep the promise about names.** Don't give Claude the list, and black out a name before you photograph a sheet.
- **When somebody asks you to delete:** their line in your list, their sheets and photos, their log and crash files in `~/Dev/Playtests/`, and your own backup of that folder. Then look for their label in the round's `findings.md`.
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
> - **A list of what happened in your last 20 games,** with the date each one started. It makes the playtest report in the menu. The name you typed isn't in it.
> - **Your settings,** and which hints you've already seen.
>
> **I only see any of it if you send it to me.** "Copy the report" and "Copy the save" put it on your clipboard, and you decide where to paste it. A copied save has the name you typed in it.
>
> **To delete it,** clear this site's data in your browser's settings.
>
> **The page itself is on claude.ai,** which belongs to the company Anthropic. Like any website, it can see that a device opened the page, and it may use cookies of its own. Its [privacy policy](https://www.anthropic.com/legal/privacy) covers that part.
>
> Questions: `[CONTACT EMAIL]`. Last changed: `[DATE]`.

### Before the browser version goes public

1. **A delete button.** The code can already delete the run and the lists, but no button does it, and the settings and the title screen's summary of the last run would stay behind. One button should clear all of it.
2. **The lists of what happened.** They're for your playtests, not for the player. EU rules let a page keep what a visitor asked for, such as a saved game, without a consent question. A log made for the developer is less clear, even if it never leaves the device. The simple way out is to switch it on only for testers.
3. **The credits.** [Its libraries' notices](credits.md#the-browser-version) belong on the page.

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

Do this once with the first Shipping build, then again whenever a plugin is added. It takes ten minutes. The command hasn't been tried with the game yet.

1. Start the game and play for five minutes.
2. Leave it running. Press the **Super** key (the Windows key), type `Konsole`, and press Enter.
3. Type this and press Enter: `ss -tuanp | grep -i felonious`
4. **Nothing printed** means the game has no connection open. That's what the notice promises.
5. **Any line at all:** copy it and ask Claude which part of the game opened it and how to turn it off.
6. In Dolphin press **Ctrl+H**, then go to **Home**, `.config`, `Epic`, `FeloniousActivity`, `Saved`. Look through the folders. Anything the notice doesn't mention goes in the notice.

In a *test* build, Unreal can open connections of its own for its tools. Only the Shipping build counts here.

## Where each claim comes from

| Claim | How it was checked |
| --- | --- |
| The browser version sends nothing and sets no cookies | Played in Chromium on 22 December 2026, from a new run through a harvest to a named bag, with every request recorded. It asked only for its own files. Nothing in its source sends anything either. This was a copy on a PC, not the claude.ai link, so what that site adds, and whether clearing its data works on a phone, is still to try |
| The product name is in the save and never in the logs | In that run the bag was named "Zebra Quilt". It was in the save, and not in the log or the report |
| It keeps 20 logs, the settings and a summary of the last run | `Tools/prototype/core/core.js`, `Tools/prototype/web/settings.js` and `Tools/prototype/web/main.js`, and what the browser held after the run |
| No button deletes them | No screen calls the core's `forget()` |
| The game's save stays on the PC | The [saving page](../../Plugins/FeloniousSim/Saving.md) and the simulation plugin's source, which has nothing that contacts a website or a server of ours. **Not checked in a running game** |
| The playtest log holds a label and no name | [The log's privacy rules](../playtest/session-log.md#privacy) and its tests. It's off unless you start it, and the game's half isn't built yet |
| Epic gets no crash reports from a packaged game | [Epic's page](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) says so, and that the crash sender isn't included by default |
| Crash files and logs can hold a computer's name and a login name | A log from Unreal's editor that somebody posted on Epic's forum has both (not linked here, to spare them). Not seen yet in a packaged build of ours |
| Claude reads testers' notes and crash files | The kit tells you to ask it, in [findings](../playtest/findings.md#writing-one-down) and [making a build](../guides/making-a-build.md#part-6-when-it-crashes-for-somebody-else) |

[What would change this notice](README.md#what-would-change-these-pages) is on the overview page.
