In the browser game's rendered closet, the place you tap to harvest or clear out a plant stays the size of the pot, however tall the plant has grown: a tap on its leaves or buds does nothing. `web/closet.js` adds the soil's height twice to the plant's top, which `web/closetstage.js` already counts from the top of the closet. Reading the code, the sparkles and the "+N cm" tag over the plant should sit too low for the same reason; that part wasn't checked on screen.

Found: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/441
