#!/usr/bin/env python3
"""Draws the gray-box wireframes for every screen in docs/ui/README.md.

Each wireframe is an SVG at 1920 x 1080, the size Unreal's UMG designer uses by
default, so a box drawn here at x 1400 is at x 1400 in the widget designer too.
Under each screen is a numbered key that matches the pink markers on it.

The pictures are made from this script, not drawn by hand, so a change to a
screen is a change here followed by one command:

    python3 Tools/make-ui-wireframes.py

It rewrites every file in docs/ui/wireframes/. Only the Python standard
library is used. The numbers on the screens are examples taken from the
version one data tables (Data/), not live values. The settings screen reads its
rows from Data/UI/DT_Settings.csv, so the picture always matches the table.

Two rules are built in, from docs/settings-and-accessibility.md: no text a player
reads is smaller than MIN_TEXT, and good and bad news never differ by green and
red alone. The colors are the ones in docs/visual-style.csv, and
Tools/make-style-sheet.py --check stops the two from drifting apart.
"""

import argparse
import csv
from pathlib import Path
from xml.sax.saxutils import escape

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "ui" / "wireframes"

W, H = 1920, 1080          # the screen, in UMG's 1080p design pixels
HEADER = 96                # title band above the screen
FONT = "Inter, 'DejaVu Sans', Arial, sans-serif"
MONO = "'JetBrains Mono', 'DejaVu Sans Mono', 'Liberation Mono', monospace"
HAND = "'Caveat Brush', 'Comic Neue', 'DejaVu Sans', Arial, sans-serif"

# Gray-box palette: the 3D room is gray, anything the player reads on screen is
# near-white on near-black, focus is amber, and design notes are pink.
WORLD = "#30343b"
WORLD_OBJ = "#464c56"
WORLD_LINE = "#6f7784"
WORLD_LABEL = "#a3abb7"
PANEL = "#101215"
OVER_ROOM = 0.88        # how solid a panel is when the room shows behind it
CAPTION_BOX = 0.75      # captions start here, and the player can change it
TEXT = "#f3f1ec"
DIM = "#a7adb6"
FAINT = "#9299a6"
PAPER = "#eee7d8"
INK = "#26221c"
FOCUS = "#f2b134"
GOOD = "#6fb7e9"        # blue, not green: about 1 man in 12 can't tell green from the red below
BAD = "#e8836b"
NOTE = "#e0457b"
LATER = "#8d98aa"
MONEY = "#7cc48b"       # banknotes in the room

MIN_TEXT = 20           # px at 1080p: about 15 px on a Steam Deck's 1280 x 800 screen


def esc(s):
    return escape(str(s), {'"': "&quot;"})


def text_width(s, size, weight=400):
    """A rough width for wrapping and centring; real fonts differ a little."""
    factor = 0.56 if weight >= 600 else 0.52
    return len(s) * size * factor


def wrap(s, size, width, weight=400):
    lines, line = [], ""
    for word in s.split():
        trial = (line + " " + word).strip()
        if line and text_width(trial, size, weight) > width:
            lines.append(line)
            line = word
        else:
            line = trial
    if line:
        lines.append(line)
    return lines


