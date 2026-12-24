// How the screens look: A7, T3, U1 to U5, X1, R4 and R5 of docs/browser/mobile-quality.md.
//
// One tour through about 35 screens, taken three times over (a 390 x 844 phone, a small one, and
// the largest Text size), reads sizes, colors, cut-off words, covered buttons and touch areas
// from the page. A robot plays the days in between (stages.mjs).

import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { PHONE, SMALL } from './phone.mjs';
import { goTo, newRun, playUntil, neverPay } from './stages.mjs';

// The page's own numbers.
const LEAST_PX = 11;          // A7, U3: nothing under this
const BODY_PX = [16, 17];     // U3: body text
const CONTRAST = 4.5, CONTRAST_LARGE = 3; // U4
const MAIN_PX = 48, LEAST_TOUCH = 44;     // T3
const SIZES = 5, ROUNDINGS = 4, BUTTONS = 3; // U2: "about" these many
const DOUBLED = 1.9;          // X1: "text can be doubled", less a little for rounding
// Not on the page. The first four are the old audit's.
const ABOUT = 1;              // U2: one over is still "about", so a person decides
const LARGE_PX = 24, LARGE_BOLD_PX = 18.66; // "large" text, as the web's contrast rule (WCAG) has it
const WORST_SHARE = 0.2;      // contrast is that of the worst fifth of the points under the letters
const OVER = { w: 3, h: 4 };  // px two things must share before one covers the other
const OWN_SHARE = 0.25;       // R5: a hint hiding this much of its own thing lies across it

// ---- Reading one screen (runs in the page)

