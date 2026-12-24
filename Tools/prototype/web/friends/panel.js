// The small line at the top of a friends game: the room's code, who is here and who hosts,
// and the link to send to a friend. Its "Players" button opens a list of how steady each
// one's link is, with names and the boxes that say who may host. It also holds a newcomer's
// card for asking to come in, and asks those inside whether to let them. When players hold
// copies of a run that went different ways, a card shows them and anybody picks one.
import { doing } from './seen.js';

const BUTTON = 'pointer-events:auto;font:inherit;color:inherit;background:#2b3038;border:0;border-radius:999px;padding:2px 8px;cursor:pointer';
const TOUCH = 'display:flex;align-items:center;gap:10px;min-height:44px';
const BIG = `${BUTTON};min-height:44px;padding:2px 14px`;
const LINE = 'display:flex;flex-wrap:wrap;gap:6px;align-items:center';
// Text this small in a box makes an iPhone zoom in: 16px doesn't.
const FIELD = 'pointer-events:auto;box-sizing:border-box;flex:1 1 8em;min-width:0;max-width:16em;min-height:44px;font:16px system-ui,sans-serif;color:inherit;background:#101215;border:1px solid #a9adb3;border-radius:8px;padding:0 10px';

// Only what changed is written, so a button under a finger is left alone.
const write = (element, text) => { if (element.textContent !== text) element.textContent = text; };
const show = (element, on, as = '') => {
  const display = on ? as : 'none';
  if (element.style.display !== display) element.style.display = display;
};

const piece = (tag, style = '') => {
  const made = document.createElement(tag);
  made.style.cssText = style;
  return made;
};

const big = (label, press) => {
  const made = piece('button', BIG);
  made.type = press ? 'button' : 'submit';
  made.textContent = label;
  if (press) made.addEventListener('click', press);
  return made;
};

// A box for a name: Enter or its button sends it.
function nameForm(label, send) {
  const form = piece('form', `${LINE};flex:1;margin:0`);
  const input = piece('input', FIELD);
  input.type = 'text';
  input.maxLength = 20;
  input.autocomplete = 'off';
  input.setAttribute('aria-label', 'Your name');
  form.append(input, big(label));
  form.addEventListener('submit', (event) => {
    event.preventDefault();
    send(input.value.trim());
  });
  return { form, input };
}

const WHY = { phone: 'on a phone', hidden: 'window hidden', unwilling: "doesn't want to" };

// Money as the game writes it, without ".00".
const dollars = new Intl.NumberFormat('en-US', { style: 'currency', currency: 'USD' });
const money = (cents) => dollars.format(cents / 100).replace(/\.00$/, '');

// What a player's row says about their link, and how many of its four bars are filled.
function steadiness(link) {
  if (!link?.known) return { level: 0, text: 'measuring…' };
  if (!link.gaps) return { level: 4, text: `${link.ms} ms, steady` };
  return { level: link.gaps === 1 ? 3 : link.gaps <= 3 ? 2 : 1, text: `${link.gaps} ${link.gaps === 1 ? 'gap' : 'gaps'} lately` };
}

function makeRow(seat) {
  const row = piece('div', `${TOUCH};border-top:1px solid #2b3038`);
  row.dataset.seat = seat;
  // Four bars, each taller than the last: filled or outlined, so color is never needed.
  const bar = piece('span', 'display:flex;flex:none;gap:2px;align-items:flex-end;height:16px');
  bar.setAttribute('aria-hidden', 'true'); // the words beside it say the same
  for (let i = 0; i < 4; i += 1) bar.append(piece('span', `box-sizing:border-box;width:5px;height:${7 + i * 3}px;border:1px solid #a9adb3`));
  const text = piece('span', 'flex:1;min-width:0;overflow-wrap:anywhere');
  const top = piece('div');
  const name = piece('b');
  const tags = piece('span');
  const words = piece('div', 'color:#b9bcc1');
  top.append(name, tags);
  text.append(top, words);
  row.append(bar, text);
  return { row, bar, text, name, tags, words, level: -1 };
}

