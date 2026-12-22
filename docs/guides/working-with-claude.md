# Working with Claude

You're the director, designer and tester. Claude writes the code, explains it in plain words and fixes what breaks. This guide is how to get the most out of that, from your desk and from your phone.

## Two places Claude works

| | **Claude Code on your PC** | **Claude in the project on claude.ai** |
| --- | --- | --- |
| Where | A terminal (`claude`), or the Claude Code extension in VS Code | The Claude app on your phone, or claude.ai in a browser |
| What it can do | Read and change the repository, run the build scripts, read Unreal's logs, commit and push. With Unreal MCP, work inside the open editor | Plan, research, write docs and guides, and change the repository through pull requests |
| What it can't do | Feel the game or see your screen, unless you send a screenshot | Open Unreal, or run anything on your PC unless you start Remote Control (below) |
| Use it for | Building, fixing and testing features | Planning, design questions and docs, especially away from your desk |

The two don't share a memory. What one decides reaches the other through the repository: [CLAUDE.md](../../CLAUDE.md), these guides, issues and pull requests. When you settle something important in a chat, ask for it to be added to CLAUDE.md or the design doc, so every future session knows it.

## Starting a session on your PC

```fish
cd ~/Dev/FeloniousActivity
git pull
claude
```

Claude reads CLAUDE.md before anything else, so it already knows the game, the rules and your PC. Tell it what you're doing today:

> I'm on session 12 of the first-month guide.

> Today I want to make the plant droop when it needs water.

A few controls worth knowing:

| Key or command | What it does |
| --- | --- |
| **Esc** | Stops Claude mid-step. Nothing is lost; tell it what to do instead |
| **Shift+Tab** | Switches mode. *Plan mode* reads and plans without changing anything, which is best for anything bigger than a small fix |
| `/clear` | Starts fresh. Use it when you move to a different task, so old details don't get in the way |
| `claude --continue` | Picks up your last conversation, for example the next evening |
| `/mcp` | Shows whether Claude is connected to the Unreal editor |

## The loop, with Claude

This is the daily loop from [Saving your work](saving-your-work.md), seen from Claude's side:

1. **Describe** the feature in player terms (template below).
2. **Plan** in plan mode. Read the plan, ask questions, and approve it only when you could explain it back.
3. **Build.** Claude writes the code. When C++ changes, it asks you to close the editor, builds with `Tools/build-editor.sh`, and fixes its own errors. On Linux, C++ can't be recompiled while the editor is open the way Windows tutorials show; see [Unreal on Linux](unreal-on-linux.md#compiling-c).
4. **Test** it yourself, as in [Testing your work](testing-your-work.md).
5. **Report** what's wrong (template below), and repeat until it's right.
6. **Commit.** *"Commit this as a feature and push it"* works, and Claude writes the message in the project's format.

### Describing a feature

> **What the player does:** walks up to the plant and presses E with the watering can.
> **What should happen:** the soil darkens and the plant's water level goes up.
> **What must never happen:** watering through a wall, or watering with an empty can.
> **With two players:** both see the soil darken.
> **How I'll test it:** water it once, twice, ten times; water it from the other side of the table.

You don't need the right words or any code terms. If something is unclear, Claude asks.

### Reporting a problem

> **What I did:** stood against the north wall, picked up the can, pressed E to drop it.
> **What I saw:** the can ended up half inside the wall.
> **What I expected:** it drops beside me.
> **How often:** every time / once in five tries.

Then add evidence:

- **A screenshot.** Press **Print Screen** to open Spectacle, save the picture, and give Claude its path: *"Look at ~/Pictures/Screenshots/can-in-wall.png"*. You can also drag the file into the terminal. Pasting a picture with Ctrl+V doesn't always work in Linux terminals; a path always does.
- **The log.** Claude can read Unreal's log itself: *"Read the end of Saved/Logs/FeloniousActivity.log and tell me what went wrong."*

## Permission prompts

Claude Code asks before it changes files or runs commands. A good rule of thumb:

