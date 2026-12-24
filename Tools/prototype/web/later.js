// A screen whose code and looks are fetched at the tap that opens it, so it adds nothing to
// what a phone waits for before the title. load() resolves to a module whose default is given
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
        }).catch(() => { asked = false; if (root.parentNode?.id === 'overlay') app.game.back(); });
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
