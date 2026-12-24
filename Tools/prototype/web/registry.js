// Where a new screen or feature plugs into the page without a line in main.js.
//
// A feature is a file of its own in parts/. It exports one function that is given `app`
// (what main.js lets a part use, listed there) and returns only the hooks it needs:
//
//   screens     { name: screen }             a screen, opened with app.game.open('name')
//   game        { verb(...) {} }             more things the hands can do, on app.game
//   scenes      { closet: (scene) => scene } more in one of the four places: door, table, closet, bed
//   held        { key: [name, () => svg, scale, hint(app)] }  a thing you can hold
//   hand(now)   { html, over } or null       what the bar under the room shows instead
//   acts        { name(button) {} }          what a data-act button in that bar does
//   nudges      { Step: 'place' }            where one of the game's nudges points
//   cues        { Name(cue) {} }             what to do when the game says this happened
//   cutGoes()       a place's name           where freshly cut buds go, the table if nobody says
//   view(before, after)                      every answer from the game
//   wants(view)     a screen's name          a screen that opens by itself
//   front()         a screen's name          what comes before the title
//   beforeWake(view) a screen's name         a screen to show before the morning
//   welcomed(days)  harvested(budOpens)  runStarted()  opened(name)  closed(name)
//   forgotten()                      "Delete everything" was pressed
//
// Where only one answer can count (hand, wants, front, beforeWake, cutGoes), the first part
// by file name with an answer gives it.
//
// Nothing here is loaded for its own sake: a heavy screen is still fetched with import() at
// the tap that opens it. Two parts can't claim one name. A screen's own looks go in a .css file
// of its own, which it adds itself, so no two jobs write at the end of style.css.
//
// A screen says how it behaves about itself: region ('room' or 'full'), pauses, escapes (Escape
// goes back), putDown (a sound when closed), opening() (as it comes up), forced (opens by
// itself, so it is never stacked), passing (taken down once nothing asks for it) and endsDay.

export function createParts(makers, app) {
  const parts = makers.map((make) => make(app) || {});

  const claimed = (kind, taken = []) => {
    const all = {};
    for (const part of parts) {
      for (const [name, value] of Object.entries(part[kind] || {})) {
        if (name in all || taken.includes(name)) throw new Error(`Two parts claim the ${kind} "${name}"`);
        all[name] = value;
      }
    }
    return all;
  };
  const tell = (hook, ...args) => { for (const part of parts) part[hook]?.(...args); };
  const ask = (hook, ...args) => {
    for (const part of parts) {
      const answer = part[hook]?.(...args);
      if (answer) return answer;
    }
    return null;
  };

  return {
    claimed,
    tell,
    ask,
    cue(cue) { for (const part of parts) part.cues?.[cue.cue]?.(cue); },
    scene(scene) { return parts.reduce((made, part) => part.scenes?.[made.id]?.(made) || made, scene); },
  };
}