function look(over, ownShare) {
  const W = innerWidth, H = innerHeight;
  const style = (e) => getComputedStyle(e);
  const shown = (e) => {
    for (let n = e; n && n.nodeType === 1; n = n.parentElement) { const s = style(n); if (s.display === 'none' || Number(s.opacity) === 0) return false; }
    return style(e).visibility !== 'hidden';
  };
  const box = (r) => ({ x: r.left, y: r.top, w: r.width, h: r.height });
  // The part of a rect its parents let through, and why the rest is gone. Scrolled away isn't cut.
  // `from` is the first box that can cut: the parent, or for words their own element.
  const within = (e, r, from = e.parentNode) => {
    let x0 = r.left, y0 = r.top, x1 = r.right, y1 = r.bottom, cut = '', rollsX = false, rollsY = false;
    for (let a = from; a && a.nodeType === 1 && a !== document.body; a = a.parentNode) {
      const s = style(a);
      const svg = a instanceof SVGSVGElement;
      if (a instanceof SVGElement && !svg) continue;
      if (s.overflowX === 'visible' && s.overflowY === 'visible') continue;
      const p = a.getBoundingClientRect();
      // Past a panel that scrolls, what lies outside is only scrolled away.
      if (/auto|scroll/.test(s.overflowX) && a.scrollWidth > a.clientWidth + 1) rollsX = true;
      if (/auto|scroll/.test(s.overflowY) && a.scrollHeight > a.clientHeight + 1) rollsY = true;
      if (!rollsX && (r.left < p.left - 1.5 || r.right > p.right + 1.5)) cut = 'cut at the side';
      // A quarter of a line: tight line boxes overhang by a px or two with nothing lost to the eye.
      if (!rollsY && (p.top - r.top > r.height / 4 || r.bottom - p.bottom > r.height / 4)) cut = 'cut at the top or bottom';
      x0 = Math.max(x0, p.left); y0 = Math.max(y0, p.top); x1 = Math.min(x1, p.right); y1 = Math.min(y1, p.bottom);
    }
    if (!rollsX && (r.left < -1 || r.right > W + 1)) cut = 'off the side';
    if (!rollsY && (r.top < -r.height / 4 || r.bottom > H + r.height / 4)) cut = 'off the screen';
    x0 = Math.max(x0, 0); y0 = Math.max(y0, 0); x1 = Math.min(x1, W); y1 = Math.min(y1, H);
    return { seen: x1 - x0 > 0.5 && y1 - y0 > 0.5 ? { x: x0, y: y0, w: x1 - x0, h: y1 - y0 } : null, cut };
  };
  const full = document.getElementById('full'), sheet = document.getElementById('overlay');
  // Behind a card or a panel that is up, so not on this screen.
  const behind = (e, r) => {
    if (e.closest('[inert]')) return true;
    if (e.closest('#toast, #captions, #cover')) return false;
    if (!full.hidden && !full.contains(e) && !document.getElementById('app').matches(':not(.covered)')) return true;
    const cover = [full, sheet].find((c) => !c.hidden && !c.contains(e));
    if (!cover) return false;
    const top = document.elementFromPoint(Math.min(W - 1, Math.max(0, r.x + r.width / 2)), Math.min(H - 1, Math.max(0, r.y + r.height / 2)));
    return Boolean(top && cover.contains(top));
  };
  const words = (s) => (s ?? '').replace(/\s+/g, ' ').trim();
  const kind = (e) => e.closest('[class]')?.getAttribute('class').split(' ')[0] || e.closest('[id]')?.id || e.tagName.toLowerCase();

  // What lies on top of what. Toasts and captions are over everything; the strip, the bar and
  // pause are over the room; hints (the words on things) are over the drawing.
  const covers = [], hints = [];
  const chips = [...document.querySelectorAll('#spots .chips .chip')].filter((g) => !g.closest('[inert]') && shown(g));
  const tops = [];
  for (const [name, selector] of [['a toast', '#toast'], ['a caption', '#captions > *'], ['the goal strip', '#goalstrip'], ['the bar at the bottom', '#handbar'], ['the price card', '#handbar .haggle'], ['the pause button', '#pause-button'], ['the sale card', '.receipt']]) {
    for (const e of document.querySelectorAll(selector)) {
      if (!shown(e) || e.closest('[inert]')) continue;
      const r = e.getBoundingClientRect();
      if (r.width > 1 && r.height > 1 && (e.closest('#toast, #captions') || !behind(e, r))) tops.push({ name, e, ...box(r), everywhere: Boolean(e.closest('#toast, #captions')) });
    }
  }
  const meets = (a, b) => Math.min(a.x + a.w, b.x + b.w) - Math.max(a.x, b.x) > over.w && Math.min(a.y + a.h, b.y + b.h) - Math.max(a.y, b.y) > over.h;
  const hintBoxes = chips.map((g) => ({ e: g, ...box(g.querySelector('rect').getBoundingClientRect()) }));

  // Every word on the screen.
  const texts = [];
  const nodes = [];
  const walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
  for (let n = walk.nextNode(); n; n = walk.nextNode()) if (words(n.textContent) && !n.parentElement.closest('script, style, option, noscript')) nodes.push([n.parentElement, n]);
  for (const e of document.querySelectorAll('input[type=text], textarea, select')) nodes.push([e, null]);
  for (const [p, n] of nodes) {
    if (!shown(p)) continue;
    const s = style(p), svg = p instanceof SVGElement;
    let rect = p.getBoundingClientRect(), lines = [rect];
    if (n) {
      // Word by word: the spaces at the end of a wrapped line hang past the edge, and that's no cut.
      const range = document.createRange();
      lines = [...n.textContent.matchAll(/\S+/g)].flatMap((m) => { range.setStart(n, m.index); range.setEnd(n, m.index + m[0].length); return [...range.getClientRects()]; });
      range.selectNodeContents(n);
      rect = range.getBoundingClientRect();
    }
    if (rect.width <= 1 || rect.height <= 1 || rect.right <= 0 || rect.left >= W) continue; // in another place of the room, or for a screen reader
    if (behind(p, rect)) continue;
    const t = words(n ? n.textContent : p.selectedOptions?.[0]?.text ?? (p.value || p.placeholder));
    if (!t) continue;
    let scale = 1;
    if (svg) { const m = p.getScreenCTM?.(); if (m) scale = Math.hypot(m.a, m.b); } else if (p.offsetWidth) scale = p.getBoundingClientRect().width / p.offsetWidth || 1;
    // offsetWidth is a whole number and a tilted label's box is wider than its letters: a few percent is neither bigger nor smaller.
    if (!svg && Math.abs(scale - 1) < 0.08) scale = 1;
    let alpha = svg ? Number(s.fillOpacity || 1) : 1;
    for (let a = p; a && a.nodeType === 1; a = a.parentElement) alpha *= Number(style(a).opacity);
    const parts = lines.map((r) => within(p, r, p));
    let cut = parts.map((x) => x.cut).find(Boolean) || '';
    if (!svg && s.textOverflow === 'ellipsis' && p.scrollWidth > p.clientWidth + 1) cut = 'ends in "..."';
    if (s.webkitLineClamp !== 'none' && p.scrollHeight > p.clientHeight + 1) cut = 'cut after some lines';
    texts.push({
      t, size: Math.round(parseFloat(s.fontSize) * scale * 10) / 10, weight: Number(s.fontWeight), family: s.fontFamily.split(',')[0].replace(/["']/g, '').trim(),
      color: svg ? s.fill : s.color, alpha, svg, where: kind(p), off: Boolean(p.closest('button:disabled, [aria-disabled=true]')),
      rects: parts.map((x) => x.seen).filter(Boolean), cut,
      preview: Boolean(p.closest('.notice > span')), // a message's first line in the list, cut by design
      // What lies over it (a hint only over the drawing): those points say nothing about its contrast.
      hidden: [...tops, ...(p.closest('#spots') ? hintBoxes : [])].filter((top) => !top.e.contains(p)).map(({ x, y, w, h }) => ({ x, y, w, h })),
      passing: Boolean(p.closest('#captions, #toast')),
    });
  }

  // Everything that can be pressed, and how big the finger finds it.
  const press = [];
  for (const e of document.querySelectorAll('button, input, textarea, select, a[href], summary, .hots [data-thing]')) {
    if (!shown(e)) continue;
    const thing = e.dataset.thing;
    const r = (thing ? e.querySelector('rect.hit') || e : e).getBoundingClientRect();
    if (!r.width || !r.height || r.right <= 0 || r.left >= W || behind(e, r)) continue;
    const { seen } = within(e, r);
    if (!seen) continue;
    const section = e.closest('.spot');
    const mine = (x, y) => {
      const t = document.elementFromPoint(x, y);
      return Boolean(t) && (e.contains(t) || (thing && t.closest('[data-thing]')?.dataset.thing === thing && t.closest('.spot') === section));
    };
    const cx = seen.x + seen.w / 2, cy = seen.y + seen.h / 2;
    let w = r.width, h = r.height;
    if (mine(cx, cy)) {
      const far = (dx, dy) => { let n = 0; while (n < 60 && mine(cx + dx * (n + 1), cy + dy * (n + 1))) n += 1; return n; };
      w = Math.max(w, far(-1, 0) + far(1, 0) + 1); h = Math.max(h, far(0, -1) + far(0, 1) + 1);
    }
    const label = words(e.getAttribute('aria-label') || e.innerText || e.textContent) || e.tagName.toLowerCase();
    press.push({
      label: label.slice(0, 40), thing: thing || '', w: Math.round(w), h: Math.round(h), main: e.matches('.btn.primary'),
      below: e.matches('.btn.primary, [data-act=decline]') && (seen.h < r.height * 0.9 || seen.w < r.width * 0.9),
    });
  }

  const under = [];
  for (const g of chips) {
    const r = g.querySelector('rect').getBoundingClientRect();
    if (r.right <= 0 || r.left >= W || behind(g, r)) continue;
    // Which thing it belongs to: the touch area drawn around it says.
    const owner = [...g.closest('.spot').querySelectorAll('.words .word:not(.off)')].find((area) => {
      const a = area.getBoundingClientRect(), x = r.x + r.width / 2, y = r.y + r.height / 2;
      return x > a.left && x < a.right && y > a.top && y < a.bottom;
    });
    const said = [...g.querySelectorAll('text')].map((t) => words(t.textContent)).join(' / ');
    under.push({ name: `"${said}"`, e: g, chip: true, ...box(r) });
    if (!owner) continue;
    for (const thing of g.closest('.spot').querySelectorAll('.hots [data-thing]')) {
      const hit = thing.querySelector('rect.hit').getBoundingClientRect();
      const share = Math.max(0, Math.min(hit.right, r.right) - Math.max(hit.left, r.left)) * Math.max(0, Math.min(hit.bottom, r.bottom) - Math.max(hit.top, r.top)) / (hit.width * hit.height);
      if (thing.dataset.thing === owner.dataset.thing) hints.push({ said, thing: owner.dataset.thing, share: Math.round(share * 100) / 100 });
      else if (share >= ownShare) covers.push({ by: `the hint "${said}"`, what: `"${words(thing.getAttribute('aria-label'))}"`, button: true });
    }
  }
  for (const e of document.querySelectorAll('button')) {
    if (!shown(e) || e.closest('#toast, #captions')) continue;
    const r = e.getBoundingClientRect();
    if (!r.width || r.right <= 0 || r.left >= W || behind(e, r)) continue;
    const { seen } = within(e, r);
    if (seen) under.push({ name: `the ${words(e.getAttribute('aria-label') || e.innerText).slice(0, 24)} button`, e, button: true, ...seen });
  }
  for (const e of document.querySelectorAll('[data-part=caller] ellipse')) {
    const r = e.getBoundingClientRect();
    if (shown(e) && r.width && r.right > 0 && r.left < W && !behind(e, r)) under.push({ name: "the caller's face", e, ...box(r) });
  }
  for (const [p, n] of nodes) {
    if (!n || !shown(p) || p.closest('button, .chip, #toast, #captions')) continue;
    const range = document.createRange(); range.selectNodeContents(n);
    const r = range.getBoundingClientRect();
    if (r.width <= 1 || r.right <= 0 || r.left >= W || behind(p, r)) continue;
    const { seen } = within(p, r, p);
    if (seen) under.push({ name: `"${words(n.textContent).slice(0, 24)}"`, e: p, ...seen });
  }
  for (const top of tops) {
    for (const low of under) {
      if (top.e.contains(low.e) || low.e.contains(top.e)) continue;
      // What the price card hides whole is just behind it. Half a button peeking out is a fault.
      const whole = low.x >= top.x && low.y >= top.y && low.x + low.w <= top.x + top.w && low.y + low.h <= top.y + top.h;
      if (top.name === 'the price card' && whole) continue;
      // The strip, the bar and pause lie under a card or a panel, not over it.
      if (!top.everywhere && !low.e.closest('#spots')) continue;
      if (meets(top, low)) covers.push({ by: top.name, what: low.name, button: Boolean(low.button || low.chip) });
    }
  }
  chips.length && under.filter((u) => u.chip).forEach((a, i, all) => {
    const room = under.filter((u) => !u.chip && u.e.closest('#room') && !u.e.closest('#goalstrip, #handbar, #overlay') && u.e.id !== 'pause-button' && (u.button || u.e.closest('#spots')));
    for (const b of [...all.slice(i + 1), ...room]) {
      if (meets(a, b)) covers.push({ by: `the hint ${a.name}`, what: b.chip ? `the hint ${b.name}` : b.name, button: Boolean(b.chip || b.button) });
    }
  });

  // Corners and kinds of button, and pictures whose words no machine can read.
  const corners = new Set(), kinds = new Set();
  let pictures = 0;
  for (const e of document.querySelectorAll('body *')) {
    const r = e.getBoundingClientRect();
    if (!r.width || !r.height || r.right <= 0 || r.left >= W || r.bottom <= 0 || r.top >= H || !shown(e) || behind(e, r)) continue;
    const s = style(e);
    if (e.matches('img, canvas, image') || s.backgroundImage.includes('url(')) pictures += 1;
    if (e instanceof SVGElement) continue; // corners in drawings aren't counted
    const painted = s.backgroundColor !== 'rgba(0, 0, 0, 0)' || parseFloat(s.borderTopWidth) > 0 || s.backgroundImage !== 'none' || s.boxShadow !== 'none';
    const radius = s.borderTopLeftRadius;
    if (painted && radius !== '0px') corners.add(radius.endsWith('%') || parseFloat(radius) >= Math.min(r.width, r.height) / 2 ? 'round' : radius);
    if (e.tagName === 'BUTTON' && !e.disabled && !e.matches('[aria-pressed=true], [aria-disabled=true], [aria-current=true]')) {
      kinds.add([s.backgroundColor, s.backgroundImage.slice(0, 40), parseFloat(s.borderTopWidth) ? `${s.borderTopStyle} ${s.borderTopColor}` : '', radius].join('|'));
    }
  }
  return { texts, press, covers, hints, corners: [...corners], kinds: [...kinds], pictures };
}

// ---- Contrast, from two pictures: the screen as it is, and with its letters taken away

const channel = (v) => (v / 255 <= 0.03928 ? v / 255 / 12.92 : ((v / 255 + 0.055) / 1.055) ** 2.4);
const light = ([r, g, b]) => 0.2126 * channel(r) + 0.7152 * channel(g) + 0.0722 * channel(b);
const ratio = (a, b) => (Math.max(light(a), light(b)) + 0.05) / (Math.min(light(a), light(b)) + 0.05);
const rgba = (css) => {
  const n = css.match(/[\d.]+(e-?\d+)?/g)?.map(Number);
  if (!n) return null;
  if (css.startsWith('rgb')) return [n[0], n[1], n[2], n[3] ?? 1];
  if (css.startsWith('color(srgb')) return [n[0] * 255, n[1] * 255, n[2] * 255, n[3] ?? 1];
  return null;
};

function contrastOf(text, as, bare) {
  const color = rgba(text.color);
  if (!color) return null;
  const alpha = color[3] * text.alpha, found = [];
  for (const r of text.rects) {
    for (let y = Math.max(0, Math.floor(r.y)); y < Math.min(as.height, Math.ceil(r.y + r.h)); y += 1) {
      for (let x = Math.max(0, Math.floor(r.x)); x < Math.min(as.width, Math.ceil(r.x + r.w)); x += 1) {
        const i = (y * as.width + x) * 4;
        // Only where a letter was: elsewhere the two pictures agree.
        if (Math.abs(as.data[i] - bare.data[i]) + Math.abs(as.data[i + 1] - bare.data[i + 1]) + Math.abs(as.data[i + 2] - bare.data[i + 2]) < 6) continue;
        if (text.hidden.some((h) => x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h)) continue;
        const behind = [bare.data[i], bare.data[i + 1], bare.data[i + 2]];
        found.push(ratio(behind.map((v, k) => alpha * color[k] + (1 - alpha) * v), behind));
      }
    }
  }
  if (found.length < 8) return null; // hidden under something, or hardly on the screen
  found.sort((a, b) => a - b);
  return Math.floor(found[Math.floor(found.length * WORST_SHARE)] * 100) / 100;
}

const HIDE = '*, *::before, *::after, *::placeholder { -webkit-text-fill-color: transparent !important; caret-color: transparent !important; } svg text, svg tspan { fill: transparent !important; }';
const still = () => {
  if (!document.getElementById('__still')) document.head.insertAdjacentHTML('beforeend', '<style id="__still">*, *::before, *::after { transition: none !important; }</style>');
  for (const a of document.getAnimations()) { try { if (a.effect.getComputedTiming().iterations === Infinity) a.pause(); else a.finish(); } catch { /* one that can't be */ } }
};

async function read(phone, name) {
  await phone.run(still);
  const seen = await phone.run(look, OVER, OWN_SHARE);
  const contrast = async (texts) => {
    const as = await phone.picture();
    await phone.run((css) => document.head.insertAdjacentHTML('beforeend', `<style id="__bare">${css}</style>`), HIDE);
    const bare = await phone.picture();
    await phone.run(() => document.getElementById('__bare').remove());
    for (const t of texts) { const c = contrastOf(t, as, bare); if (c !== null) t.contrast = Math.min(c, t.contrast ?? 99); }
  };
  await contrast(seen.texts);
  // Then each scrolling panel a step at a time, so that words further down are looked at too.
  const steps = await phone.run(() => {
    window.__rolls = [...document.querySelectorAll('#app *')].filter((e) => /auto|scroll/.test(getComputedStyle(e).overflowY) && e.scrollHeight > e.clientHeight + 4 && e.checkVisibility() && !e.closest('[inert]'))
      .map((e) => ({ e, top: e.scrollTop }));
    return Math.min(8, Math.max(0, ...window.__rolls.map(({ e }) => Math.ceil(e.scrollHeight / (e.clientHeight * 0.8)))));
  });
  for (let step = 0; step < steps; step += 1) {
    await phone.run((step) => { for (const { e } of window.__rolls) e.scrollTop = step * e.clientHeight * 0.8; }, step);
    const more = await phone.run(look, OVER, OWN_SHARE);
    await contrast(more.texts);
    for (const t of more.texts) {
      if (t.contrast === undefined) continue;
      const first = seen.texts.find((one) => one.t === t.t && one.where === t.where && one.color === t.color);
      if (first) first.contrast = Math.min(t.contrast, first.contrast ?? 99); else seen.texts.push({ ...t, late: true });
    }
  }
  if (steps) await phone.run(() => { for (const { e, top } of window.__rolls) e.scrollTop = top; });
  return { name, ...seen };
}

// ---- The tour

const CONFIGS = { normal: { ...PHONE }, small: { ...SMALL }, large: { ...PHONE, largest: true } };

async function tour(lab, which) {
  const { largest, ...size } = CONFIGS[which];
  const phone = await lab.phone(size);
  const screens = [];
  const see = async (name) => { await phone.wait(250); screens.push(await read(phone, name)); };
  const run = (what, ...values) => phone.run(what, ...values);
  const settle = () => phone.wait(600);
  const open = async (screen, name = screen) => { await run((s) => fa.game.open(s), screen); await settle(); await see(name); };
  const close = async () => { await run(() => fa.game.close()); await settle(); };
  const at = async (place, name) => { await goTo(phone, place); await see(name); };
  const play = async (stop, more) => {
    await playUntil(phone, stop, more);
    // The robot's fast days leave their last lines in the captions, all at once. A player would
    // not see those, and opening the pause card clears them.
    if (await run(() => fa.open !== 'trim')) { await run(() => { fa.game.open('pause'); fa.game.back(); }); await settle(); }
  };
  try {
    const options = await run(async () => (await import('./settings.js')).ROWS.find((r) => r.key === 'TextSize').options.map(([v]) => v));
    if (largest) await run((v) => fa.game.settings.set('TextSize', v), Math.max(...options));
    await settle();
    await see('the title');
    // One real touch, as any player's first: only then are the closet's pictures fetched.
    await phone.tap('.title h1');
    await open('settings', 'Settings, Controls');
    for (const tab of ['Sound', 'Captions', 'About']) {
      await run((t) => document.querySelector(`[data-act=tab][data-value=${t}]`).click(), tab);
      await see(`Settings, ${tab}`);
    }
    await run(() => fa.game.back());
    await open('sliders', 'the Sandbox');
    await run(() => fa.game.back());

    await newRun(phone);
    for (const place of ['door', 'table', 'closet', 'bed']) await at(place, `the ${place} on day 1`);
    await goTo(phone, 'closet');
    await run(() => fa.game.openCloset());
    await settle();
    await see('the open closet');
    // Hands full, the things say other words: soil, then seeds, then the watering can.
    for (const [what, use] of [['soil', 'fillPot'], ['seeds', 'plantSeed'], ['can', 'putDown']]) {
      await run((what) => fa.game.pickUp(what), what);
      await settle();
      await see(`holding the ${what}`);
      await run((use) => fa.game[use](), use);
      await settle();
    }
    await goTo(phone, 'table');
    await open('note', 'the fridge note');
    await close();
    await run(() => fa.screens.phone.toPrice());
    await open('phone', 'the price page');
    await close();

    await play('text');
    await goTo(phone, 'table');
    await open('phone', 'a new order');
    await run(() => document.querySelector('.phone [data-act=back]').click());
    await see('the list of texts');
    await close();
    await play('accepted');
    await goTo(phone, 'table');
    await open('station', 'the scale');
    // Weigh the tray empty and ask for more: the toast that answers is a hint too.
    await run(() => { for (let i = 0; i < 40; i += 1) if (!fa.game.send('add handful').ok) break; });
    await settle();
    await phone.tap('.station .btn[data-act=add]');
    await phone.wait(150);
    await see('the scale with an empty tray');
    await run(() => { for (let i = 0; i < 80; i += 1) if (!fa.game.send('take handful').ok) break; });
    await close();

    await play('bag');
    await at('table', 'a bag on the table');
    await play('knock');
    await at('door', 'a knock');
    await run(() => fa.game.openDoor());
    await settle();
    await see('a caller');
    await run(() => fa.view.bags[0] && fa.game.pickUp(`bag:${fa.view.bags[0].number}`));
    await settle();
    await see('a caller, a bag in hand');
    await play('haggle');
    await at('door', 'haggling');
    await play('sale');
    await at('door', 'a sale');

    await play('ready');
    if (await run(() => fa.view.phase === 'summary')) { await run(() => fa.game.send('wake')); await settle(); }
    await at('closet', 'a ripe plant');
    await play('trim');
    await see('trimming');
    // Cut as the trim screen does it, which then shows the bud and leaves the harvest on the table.
    await run(() => { for (let i = 0; i < 12; i += 1) fa.take(fa.core.tick(250)); fa.game.send('trim 8 8'); fa.game.harvested(); });
    await settle();
    await see('the bud up close');
    await close();
    await at('table', 'the harvest on the table');

    await play('summary');
    await see("the day's end");
    await run(() => fa.game.quit());
    await settle();
    await run(() => fa.game.resume());
    await phone.until(() => fa.open === 'morning' || fa.view.phase === 'awake');
    await phone.wait(900);
    await see('the morning card');
    await run(() => fa.open === 'morning' && fa.game.getUp());
    await settle();
    await play('rent', { days: 16 });
    await see('rent day');
    await run(() => fa.game.send('wake'));
    await settle();
    // A week in, everybody has written.
    await goTo(phone, 'table');
    await open('phone', 'a text a week in');
    await run(() => document.querySelector('.phone [data-act=back]').click());
    await see('the texts a week in');
    await close();
    await goTo(phone, 'closet');
    await open('pause', 'the pause card');
    await open('book', 'the sticker book');
    await run(() => fa.game.back());
    await open('playtest', 'the playtest report');
    await run(() => { fa.game.back(); fa.game.back(); });

    await newRun(phone, { numbers: { Rent: 100000 } });
    // Somebody saved in the phone under another name is ordered from, so that the other screens
    // use their other name too.
    await run(() => {
      const two = fa.core.rules.contacts.filter((c) => c.contactName && c.contactName !== c.displayName).map((c) => c.row);
      for (let i = 0; i < 8000 && fa.view.phase !== 'evicted'; i += 1) {
        const order = fa.view.orders.find((o) => o.status === 'Texted' && two.includes(o.customer));
        if (order) { fa.game.send(`read ${order.customer}`); fa.game.send(`accept ${order.id}`); return; }
        if (fa.view.phase === 'summary') fa.game.send('wake'); else fa.take(fa.core.tick(250));
      }
    });
    await run(() => { fa.game.open('pause'); fa.game.back(); });
    await goTo(phone, 'table');
    await open('station', 'the scale with their order');
    await close();
    await neverPay(phone, 'evicted');
    await see('eviction');

    const contacts = await run(() => fa.core.rules.contacts.map((c) => [c.displayName, c.contactName]));
    const body = await run(() => parseFloat(getComputedStyle(document.body).fontSize));
    return { screens, options, contacts, body, errors: phone.errors };
  } catch (error) {
    throw new Error(`The ${which} tour stopped after "${screens.at(-1)?.name}": ${error.message}`);
  } finally {
    await phone.close();
  }
}

// One tour of each kind for each lab, shared by the lines.
const taken = new WeakMap();
function tours(lab, ...which) {
  if (!taken.has(lab)) taken.set(lab, {});
  const kept = taken.get(lab);
  return Promise.all(which.map((w) => (kept[w] ??= tour(lab, w))));
}
const all = (lab) => tours(lab, 'normal', 'small', 'large');
const WHERE = ['', ' (320 wide)', ' (largest text)'];
// Every item of one kind from every screen of the tours, with where it was.
const every = (runs, kind) => runs.flatMap((t, i) => t.screens.flatMap((s) => s[kind].map((one) => ({ ...one, screen: s.name, config: WHERE[i] ?? '' }))));
const first = (list, by) => { const kept = new Map(); for (const one of list) if (!kept.has(by(one))) kept.set(by(one), one); return [...kept.values()]; };
const count = (n, one, many = `${one}s`) => `${n} ${n === 1 ? one : many}`;
const some = (list, n = 3) => list.slice(0, n).join(', ') + (list.length > n ? ' and more' : '');
const short = (t, n = 18) => `"${t.length > n ? `${t.slice(0, n)}...` : t}"`;
// The page's "Today" cell: under 260 characters, no bars or line breaks.
const fit = (said) => { const s = said.replace(/[|\n]/g, ' ').replace(/…/g, '...'); return s.length < 260 ? s : `${s.slice(0, 255)}...`; };
const result = (pass, said) => ({ pass, said: fit(said) });

// ---- The lines

function smallText(runs, drawnOnly) {
  const small = every(runs, 'texts').filter((t) => t.size < LEAST_PX - 0.05 && (!drawnOnly || t.svg));
  return first(small.sort((a, b) => a.size - b.size), (t) => t.t.replace(/\d+/g, '#'));
}
const pictured = (runs) => runs.some((t) => t.screens.some((s) => s.pictures));
const PICTURES_SAID = "Words inside the rooms' rendered pictures can't be read by a machine, so a person has to look.";

function cutWords(runs) {
  const found = every(runs, 'texts').filter((t) => t.cut && !t.preview);
  // A name the code itself shortened: it ends in dots, and the whole name is known elsewhere.
  const texts = every(runs, 'texts').map((t) => t.t);
  for (const t of every(runs, 'texts')) {
    const start = t.t.match(/^(.{3,})(…|\.\.\.)$/)?.[1];
    if (start && !t.preview && texts.some((other) => other.startsWith(start) && other.length > start.length && !/(…|\.\.\.)$/.test(other))) found.push({ ...t, cut: 'shortened' });
  }
  return first(found, (t) => `${t.where}|${t.t.replace(/\d+/g, '#')}`);
}

function blocked(runs) {
  const cut = cutWords(runs).map((t) => `${short(t.t)} ${t.cut} at ${t.screen}${t.config}`);
  const below = first(every(runs, 'press').filter((p) => p.below), (p) => p.label).map((p) => `${p.label.slice(0, 20)} is below the edge at ${p.screen}${p.config}`);
  const covered = first(every(runs, 'covers'), (c) => `${c.by}|${c.what}`).sort((a, b) => b.button - a.button)
    .map((c) => `${c.by.slice(0, 26)} covers ${c.what.slice(0, 26)}${c.config}`);
  return { cut, below, covered };
}

export const measures = {
  A7: async ({ lab }) => {
    const runs = await all(lab);
    const small = smallText(runs, true);
    if (small.length) return result(false, `${small.length} words drawn on things are under ${LEAST_PX} px: ${some(small.map((t) => `${short(t.t)} ${t.size} px${t.config}`))}.`);
    if (pictured(runs)) return result(null, `No drawn word is under ${LEAST_PX} px. ${PICTURES_SAID}`);
    return result(true, `No word on a thing is under ${LEAST_PX} px on any screen of the tour, and no room uses a picture.`);
  },

  T3: async ({ lab }) => {
    const runs = await all(lab);
    const bad = every(runs, 'press').filter((p) => Math.min(p.w, p.h) < (p.main ? MAIN_PX : LEAST_TOUCH));
    // The goal strip's one button is one control, whatever it says.
    const named = bad.map((p) => ({ ...p, label: p.label.startsWith('Next:') ? "the goal strip's line" : p.label }));
    const list = first(named.sort((a, b) => Math.min(a.w, a.h) - Math.min(b.w, b.h)), (p) => p.label.replace(/\d+/g, '#'));
    if (list.length) return result(false, `${count(list.length, 'control')} too small (under ${LEAST_TOUCH} px, or ${MAIN_PX} for a main button): ${some(list.map((p) => `${short(p.label, 24)} ${p.w}x${p.h}`))}.`);
    return result(null, `Every control on the tour is ${LEAST_TOUCH} px or more, main buttons ${MAIN_PX}. A person still has to check that whatever looks like a button is one.`);
  },

  U1: async ({ lab, repo }) => {
    // The three names come from the style guide's table of fonts.
    const guide = readFileSync(join(repo, 'docs/look/visual-style.md'), 'utf8').split('## Fonts')[1].split('###')[0];
    const named = [...guide.matchAll(/^\| \*\*(.+?)\*\*/gm)].map((m) => m[1]);
    if (named.length !== 3) return result(null, `The style guide's table of fonts names ${named.length} fonts, not 3: check the measure.`);
    const phone = await lab.phone();
    let shipped;
    try {
      shipped = await phone.run(async (names) => {
        const clean = (s) => s.replace(/["']/g, '').trim();
        // A rule that only says local() would still be the phone's font.
        const rules = [...document.styleSheets].flatMap((s) => [...s.cssRules]).filter((r) => r instanceof CSSFontFaceRule && r.style.getPropertyValue('src').includes('url('));
        const out = [];
        for (const name of names) {
          const faces = [...document.fonts].filter((f) => clean(f.family) === name && rules.some((r) => clean(r.style.getPropertyValue('font-family')) === name));
          const loaded = await Promise.all(faces.map((f) => f.load().then(() => true, () => false)));
          if (loaded.some(Boolean)) out.push(name);
        }
        return out;
      }, named);
    } finally { await phone.close(); }
    const missing = named.filter((n) => !shipped.includes(n));
    if (missing.length) return result(false, `${shipped.length} of 3 fonts come with the game. Left to the phone: ${missing.join(', ')}.`);
    const [normal] = await tours(lab, 'normal');
    const other = first(every([normal], 'texts').filter((t) => !named.includes(t.family)), (t) => t.family);
    if (other.length) return result(false, `All 3 fonts ship, but some words still use the phone's own: ${some(other.map((t) => `${short(t.t)} in ${t.family}`))}.`);
    const unused = named.filter((n) => !every([normal], 'texts').some((t) => t.family === n));
    if (unused.length) return result(null, `All 3 fonts ship, but no word on the tour is written in ${unused.join(' or ')}. A person has to say whether that is wanted.`);
    return result(true, `All 3 fonts (${named.join(', ')}) come with the game and load, and every word on the tour uses one of them.`);
  },

  U2: async ({ lab }) => {
    const [normal] = await tours(lab, 'normal');
    const texts = every([normal], 'texts');
    const sizes = (svg) => new Set(texts.filter((t) => t.svg === svg).map((t) => Math.round(t.size)));
    const cards = sizes(false), drawn = sizes(true);
    const corners = new Set(normal.screens.flatMap((s) => s.corners));
    const kinds = new Set(normal.screens.flatMap((s) => s.kinds));
    const total = new Set([...cards, ...drawn]).size;
    const said = `${count(cards.size, 'text size')} on cards and panels, ${drawn.size} in drawings, ${count(corners.size, 'corner rounding')} and ${count(kinds.size, 'look')} of button, where about ${SIZES}, ${ROUNDINGS} and ${BUTTONS} are wanted.`;
    if (cards.size > SIZES + ABOUT || corners.size > ROUNDINGS + ABOUT) return result(false, said);
    if (total <= SIZES && corners.size <= ROUNDINGS && kinds.size <= BUTTONS) return result(true, said);
    return result(null, `${said} A person has to judge "about" and what counts as a kind.`);
  },

  U3: async ({ lab }) => {
    const runs = await all(lab);
    const [normal, , large] = runs;
    const small = smallText(runs, false);
    // The same words on the same screen, at Normal and at the largest Text size. Arrows and plus
    // signs aren't words, and captions and toasts come and go.
    const same = [];
    const id = (t) => `${t.where}|${t.t.replace(/\d+/g, '#')}`;
    for (const s of normal.screens) {
      const big = large.screens.find((one) => one.name === s.name);
      const most = (texts, t) => Math.max(0, ...texts.filter((u) => id(u) === id(t)).map((u) => u.size));
      for (const t of s.texts) {
        const [was, is] = [most(s.texts, t), most(big.texts, t)];
        if (is && !t.passing && /[\p{L}\p{N}]/u.test(t.t) && is < was * 1.05) same.push({ ...t, screen: s.name });
      }
    }
    const stuck = first(same.sort((a, b) => a.size - b.size), (t) => t.t.replace(/\d+/g, '#'));
    const body = normal.body;
    const faults = [];
    if (small.length) faults.push(`${count(small.length, 'text')} under ${LEAST_PX} px (${some(small.map((t) => `${short(t.t, 12)} ${t.size}`), 2)})`);
    if (body < BODY_PX[0] || body > BODY_PX[1]) faults.push(`body text is ${body} px`);
    if (stuck.length) faults.push(`Text size leaves ${stuck.length} no bigger (${some(stuck.map((t) => short(t.t, 12)), 2)})`);
    if (faults.length) return result(false, `${faults.join(', ')}.`);
    if (pictured(runs)) return result(null, `Body text is ${body} px, no text is under ${LEAST_PX} and Text size enlarges all of it. ${PICTURES_SAID}`);
    return result(true, `Body text is ${body} px, nothing is under ${LEAST_PX} px on either phone, and Text size enlarges every word.`);
  },

  U4: async ({ lab }) => {
    const runs = await all(lab);
    const read = every(runs, 'texts').filter((t) => t.contrast !== undefined);
    const need = (t) => (t.size >= LARGE_PX || (t.size >= LARGE_BOLD_PX && t.weight >= 700) ? CONTRAST_LARGE : CONTRAST);
    // Words on a button that is switched off are dim on purpose: they're named last.
    const faint = read.filter((t) => t.contrast < need(t)).sort((a, b) => a.off - b.off || a.contrast - b.contrast);
    const list = first(faint, (t) => t.t.replace(/\d+/g, '#'));
    if (list.length) return result(false, `${count(list.length, 'text')} too faint: ${some(list.map((t) => `${short(t.t)} ${t.contrast.toFixed(1)}${t.off ? ' (switched off)' : ''} at ${t.screen}`))}.`);
    const least = Math.min(...read.map((t) => t.contrast));
    if (pictured(runs)) return result(null, `${read.length} texts read, the faintest ${least.toFixed(1)} to 1, all enough. ${PICTURES_SAID}`);
    return result(true, `${read.length} texts read against what is behind them, the faintest ${least.toFixed(1)} to 1: all are readable enough.`);
  },

  U5: async ({ lab }) => {
    const runs = await all(lab);
    const { cut, below, covered } = blocked(runs);
    if (cut.length || below.length || covered.length) {
      const found = [cut.length && `${count(cut.length, 'text')} cut off`, below.length && `${count(below.length, 'main button')} below the edge`, covered.length && `${count(covered.length, 'thing')} covered`].filter(Boolean);
      const named = [below[0], cut[0], covered.find((c) => c.startsWith('a caption')), covered.find((c) => !c.startsWith('a caption'))].filter(Boolean);
      return result(false, `${found.join(', ')}: ${named.join('; ')}.`);
    }
    return result(true, `Nothing is cut off or covered on ${runs[0].screens.length} screens, at 390 wide, at 320 and with the largest text.`);
  },

  X1: async ({ lab }) => {
    const [normal, large] = await tours(lab, 'normal', 'large');
    const most = Math.max(...large.options);
    const { cut, below, covered } = blocked([large]);
    // Words that are there at Normal and gone at the largest size. The clock runs on between the
    // tours, and the playtest report is written anew each time, so neither counts.
    const plain = (t) => t.t.replace(/\d+/g, '#').replace(/\b[AP]M\b/g, 'M').toLowerCase();
    const lost = [];
    for (const s of normal.screens) {
      const big = large.screens.find((one) => one.name === s.name);
      const there = new Set(big.texts.map(plain));
      const joined = [...there].join(' ');
      for (const t of s.texts) {
        if (!t.passing && !t.late && t.where !== 'report' && !there.has(plain(t)) && !joined.includes(plain(t))) lost.push(`${short(t.t)} at ${s.name}`);
      }
    }
    // Doubled: by the game's own Text size, or else by the browser's font size.
    let doubles = most >= 200;
    if (!doubles) {
      const phone = await lab.phone({ open: false });
      try {
        await phone.send('Page.setFontSizes', { fontSizes: { standard: 32, fixed: 26 } });
        await phone.open();
        doubles = await phone.run((body) => parseFloat(getComputedStyle(document.body).fontSize) >= body, normal.body * DOUBLED);
      } finally { await phone.close(); }
    }
    const faults = [];
    if (!doubles) faults.push(`Text stops at ${most} percent, not 200`);
    const n = cut.length + below.length + covered.length + lost.length;
    if (n) faults.push(`at ${most} percent ${count(n, 'thing is', 'things are')} cut, covered or gone (${[below[0] ?? cut[0] ?? covered[0], lost[0] && `${lost[0]} is gone`].filter(Boolean).join('; ')})`);
    if (faults.length) return result(false, `${faults.join(', and ')}.`);
    if (pictured([large])) return result(null, `At ${most} percent nothing on the tour is lost or cut. ${PICTURES_SAID}`);
    return result(true, `Text goes up to ${most} percent, and there nothing on ${large.screens.length} screens is lost, cut off or covered.`);
  },

  R4: async ({ lab }) => {
    const runs = await all(lab);
    const cut = cutWords(runs);
    const texts = every(runs, 'texts').map((t) => t.t);
    const has = (name) => texts.some((t) => new RegExp(`(^|[^\\p{L}])${name.replace(/[.*+?^${}()|[\]\\]/g, '\\$&')}($|[^\\p{L}])`, 'u').test(t));
    const two = runs[0].contacts.filter(([a, b]) => b && a !== b && has(a) && has(b)).map(([a, b]) => `${a} is also "${b}"`);
    if (cut.length || two.length) {
      const found = [cut.length ? `${count(cut.length, 'text')} cut off (${short(cut[0].t)} at ${cut[0].screen}${cut[0].config})` : 'No word is cut off',
        two.length ? `but ${count(two.length, 'person has', 'people have')} two names: ${some(two)}` : ''];
      return result(false, `${found.filter(Boolean).join(', ')}.`.replace(', but', cut.length ? ', and' : ', but'));
    }
    return result(null, 'No word is cut off and nobody shows under two names on the tour. A person still has to check that each thing has one name.');
  },

  R5: async ({ lab }) => {
    const runs = await all(lab);
    const across = first(every(runs, 'hints').filter((h) => h.share >= OWN_SHARE).sort((a, b) => b.share - a.share), (h) => h.said);
    const onButtons = first(every(runs, 'covers').filter((c) => c.button && /^(the hint|a toast)/.test(c.by)), (c) => `${c.by}|${c.what}`);
    if (across.length || onButtons.length) {
      const named = [
        ...across.slice(0, 2).map((h) => `"${h.said}" hides ${Math.round(h.share * 100)}% of its ${h.thing.split('-')[0]}${h.config}`),
        ...first(onButtons, (c) => c.by).slice(0, 2).map((c) => `${c.by.slice(0, 30)} covers ${c.what.slice(0, 30)}${c.config}`),
      ];
      return result(false, `${count(across.length, 'hint lies across its own thing', 'hints lie across their own thing')} and ${count(onButtons.length, 'button is', 'buttons are')} covered: ${named.join(', ')}.`);
    }
    return result(true, `No hint covers its own thing or a button on ${runs[0].screens.length} screens, at 390 wide, at 320 and with the largest text.`);
  },
};
