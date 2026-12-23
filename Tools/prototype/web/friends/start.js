// Turns friends.html into the game's own page, with the friends core in place of the solo one.

(() => {
  // A room plays a crew run of its own: nothing on this page touches the solo run, its
  // Continue card or its logs. Settings are shared.
  const solo = window.localStorage;
  const mine = (key) => {
    const name = String(key);
    return name !== 'fa.settings' && (name.startsWith('felonious-prototype.') || name.startsWith('fa.')) ? `crew/${name}` : name;
  };
  for (const call of ['getItem', 'setItem', 'removeItem']) {
    const real = Storage.prototype[call];
    Storage.prototype[call] = function (key, ...rest) { return real.call(this, this === solo ? mine(key) : key, ...rest); };
  }

  async function open() {
    const page = new DOMParser().parseFromString(await (await fetch('index.html')).text(), 'text/html');
    for (const sheet of page.querySelectorAll('link[rel="stylesheet"]')) document.head.append(document.importNode(sheet, true));
    for (const script of page.querySelectorAll('script')) script.remove();
    document.body.append(...Array.from(page.body.childNodes, (node) => document.importNode(node, true)));
    const map = document.createElement('script');
    map.type = 'importmap';
    map.textContent = JSON.stringify({
      imports: { './core.js': './friends/core.js' },
      scopes: { './friends/': { './core.js': './core.js' } },
    });
    document.head.append(map);
    await import(new URL('main.js', document.baseURI).href);
  }

  open().catch((error) => {
    document.body.textContent = 'The game could not start. Try the newest Chrome or Firefox.';
    throw error;
  });
})();
