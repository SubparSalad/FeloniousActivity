#!/usr/bin/env python3
"""Renders two of the phone game's four big moments: "night", the windowsill at the end of a day with the
cash jar and rain on the glass, and "sale", the first money going into the jar on the shelf by the door.

    ~/bl/bin/python Tools/browser-art/sill.py <out> draft [night|sale]    300 by 650, every tile: under 2 minutes each
    ~/bl/bin/python Tools/browser-art/sill.py <out> [night|sale]          finished, 720 by 1560, and the bake
    ~/bl/bin/python Tools/browser-art/sill.py <out> bake [draft]          only the bake: finished renders if there are any, else drafts

The bake writes moment-night*.webp, moment-sale*.webp and moments-room.js into Tools/prototype/web/pictures/.
Every light is in one render in its own color, so a change of light means a new render. What the window shows
(the wet street, its lamps, the rain on the pane) is painted here with numpy and hung behind the glass as a
picture that gives off its own light, so the jar bends it and the sill takes its color, without the noise."""

import json
import math
import random
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import bpy
import bmesh  # only there once bpy is
import numpy as np
from mathutils import Matrix, Vector, noise

import rig
import tone

WEB = Path(__file__).resolve().parents[1] / "prototype" / "web" / "pictures"
SIZE, DRAFT = (720, 1560), (300, 650)
SAMPLES = {False: 128, True: 56}
PLATE_BYTES, TILES_BYTES, MOMENT_BYTES = 58000, 50000, 110000

# The jar, SM_CashJar's size: 0.098 across and 0.156 high with its lid on. (radius, height), outside then inside.
JAR_OUT = [(0, .0030), (.030, .0022), (.0395, .0004), (.0455, .0022), (.0484, .0070), (.0490, .0150), (.0490, .0165), (.0490, .020), (.0490, .100), (.0490, .1090), (.0490, .1105),
           (.0484, .1170), (.0462, .1232), (.0436, .1276), (.0424, .1312), (.0424, .1456), (.0432, .1470), (.0422, .1486)]
JAR_IN = [(.0402, .1482), (.0396, .1460), (.0396, .1312), (.0414, .1262), (.0448, .1190), (.0460, .1105), (.0460, .1090), (.0460, .100), (.0460, .020), (.0460, .0165), (.0460, .0150),
          (.0436, .0100), (.0360, .0086), (0, .0092)]
INSIDE, FLOOR_IN = .0452, .0098
NOTE_LONG, NOTE_WIDE = .128, .056


class View:
    """A level camera: `wide` meters fill the picture `far` meters from it, where the jar stands (y = jar).
    It looks along +y from `eye` above the shelf (z = 0, front edge at y = 0); `horizon` is where that
    height falls in the picture, from the top, 0 to 1. Upright things stay upright."""

    def __init__(self, wide, far, jar, eye, edge, aperture):
        self.wide, self.far, self.jar, self.eye, self.aperture = wide, far, jar, eye, aperture
        self.high = wide * SIZE[1] / SIZE[0]
        self.horizon = edge - eye * far / (far - jar) / self.high   # so the shelf's front edge sits at `edge`

    def depth(self, y):
        return y - (self.jar - self.far)

    def x(self, fx, y):
        return (fx - .5) * self.wide * self.depth(y) / self.far

    def z(self, v, y):
        return self.eye + (self.horizon - v) * self.high * self.depth(y) / self.far

    def seen(self, point):
        p = Vector(point)
        k = self.far / self.depth(p.y) / self.wide
        return (.5 + p.x * k, self.horizon - (p.z - self.eye) * k * self.wide / self.high)

    def camera(self, size):
        scene = bpy.context.scene
        scene.render.resolution_x, scene.render.resolution_y = size
        cam = bpy.data.objects.new("Camera", bpy.data.cameras.new("Camera"))
        scene.collection.objects.link(cam)
        scene.camera = cam
        cam.location = (0, self.jar - self.far, self.eye)
        cam.rotation_euler = (math.radians(90), 0, 0)
        lens = cam.data
        lens.sensor_fit, lens.sensor_width, lens.clip_start = "HORIZONTAL", 36, .05
        lens.lens = 36 * self.far / self.wide
        lens.shift_y = (self.horizon - .5) * size[1] / size[0]
        lens.dof.use_dof = True
        lens.dof.focus_distance = self.far - .030        # the front of the jar, where the notes and the glass's glints are
        lens.dof.aperture_fstop = lens.lens / (self.aperture * 1000)
        return cam


#              wide  far  jar   eye   shelf edge  aperture
NIGHT = View(.52, 1.05, .072, .300, .430, .020)
SALE = View(.30, .80, .090, .300, .767, .017)
NIGHT_JAR_X = (.70 - .5) * NIGHT.wide
SALE_JAR_X = (.46 - .5) * SALE.wide
NIGHT_BOX = (.54, .236, .32, .224)     # x, y, wide, high of the jar's tile, 0 to 1
SALE_BOX = (.27, .455, .40, .315)


# ---- Small pieces of numpy

