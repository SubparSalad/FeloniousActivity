# Visual style guide

How version one looks, and why: its colors, its three fonts, and how the room says things without a meter on the screen. Everything on one page:

![One page with the room at four hours, its colors, the plant and other signs in the room, the screens, the three fonts, and how the colors look to somebody who can't tell red from green](visual-style.svg)

The shapes on it stand in for the models. The colors are worked out from the planned lights, not taken from Unreal, where nothing here has been tried yet.

## The look in five words

**Worn, cramped, lived-in, muted, lamp-lit.** One cheap room, one bulb, and a closet that glows. Nothing is shiny or new except the plant.

The words come from the art plan. They and the colors below are what every page now uses, and they stay open until the director has looked at the sheet and says yes or changes them.

- **The closet is the brightest thing in the room at night.** Your eye goes to the plant first.
- **The plant is the only strong green.** Screens never use green, so a strong green always means the plant.
- **The room is warm and the screens are near-black.** You always know which one you're looking at.
- **Gray boxes stay until the fun check.** This page gives them the right colors and light. It doesn't ask for finished art.

## Colors on a screen

Five do nearly all the work. The full list, with every gray in between, is [visual-style.csv](visual-style.csv).

| Color | Hex | It means | It always comes with |
| --- | --- | --- | --- |
| Night | `#0d0e10` | The back of a screen. Panels are a touch lighter, `#101215` | |
| Paper white | `#f3f1ec` | Words. Second lines are `#a7adb6`, labels and greyed reasons `#9299a6` | |
| **Amber** | `#f2b134` | **Look here:** the chosen button, what you chose, who's talking, a new text, rent day | A thick ring, a bar, a name in capitals, a number, a $ |
| **Blue** | `#6fb7e9` | **Good news:** money in, saved, sold | A + or a check mark |
| **Red** | `#e8836b` | **Bad news:** a refused name, a missed order | The words that say what's wrong |

- **Keep amber rare.** One ring, for the button Enter will press, and at most two other amber things. The scale has the most: a bar under the bag size and one under the grab size you chose.
- **Paper is the exception.** Notes and labels are `#eee7d8` with dark ink, `#26221c`.
- **Words always have a panel, a card or a full dark screen behind them.** On those, every color of text passes 4.5 to 1, the usual line for easy reading. The closest is 4.7.

### Panels over the room

A panel with the room behind it is **88% solid**. The window at noon is nearly white, and at 60%, where one page had it, the second lines disappeared in front of it. At 88% every text color can still be read against pure white.

Captions start at 75%, because the player can change that one in the settings. So captions only use paper white and amber, which can still be read there. They get to 4.5 in front of a white window.

A menu over the room darkens it by half or more first. **That isn't enough for words:** at 65% dark, small gray words in front of the window only get to 3.1. So they still go on a card.

### Shapes

| What | How round the corners are |
| --- | --- |
| Key caps | 6 |
| Buttons and prompts | 10 |
| Panels | 14 to 16 |
| Dialogs | 20 |
| Text bubbles | 22 |

All buttons look the same. The amber ring says which one Enter will press.

## Colors in the room

These are the paints, as the numbers to type in Unreal. They look dull in the color window on purpose: [the lights](../level/room-lighting.md) do the rest.

| Paint | R, G, B | On |
| --- | --- | --- |
| Old cream | 0.50, 0.46, 0.40 | Walls |
| Dull white | 0.60, 0.58, 0.54 | Ceilings |
| Worn brown | 0.22, 0.15, 0.10 | Floors |
| Gray-brown | 0.35, 0.33, 0.30 | The table, counter and shelves |
| Off-white | 0.60, 0.59, 0.55 | Doors, fridge, mattress |

The same wall is pale at noon and deep orange at 9 p.m. That's the room's clock, so don't paint anything orange to make it "warmer". The bulb does that.

### The plant

| Part | R, G, B | What else changes |
| --- | --- | --- |
| Healthy leaf | 0.055, 0.15, 0.03 | |
| Sick leaf | 0.36, 0.28, 0.06 | The leaves sag |
| Burnt tip | 0.05, 0.025, 0.01 | The tips curl up, unless the leaf already hangs |
| Stem | 0.075, 0.14, 0.04 | |
| Bud | 0.13, 0.25, 0.10 | |

- **Dark on purpose.** The lamp is so strong that a normal leaf green turns nearly white under it. The gray-box plant had that problem and has been repainted. Nothing on the plant should be much brighter than the bud.
- **Sick is pale, not just yellow.** Somebody who can't tell red from green sees a dark yellow leaf and a green one as almost the same. A paler yellow is about twice as easy to tell apart.
- **The lamp sets the limit.** These colors are for the best lamp height, 40 cm. At 25 cm everything gets brighter, and healthy and sick leaves come closer together. The sag matters most there.
- **In version one, yellow means low health,** whatever caused it. Hunger is switched off until later.

### The soil

Dry is pale brown, `0.27, 0.195, 0.13`. Wet is nearly black, `0.035, 0.02, 0.012`, and shines a little. The two stay far apart for everybody, even in black and white, because one is so much lighter than the other.

### Things that light up

The scale's display is pale green-gray, `0.56, 1.0, 0.51` at Brightness 4.6, with dark digits, `#1d2a1b`. It's lit so you can read it at night with the bulb off. It belongs to the scale, so don't use it on the game's own screens.

## Target look for the PC demo

What `L_Studio` should end up looking like once it gets real art. The director saw an AI-made still of the closet with the lamp on and said this is how they hope the game turns out (24 December 2026). Eight stills of the whole room were then made in that style, on the measured [floor plan](../level/studio-layout.md). They're reference pictures, kept with the project's private files rather than in this public repository. One of them, the flowering closet, is also [on the front page](../pictures/closet-concept.webp), labeled as concept art.

**Nothing here changes what to build now.** Gray boxes stay until the fun check. This is what to aim materials, lights and props at afterwards.

| Picture | Shows |
| --- | --- |
| 1 to 3, the closet | Seedling, leafy and flowering, with nothing else changed between them |
| 4, the bed corner | The mattress, the window and the building across the street |
| 5, the table | Trim tray, scissors, scale, bags, phone and watering can, laid out to work at |
| 6, the front door | The door, chain, switch and the shelf with the cash jar, from inside |
| 7, the whole room | From the corner by the door, how the parts sit together |
| 8, the kitchen corner | Counter, hot plate, sink and the fridge with its note |

### Light

The pictures are all at night, the hour to judge the look by.

- **The closet lamp wins.** A hard, warm-white pool that fills the closet, lights the inside of its door and spills a short way across the floor. Outside that spill it falls off fast.
- **The bulb is weak and warm.** It makes a soft pool on the ceiling and whatever is under it. Corners stay close to black, but you can still tell what stands in them.
- **The window is cold.** Faint blue-gray on the wall and floor near it, against the two warm lights. Outside: a dark overcast sky, a few lit windows across the street and a dull orange glow from below (the streetlights are version 2).
- **The hallway shows as one thin cold line** under the front door.
- **It's darker than the planned lights.** The [lighting page](../level/room-lighting.md) gives orange walls at 9 p.m. These have a grayer, dimmer room, so expect to turn the bulb down and the window's cold up when the art goes in. Keep the walk paths and the table easy to read.

### Color

- **Two strong colors only:** the plant's green and the lamp's warm white. Everything else is gray-beige, brown and dirty off-white.
- **On screen:** the lit wall reads as a dull tan, the wall in shadow as nearly black, the floorboards as very dark brown, and the closet's back wall under the lamp as pale straw. Judge them in a screenshot, not in the paint's color window.

### Materials

| Thing | How it looks |
| --- | --- |
| Walls and ceiling | Matte old plaster, blotchy, water-stained, paint peeled off in patches. Never a flat single color |
| Floor | Narrow dark brown boards with gaps, scratches and a slight worn shine |
| Doors, frames, baseboards, cupboards | Thick old off-white paint, chipped to show wood at edges and handles |
| Fridge and sink | Yellowed enamel with rust spots; dull, scratched steel |
| Mattress and blanket | Stained striped ticking and a thin faded blanket, rumpled |
| Table and shelves | Bare, scuffed, dark wood |
| Watering can, tray | Dull galvanized metal |
| Pot, lamp | Matte black, so the plant and the light stand out |

### Clutter

A little, and all of it either used or a sign that somebody lives here: a mug, a pair of shoes, dishes and a dented pot, a note on the fridge, a coat hook, a doormat, keys beside the jar. The floor stays mostly clear so the walkways stay open. No posters, no brands, no words you need to read.

**Put each thing where somebody would put it,** with bare wall between a prop and a door frame.

### Where the pictures differ from the plan

The [floor plan](../level/studio-layout.md) wins on positions, apart from the first row, which is still open.

| Picture | Difference |
| --- | --- |
| 1 to 3 | The lamp plugs in inside the closet. The plan has the outlet by the window and the cord under the closet door |
| 7 | The cord wanders toward the mattress, and the table has a lower shelf |
| 8 | Two hot plate rings instead of one hot plate |
| 6 and 7 | The banknotes look like real ones. The game's money is its own design |

## How the room shows information

Before adding anything to the screen, ask whether the room could say it. In version one it says all of this:

| You want to know | The room shows it with | So it never depends on color |
| --- | --- | --- |
| What time it is | The wall clock, the light through the window | The clock's hands |
| Is the plant thirsty? | Pale soil | The leaves hang |
| Did I pour too much? | Dark, shiny soil | A drip and a puddle |
| Is it sick? | Pale yellow leaves | They sag |
| Is the lamp too close? | Dark tips | The tips curl up |
| Is it ready? | Fat buds | Their size and shape |
| How much money is there? | The jar | How full it is |
| Did somebody text? | The phone's screen lights up | It rattles on the table |
| Is somebody at the door? | A knock | The door shakes in its frame, and a caption says so |
| What does the bag weigh? | The scale's display | It's a number |
| Which bag is this? | Your handwriting on the label | It's a name |

Four rules hold for all of them, and for anything added later:

1. **Never by color alone.** A shape, a size, a movement or a word says it too.
2. **Never by sound alone.** The room moves or lights up at the same moment.
3. **What you did shows twice:** where you did it, and in the day's summary.
4. **Nothing flashes** more than three times a second.

[Settings and accessibility](../demo/settings-and-accessibility.md#what-the-room-tells-you-checked-cue-by-cue) checks each cue one by one, for players who can't hear or can't tell colors apart. What does go on a screen is in [Screens and HUD](../ui/README.md).

## The browser game's pictures

The browser game's room was a flat drawing, and it read as paper cut-outs. Looking at it closely, five things were missing, and they are the checklist for every place from now on:

| What was missing | What a place has now |
| --- | --- |
| **Sides.** Every thing was an outline filled with one color | Things are rendered from 3D models, all from one camera, so they have a front, a top and an edge |
| **Light from somewhere.** Light was a see-through shape laid over the drawing | Each lamp and window is rendered by itself, and the phone adds them up in the color of the hour. The wall beside the lamp is bright, the far corner is dark, and shadows fall away from the light |
| **Weight.** Nothing touched the floor | Every thing has a soft shadow under it |
| **Wear.** Flat, clean colors | The paints of this guide, with grain, scuffs and uneven boards |
| **Life.** Nothing moved unless you touched it | The plant sways leaf by leaf, dust drifts in the lamp light, the door swings, soil pours |

The closet is the first place made this way. The people at the door are pictures too ([below](#the-people-at-the-door)). The table and the bed are pictures too. The door itself is still a drawing, and follows in the same way.

### How a place is made

The scripts in [`Tools/browser-art/`](../../Tools/browser-art/README.md) build a place as a small 3D set, in the paints of this guide, and render it with Blender, which is free. Nothing is bought, so the repository can stay public. A place is three kinds of picture:

| Kind | What it is | Shown by |
| --- | --- | --- |
| **A wall** | Everything that never moves, rendered once under even light and once more, in gray, for each light alone. The phone multiplies and adds them, so one set of pictures gives every hour and every lamp height | `light.js` |
| **Loose things** | The pot, the can, the lamp, the jars: each cut out with its own shadow, all on one sheet | `stage.js` |
| **The plant** | Eighteen leaves and buds. The game puts the plant together from them, a little differently for every height and state of health | `plantshape.js`, `liveplant.js` |

The colors and strengths of the light at each hour are in one file, `Tools/prototype/web/roomlight.js`. The game and the render scripts both read it, so a thing rendered for dusk sits right on a wall lit for dusk. Change the light there and nowhere else.

The table is made more simply. Nothing in its light ever moves, so it is three finished pictures of the room (day, dusk and night), faded into each other with no WebGL, and one sheet of the things on it for each hour. The words on things (the scale's reading, the phone's screen, a bag's name) are written live on faces whose corners the render reports, so they stay sharp and true. The hour on screen is about 240 KB and the other two follow it.

The bed is made like the table: three finished pictures, one for each hour, and no WebGL. What it shows outside the window (the sky, the block across the street and its lit windows) glows in its own colors, so no lamp has to reach it. Over the pictures the phone moves two small things: the blue light of a television in a window across the street, at dusk and at night, and now and then a passing car's headlights, on the wall beside the window.

The closet's pictures weigh about 300 KB together. The game fetches them at the first touch and not before, so they add nothing to the time the title screen takes. Until they have come, and on a phone that can't show them, the old drawing stands in, and then fades off the pictures.

### The people at the door

Lenny, Kai and Nadia are the [rendered cast](../../SourceArt/Characters/Cast/README.md), and they move. So do Opal, Dusty, Winslow and Midge, who are asleep until their day comes. Each is about sixty pictures of the same 3D person, in two layers, so a face can change while a hand is busy:

| Layer | What it has |
| --- | --- |
| **Head** | Resting, blinking, three shapes of a talking mouth, looking left, right and down, asking, pleased, let down |
| **Body** | One breath in three steps, their own habit, reaching out, holding the bag up, putting it away, sinking a little |
| **Walk** | The whole person turning toward you and turning away |

The next picture fades in over the last in under a tenth of a second. Breathing and a slow lean from the feet are loops the phone runs by itself. What they do and in which order is in one file of plain lists, `Tools/prototype/web/callerscript.js`, so a gesture can be made longer or rarer without rendering anything.

- **Everybody has a pace and a habit.** Lenny is slow and hitches up his groceries. Kai can't leave his phone alone. Nadia barely moves, and checks her watch. Opal bounces her bread in one palm, Dusty reads the ceiling and holds his own elbow, Winslow folds his gloves once more, and Midge looks up at the door's top hinge.
- **They show what they know.** Somebody who feels a light bag at the door looks let down there. Nadia weighs hers at home, so at the door she gives nothing away, and her text does.
- **One line at a time at the door.** Two captions used to cover the face that was talking.
- **With no deal, they say why before they go.** Whether the price was too high for them or you held yours, they stand in the gap until their line has been said, and only then turn and leave.
- **The hallway is dark at every hour.** It has no window, only a tube that is about to go.
- Their pictures come when that person is on their way: 600 to 800 KB each. Until then, or if they can't be had, the flat person stands in.

### Tone by place

This is not a bright, happy game. The room is dreary, and it only brightens where the place has earned it. A place's light and the way things move in it are chosen together:

| Place | How it feels | Its light | How things move there |
| --- | --- | --- | --- |
| The room: door, table, bed | Dreary. Tired, cheap, a little too dark | Gray by day, deep orange at dusk, near dark at night under one weak bulb | Heavily. Things start slowly and stop slowly. Nothing bounces |
| The closet with the lamp on | The one warm, bright spot, at every hour | The lamp's warm white, strong enough that the wall behind the plant glows | Lightly. Leaves sway, the plant perks up when it is watered and bobs when it reaches a new stage |
| Screens and cards | Near-black, calm | Their own, as under [Colors on a screen](#colors-on-a-screen) | Quickly and calmly, as under [What answers a touch](#what-answers-a-touch). Nothing bounces |

So a new place starts with one question: does the player feel safe and proud here, or watched and broke? A grow space, later a drying room, gets the warm light and the springy motion. A hallway, a street or a police desk stays gray and heavy. People are lit by the same file as the room they stand in, and they move the way the place does.

### How things move

- **Only two things ever change on a moving picture: where it is and how see-through it is.** A phone's graphics chip can do both by itself, without running any of the game's code, so a room at rest costs next to nothing.
- **Two ways of moving,** both named in `stage.css`. *Heavy* is for the room and everything in it. *Springy*, which runs a little past its mark and settles, is only for a living plant and for a moment that went well.
- **Small things happen where you can watch them.** The soil bag tips over the pot and the soil runs in. The seed drops. Water runs from the spout and splashes. A soaked pot drips. The door turns on its hinge and the lamp light spills out across the floor as it opens.
- **The light is part of the motion.** Dusk comes on over a couple of seconds. Dragging the lamp moves its glow on the wall with it.
- **Motion can be turned down.** With *Camera movement: Reduced*, or the phone's own setting, the loops stop and every change simply happens: nothing sways, tips or drops.
- **A place you aren't looking at stands still.** Its loops stop until you face it again.

### What answers a touch

`motion.js` does this for the whole game by itself. A screen or a place doesn't have to ask for it:

- **Under the finger, at once.** A button lights up and gives way by five pixels at each end. A thing in the room lights up with its words, and its picture sinks a little: pale and heavy in the room, warm and springy under the closet's lamp.
- **Letting go** brings it back up. Even the quickest tap stays down long enough to be seen.
- **"Not yet."** A thing or a button that can't be used now shakes its head.
- **Coming and going.** A card, a page or a message slides in within 300 ms and leaves in 150. The phone comes up from below, a deeper page from the right and an earlier one from the left. Nobody waits for any of it: what comes in already works, and what leaves lets every tap through.
- **With movement on Reduced** things light up under the finger, and nothing moves.

`moments.js` has the movements that belong to one thing alone. Whatever you do moves something, and never just swaps one picture for another:

- **In the room, heavily.** The front door turns on its hinge and the chain is let out. The notes in the jar ripple for as long as you count them. The room sinks past you as you lie down, and settles around you when you get up.
- **What you handle has weight.** Buds fall on the pan and the scale gives when they land, not before. A snipped leaf drops, the blades close, and the bud feels it. A slip shakes the bud.
- **No is a person's no.** Somebody who won't take a bag shakes their head, and the bag shakes in your hand.
- **A choice slides.** The mark goes from the old size to the new one.
- **The end of a day comes up out of the black** card by card. The money counts, first in and then out, with the jar rising and falling beside it. On rent day a stamp lands on it. The eviction is one word that falls, and then the reasons. A touch finishes all of it at once.

These look for the parts of today's drawings. `moments.test.mjs` says which, and fails when a drawing no longer has them. A place that gets rendered pictures brings its own movements, as the closet and the table do (on the table what you put down settles and what you pick up lifts off: `tablestage.js`), and takes its old ones out of `moments.js`.

A new rendered place gets the light for free. To let a picture in it sink under the finger too, put `data-touch="<the id of the thing>"` on the box that holds the picture. That box may have a `transform` of its own: `motion.js` and `moments.js` only ever use `translate`, `scale`, opacity and, for a falling leaf and closing blades, `rotate`.

### The big moments

`bigmoments.js` gives the big ones a picture each. Its pictures come from `Tools/browser-art/sill.py` (the night on the sill and the sale) and `hall.py` (the rent and the eviction).

| Moment | What fills the screen | What moves |
| --- | --- | --- |
| The end of a day | The window sill at night, with the money jar filled to the quarter of the rent you hold | Notes fly from the card's **In** line into the jar |
| The rent | An envelope pushed under the door, by the hall's light | The envelope slides in, then the light goes out |
| The first bag sold, and the first of your own bud | The jar from above on a table | A second after the sale, once the cash has landed, notes drop into its mouth and the jar holds more |
| The first harvest | The bud you cut, alone in a warm light | It comes up out of the dark, then the card takes its place. Afterwards it flies to the table |
| The eviction | The door of the flat from the hall, open and dark | The door swings shut and the tube stutters |

- **Dark and dreary.** One weak warm light in a cold room. Nothing celebrates.
- **A tap ends it.** No scene ever holds up the next thing you want to do.
- **Loaded late.** The pictures are asked for after the game has started, never before the title. A moment whose pictures have not arrived plays as it did before.
- **Reduced movement** shows the same pictures, still.

### Chips, labels and dots on a picture

A rendered place is busier than a flat one, so the rules for what lies over it are stricter:

- **Words never lie straight on a picture.** A chip keeps its near-black panel, as under [Panels over the room](#panels-over-the-room).
- **A chip sits beside its thing, not on it,** and never over the plant, the soil or the lamp's light. Those are the game's health display.
- **A dot that marks something you can tap sits on that thing's top edge.** It has to show on the lamp-lit wall as well as in the dark.
- **The amber ring still means "this is next",** and nothing in a picture is amber for any other reason. The lamp's light is warm white, not amber.
- **Nothing in the layer over a picture loops while the room rests.** That layer is a drawing, and one looping thing in a drawing makes the phone work the whole page out again sixty times a second. Hints may pulse a few times and stop. What has to loop is made a picture and put on the stage, like the water and the drips.

### What a phone has to do for it

Measured on the closet, in a test browser with its processor slowed four times and made to draw sixty frames a second, counting how much of the time the page was busy:

| | The old drawing | The pictures |
| --- | --- | --- |
| At rest, door shut | 25% | 9% |
| At rest, seedling | 22% | 15% |
| At rest, ripe plant | 22% | 26% |
| Dragging the lamp | 34% | 58%, with at most one stall of 58 ms |
| Watering | 27% | 46%, no stalls |

Left alone, with nothing asking for frames, the page is busy 2% of the time with the old drawing and 3 to 4% with the pictures.

The test browser draws everything with its processor and has no graphics chip, which is harder on pictures than a phone is. Nothing here has been tried on a real phone yet. Five rules keep it this cheap, and they hold for every new place:

1. **No canvas that the game draws on by hand.** A lit wall is drawn by the graphics chip and shown as it is. A piece cut from it is handed over once as a still picture. Everything else is a plain picture. The first try used a hand-drawn canvas for each wall and each leaf, and the resting closet took 90% of the slowed processor.
2. **Leaves that look alike share one picture.** Health comes in steps so that they do.
3. **A wall is repainted only when its light changes,** less sharply while the light is moving, and sharp again when it rests. A phone that is slow at it is noticed once, at the start, and repaints less often.
4. **Nothing loops in the drawing over a picture,** as above.
5. **One motion to a box.** A box that plays two motions at once, such as a lean that never ends and a bob that plays once, is worked out by the page itself on every frame instead of by the graphics chip. With a whole plant inside the box, that cost more than everything else in the closet: watering fell from 55% busy to 46% when the bob got a box of its own inside the leaning one.

### The title screen

The title is the same room at night, seen from further back: the closet door a hand's width ajar, the grow lamp blazing through the gap and over the floorboards, a few leaves leaning out, and a streetlamp's cold light through the blinds on the wall. It is the game's tone in one picture: a dark, dreary room with one warm, living thing in it. Every 26 seconds a patrol car passes outside and its red and blue run over the wall.

It is made like a place, by `Tools/browser-art/title.py`, with two differences:

- **It comes in two steps.** The game's start may weigh 450 KB, and whatever the title asks for counts in it. So a small, soft picture (240 by 520, under 5 KB) comes with the title, and the sharp one (800 by 1736) and the lights are fetched once the page has fetched nothing for two seconds, and fade in. Until then it looks like a room your eyes haven't got used to.
- **Its light is baked.** The title has no hour of the day, so the phone adds nothing up: the lamp's last fifth and the patrol car's two colors are three small pictures laid over the picture, and only how strongly they show changes.

What moves: the lamp breathes unevenly, like one on an old ballast, dust drifts in its light, the whole picture drifts a few percent over half a minute, and the patrol car's lights flash at most 2.7 times a second (3 is the most that is safe to look at). Calm mode and a phone set to reduce motion get one still picture. A bar of light drawn crisp over the gap was tried and taken out, because it lay over the leaves. The clock on the wall stands at twenty past four.

### What this can and can't do

It can make the room a place: light that is right at every hour, things with weight, a plant that looks alive. It holds up beside the look of a well-made mobile game, at about 300 KB a place.

It can't do these yet, and this is what would close each gap:

| Gap | What closes it |
| --- | --- |
| A thing can only be seen from the side it was rendered from. The can has two poses; a jar can't be turned in the hand | More poses for the things you handle, at a few KB each |
| The plant throws no shadow on the wall or the floor | A soft shadow that grows with it. Small |
| The room is bare: no stains, cables, posters or clutter | More modeling for each place. It costs time, not money |
| The models are built by code, so they are simple. A hand-made or bought model of the lamp, the pot or the plant would look better close up | An artist, or bought models. That costs money and needs the director's yes, and bought files can't go in a public repository |
| The close-ups (hands, the scale, the bud) are still drawings | The same scripts, one close-up at a time |
| It has only been seen in one browser on a server | An afternoon with two real phones, an old Android and an iPhone |

## Fonts

Three fonts, one voice each.

| Font | Whose voice | Where |
| --- | --- | --- |
| **Inter** | The game's | Buttons, prompts, captions, texts from customers, every number |
| **JetBrains Mono** | The landlord's, and machines' | MGMT's texts, the notes, the scale's digits |
| **Caveat Brush** | Ash's hand | The name on a bag |

Caveat Brush was picked over four other handwriting fonts because it's thick, like a marker, so it can still be read on a Steam Deck. Its capital I, small l and 1 also look different from each other.

It has no Cyrillic or Greek letters. JetBrains Mono and Inter do. For any letter a font is missing, use Inter.

### Sizes

Sizes are for a 1920 × 1080 screen. A Steam Deck shows them at about 74%.

| Role | Size | For |
| --- | --- | --- |
| Small | 20 | Times, key names, second lines. **Nothing is smaller** |
| Body | 24 | Anything you're meant to read |
| Caption | 28 | Captions, numbers in a list. **Handwriting starts here** |
| Title | 40 | The top of a screen |

[Text size](../demo/settings-and-accessibility.md#text-size) has the measurements behind these, and how they grow at the player's largest setting.

### Licenses

All three can be used in a game that's sold. They're free, and nothing was bought. Each license was read at its source on 22 December 2026.

| Font | Version | From | License |
| --- | --- | --- | --- |
| Inter | 4.1 | [rsms/inter](https://github.com/rsms/inter/releases/tag/v4.1) | SIL Open Font License 1.1 |
| JetBrains Mono | 2.304 | [JetBrains/JetBrainsMono](https://github.com/JetBrains/JetBrainsMono/releases/tag/v2.304) | SIL Open Font License 1.1 |
| Caveat Brush | 1.096 | [google/fonts](https://github.com/google/fonts/tree/main/ofl/caveatbrush) | SIL Open Font License 1.1 |

[The license](https://openfontlicense.org/ofl-faq/) asks for two things:

- **The license text goes along with the fonts.** Each one is beside its font in `SourceArt/UI/Fonts/`, and `Tools/package-game.sh` copies them into every build.
- **Nobody sells the fonts by themselves.** Selling a game that has them inside is fine.

A new font needs the same: a license that allows selling a game with it, read at the source, saved beside the font as `Name-License.txt`, and a row in `SourceArt/asset-log.csv`.

### Fonts on things in the room

The bag's label and the scale's digits are **Text Render** pieces: words standing in the 3D room. They can't use the fonts from the screens. They need a second copy, made another way.

**Leave this until after the fun check.** Until then the label and the digits use Unreal's own font, and everything works. Nobody has tried these steps on Linux, and the guides they come from ([one](https://www.stevestreeting.com/2025/05/23/creating-distance-field-fonts-in-unreal-engine-5/), [two](https://forums.unrealengine.com/t/how-to-make-clean-big-text-renderers-with-custom-fonts/328859)) are for Windows. Step 5 is where it may stop.

1. Install the font on your PC: in Dolphin (the file manager), open the project's folder, then `SourceArt/UI/Fonts`. Double-click `CaveatBrush-Regular.ttf` and click **Install**. Close Unreal and open it again.
2. In the Content Drawer, open `UI/Common/Fonts`, right-click → **New Folder**, named `World`. Open it. (No `Fonts` folder yet? Do [the game's own fonts](../guides/demo-screens/shared-pieces.md#optional-the-games-own-fonts) first.)
3. Drag `CaveatBrush-Regular.ttf` from Dolphin into `World`. When Unreal asks whether to make a new **Font** as well, choose **Yes**. Don't duplicate the font you made for the screens: a duplicate can't be updated in step 7.
4. You now have a Font and a Font Face. Rename the **Font** to `Font_Handwritten_World` and double-click it.
5. In Details, set **Font Cache Type** to **Offline** and answer **Yes**. A window should open where you choose **Caveat Brush**, size **48**. **If no window opens, or the setting jumps back,** stop here, delete the `World` folder and tell Claude: *"Offline fonts don't work in the Linux editor. Make the bag's label from WBP_BagLabel in a Widget Component instead, with a material that takes the room's light."*
6. Still in Details, open **Import Options** and set:
   - **Texture Page Width** and **Texture Page Max Height** to `1024`
   - **Unicode Range** to `0020-017F`, so names with é or ł keep those letters
   - tick **Use Distance Field Alpha**, which keeps the edges sharp close up
7. **Save** and close the window. In the Content Drawer, right-click `Font_Handwritten_World` → **Reimport**. The settings do nothing until you do.
8. Open `BP_Baggie`, click the label's Text Render, and in Details set **Font** to `Font_Handwritten_World`. **Compile**, **Save**.
9. For the scale's digits, do the same with `JetBrainsMono-Bold.ttf`, named `Font_Typewriter_World`, on the scale's Text Render.

**When it's right:** the bag's name looks written with a marker, both in your hand and in the scale's close-up.

| You see | Try |
| --- | --- |
| The words vanished | **Font Cache Type** isn't **Offline**, or you skipped **Reimport** |
| Little boxes instead of some letters | **Unicode Range** is empty or mistyped. Set it again, then **Reimport** |
| Gibberish or solid shapes | Untick **Use Distance Field Alpha**, then **Reimport** |
| None of that works | Set the Text Render's **Font** back to what it was, and tell Claude what you saw |

**How big it has to be:** on a Steam Deck, about 1.4 cm tall for every meter you read it from. A bag's label is only 3.2 cm tall, so it's made for your hand and the scale's close-up, not for reading across the room.

## For people who can't tell red from green

That's about 1 man in 12. The bottom of the sheet shows the colors as they see them. There's no colorblind mode to switch on, because the colors work for everybody.

How far apart two colors look. About 2 is the least anybody notices, and this project asks for 30 between screen colors that mean different things:

| | Most people | Can't see green light | Can't see red light |
| --- | --- | --- | --- |
| Good and bad | 77 | 69 | 54 |
| Look here and bad | 46 | 35 | 49 |
| Look here and good | 103 | 103 | 100 |
| Healthy and sick leaf | 30 | 19 | 23 |
| Healthy leaf and burnt tip | 63 | 33 | 43 |

A sick leaf is the closest pair, which is why it also sags. With the lamp at 25 cm it drops from 19 to 13. The screen drawings, the icons and the browser version of the game use the same colors.

## Changing a color

1. Tell Claude which color and what's wrong with it, such as *"the red is too pink"*. A screenshot helps.
2. Claude changes it once, in [visual-style.csv](visual-style.csv), and runs `python3 Tools/make-style-sheet.py`. That measures the new color and names the pages, drawings and scripts that still have the old one.
3. Look at the sheet again.

`bash Tools/check-repo.sh` runs the same check before every push. It reads the screen guides, the plant and lighting pages, the icons, the screen drawings and the browser version. It also looks for thin panels, words with no panel, and fonts without the right license. A color on any other page is for whoever writes it to check.

**Adding something new?** Use a color, a size and a corner that's already here. If nothing fits, that's worth a question first.

## What was settled

Pages had grown their own answers. These were the differences, and what every page says now:

| It was | Now |
| --- | --- |
| Panels from 60% to 85% solid, depending on the page | 88%, measured against a white window |
| The pause menu's words and the title screen's version number lay straight on the room | Each has a card or a panel |
| A new text's number was red on some screens and amber on others | Amber. A text isn't bad news |
| One button on a screen was brighter than the others | All alike. The amber ring does that job |
| A sick plant had "spots" on one page and none anywhere else | No spots. Its leaves sag |
| Sick leaves were dark yellow | Pale yellow, so they stand out for everybody |
| Burnt tips only changed color, and barely showed on small leaves | They go fully dark on every leaf, and curl up too |
| A bag's size was written four ways | `an eighth`, the table's own words |
| The bag's name had no handwriting font | Caveat Brush |

## What hasn't been tested

- **The browser game's pictures on a real phone,** and in Safari. So far they have only run in one browser on a server.
- **All of it, in Unreal.** The first real look is in build weeks 5 to 7, when the plant stands under the lamp. Take a screenshot in black and white too: every state of the plant should still be clear.
- **Fonts on things in the room,** on Linux.
- **A real Steam Deck,** and somebody who really is color-blind. The numbers come from a standard simulation of how they see.
