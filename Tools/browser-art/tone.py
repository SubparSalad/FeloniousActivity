"""Turns light into the colors a screen shows. The game's light mixer (Tools/prototype/web/light.js)
does the same sum on the phone, so a loose thing rendered here sits right on a wall lit there.
Change one and change the other: Tools/prototype/build/pictures.test.mjs holds the numbers they share."""

import numpy as np

GAMMA = 2.2


def tone(light, exposure: float = 1.0):
    """Light (0 and up) to screen values (0 to 1). Bright light rolls off softly and goes white instead of
    orange, which is what makes a lit closet look bright in a dark room."""
    x = np.maximum(np.asarray(light, dtype=np.float32) * exposure, 0)
    y = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14)
    gray = (y[..., :3] * np.array([0.2126, 0.7152, 0.0722], dtype=np.float32)).sum(axis=-1, keepdims=True)
    white = np.clip((gray - 0.55) / 0.45, 0, 1)
    white = white * white * (3 - 2 * white) * 0.6
    y = y * (1 - white) + gray * white
    return np.clip(y, 0, 1) ** (1 / GAMMA)


def picture(light, exposure: float = 1.0):
    """A rendered thing on a clear background (light already multiplied by its cover) to an RGBA picture."""
    from PIL import Image
    cover = np.clip(light[..., 3:4], 0, 1)
    color = np.where(cover > 1e-4, light[..., :3] / np.maximum(cover, 1e-4), 0)
    rgba = np.concatenate([tone(color, exposure), cover], axis=-1)
    return Image.fromarray((rgba * 255 + 0.5).astype(np.uint8), "RGBA")
