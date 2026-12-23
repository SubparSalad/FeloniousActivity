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
> - **A list of what happened each time you played,** with the date and time you started. It keeps the last 20, and makes the playtest report in the menu. The name you typed isn't in it.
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
| The product name is in the save and never in the logs | In that run the bag was named "Zebra Quilt". It was in the save, and not in the log or the report |
| It keeps 20 logs (one for each time somebody starts or continues), the settings, the numbers tried and a summary of the last run | `Tools/prototype/core/core.js`, and `settings.js`, `sliders.js` and `main.js` in `Tools/prototype/web`, and what the browser held after the run |
| **Delete everything** leaves nothing behind | Pressed in Chromium on 22 December 2026, in the middle of a run with other numbers, other settings and three logs. The browser held nothing for the page afterwards |
| The game's save stays on the PC | The [saving page](../../Plugins/FeloniousSim/Saving.md) and the simulation plugin's source, which has nothing that contacts a website or a server of ours. **Not checked in a running game** |
| The playtest log holds a label and no name | [The log's privacy rules](../playtest/session-log.md#privacy) and its tests. It's off unless you start it, and the game's half isn't built yet |
| Epic gets no crash reports from a packaged game | [Epic's page](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine) says so, and that the crash sender isn't included by default |
| Crash files and logs can hold a computer's name and a login name | A log from Unreal's editor that somebody posted on Epic's forum has both (not linked here, to spare them). Not seen yet in a packaged build of ours |
| Claude reads testers' notes and crash files | The kit tells you to ask it, in [findings](../playtest/findings.md#writing-one-down) and [making a build](../guides/making-a-build.md#part-6-when-it-crashes-for-somebody-else) |

[What would change this notice](README.md#what-would-change-these-pages) is on the overview page.
