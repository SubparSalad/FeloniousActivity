# Multiplayer plan: two-player co-op and beyond

How Felonious Activity is networked: which state lives on the server, how each simulation part reaches the players, what happens when someone joins or leaves, who owns a save, how hosting works on Linux and Steam, and the replication mistakes that catch beginners. It follows the multiplayer section of the [Unreal Engine tech plan](https://claude.ai/artifact/MSg7vmfadiGEK1gwuGu35n). When the two disagree, the tech plan wins and this file is updated.

**The Unreal plan is the one that counts now.** Friends could join the browser game first, and [that design](#friends-in-the-demo-the-browser-game) is kept below, but the browser game was [closed on 24 December 2026](proposals/perfect-weed-simulator.md#where-the-game-stands-today). The rest of this page is the Unreal plan.

Unreal details were checked against Epic's 5.9 documentation and forums in December 2026. Sources are at the end.

## What gets built when

The developer decided on 23 December 2026 that co-op for up to four belongs in the demo, and it was started in the browser game. That game is closed now. The Unreal rows below are unchanged for the moment: version one only has to keep the one rule below and pass the two-player test in the editor. Whether friends should join the Unreal demo sooner is [a choice to review](to-review/github-cleanup.md#6-friends-in-the-demo-now-that-the-browser-game-is-closed).

| Stage | Multiplayer work | Done when |
| --- | --- | --- |
| 1, the browser game (closed) | [Friends in the demo](#friends-in-the-demo-the-browser-game): up to 4 in one room by a link, a host that can change, a run nobody loses, bug reports from inside the game. | Its [eight steps](#build-order), each with its own test. |
| **1, version one (now)** | The groundwork week below. Every feature keeps money, product and plants on the server, and every feature passes the two-player test. No joining, no Steam, no crew saves. | Each feature's **Done when** passes from both windows of the two-player test. |
| 2, heat and AI cops | Heat, the knock and the search stay on the server. Optional: a LAN test between two packaged Linux builds. | A client never receives the heat total or its marks, and the knock plays the same in both windows. |
| **3, playable slice** | Real co-op for up to 4 (#95, #223): Steam invites, joining through the front door, leaving and rejoining, the crew save. | Two people on two PCs play a full in-game day through Steam, one leaves and rejoins, and the save holds. |
| 4, demo and Early Access | The Steam Deck as a test machine, Windows and Linux players together. | A Linux host and a Windows guest finish a day together. |
| Update 4, community servers | A dedicated Linux server, built from Unreal's source code. Relevancy, dormancy, bots and an Iris trial. | The tech plan's load test with bots passes. |

## The one rule

**The server decides. A player's game asks.** Each player runs their own copy of the game. One copy is the server: in solo and co-op, the host's own game. The server's copy is the truth. When a player wants to do something ("harvest plant 12", "hand Lenny the bag"), their game sends a request, the server checks it and applies it, and every player is told the result.

Solo is a server with one player, so solo and co-op run the same code. That is why every feature is tested with two players from the first week, as [Testing your work](guides/testing-your-work.md#testing-with-two-players) says.

## Friends in the demo: the browser game

*Version 1, 23 December 2026. The developer decided that day that friends join the demo, to test it and to play it through together, so co-op for up to four no longer waits for stage 3. It is built in the [browser game](../Tools/prototype/README.md) first, because that already runs the same on Linux and Windows. The Unreal plan in the rest of this page is unchanged and comes later.*

**Closed on 24 December 2026,** so the steps that were left won't be built. The first three of its [eight steps](#build-order) are built: two windows on one computer share a room, up to four seats take turns in the rules, and somebody else takes over when the host drops. The room program for two PCs on one home network is built too, and not yet tried on two real PCs. Numbers marked *measured* come from the real rules, played by a robot on 23 December (scripts in the project files under `friends-in-the-demo/handover/`). Everything marked *assumption* is a call made without the developer and is easy to change.

### What the players do, feel and risk

- **The fantasy:** you and up to three friends share one cramped studio and one grow. One of you waters while another weighs, a third answers the phone and somebody has to get the door. Four pairs of hands, one scale, one chain on the door.
- **The loop** is the solo day, split by station: closet (pot, lamp, can), table (trays, scale, bags), phone, door, jar, mattress. Being quick comes from sharing the work out. Getting in each other's way is the fun: the scale is busy, the can is in somebody's hand, two of you set two prices.
- **The risk is shared.** One jar, one rent, one plant, one case file. A bag somebody sealed light costs everybody the regular.
- **Not this:** a shared screen, taking turns on one save, or each player in a room of their own.

### Who owns what

| Thing | Owner | Rule |
| --- | --- | --- |
| Cash jar, rent, price, orders, customers, product name | The crew | One of each. The last price set stands, and the phone shows who set it |
| Plant, trays, bags, scale, lamp, door | The room | One player uses a thing at a time (the table in [Two players at once](#two-players-at-once)) |
| The case file (heat, from demo version 2) | The room's address | Everybody's actions go into the same file. The demo has no arrests; who pays after one stays a stage 3 question |
| The phone | One each, one shared inbox | Everybody reads the same texts on their own device. The first answer to an order stands |
| Seat 1 to 4, a display name, a color, what the hands hold | Each player | The name stays on players' devices and never goes into a log: logs say `P1` to `P4` |
| Hints seen, settings, sound | Each device | As in solo |
| The run | The crew | See [the run and its copies](#the-run-and-its-copies) |

### Doing things at the same time

The [table for Unreal](#two-players-at-once) holds here too. What the browser game adds:

| Situation | Rule |
| --- | --- |
| Pouring, moving the lamp | The first to start holds the can or the chain until they let go. Somebody else's action no longer ends your pour (today any other command does) |
| Naming box, trimming | They belong to the player who opened them. Everybody else carries on and sees "Sam is trimming". Today they block every command, and the page pulls every player into the box |
| Sleeping | The night passes when every player in the room has lain down. The mattress shows "2 of 3 asleep". A player away for `AwayCountsAsleepMinutes` counts as asleep |
| Looking and walking away | With others in the room, a look at the phone, a text, the plant or the jar's count takes nothing from your hands and gets you up from nothing. Stepping away from the scale or the door frees it; a customer who is haggling keeps the door |
| Pausing | A menu or a hidden tab never stops the room's clock. **Pause for everyone** does, for all, and says who pressed it. The clock also stops while nobody is in the room |
| One-off sounds and lines | A knock, a buzz and cash are for the room. A thought, a name suggestion, the jar's count and "that's taken" are for the player who acted |
| Teaching nudges | Sent to everybody; each device hides the hints its player has finished with (*assumption*) |

These rules go into the shared simulation code, not the page, so Unreal gets the same ones: a small seats model in `Plugins/FeloniousSim` (who is in the room, who holds which thing, who is asleep, what to free when somebody drops) with its own tests, and a seat on every command of the browser game's core (`as 2 pour 100`).

### How it connects

**One of the players' games is the host and decides everything. Everybody connects out to a meeting point, called the room, which runs no rules: it passes messages on and keeps the list of what happened.**

- **Why a room in the middle.** Starlink home plans share one public address between customers and allow nothing in, so the Minecraft way (open a port at home) doesn't work, and Starlink's own router can't be told otherwise. Direct browser-to-browser links (WebRTC) work only for some pairs of homes without a paid relay, need a meeting point anyway, and show players each other's internet address. With a room, every connection is outgoing, which works from any network.
- **Privacy, plainly.** Through a room, friends never see each other's internet address. Whoever runs the room sees everybody's, as any website does. If direct links are ever added for speed, friends would see each other's address: that stays off unless each player says yes.
- **The room doesn't know the rules, but it keeps the list.** It hands out seats, says who is host, and numbers and keeps every line the host gave its game since the run was opened. Anybody who plays that list from the start has the same game. So the room never needs updating when the rules change, a player who comes back gets the list from it, and one piece of code can run in three places:

| Where the room runs | For | Needs |
| --- | --- | --- |
| Inside one browser, in a shared worker that all its windows use | Building and automated tests | Nothing |
| The room program on one PC | Friends on the same home network; or over the internet through a free tunnel | A download; the tunnel needs no account, and its link changes at every start |
| A free Cloudflare worker | Friends anywhere, by one lasting link | The developer's yes and a free account (see [going online](#going-online-the-developers-choice)). It keeps the room's list on Cloudflare's disk, so the room survives a restart |

- **The developer's private play page stays solo.** Only the developer can open it, and its own way of reaching other viewers needs each of them to be an invited Claude user and may drop messages (the artifact tools' description of their `room` feature, read 23 December).

### The host, and choosing the steadiest

- **The host's game runs the rules.** A friend's request goes to the room as a `cmd`. The room stamps it with the sender's seat and passes it to the host, the host applies requests in the order they arrive, and sends the room the lines it gave its game (`did`). The room numbers that, keeps it and passes it to everybody, who play the same lines. **What the room has numbered is what happened.** This is [the one rule](#the-one-rule), and solo is a host with no room.
- **Steadiness, not speed.** The game sends 2 to 5 small messages a second, so download speed never matters. What matters is how even the link to the room is. The room asks every player "still there?" each `PingEveryMs` and keeps the last `PingWindow` answer times per player, 15 minutes' worth, through reloads and dropouts too. These connections deliver late and never lose, so an answer slower than `GapMs` is late, and late answers in a row are one gap.
- **The order of candidates** (*assumption*, to be tuned by test): somebody who ticked **I can host** comes before anybody else, then somebody at a computer with the game in view, then those asked at least `PingsToJudge` times, then the fewest gaps, then the lowest slow-end answer time (only one in twenty is slower), then the lowest middle one, then the lowest seat. A phone or a hidden tab hosts only when nobody else can.
- **The players list shows it**: each row has a bar and plain words ("38 ms, steady", "2 gaps lately"), and who hosts. Whoever hosts can tick **Keep me as host**, which holds until they drop.
- **Moving the host while everybody is connected:** when another player has been clearly steadier for `SteadierForSeconds`, the room asks the host to hand over. Clearly means `ClearlyFewerGaps` fewer gaps and at most half as many, or answers at least `ClearlySlowerMs` quicker and twice as quick. A host who unticks **I can host** is asked at once. After a move the hosting stays put for `MoveAgainMinutes`, so two Starlinks don't take turns. *Measured* on made-up links with a gap every three minutes: a steady friend takes over from a Starlink host after about 15 minutes and keeps it, and two Starlinks swap about once an hour. The host picks a calm moment (nobody at the door, nothing held), sends what it has left to send, stops and says `yield`. Only then does the room name the new host.
- **A hidden host keeps time.** Browsers slow a hidden tab's timers, so the host counts time from a worker and from the room's pings, and catches up in several steps when one would be over `TickMaxMs`.

### When the host drops

Dropouts are normal on Starlink: short ones of 0.1 to 0.2 seconds at the satellite handovers, and now and then tens of seconds or more.

Nothing is sent over to the new host. Every player's game has been playing the same numbered list of lines, so the next host's game is already exactly where the room is.

1. Short gaps do nothing: messages arrive late and in order.
2. A host with company that hasn't heard the room for `HostPauseMs` stops its clock and takes no commands. It never plays on by itself.
3. After `HostSilentMs` without the host, and only if another player has been heard since (otherwise it is the room's own link that is down), the room raises the term by one and names the steadiest player it has heard lately. From then on it takes `did` only from that player's connection, with that term. That is what keeps two hosts from ever both counting.
4. The room sends the new host `host` with the number of the last line. If its game has played up to that number it answers `ready` and carries straight on. If it is behind it answers `failed`. After `failed`, or no answer within `ReadyMs`, the next player is asked. Until somebody is ready there is no host, and a command is answered "no host".
5. **A request that wasn't answered didn't happen.** Nothing is sent again by itself: after a host change a `middle` could meet the next customer, and an old price could undo a friend's newer one. The player does it again. So a sale happens once or not at all.
6. When the old host comes back, it is a follower. Its game may have played lines the room never numbered, so it asks for the list (`resync`) and plays it again from the start.

**Versions.** Each window says which build of the game it has when it arrives. The room takes the first player's and turns another one away with "reload the page", because two versions of the rules would drift apart.

**What can be lost,** honestly: whatever the old host did that never reached the room. That is at most the last `HostPauseMs` on the old host's own screen, the clock steps since its last message (about a second), and requests on their way. Nothing the room numbered is ever lost.

**The list starts fresh each sitting.** Opening a run (new or continued) starts a new list, from a fresh game, so it never grows past one sitting. That is why a save doesn't have to carry a game on mid-moment (*measured*: 150 saves taken mid-play in 7 robot games all loaded, but a load loses the summary screen, an open naming box or trim and some timers, and numbers bags again from 1). A host change loads no save.

**Catching a difference.** The host sends a fingerprint of its game with a `did` about every 10 seconds. A game that doesn't match notes a mismatch and plays the list again from the start.

### Joining, leaving and coming back

- **Play with friends** on the title screen starts a room and shows a link and a 5-letter code (no look-alike letters). A friend opens the link, or types the code on the title screen, and types a name. No account.
- **The first time, a player already in the room lets them in.** The players see "Sam wants to come in" with **Let in** and **Not now**, and any of them can answer. Until then the newcomer is told only whether anybody is in: no names, no game. A code alone never opens the door, to an empty room either. After `KnocksAllowed` times no, that device can't ask again. Three newcomers can wait at once.
- **After that their device holds a member key**, a different one for each room. The key names the member, not a seat; a free seat is given at the door. The room keeps its members' names and keys, the keys scrambled (SHA-256), so a room that starts again knows them and nobody else. The first to open a new room owns it, and can take a member out (**Remove**, twice). The room program keeps this list in `Saved/Friends/rooms.json`. If the list can't be read, it stops rather than let the first comer in. A room between the windows of one browser forgets it when the last window closes.
- **Names** are typed at the door and can be changed in the **Players** list: up to 20 letters, with line breaks and invisible marks left out.
- **In the game** they arrive [through the front door with their own keys](#joining-stage-3), in the middle of a day if they like, and get the list and play it from the start.
- **Coming and going are lines in the host's list**, like any action (`join 2`, `leave 2`), because they change who holds what and who has to be asleep. The room says who is here (`who`); the host applies it.
- **Leaving or dropping:** what they held is put down, the thing they were using is freed, a trim they had open is cancelled and its plant stays. The seat waits for them for `SeatKeptMinutes`, then is free for another member. Somebody who closes the page gives it up at once.
- **A fifth player** is told the room is full. **A different build** of the game is told to reload and stays outside, always. **The same member in two tabs:** the newer tab plays.
- **Coming back after a dropout:** each game waits a moment of its own, picked at random, so everybody doesn't knock at once, and asks the room for what it missed. A gap in the numbers at any time does the same (`resync`).
- **The morning after:** everybody sees the night's summary, and the day starts when the first player gets up (*assumption*).

### The run and its copies

- A room plays a **crew run**, kept apart from each player's solo run. Starting one from your solo run copies it; nothing earned with friends flows back.
- **Every player's device keeps a copy of this sitting's list**, written every few seconds, and the host's device keeps the run's save. A device whose save is an earlier part of the run being played goes on keeping it up to date after the hosting moves on, and so does one that had no save. If a device that holds another run becomes the host, its save is set aside first. So when the room itself goes away, any member's device has something to carry on from.
- **Which copy counts.** When a room starts again within `CopyCountsMinutes`, each device says how far its list goes, and the room takes the one that got furthest. After that the saves count, and Continue opens the save of whoever hosts.
- **When copies went different ways, the players choose.** It happens when somebody plays the crew's run on one evening without the others, and the others do the same, or when a host who was cut off plays on alone. A run is played in legs, each with a name of its own: a new one starts whenever the run is opened or a dropped host is replaced. A save remembers which legs it came from and at what minute the next one went on. So the room can tell an older copy (nothing to ask) from one that holds more than `CopiesApartMinutes` of play the other hasn't got. Then every player sees the copies with their day, time and cash, and anybody picks one. The player whose copy it is hosts and opens it for everybody.
- **Nothing is merged, and no save is written over unless it was set aside first.** The copy not picked goes to a place of its own on the same device (`crew/friends.history.saves` in the browser, the newest three), and that device's save goes on with the picked one. When there is no room to set it aside, it stays where it is and the run being played isn't saved there. A player whose copy can still be picked is the last to become host. If everybody else has left, they do, and their copy is set aside without a pick. There is no button yet to bring one back. A room joined by link keeps its run apart from the run of your own crew, so playing at a friend's never writes over yours.
- **A room that starts again** waits `GatherMs` for members to say what they hold before it picks, and sets its term above the highest any of them has seen. Only a copy from the last `CopyCountsMinutes`, made by the same version of the game, is offered: after that the save is the run, so an old list is never played over newer numbers or a newer day.
- This differs from the Unreal plan on purpose, where [guests keep no copy](#saves-belong-to-a-crew) so nobody can edit one. Among invited friends, a run that survives a dropout matters more (*assumption*). Unreal keeps its own rule.
- *Measured:* a save is 5 to 12 KB in the first two weeks and about 25 KB by day 35, because every text is kept.

### Reporting a bug from inside the game

- A bug button in the corner and in the pause menu: one line of what happened, then **Send**.
- The game adds by itself: the build, the reporter's seat, the room's last events (joins, drops, host changes, each with its time), everybody's connection numbers, and the list of lines. That is enough to play the moment again with `Tools/replay-session.sh`.
- The report goes to every device in the room and is kept there. The developer's game lists them under **Reports**, with **Save as file**. A report made while the developer is away waits on the reporter's device, with the same button.
- No internet address and no display name is in a report, only what the reporter typed and `P1` to `P4`.

### Numbers, in a table

Rows for [tuning.csv](../Tools/prototype/tuning.csv), read by the room and the page. All are in the file today but `MaxPlayers`. The values are starting points to test, not results.

| Row | Start | Why |
| --- | --- | --- |
| `MaxPlayers` | 4 | The room's seats |
| `PingEveryMs` | 1000 | How often the room asks each player if they are still there |
| `PingWindow` | 900 | How many answers the steadiness is worked out from: 15 minutes |
| `GapMs` | 2000 | An answer slower than this counts as a gap |
| `CopyCountsMinutes` | 10 | How long a copy of the run counts after the room was last heard |
| `GoneMs` | 5000 | A player silent this long has left the room |
| `HostPauseMs` | 2000 | A host that hasn't heard the room for this long pauses. Well under `HostSilentMs` |
| `HostSilentMs` | 4000 | The room names a new host. Far above a satellite handover, short enough not to feel stuck |
| `ReadyMs` | 3000 | How long a new host has to say it is ready |
| `GatherMs` | 3000 | How long a room that starts again waits for copies |
| `MoveAgainMinutes` | 15 | How long the hosting stays put after a move |
| `PingsToJudge` | 60 | How many answers it takes before a link is called steady or not |
| `ClearlyFewerGaps` | 2 | This many gaps fewer, and at most half as many, is clearly steadier |
| `ClearlySlowerMs` | 150 | The host's slow answers being this much slower, and twice as slow, is clearly worse |
| `SteadierForSeconds` | 60 | How long another player must be steadier before the host is asked to hand over |
| `SeatKeptMinutes` | 10 | A dropped player's seat waits this long |
| `AwayCountsAsleepMinutes` | 5 | An idle player no longer holds up the night |
| `CopiesApartMinutes` | 60 | Game minutes a copy must hold that another hasn't got before the players are asked to choose |
| `KnocksAllowed` | 3 | How often a newcomer may be told no before they can't ask again |
| `PourMsPerSecondMax` | 1100 | The most pouring one seat may claim per real second, whatever its messages say |
| `LeftStillCountsSeconds` | 30 | The night waits this long after somebody leaves, so a friend whose page reloads is not slept through |

### Messages

Small JSON objects, passed to the shared worker today and as text over a WebSocket once the room is on a network. The room reads the kind of every message, and the term of what a host sends. It never reads the lines.

| Kind | From, to | Carries |
| --- | --- | --- |
| `hello`, `welcome`, `full`, `replaced` | game, room | Name, member key, build, what the device holds of a run (its name, last number and term) and the timing rows; back: seat, the host's seat, the term, who is here. Or: the room is full, or a newer tab has taken this seat |
| `oldbuild` | room, game | This window has another build of the game: reload |
| `who` | room, everybody | Who is here, the host's seat and the term |
| `alive`, `here` | room, game | "Still there?" and "yes". Once a second the question has a number, so the answer can be timed, and says how steady everybody is |
| `knocking`, `notin`, `removed` | room, newcomer | You are outside, and whether anybody is in. Or: they said no, and how often you may still ask. Or: you were taken out |
| `letin`, `remove`, `name` | game, room | A player's answer about a newcomer. Take a member out (only from whoever opened the room). My name is now this |
| `pick`, `open`, `settled` | game, room | The copy a player picked. Then to its player: open it. Or, when the one being played was kept: the others are set aside |
| `status` | game, room | The window is hidden, it is a phone, **I can host**, **Keep me as host** |
| `hosting`, `host`, `ready`, `failed` | room and hosts | Who is named and the term, then the steps of [handing over](#when-the-host-drops). `host` carries the last number |
| `takeover`, `ask`, `yield` | a player, room, host | A player asks to host; the room asks the host; the host hands over at a calm moment |
| `cmd` | any player, room, host | One command line and that window's running number. The room adds the seat from the connection, never from the message |
| `did` | host, room, everybody | Term, number, the lines the game was given, whose request they answer, who paused, and now and then a fingerprint. The first one of a newly opened run starts the list again |
| `refused` | host or room, one player | Which command, and why |
| `resync`, `history` | game, room | "Send me the list", and the list: term, number, the run's name, every line since it was opened |
| `give` | room, game | A room that has started again asks for this device's list |

A later step adds `report` (bug reports).

Numbers run on while the room lasts. The host takes only the lines a player may send: an allowed list, so a guest can never send `tick`, `new`, `resume`, `tables`, `save`, `log`, `state` or `truth`. Clock steps are 100 ms and several in a row are sent as one line (`ticks 100 10`); when nothing changes the host sends them about once a second.

### What changes in today's page and core

Found by reading the code on 23 December; nothing was run.

- **Replies already reach the screens through one function** (`take` in `web/main.js`), so a guest's replies can arrive from the network the same way.
- **A guest's `send` can't wait for an answer.** It answers at once from the last view's `can` list and the host's true answer follows. The pour loop and the scale's hold loop read that first answer to know when to stop.
- **The host's clock must not stop** for a menu or a hidden tab (`paused` in `web/main.js` does both today).
- **The page must stop following another player's naming box or trim** (`follow`), and stop sending `read` on every redraw.
- **A guest never writes the device's solo save**, its Continue summary or its logs.
- **In the core:** a seat on every command, the pour, lamp, naming, trim and sleep per seat, the lines for coming and going, the allowed list of player lines, and `ticks`, many clock steps with one answer for a game catching up.

### Linux and Windows

- **The browser link** is the main way in on both, with nothing to install.
- **The download** is one program each for Linux and Windows. It opens the game in the player's own browser from their PC, so it plays without a website; it can be the room for a home network; and it can be a host without a window, for a PC that stays on. It connects out, so it works behind Starlink.
- **Made from the same code as the page** (*assumption*): the room and host logic is one JavaScript module used by the page, the tests, the room program and the Cloudflare worker, and the rules are the same compiled file everywhere. Writing the program in another language would mean writing the host change twice. Deno can turn that into one file for Windows from Linux (its documentation; not tried here).
- **What a friend on Windows will see:** an unsigned program brings up "Windows protected your PC", and they must choose **More info**, then **Run anyway**. Some Windows 11 PCs refuse unsigned programs outright. Signing costs money, so the link stays the main way.
- **A window of its own** (not the browser) isn't needed to play and can come later.
- **Unreal** gets the seats rules through the shared simulation code. Its connections are Steam's, as [below](#hosting-on-linux-and-steam).

### Going online: the developer's choice

**Decided on 23 December 2026: the free Cloudflare room.** The account is opened and the game goes to a public address at step 7 of the [build order](#build-order), with a guide that spells out every click, and not before. The three ways that were on the table, all free:

| Way | Good | Bad |
| --- | --- | --- |
| **A free Cloudflare room** (chosen) | One lasting link. The meeting point isn't on anybody's home internet, so a Starlink dropout only touches that player, and the host can move | The developer opens a free Cloudflare account (their page says no card). Cloudflare can see the traffic. By their free limits, about 28 hours of open room a day (my sum, below); when that runs out the room stops until midnight UTC, with no bill |
| **The room program and a free tunnel** | No account at all | Runs on one player's PC: if their internet drops, everybody waits. A new link at every start. Cloudflare calls these tunnels a testing tool |
| **Home network only, for now** | Nothing leaves the house | Friends have to be in it |

The game's pages would also need a public address for the first way: the same Cloudflare address can serve them, or GitHub Pages can.

**Before friends play over a public link,** these are in place (from the legal research, 24 December 2026; nothing goes online without the developer's yes anyway):

- The privacy notice says that the room sees every player's internet address, that the others see each name that is typed, what the room keeps (the run's list) and for how long, and who runs it (Cloudflare).
- Only people the developer invites get in. If strangers could meet, the UK's online safety law and Australia's age checks come into it, and those are looked at first.
- The friends page asks the same age question as the solo game. A counter or ads on it follow the same rules as there.

### Failure states

| What goes wrong | What happens |
| --- | --- |
| The room can't be reached | Everybody pauses with "Reconnecting". Each device has the run. Solo play is untouched |
| The host drops | [A new host](#when-the-host-drops) after `HostSilentMs` |
| The room's own link stalls | Nobody is heard, so no host is changed. Play carries on when it is back |
| A guest drops | Hands emptied, things freed, seat kept |
| Everybody drops, or the room starts again | The clock stops. The room gathers what the members hold and [picks the copy](#the-run-and-its-copies) |
| Two games both think they host | The room takes `did` and `snap` only from the host it named; the other is sent the room's state |
| A request loses a race, or its host is gone | Refused or unanswered: it didn't happen, and that player's game says so |
| Every tab is hidden | The steadiest hidden one hosts, on the worker's clock |
| A new host is behind | It says `failed` and the next player is asked |
| Nobody is in the room to let a newcomer in | Members walk in with their keys; a newcomer waits |

### Debug

A **Room** panel on the designer's readout: seats, names, each connection's numbers, the host, the term, the message number, the length of the list. Buttons: **Drop me for 10 seconds**, **Make me host**, **Cut the host off**, **Slow me down**, **Restart the room**. For tests with two tabs of one browser, a switch gives each tab its own storage and turns the hidden-tab rule off, because one of two tabs is always hidden. They are how a host change is tested without waiting for the weather. Built so far: **Drop me for 10 s** and **Make me host**, on the room's line at the top of the friends page. The Unreal seats model gets its `fa.Look` lines when Unreal co-op is built.

### Build order

Each step is one pull request with its own test.

| Step | What | Done when |
| --- | --- | --- |
| 1 | The room and host module with the in-browser room, and a guest page | Two windows side by side show the same room, and what one does the other sees within a second. Known rough edges until step 2: one naming box and one pour for everybody |
| 2 | Seats in the rules | Two robots play one day at once through every row of both tables above, and the simulation's tests pass |
| 3 | The host change | `build/handover.test.mjs`: after the host drops or hands over, the next host's game is the same as one core playing the room's list from the start, and every answered request is in that list exactly once |
| 4 | The room program, for the home network (built, not yet tried on two real PCs) | Two PCs on one Wi-Fi, one Linux and one Windows, play a day; the developer's guide spells out every click |
| 5 | The lobby: steadiness, invites, letting in | The steadier of two players is picked on a test network with a bad link, and a stranger with only the code stays out |
| 6 | Bug reports | A report made in a two-player game replays to the same moment. `Tools/replay-session.sh` plays session logs today, so playing a snapshot plus lines is part of this step |
| 7 | Going online: the free Cloudflare room, set up with the developer | Two homes play a day, and one of them dropping doesn't end it |
| 8 | The downloads | A friend on Windows and one on Linux start it from a fresh download |

Steps 1 and 2 share no files and can be built side by side. Steps 2 and 3 both change the core.

**Built so far:** steps 1 to 5. Step 4, the room program (started by `bash Tools/play-with-friends.sh`, with [its guide](guides/friends-at-home.md)), was not yet tried on two real PCs. They are in [`Tools/prototype/web/friends/`](../Tools/prototype/web/friends) ([how to try it](../Tools/prototype/README.md#friends-in-one-room-two-windows-so-far)). The seats are `Plugins/FeloniousSim/Source/FeloniousSim/Public/Room/SeatModel.h`, checked by its own tests and by two robots sharing a run (`Tools/prototype/build/seats.test.mjs`); the host change is checked by `Tools/prototype/build/handover.test.mjs`. From step 5, the room picks the steadiest host (`steadiness.js`, checked on made-up bad links by `Tools/prototype/build/steadiness.test.mjs`, and between real games by `Tools/prototype/build/hosting.test.mjs`) and the **Players** list shows everybody's link. A newcomer has to be let in (`door.js`, checked by `Tools/prototype/build/door.test.mjs`). When copies of a run went different ways, the players choose (`copies.js`, checked by `hosting.test.mjs` and, a thousand host changes at a time, by `handover.test.mjs`). Still missing: a day played on two real PCs (step 4's test), and a button that brings back a save that was set aside.

### Scale check

Four players in one room use next to nothing. The first limit is the free Cloudflare plan's room time: about 28 room-hours a day in all (13,000 GB-seconds a day, a room counted as 128 MB; my sum, to be checked when it is set up). The message limit is further off: about 69 hours of four-player play a day at 8 incoming messages a second. One crew of testers fits many times over. A public demo with ten rooms open for three hours a day would not, and then the room program on any always-on PC, or a paid plan, is the developer's choice.

## Where each kind of state lives

| Kind of state | Lives on | Every player gets | Saved | Examples |
| --- | --- | --- | --- | --- |
| The simulation's inner numbers | Server only | Nothing | Yes | The plant model, a batch's report card, heat marks, a bag's true weight, customers' budgets |
| What the world shows | Server, copied out | A small summary that changes slowly | Yes | The plant's look, the tray's weight, the cash jar's level, the scale's rounded reading, the door and the chain, the clock |
| Random streams | Server only | Nothing | Yes, with their system | Who texts when, how big a pinch is, the morning's heat roll |
| Things that happen once | Server, then a one-off message | The event, while they're in the game | No | A buzz, a knock, a sale's cha-ching, a line of dialogue |
| One player's own things | Server, copied to that player only | Only the owner (stage 3) | Yes, under that player | A personal phone, pockets, practice and skill |
| Screen and feel | That player's machine only | Nothing | In that player's settings | Menus, hints already seen, camera, the trimming mini-game while it plays |

Two rules come out of the table:

- **A player's machine only keeps screen and feel.** Hints seen and settings are the one kind of thing a client saves, and they go in the player's own settings, never in the run's save.
- **Anything a player who joins late must see goes in replicated state, not in a one-off message.** One-off messages reach only the players in the game at that moment, so a joiner catches up from what the world shows: the plant, the jar, the clock and the phone's history.

### Which Unreal class holds what

| Class | Exists on | Holds |
| --- | --- | --- |
| **Game mode** | Server only | The rules of play: who may join, where they appear, when the night's sleep starts, when to save. Never put anything a player must see here. |
| **Game state** | Server and every player | Shared, crew-wide state: the clock, the economy component (cash, price, orders, rent), the phone log, the product's name. |
| **Player state** | Server and every player | One per player: their name, their Steam ID (stage 3), their Gameplay Ability System component, their practice and skill. It outlives the character, so it can wait for a player who drops and rejoins. |
| **Player controller** | Server and that player only | Input and that player's screens. Other players never get yours, so never use it for anything others must see. |
| **Character** | Server and every player | Walking (the Character Movement Component replicates it already), what the player is holding. |
| **World actors** | Server and every player | The pot (`BP_Plant`), the tray, the scale, the door, the jar, the phone. Each one has **Replicates** ticked. |

## How players ask: abilities

CLAUDE.md puts every networked player action through the Gameplay Ability System. The setup, once, in the groundwork week:

- The ability system component goes on the **player state**, with replication mode **Mixed**, the mode for player-controlled characters. AI customers and cops, which have no player state, keep theirs on the character with mode **Minimal**.
- The player state's network update rate starts very low, which makes abilities feel slow to start. Raise it, as Epic's Lyra sample does.
- Each ability sends what the player is aiming at. The server checks it again before anything changes.

Two kinds of ability:

| Kind | Net execution policy | Used for | Why |
| --- | --- | --- | --- |
| Hands-on actions | **Local Predicted** | Pick up and put down, pour, snip, open the door | The player's own game plays the animation and sound at once, so it feels instant over a slow connection. Only the server's half changes state. If the server refuses, the animation is cut short. |
| Decisions | **Server Only** | Accept or decline an order, set the price, hand over a bag, answer a haggle, name the product, pay rent | Nothing to animate, and the answer comes from the server anyway. |

**Every request is checked on the server, in this order.** This list goes in the comment above every ability's server code.

1. **Who:** the asking player is in the game and their character exists.
2. **Reach:** the target is within reach of where the server has the character, with a small allowance for lag, and not through a wall.
3. **State:** the target is free (nobody else holds the can or stands at the scale) and in the right state (the plant can be harvested, the order is at the door).
4. **Numbers:** every number from the player is a real number (not "not a number" or infinity) and inside its limits. A pour is at most one can's worth. A trim score is 0 to 1.
5. **Pace:** no faster than a person could do it.
6. **First come, first served:** when two players ask for the same thing, the first request the server reads wins, and the second player gets "already taken", not silence.

Anything the server already knows, it never takes from the player. A bag's weight and grade come from the server's own bag, never from the request. Time is the same: no request carries a number of hours or minutes. A player asks to sleep, and the server works out how long the night is. **Advance Game Hours** and **Advance Game Minutes** run every hour they are given, so a number from a player's game could keep the host's game busy for as long as that player likes. The model functions themselves should refuse non-numbers too, so one mistake can't spread (see [changes the code needs](#changes-the-existing-code-needs)).

## How each part of the game is networked

### The clock and sleep

- **Server:** the in-game minute, counted from midnight on day 1, as the save system defines it ([Saving and loading](../Plugins/FeloniousSim/Saving.md#time-in-the-save)). Every system ticks from this one clock.
- **Every player gets:** not a tick every second, but three numbers on the game state: the in-game minute at a moment of server time, the rate (15 real minutes per in-game day in version one) and whether time is running. Each player's game works out the wall clock from those and the game state's server time, so the clock is smooth on every screen and costs nothing to send. The three numbers change only when time jumps or stops.
- **Sleep:** the night skips only when **every** player has chosen to sleep. The screen shows how many are lying down. A player who joins during a sleep arrives awake, and the sleep waits for them. While time jumps, each system still runs every skipped hour in order, as the save code promises.
- **The full game doesn't skip the night.** Its clock is Real pace in solo, co-op and on community servers: a 48-minute day that nobody skips (`RealPace` in `DT_Pacing`, see [progression](design/progression.md)). So the sleep rule above is for the one-room demo's clocks in `DT_GameRules` (15 and 24 real minutes a day), and in the full game the clock only runs or stops.
- **No pause with company.** Solo can pause. With two or more players nobody can pause, because the server can't stop for one person. The knock's thirty seconds to hide (version 2) count in real seconds on the server.

### The plant (feature 4 to 7)

Already built this way in `UPlantGrowthComponent`.

- **Server:** the whole plant model, the lamp it was told about, and the smell it gives off each hour.
- **Every player gets:** `FPlantLook`, about forty bytes once per in-game hour (every 37.5 real seconds in version one) and after each watering. Stage, size, height, droop, yellowing, burn and soil wetness are all a player needs to draw the plant.
- **Players ask:** water, feed, move the lamp and harvest go through abilities that call the component on the server. Calling **Add Water** from a player's own Blueprint does nothing, which is correct.
- **Two-player trap:** a client's Blueprint that waits for **On Look Changed** to draw the plant can wait forever. Unreal only sends a change, and a pot that is still empty looks the same as the default. Draw once from **Get Look** in Begin Play, then listen for changes.

### Harvest, trim and the tray (feature 8)

Built in `UProductBatchComponent`.

- **Server:** the batch and its report card. The report card stays on the server, so a player can't learn the grade before the game decides they've earned it.
- **Every player gets:** `FProductBatchView`: stage, weight and moisture.
- **The trimming mini-game** runs on the player's own machine, because it's about feel. At the end it sends one number, the share of clean cuts, which the server checks (0 to 1, and a trim that took less time than a person needs is refused). In co-op among friends that is enough. Community servers (Update 4) can move the scoring to the server later.
- **The harvest** empties the pot and fills the tray as one save action, so a crash or a disconnect in the middle can't duplicate buds.

### The scale and the bags (feature 9)

- **Server:** the buds on the pan, each handful, pinch and crumb (their size is random, from the server's stream), the true weight, and each sealed bag with its true weight and report card.
- **Every player gets:** the scale's rounded reading, as a real scale shows it, and who is using the scale. The true weight never leaves the server until the game shows it on purpose.
- **Feel over a slow connection:** each pinch is a request, so over the internet the reading changes a tenth of a second or so after the click. A real digital scale takes a moment to settle too, so the gray-box scale should flicker briefly before it settles: the wait looks like the scale, not like lag.
- **One player at a time:** the scale belongs to whoever started weighing until they seal the bag or walk away. The other player sees it's busy.
- **The pan is a claim on its jar, not a pile of its own.** The buds on the pan stay in the batch until the bag seals. So when anything else shrinks that batch (the other player rolling or taking a sample from the same jar, a burp, an hour of drying), the server lowers the pan to what is left (`SettlePan`) and sends the new reading. Grabs and `ReadPan` settle it by themselves, so read the scale with `ReadPan`. Whoever else takes from the batch may take only what is off the pan (`GramsLeftOffPan`). A pan knows nothing of other pans: if a second scale ever stands in the room, a jar with buds on one pan can't be weighed from on the other until that pan is empty, or the two together could hold more than the jar.
- **Sealing names the reading.** The request to seal carries the reading the player was looking at. The server seals only if its scale shows that reading now. Otherwise it seals nothing and the player sees the new number. `SealBag` refuses by itself when the batch has shrunk under the pan, so a bag never seals at a weight the scale wasn't showing.
- **Practice and skill** belong to the player, not the room. Each player's crafter record (`FCrafter`) lives on their player state and is saved under their ID (stage 3).

### Naming the product (feature 10)

- The name is typed on the player's machine and sent once. The server checks its length and the block list (a real brand is refused), and only the server's copy counts. It goes on the game state, so it shows on every label and in every order text for every player, and it is saved.

### Orders, the door and haggling (features 11 to 13)

Built in `UEconomyComponent`, which goes on the game state.

- **Server:** the economy model: who texts when, budgets, patience, the random stream.
- **Every player gets:** `FEconomyView` (cash, price, open orders, yesterday's summary) whenever it changes, and each thing that happens (a buzz, a knock, a sale) as a one-off message.
- **The phone needs a history.** Texts arrive only as one-off messages, and an order leaves the view once it ends, so a player who joins late, or anyone after a reload, sees an empty phone. So the server keeps a phone log: the newest texts, from selling and from the story, which were read, and how each order ended, copied to every player and saved. It is written and tested without Unreal (`Phone/PhoneLog.h` in the plugin), and build week 14 connects it. It keeps each text's row name and its raw values, and each player's own PC writes the sentence, so a French guest can read French on an English host's phone ([why](translation/README.md#the-phone-log-keeps-the-line-not-the-sentence)). See [changes the code needs](#changes-the-existing-code-needs).
- **A one-off message can arrive before the state it belongs to.** A client may hear "sale" before its copy of the cash has changed. So screens update from **On View Changed**, and an event handler uses only what is inside the event (the event already carries the amount and the grams).
- **Two players, one phone:** version one has one phone on the table, so one player holds it at a time and the other sees it in their hand ([the phone screen](ui/README.md) works this way). Whoever holds it answers. From stage 3, when each player has a phone, the first answer the server reads stands and the other phone shows it. The player standing at the chain hands over the bag and answers the haggle.
- **A bag on offer is in the customer's hand.** The selling model can't tell two bags apart: it keeps the numbers of the bag it was offered, and bags carry no id. So from the moment an offer comes back **Haggling**, the server takes that bag out of the player's hands and holds it with the order. Nobody can offer, stash, sample or sell it again. It goes with the sale, or comes back when the order ends without one (Walked Away, Visitor Left, Got Sick or Evicted, which all carry the order's id). Left in a hand, one bag could be paid for twice: by the customer who countered, and by the next one at the door. The selling model now closes that itself: while one customer is still thinking, an offer to another comes back **Answer First** and nothing changes. The server still holds the bag, because a sample or the stash could take it. The bag is saved too, in a container of its own (`OnOffer`), and after loading, when nobody in the room has handed one over, the first player who walks up and looks at that customer gets the choices.
- **A sale doesn't say who sold.** The one-off messages carry the order and the customer, never a player. Whatever needs the seller (the cash flying to a hand, the practice a sale gives) asks the door who stands at the chain, on the server.
- **A crewmate is never a customer.** Heat (version 2) counts visitors from the economy's knock events, never from the door opening, so a crewmate coming home adds no heat.

### The cash jar and rent (features 14 and 15)

- Cash lives only in the economy model on the server, in whole cents. The jar's fill level on screen comes from the view. The cash jar's **Done when** already includes the networking test: *a test that adds cash from the player's side is refused.*
- In co-op the jar and the rent are the crew's, not one player's. Personal wallets are a stage 3 design question, not a version one feature.

### The day's summary and saving (feature 16)

- The summary is built on the server from yesterday's ledger and copied to every player in the view.
- Only the server writes the save. See [who owns a save](#saves-belong-to-a-crew).

### Heat, the knock and the search (version 2)

- **Server only:** every heat mark, the total, the level, the morning's roll. Players get only what they could notice in the room: the smell and noise readings if version 2 shows them (#231), and what heat sets off: the neighbor's comment, the notice, the patrol car, the knock.
- **The knock:** the server times the thirty seconds to hide. When the door opens, the server decides what the deputy can see from the doorway by checking the room itself (the closet door, the lamp, bags left out), never from any player's camera. Any player can open the door.
- **The caught ending** sends the "what gave you away" breakdown to every player once, at the end.
- **What an arrest leaves the player still at home,** [confirmed by the developer on 23 December 2026](to-review/open-choices.md#picked-on-the-cards): they carry on, and the shared cash pays to get the other one out. When somebody who plays here wasn't arrested (`bSomebodyStillHome` in `Custody/CaughtKeeps.h`), the arrest leaves alone the customer they're serving and today's orders that were already texted, and it doesn't scare those customers off. An arrest before the day's texts go out (warrants are served at 06:00) still costs that day's orders, because every regular holds off while somebody is inside. The bag a haggling customer holds is on the order, not among the bags an arrest can take (`FHoldings::Bags`): whoever wires the hand-over keeps it out of that list, or a seized bag could still be paid for. Everything else still goes as if the room had one player: the jar, the bags, the bank and the crew give up their share, some regulars stop texting and all of them hold off, and the rent waits. The crew pays for an arrest, not the person, so nobody's money is tracked apart. Nothing in the game sets the flag yet.

### Sounds and story scenes (feature 17, story)

- Sounds and barks are one-off messages, played on each machine. A scene plays once for the players in the room and never replays for someone who joins late.

## Two players at once

| Situation | What the server does | What the other player sees |
| --- | --- | --- |
| Both grab the watering can | The first request wins; the can records who holds it | It in the other player's hands, and a short "taken" sound |
| Both reach for the phone | The first to pick it up holds it | It in the other player's hand |
| Both accept the same order (stage 3, a phone each) | The first answer stands; the second is refused | The order already accepted |
| One weighs at the scale | The scale is in use until the bag is sealed or the player walks off | The scale's reading, but no controls |
| Both stand at the door | The player at the chain is the one the customer deals with | The handover, from behind |
| One player sleeps | Nothing until everyone sleeps | "1 of 2 asleep" |
| One takes from the jar the other is weighing from | At most what is off the pan leaves the jar. The pan settles and the new reading goes out | The reading drop, if buds had to come off the pan |
| Both end the same visit: each opens the door on the inspector or the deputy in the same moment | The first request ends the visit and the second is refused. The heat model adds an inspection's heat, or cuts the heat after a clean knock, every time it is told a visit is over, so the server tells it once | The door already open |
| Everyone is asleep and the night runs | The night runs once for the room and rests each player once, with one call for the whole night. Told twice, the Nerve model rests a player twice, and eight calls of an hour don't rest the same as one of eight hours | The same summary |
| One offers a bag while the other's customer is still thinking | The model refuses it (**Answer First**) until that offer is answered | The haggle, still on screen |
| One hands a bag over while the other reaches for it | The bag belongs to the order from the offer on (see [the door](#orders-the-door-and-haggling-features-11-to-13)) | The bag gone from the hand |

## Joining, leaving and the host leaving

### Joining (stage 3)

- A friend joins through a Steam invite or the friends list, into the host's game.
- **One thing to fix then:** each PC sets the closet door ajar by itself when the game starts. If the host has opened and shut that door, a joiner sees it ajar and the host sees it shut, until somebody uses it. Whether it was ever opened has to be replicated by then.
- **They arrive through the front door with their own keys, never with a knock**, because in this game a knock always means a customer or the police. They appear in the hallway and walk in. If the door is busy (a customer at the chain, or the police knock), they wait out of sight until it clears. If the chain is on, the server takes it off for them.
- They catch up from replicated state: the plant, the tray, the jar, the clock and the phone's history. Story scenes and one-off messages don't replay.
- **Another thing to fix then: whatever moves or makes a sound from an OnRep.** A joiner's PC gets `bOpen` and `Notch` as they stand, and each OnRep then plays as if somebody had just used the thing. A door that is open when a friend arrives swings open once more for them, with its sounds, and the front door's chain clanks. (Reasoned from how Unreal sends a first value, not tried in the editor.) The lamp has a guard for this (`bPlaced`, on the [animation page](animation/README.md#the-other-motions)); the doors don't. By stage 3, play a door's swing and sounds from a one-off message that carries the new state, sent just before the variable is set, and let the OnRep only put the door where it belongs when nothing is playing.
- **A third thing to fix then: the save while a join is still connecting.** The save code refuses every write while Unreal calls the world a client, and Unreal already does that for the world a player is leaving while their join connects (Epic's bug report UE-274620, for 5.6; not checked on 5.9). Their own game runs on in those seconds. If the join fails or is cancelled, it carries on with a save that missed them: in the proof a sale's cash is saved a minute later, and its bag is back on the shelf after a restart. The save should ask whether this world has its own connection to a host, not what the net mode says, and a write it can't make yet should be held, never dropped. ([The bug](bug-hunt/bugs/save-dropped-while-joining.md), shown on stand-in headers only.)
- In version one the only second player is the editor's two-player test. Both players start at once, player 2 by the front door. The default game mode puts each player at a random free start, so tag the two starts `Host` and `Guest` and have the game mode pick by tag.

### A player leaves or drops

The server cleans up straight away, so nothing is lost or duplicated:

1. Whatever they held is put down at their feet, on the floor. (A held item that is only attached to the character would be left floating where they stood.)
2. A mini-game they were in the middle of is cancelled, and its inputs go back where they came from.
3. The scale, the door or anything else they were using is freed.
4. Their part of the save is written.
5. Their player state waits for a while in case they rejoin. Unreal's game mode class `AGameMode` (not the simpler `AGameModeBase`) keeps leavers' player states in its inactive list and gives them back when the same player returns (`FindInactivePlayer`, `OverridePlayerState`). So the project's game mode and game state are `AGameMode` and `AGameState` from the groundwork week; the two must match.

### The host leaves

- **Unreal has no host migration.** When the host quits or crashes, the other players go back to the main menu with a plain message: *The host left. The run is saved on their PC.* There is no attempt to keep the game running on someone else's machine.
- Because changes are saved as they happen, a host crash loses seconds. A sale or a harvest in progress is saved whole or not at all.

## Saves belong to a crew

- **A run lives on the host's PC and only the host's game writes it.** The run holds the world (the room, the plant, the jar, heat) and the crew: one entry per member, under their Steam ID, with what is theirs (practice and skill, and in stage 3 their pockets).
- **A player's own machine never opens the run's save.** Guests don't keep a copy, so they can't edit one and bring it back.
- **Joining a friend's run never changes your own runs.** Cash, product and skill earned in a friend's run stay in that run, so nothing can be duplicated by moving between runs. Whether skill should travel with a player is a stage 3 design choice; this plan keeps it in the run.
- **Handing a run to a crewmate** is a menu button in stage 3: export the run to a file, the crewmate imports it and hosts. Steam Cloud only syncs each player's own files, so it can't share a run on its own.
- When a known member joins, they get their entry back. A new face gets a fresh entry.
- The [save code](../Plugins/FeloniousSim/Saving.md) already sets the rules this needs: sections, as-it-happens journaling, and all-or-nothing actions. Stage 3 adds a crew section and one member section per player.
- **Hired workers are something else.** From Update 2 the run also holds the people who work for the players, with rules for co-op of their own: see [the crew](design/crew.md#the-crew-in-co-op).

## Hosting on Linux and Steam

### Stage 1 and 2: the editor's two-player test

- **Play As Listen Server with 2 players** is the test for every feature. Both windows run inside one editor process by default (**Run Under One Process**), which loads fast but shares one `Saved/` folder. So the save code must make sure only the server's copy of the game touches it (see the changes below).
- **Slow it down.** Network emulation (Editor Preferences, Level Editor, Play, Multiplayer Options) has Average and Bad profiles. In the console: `NetEmulation.PktLag 150` adds 150 ms, `NetEmulation.PktLoss 5` drops 5% of packets, `NetEmulation.Off` turns it off. These delay what the window they're typed in sends.
- **Late joining** can be tried in the editor in stage 3: Editor Preferences has had an experimental **Allow Late Joining** setting that adds an **Add Client** option to the Play menu during play (reported on Epic's forums in 2022; check it's still there in 5.9).

### Optional: two packaged builds on the home network (stage 2)

A [packaged Linux build](guides/making-a-build.md) can host and join over the home network with no Steam at all. Use a test build, because `-log` shows nothing in a Shipping one:

```fish
./FeloniousActivity.sh 'L_Studio?listen' -log
```

and on the second PC, with the host's address:

```fish
./FeloniousActivity.sh 192.168.1.20 -log
```

**CachyOS turns its firewall (ufw) on by default, and it blocks this.** Open Unreal's game port on the host first:

```fish
sudo ufw allow 7777/udp
```

### Stage 3: Steam

- **Use Online Subsystem Steam with the Steam Sockets net driver.** Epic's newer Online Services reaches Steam only through an adapter around the older system, and Epic's staff recommend the older Online Subsystem for Steam (January 2026). Steam Sockets sends the game through Valve's relay network: no port forwarding for the host, the players' home addresses stay hidden, it's encrypted, and it works between Windows, Mac and Linux.
- **The config**, for the stage 3 work (from Epic's 5.9 pages; not tried in this project yet). Switch on the **Online Subsystem Steam** and **Steam Sockets** plugins. In `Config/DefaultEngine.ini`:

  ```ini
  [OnlineSubsystem]
  DefaultPlatformService=Steam

  [OnlineSubsystemSteam]
  bEnabled=true
  SteamDevAppId=480
  bInitServerOnClient=true
  ```

  and in each platform's file, `Config/Linux/LinuxEngine.ini` and `Config/Windows/WindowsEngine.ini`, as Epic's Steam Sockets page shows:

  ```ini
  [/Script/Engine.GameEngine]
  !NetDriverDefinitions=ClearArray
  +NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="/Script/SteamSockets.SteamSocketsNetDriver",DriverClassNameFallback="/Script/SteamSockets.SteamNetSocketsNetDriver")
  ```

  `480` is the test app ID every developer shares. The game's own app ID replaces it before anyone outside the project plays.
- **Test Steam in Standalone or a packaged build**, not the editor's play windows. **The Steam client must be running**, on Linux too. While testing, Unreal writes `steam_appid.txt` next to the game; it must never be uploaded to Steam.
- **One Steam account per machine.** Steam runs one client per computer, so testing two players through Steam needs a second machine: a second PC, a Steam Deck (the Linux build runs on it), or a friend.
- **Host and guest must run the same build.** Unreal compares a network version when a player joins and refuses a mismatch, so both need the same commit and the same Unreal hotfix version. Raise **Project Version** (Project Settings, Description) for every build that goes to a friend, so an old build gets a clear refusal instead of strange bugs. `python3 Tools/versions.py` says [what it can be called](guides/builds-and-releases.md#versions-and-saves). A Linux host and a Windows guest on the same build can play together.
- **Known trouble in recent versions, to check early in stage 3** (each one is from a 5.6 or 5.7 report; whether 5.9.0 has the fixes is unconfirmed):
  - Steam Sockets failed to open a listen socket on non-seamless travel from a menu to the game map (UE-239936, marked resolved on December 1, 2026). Use seamless travel from the menu, or host straight into the studio, and test the host flow in a packaged build in the first week of stage 3.
  - Some 5.6 and 5.7 users had to call `Listen` on the world themselves after creating the session.
  - Direct connections with Valve's relay switched off were reported broken in 5.6 and 5.7. Leave the relay on, which is the default.

### Update 4: dedicated Linux servers

- **A dedicated server needs Unreal built from source.** Epic's 5.9 page on dedicated servers says so, and the ready-made Linux engine in `$UE_ROOT` can't make one. The tech plan's line that the dedicated server is "already a Linux program" holds for running it, but building it needs a source build of Unreal 5.9 on CachyOS first. That step is on the [roadmap](roadmap.md#after-launch), and [Builds and releases](guides/builds-and-releases.md#when-unreal-has-to-be-built-from-source) says what it costs.
- Community servers then add relevancy (players only get what's near them), dormancy for objects that change once an hour, bots for load tests, and a trial of Iris behind a switch. Iris is still off by default in 5.9.

## Beginner mistakes in Unreal replication, and how to avoid them

| Mistake | What you see | How to avoid it |
| --- | --- | --- |
| A **Run on Server** event on something the player doesn't own: a placed actor, the game state, another player's character | Works for the host, does nothing for the client. The log says the actor has no owning connection | Send every request through the player's own character, controller or an ability, as above |
| The actor's **Replicates** box isn't ticked | The component's changes never reach the other window | Tick **Replicates** on every Blueprint whose state players must see: the pot, the tray, the scale, the door, the jar |
| Changing a replicated variable on a client | It changes on that screen only, then snaps back | Change replicated state only on the server. In C++, keep it `BlueprintReadOnly`, as the plant and economy code do |
| A one-off message (multicast) used for something that lasts | Players who join late, or after a reload, never see it | One-off messages for sounds and barks; replicated variables for anything that lasts |
| A RepNotify written in C++ that nobody calls on the server | The host's own window never shows the change: the can doesn't tip, the curtains stay shut | In C++ the OnRep function runs on the other PCs only. The function that changes the value calls it for the server too, as `PublishLook` does with **On Look Changed**. A Blueprint **Set w/ Notify** already does |
| Reading the state inside an event handler | The sale shows the old cash for a moment, and a guest's end-of-day card shows the day before | Update screens from the view-changed event; event handlers use only what's in the event |
| Waiting for a change notice to draw the first time | An empty pot or a jar at zero never draws on the client | Draw once from **Get Look** or **Get View** at Begin Play, then listen |
| Begin Play spawning or changing things on every machine | Two cans, one of them a ghost only one player sees | Wrap it in **Switch Has Authority** and only spawn on the server |
| **Get Player Controller (index 0)** or **Get Player Character (0)** in gameplay code | On the server it is always the host, so the client's actions happen to the host | Use the player who made the request: the ability's owner, or the instigator |
| A widget created in server code | The host sees the client's screen | Create widgets only for local players (**Is Local Controller**) |
| Random numbers on players' machines | Each screen rolls a different result | Roll only on the server, from the system's saved stream |
| Trusting a number from the player | A bag that weighs whatever the client says, or a "not a number" that breaks a pot for good | The checks in [How players ask](#how-players-ask-abilities); the server reads its own data |
| A reliable message every frame | The connection fills up and the player is kicked | Never send on tick. Simulate slowly, as CLAUDE.md says |
| Putting shared state on the game mode | Clients get nothing: the game mode exists only on the server | Shared state on the game state, rules on the game mode |
| Mixing `AGameModeBase` with `AGameState` (or `AGameMode` with `AGameStateBase`) | Warnings at start and odd match behaviour | Use the matching pair: `AGameMode` and `AGameState` |
| Push-model replication marked in C++ but not switched on | Nothing breaks, but every property is compared every update | Add `net.IsPushModelEnabled=1` under `[SystemSettings]` in `DefaultEngine.ini` |
| Changing a push-model property without marking it dirty | The change never reaches players once push model is on | Every change goes through one function that marks it dirty, like `PublishLook` |
| Testing only as the host | Everything works, because the host is the server | Do each test from the client window first, then the server window, then both at once |
| Testing only with no lag | Fine at home, broken with a friend | Use network emulation's Bad profile once per feature |
| A held item that is only attached to the character | When the player drops, the item floats in the air | Put held items down on the server when a player leaves |

## The groundwork week

Version one's week 1 ("the game rules run on the server even in solo") becomes these steps. Claude writes the C++ parts; you check them with the two-player test.

1. Game mode `AGameMode` and game state `AGameState`, C++ classes with Blueprint children in `Content/FeloniousActivity/Core`, set as the project defaults. The economy component goes on the game state when the selling code is switched on.
2. Player state with the ability system component (Mixed) and a higher network update rate.
3. `DefaultEngine.ini`: `[SystemSettings]` `net.IsPushModelEnabled=1`.
4. Two player starts in the studio, tagged `Host` and `Guest`, and the game mode picks by tag.
5. A note in each Blueprint's description of whether it replicates.

**Done when** (adds to the groundwork week's test in the [build order](demo/one-room-demo.md)): in the two-player test both players spawn at their own start, the console command `net.IsPushModelEnabled` prints 1, and the log has no "No owning connection" warnings.

## Every feature's network check

Add these to the testing checklist for each feature, on top of the two-player test in [Testing your work](guides/testing-your-work.md#testing-with-two-players):

1. Do it as the **client**, then as the **server**, then **both at once**.
2. Do it with the **Bad** network emulation profile on.
3. Stop, play again: the client sees the same state as the server from the first frame.
4. From stage 3: join late, leave in the middle of the action, rejoin.

## Changes the existing code needs

Found while writing this plan. Each is filed as an issue for the code that owns it, rather than fixed here. Since then #20, #21, #22 and #25 have been fixed, each with tests where the code can run without Unreal; #23, #24 and #26 wait for the week in their last column (#24 is now part of week 1 in the [build order](demo/one-room-demo.md#the-features)).

| Issue | Code | Problem | Fix | When |
| --- | --- | --- | --- | --- |
| [#20](https://github.com/SubparSalad/feloniousactivity/issues/20) | Save subsystem (`USaveGameSubsystem`) | It's a game instance subsystem, so it exists on every machine, and its Blueprint functions (**Save Now**, **Delete Save**, **Has Loaded Save**, **Can Save**, **Get Problem Row**) open the save with no server check. On a guest's own PC in stage 3, the eviction screen's **Delete Save** would delete the guest's own solo run. In the two-player test both windows share one `Saved/` folder, so a client screen calling any of them opens a second copy of the host's save and adds to its journal; its **Save Now**, or closing the window, then writes that older copy over the host's and empties the journal, losing what the host saved since. | Open the save only where the world isn't a client (`GetNetMode() != NM_Client`), and only tidy up on close if this copy opened it. | Before the save is switched on, week 20 |
| [#21](https://github.com/SubparSalad/feloniousactivity/issues/21) | Plant model (`PlantModel.cpp`) | `Water`, `Feed` and the lamp numbers accept "not a number". One such pour leaves the soil water as not-a-number for good, the plant keeps losing health, and the save refuses the pot on the next load. Measured with the plant model: health fell from 1.00 to 0.36 in 48 in-game hours after one bad pour. | Refuse non-finite numbers at every public model function, as the heat and crafting code already do. | Before the watering ability, week 8 |
| [#22](https://github.com/SubparSalad/feloniousactivity/issues/22) | Economy component (`UEconomyComponent`) | `OfferBag` takes grams and grade as free numbers from Blueprint, which invites passing what the client says. `SetPricePerGram` turns "not a number" into cents through undefined behaviour before clamping it. | Take the server's own bag, not numbers; check `isfinite` before converting dollars to cents. | Before the handover ability, week 15 |
| [#23](https://github.com/SubparSalad/feloniousactivity/issues/23) | Economy component and the phone design | Texts are one-off messages and finished orders leave the view, so the phone has no history for a late joiner or after a reload. | A server-side phone log, replicated and saved, that selling and story both write to. Row names and raw values, never finished sentences. The log and its save section are written and tested; connecting them is left. | Feature 11, week 14 |
| [#24](https://github.com/SubparSalad/feloniousactivity/issues/24) | Plant, batch and economy components | Push-model replication is marked in C++ but off in the engine by default. | Add `net.IsPushModelEnabled=1` to `DefaultEngine.ini` in the groundwork week. | Week 1 |
| [#25](https://github.com/SubparSalad/feloniousactivity/issues/25) | Component hookup steps ([plugin README](../Plugins/FeloniousSim/README.md)) | The steps don't say to tick **Replicates** on `BP_Plant` and the tray, or to draw once from **Get Look** at Begin Play. | Add both to the hookup steps. | Week 5 |
| [#26](https://github.com/SubparSalad/feloniousactivity/issues/26) | Crafting model (`CraftModel.h`) | One crafter record (`FCrafter`) per world; in co-op each player needs their own. | Keep one per player state, saved under the player's ID in stage 3. Version one has one player, so nothing changes yet. | Stage 3 |

## Scale check

At 4 players almost all the traffic is walking, which the Character Movement Component already handles well. The simulation adds very little because it changes slowly: one forty-byte plant look every 37.5 seconds, a small economy view on each sale, a clock that sends three numbers only when time jumps. At 64 players on a community server the first things to fill up will be characters and customers walking, not the simulation. That is when relevancy, dormancy for once-an-hour objects and the Iris trial come in (Update 4).

## Sources

- Epic, Unreal Engine 5.9 docs: [Online Subsystem Steam](https://dev.epicgames.com/documentation/en-us/unreal-engine/online-subsystem-steam-interface-in-unreal-engine), [Steam Sockets](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-steam-sockets-in-unreal-engine), [Setting up dedicated servers](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-dedicated-servers-in-unreal-engine) ("You must use a source build of Unreal Engine"), [Introduction to Iris](https://dev.epicgames.com/documentation/en-us/unreal-engine/introduction-to-iris-in-unreal-engine), [Play In Editor multiplayer options](https://dev.epicgames.com/documentation/en-us/unreal-engine/play-in-editor-multiplayer-options-in-unreal-engine), [Network emulation](https://dev.epicgames.com/documentation/unreal-engine/using-network-emulation-in-unreal-engine), [AGameMode](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/AGameMode), [APlayerState](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/APlayerState), [5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) (Steamworks SDK 1.64).
- Epic forums: [OSSv2 and Steam readiness](https://forums.unrealengine.com/t/ossv2-multiplatform-viability-and-steam-readiness/2699262) (staff: "we generally recommend using OSSv1 for Steam"), [5.7 Iris strategy](https://forums.unrealengine.com/t/5-7-iris-strategy/2699685), [Online Subsystem Steam in 5.6](https://forums.unrealengine.com/t/is-there-anyone-who-can-run-the-online-subsystem-steam-properly-in-ue-5-6/2543935?page=4), [UE-239936](https://issues.unrealengine.com/issue/UE-239936), [Steam networking without relays in 5.6](https://forums.unrealengine.com/t/steam-networking-without-relays-is-broken-in-ue5-6/2683846), [the Add Client button](https://forums.unrealengine.com/t/apparently-there-is-a-button-for-adding-clients/683432).
- Push model: [what bIsPushBased does](https://james65535.github.io/posts/thereplicatedcakeisalie), [net.IsPushModelEnabled defaults to false](https://indxzero.github.io/ue544cvarwiki/articles/net.ispushmodelenabled) (checked in 5.4; check it in 5.9 with the console).
- Gameplay Ability System: [GASDocumentation](https://github.com/phalasz/gasdocumentation) (where the component goes, replication modes, the low player state update rate).
- CachyOS: [the post-install guide](https://wiki.cachyos.org/ko/configuration/post_install_setup) (ufw is on after install) and [LAN games not found](https://discuss.cachyos.org/t/lan-gaming-games-dont-discover/24683).
- Friends in the demo, read 23 December 2026: Starlink on [shared addresses and its router](https://starlink.com/support/article/1192f3ef-2a17-31d9-261a-a59d215629f4); a [one-hour Starlink measurement](https://dev.classmethod.jp/en/articles/starlink-mini-15-second-handover/) (median 28 ms, longest gap 0.2 s); Cloudflare's [free limits for rooms](https://developers.cloudflare.com/durable-objects/platform/pricing/) (100,000 requests and 13,000 GB-seconds a day, 20 incoming messages count as one request, errors past the limit) and its [quick tunnels](https://developers.cloudflare.com/tunnel/get-started/quick-tunnels/) (no account, for testing, a new address each time); which browser features need a [secure page](https://developer.mozilla.org/en-US/docs/Web/Security/Secure_Contexts/features_restricted_to_secure_contexts); Microsoft on [unsigned programs](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/smartscreen-reputation) and [Smart App Control](https://support.microsoft.com/en-us/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions); Deno's [compile](https://docs.deno.com/runtime/reference/cli/compile/). Not checked: Starlink's exact kind of address sharing, any of this between two real homes, and anything on Windows.
- Steam: [one Steam client per computer](https://edgegap.com/blog/steamworks-multiplayer-testing-in-unreal-skip-the-two-machine-setup).
