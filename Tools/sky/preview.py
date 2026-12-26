#!/usr/bin/env python3
"""Draws pictures of the sky without Unreal, with the same maths as the shaders.

    nice -n 19 python3 Tools/sky/preview.py <folder to write the pictures in>

Run build.py first. These show what is in the sky and where; the game's own exposure and glow
decide the last bit of how it looks.
"""

import csv
import json
import math
import os
import pathlib
import re
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import build
import skylib

EXPOSURE = 9.0
TIME = 12.0


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def sample(tex, u, v, wrap_v=False):
    """Bilinear lookup, wrapping sideways."""
    h, w = tex.shape[:2]
    x, y = u * w - 0.5, v * h - 0.5
    x0, y0 = np.floor(x).astype(np.int64), np.floor(y).astype(np.int64)
    fx, fy = (x - x0)[..., None], (y - y0)[..., None]
    rows = (lambda i: i % h) if wrap_v else (lambda i: np.clip(i, 0, h - 1))
    a, b = tex[rows(y0), x0 % w], tex[rows(y0), (x0 + 1) % w]
    c, d = tex[rows(y0 + 1), x0 % w], tex[rows(y0 + 1), (x0 + 1) % w]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def srgb_to_linear(a):
    return np.where(a <= 0.04045, a / 12.92, ((a + 0.055) / 1.055) ** 2.4)


