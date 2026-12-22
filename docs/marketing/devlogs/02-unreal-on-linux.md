# 2. Unreal on Linux

**Status:** waits for you. The setup is planned and researched, but it hasn't run on your PC yet, so every **[fill in]** needs a real answer from [sessions 2 to 5](../../guides/first-month/week-1.md). **Picture:** your editor with the gray-box studio open.

---

**Almost every Unreal tutorial starts with "open the Epic Games Launcher". On Linux there isn't one.**

I'm building Felonious Activity, a crime sim set in one small apartment, in Unreal Engine 5.9 on CachyOS. No Windows on the machine. Here's what that's really like for a beginner.

**What's different on day one.** Unreal comes as a zip. You unpack it, and that's the install. It took [fill in: minutes] and [fill in: GB]. No launcher also means no launcher buttons, so opening the project and compiling the code are small scripts instead.

**The one that would have stopped me.** Under pure Wayland, the 5.9 editor opens, looks perfect and ignores your mouse clicks. The fix is to start it in X11 mode, with one setting: `SDL_VIDEODRIVER=x11`. [fill in: did you see it yourself, and does the fix work on your PC?]

**What tutorials get wrong for you.** They change C++ with the editor open and press a key to recompile. We don't rely on that on Linux. Close the editor, build, open it again. It's slower, and it has never left me wondering which version of the code is running. [confirm, or cut the last sentence]

**What you give up.** DLSS is NVIDIA only and I have a Radeon. AMD's FSR plugin for Unreal is Windows only. Unreal's own upscaler, TSR, works. And you can't package a Windows version of this game from Linux, so before a friend on Windows can play, I'll need a second drive with Windows on it.

**What you get.** Linux builds come from one command, and they're the same builds a Steam Deck can run. File names have to match exactly, capitals included, which sounds like a chore and mostly means mistakes show up early.

After [fill in] weeks, my honest verdict is [fill in: one sentence, good or bad].

**If you develop on Linux: what's the one thing you wish somebody had told you?**

---

*Felonious Activity is a crime sim by one developer. I design, direct and test it. The code is written with Claude, an AI, which also drafted the dialogue and helped write this post. Everything in the game so far is made from scratch by scripts and simple shapes, and nothing is bought. It isn't playable yet.*

---

## Before you publish

- [ ] Every **[fill in]** has your own number or sentence in it.
- [ ] The Wayland, FSR and packaging facts still hold for your engine version ([Unreal on Linux](../../guides/unreal-on-linux.md), [Windows builds](../../guides/windows-builds.md)). They were last checked in December 2026.
- [ ] "They're the same builds a Steam Deck can run" stays only if you've tried one on a Deck. Otherwise write "should run".
- [ ] No private folders or notifications in the screenshot.
