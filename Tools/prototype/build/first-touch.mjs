// What a rendered place brings along: the code that lights and moves its pictures, its
// stylesheets, and the pictures with their lists (web/pictures/). And what answers every touch:
// motion.js, moments.js and their stylesheet.
//
// The game fetches all of it at the first touch (web/closet.js and web/juice.js do that with import() inside a
// handler) and never before the title, so the test of how long a phone waits for the game
// (scenarios.mjs) leaves these files out. pictures.test.mjs checks that it may: nothing the game
// loads at its start pulls one of them in.
//
// A new place adds its own files here.

export const AT_FIRST_TOUCH = ['closetstage.js', 'liveplant.js', 'plantshape.js', 'light.js', 'stage.js', 'roomlight.js', 'stage.css', 'closet.css', 'motion.js', 'moments.js', 'motion.css',
  'callerstage.js', 'callerscript.js', 'caller.css',
  'bigmoments.js', 'bigmoments.css',
  'tablestage.js', 'table.css',
  'bedstage.js', 'bed.css'];

// `name` is a path inside the web folder, such as "light.js" or "pictures/plant.js".
export const atFirstTouch = (name) => AT_FIRST_TOUCH.includes(name) || name.startsWith('pictures/');