class Sky:
    def __init__(self):
        self.s = s = skylib.settings()
        self.m = skylib.world_matrix(s)
        art = build.ART
        self.milky = np.load(build.BUILT / "milkyway_preview.npy").astype(np.float32)
        self.clouds = np.asarray(Image.open(art / "T_Clouds.png"), np.float32) / 255
        small = lambda name: np.asarray(Image.open(art / name).convert("RGB").resize((512, 256), Image.LANCZOS), np.float32) / 255
        self.moon = srgb_to_linear(small("T_Moon_Color.png")).astype(np.float32)
        self.moon_n = small("T_Moon_Normal.png")
        self.moon_dir = skylib.altaz_vec(s["MoonAltitude"], s["MoonAzimuth"])
        self.sun_dir = skylib.altaz_vec(-12, s["DawnAzimuth"])
        with open(build.DATA / "DT_SkyStars.csv", newline="") as f:
            rows = list(csv.DictReader(f))
        nums = lambda t: [float(v) for v in re.findall(r"=(-?[\d.]+)", t)]
        q = np.array([nums(r["Direction"]) for r in rows])
        self.star_world = q @ self.m.T  # (north, east, up)
        self.star_mag = np.array([float(r["Magnitude"]) for r in rows])
        self.star_rgb = np.array([nums(r["Color"])[:3] for r in rows])
        self.phase = np.random.default_rng(3).random(len(rows))
        csv.field_size_limit(1 << 24)
        with open(build.DATA / "DT_SkyFigures.csv", newline="") as f:
            self.figures = {}
            for r in csv.DictReader(f):
                pts = np.array(nums(r["Segments"])).reshape(-1, 3) @ self.m.T
                self.figures[r["Name"]] = dict(name=r["DisplayName"], nick=r["Nickname"], joke=r["bJoke"] == "True", points=pts)

    def cloud(self, d):
        s = self.s
        p = d[..., :2] / (np.maximum(d[..., 2:3], 0) + 0.22) * 0.23
        wind = np.array([1.0, 0.37]) * s["CloudSpeed"] * TIME
        look = lambda q, ch: sample(self.clouds, q[..., 0], q[..., 1], wrap_v=True)[..., ch]
        n = look(p + wind, 0) * 0.62 + look(p * 2.3 - wind * 1.7, 1) * 0.28 + look(p * 6.1 + wind * 2.3, 2) * 0.10
        edge = 1 - s["CloudCover"]
        return smooth(edge - 0.10, edge + 0.22, n) * 0.85 * smooth(-0.02, 0.12, d[..., 2])

    def dome(self, d):
        """Colour of the sky (without stars) along world directions d (..., 3)."""
        s, tau = self.s, 2 * math.pi
        q = d @ self.m  # back into the celestial frame
        u = (0.5 - np.arctan2(-q[..., 1], q[..., 0]) / tau) % 1
        v = 0.5 - np.arcsin(np.clip(q[..., 2], -1, 1)) / math.pi
        h = d[..., 2]
        h3 = h[..., None]
        clear = (0.12 + 0.88 * smooth(-0.02, 0.40, h))[..., None]
        col = np.array([0.0050, 0.0075, 0.0160]) + (np.array([0.0006, 0.0011, 0.0036]) - [0.0050, 0.0075, 0.0160]) * np.clip(h3 * 1.6, 0, 1)
        warm = np.array([1.0, 0.72, 0.5]) + np.array([0.0, 0.28, 0.5]) * smooth(0.0, 0.45, h)[..., None]
        col = col + sample(self.milky, u, v) * 0.09 * s["MilkyWayBrightness"] * clear * warm
        low = np.exp(-np.maximum(h3, 0) * 8)
        col += np.array([0.070, 0.030, 0.010]) * s["CityGlow"] * low
        flat = d[..., :2] / np.maximum(np.linalg.norm(d[..., :2], axis=-1, keepdims=True), 1e-5)
        dawn = np.array([math.cos(math.radians(s["DawnAzimuth"])), math.sin(math.radians(s["DawnAzimuth"]))])
        td = np.clip(flat @ dawn, 0, 1)[..., None]
        col += (np.array([0.030, 0.050, 0.110]) * np.exp(-np.maximum(h3, 0) * 4.5)
                + np.array([0.16, 0.055, 0.018]) * np.exp(-np.maximum(h3, 0) * 16)) * s["DawnGlow"] * td ** 3

        md = self.moon_dir
        theta = np.arccos(np.clip(d @ md, -1, 1))
        R = math.radians(s["MoonDiameter"] * 0.5)
        right = np.cross([0, 0, 1], md)  # numbers are the same in Unreal's frame
        right /= np.linalg.norm(right)
        up = np.cross(md, right)
        sun = self.sun_dir - md * np.dot(self.sun_dir, md)
        side = np.array([np.dot(sun, right), np.dot(sun, up)])
        side /= np.linalg.norm(side)
        cp = 2 * s["MoonLit"] - 1
        L = np.array([*(side * math.sqrt(1 - cp * cp)), cp])
        disc = np.zeros_like(theta)
        inside = theta < R * 1.05
        if inside.any():
            di = d[inside]
            xy = np.stack([di @ right, di @ up], -1) / math.sin(R)
            r2 = (xy ** 2).sum(-1)
            cover = np.clip((1 - np.sqrt(r2)) * 40, 0, 1)
            n = np.concatenate([xy, np.sqrt(np.maximum(1 - r2, 0))[:, None]], -1)
            lon, lat = np.arctan2(n[:, 0], n[:, 2]), np.arcsin(np.clip(n[:, 1], -1, 1))
            mu_, mv = 0.5 + lon / tau, 0.5 - lat / math.pi
            albedo = sample(self.moon, mu_, mv)
            t = sample(self.moon_n, mu_, mv) * 2 - 1
            east = np.stack([np.cos(lon), 0 * lon, -np.sin(lon)], -1)
            north = np.stack([-np.sin(lat) * np.sin(lon), np.cos(lat), -np.sin(lat) * np.cos(lon)], -1)
            b = east * t[:, 0:1] + north * t[:, 1:2] + n * t[:, 2:3]
            b /= np.linalg.norm(b, axis=-1, keepdims=True)
            mu0 = np.clip(b @ L, 0, 1) * smooth(-0.06, 0.10, n @ L)
            lit = 2 * mu0 / (mu0 + np.maximum(n[:, 2], 0.06))
            moon = albedo * (lit[:, None] * 1.25 * s["MoonBrightness"] + np.array([0.020, 0.028, 0.045]))
            ck = cover[:, None]
            col[inside] = col[inside] * (1 - ck) + moon * (0.35 + 0.65 * clear[inside]) * ck
            disc[inside] = cover
        glow = s["MoonBrightness"] * (0.25 + 0.75 * s["MoonLit"])
        halo = 0.050 * np.exp(-np.maximum(theta - R, 0) / 0.020) + 0.010 * np.exp(-theta / 0.14)
        col += np.array([0.55, 0.66, 0.9]) * glow * (halo * (1 - disc))[..., None]

        cover = self.cloud(d)[..., None]
        near = np.clip(d @ md, 0, 1)[..., None] ** 24
        cloud = (np.array([0.0045, 0.0060, 0.0100]) + np.array([0.055, 0.024, 0.009]) * s["CityGlow"] * low
                 + np.array([0.11, 0.13, 0.18]) * glow * near * (1 - cover * 0.6))
        col = col * (1 - cover) + cloud * cover
        ground = smooth(-0.25, 0.0, h)[..., None]
        return col * ground + np.array([0.002, 0.002, 0.0025]) * (1 - ground)

    def stars(self, img, project, px_per_degree):
        """Adds every star to the linear image. project() gives pixel x, y and whether it's in view."""
        s = self.s
        d = self.star_world
        bright, radius = skylib.star_look(self.star_mag, s)
        h = d[:, 2]
        clear = smooth(-0.01, 0.30, h)
        shimmer = 1 + s["Twinkle"] * (1 - 0.6 * np.clip(h, 0, 1)) * np.sin(TIME * (2.2 + self.phase * 4) + self.phase * 61) * np.sin(TIME * 1.3 + self.phase * 17)
        hidden = (d @ self.moon_dir) > math.cos(math.radians(s["MoonDiameter"] * 0.52))
        warm = np.array([1.0, 0.62, 0.38]) + np.array([0.0, 0.38, 0.62]) * smooth(0.0, 0.35, h)[:, None]
        amp = bright * clear * shimmer * np.clip(1 - self.cloud(d) * 1.1, 0, 1) * ~hidden
        colour = self.star_rgb * warm * amp[:, None]
        x, y, visible = project(d)
        H, W = img.shape[:2]
        for i in np.nonzero(visible & (amp > 0.001))[0]:
            rad = max(radius[i] * px_per_degree, 0.8)
            n = int(math.ceil(rad))
            x0, y0 = int(x[i]) - n, int(y[i]) - n
            x1, y1 = x0 + 2 * n + 2, y0 + 2 * n + 2
            if x1 <= 0 or y1 <= 0 or x0 >= W or y0 >= H:
                continue
            xs, ys = np.arange(max(x0, 0), min(x1, W)), np.arange(max(y0, 0), min(y1, H))
            r = np.hypot(xs[None, :] + 0.5 - x[i], ys[:, None] + 0.5 - y[i]) / rad
            shape = np.exp(-r * r * 9) + 0.10 * np.exp(-r * 3.5) * np.clip(bright[i] - 0.6, 0, 1)
            shape *= np.clip((1 - r) * 4, 0, 1)
            img[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1] += shape[..., None] * colour[i]


