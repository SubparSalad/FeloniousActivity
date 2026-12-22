# Your first month

This takes you from never having opened Unreal to walking around a gray-box version of the run-down studio and picking up a watering can, built the way the real game will be built. It's aimed straight at the one-room demo, so nothing here is a detour: every session either teaches a skill the demo needs or builds a piece of it.

It's written for this project's setup: CachyOS, Unreal Engine 5.9 for Linux, VS Code and Claude Code. Where Linux works differently from the Windows tutorials you'll find online, the session says so. The full list is in [Unreal on Linux](../unreal-on-linux.md).

## How it works

- **20 sessions over 4 weeks.** Each week has four weeknight sessions of about 2 hours and one weekend session of about 5 hours.
- **One catch-up slot a week, and one day fully off.** Use the spare weeknight or weekend day to finish a session that ran over, repeat one that didn't stick, or just play around. Everyone falls behind sometimes; that's what the slot is for.
- **Stop at "Done when".** Each session ends with a short check. If you can tick every line, you're done, even if it took 40 minutes. If you can't, carry it into the next sitting rather than starting something new.
- **Two projects.** Weeks 1 and 2 happen mostly in a **Sandbox** project, a practice copy of Epic's First Person template that lives outside the repository and is never saved to GitHub. Break it freely. Weeks 3 and 4 happen in the **real project**, where every working step gets committed.
- **You do the hands-on editor work; Claude writes the code.** You'll place, light and test things yourself, because that's how the editor sticks. When a session needs C++, Claude writes it, builds it and explains it.

## The four weeks

| Week | You end the week with | Where |
| --- | --- | --- |
| [1. Install and explore](week-1.md) | Unreal running on your PC, the editor under your fingers, a lit room, and the real project on GitHub | Sandbox, then the real project |
| [2. Blueprints in the sandbox](week-2.md) | A can you can pick up with E, carry and drop, built by you in Blueprints | Sandbox |
| [3. Gray-box the studio](week-3.md) | The studio apartment, to scale and lit, and on Saturday you walk around it | Real project |
| [4. Pick it up, the real way](week-4.md) | A watering can you can pick up in your studio, working with two players, merged, and the first roadmap box ticked | Real project |

## Sessions at a glance

| # | When | Session |
| --- | --- | --- |
| 1 | Weeknight | [Install the tools](week-1.md#session-1-install-the-tools) |
| 2 | Weeknight | [Install Unreal and make a sandbox](week-1.md#session-2-install-unreal-and-make-a-sandbox) |
| 3 | Weeknight | [Find your way around the editor](week-1.md#session-3-find-your-way-around-the-editor) |
| 4 | Weeknight | [Light a dark room](week-1.md#session-4-light-a-dark-room) |
| 5 | Weekend | [Make the real project](week-1.md#session-5-make-the-real-project) |
| 6 | Weeknight | [Your first Blueprint](week-2.md#session-6-your-first-blueprint) |
| 7 | Weeknight | [Variables and debugging](week-2.md#session-7-variables-and-debugging) |
| 8 | Weeknight | [Press E](week-2.md#session-8-press-e) |
| 9 | Weeknight | [What am I looking at?](week-2.md#session-9-what-am-i-looking-at) |
| 10 | Weekend | [Pick it up](week-2.md#session-10-pick-it-up) |
| 11 | Weeknight | [Plan the room](week-3.md#session-11-plan-the-room) |
| 12 | Weeknight | [Floor, walls and ceiling](week-3.md#session-12-floor-walls-and-ceiling) |
| 13 | Weeknight | [Door, window, closet and furniture](week-3.md#session-13-door-window-closet-and-furniture) |
| 14 | Weeknight | [Light the studio](week-3.md#session-14-light-the-studio) |
| 15 | Weekend | [Walk around your room](week-3.md#session-15-walk-around-your-room) |
| 16 | Weeknight | [Why the server is in charge](week-4.md#session-16-why-the-server-is-in-charge) |
| 17 | Weeknight | [Write the pick-up spec](week-4.md#session-17-write-the-pick-up-spec) |
| 18 | Weeknight | [Claude builds it, you test it](week-4.md#session-18-claude-builds-it-you-test-it) |
| 19 | Weeknight | [Two players and polish](week-4.md#session-19-two-players-and-polish) |
| 20 | Weekend | [Month checkpoint](week-4.md#session-20-month-checkpoint) |

## Start every session the same way

1. Open a terminal and go to the project: `cd ~/Dev/FeloniousActivity`
2. With Unreal closed, get the latest version: `git pull`
3. Start Claude Code: `claude`
4. Tell it where you are:

   > I'm on session 7 of the first-month guide. Read that session in docs/guides/first-month and coach me through it. I'll do the editor steps myself.

Claude reads the session, answers questions as you go, checks your work where it can, and does the code parts. See [Working with Claude](../working-with-claude.md) for how to get the most out of it.

## End every session the same way

1. In Unreal: **File → Save All** (Ctrl+Shift+S).
2. In the real project, commit and push what works, as in [Saving your work](../saving-your-work.md). The session suggests a commit message. In the sandbox there's nothing to commit.
3. Ask Claude: *"Quiz me with three quick questions on what we did today."* Recalling something the same day is the cheapest way to remember it next week.

## Keep these open on your phone

- [Unreal words](../unreal-words.md): every term these sessions use, in plain words.
- [Testing your work](../testing-your-work.md): the keys to use while playing, and how to report a problem so it gets fixed fast.
- [Unreal on Linux](../unreal-on-linux.md): what's different from Windows tutorials, and what to do when the editor misbehaves.

## After the month

The next box on the [roadmap](../../roadmap.md) is a plant that grows through visible stages. [Session 20](week-4.md#session-20-month-checkpoint) ends with asking Claude to plan month two the same way: weeknight-sized sessions, each ending with something that works.

The [build weeks](../build-weeks/README.md) are that plan, written out ahead: version one of the one-room demo, week by week, in the same format as these sessions, from switching on the simulation plugin to the fun check.
