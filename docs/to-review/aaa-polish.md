# To review: finishing the browser game to a top phone game's standard

The checklist, today's score and the plan are on [the quality page](../mobile-quality.md). These are the choices
made on the way. Work carries on with the picks, so nothing waits on this, except where it says **needs your yes**.

| Choice | Picked | Why | The other way |
| --- | --- | --- | --- |
| How much the game may download | **Keep 450 KB and 4 seconds for the start. Raise pictures and sound from 2 MB to 3 MB, plus up to 4 MB of music that loads last and that a data-saving phone skips. Needs your yes.** Until then every job stays inside 2 MB and music is kept out of the page | The new rooms, the people, the fonts and full sound come to about 2.5 MB, and music to 2.2 to 3.2 MB more. On the slow test phone nothing changes before the title. After it, 3 MB arrives in 15 seconds while you play (today 1.4), and the music in 20 more | **Stay at 2 MB:** softer pictures or fewer sounds, and no music |
| The game's own web address | **Not yet. Needs your yes,** because it makes the game public. Everything else for it is built and left switched off | It's the only way a run survives on an iPhone, and the only way to the home screen and to playing without a signal. It costs $0 on GitHub Pages | **Stay inside the private page:** an iPhone keeps a run for one visit, and "Use a copied save" is the way round it |
| A real phone | **You hold it, for ten minutes, with a one-page list,** once the first sitting is finished. An old phone too, if there is one in the house | Everything so far was measured in Chromium on a server. It can't say how the game feels, sounds from a speaker, or runs in Safari | **A paid service that rents real phones.** Not priced |
| What gets finished first | **The first sitting:** title, closet, table and scale, phone, door, bed, the day's two cards. Then harvest and rent day, then the menus | A new player decides in the first minutes. A whole first sitting that looks finished beats four half-finished rooms | **Room by room,** each one complete before the next |
| Fonts | **The style guide's three** (Inter, JetBrains Mono, Caveat Brush), shipped with the game: 128 KB | They're already chosen, and today none is shipped, so a phone picks its own | **A narrow headline font** for the title and big numbers, such as Barlow Condensed (22 KB). It would change the style guide |
| Testers' tools | **Keep Sandbox, the playtest report and step-through, behind one entry in Settings.** Off the title and the eviction screen | You use them. A player shouldn't meet file names and "simulated player" | **Leave them where they are** while it's a prototype |
| How loud | **The project's own rule for each file, and about -18 LUFS out of the phone,** the level Sony asks of handheld games | The project's rule was written for a PC's speakers. Today's files are far quieter than either | **Only the project's rule** (-23): quieter, and safer next to other apps |
| A buzz on an iPhone | **None, and the switch is hidden there.** Sound and movement carry it | A web page can't make an iPhone buzz | **A store app** later: Apple $99 a year, and the store's rules on this theme |
| Music | **The free pieces the free-assets job picked** (public domain) | $0, and they were chosen to fit | **Written for the game:** about $400 a minute, so about $2,000 for five minutes |
| The people's faces | **Wait for the characters job's finished Lenny,** then decide | Rendered people may be good enough for a demo. If they aren't, this is where money shows most | **An artist** who draws and rigs each person: asking prices $500 to $2,000 a character |
| Numbers set here | **30 seconds of dead air, 2,000 changed px in a resting room, a blink every 5 seconds, 4 takes of a sound, a tenth of the processor at rest** | No source gives these numbers, so they're marked *ours* on the page | **Yours:** say a number and the line changes |
| Lines nobody measured | **They count as not passed** (6 of 79) | A score that guesses isn't a score | **Leave them out of the count** |

Not tried on a real iPhone or Android yet. The prices were read on 23 December 2026 and nothing was bought.