def tonemap(lin):
    a = 1 - np.exp(-np.maximum(lin, 0) * EXPOSURE)
    a = np.where(a <= 0.0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - 0.055)
    noise = np.random.default_rng(1).random(a.shape) - 0.5  # no banding in the dark gradients
    return Image.fromarray(np.clip(a * 255 + noise, 0, 255).astype(np.uint8))


def bloom(img, strength=0.55):
    bright = img.point(lambda v: max(0, v - 140) * 2)
    glow = bright.filter(ImageFilter.GaussianBlur(img.width / 320))
    return Image.fromarray(np.clip(np.asarray(img, np.float32) + np.asarray(glow, np.float32) * strength, 0, 255).astype(np.uint8))


class Camera:
    """An ordinary lens: compass bearing, height above the horizon and width of view in degrees."""

    def __init__(self, az, alt, hfov, w, h):
        self.w, self.h = w, h
        self.f = skylib.altaz_vec(alt, az)
        self.r = skylib.altaz_vec(0, az + 90)
        self.u = np.cross(self.r, self.f)
        if self.u[2] < 0:
            self.u = -self.u
        self.focal = (w / 2) / math.tan(math.radians(hfov / 2))

    def rays(self):
        x = (np.arange(self.w) + 0.5 - self.w / 2) / self.focal
        y = (self.h / 2 - np.arange(self.h) - 0.5) / self.focal
        d = self.f + x[None, :, None] * self.r + y[:, None, None] * self.u
        return d / np.linalg.norm(d, axis=-1, keepdims=True)

    def project(self, d):
        z = d @ self.f
        safe = np.where(z > 0.1, z, 1)
        x = self.w / 2 + (d @ self.r) / safe * self.focal
        y = self.h / 2 - (d @ self.u) / safe * self.focal
        return x, y, (z > 0.1) & (x > -40) & (x < self.w + 40) & (y > -40) & (y < self.h + 40)

    def render(self, sky):
        d = self.rays()
        img = np.concatenate([sky.dome(d[i:i + 200]) for i in range(0, self.h, 200)])
        sky.stars(img, self.project, self.focal * math.pi / 180)
        return bloom(tonemap(img))


def font(size, bold=False):
    path = skylib.ROOT / "SourceArt/UI/Fonts"
    found = sorted(path.glob("Inter*Bold*.ttf" if bold else "Inter*Regular*.ttf")) or sorted(path.glob("Inter*.ttf"))
    return ImageFont.truetype(str(found[0]), size) if found else ImageFont.load_default(size)


def draw_figure(draw, cam_project, fig, colour, width, label=True, size=26):
    pts = fig["points"]
    x, y, vis = cam_project(pts)
    for i in range(0, len(pts) - 1, 2):
        if vis[i] and vis[i + 1]:
            a, b = np.array([x[i], y[i]]), np.array([x[i + 1], y[i + 1]])
            gap = (b - a) / max(np.linalg.norm(b - a), 1) * (width * 4)  # leave the star clear
            draw.line([tuple(a + gap), tuple(b - gap)], fill=colour, width=width)
    if label and vis.all():
        text = fig["name"]
        cx, cy = float(np.mean(x)), float(np.max(y)) + size * 1.2
        draw.text((cx, cy), text, font=font(size, True), fill=colour, anchor="mm")
        if fig["nick"]:
            draw.text((cx, cy + size * 1.15), fig["nick"], font=font(int(size * 0.75)), fill=colour, anchor="mm")


