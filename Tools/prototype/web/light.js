// The light mixer: turns a place that was rendered as light into the picture you see.
//
// A wall is rendered once for each lamp that can shine on it (Tools/browser-art/closet.py) and
// baked into a few small pictures (bake.py): the wall under even white light, and for each lamp a
// gray picture of how much brighter or darker it makes each spot. Here they are added up again,
// each lamp in the color and strength the hour gives it (roomlight.js). So when the grow lamp is
// pulled down its pool of light really moves down the wall, and evening really comes on.
//
// It draws only when a light changes, never every frame, so at rest it costs the battery nothing.
// The sum is the same one as bake.py's mix() and tone.py: change one and change the others.
// Tools/prototype/build/pictures.test.mjs holds the numbers they have to agree on.

// How many lights can shine on one wall at a time: the window, the bulb and the street, and two grow lamps,
// each fading between the pictures of two heights.
export const SLOTS = 7;

const VERTEX = `
attribute vec2 corner;
varying vec2 spot;
void main() {
  spot = vec2(corner.x, 1.0 - corner.y);
  gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);
}`;

const FRAGMENT = `
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
varying vec2 spot;
uniform sampler2D even;      // the wall under even white light
uniform sampler2D lamps;     // a gray picture for each lamp, side by side
uniform sampler2D dims;      // the dim part of some lamps again, far finer
uniform vec3 sky;            // the light that comes from everywhere
uniform vec3 tint[${SLOTS}];        // each lamp's color times its strength
uniform vec4 place[${SLOTS}];       // where its picture starts on "lamps" (xy) and on "dims" (zw, or -1: it has none)
uniform vec2 tile;           // the size of one picture on "lamps"
uniform vec2 dimTile;
uniform float evenScale;
uniform float split;
uniform float exposure;

void main() {
  vec3 wall = pow(texture2D(even, spot).rgb, vec3(2.2)) / evenScale;
  vec3 light = sky;
  for (int i = 0; i < ${SLOTS}; i++) {
    float share = texture2D(lamps, place[i].xy + spot * tile).r;
    share *= share;
    if (place[i].z >= 0.0) {
      float fine = texture2D(dims, place[i].zw + spot * dimTile).r;
      share = mix(fine * fine / split, share, smoothstep(0.6, 0.95, fine));
    }
    light += tint[i] * share;
  }
  // From light to what a screen shows. Bright light rolls off softly and goes white, not orange.
  vec3 x = wall * light * exposure;
  vec3 y = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
  float gray = dot(y, vec3(0.2126, 0.7152, 0.0722));
  y = mix(y, vec3(gray), smoothstep(0.55, 1.0, gray) * 0.6);
  // A grain of noise, so a smooth wall has no stripes where one shade of 256 meets the next.
  float grain = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
  gl_FragColor = vec4(pow(clamp(y, 0.0, 1.0), vec3(1.0 / 2.2)) + (grain - 0.5) / 255.0, 1.0);
}`;

