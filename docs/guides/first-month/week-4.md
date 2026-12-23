# Week 4: Pick it up, the real way

**By the end of this week** a gray-box watering can sits on the studio table. You can walk up to it, press E to pick it up, carry it and drop it, and a second player sees all of it. It's built the way CLAUDE.md says the whole game is built: the server decides, and the player's PC only asks. It's merged into `main`, and the first box on the roadmap is ticked.

The watering can is the first thing the player will need when the plant arrives next month, so this is real demo work, not practice.

This week is in the **real project**, and it's mostly you directing and testing while Claude writes the code.

[← Week 3](week-3.md) · [The first month](README.md)

---

## Session 16: Why the server is in charge

*Weeknight, about 2 hours*

**Goal:** see with your own eyes why the sandbox pick-up wouldn't work in the real game.

In a multiplayer game every player runs their own copy of the game. One copy is the **server** (in co-op, the player who hosts); the others are **clients**. The server's copy is the truth. When a client wants to do something, it sends a request, such as "pick up can 3". The server checks it (is the can in reach? is someone already holding it?) and, if it's allowed, makes it happen and tells every client. This is what CLAUDE.md means by *the server is in charge*. Solo play is simply a server with one player, so the game works the same way alone.

Your sandbox can doesn't do any of that. Let's watch it break.