export function createPanel({ missing = false, code, link, named = '', clockText, onPause, onTakeover, onDrop, onWilling, onKeep, onName, onAnswer, onRemove, onAgain, onPick }) {
  const box = document.createElement('div');
  box.id = 'friends';
  // Under the goal strip, where the wall is bare. Only the buttons take a touch.
  // Wraps onto a second line on a phone, so no button ends up off the screen.
  box.style.cssText = 'position:fixed;top:64px;left:8px;max-width:calc(100vw - 16px);box-sizing:border-box;z-index:60;max-height:calc(100vh - 68px);overflow-y:auto;display:flex;flex-wrap:wrap;gap:4px 8px;align-items:center;pointer-events:none;'
    + 'padding:3px 10px;border-radius:12px;background:rgba(16,18,21,.85);color:#e8e6e1;font:12px/1.4 system-ui,sans-serif';
  const words = document.createElement('span');
  const hosted = document.createElement('span');
  const busy = document.createElement('span');
  busy.style.color = '#c9b98a';
  const buttons = document.createElement('span');
  buttons.style.display = 'contents'; // they wrap along with the words
  // The list takes a whole line of its own under the buttons, and scrolls on a short screen.
  const list = piece('div', 'flex-basis:100%;max-height:max(88px,calc(100vh - 260px));overflow-y:auto;pointer-events:auto');
  list.id = 'friends-players';
  list.hidden = true;
  const rows = piece('div');
  list.append(rows);
  // The newcomer's card, and who is asking to come in. Both stay up over the title.
  const card = piece('div', `${LINE};flex-basis:100%;pointer-events:auto;padding:4px 0;font-size:14px`);
  const said = piece('div', 'flex-basis:100%');
  said.setAttribute('role', 'status');
  const ask = nameForm('Ask to come in', (name) => {
    if (name) onName(name);
    else ask.input.focus();
  });
  ask.input.value = named;
  const again = big('Ask again', () => onAgain());
  card.append(said, ask.form, again);
  card.id = 'friends-card';
  const door = piece('div', 'flex-basis:100%;max-height:max(96px,calc(100vh - 220px));overflow-y:auto;pointer-events:auto;font-size:14px');
  door.id = 'friends-door';
  // The copies of a run that went different ways, one of them to be picked. Up over the
  // title too, and two side by side where the screen is wide and short.
  const fork = piece('div', 'flex-basis:100%;max-height:max(120px,calc(100vh - 100px));overflow-y:auto;pointer-events:auto;font-size:14px;flex-wrap:wrap;gap:0 12px;align-items:center');
  fork.id = 'friends-copies';
  const question = piece('div', 'flex-basis:100%;padding:4px 0');
  question.setAttribute('role', 'status');
  fork.append(question);
  show(card, false);
  show(door, false);
  show(fork, false);
  box.append(words, hosted, busy, buttons, card, fork, door, list);
  document.body.append(box);
  if (missing) {
    words.textContent = "This browser can't play with friends: it has no shared workers. Try another browser. You're playing alone.";
    setTimeout(() => box.remove(), 15000); // said once: it mustn't stay over the game
    return null;
  }

  // What is typed here stays here: the game listens on the document, some of it on the way down.
  for (const type of ['keydown', 'keyup', 'keypress']) {
    window.addEventListener(type, (event) => {
      if (event.target.type === 'text' && box.contains(event.target)) event.stopPropagation();
    }, true);
  }

  const button = (label, press) => {
    const made = document.createElement('button');
    made.type = 'button';
    made.textContent = label;
    made.style.cssText = BUTTON;
    made.addEventListener('click', press);
    buttons.append(made);
    return made;
  };
  let open = false;
  const players = button('Players ▾', () => {
    open = !open;
    list.hidden = !open;
    players.setAttribute('aria-expanded', String(open));
    write(players, open ? 'Players ▴' : 'Players ▾');
  });
  players.setAttribute('aria-expanded', 'false');
  players.setAttribute('aria-controls', list.id);
  players.hidden = true;

  const checkbox = (label, change) => {
    const line = piece('label', `${TOUCH};border-top:1px solid #2b3038;cursor:pointer`);
    const tick = piece('input', 'width:20px;height:20px;margin:0;flex:none');
    tick.type = 'checkbox';
    tick.addEventListener('change', () => change(tick.checked));
    const text = piece('span');
    text.textContent = label;
    line.append(tick, text);
    list.append(line);
    return { line, tick };
  };
  const willing = checkbox('I can host', (on) => onWilling(on));
  const keeping = checkbox('Keep me as host', (on) => onKeep(on));
  keeping.line.hidden = true;

  const copy = button('Copy invite link', async () => {
    try {
      await navigator.clipboard.writeText(link);
      copy.textContent = 'Copied';
    } catch (error) {
      window.prompt('Copy this link', link);
    }
  });
  const hold = button('', () => onPause());
  const take = button('Make me host', () => onTakeover());
  button('Drop me for 10 s', () => onDrop());
  hold.hidden = true;
  take.hidden = true;

  let count = 1;
  let shut = ''; // full, or replaced: the room has no place for this window
  write(words, `Looking for room ${code}…`);
  const names = new Map(); // seat → name, from the room
  const links = new Map(); // seat → how steady they are, from the room, about once a second
  const listed = new Map(); // seat → its row in the list
  const founders = new Set(); // seats that may take others out
  let outside = null; // the room's last word to somebody it hasn't let in
  let knocks = [];
  const asking = new Map(); // who → their line at the door
  let copies = []; // the ways the run went, when there is a choice to make
  const offered = new Map(); // seat → its line on that card

  const rename = (made, on) => {
    made.renaming = on;
    show(made.text, !on);
    show(made.change, made.mine && !on);
    show(made.form, on, 'flex');
  };
  const disarm = (made) => {
    clearTimeout(made.timer);
    made.armed = false;
    write(made.remove, 'Remove');
  };
  const addTools = (made, other) => {
    const edit = nameForm('Save', (name) => {
      rename(made, false);
      if (name && name !== names.get(other)) onName(name);
    });
    made.form = edit.form;
    made.change = big('Change name', () => {
      edit.input.value = names.get(other) || '';
      rename(made, true);
      edit.input.focus();
      edit.input.select();
    });
    made.remove = big('Remove', () => {
      if (made.armed) {
        disarm(made);
        onRemove(other);
      } else {
        made.armed = true;
        write(made.remove, 'Really remove?');
        made.timer = setTimeout(() => disarm(made), 4000);
      }
    });
    made.row.style.padding = '3px 0';
    made.row.append(made.form, made.change, made.remove);
  };
  const draw = (seat, host) => {
    for (const [other, made] of listed) {
      if (!names.has(other)) {
        made.row.remove();
        listed.delete(other);
      }
    }
    for (const [other, name] of names) {
      let made = listed.get(other);
      if (!made) {
        made = makeRow(other);
        addTools(made, other);
        rows.insertBefore(made.row, [...rows.children].find((row) => Number(row.dataset.seat) > other) || null);
        listed.set(other, made);
      }
      const at = links.get(other);
      const { level, text } = steadiness(at);
      if (made.name.textContent !== name) disarm(made); // somebody else may have this seat now
      write(made.name, name);
      made.mine = other === seat;
      rename(made, Boolean(made.renaming) && made.mine);
      const removable = !made.mine && founders.has(seat);
      if (!removable && made.armed) disarm(made);
      show(made.remove, removable);
      write(made.tags, `${other === seat ? ' · you' : ''}${other === host ? ' · hosting' : ''}`);
      write(made.words, at?.why ? `${text} · rather not host: ${WHY[at.why]}` : text);
      if (made.level !== level) {
        made.level = level;
        [...made.bar.children].forEach((step, i) => {
          step.style.background = i < level ? '#e8e6e1' : 'transparent';
          step.style.borderStyle = level ? 'solid' : 'dashed';
        });
      }
    }
  };
  const drawDoor = (waiting) => {
    for (const [who, made] of asking) {
      if (!waiting.some((knock) => knock.who === who)) {
        made.row.remove();
        asking.delete(who);
      }
    }
    for (const { who, name } of waiting) {
      let made = asking.get(who);
      if (!made) {
        const row = piece('div', `${LINE};border-top:1px solid #2b3038;padding:4px 0`);
        const text = piece('b', 'flex:1 1 10em;min-width:0;overflow-wrap:anywhere');
        row.append(text, big('Let in', () => onAnswer(who, true)), big('Not now', () => onAnswer(who, false)));
        door.append(row);
        asking.set(who, made = { row, text });
      }
      write(made.text, `${name || 'Somebody'} wants to come in`);
    }
    show(door, waiting.length > 0);
  };
  const stand = (made) => { // back to the first tap
    clearTimeout(made.timer);
    made.armed = false;
    write(made.button, made.label);
  };
  const offer = (other) => {
    const row = piece('div', `${TOUCH};flex:1 1 17em;min-width:0;border-top:1px solid #2b3038;padding:4px 0`);
    row.dataset.seat = other;
    const text = piece('span', 'flex:1;min-width:0;overflow-wrap:anywhere');
    const made = { row, text, armed: false, label: '', of: '' };
    // As wide before the second tap as after it, so it stays under the finger.
    made.button = big('', () => {
      if (made.armed) {
        stand(made);
        onPick(other);
        return;
      }
      for (const one of offered.values()) stand(one);
      made.armed = true;
      write(made.button, `Really? The ${offered.size > 2 ? 'others are' : 'other is'} set aside.`);
      made.timer = setTimeout(() => stand(made), 4000);
    });
    made.button.style.flex = '0 0 11em';
    made.button.style.borderRadius = '12px';
    row.append(text, made.button);
    fork.insertBefore(row, [...fork.children].find((one) => Number(one.dataset.seat) > other) || null);
    offered.set(other, made);
    return made;
  };
  const drawFork = (view, seat, on) => {
    const rows = on ? copies : [];
    for (const [other, made] of offered) {
      if (!rows.some((copy) => copy.seat === other)) {
        stand(made);
        made.row.remove();
        offered.delete(other);
      }
    }
    show(fork, rows.length > 0, 'flex');
    if (!rows.length) return;
    write(question, rows.length > 1 ? `There are ${rows.length} copies of this run. Which one do you want to play?` : 'There is a copy of this run here.');
    for (const copy of rows) {
      const made = offered.get(copy.seat) || offer(copy.seat);
      const whose = copy.seat === seat ? 'Your' : `${copy.name || names.get(copy.seat) || `Player ${copy.seat}`}'s`;
      // The run being played moves on while the card is up, so its numbers come from the view.
      const day = copy.live ? view?.clock?.day : copy.day;
      const cents = copy.live ? view?.jar?.cents : copy.cents;
      const minute = copy.live ? view?.clock?.minute : copy.minute;
      const at = day === undefined || cents === undefined ? '' : `: day ${day}, ${clockText(minute)}, ${money(cents)}`;
      // A second tap must pick what the first one was for.
      const of = copy.live ? 'live' : `${whose} ${minute} ${cents}`;
      made.label = copy.live ? 'Keep this one' : 'Play this one';
      if (made.of !== of) {
        made.of = of;
        stand(made);
      }
      if (!made.armed) write(made.button, made.label);
      write(made.text, `${copy.live ? "The one you're playing now" : `${whose} copy`}${at}`);
    }
  };
  const drawCard = () => {
    show(card, Boolean(outside) && !shut, 'flex');
    if (!outside) return;
    const { t, named: hasName, home, left } = outside;
    const naming = t === 'knocking' && !hasName;
    let text = 'What should they call you?';
    if (t === 'removed') text = 'You were taken out of this room.';
    else if (t === 'notin') text = left > 0 ? 'They said not now.' : 'They said no.';
    else if (!naming) text = home ? 'Asked to come in. Somebody in the room has to say yes.' : 'Nobody is in yet. The first of them to arrive will be asked.';
    write(said, text);
    show(ask.form, naming, 'flex');
    show(again, t === 'removed' || (t === 'notin' && left > 0));
  };
  const hear = (msg) => {
    if (msg.t === 'welcome') {
      shut = '';
      outside = null;
    } else if (msg.t === 'knocking' || msg.t === 'notin' || msg.t === 'removed') {
      shut = '';
      outside = msg;
      names.clear();
      links.clear();
      founders.clear();
      knocks = [];
      copies = [];
    } else if (msg.t === 'who') {
      count = msg.here.length;
      names.clear();
      founders.clear();
      for (const player of msg.here) {
        names.set(player.seat, player.name);
        if (player.founder) founders.add(player.seat);
      }
      knocks = msg.knocks || [];
      copies = msg.copies || [];
      for (const seat of links.keys()) if (!names.has(seat)) links.delete(seat);
    } else if (msg.t === 'alive' && msg.links) {
      for (const one of msg.links) links.set(one.seat, one);
    } else if (msg.t === 'full') shut = `Room ${code} is full`;
    else if (msg.t === 'oldbuild') shut = 'Your game is another version. Everybody reload the page.';
    else if (msg.t === 'replaced') shut = 'You joined again in another window. This one has stopped.';
  };
  hear.update = (view, { seat, host, hosting, paused, lost, status }) => {
    // Over the title, a menu or anything else opened, only the words, at the very top, and
    // what is opened starts below them: nothing of it is hidden.
    const screens = ['full', 'overlay'].map((id) => document.getElementById(id)).filter(Boolean);
    const covered = screens.some((screen) => !screen.hidden);
    box.style.top = covered ? '4px' : '64px';
    show(buttons, !covered && !outside, 'contents');
    const name = (other) => names.get(other) || `Player ${other}`;
    if (shut) write(words, shut);
    else if (outside) write(words, `Room ${code}`);
    else if (seat && names.size) write(words, `Room ${code} · you are player ${seat} · ${count} of 4 here`);
    write(hosted, shut || !names.size ? '' : lost ? 'No word from the room…' : host ? `Player ${host} is hosting` : 'Changing host');
    write(busy, outside ? '' : paused ? `Paused for everyone by ${paused === seat ? 'you' : name(paused)}` : doing(view, seat, name));
    hold.hidden = Boolean(shut) || (!(view?.room && view.room.players.length > 1) && !paused);
    write(hold, paused ? 'Carry on' : 'Pause for everyone');
    // (With a copy of your own that can be picked, picking is how you'd host.)
    take.hidden = Boolean(shut) || hosting || !host || lost || Boolean(links.get(host)?.keep) || copies.some((one) => one.seat === seat);
    players.hidden = Boolean(shut) || !names.size;
    list.hidden = !open || covered || players.hidden;
    draw(seat, lost ? 0 : host);
    drawCard();
    drawFork(view, seat, Boolean(seat) && !shut && !outside);
    drawDoor(shut || outside ? [] : knocks);
    if (willing.tick.checked !== status.willing) willing.tick.checked = status.willing;
    keeping.line.hidden = !hosting;
    if (keeping.tick.checked !== status.keep) keeping.tick.checked = status.keep;
    const below = covered ? `${box.offsetHeight + 8}px` : '';
    for (const screen of screens) if (screen.style.paddingTop !== below) screen.style.paddingTop = below;
  };
  return hear;
}