// The same curve as the shader's and tone.py's, for one color: used where there is no WebGL, and by the test.
export function tone(light, exposure = 1) {
  const y = light.map((v) => {
    const x = Math.max(0, v * exposure);
    return (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
  });
  const gray = 0.2126 * y[0] + 0.7152 * y[1] + 0.0722 * y[2];
  const t = Math.max(0, Math.min(1, (gray - 0.55) / 0.45));
  const white = t * t * (3 - 2 * t) * 0.6;
  return y.map((v) => Math.max(0, Math.min(1, v * (1 - white) + gray * white)) ** (1 / 2.2));
}

// How strongly each of a row of lamps shines when the real one hangs between two of them: the lamp
// was rendered at a few heights, and the game fades from one to the next. Returns [[index, share], ...].
export function between(heights, at) {
  if (at <= heights[0]) return [[0, 1]];
  const last = heights.length - 1;
  if (at >= heights[last]) return [[last, 1]];
  const upper = heights.findIndex((h) => h >= at);
  const share = (at - heights[upper - 1]) / (heights[upper] - heights[upper - 1]);
  return share > 0.999 ? [[upper, 1]] : [[upper - 1, 1 - share], [upper, share]];
}

function load(url) {
  return new Promise((resolve, reject) => {
    const image = new Image();
    image.decoding = 'async';
    image.onload = () => resolve(image);
    image.onerror = () => reject(new Error(`The picture ${url} didn't load`));
    image.src = url;
  });
}

export function createMixer() {
  // What a stage puts on the screen: the lit picture itself, straight from the graphics chip. A
  // copy of it on a second canvas was measured to cost a slow phone a quarter of its time, in
  // every frame the page made, for a picture that wasn't even changing.
  const node = document.createElement('div');
  const canvas = document.createElement('canvas');
  const FILLS = 'position:absolute;left:0;top:0;width:100%;height:100%;';
  canvas.style.cssText = FILLS;
  node.appendChild(canvas);
  const most = [1, 1];       // the size of the largest wall
  const targets = new Map(); // name -> { entry, images: { even, lamps, dims }, textures }
  const redraws = new Set(); // what to call when the phone gave the pictures back after taking them away
  let gl = null;
  let program = null;
  let where = null;          // the shader's own names for its numbers
  let blank = null;
  let flat = null;           // where there is no WebGL: the wall in even light, with one color over it

  function start() {
    if (gl || flat) return;
    const wanted = { alpha: false, antialias: false, depth: false, stencil: false, powerPreference: 'low-power' };
    try { gl = canvas.getContext('webgl', wanted) || canvas.getContext('experimental-webgl', wanted); } catch { gl = null; }
    if (gl && !build()) gl = null;
    if (!gl) goFlat();
  }

  // No WebGL, or none that works: a plain canvas takes the first one's place on the stage.
  function goFlat() {
    gl = null;
    if (flat) return;
    flat = document.createElement('canvas');
    flat.style.cssText = FILLS;
    node.textContent = '';
    node.appendChild(flat);
  }

  function size(wide, high) {
    if (canvas.width !== wide) canvas.width = wide;
    if (canvas.height !== high) canvas.height = high;
  }

  function build() {
    const make = (kind, source) => {
      const shader = gl.createShader(kind);
      gl.shaderSource(shader, source);
      gl.compileShader(shader);
      return gl.getShaderParameter(shader, gl.COMPILE_STATUS) ? shader : null;
    };
    const vertex = make(gl.VERTEX_SHADER, VERTEX);
    const fragment = make(gl.FRAGMENT_SHADER, FRAGMENT);
    if (!vertex || !fragment) return false;
    program = gl.createProgram();
    gl.attachShader(program, vertex);
    gl.attachShader(program, fragment);
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) return false;
    gl.useProgram(program);
    where = {};
    for (const name of ['even', 'lamps', 'dims', 'sky', 'tint', 'place', 'tile', 'dimTile', 'evenScale', 'split', 'exposure']) where[name] = gl.getUniformLocation(program, name);
    gl.uniform1i(where.even, 0);
    gl.uniform1i(where.lamps, 1);
    gl.uniform1i(where.dims, 2);
    const corners = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, corners);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW);
    const corner = gl.getAttribLocation(program, 'corner');
    gl.enableVertexAttribArray(corner);
    gl.vertexAttribPointer(corner, 2, gl.FLOAT, false, 0, 0);
    gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE);
    blank = texture(null);
    return true;
  }

  function texture(image, gray = true) {
    const made = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, made);
    const kind = gray ? gl.LUMINANCE : gl.RGB;
    if (image) gl.texImage2D(gl.TEXTURE_2D, 0, kind, kind, gl.UNSIGNED_BYTE, image);
    else gl.texImage2D(gl.TEXTURE_2D, 0, kind, 1, 1, 0, kind, gl.UNSIGNED_BYTE, new Uint8Array([0]));
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    return made;
  }

  function upload(target) {
    const { images } = target;
    target.textures = { even: texture(images.even, false), lamps: texture(images.lamps), dims: images.dims ? texture(images.dims) : blank };
  }

  // The phone can take a page's pictures away when it runs short (a call comes in, another app
  // opens). It says so, and says again when they can be made anew.
  canvas.addEventListener('webglcontextlost', (event) => { event.preventDefault(); program = null; });
  canvas.addEventListener('webglcontextrestored', () => {
    if (!build()) goFlat();
    else for (const target of targets.values()) upload(target);
    for (const redraw of redraws) redraw();
  });

  // Draws a wall into the bottom left corner of the canvas, `wide` by `high`. False when it can't just now.
  function paint(target, light, exposure, wide, high) {
    const { entry } = target;
    const on = Object.keys(entry.lights).filter((lamp) => light[lamp] && Math.max(...light[lamp]) > 0).slice(0, SLOTS);
    const sky = light.sky || [0, 0, 0];

    if (flat) {
      // The wall in even light, under one color for all the lamps together. Flat, but right enough to play.
      flat.width = wide;
      flat.height = high;
      const total = [0, 1, 2].map((c) => sky[c] + on.reduce((sum, lamp) => sum + light[lamp][c] * entry.lights[lamp][2] * 0.12, 0));
      const shade = tone(total.map((v) => v * 0.45 * exposure)).map((v) => Math.round(Math.min(1, v / 0.69) * 255));
      const pen = flat.getContext('2d');
      pen.drawImage(target.images.even, 0, 0, wide, high);
      pen.globalCompositeOperation = 'multiply';
      pen.fillStyle = `rgb(${shade.join(',')})`;
      pen.fillRect(0, 0, wide, high);
      return true;
    }
    // The phone has taken the pictures away for now: it says when they are back, and the stage draws again.
    if (!gl || !program || gl.isContextLost()) return false;

    const tints = new Float32Array(SLOTS * 3);
    const places = new Float32Array(SLOTS * 4).fill(-1);
    on.forEach((lamp, i) => {
      const [x, y, strongest] = entry.lights[lamp];
      tints.set(light[lamp].map((v) => v * strongest), i * 3);
      const fine = entry.dim && entry.dim[lamp];
      places.set([x / entry.sheet[0], y / entry.sheet[1], fine ? fine[0] / entry.dimSheet[0] : -1, fine ? fine[1] / entry.dimSheet[1] : -1], i * 4);
    });
    for (let i = on.length; i < SLOTS; i += 1) places.set([0, 0, -1, -1], i * 4);
    gl.viewport(0, 0, wide, high);
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, target.textures.even);
    gl.activeTexture(gl.TEXTURE1);
    gl.bindTexture(gl.TEXTURE_2D, target.textures.lamps);
    gl.activeTexture(gl.TEXTURE2);
    gl.bindTexture(gl.TEXTURE_2D, target.textures.dims);
    gl.uniform3fv(where.sky, sky);
    gl.uniform3fv(where.tint, tints);
    gl.uniform4fv(where.place, places);
    gl.uniform2f(where.tile, entry.tile[0] / entry.sheet[0], entry.tile[1] / entry.sheet[1]);
    if (entry.dimSheet) gl.uniform2f(where.dimTile, entry.dimTile[0] / entry.dimSheet[0], entry.dimTile[1] / entry.dimSheet[1]);
    gl.uniform1f(where.evenScale, entry.ka);
    gl.uniform1f(where.split, entry.split || 16);
    gl.uniform1f(where.exposure, exposure);
    gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
    return true;
  }

  return {
    node,
    onRestore(redraw) { redraws.add(redraw); },

    // Fetches a wall's pictures. `entry` is one target of a list bake.py wrote; `base` is where its files are.
    async add(name, entry, base) {
      start();
      const [even, lamps, dims] = await Promise.all([load(base + entry.a), load(base + entry.l), entry.d ? load(base + entry.d) : null]);
      const target = { entry, images: { even, lamps, dims }, textures: null };
      if (gl) {
        if (Math.max(...entry.sheet, ...entry.size) > gl.getParameter(gl.MAX_TEXTURE_SIZE)) goFlat(); else upload(target);
      }
      most[0] = Math.max(most[0], entry.size[0]);
      most[1] = Math.max(most[1], entry.size[1]);
      targets.set(name, target);
    },

    // Puts a wall on the screen in this light: the picture the mixer's `node` shows. `light` is
    // { sky: [r, g, b], <lamp>: [r, g, b], ... }. `fine` is the share of the picture's own sharpness
    // to draw at: 0.5 is a quarter of the work, and the screen stretches it back to size.
    show(name, light, exposure = 1, fine = 1) {
      const target = targets.get(name);
      if (!target) return false;
      const wide = Math.max(1, Math.round(target.entry.size[0] * fine));
      const high = Math.max(1, Math.round(target.entry.size[1] * fine));
      if (!flat) size(wide, high);
      return paint(target, light, exposure, wide, high);
    },

    // How long this phone takes to draw a wall, in milliseconds. Most phones draw with a graphics
    // chip and take a few; one that has to work the picture out dot by dot takes a hundred, and a
    // stage should then repaint less often and less sharp while its light is moving. The wall is
    // drawn twice (the first time a phone draws anything it is slow), and asked for one dot of the
    // second, which makes the phone finish the drawing before it answers.
    cost(name, light) {
      const target = targets.get(name);
      if (!target) return 0;
      if (flat || !gl || !program || gl.isContextLost()) return Infinity;
      const [width, height] = target.entry.size;
      const dot = new Uint8Array(4);
      size(most[0], most[1]);
      paint(target, light, 1, width, height);
      gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, dot);
      const began = performance.now();
      paint(target, light, 1, width, height);
      gl.readPixels(0, 0, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, dot);
      return performance.now() - began;
    },

    // Draws a wall to cut pictures out of, and says where it is: { canvas, x, y, width, height }.
    // It is only good until the next draw, and it is on the screen's own canvas: cut what you
    // need at once, and then show() the wall that belongs there, before the page shows a frame.
    draw(name, light, exposure = 1) {
      const target = targets.get(name);
      if (!target) return null;
      const [width, height] = target.entry.size;
      // The canvas only grows, and only if the wall doesn't fit: making it anew costs a slow phone time.
      if (!flat) size(Math.max(canvas.width, width), Math.max(canvas.height, height));
      if (!paint(target, light, exposure, width, height)) return null;
      // WebGL counts rows from the bottom: there the picture sits in the bottom left corner.
      return flat ? { canvas: flat, x: 0, y: 0, width, height } : { canvas, x: 0, y: canvas.height - height, width, height };
    },
  };
}