1. Open the **Sandbox** and your room with the cans from [session 10](week-2.md#session-10-pick-it-up).
2. Next to Play, open **⋮**, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Play. Two windows open; their titles say which is the server and which is the client. Put them side by side.
3. In the **client** window, pick up a can and walk around. Watch the **server** window.
4. Now the other way: pick up a can in the **server** window and watch the client window.
5. Write down what you saw in each case.
6. Ask Claude:

   > In my sandbox, picking up a can with two players only shows in the window where I did it. Here's what I saw: (your notes). Explain why in plain words, and how the real game will avoid it.

7. Then ask it to walk you through the **Engine and architecture** section of CLAUDE.md, one sentence per line, in plain words.

New words this session: **replication**, **authority**, **listen server**, **RPC**. They're all in [Unreal words](../unreal-words.md#multiplayer).

**Done when:**

- [ ] You've seen the can move in one window and not the other
- [ ] You can explain in two sentences why that happens, and what "the server is in charge" means

---

## Session 17: Write the pick-up spec

*Weeknight, about 2 hours*

**Goal:** a clear description of the feature, and a plan from Claude you understand and agree with, before any code is written.

Deciding what the game should do is your job as designer. Here's a starting spec. Read it, change anything you'd like to work differently, and add anything missing.

> **Pick up the watering can**
>
> - A watering can sits on the studio table. It's a gray box for now: a cylinder with a thin spout.
> - Looking at it within reach, about 2 meters, and pressing E puts it in your hands, in front of you and a little to the right. It follows where you look.
> - Pressing E again drops it in front of you. It falls and lands on the floor, and never ends up inside a wall or under the floor.
> - You can't pick it up through a wall, from across the room, or while you're already holding it.
> - With two players: when one picks it up, the other sees it in that player's hands. Only one player can hold it. If both press E at the same moment, one gets it and the other gets nothing.
> - Once it's dropped, either player can pick it up.
> - Nice to have: while you look at it, a small prompt says **E  Pick up**.

1. **Make it an issue.** On GitHub, open **Issues → New issue → Feature or idea**. Title `Idea: pick up the watering can`, paste your spec, choose **Stage 1**. The issue is the to-do; the pull request will close it.
2. **Plan with Claude.** In Claude Code, press **Shift+Tab** until it shows *plan mode*, so it plans without changing files. Then:

   > Session 17 of the first-month guide. Here's the spec for picking up the watering can: (paste it). Plan how to build it the way CLAUDE.md says, with an Interact action through the Gameplay Ability System and the server deciding. Explain in plain words what runs on the server and what on my PC, what you'll make and where, which numbers I'll be able to tune without code, and how I'll test it. Don't write any code yet.

3. **Question the plan** before you approve it. Good questions:
   - What exactly does my PC send to the server when I press E?
   - What does the server check before it says yes?
   - What does the other player's window see, and when?
   - Where do the reach distance and hold position live, so I can tune them?
   - Can this be done in two sessions? If not, what's the smallest first piece?
4. When you're happy, approve the plan and ask Claude to start on a branch called `mcp/pick-up`.

**Why the Gameplay Ability System?** It's Epic's system for player actions in multiplayer games. Setting it up takes some work once, and then every later action (water, harvest, weigh, bag, sell) is built the same way. That's why CLAUDE.md picks it now, even for something as small as picking up a can.

**Done when:**

- [ ] The spec is an issue on GitHub
- [ ] You can explain Claude's plan back to it in your own words, and you've approved it
- [ ] Work has started on the `mcp/pick-up` branch

---

## Session 18: Claude builds it, you test it

*Weeknight, about 2 hours*

**Goal:** picking up and dropping the watering can works for one player.

1. Start the session the usual way and tell Claude to carry on with the plan. Close and reopen the editor when it asks.
2. When the watering can Blueprint exists, **dress it**: give it a gray cylinder body and a thin cylinder spout, so it reads as a watering can from across the room. Then place it on the table in `L_Studio`. Where things go is your call.
3. **Test solo**, one spec line at a time. Use the habits in [Testing your work](../testing-your-work.md): try the normal way, then try to break it (spam E, jump, look straight down, drop it against a wall, try through the closet wall).
4. **Report each problem precisely.** For example:

   > When I drop the can while facing the wall from close up, it ends up half inside the wall. Steps: stand against the north wall, look at it, press E twice. Expected: it drops beside me.

5. Let Claude fix, rebuild and ask you to test again.

**Done when:**

- [ ] Solo, every one-player line of the spec passes, or every failure has been reported to Claude
- [ ] The work so far is committed on `mcp/pick-up` (ask Claude to commit and push)

---

## Session 19: Two players and polish

*Weeknight, about 2 hours*

**Goal:** every line of the spec passes with two players, and holding the can feels right.

1. **Two-player test.** Play with 2 players as a listen server, windows side by side. Go through each two-player line:
   - [ ] The client picks it up: the server window shows it in the client's hands
   - [ ] The server picks it up: the client window shows it in the server player's hands
   - [ ] One holds it: the other can't take it
   - [ ] Both press E at the same moment (as close as you can manage): one gets it, the other gets nothing, and both windows agree
   - [ ] One drops it: the other picks it up
2. **Test with a slow connection.** A friend's game won't be as fast as two windows on one PC. In **Edit → Editor Preferences → Level Editor → Play**, under **Multiplayer Options**, turn on **Network Emulation** and pick a bad profile. Play again as the client. If picking up feels delayed or jumpy, tell Claude exactly what you see. Turn emulation off afterwards.
3. **Polish the feel.** Ask Claude where the tuning numbers live, then try different values: reach distance, how far in front and to the side the can is held, how far it's dropped. Change one at a time and play after each. Tunable numbers belong in data, not code, so you shouldn't need Claude to change them.
4. **Nice to have:** if there's time, ask Claude for the **E  Pick up** prompt.

**Done when:**

- [ ] Every line of the spec passes with two players
- [ ] The numbers you tuned are committed, as `balance: hold the watering can lower and closer`, or whatever you changed

---

## Session 20: Month checkpoint

*Weekend, about 5 hours*

**Goal:** the month's work merged, the roadmap updated, a build you can run outside the editor, and a plan for month two.

1. **Final test pass.** Close the editor, reopen it, and run the whole spec again, solo and with two players. Run `bash Tools/check-repo.sh`.
2. **What changed.** Look in the folder `docs/changes`. This month's work should have [a small file for each change](../../changes/README.md), such as:
   - `added-studio.md`: A gray-box studio apartment you can walk around, alone or with a second player.
   - `added-watering-can.md`: A watering can you can pick up, carry and drop.

   If one is missing, right-click the folder in VS Code, choose **New File…**, type the name, press **Enter**, write the sentence and press **Ctrl+S**.
3. **Merge.** On GitHub, open the `mcp/pick-up` pull request, read the changes, and click **Merge pull request**. It should close your issue. On your PC, switch to `main` and pull.
4. **Tick the roadmap.** In [docs/roadmap.md](../../roadmap.md), change `- [ ] Learning months: Unreal project created and committed, a character walking a gray-box space, a second player connected` to `- [x] …`. Commit `docs: tick the gray-box room on the roadmap` and push.
5. **Your first build.** Follow [Making a build, Parts 1 to 3](../making-a-build.md#part-1-settings-you-set-once). The first one takes a while, so start it before dinner. You end up with a folder that plays the game without the editor. It's a native Linux build, so it also runs on a Steam Deck. It isn't a release, so there's no version number yet.
6. **Look back.** The tech plan asks for a monthly check against the roadmap. Write three short notes: what was fun, what was hard, and what you'd change about how you work. Then ask Claude:

   > Read docs/roadmap.md and my notes: (paste them). Plan month two the same way as the first-month guide: weeknight-sized sessions, each ending with something that works, aimed at the next roadmap box, a plant that grows through visible stages.

7. Show someone your room.

**Done when:**

- [ ] `main` has the studio, the player and the watering can, and the pull request is merged
- [ ] The first roadmap box is ticked
- [ ] You've run a packaged build outside the editor
- [ ] You have a plan for month two

---

[← Week 3](week-3.md) · [The first month](README.md)