def caption(img, text):
    ImageDraw.Draw(img).text((24, img.height - 24), text, font=font(max(18, img.width // 90)), fill=(190, 195, 210), anchor="ls")
    return img


def rooftops(img, cam, seed=5):
    """A made-up black skyline, only to give the pictures a street to stand in."""
    rng = np.random.default_rng(seed)
    draw = ImageDraw.Draw(img)
    horizon = cam.h / 2 - math.tan(-math.asin(cam.f[2])) * cam.focal
    x = 0
    while x < cam.w:
        w = int(rng.integers(cam.w // 22, cam.w // 9))
        top = horizon - math.tan(math.radians(float(rng.uniform(4, 13)))) * cam.focal
        draw.rectangle([x, top, x + w, cam.h], fill=(5, 5, 7))
        for _ in range(int(rng.integers(0, 4))):
            wx, wy = x + rng.integers(8, max(9, w - 20)), top + rng.integers(14, max(15, int(cam.h - top) // 2 + 15))
            draw.rectangle([wx, wy, wx + 9, wy + 13], fill=(150, 98, 42))
        x += w
    return img


def planisphere(sky, size, lines=False):
    """Everything above the city at once: straight up in the middle, horizon round the edge."""
    c = size / 2
    y, x = np.mgrid[0:size, 0:size] + 0.5
    nx, ny = (x - c) / c, (c - y) / c  # picture right and up; north up, east left
    r = np.hypot(nx, ny)
    alt = np.radians(90 - np.minimum(r, 1) * 90)
    az = np.arctan2(-nx, ny)
    d = np.stack([np.cos(alt) * np.cos(az), np.cos(alt) * np.sin(az), np.sin(alt)], -1)
    img = np.concatenate([sky.dome(d[i:i + 200]) for i in range(0, size, 200)])

    def project(p):
        zen = np.degrees(np.arccos(np.clip(p[:, 2], -1, 1))) / 90
        a = np.arctan2(p[:, 1], p[:, 0])
        return c - np.sin(a) * zen * c, c - np.cos(a) * zen * c, zen < 1

    sky.stars(img, project, c / 90)
    out = bloom(tonemap(img))
    mask = Image.new("L", out.size, 0)
    ImageDraw.Draw(mask).ellipse([0, 0, size - 1, size - 1], fill=255)
    out = Image.composite(out, Image.new("RGB", out.size, (2, 2, 4)), mask)
    draw = ImageDraw.Draw(out, "RGBA")
    if lines:
        for fig in sky.figures.values():
            if not fig["joke"]:
                draw_figure(draw, project, fig, (130, 160, 215, 120), 1, label=False)
                px, py, vis = project(fig["points"])
                if vis.all():
                    draw.text((float(px.mean()), float(py.mean())), fig["name"], font=font(size // 110), fill=(150, 175, 225, 190), anchor="mm")
    for letter, a in (("N", 0), ("E", 90), ("S", 180), ("W", 270)):
        a = math.radians(a)
        draw.text((c - math.sin(a) * (c - size / 45), c - math.cos(a) * (c - size / 45)), letter,
                  font=font(size // 50, True), fill=(200, 200, 210), anchor="mm")
    return out


def main(out):
    out.mkdir(parents=True, exist_ok=True)
    sky = Sky()
    planisphere(sky, 2000).save(out / "sky-whole.png")
    planisphere(sky, 2000, lines=True).save(out / "sky-whole-named.png")

    street = Camera(185, 28, 100, 2400, 1500)
    img = rooftops(street.render(sky), street)
    caption(img, "Looking south from the street at 4:20 (script render; the rooftops are a stand-in).").save(out / "sky-south.png")

    for ident, fig in sky.figures.items():
        if not fig["joke"]:
            continue
        centre = fig["points"].mean(axis=0)
        centre /= np.linalg.norm(centre)
        alt, az = skylib.altaz(centre)
        cam = Camera(float(az), float(alt), 40, 1100, 1100)
        plain = cam.render(sky)
        shown = plain.copy()
        draw_figure(ImageDraw.Draw(shown, "RGBA"), cam.project, fig, (255, 214, 140, 215), 3, size=34)
        both = Image.new("RGB", (2210, 1100), (90, 90, 100))
        both.paste(caption(plain, "What you see at first"), (0, 0))
        both.paste(caption(shown, "After you stare at it"), (1110, 0))
        both.save(out / f"joke-{ident}.png")
    print("pictures in", out)


if __name__ == "__main__":
    main(pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else build.BUILT / "preview")
