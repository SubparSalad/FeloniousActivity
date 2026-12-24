// The plant in the closet, grown from rendered leaves and buds (Tools/browser-art/leaves.py).
//
// plant.js draws the plant as one flat drawing, new every time it changes. This one is built once
// and then moved: every leaf and bud is a thing of its own that stays for as long as the plant
// has it. When the simulation says the plant is taller, thirstier or yellower, each leaf is told
// where it now belongs and glides there, and in between it sways by itself. The phone does the
// gliding and swaying without running any of this code, so a resting plant costs nothing.
//
// plantshape.js says which parts a plant has and where each one sits; createLivePlant() here puts
// them on the stage.

import { own, plantParts, round } from './plantshape.js';
import { make, sprite } from './stage.js';

// Paints one leaf on a canvas of its own size: green as it was rendered, then as yellow, as burnt
// at the tips and as deep in the shade as the plant says. `fine` is the canvas's share of the
// picture's own size: small leaves get a small one.
export function paintLeaf(canvas, sheet, part, health, fine = 1) {
  const pen = canvas.getContext('2d');
  const wide = canvas.width;
  const high = canvas.height;
  const stamp = () => pen.drawImage(sheet.image, part.at[0], part.at[1], part.size[0], part.size[1], 0, 0, wide, high);
  pen.globalAlpha = 1;
  pen.globalCompositeOperation = 'copy';
  stamp();
  const { yellow = 0, burn = 0, shade = 0 } = health;
  if (yellow <= 0.01 && burn <= 0.01 && shade <= 0.01) return;
  if (yellow > 0.01) {
    // The color of a sick leaf over the light and dark of the healthy one, so it keeps its veins.
    // Then paler: somebody who can't tell red from green still sees a pale leaf among dark ones.
    pen.globalCompositeOperation = 'color';
    pen.globalAlpha = Math.min(1, yellow * 1.1);
    pen.fillStyle = '#c4ae3a';
    pen.fillRect(0, 0, wide, high);
    pen.globalCompositeOperation = 'soft-light';
    pen.globalAlpha = yellow * 0.7;
    pen.fillStyle = '#fff0a8';
    pen.fillRect(0, 0, wide, high);
  }
  if (burn > 0.01 && part.tips) {
    // Burn starts at the end of each finger and eats its way in.
    pen.globalCompositeOperation = 'source-over';
    pen.globalAlpha = 1;
    for (const [tipX, tipY, long] of part.tips) {
      const x = (tipX - part.stands[0]) * part.per * fine;
      const y = (tipY - part.stands[1]) * part.per * fine;
      const reach = Math.max(3 * fine, burn * 0.62 * long * part.per * fine);
      const scorch = pen.createRadialGradient(x, y, 0, x, y, reach);
      scorch.addColorStop(0, 'rgba(34,17,7,0.97)');
      scorch.addColorStop(0.55, 'rgba(92,52,16,0.92)');
      scorch.addColorStop(0.8, 'rgba(150,104,30,0.5)');
      scorch.addColorStop(1, 'rgba(150,104,30,0)');
      pen.fillStyle = scorch;
      pen.fillRect(x - reach, y - reach, reach * 2, reach * 2);
    }
  }
  if (shade > 0.01) {
    // Shade is cooler as well as darker: the lamp's warm light doesn't reach down here.
    pen.globalCompositeOperation = 'multiply';
    pen.globalAlpha = Math.min(1, shade);
    pen.fillStyle = '#39493f';
    pen.fillRect(0, 0, wide, high);
  }
  // Keep only what is leaf: the colors above were laid over the whole box.
  pen.globalCompositeOperation = 'destination-in';
  pen.globalAlpha = 1;
  stamp();
}