class Screen:
    def __init__(self, slug, number, title, version, widget):
        self.slug, self.number, self.title = slug, number, title
        self.version, self.widget = version, widget
        self.parts = []
        self.notes = []

    # Basic shapes -------------------------------------------------------

    def add(self, svg):
        self.parts.append(svg)

    def rect(self, x, y, w, h, fill="none", stroke="none", rx=0, sw=2, dash=None, opacity=1):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        o = f' opacity="{opacity}"' if opacity != 1 else ""
        self.add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" '
                 f'stroke="{stroke}" stroke-width="{sw}"{d}{o}/>')

    def circle(self, cx, cy, r, fill="none", stroke="none", sw=2, dash=None, opacity=1):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        o = f' opacity="{opacity}"' if opacity != 1 else ""
        self.add(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"{d}{o}/>')

    def line(self, x1, y1, x2, y2, stroke=WORLD_LINE, sw=2, dash=None):
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.add(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{stroke}" stroke-width="{sw}"{d}/>')

    def text(self, x, y, s, size=24, fill=TEXT, weight=400, anchor="start", family=FONT, italic=False, opacity=1):
        if size < MIN_TEXT and fill != WORLD_LABEL:
            raise ValueError(f"{self.slug}: '{s}' is {size} px. Players can't read under {MIN_TEXT} px on a Steam Deck.")
        st = ' font-style="italic"' if italic else ""
        o = f' opacity="{opacity}"' if opacity != 1 else ""
        self.add(f'<text x="{x}" y="{y}" font-family="{family}" font-size="{size}" font-weight="{weight}" '
                 f'fill="{fill}" text-anchor="{anchor}"{st}{o}>{esc(s)}</text>')

    def para(self, x, y, s, size=24, width=600, fill=TEXT, weight=400, leading=1.35, family=FONT, italic=False, anchor="start"):
        """Wrapped text. Returns the y below the last line."""
        for i, ln in enumerate(wrap(s, size, width, weight)):
            self.text(x, y + i * size * leading, ln, size, fill, weight, anchor, family, italic)
        n = len(wrap(s, size, width, weight))
        return y + n * size * leading

    # Pieces of the game's look ------------------------------------------

    def world(self, x, y, w, h, label, rx=6):
        """A gray-box 3D object in the room: anything here is in the world, not on screen."""
        self.rect(x, y, w, h, WORLD_OBJ, WORLD_LINE, rx)
        self.text(x + 10, y + 26, label, 18, WORLD_LABEL, italic=True)

    def dim(self, opacity=0.55):
        self.rect(0, 0, W, H, "#000", opacity=opacity)

    def key(self, x, y, label, pad=False, h=34):
        """A key or button glyph. Returns its width. Gamepad glyphs are pills with a ring."""
        w = max(h, int(text_width(label, 20, 700)) + 16)
        if pad:
            self.rect(x, y, w, h, "#2a2e35", TEXT, h // 2, 2)
            self.text(x + w / 2, y + h * 0.71, label, 20, TEXT, 700, "middle")
        else:
            self.rect(x, y, w, h, TEXT, "none", 6)
            self.text(x + w / 2, y + h * 0.71, label, 20, INK, 700, "middle")
        return w

    def hint(self, x, y, keys, verb, pad_keys=None, size=22, fill=TEXT):
        """A row of key glyphs then a verb. Returns the x after it."""
        cx = x
        for k in keys:
            cx += self.key(cx, y, k) + 6
        if pad_keys:
            self.text(cx + 2, y + 24, "/", 20, FAINT)
            cx += 18
            for k in pad_keys:
                cx += self.key(cx, y, k, pad=True) + 6
        self.text(cx + 6, y + 24, verb, size, fill)
        return cx + 6 + text_width(verb, size) + 30

    def button(self, x, y, w, h, label, focused=False, disabled=False, size=26, sub=None):
        stroke = FOCUS if focused else ("#5c636e" if not disabled else "#3a3f47")
        self.rect(x, y, w, h, "#2a2e35", stroke, 10, 4 if focused else 2)
        colour = FAINT if disabled else TEXT
        if sub:
            self.text(x + 24, y + h / 2 - 2, label, size, colour, 600)
            self.text(x + 24, y + h / 2 + 28, sub, 20, DIM)
        else:
            self.text(x + 24, y + h / 2 + size * 0.36, label, size, colour, 600)

    def callout(self, n, x, y, to=None):
        """A numbered pink marker. The key under the screen says what it means."""
        if to:
            self.line(x, y, to[0], to[1], NOTE, 3)
            self.circle(to[0], to[1], 6, NOTE)
        self.circle(x, y, 22, NOTE, "#fff", 3)
        self.text(x, y + 9, str(n), 24, "#fff", 700, "middle")

    def note(self, s):
        self.notes.append(s)

    def phone(self, x, y, w=500, h=960):
        """The phone held up in front of the camera. Returns the screen's inner box."""
        self.rect(x, y, w, h, "#0d0e10", "#3a3f47", 56, 3)
        sx, sy, sw_, sh = x + 18, y + 18, w - 36, h - 36
        self.rect(sx, sy, sw_, sh, "#1a1d23", "none", 42)
        self.rect(x + w / 2 - 60, y + 30, 120, 26, "#0d0e10", "none", 13)
        return sx, sy, sw_, sh

    def status_bar(self, sx, sy, sw_, time="7:42 PM", day="Thu · Day 4"):
        self.text(sx + 34, sy + 52, time, 22, TEXT, 600)
        self.text(sx + sw_ - 34, sy + 52, day, 20, DIM, anchor="end")

    # Output ----------------------------------------------------------------

    def svg(self):
        key_cols = 2
        col_w = (W - 120) / key_cols
        rows = []
        for i, n in enumerate(self.notes):
            rows.append((i + 1, wrap(n, 22, col_w - 80)))
        # Lay the key out in two columns, filling the left first.
        half = (len(rows) + 1) // 2
        cols = [rows[:half], rows[half:]]
        heights = [sum(len(r[1]) * 30 + 16 for r in c) for c in cols]
        key_h = max(heights + [0]) + 90
        total = HEADER + H + key_h
        right = f"{self.version}  ·  {self.widget}"
        room = W - 120 - text_width(self.number + "  " + self.title, 40, 700)
        right_size = 26
        while right_size > 16 and text_width(right, right_size) > room:
            right_size -= 1

        out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{total}" viewBox="0 0 {W} {total}">',
               f'<title>{esc(self.number + " " + self.title)}</title>',
               f'<rect width="{W}" height="{total}" fill="#f7f6f2"/>',
               f'<text x="40" y="60" font-family="{FONT}" font-size="40" font-weight="700" fill="#1d1f23">'
               f'{esc(self.number)}  {esc(self.title)}</text>',
               f'<text x="{W - 40}" y="60" font-family="{FONT}" font-size="{right_size}" fill="#4b5059" text-anchor="end">'
               f'{esc(right)}</text>',
               f'<g transform="translate(0,{HEADER})">',
               f'<rect width="{W}" height="{H}" fill="{WORLD}"/>']
        out += self.parts
        out.append(f'<rect width="{W}" height="{H}" fill="none" stroke="#1d1f23" stroke-width="4"/>')
        out.append("</g>")
        ky = HEADER + H + 56
        out.append(f'<text x="40" y="{ky}" font-family="{FONT}" font-size="26" font-weight="700" fill="#1d1f23">'
                   f'Key: gray boxes are 3D objects in the room; dark panels and white text are on screen.</text>')
        for c, col in enumerate(cols):
            x = 40 + c * (col_w + 40)
            y = ky + 46
            for n, lines in col:
                out.append(f'<circle cx="{x + 18}" cy="{y - 8}" r="16" fill="{NOTE}"/>')
                out.append(f'<text x="{x + 18}" y="{y - 1}" font-family="{FONT}" font-size="18" font-weight="700" '
                           f'fill="#fff" text-anchor="middle">{n}</text>')
                for i, ln in enumerate(lines):
                    out.append(f'<text x="{x + 48}" y="{y + i * 30}" font-family="{FONT}" font-size="22" '
                               f'fill="#1d1f23">{esc(ln)}</text>')
                y += len(lines) * 30 + 16
        out.append("</svg>")
        return "\n".join(out) + "\n"


# ---------------------------------------------------------------------------
# Version one
# ---------------------------------------------------------------------------

def room_hud():
    s = Screen("v1-01-room-hud", "1.", "The room, with no HUD", "Version 1", "WBP_HUD")
    # The room, as gray boxes.
    s.rect(0, 760, W, 320, "#3a3f47")                       # floor
    s.world(120, 120, 380, 300, "Window (daylight = time of day)")
    s.rect(140, 160, 340, 240, "#5d6b80", "none", 4, opacity=0.6)
    s.world(620, 150, 150, 150, "Wall clock", rx=75)
    s.line(695, 225, 695, 175, TEXT, 5)
    s.line(695, 225, 735, 240, TEXT, 4)
    s.world(1460, 120, 360, 640, "Closet: the plant")
    s.world(1560, 420, 160, 300, "Plant: leaves and soil")
    s.world(900, 330, 380, 40, "Shelf")
    s.world(1040, 220, 100, 110, "Cash jar")
    s.rect(1052, 280, 76, 46, MONEY, "none", 6, opacity=0.6)
    s.world(560, 620, 640, 60, "Table")
    s.world(640, 575, 120, 44, "Phone")
    s.rect(652, 583, 96, 28, "#cfe3ff", "none", 6, opacity=0.9)  # lit screen: a new text
    s.world(880, 560, 160, 58, "Scale")
    s.world(60, 820, 520, 140, "Mattress")
    # The only screen elements.
    s.circle(W / 2, H / 2, 5, TEXT, opacity=0.8)
    s.rect(W / 2 + 28, H / 2 + 24, 330, 50, PANEL, "none", 10, opacity=OVER_ROOM)
    s.hint(W / 2 + 40, H / 2 + 32, ["E"], "Pick up phone", ["X"])
    s.rect(W / 2 + 28, H / 2 + 80, 420, 40, PANEL, "none", 10, opacity=OVER_ROOM)
    s.text(W / 2 + 44, H / 2 + 107, "Esc or right click puts it back", 20, DIM)
    s.rect(W / 2 - 300, 980, 600, 52, PANEL, "none", 10, opacity=CAPTION_BOX)
    s.text(W / 2, 1016, "[Phone buzzes]", 28, TEXT, anchor="middle", italic=True)
    # States of the look-at prompt, as an inset.
    s.rect(40, 450, 470, 300, "#1b1e24", NOTE, 12, 2, dash="8 6")
    s.text(60, 482, "Prompt states (one at a time)", 20, NOTE, 700)
    s.hint(60, 500, ["E"], "Open closet")
    s.hint(60, 550, ["LMB"], "Pour", ["RT"])
    s.circle(84, 640, 17, "none", FOCUS, 5, dash="70 50")
    s.text(110, 648, "Hold: the ring fills", 20, DIM)
    s.rect(60, 680, 430, 46, PANEL, "#3a3f47", 8)
    s.text(76, 711, "E  Plant seed   ·   Needs soil first", 22, FAINT)
    s.callout(1, W / 2 - 60, H / 2 - 60, (W / 2, H / 2))
    s.callout(2, W / 2 + 400, H / 2 + 10)
    s.callout(3, W / 2 + 480, H / 2 + 100)
    s.callout(4, W / 2 + 340, 1006)
    s.callout(5, 800, 160)
    s.callout(6, 1180, 250)
    s.callout(7, 1760, 470)
    s.callout(8, 640, 540)
    s.callout(9, 530, 140)
    s.callout(10, 530, 470)
    s.note("Aiming dot: 10 px across, 80% white. It is the only thing always on screen, because picking things up needs an aim point.")
    s.note("Look-at prompt: key and verb, shown only while something usable is within the pick-up reach (about 2 m). It swaps glyphs the moment the last input came from a gamepad.")
    s.note("First-use hint: a second line the first time a player uses a thing. It hides for good after the first success, for each player.")
    s.note("Captions: door and phone lines always show as text in version one (no voices). Sound captions like [Phone buzzes] are a setting, off by default.")
    s.note("Wall clock: the room's only clock. The phone's status bar is the other one.")
    s.note("Cash jar: its fill level is the money display. Hold E on it to count the exact amount.")
    s.note("Plant: no meters. Droop, yellowing, burnt tips, stretch and dark soil come from the plant's look data.")
    s.note("Phone: a new text lights the screen in the world and plays the buzz. Nothing pops up on screen.")
    s.note("Window: daylight and street light tell the time of day.")
    s.note("The four prompt states: plain, hold (a ring fills while held), first-use hint, and blocked (greyed but still easy to read, with the reason). Never a silent fail.")
    return s


def phone_messages():
    s = Screen("v1-02-phone-messages", "2.", "Phone: an order text", "Version 1", "WBP_Phone · WBP_PhoneHome · WBP_PhoneThread")
    s.world(0, 760, W, 320, "Table (blurred behind the phone)")
    s.dim(0.5)
    # Small home page, for reference.
    s.text(180, 120, "Home page", 26, TEXT, 700)
    hx, hy, hw, hh = s.phone(120, 150, 380, 730)
    s.text(hx + hw / 2, hy + 130, "7:42", 72, TEXT, 300, "middle")
    s.text(hx + hw / 2, hy + 170, "Thursday · Day 4", 22, DIM, anchor="middle")
    s.rect(hx + 20, hy + 200, hw - 40, 126, "#2a2e35", "none", 18)
    s.text(hx + 40, hy + 236, "Lenny · now", 20, DIM, 600)
    s.para(hx + 40, hy + 268, "Good evening. A quarter of the...", 24, hw - 80)
    s.rect(hx + 40, hy + 350, 120, 120, "#2a2e35", "#5c636e", 26)
    s.text(hx + 100, hy + 420, "Texts", 22, TEXT, 600, "middle")
    s.circle(hx + 152, hy + 358, 16, FOCUS)
    s.text(hx + 152, hy + 366, "1", 20, INK, 700, "middle")
    s.rect(hx + 184, hy + 350, 120, 120, "#2a2e35", "#5c636e", 26)
    s.text(hx + 244, hy + 420, "Price", 22, TEXT, 600, "middle")
    for i, name in enumerate(["Voicemail", "Calendar", "Notes"]):
        s.rect(hx + 40 + i * 100, hy + 500, 84, 84, "none", LATER, 20, 2, dash="6 6")
        s.text(hx + 82 + i * 100, hy + 610, name, 20, LATER, anchor="middle")
    s.text(hx + hw / 2, hy + 640, "version 3 apps", 20, LATER, anchor="middle", italic=True)
    # The conversation, as it opens.
    px, py, pw, ph = s.phone(980, 40, 540, 1000)
    s.status_bar(px, py, pw)
    s.text(px + 34, py + 110, "‹  Lenny", 30, TEXT, 700)
    s.line(px, py + 134, px + pw, py + 134, "#2a2e35", 2)
    y = py + 168
    s.text(px + pw / 2, y, "Yesterday 6:10 PM", 20, FAINT, anchor="middle")
    s.rect(px + 30, y + 14, 444, 90, "#2a2e35", "none", 22)
    s.para(px + 50, y + 48, "That's all right. I'll survive. Probably. LOL - Lenny", 24, 420, DIM)
    s.text(px + 474, y + 128, "Declined", 20, FAINT, anchor="end")
    y += 162
    s.text(px + pw / 2, y, "Today 7:41 PM", 20, FAINT, anchor="middle")
    s.rect(px + 30, y + 14, 444, 154, "#2a2e35", "none", 22)
    s.para(px + 50, y + 48, "Good evening. A quarter of the Kevin please, around 8 p.m. Same knock. I've been practicing the knock - Lenny", 24, 420)
    # Order card.
    cy = y + 184
    s.rect(px + 30, cy, pw - 60, 232, "#20242b", "#5c636e", 18, 2)
    s.text(px + 54, cy + 40, "Order", 20, DIM, 700)
    s.text(px + 54, cy + 76, "A quarter · 7 g", 28, TEXT, 700)
    s.text(px + 54, cy + 108, "Around 8 p.m.", 24, DIM)
    s.text(px + 54, cy + 140, "$70 at your price", 24, DIM)
    s.button(px + 54, cy + 156, 196, 60, "Accept", focused=True, size=24)
    s.button(px + 270, cy + 156, 180, 60, "Decline", size=24)
    # Other threads, collapsed.
    ty = cy + 262
    s.text(px + 34, ty, "Other texts", 20, FAINT, 700)
    s.text(px + 34, ty + 34, "MGMT", 24, DIM, 700)
    s.text(px + 120, ty + 34, "RENT IS DUE TOMORROW...", 24, DIM, family=MONO)
    s.text(px + 34, ty + 68, "Kai", 24, DIM, 700)
    s.text(px + 120, ty + 68, "big day today. jk...", 24, DIM)
    # Footer hints.
    s.line(px, py + ph - 70, px + pw, py + ph - 70, "#2a2e35", 2)
    s.hint(px + 30, py + ph - 54, ["Esc"], "Put down", ["B"], 20)
    s.hint(px + 268, py + ph - 54, ["Click"], "Choose", ["A"], 20)
    s.callout(1, 940, 90)
    s.callout(2, px + pw + 44, py + 46)
    s.callout(3, px + pw + 40, y + 90)
    s.callout(4, px + pw + 40, cy + 70)
    s.callout(5, px + pw + 40, cy + 160)
    s.callout(6, px + pw + 40, 220)
    s.callout(7, px + pw + 40, ty + 40)
    s.callout(8, 80, 200)
    s.callout(9, px + pw + 40, py + ph - 40)
    s.note("Picking the phone up opens it on the newest unread text. With nothing unread it opens on the home page.")
    s.note("Status bar: the game clock's time and day. Day names start from StartDayOfWeek in DT_GameRules.")
    s.note("Text bubble: a DT_Barks line for this customer (FirstOrder or Order, Channel Text), with {Amount}, {ProductName} and {Time} filled in.")
    s.note("Order card: from the order in the economy view: the bag (DT_PackageSizes DisplayName and Grams), the visit time, and the bag's price at your price per gram.")
    s.note("Accept and Decline ask the server. The buttons grey out until the server's next view says Accepted or Declined, so a double click can't answer twice.")
    s.note("Past orders stay in the thread with how they ended: Declined, Missed, Sold or Walked away.")
    s.note("Other threads, newest first. Contact names come from DT_Characters ContactName: N. for Nadia, MGMT for the landlord.")
    s.note("Home page: the lock-screen time, the newest text and the apps. Version one has two apps, Texts and Price. The dashed ones arrive in version 3.")
    s.note("Footer hints show the keys for whichever device was used last.")
    return s


def phone_price():
    s = Screen("v1-03-phone-price", "3.", "Phone: your price", "Version 1", "WBP_PhonePrice")
    s.world(0, 760, W, 320, "Table (blurred behind the phone)")
    s.dim(0.5)
    px, py, pw, ph = s.phone(690, 40, 540, 1000)
    s.status_bar(px, py, pw, "10:05 AM", "Thu · Day 4")
    s.text(px + 34, py + 110, "‹  Price", 30, TEXT, 700)
    s.line(px, py + 134, px + pw, py + 134, "#2a2e35", 2)
    s.text(px + pw / 2, py + 200, "Your price per gram", 22, DIM, anchor="middle")
    s.text(px + pw / 2, py + 300, "$10.00", 96, TEXT, 700, "middle")
    s.text(px + pw / 2, py + 340, "Now: $9.00", 24, FAINT, anchor="middle")
    # Slider.
    sy = py + 380
    s.rect(px + 50, sy, pw - 100, 10, "#3a3f47", "none", 5)
    knob = px + 50 + (10 - 4) / (30 - 4) * (pw - 100)
    s.rect(px + 50, sy, knob - px - 50, 10, DIM, "none", 5)
    s.circle(knob, sy + 5, 20, TEXT, FOCUS, 4)
    s.text(px + 50, sy + 50, "$4", 20, FAINT)
    s.text(px + pw - 50, sy + 50, "$30", 20, FAINT, anchor="end")
    s.button(px + 50, sy + 80, 90, 64, "−", size=34)
    s.button(px + pw - 140, sy + 80, 90, 64, "+", size=34)
    s.text(px + pw / 2, sy + 122, "$0.25 a step", 20, FAINT, anchor="middle")
    # What each bag costs.
    ty = sy + 180
    s.text(px + 40, ty, "A bag at this price", 20, DIM, 700)
    s.text(px + pw - 40, ty, "On the street", 20, FAINT, 700, "end")
    for i, (name, price, street) in enumerate([("A gram · 1 g", "$10", "$12"),
                                               ("An eighth · 3.5 g", "$35", "$35"),
                                               ("A quarter · 7 g", "$70", "$65")]):
        y = ty + 50 + i * 56
        s.text(px + 40, y, name, 24, TEXT)
        s.text(px + 340, y, price, 26, TEXT, 700, "end")
        s.text(px + pw - 40, y, street, 22, FAINT, anchor="end")
    s.button(px + 40, ty + 206, pw - 80, 70, "Set price", focused=True)
    s.text(px + pw / 2, ty + 306, "Applies to the next knock", 20, FAINT, anchor="middle")
    s.line(px, py + ph - 70, px + pw, py + ph - 70, "#2a2e35", 2)
    s.hint(px + 24, py + ph - 54, ["Esc"], "Back", ["B"], 20)
    s.hint(px + 230, py + ph - 54, ["Wheel"], "Change", ["D-pad"], 20)
    s.callout(1, px + pw + 40, py + 290)
    s.callout(2, px + pw + 40, sy + 10)
    s.callout(3, px + pw + 40, sy + 112)
    s.callout(4, px - 40, ty + 106)
    s.callout(5, px + pw + 40, ty + 106)
    s.callout(6, px + pw + 40, ty + 241)
    s.note("The big number is what you are about to set. Under it is the price the server has now (PricePerGramUSD in the economy view).")
    s.note("Slider limits: PlayerMinPricePerGramUSD and PlayerMaxPricePerGramUSD in DT_GameRules ($4 and $30 in VersionOne). The step size should live in the same table.")
    s.note("Minus and plus move one step. The mouse wheel, D-pad left and right, or LB and RB for a dollar, do the same.")
    s.note("Bag prices come from the economy's BagPriceUSD for each bag size in DT_PackageSizes, in whole dollars, as cash changes hands.")
    s.note("Street prices: StreetPriceUSD in DT_PackageSizes, as a hint for new players. It never shows what a regular will pay: finding that out is the game.")
    s.note("Set price sends one request to the server (SetPricePerGram). The screen shows the server's answer, which is clamped to the limits.")
    return s


def scale_station():
    s = Screen("v1-04-scale-station", "4.", "The scale and the bags", "Version 1", "WBP_ScaleStation")
    # Close-up of the table.
    s.rect(0, 380, W, 700, "#4a4f58")
    s.world(160, 470, 460, 300, "Trim tray: the harvested buds")
    for i in range(9):
        s.circle(260 + (i % 3) * 110, 580 + (i // 3) * 60, 26, "#6c8a5a", "none")
    s.world(760, 420, 420, 420, "Pocket scale")
    s.rect(820, 480, 300, 110, "#a9c7a1", "#2b3a29", 8, 4)
    s.text(1090, 563, "6.8 g", 76, "#1d2a1b", 700, "end", MONO)
    s.circle(970, 720, 110, "#5a606a", WORLD_LINE)
    s.circle(950, 710, 30, "#6c8a5a")
    s.circle(1000, 735, 22, "#6c8a5a")
    s.world(1300, 470, 460, 300, "Sealed bags")
    for i, lbl in enumerate(["Kevin · an eighth", "Kevin · a quarter"]):
        s.rect(1330 + i * 210, 540, 190, 190, "#d8dde4", "#8f98a5", 10)
        s.rect(1350 + i * 210, 632, 150, 78, PAPER, "none", 6)
        s.text(1425 + i * 210, 664, lbl.split(" · ")[0], 32, INK, 400, "middle", HAND)
        s.text(1425 + i * 210, 696, lbl.split(" · ")[1], 28, INK, anchor="middle", family=HAND)
    # On-screen: bag size and the orders to fill.
    s.rect(40, 40, 620, 300, PANEL, "none", 14, opacity=OVER_ROOM)
    s.text(70, 86, "Making", 20, DIM, 700)
    for i, (lbl, on) in enumerate([("1 g", False), ("3.5 g", False), ("7 g ✓", True)]):
        s.rect(70 + i * 190, 104, 178, 58, "#2a2e35", FOCUS if on else "#5c636e", 10, 4 if on else 2)
        s.key(80 + i * 190, 116, str(i + 1))
        s.text(128 + i * 190, 142, lbl, 24, TEXT if on else DIM, 600)
    s.text(70, 210, "Orders to fill", 20, DIM, 700)
    s.text(70, 248, "Lenny · a quarter · around 8 p.m.", 24, TEXT)
    s.text(70, 284, "Kai · an eighth · around 9 p.m.", 24, TEXT)
    s.text(70, 318, "Bags made today: 2", 20, FAINT)
    # Grab size by the hand.
    s.rect(1220, 40, 420, 150, PANEL, "none", 14, opacity=OVER_ROOM)
    s.text(1250, 86, "Grab", 20, DIM, 700)
    for i, (lbl, on) in enumerate([("Handful", False), ("Pinch", True), ("Crumb", False)]):
        s.rect(1250 + i * 125, 104, 115, 56, "#2a2e35", FOCUS if on else "#5c636e", 10, 4 if on else 2)
        s.text(1307 + i * 125, 140, lbl, 20, TEXT if on else DIM, 600, "middle")
    # Controls strip.
    s.rect(160, 970, 1600, 70, PANEL, "none", 14, opacity=OVER_ROOM)
    x = s.hint(190, 988, ["LMB"], "Add", ["RT"], 22)
    x = s.hint(x, 988, ["RMB"], "Take back", ["LT"], 22)
    x = s.hint(x, 988, ["Wheel"], "Grab size", ["LB", "RB"], 22)
    x = s.hint(x, 988, ["Hold F"], "Seal bag", ["Hold A"], 22)
    s.hint(x, 988, ["Esc"], "Step away", ["B"], 22)
    s.circle(W / 2, 640, 5, TEXT, opacity=0.8)
    s.callout(1, 1180, 470, (1120, 530))
    s.callout(2, 690, 132)
    s.callout(3, 690, 250)
    s.callout(4, 1680, 116)
    s.callout(5, 1800, 1004)
    s.callout(6, 1300, 940)
    s.callout(7, 1790, 520)
    s.callout(8, 640, 470)
    s.callout(9, 1000, 880, (970, 760))
    s.note("The scale's display is in the world, on the scale itself. It shows the server's reading: the true grams rounded to the scale's step (ScaleStepGrams 0.1 on the pocket scale in DT_Equipment).")
    s.note("Bag size: the rows of DT_PackageSizes up to this version (Gram, Eighth, Quarter), with DisplayName and Grams. Keys 1 to 3, or D-pad left and right.")
    s.note("Orders to fill: accepted orders from the economy view, so the player knows what to make. Bags are made by size, then handed to whoever ordered that size.")
    s.note("Grab size: handful, pinch or crumb, from DT_CraftRules (1 g, 0.3 g and 0.04 g on average, each varying by half). The wheel or LB and RB change it.")
    s.note("Controls strip: always shown in this view, because the station has more buttons than the room. It uses the glyphs of the last device used.")
    s.note("Seal is a hold of about half a second, so a stray click never seals a bag. The first seal of a harvest opens Name your product.")
    s.note("Sealed bags appear on the table with their label: the product name and the size. Nothing says whether a bag is exact, light or heavy; the player finds out at the door or from Nadia's text, as the design intends.")
    s.note("Trim tray: the buds left are seen, not counted. The tray empties as you work, and the day's summary gives the weight left.")
    s.note("Pan: buds on it are still part of their batch until the bag is sealed. Take back returns them to the tray.")
    return s


def name_product():
    s = Screen("v1-05-name-product", "5.", "Name your product", "Version 1", "WBP_NameProduct")
    s.rect(0, 380, W, 700, "#4a4f58")
    s.world(760, 420, 420, 420, "Pocket scale")
    s.dim(0.6)
    cx = W / 2
    s.rect(cx - 520, 150, 1040, 760, PANEL, "#3a3f47", 20, 2)
    s.para(cx - 450, 240, "Name your product. It goes on every bag, and customers will ask for it by name.", 32, 900, TEXT, 600)
    s.rect(cx - 450, 360, 900, 90, "#20242b", FOCUS, 12, 4)
    s.text(cx - 420, 420, "Kevin", 40, TEXT, 600)
    s.rect(cx - 420 + text_width("Kevin", 40, 600) * 0.92 + 6, 380, 3, 50, TEXT)
    s.text(cx + 430, 485, "5 / 24", 20, FAINT, anchor="end")
    s.text(cx - 450, 485, "Letters, numbers, spaces and - ' only", 20, FAINT)
    # Live bag label.
    s.rect(cx - 450, 530, 380, 200, "#d8dde4", "#8f98a5", 12)
    s.rect(cx - 420, 610, 320, 96, PAPER, "none", 8)
    s.text(cx - 260, 656, "Kevin", 40, INK, 400, "middle", HAND)
    s.text(cx - 260, 692, "a quarter", 28, INK, anchor="middle", family=HAND)
    s.text(cx - 260, 580, "Label preview", 20, "#4b5059", anchor="middle")
    s.text(cx - 30, 580, "That name belongs to somebody else.", 22, BAD)
    s.text(cx - 30, 612, "Pick one that's yours.", 22, BAD)
    s.text(cx - 30, 650, "(shown only when the server refuses a name)", 20, FAINT, italic=True)
    s.button(cx - 450, 780, 360, 80, "Suggest a name", size=26)
    s.button(cx + 90, 780, 360, 80, "Done", focused=True)
    s.hint(cx - 450, 868, ["Enter"], "Done", ["A"], 20)
    s.hint(cx - 160, 868, ["Tab"], "Suggest", ["Y"], 20)
    s.callout(1, cx + 560, 260)
    s.callout(2, cx + 560, 405)
    s.callout(3, cx + 560, 485)
    s.callout(4, cx - 500, 640)
    s.callout(5, cx + 560, 600)
    s.callout(6, cx - 500, 820)
    s.callout(7, cx + 560, 820)
    s.note("The prompt is Narrator_NamePrompt_01 in DT_Barks (Channel Prompt). It opens once, the first time a harvest is bagged, and the bagging waits behind it.")
    s.note("The text box starts focused, so typing works straight away. On a Steam Deck, Steam's own keyboard opens with Steam + X.")
    s.note("Length and allowed characters: 24 characters is a suggested limit. It belongs in a data table with feature 10, not in the widget.")
    s.note("The label preview updates as you type, using the bag size being made. It is the same label widget the bags in the world use.")
    s.note("Refusals come from the server's block-list check (real brands and so on) and show Narrator_NameRefused_01. The widget never decides on its own.")
    s.note("Suggest a name fills the box from a small table of invented words, so controller players and stuck players have a way through.")
    s.note("Done sends the name to the server. The name then fills {ProductName} in every order text and label. It can't be changed in version one.")
    return s


def door():
    s = Screen("v1-06-door", "6.", "At the door, through the chain", "Version 1", "WBP_DoorChoices · WBP_Captions")
    s.world(560, 0, 800, 1080, "Front door, open to the chain")
    s.rect(820, 0, 280, 1080, "#23262c")
    s.world(860, 180, 200, 560, "Lenny")
    s.circle(960, 270, 60, "#5a606a", WORLD_LINE)
    s.line(780, 380, 1140, 380, "#c9ced6", 6, dash="16 8")
    s.text(800, 365, "chain", 18, WORLD_LABEL, italic=True)
    s.world(1460, 760, 300, 260, "Held bag: Kevin, 7 g")
    # Choices.
    s.rect(560, 620, 800, 220, PANEL, "none", 16, opacity=OVER_ROOM)
    s.text(600, 664, "Lenny offers $62 for the quarter.", 24, DIM)
    s.button(600, 684, 350, 120, "Hold your price", focused=True, sub="$70 · may walk away")
    s.button(970, 684, 350, 120, "Meet in the middle", sub="$66 · a sure sale")
    s.text(600, 832, "1", 20, FAINT)
    s.text(970, 832, "2", 20, FAINT)
    # Caption.
    s.rect(360, 880, 1200, 140, PANEL, "none", 14, opacity=CAPTION_BOX)
    s.text(400, 926, "LENNY", 22, FOCUS, 700)
    s.para(400, 962, "Would you take $62? I found a coupon. It's for soup, but it's the spirit of the thing.", 28, 1120)
    s.callout(1, 320, 940)
    s.callout(2, 1800, 800)
    s.callout(3, 1400, 660)
    s.callout(4, 1400, 760)
    s.callout(5, 520, 740)
    s.callout(6, 1140, 300)
    s.note("Door lines are captions with the speaker's name: DT_Barks lines with Channel Door (DoorHello, Haggle, Thanks, LightBag and the rest), and the FirstDoor scenes on a first visit. Always on in version one.")
    s.note("Handing over is a world action, not a button: hold a bag, look at the gap and press LMB (gamepad RT). That asks the server to OfferBag with the bag's true grams.")
    s.note("Choices show only while the order is Haggling. The offer is OfferUSD ({OfferPrice}); the two buttons show AskUSD and MiddleUSD from the order.")
    s.note("The sub-lines are plain consequences, so the choice is a judgement, not a guess about what the buttons mean.")
    s.note("Mouse, keys 1 and 2, or D-pad and A. The mouse cursor shows only while choices are up, and the camera stops turning.")
    s.note("E on the door closes it, which sends the customer away (SendAway). Nobody waits forever: an ignored knock gives up on its own.")
    return s


def note_and_jar():
    s = Screen("v1-07-note-and-jar", "7.", "Reading a note, counting the jar", "Version 1", "WBP_NoteView · WBP_Captions")
    s.world(0, 0, W, H, "The fridge, close up")
    s.dim(0.55)
    s.rect(560, 90, 800, 760, PAPER, "#bdb39f", 6, 2)
    lines = ["WELCOME TO THE HALCYON.", "RENT IS $160 CASH EVERY", "SUNDAY.", "", "NO PETS.", "NO GUESTS AFTER 10.",
             "NO HOT PLATES.", "", "THE HOT PLATE IS FINE.", "", "-MGMT"]
    for i, ln in enumerate(lines):
        s.text(640, 190 + i * 56, ln, 40, INK, 700, family=MONO)
    s.rect(660, 890, 600, 56, PANEL, "none", 10, opacity=OVER_ROOM)
    s.hint(700, 901, ["E"], "Put it back", ["B"], 22)
    s.hint(990, 901, ["Wheel"], "Scroll", ["L stick"], 22)
    # Inset: counting the jar.
    s.rect(1440, 600, 440, 400, "#1b1e24", NOTE, 12, 2, dash="8 6")
    s.text(1460, 632, "Inset: hold E on the cash jar", 20, NOTE, 700)
    s.world(1580, 660, 160, 180, "Cash jar")
    s.rect(1596, 760, 128, 74, MONEY, "none", 8, opacity=0.6)
    s.rect(1460, 880, 400, 90, PANEL, "none", 10, opacity=CAPTION_BOX)
    s.text(1660, 935, "You count it: $161.", 28, TEXT, anchor="middle", italic=True)
    s.callout(1, 520, 140)
    s.callout(2, 520, 900)
    s.callout(3, 1410, 700)
    s.callout(4, 1410, 925)
    s.note("Paper notes (Channel Note in DT_StoryScenes), such as Pruitt_Welcome. The words fill in {Rent} and {RentDay}. Big type, because paper has no zoom.")
    s.note("Reading a note stops movement. E (gamepad B) puts it back. Long notes scroll.")
    s.note("The jar's fill level follows CashUSD in the economy view. One jar mesh with a fill height is enough in version one.")
    s.note("Holding E counts the cash: a caption with the exact amount for a few seconds. The amount on screen comes only from the server's view.")
    return s


def day_summary():
    s = Screen("v1-08-day-summary", "8.", "End of the day", "Version 1", "WBP_DaySummary")
    s.rect(0, 0, W, H, "#0d0e10")
    s.text(160, 150, "Thursday · Day 4", 30, DIM, 600)
    s.text(160, 230, "End of the day", 64, TEXT, 700)
    s.para(160, 300, "Good day. The cash jar is heavier and the hallway is quieter than you deserve.", 34, 1400, TEXT, italic=True)
    s.para(160, 352, "The soil's gone pale and the leaves are hanging. Somebody's thirsty.", 34, 1400, TEXT, italic=True)
    # Money.
    s.rect(160, 400, 760, 400, "#17191d", "#2a2e35", 16)
    s.text(200, 450, "Money", 24, DIM, 700)
    for i, (k, v, c) in enumerate([("In", "+$101", GOOD), ("Out", "$0", TEXT), ("In the jar", "$161", TEXT)]):
        s.text(200, 520 + i * 70, k, 30, TEXT)
        s.text(880, 520 + i * 70, v, 34, c, 700, "end")
    s.line(200, 680, 880, 680, "#2a2e35")
    s.text(200, 730, "Rent $160 is due in 3 days, on Sunday", 26, TEXT)
    for i in range(7):
        s.circle(212 + i * 40, 768, 16 if i == 6 else 12, FOCUS if i == 6 else ("#5c636e" if i > 3 else "#2a2e35"))
    s.text(212 + 6 * 40, 776, "$", 22, INK, 700, "middle")
    s.circle(212 + 3 * 40, 768, 17, "none", TEXT, 2)
    # Product and customers.
    s.rect(1000, 400, 760, 400, "#17191d", "#2a2e35", 16)
    s.text(1040, 450, "Product", 24, DIM, 700)
    for i, (k, v) in enumerate([("Bags sold", "2 · 10.5 g"), ("Bags on the table", "1"), ("Buds on the tray", "6.2 g"),
                                ("Orders", "3"), ("Customers lost", "1")]):
        s.text(1040, 520 + i * 56, k, 28, TEXT)
        s.text(1720, 520 + i * 56, v, 30, TEXT, 700, "end")
    s.rect(160, 860, 1600, 2, "#2a2e35")
    s.text(160, 940, "✓ Saved", 26, GOOD, 600)
    s.button(1140, 890, 300, 90, "Wake up", focused=True)
    s.button(1460, 890, 300, 90, "Save and quit")
    s.callout(1, 120, 288)
    s.callout(2, 120, 342)
    s.callout(3, 120, 520)
    s.callout(4, 120, 740)
    s.callout(5, 1800, 520)
    s.callout(6, 120, 930)
    s.callout(7, 1800, 935)
    s.note("The money line, from DT_Barks by priority: RentTomorrow (or RentTomorrowCovered), RentPaid, Shorted, NoSales, GoodDay, and FirstDay on day 1. Version 2 adds CloseCall, HighHeat and RentLate.")
    s.note("The plant line, only when something is wrong with the plant or it's ready, most urgent first: PlantDied, NothingPlanted, PlantReady, Burned, Soggy, Thirsty, Stretching.")
    s.note("Money: MoneyInUSD, MoneyOutUSD and CashAtEndUSD from LastDay in the economy view. The day's rent shows here as money out.")
    s.note("Rent: RentUSD and DaysUntilRent. The seven dots are the week: the ringed one is today, and the bigger amber one with a $ is rent day, so it reads without color.")
    s.note("Product: BagsSold and GramsSold from the summary, bags left from the bag count, buds left from the tray's batch weight. Orders is OrdersTexted; lost is CustomersLost.")
    s.note("Saved appears once the save system finishes the night's snapshot. Until then Wake up waits, so quitting can never lose the day.")
    s.note("Wake up (Enter, Space or A) starts the morning. Save and quit goes to the title screen.")
    return s


def title_menu():
    s = Screen("v1-09-title", "9.", "Title screen", "Version 1", "WBP_TitleMenu")
    s.world(0, 0, W, H, "The studio at night, from the doorway (a camera in L_Studio)")
    s.rect(0, 0, 820, H, "#0d0e10", opacity=OVER_ROOM)
    s.text(120, 260, "FELONIOUS", 96, TEXT, 800)
    s.text(120, 360, "ACTIVITY", 96, TEXT, 800)
    s.text(120, 420, "Suspected of everything. Convicted of nothing.", 26, DIM, italic=True)
    s.button(120, 500, 520, 96, "Continue", focused=True, sub="Day 4 · $161 in the jar")
    s.button(120, 616, 520, 80, "New run")
    s.button(120, 716, 520, 80, "Settings")
    s.button(120, 816, 520, 80, "Quit")
    s.rect(W - 220, H - 78, 180, 46, PANEL, "none", 10, opacity=OVER_ROOM)
    s.text(W - 54, H - 48, "0.1.0 prototype", 20, DIM, anchor="end")
    # Overwrite confirm.
    s.rect(1040, 300, 760, 360, "#1b1e24", NOTE, 16, 2, dash="8 6")
    s.text(1070, 340, "Inset: New run with a save", 20, NOTE, 700)
    s.para(1080, 400, "Start over? Your run on day 4 will be deleted.", 30, 680, TEXT, 600)
    s.button(1080, 520, 320, 84, "Start over")
    s.button(1430, 520, 320, 84, "Keep my run", focused=True)
    s.callout(1, 680, 548)
    s.callout(2, 680, 656)
    s.callout(3, 680, 756)
    s.callout(4, 1000, 380)
    s.callout(5, W - 260, H - 50)
    s.note("Continue shows only when a save exists, with its day and cash read from the save. It is focused first, so Enter or A carries on.")
    s.note("New run starts the VersionOne preset from DT_GameRules. Version one has one save and no slots.")
    s.note("Settings opens the same settings screen as the pause menu.")
    s.note("With a save, New run asks first. The safe choice is focused, so a double press can't delete a run.")
    s.note("The build number, from the project settings. A feedback button joins it in version 6.")
    return s


def pause_menu():
    s = Screen("v1-10-pause", "10.", "Pause", "Version 1", "WBP_PauseMenu")
    s.world(0, 0, W, H, "The room, frozen")
    s.dim(0.65)
    s.rect(120, 100, 560, 620, "#17191d", "#2a2e35", 16)
    s.text(160, 200, "Paused", 64, TEXT, 700)
    s.text(160, 250, "Thursday · Day 4 · 7:42 PM", 26, DIM)
    s.button(160, 310, 480, 84, "Resume", focused=True)
    s.button(160, 410, 480, 84, "Settings")
    s.button(160, 510, 480, 84, "Quit to title")
    s.text(160, 640, "Your run is saved as you play.", 22, DIM)
    s.rect(900, 160, 860, 760, "#17191d", "#2a2e35", 16)
    s.text(940, 214, "Controls", 28, TEXT, 700)
    rows = [("Move", ["W", "A", "S", "D"], ["L stick"]), ("Look", ["Mouse"], ["R stick"]),
            ("Pick up, open, put down", ["E"], ["X"]), ("Use what you hold", ["LMB"], ["RT"]),
            ("Raise or lower the lamp", ["Wheel"], ["D-pad"]), ("Sleep (on the mattress)", ["Hold E"], ["Hold X"]),
            ("Pause", ["Esc"], ["Menu"])]
    for i, (verb, k, p) in enumerate(rows):
        y = 260 + i * 86
        s.text(940, y + 26, verb, 24, TEXT)
        cx = 1400
        for kk in k:
            cx += s.key(cx, y, kk) + 6
        cx += 14
        for pp in p:
            cx += s.key(cx, y, pp, pad=True) + 6
    s.callout(1, 120, 350)
    s.callout(2, 120, 640)
    s.callout(3, 1800, 300)
    s.callout(4, 680, 200)
    s.note("Esc or the gamepad Menu button. In solo the world stops. With two players the world keeps running, as in any co-op game, and the menu says so.")
    s.note("No Save button: the save records changes as they happen (see Plugins/FeloniousSim/Saving.md), so quitting keeps the run.")
    s.note("A controls card, so fun-check testers can help themselves without being told. It lists only version one's actions.")
    s.note("The time line shows where the run stands, since the room's clock is out of sight behind the menu.")
    return s


def setting_rows(tab, version):
    """The rows one tab shows, straight from the settings tables."""
    ui = ROOT / "Data" / "UI"
    with (ui / "DT_Settings.csv").open(encoding="utf-8", newline="") as f:
        rows = [r for r in csv.DictReader(f) if r["Tab"] == tab and int(r["Version"]) <= version]
    with (ui / "DT_SettingOptions.csv").open(encoding="utf-8", newline="") as f:
        options = [r for r in csv.DictReader(f) if int(r["Version"]) <= version]
    for r in rows:
        r["Options"] = [o for o in options if o["Setting"] == r["Name"]]
    return rows


def settings():
    s = Screen("v1-11-settings", "11.", "Settings", "Version 1", "WBP_Settings")
    s.rect(0, 0, W, H, "#0d0e10")
    s.text(120, 130, "Settings", 56, TEXT, 700)
    tabs = ["Controls", "Sound", "Display", "Captions"]
    for i, t in enumerate(tabs):
        on = i == 0
        s.rect(120, 190 + i * 90, 360, 74, "#2a2e35" if on else "none", FOCUS if on else "#2a2e35", 10, 4 if on else 2)
        s.text(150, 237 + i * 90, t, 28, TEXT if on else DIM, 600)
    s.hint(120, 600, ["Q", "E"], "Switch tab", ["LB", "RB"], 20)
    rows = setting_rows("Controls", 1)
    units = {"Times": "{:.1f}×", "Degrees": "{:.0f}°", "Percent": "{:.0f}%", "None": "{:g}"}
    for i, row in enumerate(rows):
        y = 190 + i * 100
        focused = i == 0
        s.rect(560, y, 1240, 84, "#17191d", FOCUS if focused else "#2a2e35", 12, 4 if focused else 2)
        s.text(600, y + 52, row["DisplayName"], 28, TEXT)
        if row["Kind"] == "Slider":
            low, high, now = (float(row[c]) for c in ("MinValue", "MaxValue", "DefaultValue"))
            at = 1200 + 440 * (now - low) / (high - low)
            s.rect(1200, y + 38, 440, 8, "#3a3f47", "none", 4)
            s.rect(1200, y + 38, at - 1200, 8, DIM, "none", 4)
            s.circle(at, y + 42, 16, TEXT)
            s.text(1760, y + 52, units[row["Unit"]].format(now), 26, TEXT, 600, "end")
        else:
            words = "On" if row["DefaultValue"] == "True" else "Off"
            for option in row["Options"]:
                if option["Value"] == row["DefaultValue"]:
                    words = option["DisplayName"]
            s.text(1760, y + 52, f"‹   {words}   ›", 26, TEXT, 600, "end")
    s.text(560, 850, rows[0]["Help"], 26, DIM)
    s.rect(560, 880, 1240, 2, "#2a2e35")
    s.button(1240, 920, 260, 80, "Defaults")
    s.button(1540, 920, 260, 80, "Back")
    s.hint(560, 943, ["Esc"], "Back", ["B"], 20)
    s.callout(1, 80, 360)
    s.callout(2, 1850, 232)
    s.callout(3, 1850, 532)
    s.callout(4, 1850, 632)
    s.callout(5, 520, 842)
    s.callout(6, 1850, 960)
    s.note("Four tabs in version one, and every row comes from DT_Settings: Controls (shown), Sound, Display and Captions. A new setting is a new table row plus the one place that applies it.")
    s.note("Every change applies at once so it can be felt. Window and resolution changes, which can break the picture, ask to keep or undo within 10 seconds.")
    s.note("Camera movement: Reduced cuts to close-ups instead of gliding, and turns off any sway or shake, for players who get motion sick.")
    s.note("Hold to use: Press on and off makes long holds (pouring, trimming) press to start and press to stop, and safety holds (seal, sleep) a press then a second press to confirm.")
    s.note("One line of help for the row that has focus, from the table's Help column.")
    s.note("Back saves. Display settings use Unreal's Game User Settings; the rest go in a small settings save of their own, never in the run's save.")
    return s


def evicted_plain():
    s = Screen("v1-12-evicted", "12.", "The plain eviction screen", "Version 1", "WBP_EndCard")
    s.rect(0, 0, W, H, "#000")
    s.text(W / 2, 400, "EVICTED.", 120, TEXT, 800, "middle")
    s.para(W / 2, 500, "Rent was due and the jar came up short. The Halcyon already has a new tenant.", 34, 1100,
           DIM, anchor="middle")
    s.button(W / 2 - 330, 720, 300, 90, "Start over", focused=True)
    s.button(W / 2 + 30, 720, 300, 90, "Quit to title")
    s.callout(1, W / 2 - 360, 380)
    s.callout(2, W / 2 + 560, 520)
    s.callout(3, W / 2 - 370, 765)
    s.note("The heading and line are Narrator_EvictedPlain_01 (Channel Ending). The same WBP_EndCard later shows every ending's card rows from DT_StoryScenes.")
    s.note("It opens when the economy view says bEvicted, or on its Evicted event. No numbers in version one: the full card with days survived comes in version 6.")
    s.note("Start over deletes the save (Delete Save) and starts a new run. Quit to title also deletes it, since an evicted run can't continue.")
    return s


# ---------------------------------------------------------------------------
# Sketches for versions 2, 3 and later
# ---------------------------------------------------------------------------

def v2_peephole():
    s = Screen("v2-01-peephole-and-hiding", "V2.1", "The peephole and the knock you can't ignore", "Version 2 sketch", "post-process · WBP_Captions")
    s.rect(0, 0, W, H, "#000")
    s.circle(W / 2, H / 2 - 40, 420, "#3f454e", "#6f7784", 6)
    s.circle(W / 2, H / 2 - 40, 300, "#4b525c", "none")
    s.world(W / 2 - 120, 260, 240, 500, "Deputy Coombs")
    s.rect(W / 2 - 480, 900, 960, 60, PANEL, "none", 10, opacity=CAPTION_BOX)
    s.text(W / 2, 938, "DEPUTY COOMBS  Corvale County Sheriff's Office. We had a call about an odor...", 22, TEXT, anchor="middle")
    s.rect(W / 2 - 300, 975, 600, 56, PANEL, "none", 10, opacity=OVER_ROOM)
    s.hint(W / 2 - 270, 986, ["E"], "Open to the chain", ["X"], 22)
    s.hint(W / 2 + 70, 986, ["Esc"], "Step back", ["B"], 22)
    s.rect(1460, 80, 420, 330, "#1b1e24", NOTE, 12, 2, dash="8 6")
    s.text(1480, 112, "Assist setting only", 20, NOTE, 700)
    s.circle(1670, 250, 90, "none", "#3a3f47", 14)
    s.circle(1670, 250, 90, "none", FOCUS, 14, dash="400 166")
    s.text(1670, 262, "0:21", 36, TEXT, 700, "middle")
    s.text(1670, 380, "Time to hide", 22, DIM, anchor="middle")
    s.callout(1, W / 2 - 470, 200)
    s.callout(2, W / 2 + 520, 930)
    s.callout(3, 1420, 250)
    s.callout(4, W / 2 - 340, 1004)
    s.note("The peephole (#272) is a camera with a fisheye and a round mask: a post-process material, no widget. Doreen, a regular or a deputy shows up as who they are.")
    s.note("Thirty seconds to hide (#273) runs on the knocks themselves: they get louder and the Deputy_Knock lines (DT_StoryScenes) play as captions. No countdown on screen by default.")
    s.note("An Assist setting (later, with difficulty presets #218) can show a countdown ring, for players who want the number.")
    s.note("The same two prompts as any door. Opening to the chain with the grow in view is how the caught ending starts.")
    return s


def v2_summary():
    s = Screen("v2-02-summary-heat", "V2.2", "End of the day, with heat and close calls", "Version 2 sketch", "WBP_DaySummary")
    s.rect(0, 0, W, H, "#0d0e10")
    s.text(160, 150, "Saturday · Day 6", 30, DIM, 600)
    s.text(160, 230, "End of the day", 64, TEXT, 700)
    s.para(160, 310, "You made money. You also made an impression. Neighbors remember impressions.", 34, 1200, TEXT, italic=True)
    s.rect(160, 400, 500, 420, "#17191d", "#2a2e35", 16)
    s.text(200, 450, "Money", 24, DIM, 700)
    for i, (k, v) in enumerate([("In", "+$142"), ("Out", "−$9"), ("In the jar", "$118")]):
        s.text(200, 520 + i * 70, k, 28, TEXT)
        s.text(620, 520 + i * 70, v, 30, TEXT, 700, "end")
    s.text(200, 740, "Electric bill $9 · up 40%", 22, DIM)
    s.rect(700, 400, 500, 420, "#17191d", "#2a2e35", 16)
    s.text(740, 450, "The building", 24, DIM, 700)
    s.text(740, 530, "People are talking", 40, BAD, 700)
    s.text(740, 575, "▲ from Noticed yesterday", 22, DIM)
    s.text(740, 650, "Visitors today: 4", 26, TEXT)
    s.text(740, 700, "Late visitors: 1", 26, TEXT)
    s.rect(1240, 400, 520, 420, "#17191d", "#2a2e35", 16)
    s.text(1280, 450, "What got noticed", 24, DIM, 700)
    for i, ln in enumerate(["10:40 PM  A visitor late at night",
                            "8:15 PM  Too many visitors",
                            "3:00 PM  Smell in the hallway"]):
        s.text(1280, 510 + i * 56, ln, 24, TEXT)
    s.line(1280, 680, 1720, 680, "#2a2e35")
    s.text(1280, 726, "Close call", 22, BAD, 700)
    s.text(1280, 764, "9:40 PM  A patrol car slowed outside", 24, TEXT)
    s.text(160, 940, "✓ Saved", 26, GOOD, 600)
    s.button(1140, 890, 300, 90, "Wake up", focused=True)
    s.button(1460, 890, 300, 90, "Save and quit")
    s.callout(1, 940, 380)
    s.callout(2, 1500, 380)
    s.callout(3, 400, 380)
    s.note("Heat shows as words, never a number: the DisplayName of the band in DT_HeatLevels (Calm, Noticed, People are talking, Watched...), with which way it moved since yesterday.")
    s.note("What got noticed: the day's heat events with a time, in the DisplayName words of DT_HeatEvents. Close calls, such as a patrol slowing (#217), sit apart. Together they let a caught player say what gave them away.")
    s.note("The electric bill (#234) joins money out, with how much it climbed. Otherwise the screen is version one's.")
    return s


def v2_caught():
    s = Screen("v2-03-caught-card", "V2.3", "The caught ending card", "Version 2 sketch", "WBP_EndCard")
    s.rect(0, 0, W, H, "#000")
    s.text(W / 2, 250, "CAUGHT", 120, TEXT, 800, "middle")
    y = s.para(W / 2, 360, "A first offense and a small amount. A court date, a fine, and a record that follows you to every job application.", 32, 1200, DIM, anchor="middle")
    s.rect(W / 2 - 600, y + 30, 1200, 210, "#17191d", BAD, 16, 2)
    s.text(W / 2 - 560, y + 84, "What gave you away", 24, BAD, 700)
    s.text(W / 2 - 560, y + 134, "·  Smell in the hallway", 28, TEXT)
    s.text(W / 2 - 560, y + 184, "·  Too many visitors", 28, TEXT)
    s.para(W / 2, y + 310, "In the full game, getting caught opens a new chapter. In this demo, it's a restart.", 26, 1200, DIM, anchor="middle")
    s.button(W / 2 - 330, y + 380, 300, 90, "Try again?", focused=True)
    s.button(W / 2 + 30, y + 380, 300, 90, "Quit to title")
    s.callout(1, W / 2 - 640, y + 130)
    s.callout(2, W / 2 - 360, y + 420)
    s.note("{CaughtReasons}: the two or three heat events that counted most, from the heat system, worded from DT_HeatEvents. This is version 2's done-when test.")
    s.note("The rows are End_Caught_Card in DT_StoryScenes, shown one after another by the same WBP_EndCard as the eviction screen.")
    return s


def v3_phone():
    s = Screen("v3-01-phone-apps", "V3.1", "Phone apps: voicemail, calendar and goals", "Version 3 sketch", "three new WBP_Phone pages")
    s.dim(0.4)
    for col, title in enumerate(["Voicemail", "Calendar", "Goals"]):
        px, py, pw, ph = s.phone(120 + col * 600, 60, 480, 940)
        s.status_bar(px, py, pw, "8:15 PM", "Sat · Day 6")
        s.text(px + 34, py + 110, "‹  " + title, 30, TEXT, 700)
        s.line(px, py + 134, px + pw, py + 134, "#2a2e35", 2)
        if col == 0:
            for i, (who, when, dur) in enumerate([("Mom", "Today 6:02 PM", "0:41"), ("Lenny", "Yesterday", "0:18"), ("Mom", "Day 1", "0:35")]):
                y = py + 170 + i * 110
                s.circle(px + 60, y + 30, 26, "#2a2e35", FOCUS if i == 0 else "#5c636e", 3)
                s.text(px + 60, y + 39, "▶", 22, TEXT, anchor="middle")
                s.text(px + 104, y + 26, who, 26, TEXT, 700)
                s.text(px + 104, y + 58, when + " · " + dur, 20, DIM)
            s.rect(px + 24, py + 520, pw - 48, 300, "#20242b", "none", 16)
            s.para(px + 44, py + 560, "Hi, it's me. Good news, the shoulder's healing. Bad news, the hospital sent a bill with a number on it I had to sit down for.", 21, pw - 100, TEXT)
            s.text(px + 44, py + 800, "Transcript, as it plays", 20, FAINT, italic=True)
        elif col == 1:
            days = ["M", "T", "W", "T", "F", "S", "S"]
            for i, d in enumerate(days):
                x = px + 40 + i * 58
                s.text(x + 20, py + 180, d, 20, DIM, 700, "middle")
                s.rect(x, py + 196, 44, 44, FOCUS if i == 5 else "#2a2e35", "none", 8)
                s.text(x + 22, py + 226, str(i + 1), 20, INK if i == 5 else TEXT, 700, "middle")
            for i, ln in enumerate(["Sun  Rent $160", "Fri  Lenny and Nadia get paid", "Wed  Kai gets paid",
                                    "Today 8-10 PM  Kai's window", "Mon  Inspection"]):
                s.text(px + 40, py + 320 + i * 60, ln, 22, TEXT)
        else:
            for i, (g, done) in enumerate([("Make your first sale", True), ("Pay $160 rent by Sunday", False),
                                           ("Water the plant", False)]):
                y = py + 190 + i * 90
                s.rect(px + 40, y - 30, 40, 40, GOOD if done else "none", GOOD if done else DIM, 8, 3)
                if done:
                    s.text(px + 60, y, "✓", 28, INK, 700, "middle")
                s.text(px + 100, y, g, 24, FAINT if done else TEXT)
            s.para(px + 40, py + 520, "Short goals for a 30-minute session (#220). Lines are the Narrator Goal rows in DT_Barks.", 20, pw - 80, DIM, italic=True)
    s.callout(1, 360, 30)
    s.callout(2, 960, 30)
    s.callout(3, 1560, 30)
    s.note("Voicemail (#297): the Voicemail channel of DT_StoryScenes and DT_Barks. Played as audio when voices exist; the transcript always shows, line by line.")
    s.note("Calendar (#303): rent day from DT_Bills, customers' PayDay from DT_Customers, and meeting windows (#101) from accepted orders. Events like the inspection join in version 2's content.")
    s.note("Goals (#220): three short goals at a time, ticked by the same events the story listens to. The guided first hour (#217) runs through Plumber's texts in the Texts app.")
    return s


def v3_notebook():
    s = Screen("v3-02-notebook-and-cash", "V3.2", "The notebook and counting cash", "Version 3 sketch", "WBP_Notebook · WBP_CashCount")
    s.world(0, 0, W, H, "The table, close up")
    s.dim(0.45)
    s.rect(160, 100, 1000, 800, PAPER, "#bdb39f", 8, 2)
    s.line(660, 100, 660, 900, "#c9bfa8", 3)
    s.text(200, 170, "Who owes what", 34, INK, 700, family=HAND)
    for i, ln in enumerate(["Lenny  $30  since Tue", "Lenny  $20  Thu", "Kai  paid back  Wed"]):
        s.text(200, 250 + i * 70, ln, 28, INK, family=HAND)
        s.line(200, 266 + i * 70, 620, 266 + i * 70, "#c9bfa8", 1)
    s.text(700, 170, "Regulars", 34, INK, 700, family=HAND)
    for i, ln in enumerate(["Nadia  weighs everything", "Kai  brings people", "Tobes  ???"]):
        s.text(700, 250 + i * 70, ln, 28, INK, family=HAND)
    s.text(660, 870, "Evidence if found", 20, BAD, anchor="middle", italic=True)
    s.rect(1240, 160, 600, 640, "#1b1e24", NOTE, 12, 2, dash="8 6")
    s.text(1260, 194, "Counting at the door (#69)", 20, NOTE, 700)
    for i in range(5):
        s.rect(1320 + i * 60, 280 + i * 18, 220, 110, "#9fb59a", "#4d6149", 6, 2)
    s.rect(1320 + 4 * 60, 280 + 4 * 18, 220, 110, "#b9a98f", BAD, 6, 4)
    s.text(1540, 560, "$40 of $70", 44, TEXT, 700, "middle")
    s.text(1540, 610, "One feels wrong", 24, BAD, anchor="middle", italic=True)
    s.hint(1270, 700, ["LMB"], "Next bill", ["A"], 20)
    s.hint(1270, 744, ["RMB"], "Look closer", ["Y"], 20)
    s.callout(1, 120, 150)
    s.callout(2, 1200, 520)
    s.note("The ledger (#228) is a physical notebook on the table, opened like a note. It writes itself from credit and trust events, in a handwritten-style font. Found in a search, it is evidence.")
    s.note("Counting cash note by note (#69) at the door, with a fake bill (#179) to spot by looking closer. The total and the bills come from the server's sale.")
    return s


def later_menus():
    s = Screen("later-01-menus-grow", "L.1", "How the menus grow: versions 4 to 6 and stage 3", "Later sketch", "WBP_SaveSlots · WBP_EndCard")
    s.rect(0, 0, W, H, "#0d0e10")
    # Save slots.
    s.text(100, 120, "Save slots (#95, version 6)", 30, TEXT, 700)
    for i, (t, sub) in enumerate([("Slot 1 · Kevin", "Day 11 · $240 · Normal"), ("Slot 2 · empty", "New run"),
                                  ("Slot 3 · Rent Money", "Evicted on day 7")]):
        s.button(100, 160 + i * 120, 760, 100, t, focused=i == 0, sub=sub)
    s.text(100, 560, "Difficulty (#218)", 30, TEXT, 700)
    for i, t in enumerate(["Relaxed", "Normal", "Realistic"]):
        s.button(100 + i * 260, 590, 240, 80, t, focused=i == 1)
    s.text(100, 740, "Stage 3 co-op: Host, Join and a friend list", 26, LATER, italic=True)
    s.text(100, 790, "Settings: change keys, quality presets,", 26, LATER, italic=True)
    s.text(100, 830, "controller and language (#104, #219)", 26, LATER, italic=True)
    # Moved up card.
    s.rect(980, 100, 840, 880, "#17191d", "#2a2e35", 16)
    s.text(1400, 200, "MOVED UP", 72, TEXT, 800, "middle")
    s.para(1400, 270, "You paid every rent, cleared your debt and kept the door on the chain.", 26, 720, DIM, anchor="middle")
    for i, (k, v) in enumerate([("Days", "14"), ("Earned", "$1,240"), ("Bags sold", "41"), ("Close calls", "3")]):
        s.text(1080, 420 + i * 64, k, 28, TEXT)
        s.text(1720, 420 + i * 64, v, 30, TEXT, 700, "end")
    s.button(1080, 720, 640, 84, "Wishlist on Steam")
    s.button(1080, 820, 310, 84, "Send feedback")
    s.button(1410, 820, 310, 84, "Title screen", focused=True)
    s.callout(1, 900, 210)
    s.callout(2, 900, 630)
    s.callout(3, 1860, 480)
    s.callout(4, 1860, 760)
    s.note("Three save slots (#95), each showing its product name, day, cash and difficulty, read from the save's run info section.")
    s.note("Difficulty presets (#218) pick a DT_GameRules row. Settings gain a page for changing keys, quality presets, controller options and a language list; docs/settings-and-accessibility.md has the full list.")
    s.note("End-of-demo stats (#230) on the moved-up and evicted cards, from the run's totals. The closing scene (#278) plays before the card.")
    s.note("Wishlist (#306) only once the Steam page exists, and a feedback button (#305). Nothing here asks for an email or personal details.")
    return s


SCREENS = [room_hud, phone_messages, phone_price, scale_station, name_product, door, note_and_jar,
           day_summary, title_menu, pause_menu, settings, evicted_plain,
           v2_peephole, v2_summary, v2_caught, v3_phone, v3_notebook, later_menus]


def main():
    argparse.ArgumentParser(description="Draw the wireframes in docs/ui/wireframes/.").parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    wanted = set()
    for make in SCREENS:
        screen = make()
        path = OUT / f"{screen.slug}.svg"
        path.write_text(screen.svg(), encoding="utf-8")
        wanted.add(path.name)
        print(f"wrote {path.relative_to(OUT.parent.parent.parent)}")
    for old in OUT.glob("*.svg"):
        if old.name not in wanted:
            old.unlink()
            print(f"removed {old.name}, which no screen makes any more")


if __name__ == "__main__":
    main()