| Say yes to | Stop and ask *"why?"* before saying yes to |
| --- | --- |
| Reading any file in the repository | Anything starting with `sudo` |
| Editing files in the repository | Deleting anything outside the repository |
| Running the scripts in `Tools/` | Installing software |
| `git` commands that commit, branch and push your work | `git push --force`, or anything else that rewrites history. Never say yes to this one |
| Unreal MCP tools while the editor is open | Changing settings in your home folder |

For commands you approve every time, such as the `Tools/` scripts, you can choose not to be asked again.

Claude can't open a Blueprint file, but you can [show it one](blueprint-or-cpp.md#show-claude-a-blueprint): copy the nodes and paste them as text.

## Claude inside the editor

Epic's **Unreal MCP** lets Claude Code work inside the running editor: place and move things in a level, create Blueprints and input assets, read and change settings, run tests. It's experimental, so anything Claude builds through it goes on its own branch named `mcp/…` and gets merged with a pull request after you've tested it, as CLAUDE.md says.

### Set it up (once)

1. Ask Claude Code, with the editor closed:

   > Set up Unreal MCP for this project: enable the ModelContextProtocol and AllToolsets plugins in FeloniousActivity.uproject, and make the MCP server start automatically with the editor. Explain each change.

   It edits `FeloniousActivity.uproject` (committed, so every PC gets the plugins) and your personal editor settings under `Saved/` (never committed).

2. Open the editor. In the command box at the bottom of the editor window (labelled **Cmd**), type this and press Enter:

   ```text
   ModelContextProtocol.GenerateClientConfig ClaudeCode
   ```

   This writes a small `.mcp.json` file next to `FeloniousActivity.uproject`. It tells Claude Code where to find the editor on your own PC, and holds no passwords or keys.

3. In Claude Code, install Epic's plugin, which teaches Claude how to use the editor's tools:

   ```text
   /plugin install unreal-engine-skills-for-claude-code@claude-plugins-official
   ```

4. Quit Claude Code (`/exit`) and start it again in the repository. If it asks whether to use the servers in `.mcp.json`, say yes. With the editor open, run `/mcp`: `unreal-mcp` should show as connected.
5. Try it:

   > List all the actors in the current level.

6. Commit the `.uproject` change and `.mcp.json` as `tools: connect Claude Code to the Unreal editor`.

### Using it safely

- **The editor must be open** for Claude to use it. If Claude says it can't find the Unreal tools, check the editor is running, then type `ModelContextProtocol.StartServer` in the **Cmd** box.
- **Save All before Claude makes a big change** (Ctrl+Shift+S), and commit if it's a good moment. Changes made through MCP can't always be undone with Ctrl+Z.
- **Don't press Play while Claude is creating or editing assets.** Stop Play first.
- Epic's own setup and troubleshooting notes: [Unreal MCP in Unreal Editor](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor).

## From your phone: Remote Control

The project's Claude on your phone can't reach your PC by itself. To let it do work there, for example while you're away from your desk, start Remote Control on the PC:

```fish
cd ~/Dev/FeloniousActivity
claude remote-control
```

Leave that terminal open. The project can then start a Claude Code session on your PC, and you approve it from the app. Press Ctrl+C in the terminal to stop it. Unreal still needs you at the PC for anything you have to play or look at.

## Usage limits

Claude has usage limits. If it says you've hit one, it carries on by itself when the limit resets. That's a good time for the hands-on parts of a session, like gray-boxing, lighting or testing, which don't need Claude at all.

## Learn as you build

The tech plan says you'll learn faster from your own game than from courses. These questions turn every session into a lesson:

- *"Explain that in plain words, as if I've never coded."*
- *"Show me the line where the server checks the reach distance."*
- *"What would break if I changed this number to 1000?"*
- *"Do just the first step, then stop so I can test it."*
- *"Quiz me with three quick questions on what we did today."*

## What stays with you

Claude can't decide what's fun, feel how the game plays, or make good art from scratch. It also shouldn't have the last word on merging: read the pull request and test it before you click **Merge**.

## Safety

- Never paste passwords, keys or payment details into any chat, and never commit them.
- Claude never needs your Epic or GitHub password. GitHub signs in through your browser with `gh auth login`. If anything asks you for a password in a chat, say no.
