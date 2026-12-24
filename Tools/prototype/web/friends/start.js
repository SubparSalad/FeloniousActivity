// Turns friends.html into the game's own page, with the friends core in place of the solo one.

(() => {
  // A room plays a crew run of its own: nothing on this page touches the solo run, its
  // Continue card or its logs. Settings and the answer to the age question are shared. A room
  // joined by link has a place of its own, so it never writes over the run of your own crew.
  const room = new URLSearchParams(location.search).has('join') ? 'crew/guest/' : 'crew/';
  const SHARED = ['fa.settings', 'fa.adult'];
  const game = (name) => name.startsWith('felonious-prototype.') || name.startsWith('fa.');
  const mine = (key) => {
    const name = String(key);
    return !SHARED.includes(name) && game(name) ? `${room}${name}` : name;
  };
  try {
    const solo = window.localStorage;
    for (const call of ['getItem', 'setItem', 'removeItem']) {
      const real = Storage.prototype[call];
      Storage.prototype[call] = function (key, ...rest) { return real.call(this, this === solo ? mine(key) : key, ...rest); };
    }
    // Whoever lists the keys sees the crew's by their usual names, and the solo run's and
    // the settings by names the game doesn't take for its own.
    const list = Storage.prototype.key;
    Storage.prototype.key = function (index) {
      const name = list.call(this, index);
      if (this !== solo || name === null) return name;
      if (name.startsWith(room)) return name.slice(room.length);
      if (name.startsWith('crew/')) return `other/${name}`;
      return game(name) ? `solo/${name}` : name;
    };
  } catch (error) {
    // A browser that keeps nothing has nothing to keep apart.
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