// A healthy leaf in full light is shown straight off the sheet. Any other (shaded, yellowing,
// burnt) is painted once, on a scrap of canvas, and kept as a still picture that every leaf with
// the same look shares. A canvas for each leaf would do the same job, and did at first: but a slow
// phone has to hand every canvas on the page to the screen again for each frame the page makes,
// and eighty of them cost it more than everything else in the closet together.
export function createLeafPictures(sheet) {
  const made = new Map();   // look -> { url, ready }
  const scrap = document.createElement('canvas');
  const lookOf = (p) => `${p.picture}/${p.fine}/${p.yellow}/${p.burn}/${p.shade}`;
  return {
    plain: (p) => !(p.yellow > 0.01 || p.burn > 0.01 || p.shade > 0.01),
    lookOf,

    // The picture for a leaf that looks like `p`: { url, ready }. `url` is empty until it is made;
    // `ready` is a promise of it.
    of(p) {
      const look = lookOf(p);
      let have = made.get(look);
      if (have) return have;
      const part = sheet.parts[p.picture];
      scrap.width = Math.max(1, Math.round(part.size[0] * p.fine));
      scrap.height = Math.max(1, Math.round(part.size[1] * p.fine));
      paintLeaf(scrap, sheet, part, p, p.fine);
      have = { url: '', ready: null };
      have.ready = new Promise((resolve) => {
        // The page is only told once the picture can be shown at once, so no leaf blinks as it changes.
        const keep = (url) => {
          const probe = new Image();
          probe.onload = probe.onerror = () => { have.url = url; resolve(url); };
          probe.src = url;
        };
        if (scrap.toBlob) scrap.toBlob((blob) => keep(blob ? URL.createObjectURL(blob) : scrap.toDataURL()), 'image/png');
        else keep(scrap.toDataURL());
      });
      made.set(look, have);
      return have;
    },

    // Resolves when every picture asked for so far can be shown.
    settled: () => Promise.all([...made.values()].map((have) => have.ready)),

    // Lets go of the pictures no leaf wears any more. `worn` is the set of looks still on the plant.
    sweep(worn) {
      for (const [look, have] of made) {
        if (worn.has(look) || !have.url) continue;
        made.delete(look);
        // A leaf that is fading out may still wear it for a moment.
        setTimeout(() => URL.revokeObjectURL(have.url), 2000);
      }
    },
  };
}

// Where each kind of part is told to be. A part that has just come out starts `tiny` and unfurls.
const place = {
  spray: (p, tiny) => `translate(${p.x}px,${p.y}px) scale(${tiny ? 0.02 : 1})`,
  stem: (p) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${round(p.wide / 10, 1000)},${round(p.long / 100, 1000)})`,
  twig: (p, tiny) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${round(p.wide / 10, 1000)},${tiny ? 0.001 : round(p.long / 100, 1000)})`,
  leaf: (p) => `translate(${p.x}px,${p.y}px) scaleX(${p.flip}) rotate(${p.turn}deg)`,
  stalk: (p, tiny) => `scaleX(${tiny ? 0.01 : Math.max(0.01, p.stalk)})`,
  blade: (p, tiny) => `translateX(${tiny ? 0 : p.stalk}px) rotate(${p.drop}deg) scale(${tiny ? 0.02 : p.scale},${tiny ? 0.02 : round(p.scale * p.squeeze, 1000)})`,
  bud: (p, tiny) => `translate(${p.x}px,${p.y}px) rotate(${p.turn}deg) scale(${tiny ? 0.02 : p.scale})`,
  male: (p, tiny) => `translate(${p.x}px,${p.y}px) scale(${tiny ? 0.02 : 1})`,
};

