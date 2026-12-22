# 3. The police don't see a meter

**Status:** ready once you've read it. **Picture:** the [sketch of the caught screen](../../ui/wireframes/v2-03-caught-card.svg), captioned "A sketch of the screen, not the game."

---

**In most crime games, the police know. In mine, somebody has to tell them.**

Felonious Activity has a number called heat. It goes up when your hallway smells, when too many people visit, when the power bill climbs. You'd expect the police to come when it gets high enough.

They can't see it. They aren't allowed to.

What they get is evidence. A neighbor phones in a tip. A patrol notices a light in a fourth-floor window. A new customer turns out to work for the county. Each one goes in a file with three things written next to it: what it is, who it came from and how strong it is.

Then there are three lines the file has to cross. At the first, they can stop you. At the second, they can ask a judge for a warrant. At the third, you'd better have a good lawyer.

Two rules make it feel fair, at least on paper.

**One kind of clue is never enough.** The neighbor can complain about the smell every day for a month. Complaints and tips alone never reach a warrant, however many there are. There's an automatic test that tries it, so nobody can break that rule by accident.

**Different sources count for more than repeats.** Each independent source makes the whole file 25% stronger. So the danger isn't the neighbor. It's the neighbor, and the power bill, and that nice new customer, all in the same week.

It goes the other way too. Leads fade if nothing backs them up. If they search your place and find nothing, the case shrinks by 30%, and they've spent days on it.

Here's how it plays in the simulation. Someone careful never gets a case opened at all. Someone whose place stinks, and who then goes quiet, watches it go cold. Someone careless who sells to the wrong customer gets raided within 20 days.

None of this is on screen yet. It's a model that runs in a test, months ahead of the first patrol car. But I already like the question it asks: not "how much trouble am I in", but "who saw me?"

**What's the least fair way a game has ever caught you?**

---

*Felonious Activity is a crime sim by one developer. I design, direct and test it. The code is written with Claude, an AI, which also drafted the dialogue and helped write this post. Everything in the game so far is made from scratch by scripts and simple shapes, and nothing is bought. It isn't playable yet.*

---

## Before you publish

- [ ] **[confirm]** "I already like the question it asks" is yours to say.
- [ ] The 25%, the 30% and the 20 days still match the case file section of the [simulation page](../../../Plugins/FeloniousSim/README.md) and the [game data](../../../Data/README.md).
- [ ] If post 1 is your only other post, add a line on what the game is.
- [ ] This describes the game's own rules, not real law. Keep it that way in replies.
