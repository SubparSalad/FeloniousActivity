// The last tab of the settings: what this page keeps on the device, the button that deletes
// it, and the notices of the software the page is built with.

import { ONLINE } from './online.js';
import { countingPage } from './privacy.js';
import { escapeHtml } from './words.js';
import { ABOUT_THIS_GAME } from './notice.js';

// Asked for by the licenses. Where the words come from: docs/legal/credits.md, "The people's pictures" and "The browser version".
const NOTICE = [
  'The people at the door wear clothes from MakeHuman\'s asset packs (static.makehumancommunity.org/assets/assetpacks.html), recolored, dirtied, cut and posed for this game: hooded sweat jacket and men\'s trousers by Elvaerwyn, Oxford shoes, men\'s trousers 2, a knitted hat and women\'s biker boots by Mindfront, and classic jeans and medieval boots by punkduck, under the Creative Commons Attribution 4.0 license (creativecommons.org/licenses/by/4.0), and running shoes 01 by punkduck, under Attribution 3.0 (creativecommons.org/licenses/by/3.0).',
  'The letters are Inter, Copyright (c) 2016 The Inter Project Authors, JetBrains Mono, Copyright 2020 The JetBrains Mono Project Authors, and Caveat Brush, Copyright 2015 Google Inc. Each is used under the SIL Open Font License 1.1, which is beside them in this page\'s fonts folder.',
  'Built with Emscripten, Copyright (c) 2010-2014 Emscripten authors, with portions of Node.js, Copyright Joyent, Inc. and other Node contributors, and musl, Copyright © 2005-2020 Rich Felker, et al. All are used under this license:',
  'Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:',
  'The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.',
  'THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.',
];

const KEPT = [
  'Your run, with any name you gave a strain',
  'Your sticker book, with every name you gave a strain, also from earlier runs',
  'What you were in the middle of, such as a half-typed name',
  'That you have seen the picture for the first sale of your own bud',
  'What happened in your latest sittings, so they can be played back when the game is tested',
  'Your settings, and the numbers you set in the Sandbox',
  'For playing with friends: your runs there, up to three you chose not to go on with, the name you typed, and a key for each room you were let into',
  'When a regular last wrote because you were away, and how many days you have dropped in',
];

export function aboutPage(asking, switches = ONLINE) {
  const kept = [...KEPT, ...(switches.ageQuestion ? ["That you said you're an adult"] : [])];
  return `<div class="set-row"><p><strong>What this page keeps</strong></p>
      <ul class="kept">${kept.map((what) => `<li>${what}</li>`).join('')}</ul>
      <p class="dim small">It stays in this browser, on this device, unless you copy it out yourself.</p>
      ${asking ? `<div class="card ask"><p>Delete everything? Your run can't be brought back.</p>
        <div class="pair"><button class="btn" data-act="forget">Delete everything</button><button class="btn primary" data-act="keep">Keep it</button></div></div>`
    : '<button class="btn wide" data-act="ask">Delete everything</button>'}</div>
    ${countingPage(switches)}
    <div class="set-row about-game"><p><strong>About this game</strong></p>${ABOUT_THIS_GAME.map(([what, line]) => `<p class="dim small"><strong>${escapeHtml(what)}</strong> ${escapeHtml(line)}</p>`).join('')}</div>
    <div class="set-row credits" style="overflow-wrap: anywhere"><p><strong>Credits</strong></p>${NOTICE.map((text) => `<p class="dim small">${escapeHtml(text)}</p>`).join('')}</div>
    <div class="set-row"><button class="btn quiet wide" data-act="testers">For testers</button></div>`;
}