// Puts a plant on the stage. `sheet` is the plant's pictures, loaded (stage.js). Returns
// { node, show(look, how), react(kind), topY }: call show() whenever the plant's look changes.
// `detail` is 'full', or 'light' for a phone that is short of breath: the leaves along the
// branches are left out, which is two thirds of everything there is to move.
export function createLivePlant(sheet, detail = 'full') {
  const node = make('div', 'plant');
  // The plant leans as a whole (the outer box) and bobs at a good moment (the inner one): see stage.css.
  const body = make('div', 'plant-body', node);
  const behind = make('div', 'plant-layer', body);
  const stalk = make('div', 'plant-layer', body);
  const front = make('div', 'plant-layer', body);
  const crown = make('div', 'plant-layer', body);
  body.addEventListener('animationend', (event) => { if (event.target === body) body.classList.remove('perk', 'cheer'); });
  const shown = new Map(); // id -> { kind, box, ... } for every part on the stage
  const pictures = createLeafPictures(sheet);
  let last = '';
  let parts = plantParts({ stage: 'Seed' });

  const sway = (box, every, from, far) => {
    const swing = make('div', `sway sway-${far}`, box);
    swing.style.animationDuration = `${every}s`;
    swing.style.animationDelay = `-${from}s`;
    return swing;
  };
  const inside = (p) => (p.in && shown.get(`${p.in}spray`) ? shown.get(`${p.in}spray`).swing : null);

  const add = {
    spray: (p) => {
      const box = make('div', 'spray', p.behind ? behind : front);
      return { box, swing: sway(box, p.every, p.from, p.far), behind: p.behind };
    },
    stem: () => ({ box: make('div', 'stem', stalk) }),
    twig: (p) => ({ box: make('div', 'stem twig', inside(p)) }),
    leaf: (p) => {
      const box = make('div', 'leaf', inside(p));
      const bare = make('div', 'stalk', box);
      const blade = make('div', 'blade', box);
      const face = sprite(sheet, p.picture, blade);
      return { box, bare, blade, face, offSheet: face.style.cssText, picture: p.picture, look: '' };
    },
    male: (p) => {
      const box = make('div', 'male-bunch', inside(p) || crown);
      for (let i = 0; i < 3; i += 1) make('span', '', box);
      return { box };
    },
    bud: (p) => {
      const box = make('div', 'plant-bud', inside(p) || crown);
      const within = p.in ? box : sway(box, 7, round(own(p.x + 3) * 6, 10), 1);
      const stages = {};
      // The main bud ripens before your eyes, one look fading into the next. The small ones just change.
      for (const ripeness of p.in ? [p.ripeness] : ['young', 'ripe', 'over']) stages[ripeness] = sprite(sheet, `bud-${p.shape}-${ripeness}`, within);
      return { box, stages, picture: p.in ? p.ripeness : '' };
    },
  };

  function put(have, p, tiny) {
    have.box.style.transform = place[p.kind](p, tiny);
    if (p.kind === 'leaf') {
      have.bare.style.transform = place.stalk(p, tiny);
      have.blade.style.transform = place.blade(p, tiny);
      const look = pictures.lookOf(p);
      if (look !== have.look) {
        have.look = look;
        const wear = (url) => {
          // By the time a picture is ready the leaf may look different again: then that one is on its way.
          if (have.look !== look || !url) return;
          have.face.style.backgroundImage = `url("${url}")`;
          have.face.style.backgroundSize = '100% 100%';
          have.face.style.backgroundPosition = '0 0';
        };
        if (pictures.plain(p)) have.face.style.cssText = have.offSheet;
        else { const made = pictures.of(p); if (made.url) wear(made.url); else made.ready.then(wear); }
      }
    } else if (p.kind === 'male') {
      have.box.classList.toggle('burst', Boolean(p.open));
        have.box.classList.toggle('white-hairs', Boolean(p.hairs));
    } else if (p.kind === 'bud') {
      for (const [ripeness, picture] of Object.entries(have.stages)) picture.style.opacity = ripeness === p.ripeness ? 1 : 0;
    }
  }

  return {
    node,
    get topY() { return parts.topY; },
    // Resolves when every leaf wears the picture it was told to: the moment to show a plant for the first time.
    settled: () => pictures.settled(),

    // how: 'now' (no gliding: a game was just loaded), 'grow' (a slow rise: a night's growth) or nothing.
    show(look, how = '') {
      const next = plantParts(look, detail);
      const key = JSON.stringify(next);
      if (key === last) return;
      last = key;
      parts = next;
      node.classList.toggle('dead', next.dead);
      node.classList.toggle('now', how === 'now');
      node.classList.toggle('slow', how === 'grow');
      // Sprays first: the leaves, twigs and buds after them are put inside.
      const wanted = new Map();
      for (const [kind, list] of [['spray', next.sprays], ['stem', next.stem], ['twig', next.twigs], ['leaf', next.leaves], ['bud', next.buds], ['male', next.males]]) {
        for (const p of list) wanted.set(p.id + kind, { ...p, kind });
      }

      // A part the plant no longer has fades and goes. One whose picture changed is made anew.
      for (const [id, have] of shown) {
        const p = wanted.get(id);
        const same = p && (p.kind !== 'leaf' || have.picture === p.picture) && (p.kind !== 'bud' || !p.in || have.picture === p.ripeness)
          && (p.kind !== 'spray' || have.behind === p.behind) && (!p.in || have.box.parentNode === inside(p));
        if (same) continue;
        shown.delete(id);
        if (how === 'now' || !p) have.box.remove();
        else { have.box.classList.add('going'); setTimeout(() => have.box.remove(), 500); }
      }

      const fresh = [];
      for (const [id, p] of wanted) {
        let have = shown.get(id);
        if (!have) {
          if (p.in && !shown.get(`${p.in}spray`)) continue;
          have = add[p.kind](p);
          have.kind = p.kind;
          shown.set(id, have);
          // A new part starts tiny where it will sit, and unfurls. (What is in a new spray comes out with it.)
          if (how !== 'now' && p.kind !== 'stem' && !(p.in && fresh.some(([, parent]) => parent.kind === 'spray' && parent.id === p.in))) {
            put(have, p, true);
            fresh.push([have, p]);
            continue;
          }
        }
        put(have, p, false);
      }
      if (fresh.length) {
        // Let the page take in the tiny start before it is told the real place, or nothing would move.
        void node.offsetWidth;
        for (const [have, p] of fresh) put(have, p, false);
      }
      if (how === 'now') { void node.offsetWidth; node.classList.remove('now'); }
      pictures.sweep(new Set(next.leaves.map(pictures.lookOf)));
    },

    // A moment of joy: the plant bobs. `kind` is 'perk' (it was watered) or 'cheer' (it reached a new stage).
    react(kind) {
      body.classList.remove('perk', 'cheer');
      void body.offsetWidth;
      body.classList.add(kind);
    },
  };
}
