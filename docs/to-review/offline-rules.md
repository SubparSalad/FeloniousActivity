# Offline rules: picks to go through

For the always-on community servers of Update 4. Switched off today, so each of these is one table row or a few lines to change. The rules in plain words: [While you're away](../mechanics/13-while-youre-away.md).

One thing to know first. Your card pick "The night passes while you're away" is the phone game's rule, and it was already built. This job finished a different thing with a similar name: what happens to a crew on a community server while none of them is logged in.

| Choice | What I picked | Why | The other option |
| --- | --- | --- | --- |
| Repair the parked branch or rebuild | Rebuilt on today's main from the branch's own files | It was 613 commits behind, and the save lists had moved (its section number was taken) | Repair in place: more clashes for the same code |
| How time passes with nobody on | One real hour is one hour of your own world, for 7 days at most, then it stands still | It's what the economy design's table says, and 7 days keeps a long absence from wiping anybody out | Run at the server's fast clock (a day every 48 minutes): a weekend away would cost months of rent |
| Coming back | Whole days your world stood still are skipped, the rest of a day is played out | Jumping the clock let a well-timed logout skip rent and the detective's morning for good | Jump straight to the server's time |
| Rent while away | Paid up when you leave: it waits, and nobody evicts you. Already overdue when you leave: it doesn't wait | Without the second half, never being on at midnight with an empty jar meant never paying | Rent always waits: simpler and exploitable |
| A paper raid and the hiding spot | Opened only if the case file points at it, and $500 and 2 bags always stay | As the parked job built it; the design note (O22, still pending) may mean "never opened" | Never open the hiding spot on paper |
| A warrant signed while you were on | A full search of the empty home (table switch `FullSearchIfSignedOnline`) | Otherwise logging out is how you get the lighter raid | Always on paper |
| Logging out once police are on their way | A full search at once, whatever that switch says | Same reason, and it can't be told from pulling the plug | Paper raid after 15 minutes |
| A dropped connection during your 10 minutes back | Police wait 15 minutes before they treat the home as empty | A bad connection shouldn't cost you a raid you couldn't answer | Raid the second nobody is on |
| A server crash | Not you leaving: nobody can rob you, a declared vacation isn't used up, down time counts for nobody, and you get 15 minutes before a paper raid | You couldn't have been there | Treat it like logging out |
| Who can end a vacation | Anybody in the crew, by logging in | Otherwise a second account could keep a crew frozen and safe | Only the player who declared it. The join screen should warn first (not built) |
| A short vacation | Your blocks still go, even for one day | Simple, and a vacation is meant to cost something | Blocks only go after a few days |
| Regulars | Their wait adds up over absences; only a sale, or dealers working a whole hour, ends it | Looking in without selling kept every regular for ever | Any login resets it |
| Dates in your selling side on the way back | Every one moves with the days skipped: orders, sick days, samples, what regulars remember | An order agreed for six should still knock at six | Move only the rent |

Still open, written down as bugs for the bug day: [police in the second you log in](../bug-hunt/bugs/offline-police-come-the-second-you-log-in.md) (3 leaving times in 576) and [a server clock moved by hand](../bug-hunt/bugs/offline-server-clock-set-back.md).
