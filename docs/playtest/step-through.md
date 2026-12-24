# Step through a run

The [report](session-log.md#read-the-report) turns a playtest into a page of numbers. This turns the same log into something you can walk through, one moment at a time: what the player did, what they saw, and the plant, the cash and the orders right then. It marks where they were stuck, where they had nothing to do, and what they lost.

Use the report to see **that** day 2 was slow, and this to see **why**.

> **What has been tried.** On 22 December 2026 the page was opened in Chromium at phone and desktop size with the network switched off, on 14 whole logs and 68 damaged or odd ones, and every moment was clicked through. The logs came from robots and simulated players, never from a person yet. The clicks in Dolphin and Kate haven't been tried on CachyOS. If you see something different, tell Claude and fix this page together.

## On your phone, from the browser version

The [browser prototype](../../Tools/prototype/README.md) keeps a log of every run you play in it, on that phone. You can step through one right there. On an iPhone, do it before you close the browser: it forgets your runs then.

1. While you play, tap the pause button in the top right corner, then **Settings**. From the title screen, tap **Settings**.
2. Tap **About**, scroll to the bottom and tap **For testers**.
3. Under **Step through a run**, tap the box below **Which one** and choose a run. The newest is already chosen, and **Sandbox** after the time means you played it with [numbers of your own](../../Tools/prototype/README.md#try-a-different-number). The phone keeps your last 20.
4. Tap **Step through it**. It takes a second or two.

**You should see:** a colored strip, and a list that starts with **Stuck, idle or lost**. [Read the page](#read-the-page) says what it all means. **Close** goes back to the report, and **Done** goes back to where you were.

### Get a log out of the phone

You only need this to look at a run on the PC, or to show it to Claude.

1. On the same screen, choose the run and tap **Copy the log**. The button says **Copied**. If it says **Selected. Copy it by hand**, hold your finger on the marked text and tap **Copy**.
2. Paste it somewhere you can open on both the phone and the PC, such as a note or an email to yourself: hold your finger in the empty note and tap **Paste**. It's a few hundred lines of code-like text. That's right.
3. On the PC, open that note. Click in it, then press **Ctrl+A** and **Ctrl+C** to copy everything.
4. Open **Kate**, the text editor: press the **Meta** key (the Windows key), type `Kate`, press **Enter**. Press **Ctrl+V**.
5. Check the top. The first line has to begin with `0` and have `Session.Started` in it, or begin with `# numbers` if it was a Sandbox run. Delete anything above it. The lines that begin with `#` belong to the log: they say which numbers you played by, and the PC then plays it by those too.
6. Press **Ctrl+S**. Go to the folder `Dev`, then `Playtests` (make it with **New Folder** if it isn't there), type the name `P1.log` and press **Enter**.

Then go on with [Step through a real run](#step-through-a-real-run). To show it to Claude instead, paste the log into a chat and say *"step through this run with me"*.

## On your PC: see one now

You don't need a log of your own, or Unreal. A simulated player can make one.

1. Press the **Meta** key (the Windows key), type `Konsole`, press **Enter**. A terminal opens.
2. Go to the project. Type this and press **Enter**:

   ```fish
   cd ~/Dev/FeloniousActivity
   ```

3. Type this and press **Enter**:

   ```fish
   bash Tools/replay-session.sh --walk --example careless
   ```

4. Wait ten to twenty seconds. Your browser opens the page by itself.

**You should see:** *careless, step by step*, a colored strip, and a list that starts with **Stuck, idle or lost**.

If no browser opens, the last line in the terminal says where the page is. Hold **Ctrl** and click it.

## Step through a real run

You need the run's log, a file such as `F1.log`. [Start a log](session-log.md#start-a-log) says where the game puts it, and [above](#get-a-log-out-of-the-phone) is how to get one from the browser version. Keep logs in `~/Dev/Playtests/`, never in the project folder.

1. Open the terminal and go to the project, as in steps 1 and 2 above.
2. Type this, with a space at the end, but don't press Enter yet:

   ```fish
   bash Tools/replay-session.sh --walk
   ```

3. Open **Dolphin**, the file manager: press **Meta**, type `Dolphin`, press **Enter**. Find the log, and drag it from Dolphin onto the terminal. If a small menu appears, choose **Paste Location**. Don't choose Move or Copy: they would put the log in the project folder, and what's in there can end up on GitHub, where anybody can read it.
4. Click the terminal once and press **Enter**.

**You should see:** the page in your browser. It's also saved beside the log: `F1.log` gets `F1.walk.html`. Double-click that file in Dolphin to open it again. The log itself isn't changed.

Drag several logs in, one after the other with a space between them, and each gets a page. Only the first one opens by itself.

**To read it on your phone,** send `F1.walk.html` to the phone as you'd send a photo, and open it there. It's one file with everything in it, and it works without the internet.

## Read the page

### The first screen

- **The strip** is the whole run in real time, from left to right. High parts are when they were doing something, or when something waited to be done. Low parts are when they waited for a knock, or when nothing needed doing. White ticks on top are the marked moments. Drag along the strip to jump to that time.
- **The list** has the marked moments. Tap one to go there. **Show all** lists every moment instead.
- **Start at the beginning** walks through all of it.

### One moment

| On the screen | What it is |
| --- | --- |
| **They did** | Something the player did, and what came of it |
| **They saw** | Something the game did: a text, a knock, a hint, the plant growing |
| **Nothing done** | A stretch in which the player did nothing, and what was waiting for them |
| **Night** | Everything that happened while they slept |
| **The picture** | The plant, its pot and the lamp at that moment, drawn as in the browser prototype. All pictures of a run have the same scale, so you can see it grow |
| **The numbers beside it** | Water, plant, lamp, cash, rent, buds and bags. A yellow bar and thick letters mean it changed since the moment before |
| **Orders** | Every order that was open, and how far along it was |

**Next** and **Back** go one moment at a time. **Next mark** jumps to the next marked one. On a keyboard, the left and right arrow keys do the same as Back and Next.

### The marks

| Mark | It means | Ask yourself |
| --- | --- | --- |
| **! Stuck** | Something was waiting for them for a minute or more, and they did nothing about anything. The moment says what was waiting | Did they know about it? Did they know what to do? |
| **? Needed a hint** | The game had to tell them the next step | What in the room should have told them first? |
| **» Late** | One of the [firsts](session-log.md#read-the-report), such as the first watering, came later than the report's worry | What were they doing instead? Walk back and look |
| **… Idle** | Two minutes or more with nothing to do, or with only a knock to wait for | Was it a rest, or were they bored? |
| **× Lost** | A text ran out, a customer left with nothing, rent couldn't be paid, or the plant died | Could they see it coming? |

**What counts as doing something:** planting, pouring, moving the lamp, weighing, answering, opening the door. Each one counts for ten seconds. Looking at the plant doesn't count, so somebody can be stuck or idle and still be looking at it. The moment then says how often they looked.

**A mark is a question and not a verdict.** The log can't see somebody think, read or enjoy the view. Put the page beside your notes and look up the time. In your own runs you'll often know the answer: write it down as a [finding](findings.md) while you still do.

If the marks come too soon or too late for you, change the times in `Tools/playtest/marks.csv`. **ShowAfter** is how long a stretch has to last before it becomes a moment of its own, and **MarkAfter** is when it gets its mark, both in minutes and seconds.

## When something is off

| The page says | What to do |
| --- | --- |
| *This log can't be played again* | The page says why. Usually the first lines are missing: copy the whole log again. A log needs its first line, which begins with `0` and has `Session.Started` in it. If you sent it to yourself by email, the mail program may have broken its long lines in two: try a note instead |
| *The replay and the game disagree from one point on* | A table in `Data/` changed after they played, or the game forgot to log something. Everything before that point is right, and so are their actions and the times after it. To play it with the tables of the build they played, see [when the replay disagrees](session-log.md#when-the-replay-disagrees), and add `--walk` to that command |
| *Played in the Sandbox* | Nothing is wrong. The run was started in the browser version's Sandbox, and the page says which numbers were changed there. Everything on it goes by those |
| *The log stops in the middle of a line* | The game closed suddenly, or the end of the file wasn't copied. Everything up to there is on the page |
| *Left out* | Lines it couldn't read. The rest still counts |

## Privacy

The page is made on your own phone or PC from the log, and holds what the log holds: a label such as `F1`, never a name, and nothing anybody typed. It loads nothing and sends nothing, and it tells the browser to refuse if anything in it ever tried. It's still a record of a person, so treat `F1.walk.html` like `F1.log`: keep it in `~/Dev/Playtests/`, and delete both if they ask ([privacy](session-log.md#privacy)).
