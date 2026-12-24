// Screens that add nothing to what a phone waits for before the title.
//
// later() is for a part's screen whose code and looks are fetched at the tap that opens it.
// load() resolves to a module whose default is given
// the screen's element and returns { opened(ui), update(ui) }.

export function later(app, load) {
  const root = document.createElement('div');
  root.className = 'screen';
  let made = null;
  let asked = false;
  let up = false; // a screen put down while its code was still on the way is not brought up
  let last = null;
  return {
    el: root,
    region: 'room',
    escapes: true,
    putDown: true,
    opened(ui) {
      last = ui;
      up = true;
      if (made) made.opened(ui);
      else if (!asked) {
        asked = true;
        load().then((module) => {
          made = module.default(app, root);
          if (up) made.opened(last);
        }).catch(() => { asked = false; if (up && root.parentNode) app.game.back(); });
      }
    },
    update(ui) {
      last = ui;
      made?.update(ui);
    },
    closed() {
      up = false;
      made?.closed?.();
    },
  };
}

// ---- The page's own screens that no title needs
//
// Each is fetched at the first touch and made as soon as it arrives, so that it is there
// long before it is opened, also with no connection by then. One opened sooner, or that
// didn't arrive, shows a card with a way back, and fills in by itself.

const atFirstTouch = [];
const TOUCHES = ['pointerdown', 'keydown', 'click']; // a screen reader may send a click alone

function fetchAll() {
  for (const kind of TOUCHES) removeEventListener(kind, fetchAll, true);
  for (const fetchOne of atFirstTouch) fetchOne();
}

// load() fetches the module and make(module) makes its screen. how is what the page has to
// know of the screen before it arrives (region, pauses), and calls names what else main.js
// asks of it, which is passed on once it is there.
export function laterScreen(app, load, make, how, calls = []) {
  let made = null;
  let coming = false;
  let failed = false;
  let up = false; // whether it is the screen that was opened
  let last = null;
  let card = null;
  const asked = [];

  function say() {
    card.querySelector('[data-say]').textContent = failed ? "This didn't load. Check your connection." : 'Opening…';
    const again = card.querySelector('[data-again]');
    again.hidden = !failed;
    again.disabled = !failed; // the page's own focus goes to Back until there is something to try
  }
  function waiting() {
    if (card) return card;
    card = document.createElement('div');
    card.className = 'screen';
    card.innerHTML = '<div class="screen-body"><p class="dim" role="status" data-say></p></div><div class="screen-foot"><button class="btn" data-back>Back</button><button class="btn primary" data-again>Try again</button></div>';
    card.querySelector('[data-back]').addEventListener('click', () => app.game.back());
    card.querySelector('[data-again]').addEventListener('click', fetchIt);
    say();
    return card;
  }
  function arrived(module) {
    made = make(module);
    for (const [name, args] of asked.splice(0)) made[name](...args);
    if (!up) return;
    const focused = card.contains(document.activeElement);
    card.replaceWith(made.el);
    made.opened(last);
    // The button main.js's show() would pick, never the first one blindly: in Settings that one puts everything back.
    if (focused) {
      const buttons = [...made.el.querySelectorAll('.btn:not(:disabled)')].filter((button) => !button.closest('[hidden]'));
      (buttons.find((button) => button.classList.contains('primary')) || buttons[0])?.focus();
    }
    app.draw();
  }
  function fetchIt() {
    if (made || coming) return;
    // "Try again" is about to go: the keyboard moves to Back instead of being lost.
    if (card && document.activeElement === card.querySelector('[data-again]')) card.querySelector('[data-back]').focus();
    coming = true;
    failed = false;
    if (card) say();
    load().then(arrived, () => {
      coming = false; // no connection for a moment: the next tap asks again
      failed = true;
      if (card) say();
    });
  }

  if (!atFirstTouch.length) for (const kind of TOUCHES) addEventListener(kind, fetchAll, true);
  atFirstTouch.push(fetchIt);

  const screen = {
    ...how,
    get el() { return made ? made.el : waiting(); },
    opened(ui) {
      up = true;
      last = ui;
      if (made) made.opened(ui);
      else fetchIt();
    },
    update(ui) {
      last = ui;
      made?.update(ui);
    },
    closed() {
      up = false;
      asked.length = 0;
      made?.closed?.();
    },
  };
  for (const name of calls) screen[name] = (...args) => { if (made) made[name](...args); else asked.push([name, args]); };
  return screen;
}
