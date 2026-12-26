"""Shared maths for the night sky: coordinates, star colors and the settings row.

Directions use the game's "celestial frame": x = cos(dec)cos(ra), y = -cos(dec)sin(ra),
z = sin(dec). The minus sign makes it left-handed like Unreal, so turning the sky is a plain
rotation (NightSky.cpp builds the same matrix).
"""

import csv
import math
import pathlib

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]
DATA = ROOT / "Data/World/Sky"
# Raw downloads live outside the repository: they're big, and build.py remakes everything from them.
SOURCES = pathlib.Path.home() / "Dev/sky-sources"


# A still night for preview.py. The game works these out from its clock (SkySim).
PREVIEW = {"Latitude": 40, "StarHoursAt420": 18.3, "DawnGlow": 0.2, "CloudCover": 0.45, "MoonAzimuth": 108,
           "MoonAltitude": 13, "MoonLit": 0.24, "DawnAzimuth": 68}


def settings(name="Demo"):
    with open(DATA / "DT_SkySettings.csv", newline="") as f:
        for row in csv.DictReader(f):
            if row["Name"] == name:
                return {**PREVIEW, **{k: (v if k in ("Name", "Note") else float(v)) for k, v in row.items()}}
    raise SystemExit(f"DT_SkySettings.csv has no row called {name}")


def vec(ra, dec):
    """Unit vector(s) for right ascension and declination in degrees."""
    ra, dec = np.radians(ra), np.radians(dec)
    return np.stack([np.cos(dec) * np.cos(ra), -np.cos(dec) * np.sin(ra), np.sin(dec)], axis=-1)


def radec(v):
    return np.degrees(np.arctan2(-v[..., 1], v[..., 0])) % 360, np.degrees(np.arcsin(np.clip(v[..., 2], -1, 1)))


def lst_degrees(s, hour=None):
    """Sidereal time: which right ascension is due south. StarHoursAt420 is its value at 4:20."""
    hour = 4 + 20 / 60 if hour is None else hour
    return (s["StarHoursAt420"] * 15 + (hour - (4 + 20 / 60)) * 15.041) % 360


def world_matrix(s, hour=None):
    """3x3 matrix taking a celestial-frame vector to (north, east, up)."""
    lat, lst = math.radians(s["Latitude"]), math.radians(lst_degrees(s, hour))
    sl, cl, sp, cp = math.sin(lst), math.cos(lst), math.sin(lat), math.cos(lat)
    return np.array([[-sp * cl, sp * sl, cp], [-sl, -cl, 0.0], [cp * cl, -cp * sl, sp]])


def altaz_vec(alt, az):
    """(north, east, up) for an altitude and a compass bearing in degrees."""
    alt, az = np.radians(alt), np.radians(az)
    return np.stack([np.cos(alt) * np.cos(az), np.cos(alt) * np.sin(az), np.sin(alt)], axis=-1)


def altaz(neu):
    return (np.degrees(np.arcsin(np.clip(neu[..., 2], -1, 1))),
            np.degrees(np.arctan2(neu[..., 1], neu[..., 0])) % 360)


def tangent(center_ra, center_dec, s, x, y):
    """(ra, dec) of a point x degrees right and y degrees up of a centre, as a viewer sees it at
    4:20: "up" means toward the zenith then, so figures drawn here stand upright at 4:20."""
    m = world_matrix(s)
    c = vec(center_ra, center_dec)
    zenith = m.T @ np.array([0.0, 0.0, 1.0])
    up = zenith - c * np.dot(zenith, c)
    up /= np.linalg.norm(up)
    right = np.cross(up, c)  # left-handed frame: up x forward = right
    v = c + right * math.tan(math.radians(x)) + up * math.tan(math.radians(y))
    ra, dec = radec(v / np.linalg.norm(v))
    return float(ra), float(dec)


# Blackbody colour for a star's B-V index (Ballesteros 2012 for temperature).
def star_rgb(bv):
    bv = np.clip(np.asarray(bv, float), -0.4, 2.0)
    t = 4600 * (1 / (0.92 * bv + 1.7) + 1 / (0.92 * bv + 0.62))
    k = t / 100.0
    r = np.where(k <= 66, 255.0, 329.7 * np.power(np.maximum(k - 60, 1e-3), -0.1332))
    g = np.where(k <= 66, 99.47 * np.log(k) - 161.1, 288.1 * np.power(np.maximum(k - 60, 1e-3), -0.0755))
    b = np.where(k >= 66, 255.0, np.where(k <= 19, 0.0, 138.5 * np.log(np.maximum(k - 10, 1e-3)) - 305.0))
    rgb = np.clip(np.stack([r, g, b], axis=-1), 0, 255) / 255.0
    return rgb ** 2.2  # linear light


def star_look(mag, s):
    """Brightness and angular radius (degrees) for a magnitude. NightSky.cpp does the same."""
    flux = 10 ** (-0.4 * (np.asarray(mag, float) - s["StarRefMagnitude"]) * s["StarContrast"])
    bright = flux * s["StarBrightness"]
    radius = s["StarRadius"] * np.clip(flux ** 0.25, 0.55, 3.0)
    return bright, radius