def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def convolve(picture, kernel):
    """A picture (high, wide, 3) spread by a kernel, through Fourier."""
    high, wide = picture.shape[:2]
    kh, kw = kernel.shape
    shape = (high + kh, wide + kw)
    padded = np.pad(picture, ((kh // 2, kh - kh // 2), (kw // 2, kw - kw // 2), (0, 0)), mode="edge")
    spread = np.fft.rfft2(kernel / kernel.sum(), padded.shape[:2])
    out = np.empty_like(picture)
    for c in range(picture.shape[2]):
        full = np.fft.irfft2(np.fft.rfft2(padded[..., c]) * spread, padded.shape[:2])
        out[..., c] = full[kh - 1:kh - 1 + high, kw - 1:kw - 1 + wide]
    return np.maximum(out, 0)


def lens_disc(radius, rng, rim=.35):
    """What a lens out of focus makes of one point: a disc, a little brighter at its edge, never quite even."""
    r = int(radius) + 3
    y, x = np.mgrid[-r:r + 1, -r:r + 1].astype(np.float32)
    d = np.hypot(x, y) / radius
    disc = (1 - smooth(1 - 5.0 / radius, 1 + 3.0 / radius, d)) * (.66 + rim * np.clip(d, 0, 1) ** 5 + .28 * np.exp(-(d / .42) ** 2))
    blot = value_noise(2 * r + 1, 2 * r + 1, max(3, radius / 2.6), rng) * .65 + value_noise(2 * r + 1, 2 * r + 1, max(2, radius / 7), rng) * .35
    return disc * (.45 + 1.1 * blot)


def gauss(sigma):
    r = int(3 * sigma) + 1
    x = np.arange(-r, r + 1, dtype=np.float32)
    g = np.exp(-x * x / (2 * sigma * sigma))
    return np.outer(g, g)


def value_noise(high, wide, cell, rng):
    """Soft clouds of 0 to 1, `cell` pixels across."""
    gh, gw = int(high / cell) + 3, int(wide / cell) + 3
    grid = rng.random((gh, gw)).astype(np.float32)
    y, x = np.arange(high) / cell, np.arange(wide) / cell
    y0, x0 = y.astype(int), x.astype(int)
    ty, tx = (y - y0)[:, None], (x - x0)[None, :]
    ty, tx = ty * ty * (3 - 2 * ty), tx * tx * (3 - 2 * tx)
    a = grid[y0][:, x0] * (1 - tx) + grid[y0][:, x0 + 1] * tx
    b = grid[y0 + 1][:, x0] * (1 - tx) + grid[y0 + 1][:, x0 + 1] * tx
    return (a * (1 - ty) + b * ty).astype(np.float32)


def sample(picture, x, y):
    high, wide = picture.shape[:2]
    x = np.clip(x, 0, wide - 1.001)
    y = np.clip(y, 0, high - 1.001)
    x0, y0 = x.astype(int), y.astype(int)
    tx, ty = (x - x0)[..., None], (y - y0)[..., None]
    a = picture[y0, x0] * (1 - tx) + picture[y0, x0 + 1] * tx
    b = picture[y0 + 1, x0] * (1 - tx) + picture[y0 + 1, x0 + 1] * tx
    return a * (1 - ty) + b * ty


# ---- What the window shows

PANE_Y = .186
TEX = (1000, 1040)                      # wide, high of the painted pane
TEX_X, TEX_V = (-.08, 1.08), (-.05, .46)  # what of the picture it covers


def tex(fx, v):
    return ((fx - TEX_X[0]) / (TEX_X[1] - TEX_X[0]) * TEX[0], (v - TEX_V[0]) / (TEX_V[1] - TEX_V[0]) * TEX[1])


def block(picture, fx0, v0, fx1, v1, color, soft=0.0):
    (x0, y0), (x1, y1) = tex(fx0, v0), tex(fx1, v1)
    x0, x1 = max(0, int(x0)), min(TEX[0], int(math.ceil(x1)))
    y0, y1 = max(0, int(y0)), min(TEX[1], int(math.ceil(y1)))
    if x1 > x0 and y1 > y0:
        picture[y0:y1, x0:x1] = picture[y0:y1, x0:x1] * soft + np.array(color, dtype=np.float32)


def street():
    """The wet street across the way, out of focus: and the same less out of focus, for the raindrops to show."""
    rng = np.random.default_rng(11)
    wide, high = TEX
    v = (np.arange(high) / high * (TEX_V[1] - TEX_V[0]) + TEX_V[0])[:, None, None]
    fx = (np.arange(wide) / wide * (TEX_X[1] - TEX_X[0]) + TEX_X[0])[None, :, None]
    sky = np.array((.0042, .0062, .0125)) + np.array((.016, .010, .006)) * smooth(-.02, .15, v) * (.35 + .65 * smooth(.3, .9, fx))
    base = np.broadcast_to(sky, (high, wide, 3)).astype(np.float32).copy()
    # The houses across the street, against the glow: (left, roof, right, how dark)
    for x0, roof, x1, tone_ in ((-.1, .015, .26, .55), (.26, .062, .47, .42), (.47, .112, .60, .62), (.60, .095, .78, .50), (.78, .032, 1.1, .46)):
        block(base, x0, roof, x1, .262, np.array((.0046, .0052, .0075)) * tone_ * 1.5)
        block(base, x0, roof, x1, roof + .004, (.004, .004, .005), 1.0)
    block(base, .30, .040, .325, .066, (.0030, .0034, .0048))       # a chimney
    block(base, .84, .006, .875, .036, (.0028, .0030, .0044))
    # Their windows: most are dark. (left, top, color)
    windows = [(.075, .105, (.020, .012, .005)), (.155, .196, (.010, .013, .022)), (.335, .150, (.030, .017, .006)), (.405, .205, (.011, .007, .004)),
               (.525, .150, (.085, .047, .014)), (.655, .128, (.055, .031, .010)), (.690, .128, (.045, .026, .009)), (.725, .185, (.022, .036, .062)),
               (.825, .075, (.110, .060, .018)), (.935, .075, (.028, .017, .008)), (.880, .130, (.070, .040, .014)), (.615, .212, (.030, .019, .008))]
    for x, y, color in windows:
        block(base, x, y, x + .022, y + .024, color)
        block(base, x, y, x + .022, y + .009, np.array(color) * .45)
        block(base, x + .0095, y, x + .0118, y + .024, (0, 0, 0), .25)
    # The road, wet: darker, with the house lights lying in it.
    road = smooth(.258, .275, v)
    base = (base * (1 - road) + np.array((.0030, .0036, .0055), dtype=np.float32) * road).astype(np.float32)
    block(base, -.1, .258, 1.1, .263, (.006, .007, .009), .6)

    amber, orange, red, white = np.array((1.0, .43, .075)), np.array((1.0, .31, .045)), np.array((1.0, .040, .025)), np.array((.62, .76, 1.0))
    #        where         size in pixels   strength  color
    lamps = [(.893, .150, 33, 1.10, amber), (.912, .158, 22, .45, orange), (.700, .206, 25, .72, amber), (.585, .228, 17, .55, amber), (.527, .237, 11, .50, orange),
             (.488, .240, 8, .30, amber), (.775, .292, 30, .30, orange), (.645, .318, 20, .30, amber), (.975, .255, 28, .34, amber), (.150, .250, 13, .045, white),
             (.470, .262, 10, .18, red), (.437, .266, 8, .11, red), (.562, .292, 15, .09, white), (.855, .340, 23, .12, amber), (.735, .262, 13, .16, red),
             (.752, .232, 9, .20, white), (.668, .244, 7, .24, orange), (.810, .190, 10, .22, amber)]
    # The wet road smears each lamp downward into broken dashes.
    wet = np.zeros_like(base)
    for x, y, size, strength, color in lamps[:4] + [lamps[6], (.865, .232, 0, .9, red)]:
        for i in range(46):
            t = i / 46
            yy = .262 + t * .135 + rng.random() * .003
            xx = x + (rng.random() - .5) * (.010 + .030 * t)
            long = (.006 + rng.random() * .022) * (1 - .4 * t)
            power = strength * .30 * (1 - t) ** 1.3 * (rng.random() ** 2 * 1.6 + .1)
            block(wet, xx - long / 2, yy, xx + long / 2, yy + .0022, color * power, 1.0)
    # Far lights strung along the foot of the houses.
    for i in range(70):
        x = .36 + rng.random() * .68
        y = .236 + rng.random() ** 2 * .028
        color = (amber, amber, orange, white, red)[int(rng.integers(5))]
        block(wet, x, y, x + .0045, y + .0025, color * rng.random() ** 2 * .75, 1.0)
    base = base + convolve(wet, lens_disc(7, rng))
    # Wires across the street, black against the glow.
    for start_, end_, sag, thick in ((.030, .085, .012, .0017), (.075, .118, .018, .0014), (.190, .140, .010, .0012)):
        for i in range(420):
            t = i / 420
            x = -.1 + 1.2 * t
            y = start_ + (end_ - start_) * t + sag * 4 * t * (1 - t)
            block(base, x, y, x + .0036, y + thick, (0, 0, 0), .30)
    base = convolve(base, lens_disc(8, rng, .1)).astype(np.float32)
    far, near = base.copy(), base.copy()

    # The one small red sign: a lit box on the house at the right, with no words to read.
    sign = np.zeros_like(base)
    block(sign, .842, .214, .916, .232, red * .055)
    for x, y0, y1, k in ((.848, .217, .229, .75), (.861, .216, .229, .45), (.874, .218, .229, .90), (.887, .216, .226, .55), (.900, .217, .229, .80)):
        block(sign, x, y0, x + .008, y1, red * k + .012, 0.0)
        block(sign, x + .002, y0 + .004, x + .006, y1 - .004, red * .05, 0.0)
    far += convolve(sign, lens_disc(9, rng, .2)) + convolve(sign, gauss(24)) * .45
    near += convolve(sign, lens_disc(4, rng))

    for x, y, size, strength, color in lamps:
        point = np.zeros_like(base)
        px, py = tex(x, y)
        px, py = int(px), int(py)
        disc = lens_disc(size, rng)
        r = disc.shape[0] // 2
        y0, x0 = max(0, py - r), max(0, px - r)
        y1, x1 = min(high, py + r + 1), min(wide, px + r + 1)
        cut = disc[y0 - (py - r):y1 - (py - r), x0 - (px - r):x1 - (px - r)]
        # Toward the picture's edge a lens cuts its discs to lemon shapes.
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        away = np.array((x - .5, (y - .22) * 2))
        eye = 1 - smooth(.95, 1.12, np.hypot(xx - px + away[0] * size * .8, yy - py + away[1] * size * .8) / size)
        point[y0:y1, x0:x1] = (cut * eye)[..., None] * color * strength * .62
        far += point
        glint = np.zeros_like(base)
        gy, gx = max(0, min(high - 3, py)), max(0, min(wide - 3, px))
        glint[gy - 2:gy + 3, gx - 2:gx + 3] = color * strength
        area = math.pi * size * size * strength
        far += convolve(glint, gauss(size * 1.6)) * (area / 25 / strength) * .22      # the mist round a lamp
        near += convolve(glint, gauss(max(2, size * .28))) * (area / 25 / strength) * .75
    return far.astype(np.float32), near.astype(np.float32)


def rain(far, near):
    """Drops on the outside of the glass: each a small lens that shows the street upside down, dark round its
    edge, bright where the light leaves it at the bottom. A few have run and left a trail."""
    rng = np.random.default_rng(5)
    wide, high = TEX
    pane = far.copy()
    # Old glass, wet and dirty: a breath of mist low down and in the corners.
    mist = smooth(.45, .85, value_noise(high, wide, 90, rng) * .7 + value_noise(high, wide, 23, rng) * .3)
    low = smooth(.20, .37, (np.arange(high) / high * (TEX_V[1] - TEX_V[0]) + TEX_V[0]))[:, None]
    fog = convolve(far, gauss(30))
    pane = pane + (fog * .5 + .0022 - pane * .35) * (mist * (.25 + .6 * low))[..., None]

    def drop(cx, cy, rx, ry, tilt=0.0, strength=1.0):
        r = int(max(rx, ry) * 1.6) + 3
        x0, x1, y0, y1 = max(0, int(cx) - r), min(wide, int(cx) + r), max(0, int(cy) - r), min(high, int(cy) + r)
        if x1 - x0 < 3 or y1 - y0 < 3:
            return
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        dx, dy = xx - cx, yy - cy
        dx = dx + tilt * dy
        angle = np.arctan2(dy, dx)
        a, b = rng.random(2) * math.tau
        wobble = 1 + .09 * np.sin(2 * angle + a) + .06 * np.sin(3 * angle + b)
        nx, ny = dx / rx / wobble, dy / ry / wobble
        ny = np.where(ny > 0, ny * .94, ny * 1.05)          # heavier at the bottom
        d = np.hypot(nx, ny)
        edge = 1.4 / max(rx, ry)
        cover = (1 - smooth(1 - edge, 1 + edge * .4, d)) * strength
        if cover.max() <= 0:
            return
        k = 6.5
        seen = sample(near, cx - dx * k, cy - dy * k * .9 - 6 * ry)
        inner = seen * 1.5 + sample(near, cx - dx * 2, cy - dy * 2) * .25 + np.array((.0015, .002, .0032))
        rim = smooth(.55, 1.0, d) * (.58 - .30 * ny / np.maximum(d, .2))
        color = inner * (1 - np.clip(rim, 0, .92))[..., None]
        low_crescent = np.exp(-((d - .70) / .17) ** 2) * smooth(.15, .85, ny)
        light = sample(fog, np.float32(cx), np.float32(cy - 8 * ry))
        color = color + low_crescent[..., None] * (light * 3.2 + seen * 1.2 + np.array((.030, .040, .060)))
        glint = np.exp(-(((nx + .30) / .20) ** 2 + ((ny + .46) / .15) ** 2))
        color = color + glint[..., None] * (light * 3.5 + np.array((.085, .11, .16)))
        # The thin dark line a drop draws round itself, and the little shade under it.
        ring = np.exp(-((d - 1.06) / .13) ** 2) * (.30 + .25 * np.clip(ny, 0, 1)) * strength
        part = pane[y0:y1, x0:x1]
        part *= (1 - ring)[..., None]
        part += (color - part) * cover[..., None]

    def spread():
        """More drops on the lit side, fewer where the words go."""
        while True:
            fx, v = rng.uniform(-.02, 1.02), rng.uniform(-.02, .40)
            keep = 1.0 if fx > .50 or v > .34 else .42
            if rng.random() < keep:
                return tex(fx, v)

    for _ in range(1500):
        x, y = spread()
        s = 1.1 + rng.random() ** 3 * 2.6
        drop(x, y, s, s * rng.uniform(.9, 1.15), strength=rng.uniform(.55, 1.0))
    for _ in range(230):
        x, y = spread()
        s = 3.6 + rng.random() ** 2 * 5.0
        drop(x, y, s * rng.uniform(.85, 1.05), s * rng.uniform(1.0, 1.3), tilt=rng.uniform(-.12, .12))
    for _ in range(30):
        x, y = spread()
        s = rng.uniform(8.0, 12.5)
        drop(x, y, s * .85, s * rng.uniform(1.05, 1.35), tilt=rng.uniform(-.15, .15))

    # The runs: where each starts and ends, in the picture. The water left behind shows as a narrow lens.
    for fx, v0, v1, size in ((.79, -.04, .192, 9.5), (.60, .045, .262, 8.0), (.945, .10, .318, 9.0), (.245, -.04, .150, 6.5), (.665, -.04, .085, 6.5), (.115, .17, .335, 7.0)):
        (x, y), (_, end) = tex(fx, v0), tex(fx, v1)
        yy = np.arange(int(max(0, y)), int(min(high - 1, end)))
        a, b = rng.random(2) * math.tau
        path = x + 5 * np.sin(yy / 47 + a) + 2.4 * np.sin(yy / 17 + b)
        for row, mid in zip(yy, path):
            half = 2.2 + .8 * math.sin(row / 29 + a)
            lo, hi = int(mid - half - 2), int(mid + half + 3)
            if lo < 0 or hi >= wide:
                continue
            u = (np.arange(lo, hi) - mid) / half
            cover = (1 - smooth(.8, 1.3, np.abs(u))) * .9 * smooth(y, y + 120, row)
            seen = near[row, np.clip((mid - u * half * 5).astype(int), 0, wide - 1)]
            streak = seen * (1.25 - .75 * np.clip(np.abs(u), 0, 1) ** 2)[:, None] + .0016 * (u < 0)[:, None]
            pane[row, lo:hi] += (streak - pane[row, lo:hi]) * cover[:, None]
        row = y + 40
        while row < end - 34:
            mid = x + 5 * math.sin(row / 47 + a) + 2.4 * math.sin(row / 17 + b)
            s = rng.uniform(1.6, 3.6)
            drop(mid + rng.uniform(-3, 3), row, s, s * 1.3)
            row += rng.uniform(14, 48)
        drop(x + 5 * math.sin(end / 47 + a) + 2.4 * math.sin(end / 17 + b), end, size * .9, size * 1.35)
    return np.maximum(pane, 0).astype(np.float32)


# ---- Paints

def mixed(name, color, rough=.5, metal=0.0):
    p = rig.Paint(name)
    p.set(Base_Color=color, Roughness=rough, Metallic=metal)
    return p


def clear_glass(name="JarGlass"):
    """Glass that lets light through to what is inside it (this renderer finds no bright patterns through glass)."""
    p = rig.Paint(name)
    smear = p.noise(38, 6, world=False, rough=.7)
    p.set(Base_Color=(.90, .96, .935), IOR=1.48, Transmission_Weight=1.0,
          Roughness=p.ramp(smear, [(.45, (.012,) * 3), (.75, (.11,) * 3)]))
    p.bump(p.noise(55, 2, world=False), .028, .002)
    through = p.node("ShaderNodeBsdfTransparent")
    through.inputs[0].default_value = (.90, .95, .93, 1)
    ray = p.node("ShaderNodeLightPath").outputs["Is Shadow Ray"]
    mix = p.node("ShaderNodeMixShader", {0: ray})
    p.tree.links.new(p.shader.outputs[0], mix.inputs[1])
    p.tree.links.new(through.outputs[0], mix.inputs[2])
    p.tree.links.new(mix.outputs[0], p.tree.nodes["Material Output"].inputs[0])
    return p.material


def cracked(name, color, gloss=.30, wood=(.055, .033, .018)):
    """Old paint on wood: crazed into small cracks, flaked off in places down to the wood, and dirty."""
    p = rig.Paint(name)
    pos = p.node("ShaderNodeNewGeometry").outputs["Position"]
    bent = p.node("ShaderNodeVectorMath", {0: pos, 1: p.node("ShaderNodeVectorMath", {0: p.node("ShaderNodeTexNoise", {"Vector": pos, "Scale": 60.0}).outputs[1], "Scale": .014}, operation="SCALE").outputs[0]}, operation="ADD").outputs[0]
    stretched = p.node("ShaderNodeMapping", {"Vector": bent, "Scale": (.34, 1.0, 1.0)}).outputs[0]
    craze = p.node("ShaderNodeTexVoronoi", {"Vector": stretched, "Scale": 95.0}, feature="DISTANCE_TO_EDGE").outputs["Distance"]
    where = p.ramp(p.noise(11, 3), [(.40, (0, 0, 0)), (.62, (1, 1, 1))])
    crack = p.blend(where, (1, 1, 1), p.ramp(craze, [(.010, (.12,) * 3), (.055, (1, 1, 1))]))
    flake = p.ramp(p.noise(27, 9, (.45, 1, 1), rough=.72), [(.615, (0, 0, 0)), (.630, (1, 1, 1))])
    dirt = p.ramp(p.noise(6, 7), [(.34, rig.tint(color, .48)), (.66, color)])
    grain = p.ramp(p.noise(140, 5, (.08, 1, 1)), [(.3, rig.tint(wood, .5)), (.7, rig.tint(wood, 1.5))])
    face = p.blend(flake, p.blend(1.0, dirt, crack, "MULTIPLY"), grain)
    specks = p.ramp(p.noise(420, 2), [(.68, (1, 1, 1)), (.76, (.35,) * 3)])
    p.set(Base_Color=p.blend(1.0, face, specks, "MULTIPLY"), Specular_IOR_Level=.5,
          Roughness=p.blend(flake, p.ramp(p.noise(14, 6), [(.35, (gloss * .65,) * 3), (.68, (gloss * 1.9,) * 3)]), (.85,) * 3))
    p.bump(p.blend(.5, p.blend(1.0, crack, p.blend(flake, (1, 1, 1), (.25,) * 3), "MULTIPLY"), p.noise(90, 4, (.2, 1, 1))), .55, .0016)
    return p.material


def note_picture(path):
    """A worn green-gray note of no real money: a ruled frame, two rosettes and an empty oval. No words, no numbers."""
    from PIL import Image, ImageDraw, ImageFilter
    w, h = 624, 272
    im = Image.new("RGB", (w, h), (194, 193, 179))
    d = ImageDraw.Draw(im)
    ink = (64, 76, 66)
    d.rectangle((24, 24, w - 25, h - 25), fill=(144, 151, 132), outline=ink, width=14)
    d.rectangle((48, 48, w - 49, h - 49), outline=ink, width=4)

    def rosette(cx, cy, r, turns, width=1):
        for k in range(3):
            pts = []
            for i in range(721):
                t = math.radians(i / 2)
                rr = r * (1 - .16 * k) * (.82 + .18 * math.cos(turns * t + k))
                pts.append((cx + rr * math.cos(t), cy + rr * math.sin(t)))
            d.line(pts, fill=ink, width=width + (k == 0))

    rosette(118, h / 2, 62, 14, 2)
    rosette(w - 118, h / 2, 62, 11, 2)
    d.ellipse((w / 2 - 78, 52, w / 2 + 78, h - 52), fill=(112, 120, 102), outline=ink, width=6)
    rosette(w / 2, h / 2, 56, 7, 2)
    for y in range(48, h - 46, 9):
        d.line([(x, y + 3 * math.sin(x / 9 + y)) for x in range(196, 236)], fill=ink, width=2)
        d.line([(x, y + 3 * math.sin(x / 9 + y)) for x in range(w - 236, w - 196)], fill=ink, width=2)
    for cx in (60, w - 60):
        for cy in (58, h - 58):
            d.ellipse((cx - 16, cy - 16, cx + 16, cy + 16), fill=ink)
            d.ellipse((cx - 7, cy - 7, cx + 7, cy + 7), fill=(170, 171, 152))
    a = np.asarray(im.filter(ImageFilter.GaussianBlur(.7)), dtype=np.float32) / 255
    rng = np.random.default_rng(3)
    stain = value_noise(h, w, 70, rng)[..., None]
    a = a * (.80 + .34 * stain) + (value_noise(h, w, 3, rng)[..., None] - .5) * .08
    a *= (1 - .22 * np.exp(-((np.arange(w) - w / 2) / 5.0) ** 2))[None, :, None]          # the crease down its middle
    Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(path)


def note_paints(path):
    made = []
    image = bpy.data.images.load(str(path))
    for i, tint in enumerate(((1.0, 1.0, 1.0), (.74, .80, .70), (1.12, 1.08, .96), (.90, .98, .94))):
        p = rig.Paint(f"Note{i}")
        uv = p.node("ShaderNodeTexCoord").outputs["UV"]
        picture = p.node("ShaderNodeTexImage", {"Vector": uv}, image=image, extension="EXTEND").outputs[0]
        color = p.blend(1.0, picture, (tint[0] * .92, tint[1] * .94, tint[2] * .90), "MULTIPLY")
        p.set(Base_Color=color, Roughness=.55, Specular_IOR_Level=.4)
        p.bump(p.noise(260, 4, world=False), .35, .0012)
        made.append(p.material)
    return made


# ---- Shapes

def mesh(name, verts, faces, paint, uvs=None, smooth_by=40):
    data = bpy.data.meshes.new(name)
    data.from_pydata([tuple(v) for v in verts], [], faces)
    if uvs is not None:
        layer = data.uv_layers.new()
        for loop in data.loops:
            layer.data[loop.index].uv = uvs[loop.vertex_index]
    data.materials.append(paint)
    for face in data.polygons:
        face.use_smooth = True
    if smooth_by:
        data.set_sharp_from_angle(angle=math.radians(smooth_by))
    thing = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(thing)
    return thing


def lathe(name, profile, paint, at=(0, 0, 0), sides=128, ridge=None):
    """A profile of (radius, height) turned round. A radius of 0 closes it at the axis."""
    verts, rows = [], []
    for r, z in profile:
        if r == 0:
            rows.append([len(verts)])
            verts.append((0, 0, z))
            continue
        rows.append(list(range(len(verts), len(verts) + sides)))
        for i in range(sides):
            a = math.tau * i / sides
            rr = r + (ridge(a, r, z) if ridge else 0)
            verts.append((rr * math.cos(a), rr * math.sin(a), z))
    faces = []
    for low, up in zip(rows, rows[1:]):
        for i in range(sides):
            j = (i + 1) % sides
            if len(low) == 1:
                faces.append((low[0], up[j], up[i]))
            elif len(up) == 1:
                faces.append((low[i], low[j], up[0]))
            else:
                faces.append((low[i], low[j], up[j], up[i]))
    thing = mesh(name, verts, faces, paint)
    bm = bmesh.new()
    bm.from_mesh(thing.data)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(thing.data)
    bm.free()
    thing.location = at
    return thing


def tube(name, points, radius, paint, closed=False):
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.bevel_depth, curve.bevel_resolution, curve.use_fill_caps = radius, 4, True
    spline = curve.splines.new("POLY")
    spline.points.add(len(points) - 1)
    for p, co in zip(spline.points, points):
        p.co = (*co, 1)
    spline.use_cyclic_u = closed
    curve.materials.append(paint)
    thing = bpy.data.objects.new(name, curve)
    bpy.context.scene.collection.objects.link(thing)
    return thing


def jar(at, glass):
    """The cash jar: thick glass with a heavy foot, rounded shoulders and a threaded neck."""
    made = [lathe("Jar", JAR_OUT + JAR_IN, glass, at)]
    thread = []
    for i in range(170):
        t = i / 169
        a = t * math.tau * 2.25
        r = .0424 + .0001 * math.sin(math.pi * t)
        thread.append((at[0] + r * math.cos(a), at[1] + r * math.sin(a), at[2] + .1335 + .0090 * t))
    made.append(tube("Thread", thread, .00085, glass))
    return made


def tin():
    p = rig.Paint("Lid")
    rust = p.ramp(p.noise(75, 8, world=False, rough=.7), [(.56, (0, 0, 0)), (.66, (1, 1, 1))])
    scratches = p.noise(30, 9, (1, 1, 7), world=False)
    p.set(Base_Color=p.blend(rust, p.ramp(scratches, [(.35, (.20, .205, .21)), (.65, (.36, .365, .37))]), (.085, .045, .022)),
          Metallic=p.blend(rust, (1, 1, 1), (.3,) * 3), Roughness=p.ramp(scratches, [(.3, (.26,) * 3), (.7, (.50,) * 3)]))
    p.bump(p.noise(120, 4, world=False), .10, .001)
    return p.material


def lid(at, paint):
    """A screw lid, its foot at `at`: a rolled edge, a knurled side and a ring pressed into its top."""
    profile = [(0, .0190), (.0300, .0192), (.0325, .0199), (.0345, .0192), (.0430, .0198), (.0466, .0208), (.0484, .0196), (.0490, .0170),
               (.0490, .0150), (.0490, .0070), (.0490, .0045), (.0499, .0028), (.0499, .0010), (.0484, .0000), (.0466, .0012), (.0462, .0030), (.0462, .0176), (0, .0176)]
    def ridge(a, r, z):
        dent = -.0009 * max(0, noise.noise(Vector((3 * math.cos(a), 3 * math.sin(a), z * 30))) - .25)
        knurl = .00042 * (1 if math.sin(a * 64) > 0 else -1) if .004 < z < .016 and r > .048 else 0
        return knurl + dent
    return lathe("LidCap", profile, paint, at, 512, ridge)


def coin(name, at, turn, radius, paint):
    profile = [(0, .0012), (radius * .60, .0012), (radius * .64, .0017), (radius * .70, .0012), (radius * .84, .0012), (radius * .88, .0021),
               (radius * .97, .0021), (radius, .0015), (radius, .0005), (radius * .96, 0), (0, 0)]
    thing = lathe(name, profile, paint, at, 48, lambda a, r, z: 0)
    thing.rotation_euler = turn
    return thing


class Notes:
    """Makes notes: folded, crumpled and curled sheets that never leave the jar they are in."""

    def __init__(self, paints, seed):
        self.paints = paints
        self.rng = random.Random(seed)

    def sheet(self, long, wide, fold=0.0, fold_at=0.0, crumple=.0030, curl=0.0, twist=0.0):
        """Flat in x (long) and y (wide), its face up z, as points and their uvs."""
        nx, ny = 34, 14
        seed = Vector((self.rng.uniform(0, 50), self.rng.uniform(0, 50), self.rng.uniform(0, 50)))
        verts, uvs = [], []
        for j in range(ny + 1):
            for i in range(nx + 1):
                u, v = i / nx, j / ny
                x, y = (u - .5) * long, (v - .5) * wide
                z = (noise.noise(Vector((x * 34, y * 34, 0)) + seed) * 1.6 + noise.noise(Vector((x * 105, y * 105, 0)) + seed) * .45) * crumple
                # a ragged, soft edge
                x += noise.noise(Vector((y * 160, 1.7, 0)) + seed) * .0009 * (abs(u - .5) * 2) ** 6
                if fold and x > fold_at:
                    dx = x - fold_at
                    x, z = fold_at + dx * math.cos(fold) - z * math.sin(fold), dx * math.sin(fold) + z * math.cos(fold) + .0006
                if curl:
                    r = 1 / curl
                    x, z = math.sin(x / r) * (r - z), r - math.cos(x / r) * (r - z)
                if twist:
                    a = twist * x / long
                    y, z = y * math.cos(a) - z * math.sin(a), y * math.sin(a) + z * math.cos(a)
                verts.append(Vector((x, y, z)))
                uvs.append((u, v))
        faces = []
        for j in range(ny):
            for i in range(nx):
                a = j * (nx + 1) + i
                faces.append((a, a + 1, a + nx + 2, a + nx + 1))
        return verts, faces, uvs

    def put(self, verts, faces, uvs):
        thing = mesh("Note", verts, faces, self.rng.choice(self.paints), uvs, smooth_by=28)
        for name in ("MoneyKey", "MoneyWarm", "MoneyTop"):
            if name in bpy.data.collections:
                bpy.data.collections[name].objects.link(thing)
        return thing

    def hold(self, verts, at, top):
        """Pushes every point back inside the jar: notes lie against the glass, they never come through it."""
        for v in verts:
            r = math.hypot(v.x, v.y)
            most = INSIDE - self.rng.uniform(0, .0004) - .0009 * noise.noise(v * 90)
            if r > most:
                v.x, v.y = v.x * most / r, v.y * most / r
            floor = FLOOR_IN + abs(noise.noise(v * 140)) * .0016
            v.z = max(floor, min(top, v.z))
        return [v + Vector(at) for v in verts]

    def pile(self, at, high, loose=False):
        """Fills the jar at `at` with notes up to `high` above its inner floor."""
        rng = self.rng
        top = FLOOR_IN + high
        count = max(5, round(high / .0042))
        for n in range(count):
            z = FLOOR_IN + (n + .5) / count * high
            if rng.random() < (.75 if loose else .34):
                # one lying any way in the middle, folded once
                verts, faces, uvs = self.sheet(NOTE_LONG * rng.uniform(.62, .80), NOTE_WIDE * rng.uniform(.75, .95), fold=rng.uniform(1.8, 3.0),
                                               fold_at=rng.uniform(-.012, .012), crumple=rng.uniform(.0014, .0036), curl=rng.uniform(-17, 17), twist=rng.uniform(-.7, .7))
                turn = (Matrix.Rotation(rng.uniform(0, math.tau), 3, "Z") @ Matrix.Rotation(rng.uniform(-.55, .55), 3, "Y")
                        @ Matrix.Rotation(rng.uniform(.1, 1.25) * rng.choice((1, 1, -1)), 3, "X"))
                push = Vector((rng.uniform(-.014, .014), rng.uniform(-.014, .014), z + (rng.uniform(-.008, .002) if not loose else 0)))
                verts = [turn @ v + push for v in verts]
            else:
                # one standing round the glass, bent to it
                verts, faces, uvs = self.sheet(NOTE_LONG * rng.uniform(.52, .85), NOTE_WIDE * rng.uniform(.50, .72), crumple=rng.uniform(.0006, .0018),
                                               fold=rng.choice((0.0, rng.uniform(.25, .8))), fold_at=rng.uniform(-.02, .02))
                around = -math.pi / 2 + rng.uniform(-2.2, 2.2)
                tilt, deep = rng.uniform(-.75, .75), rng.uniform(.0006, .0075)
                made = []
                for v in verts:
                    u, w = v.x * math.cos(tilt) - v.y * math.sin(tilt), v.x * math.sin(tilt) + v.y * math.cos(tilt)
                    r = INSIDE - deep - v.z
                    a = around + u / INSIDE
                    made.append(Vector((r * math.cos(a), r * math.sin(a), z + w * .8)))
                verts = made
            self.put(self.hold(verts, at, top + rng.uniform(-.004, .007)), faces, uvs)


# ---- Sets

def lamp(name, where, toward, size, watts, color, spread=180.0, seen_in_glass=True):
    light = rig.area(name, where, toward, size, watts, color, spread)
    light.visible_camera = False
    light.visible_transmission = False
    light.visible_glossy = seen_in_glass
    return light


def for_money(name, where, toward, size, watts, color):
    """A small light that falls on notes and nothing else, so that they read through the glass."""
    light = lamp(name, where, toward, size, watts, color, 180, False)
    only = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(only)
    light.light_linking.receiver_collection = only
    return only


def backdrop(name, picture, corners, strength=1.0):
    """A picture that gives off its own light, hung between four corners (top left, top right, bottom right, bottom left)."""
    high, wide = picture.shape[:2]
    image = bpy.data.images.new(name, wide, high, alpha=True, float_buffer=True)
    rgba = np.ones((high, wide, 4), dtype=np.float32)
    rgba[..., :3] = picture[::-1]
    image.pixels.foreach_set(rgba.ravel())
    image.pack()
    p = rig.Paint(name)
    color = p.node("ShaderNodeTexImage", {"Vector": p.node("ShaderNodeTexCoord").outputs["UV"]}, image=image, extension="EXTEND").outputs[0]
    p.set(Base_Color=(0, 0, 0), Roughness=1.0, Specular_IOR_Level=0.0, Emission_Color=color, Emission_Strength=strength)
    return mesh(name, corners, [(3, 2, 1, 0)], p.material, [(0, 1), (1, 1), (1, 0), (0, 0)], smooth_by=0)


def blanket(view, paint):
    """A rumpled blanket on the bed under the window: only its far folds reach into the picture."""
    nx, ny = 240, 130
    level = view.z(.905, .0)
    #        where     turned  long  wide  high
    rolls = [(-.20, -.02, .22, .16, .040, .060), (.04, -.07, -.38, .15, .030, .050), (.21, -.01, .30, .12, .036, .066),
             (.14, -.15, .62, .14, .028, .044), (-.10, -.17, -.20, .18, .034, .040), (-.27, -.13, -.75, .10, .024, .038)]
    verts, faces = [], []
    for j in range(ny + 1):
        y = .030 - .34 * j / ny
        for i in range(nx + 1):
            x = -.34 + .68 * i / nx
            warp = Vector((noise.noise(Vector((x * 9, y * 9, 1.0))), noise.noise(Vector((x * 9, y * 9, 4.0))), 0)) * .030
            high = 0.0
            for cx, cy, turn, long, wide, tall in rolls:
                dx, dy = x + warp.x - cx, y + warp.y - cy
                along = dx * math.cos(turn) + dy * math.sin(turn)
                across = -dx * math.sin(turn) + dy * math.cos(turn)
                high = max(high, tall * math.exp(-(along / long) ** 4) * max(0.0, 1 - (across / wide) ** 2) ** .8)
            crease = max(0.0, 1 - abs(noise.noise(Vector(((x + warp.x) * 17 - y * 6, y * 30 + x * 8, 7.0)))) * 3.2)
            z = level + high + .008 * crease ** 2 + .007 * noise.noise(Vector((x * 26, y * 26, 3.0)))
            verts.append(Vector((x, y, z)))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + nx + 1, a + nx + 2, a + 1))
    mesh("Blanket", verts, faces, paint, smooth_by=70)


def night_set(out):
    """The windowsill beside the bed. Returns the jar's things."""
    view = NIGHT
    far, near = street()
    pane = rain(far, near)
    y = PANE_Y
    corners = [(view.x(TEX_X[0], y), y, view.z(TEX_V[0], y)), (view.x(TEX_X[1], y), y, view.z(TEX_V[0], y)),
               (view.x(TEX_X[1], y), y, view.z(TEX_V[1], y)), (view.x(TEX_X[0], y), y, view.z(TEX_V[1], y))]
    backdrop("Pane", pane, corners, 1.0)

    frame = cracked("Frame", (.19, .185, .155), .38)
    sill = cracked("Sill", (.225, .215, .175), .095)
    top = view.z(-.06, y)
    # The window: its casing at the left, the sash's stiles and rails, and a thin glazing bar high up and at the right.
    rig.box("Casing", (view.x(-.12, .140), .140, -.01), (view.x(.052, .140), .20, top), frame, .004)
    rig.box("Bead", (view.x(.040, .150), .150, .0), (view.x(.062, .150), .20, top), frame, .005)
    rig.box("StileL", (view.x(.052, .168), .168, .030), (view.x(.112, .168), .20, top), frame, .003)
    rig.box("StileR", (view.x(.958, .168), .168, .030), (view.x(1.10, .168), .20, top), frame, .003)
    rig.box("Rail", (view.x(-.10, .165), .165, -.004), (view.x(1.10, .165), .20, view.z(.370, .165)), frame, .0035)
    rig.box("RailBead", (view.x(.108, .172), .172, view.z(.371, .165)), (view.x(.96, .172), .20, view.z(.364, .172)), frame, .0025)
    rig.box("BarUp", (view.x(.10, .174), .174, view.z(.044, .174)), (view.x(.97, .174), .20, view.z(.030, .174)), frame, .003)
    # The catch of the sash, iron, painted over long ago.
    iron = rig.metal("Catch", (.09, .085, .08), .42)
    cx, cz = view.x(.33, .160), view.z(.3790, .160)
    rig.box("Plate", (cx - .020, .1615, cz - .005), (cx + .020, .166, cz + .005), iron, .0015)
    lathe("Pin", [(0, 0), (.0062, 0), (.0062, .004), (.004, .006), (0, .0064)], iron, (cx, .1615, cz), 24).rotation_euler = (math.radians(90), 0, 0)
    tube("Lever", [(cx, .1555, cz), (cx + .016, .1545, cz + .001), (cx + .028, .155, cz + .004)], .0022, iron)
    for dx in (-.0155, .0155):
        lathe("Screw", [(0, 0), (.0024, 0), (.0016, .0012), (0, .0014)], iron, (cx + dx, .1615, cz), 16).rotation_euler = (math.radians(90), 0, 0)

    rig.box("Sill", (-.40, 0, -.030), (.40, .185, 0), sill, .0085)
    rig.box("Apron", (-.38, .020, -.072), (.38, .17, -.030), frame, .006)
    wall = rig.plaster("Wall", (.052, .052, .050), .55)
    rig.box("WallUnder", (-.6, .034, -1.1), (.6, .10, -.070), wall, 0)
    rig.box("WallLeft", (view.x(-.5, .12), .128, -.02), (view.x(-.04, .128), .20, top), wall, 0)
    wool = rig.Paint("Wool")
    weave = wool.noise(240, 3, world=False)
    check = wool.node("ShaderNodeSeparateXYZ", {"Vector": wool.node("ShaderNodeNewGeometry").outputs["Position"]})
    slant = wool.node("ShaderNodeMath", {0: check.outputs["Y"], 1: wool.node("ShaderNodeMath", {0: check.outputs["X"], 1: .22}, operation="MULTIPLY").outputs[0]}, operation="ADD").outputs[0]
    bands = wool.ramp(wool.node("ShaderNodeMath", {0: wool.node("ShaderNodeMath", {0: slant, 1: .090}, operation="DIVIDE").outputs[0]}, operation="FRACT").outputs[0],
                      [(0.0, (.050, .046, .052)), (.55, (.050, .046, .052)), (.57, (.100, .082, .070)), (.66, (.100, .082, .070)), (.68, (.050, .046, .052))])
    wool.set(Base_Color=wool.blend(1.0, bands, wool.ramp(wool.blend(.4, weave, wool.noise(30, 5, world=False)), [(.34, (.55,) * 3), (.66, (1.45,) * 3)]), "MULTIPLY"),
             Roughness=.95, Sheen_Weight=.4, Sheen_Roughness=.4)
    wool.bump(weave, .7, .004)
    blanket(view, wool.material)

    # Dead things that gather on a sill: a flake of paint or two and grit.
    rng = random.Random(9)
    grit = mixed("Grit", (.16, .14, .11), .8).material
    for _ in range(90):
        x, yy = rng.uniform(-.24, .25), rng.uniform(.006, .162)
        if math.hypot(x - NIGHT_JAR_X, yy - view.jar) < .058:
            continue
        s = rng.uniform(.0004, .0011) * (2.6 if rng.random() < .06 else 1)
        rig.box("Grit", (x - s, yy - s * .7, 0), (x + s, yy + s * .7, s * .5), grit, 0).rotation_euler = (0, 0, 0)

    glass = clear_glass()
    at = (NIGHT_JAR_X, view.jar, .0004)
    jar(at, glass)
    lid((at[0], at[1], .1360), tin())
    nickel = rig.metal("Nickel", (.46, .45, .42), .34)
    copper = rig.metal("Copper", (.50, .24, .12), .40)
    coin("CoinA", (at[0] - .012, at[1] - .018, FLOOR_IN + .0004), (math.radians(7), math.radians(-3), 0), .0130, nickel)
    coin("CoinB", (at[0] + .014, at[1] - .006, FLOOR_IN + .0016), (math.radians(19), math.radians(-11), 0), .0108, copper)

    # The light: the street's amber from the upper right, outside; the cold of the night from the left and above.
    heart = (at[0], at[1], .075)
    lamp("AmberRim", (at[0] + .150, .158, .205), heart, (.035, .075), .27, (1.0, .48, .12))
    lamp("AmberSide", (at[0] + .20, .070, .110), heart, (.018, .16), .085, (1.0, .50, .13))
    lamp("ColdRim", (at[0] - .17, .135, .175), heart, (.014, .15), .085, (.46, .62, 1.0))
    lamp("ColdTop", (at[0] - .06, -.04, .46), (at[0], at[1], .0), (.16, .12), .190, (.52, .66, 1.0))
    lamp("ColdFront", (-.34, -.42, .34), (at[0], .08, .05), .09, .22, (.55, .68, 1.0))
    lamp("WindowSpill", (-.05, .14, .33), (-.02, .0, -.01), (.40, .08), .10, (.50, .63, 1.0), 130, False)
    lamp("AmberSpill", (.20, .155, .24), (.06, .02, -.02), (.10, .05), .095, (1.0, .50, .15), 120, False)
    lamp("Floor", (-.33, -.08, -.28), (.02, -.09, -.55), .08, .13, (.45, .58, 1.0), 130, False)
    lamp("FloorWarm", (.34, -.05, -.36), (.05, -.08, -.55), .05, .030, (1.0, .55, .22), 130, False)
    for_money("MoneyKey", (at[0] - .17, -.17, .24), heart, .08, .085, (.80, .90, 1.0))
    for_money("MoneyWarm", (at[0] + .17, -.08, .13), heart, .05, .050, (1.0, .66, .34))
    rig.ambient(.0022, (.45, .55, .80))


def chain(a, b, sag, paint):
    """Links from a to b, hanging: each turned a quarter from the one before."""
    a, b = Vector(a), Vector(b)
    path = lambda t: a.lerp(b, t) + Vector((0, -math.sin(math.pi * t) * sag * .35, -math.sin(math.pi * t) * sag))
    length = sum((path((i + 1) / 60) - path(i / 60)).length for i in range(60))
    pitch, links = .0215, []
    count = max(3, round(length / pitch))
    for n in range(count):
        t = (n + .5) / count
        where, along = path(t), (path(min(1, t + .01)) - path(max(0, t - .01))).normalized()
        side = along.orthogonal().normalized()
        side.rotate(Matrix.Rotation(n % 2 * math.pi / 2 + .5, 3, along))
        points = []
        for k in range(20):
            u = math.tau * k / 20
            stretch = (.0078 if math.cos(u) > 0 else -.0078)
            points.append(tuple(where + along * (stretch + .0068 * math.cos(u)) + side * (.0074 * math.sin(u))))
        links.append(tube("Link", points, .0028, paint, True))
    return links


def sale_set():
    """The shelf by the front door, the door on its chain behind. Returns where the jar stands."""
    view = SALE
    door_y = .66
    x = lambda fx, y=door_y: view.x(fx, y)
    z = lambda v, y=door_y: view.z(v, y)
    left, right = x(.235), x(.405)           # the gap: the door's edge and the casing
    open_by = .072                           # how far its edge has swung toward us

    door_paint = cracked("Door", (.105, .098, .072), .34)
    case_paint = cracked("Casing", (.175, .165, .130), .36)
    brass = rig.metal("Brass", (.42, .30, .13), .34)
    steel = rig.metal("Steel", (.50, .50, .47), .28)

    # The door, its hinge out of the picture: panels, a deadbolt and a knob.
    hinge = (left - .86, door_y - .022, 0)
    swing = math.asin(open_by / .86)
    turn = Matrix.Translation(hinge) @ Matrix.Rotation(-swing, 4, "Z") @ Matrix.Translation((-hinge[0], -hinge[1], 0))
    before = set(bpy.data.objects)
    front = door_y - .044
    rig.box("Door", (left - .86, front, -1.15), (left, door_y, .9), door_paint, .003)
    for z0, z1 in ((-.62, -.06), (.135, .80)):
        x0, x1 = left - .34, left - .085
        for low, high_ in (((x0, z0), (x1, z0 + .016)), ((x0, z1 - .016), (x1, z1)), ((x0, z0), (x0 + .016, z1)), ((x1 - .016, z0), (x1, z1))):
            rig.box("Mould", (low[0], front - .011, low[1]), (high_[0], front, high_[1]), door_paint, .0055)
        rig.box("Panel", (x0 + .038, front - .006, z0 + .038), (x1 - .038, front, z1 - .038), door_paint, .005)
    for name, height, radius, deep in (("Bolt", .135, .026, .014), ("Knob", -.075, .014, .040)):
        part = lathe(name, [(0, 0), (radius * 1.15, 0), (radius * 1.10, .004), (radius * .55, .007), (radius * .50, deep * .6), (radius, deep * .8), (radius * .92, deep * 1.15), (0, deep * 1.25)],
                     brass, (left - .052, front, height), 40)
        part.rotation_euler = (math.radians(90), 0, 0)
    rig.box("LatchPlate", (left - .0006, front + .006, -.11), (left + .0008, door_y - .006, -.03), brass, .0004)
    rig.box("BoltTongue", (left, front + .014, -.078), (left + .012, door_y - .016, -.058), brass, .001)
    z_chain = z(.430)
    rig.box("ChainSlot", (left - .052, front - .007, z_chain - .010), (left - .004, front, z_chain + .010), steel, .0025)
    rig.box("SlotGroove", (left - .045, front - .0085, z_chain - .002), (left - .012, front - .006, z_chain + .002), mixed("Groove", (.01, .01, .01), .6).material, .0005)
    bpy.context.view_layer.update()
    for thing in [o for o in bpy.data.objects if o not in before]:
        thing.matrix_world = turn @ thing.matrix_world
    start = turn @ Vector((left - .022, front - .011, z_chain))

    # The casing right of the gap, its stop, the strike plate, and the wall on to the corner.
    case_front = door_y - .062
    rig.box("Casing", (right, case_front, -1.15), (right + .058, door_y, .9), case_paint, .004)
    rig.box("CasingRib", (right + .012, case_front - .008, -1.15), (right + .030, case_front, .9), case_paint, .007)
    rig.box("CasingEdge", (right + .046, case_front - .006, -1.15), (right + .058, case_front, .9), case_paint, .004)
    rig.box("Jamb", (right, door_y - .01, -1.15), (right + .02, door_y + .12, .9), case_paint, .002)
    rig.box("Strike", (right - .001, door_y - .008, -.10), (right + .0005, door_y + .040, -.035), brass, .0004)
    plate_x = right + .022
    rig.box("ChainPlate", (plate_x - .011, case_front - .012, z_chain - .024), (plate_x + .011, case_front - .007, z_chain + .024), steel, .002)
    for dz in (-.016, .016):
        lathe("Screw", [(0, 0), (.0036, 0), (.0024, .0018), (0, .002)], brass, (plate_x, case_front - .012, z_chain + dz), 16).rotation_euler = (math.radians(90), 0, 0)
    chain((start.x, start.y, start.z), (plate_x, case_front - .016, z_chain), .024, steel)

    wall = rig.plaster("Wall", (.085, .090, .072), .55)
    side = .172
    rig.box("WallDoor", (right + .058, door_y - .045, -1.15), (side + .02, door_y + .10, .9), wall, 0)
    rig.box("WallSide", (side, -1.2, -1.15), (side + .10, door_y, .9), wall, 0)
    rig.box("Over", (left - .9, door_y - .03, .56), (right + .06, door_y + .1, .9), wall, 0)

    # The hall beyond the gap: its far wall, painted two colors, under a tube that is about to go.
    far_y = door_y + .62
    rows = np.linspace(0, 1, 512)[:, None]                      # top to bottom
    cols = np.linspace(0, 1, 256)[None, :]
    z_top, z_bot = .50, -1.15
    height = z_top + (z_bot - z_top) * rows
    rng = np.random.default_rng(21)
    worn = .62 + .55 * value_noise(512, 256, 34, rng) * (.7 + .6 * value_noise(512, 256, 7, rng))
    glow = np.exp(-((height + .10) / .24) ** 2) * .9 + .12 * smooth(.45, .05, height)
    upper = smooth(-.085, -.075, height)
    tone_ = upper * .92 + (1 - upper) * .42
    rail = 1 - .75 * np.exp(-((height + .080) / .007) ** 2) + .45 * np.exp(-((height + .068) / .004) ** 2)
    hall = (glow * tone_ * rail * worn * (.72 + .5 * cols))[..., None] * np.array((.21, .44, .33))
    backdrop("Hall", hall.astype(np.float32), [(x(0, far_y), far_y, z_top), (x(.75, far_y), far_y, z_top), (x(.75, far_y), far_y, z_bot), (x(0, far_y), far_y, z_bot)], 1.0)
    rig.box("HallFloor", (-.9, door_y, -1.2), (.3, far_y, -1.15), rig.boards("HallBoards", (.08, .055, .035)), 0)

    # The shelf, two brackets and what keys and years have left on it.
    plank = rig.Paint("Plank")
    grain = plank.noise(70, 7, (.07, 1, 1))
    figure = plank.noise(16, 3, (.16, 1.4, 1))
    color = (.165, .086, .038)
    wood = plank.blend(.5, plank.ramp(grain, [(.34, rig.tint(color, .42)), (.52, color), (.68, rig.tint(color, 1.55))]),
                       plank.ramp(figure, [(.40, rig.tint(color, .55)), (.62, rig.tint(color, 1.35))]))
    rubbed = plank.ramp(plank.noise(22, 6, (.3, 1, 1)), [(.55, (0, 0, 0)), (.72, (1, 1, 1))])
    dust = plank.ramp(plank.noise(260, 3), [(.64, (0, 0, 0)), (.74, (.7, .7, .7))])
    wood = plank.blend(dust, plank.blend(rubbed, wood, rig.tint(color, 1.9)), (.24, .22, .18))
    plank.set(Base_Color=wood, Roughness=plank.ramp(plank.noise(13, 6), [(.36, (.22,) * 3), (.66, (.55,) * 3)]), Specular_IOR_Level=.45)
    plank.bump(plank.blend(.6, grain, plank.noise(33, 4)), .45, .0018)
    board = plank.material
    low = view.x(.155, .0)
    rig.box("Shelf", (low, 0, -.020), (side, .175, 0), board, .0032)
    iron = rig.metal("Iron", (.07, .066, .060), .48)
    bx = view.x(.73, .02)
    rig.box("BracketTop", (bx, .016, -.025), (bx + .012, .175, -.020), iron, .0012)
    tube("BracketArm", [(bx + .006, .030, -.022), (bx + .006, .060, -.040), (bx + .006, .120, -.070), (side, .165, -.098)], .0045, iron)
    lathe("Screw", [(0, 0), (.0035, 0), (.0022, .0018), (0, .002)], iron, (bx + .006, .022, -.0255), 16).rotation_euler = (math.radians(180), 0, 0)
    rng = random.Random(4)
    grit = mixed("Grit", (.20, .17, .12), .8).material
    for _ in range(70):
        gx, gy = rng.uniform(-.09, .12), rng.uniform(.006, .165)
        s = rng.uniform(.0003, .0008)
        rig.box("Grit", (gx - s, gy - s, 0), (gx + s, gy + s, s * .5), grit, 0)

    # A little light under the shelf that only its bracket catches, so that the shelf is seen to hang on something.
    hold = lamp("Under2", (bx - .10, -.12, -.04), (bx, .08, -.06), .05, .030, (1.0, .66, .42))
    only = bpy.data.collections.new("Bracket")
    bpy.context.scene.collection.children.link(only)
    for thing in bpy.data.objects:
        if thing.name.startswith("Bracket"):
            only.objects.link(thing)
    hold.light_linking.receiver_collection = only

    at = (SALE_JAR_X, view.jar, .0003)
    glass = clear_glass()
    jar(at, glass)
    cap = lid((view.x(.755, .056), .056, 0), tin())
    cap.rotation_euler = (0, 0, .4)

    # The light: the hall's cold green through the gap, and the closet lamp far off to the right, warm and weak.
    green = (.40, 1.0, .70)
    heart = (at[0], at[1], .06)
    lamp("HallTube", (x(.31, door_y + .20), door_y + .20, -.02), (.0, .05, .03), (.06, .34), 1.9, green, 140)
    lamp("HallRim", (x(.36, door_y - .02), door_y - .02, .02), heart, (.03, .22), .17, green, 180)
    lamp("GreenKiss", (at[0] - .17, at[1] + .08, .12), heart, (.012, .14), .045, green)
    lamp("Warm", (.150, -.20, .30), (.0, .10, .02), .05, .155, (1.0, .56, .25))
    lamp("WarmRim", (at[0] + .14, at[1] + .055, .14), heart, (.016, .13), .045, (1.0, .58, .27))
    lamp("Fill", (-.28, -.42, .30), (.0, .1, .05), .22, .060, (.62, .74, .86), 180, False)
    lamp("Under", (.0, .02, .34), (at[0], at[1], 0), .07, .050, (.95, .72, .50), 120, False)
    # What little of the two lamps reaches the door: enough to find its panels, its lock and the chain.
    lamp("DoorWarm", (.14, .16, .20), (x(.16), door_y, -.02), (.05, .20), .42, (1.0, .62, .36), 130)
    lamp("DoorGraze", (left + .03, door_y - .24, .10), (left - .16, door_y, -.10), (.03, .30), .10, green, 160)
    lamp("ChainGlint", (.05, door_y - .20, z_chain + .10), (x(.36), door_y - .06, z_chain - .02), .025, .018, (1.0, .70, .45), 90)
    for_money("MoneyKey", (at[0] + .12, -.14, .28), heart, .07, .15, (.93, .90, .80))
    for_money("MoneyWarm", (at[0] - .12, -.10, .20), heart, .05, .045, (.60, 1.0, .84))
    for_money("MoneyTop", (at[0] + .03, at[1] - .07, .40), heart, .10, .13, (.88, .95, .86))
    # A gleam that only the lid catches.
    gleam = lamp("LidGleam", (.13, .42, .24), (view.x(.755, .056), .056, .02), (.10, .05), .008, (.85, .80, .62), 90)
    only = bpy.data.collections.new("LidGleam")
    bpy.context.scene.collection.children.link(only)
    only.objects.link(cap)
    gleam.light_linking.receiver_collection = only
    rig.ambient(.0016, (.45, .65, .60))
    return at


# ---- Renders

def setup(view, size, draft):
    scene = rig.start(SAMPLES[draft])
    c = scene.cycles
    c.max_bounces, c.transmission_bounces, c.glossy_bounces, c.transparent_max_bounces, c.diffuse_bounces = 14, 14, 6, 24, 3
    c.sample_clamp_indirect = 3.0
    c.adaptive_threshold = .035 if draft else .022
    c.filter_width = 1.3
    view.camera(size)


def border(box, size, pad=10):
    """Renders only this part of the picture, a little past its edge."""
    scene = bpy.context.scene
    x, y, w, h = box
    px, py = pad / size[0], pad / size[1]
    r = scene.render
    r.use_border, r.use_crop_to_border = True, False
    r.border_min_x, r.border_max_x = max(0, x - px), min(1, x + w + px)
    r.border_min_y, r.border_max_y = max(0, 1 - (y + h) - py), min(1, 1 - y + py)


def notes_now():
    return [o for o in bpy.data.objects if o.name.startswith("Note")]


def clear_notes():
    for thing in notes_now():
        bpy.data.objects.remove(thing)


def render_night(out: Path, draft: bool):
    folder = out / "drafts" if draft else out
    folder.mkdir(parents=True, exist_ok=True)
    size = DRAFT if draft else SIZE
    setup(NIGHT, size, draft)
    note_picture(folder / "note.png")
    night_set(folder)
    rig.shoot(folder / "night-plate")
    paints = note_paints(folder / "note.png")
    border(NIGHT_BOX, size)
    at = (NIGHT_JAR_X, NIGHT.jar, .0004)
    for level, high in enumerate((.028, .056, .084, .112), 1):
        clear_notes()
        Notes(paints, 30).pile(at, high)        # the same seed, so what is in the jar stays and more lands on it
        rig.shoot(folder / f"night-jar{level}")
    view = NIGHT
    y = .178
    glass = [view.seen((view.x(.112, y), y, 0))[0], 0.0, view.seen((view.x(.958, y), y, 0))[0], .363]
    (folder / "night.json").write_text(json.dumps({"glass": glass}) + "\n")


# Where each falling note's middle is (above the jar) and how it is folded and turned (degrees about x, y, z).
FALLING = [
    (dict(long=.130, wide=.056, fold=2.6, fold_at=.012, crumple=.0026, curl=7), (62, -16, 12), 31),
    (dict(long=.102, wide=.054, fold=.95, fold_at=-.008, crumple=.0042, curl=-13, twist=.9), (38, 24, -20), 32),
    (dict(long=.102, wide=.052, fold=.35, crumple=.0030, curl=16, twist=2.2), (58, -38, 28), 33),
    (dict(long=.112, wide=.054, fold=1.5, fold_at=.012, crumple=.0062, curl=-18, twist=-1.0), (70, 14, -24), 34),
]
NOTE_TILE = .122        # meters each falling note's tile is wide and high
NOTE_AT = .235          # how high over the shelf they are lit


def render_sale(out: Path, draft: bool):
    folder = out / "drafts" if draft else out
    folder.mkdir(parents=True, exist_ok=True)
    size = DRAFT if draft else SIZE
    setup(SALE, size, draft)
    note_picture(folder / "note.png")
    at = sale_set()
    paints = note_paints(folder / "note.png")

    def one(shape, turn, seed, where, hold=False):
        made = Notes(paints, seed)
        verts, faces, uvs = made.sheet(**shape)
        spin = Matrix.Rotation(math.radians(turn[2]), 3, "Z") @ Matrix.Rotation(math.radians(turn[1]), 3, "Y") @ Matrix.Rotation(math.radians(turn[0]), 3, "X")
        verts = [spin @ v for v in verts]
        mid = sum(verts, Vector()) / len(verts)
        verts = [v - mid for v in verts]
        return made.put(made.hold([v + Vector(where) for v in verts], (at[0], at[1], at[2]), .06) if hold else [v + Vector((at[0], at[1], 0)) + Vector(where) for v in verts], faces, uvs)

    # The one lonely note, folded once, leaning against the glass at the bottom.
    one(dict(long=.100, wide=.054, fold=.75, fold_at=.006, crumple=.0032, curl=6), (30, -13, 14), 7, (-.004, .004, FLOOR_IN + .016), True)
    rig.shoot(folder / "sale-plate")

    border(SALE_BOX, size)
    clear_notes()
    Notes(paints, 12).pile(at, .068, loose=True)
    rig.shoot(folder / "sale-after")
    clear_notes()

    # The falling notes, each alone on a clear background. The set stays for its light.
    scene = bpy.context.scene
    for thing in bpy.data.objects:
        if thing.type in ("MESH", "CURVE"):
            thing.visible_camera = False
    fx, v = SALE.seen((at[0], at[1], NOTE_AT))
    w, h = NOTE_TILE / SALE.wide, NOTE_TILE / SALE.high
    box = (fx - w / 2, v - h / 2, w, h)
    border(box, size)
    for i, (shape, turn, seed) in enumerate(FALLING):
        thing = one(shape, turn, seed, (0, 0, NOTE_AT))
        rig.shoot(folder / f"sale-note{i}", clear=True)
        bpy.data.objects.remove(thing)

    mouth = [SALE.seen((at[0] + .0424 * math.cos(a), at[1] + .0424 * math.sin(a), .1482)) for a in np.linspace(0, math.tau, 90)]
    xs, ys = [p[0] for p in mouth], [p[1] for p in mouth]
    (folder / "sale.json").write_text(json.dumps({"mouth": [min(xs), min(ys), max(xs), max(ys)], "note": box}) + "\n")


# ---- The bake: light to what the page loads

def full(path: Path):
    """A render's light at the finished size, however big it was rendered."""
    from PIL import Image
    light = np.load(path)
    if light.shape[1] != SIZE[0]:
        light = np.stack([np.asarray(Image.fromarray(light[..., c], "F").resize(SIZE, Image.BICUBIC)) for c in range(light.shape[2])], axis=2)
    return np.maximum(light, 0)


def shrunk(light, by=4):
    high, wide = light.shape[0] // by * by, light.shape[1] // by * by
    return light[:high, :wide].reshape(high // by, by, wide // by, by, -1).mean(axis=(1, 3))


def grown(small, shape):
    from PIL import Image
    return np.stack([np.asarray(Image.fromarray(small[..., c].astype(np.float32), "F").resize((shape[1], shape[0]), Image.BICUBIC)) for c in range(small.shape[2])], axis=2)


def graded(light, name):
    """What a camera and its lens would add: a soft bloom round bright things, dim corners, and the dark the words need."""
    light = light[..., :3]
    bright = shrunk(np.maximum(light - .22, 0))
    bloom = grown(convolve(bright, gauss(5)) * .12 + convolve(bright, gauss(18)) * .08, light.shape)
    light = light + np.maximum(bloom, 0)
    high, wide = light.shape[:2]
    v = np.linspace(0, 1, high)[:, None, None]
    fx = np.linspace(0, 1, wide)[None, :, None]
    corners = 1 - .45 * smooth(.50, 1.05, np.hypot((fx - .5) * 1.25, (v - .5) * 1.15))
    if name == "night":
        words = 1 - .42 * (1 - smooth(.40, .62, fx)) * (1 - smooth(.33, .385, v))
        foot = 1 - .25 * smooth(.90, 1.0, v)
        light = light * corners * words * foot * 1.05
    else:
        top = .16 + .84 * smooth(.25, .50, v)
        foot = 1 - .55 * smooth(.82, 1.0, v)
        light = light * corners * top * foot * 1.0
    return light.astype(np.float32)


def shown(light):
    return tone.tone(light, 1.0)


def eight(picture):
    """To bytes, with a little grain so that the dark has no bands."""
    rng = np.random.default_rng(2)
    noise_ = rng.random(picture.shape[:2])[..., None] - rng.random(picture.shape[:2])[..., None]
    grain = noise_ * (.55 + .0 * picture[..., :1])
    out = picture * 255 + .5
    out[..., :3] += grain
    return np.clip(out, 0, 255).astype(np.uint8)


def save(picture, path: Path, most: int) -> int:
    """Saves as WebP at the best quality that stays under `most` bytes."""
    from PIL import Image
    image = Image.fromarray(picture, "RGBA" if picture.shape[2] == 4 else "RGB")
    for quality in range(92, 4, -2):
        image.save(path, "WEBP", quality=quality, method=6, alpha_quality=min(100, quality + 8))
        if path.stat().st_size <= most:
            break
    print(f"{path.name}: {image.size[0]}x{image.size[1]}, {path.stat().st_size} bytes at quality {quality}")
    return path.stat().st_size


def pixels(box):
    x, y, w, h = box
    x0, y0 = round(x * SIZE[0]), round(y * SIZE[1])
    return x0, y0, x0 + round(w * SIZE[0]), y0 + round(h * SIZE[1])


def percent(x0, y0, x1, y1):
    return {"x": round(x0 * 100, 3), "y": round(y0 * 100, 3), "w": round((x1 - x0) * 100, 3), "h": round((y1 - y0) * 100, 3)}


def boxed(box):
    x0, y0, x1, y1 = pixels(box)
    return percent(x0 / SIZE[0], y0 / SIZE[1], x1 / SIZE[0], y1 / SIZE[1])


def fading(high, wide, share=.08):
    """Cover that fades to nothing over the outer 8%."""
    ramp = lambda n: smooth(0, share * n, np.minimum(np.arange(n), n - 1 - np.arange(n)) + .0)
    return (ramp(high)[:, None] * ramp(wide)[None, :])[..., None]


def tile(plate_light, path, box, name):
    """The jar's part of another render, graded as if it stood in the plate, fading at its edges."""
    x0, y0, x1, y1 = pixels(box)
    light = plate_light.copy()
    if path is not None:
        light[y0:y1, x0:x1] = full(path)[y0:y1, x0:x1, :3]
    colors = eight(shown(graded(light, name)))[y0:y1, x0:x1]
    cover = (fading(y1 - y0, x1 - x0) * 255 + .5).astype(np.uint8)
    return np.concatenate([colors, cover], axis=2)


def folder_of(out: Path, name: str, draft: bool):
    """The finished renders of a picture if there are any, else its drafts."""
    if not draft and (out / f"{name}-plate.npy").exists() and (out / f"{name}.json").exists():
        return out
    drafts = out / "drafts"
    return drafts if (drafts / f"{name}-plate.npy").exists() and (drafts / f"{name}.json").exists() else None


def bake(out: Path, draft: bool = False, web: Path = WEB):
    web.mkdir(parents=True, exist_ok=True)
    listed = {}
    module = web / "moments-room.js"
    start = "export default "
    if module.exists():
        text = module.read_text()
        listed = json.loads(text[text.index(start) + len(start):text.rindex("}") + 1])

    folder = folder_of(out, "night", draft)
    if folder:
        print(f"night from {folder}")
        note = json.loads((folder / "night.json").read_text())
        light = full(folder / "night-plate.npy")[..., :3]
        plate = eight(shown(graded(light, "night")))
        used = save(plate, web / "moment-night.webp", PLATE_BYTES)
        tiles = [tile(light, None if level == 0 else folder / f"night-jar{level}.npy", NIGHT_BOX, "night") for level in range(5)]
        used += save(np.concatenate(tiles, axis=1), web / "moment-night-jar.webp", min(TILES_BYTES, MOMENT_BYTES - used - 500))
        x0, y0, x1, y1 = note["glass"]
        listed["night"] = {"plate": "moment-night.webp", "jar": {"file": "moment-night-jar.webp", "box": boxed(NIGHT_BOX), "tiles": 5}, "glass": percent(x0, y0, x1, y1)}
        assert used <= MOMENT_BYTES, used
        from PIL import Image
        Image.fromarray(plate).save(out / "night.png")

    folder = folder_of(out, "sale", draft)
    if folder:
        print(f"sale from {folder}")
        note = json.loads((folder / "sale.json").read_text())
        light = full(folder / "sale-plate.npy")[..., :3]
        plate = eight(shown(graded(light, "sale")))
        used = save(plate, web / "moment-sale.webp", PLATE_BYTES)
        used += save(tile(light, folder / "sale-after.npy", SALE_BOX, "sale"), web / "moment-sale-after.webp", 26000)
        x0, y0, x1, y1 = pixels(note["note"])
        falling = []
        for i in range(len(FALLING)):
            one = full(folder / f"sale-note{i}.npy")[y0:y1, x0:x1]
            cover = np.clip(one[..., 3:4], 0, 1)
            color = np.where(cover > 1e-3, one[..., :3] / np.maximum(cover, 1e-3), 0)
            # as bright as it would be on its way into the mouth, with no dimming from the top of the picture
            colors = shown(color * .80)
            rgba = eight(np.concatenate([colors, cover], axis=2))
            rgba[..., 3] = (cover[..., 0] * 255 + .5).astype(np.uint8)
            falling.append(rgba)
        for i, one in enumerate(falling):        # a note cut off by its tile would show as a straight edge
            edge = max(one[0, :, 3].max(), one[-1, :, 3].max(), one[:, 0, 3].max(), one[:, -1, 3].max())
            assert edge < 40, f"falling note {i} reaches the edge of its tile"
        used += save(np.concatenate(falling, axis=1), web / "moment-sale-notes.webp", min(22000, MOMENT_BYTES - used - 500))
        m = note["mouth"]
        listed["sale"] = {"plate": "moment-sale.webp", "after": {"file": "moment-sale-after.webp", "box": boxed(SALE_BOX)},
                          "notes": {"file": "moment-sale-notes.webp", "tiles": len(FALLING), "w": round((x1 - x0) / SIZE[0] * 100, 3)},
                          "mouth": percent(*m)}
        assert used <= MOMENT_BYTES, used
        from PIL import Image
        Image.fromarray(plate).save(out / "sale.png")

    module.write_text("// Made by Tools/browser-art/sill.py from its renders. Don't change it by hand: change the script and run it again.\n"
                      "// Boxes are in percent of the picture, from its left and top.\n"
                      f"{start}{json.dumps(listed)};\n")
    print(module)


if __name__ == "__main__":
    out = Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    words = sys.argv[2:]
    draft = "draft" in words
    which = [name for name in ("night", "sale") if name in words] or ["night", "sale"]
    rig.THREADS = next((int(word[8:]) for word in words if word.startswith("threads=")), rig.THREADS)
    if "bake" in words:
        bake(out, draft)
    else:
        for name in which:
            {"night": render_night, "sale": render_sale}[name](out, draft)
        if not draft:
            bake(out)
