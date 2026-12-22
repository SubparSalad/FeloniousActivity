#!/usr/bin/env python3
"""Draws the one-room demo's screens from the build tables in docs/guides/demo-screens/, and measures what doesn't fit.

The guides say which piece goes in which box, with every size and gap. This reads those same tables, makes a web
page with the same boxes inside boxes, puts the game's own words in, and asks a browser where each word ended up:
at the normal and the largest text size, on a 1920 x 1080 screen and at a Steam Deck's shape. It finds

  - words that are wider or taller than the box they're in
  - words on top of other words
  - a panel that covers another one, or runs off the screen

A web page isn't Unreal. The fonts and the sizes are the same, but look once more in the game.

Usage (works in fish and bash):
  python3 Tools/draw-screens.py                       stretched text: what another language would break
  python3 Tools/draw-screens.py english               the words as they are
  python3 Tools/draw-screens.py german                the machine draft of the first day (docs/translation.md)
  python3 Tools/draw-screens.py --pictures DIR        also save a picture of every screen in DIR

It needs Node.js with Playwright, and the fonts from Git LFS. Claude runs it after changing a guide, a size or a
line on a screen. It isn't part of Tools/check-repo.sh, because GitHub has neither.
"""

import argparse
import csv
import html
import importlib
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "Tools"))
stretch_text = importlib.import_module("stretch-text")
GUIDES = ROOT / "docs/guides/demo-screens"
FONTS = ROOT / "SourceArt/UI/Fonts"
SIZES = (1.0, 1.6)          # Text size: Normal and Largest (TextSize in Data/UI/DT_SettingOptions.csv)


# ------------------------------------------------------------------ the guides' build tables

PIECE = re.compile(r"^\s*\| (\d+) \| ([^|]+) \| ([^|]+) \| ([^|]+) \| (.*) \|\s*$")


def read_widgets():
    """Every widget the guides build: name -> its pieces, in order. The first piece is the root."""
    widgets = {}
    for path in [*sorted(GUIDES.glob("*.md")), ROOT / "docs/ui/screen-text.md"]:
        name = None
        for line in path.read_text(encoding="utf-8").splitlines():
            said = re.search(r"`(WBP_\w+)`", line)
            if said and (line.startswith("#") or re.search(r"make a widget|make `WBP|make it|named `WBP", line, re.I)):
                name = said[1]
            row = PIECE.match(line)
            if not row or not name or not re.search(r"`\w+`", row[4]):
                continue
            number, kind, onto, piece, settings = row.groups()
            if number == "1":
                widgets[name] = []
            widgets.setdefault(name, []).append(Piece(kind.strip(), re.sub(r"[`*]", "", onto).strip(),
                                                      re.search(r"`(\w+)`", piece)[1], settings.split("<br>")))
    return widgets


class Piece:
    def __init__(self, kind, onto, name, settings):
        self.kind, self.onto, self.name = kind, onto, name
        self.settings = [setting.strip() for setting in settings]

    def get(self, key, default=None):
        """**Role** Title -> "Title" """
        for setting in self.settings:
            found = re.match(rf"\*\*{key}\*\* ?`?(.*?)`?$", setting)
            if found:
                return found[1]
        return default

    def ticked(self, key):
        return any(setting.startswith(f"tick **{key}**") for setting in self.settings)

    def plain(self, start):
        """The setting that starts with these words, without its stars."""
        return next((s.replace("**", "") for s in self.settings if s.replace("**", "").startswith(start)), "")

    def side(self, key):
        """Which way it's aligned: Left, Center, Right, Top, Bottom or Fill."""
        found = re.search(r"(Left|Center|Right|Top|Bottom|Fill)$", self.plain(f"{key} Alignment "))
        return found[1] if found else "Fill"


def number(text, key, default=0.0):
    found = re.search(rf"\b{key} (-?[\d.]+)", text)
    return float(found[1]) if found else default


def gaps(text):
    """Padding 8, or Padding Left 12, Top 4 -> CSS's top, right, bottom, left"""
    text = text.split("Padding ", 1)[-1] if text else "0"
    if re.fullmatch(r"[\d.]+", text):
        return f"{text}px"
    return " ".join(f"{number(text, side):g}px" for side in ("Top", "Right", "Bottom", "Left"))


# ------------------------------------------------------------------ from pieces to a web page

TEXT_SIZE = {"Small": 20, "Body": 24, "Caption": 28, "Title": 40}
COLOR = {"Normal": "#f3f1ec", "Quiet": "#b9b7b1", "Faint": "#96948f", "Amber": "#f2b134", "Good": "#7fb6ff", "Bad": "#ff8a80",
         "Ink": "#22201c"}
CSS_SIDE = {"Left": "flex-start", "Top": "flex-start", "Center": "center", "Right": "flex-end", "Bottom": "flex-end",
            "Fill": "stretch"}
LIMIT = {"Width Override": "width", "Height Override": "height", "Min Desired Width": "min-width",
         "Min Desired Height": "min-height", "Max Desired Height": "max-height"}


def element(name, style, inside="", kind=""):
    return f'<div data-n="{html.escape(name)}" class="{kind}" style="{style}">{inside}</div>'


class Drawer:
    """Draws widgets in one language at one text size.

    A widget's parent, and the screens further down, hand it values by piece name: words for a text, None to hide
    a piece, "" to show one the guide starts hidden, a dict for the pieces inside another widget, and a list of
    drawn widgets for a box the code fills.
    """

    def __init__(self, widgets, language, scale):
        self.widgets, self.language, self.scale = widgets, language, scale

    def text(self, words, name, role="Body", color="Normal", big=0.0, bold=False, slanted=False, font="Inter", wrap=False,
             wrap_at=0.0, align="Left"):
        # Small text never grows past what Body starts at (docs/guides/demo-screens/shared-pieces.md).
        size = big or (24 if self.scale > 1 and role == "Small" else TEXT_SIZE[role]) * self.scale
        style = (f"font-family:{font},Inter;font-size:{size:g}px;line-height:1.21;color:{COLOR[color]};text-align:{align.lower()};"
                 f"font-weight:{700 if bold else 400};font-style:{'italic' if slanted else 'normal'};")
        if wrap_at:
            style += f"width:max-content;max-width:{wrap_at * self.scale:g}px;"
        elif not wrap:
            style += "white-space:nowrap;"
        return element(name, style, html.escape(words), "t")

    def piece_named(self, widget, name):
        return next(piece for piece in self.widgets[widget] if piece.name == name)

    def widget(self, name, values=None, path=""):
        pieces = self.widgets[name]
        return self.piece(pieces, pieces[0], None, values or {}, path or name)

    def piece(self, pieces, piece, parent, values, path):
        value, name = values.get(piece.name), f"{path}/{piece.name}"
        hidden = piece.get("Visibility", "").startswith(("Collapsed", "Hidden"))
        if value is None and (hidden or piece.name in values):
            return ""
        style = self.place(piece, parent)
        inside = "".join(self.piece(pieces, child, piece, values, path) for child in pieces[1:] if child.onto == piece.name)
        if isinstance(value, list):
            inside = "".join(value)
        kind = piece.kind
        if kind == "Canvas Panel":
            return element(name, style + "position:relative;width:100%;height:100%", inside, "canvas")
        if kind == "Vertical Box":
            return element(name, style + "display:flex;flex-direction:column", inside)
        if kind == "Horizontal Box":
            return element(name, style + "display:flex;flex-direction:row", inside)
        if kind == "Scroll Box":
            return element(name, style + "display:flex;flex-direction:column;overflow-y:auto;overflow-x:hidden", inside, "scroll")
        if kind == "Wrap Box":
            between = piece.plain("Inner Slot Padding")
            centered = "justify-content:center;" if any(s.startswith("**Content Layout") and s.endswith("Center")
                                                        for s in piece.settings) else ""
            return element(name, style + f"display:flex;flex-wrap:wrap;{centered}"
                                         f"gap:{number(between, 'Y'):g}px {number(between, 'X'):g}px", inside)
        if kind in ("Overlay", "Widget Switcher"):
            return element(name, style + "display:grid;grid-template-columns:minmax(0,1fr)", inside)
        if kind == "Border":
            return element(name, style + self.paint(piece) + "display:grid;grid-template-columns:minmax(0,1fr);"
                                                             f"padding:{gaps(piece.plain('content Padding'))}", inside, "box")
        if kind == "Size Box":
            for setting in piece.settings:
                limit = re.match(r"([\w ]+), ([\d.]+)", setting.replace("**", "").replace("tick ", ""))
                if limit and limit[1] in LIMIT:
                    style += f"{LIMIT[limit[1]]}:{limit[2]}px;"
            if piece.name == "KeyBox" and "KeyWidth" in values:
                style += f"width:{values['KeyWidth'] * self.scale:g}px;"
            return element(name, style + "display:grid;grid-template-columns:minmax(0,1fr)", inside, "box")
        if kind == "Image":
            return self.image(name, piece, style)
        if kind == "Slider":
            style = re.sub(r"align-self:\w+;", "", style)
            return element(name, style + "height:18px;min-width:40px;background:#3a3f47;border-radius:9px;align-self:"
                           + ("center" if parent.kind == "Horizontal Box" else "stretch"))
        if kind == "Editable Text Box":
            return element(name, style + "padding:16px 28px;background:#20242b;border-radius:12px;overflow:hidden",
                           self.text(value or "", name, big=40), "box")
        if kind == "Button":        # the see-through part that takes the click
            return ""
        if kind == "WBP_Text":
            words = value if isinstance(value, str) else self.language.typed(piece.get("Line", ""))
            font = "JetBrains Mono" if piece.ticked("Typewriter") else "Caveat Brush" if piece.ticked("Handwritten") else "Inter"
            wrap_at = float(piece.get("Wrap At", 0)) or (values.get("WrapAt", 0) if piece.name == "WordsText" else 0)
            return element(name, style, self.text(words, name, piece.get("Role", "Body"), piece.get("Color", "Normal"),
                                                float(piece.get("Big", 0)), piece.ticked("Bold"), piece.ticked("Slanted"), font,
                                                piece.ticked("Wrap"), wrap_at, piece.get("Align", "Left")))
        if kind not in self.widgets:
            raise SystemExit(f"{name} is a {kind}, which Tools/draw-screens.py can't draw yet.")
        given = self.from_settings(piece, value if isinstance(value, dict) else {})
        return element(name, style, self.widget(kind, given, name), "btn" if kind == "WBP_Button" else "")

    def from_settings(self, piece, given):
        """What a shared piece's own settings (FAButton, FAKeyHint and FAInfoRow in shared-pieces.md) hand to the pieces
        inside it, with what the screen gives it on top."""
        def typed(name, key):
            return given[name] if name in given else self.language.typed(piece.get(key)) if piece.get(key) else None

        settings = {}
        if piece.kind == "WBP_Button":
            settings = {"LabelText": typed("LabelText", "Label") or "", "SubText": typed("SubText", "Sub Label"),
                        "KeyText": piece.get("Key", ""), "KeyCap": "" if piece.get("Key") else None,
                        "ChosenBar": "" if piece.ticked("Chosen") else None}
        elif piece.kind == "WBP_KeyHint":
            settings = {"KeyText": typed("KeyText", "Key") or "", "WordsText": typed("WordsText", "Words") or "",
                        "WrapAt": float(piece.get("Wrap At", 0))}
            if piece.get("Key Width"):
                settings["KeyWidth"] = float(piece.get("Key Width"))
        elif piece.kind == "WBP_InfoRow":
            settings = {"LabelText": typed("LabelText", "Label") or "", "ValueText": typed("ValueText", "Value") or "",
                        "ExtraText": typed("ExtraText", "Extra") or "", "ExtraBox": "" if piece.get("Extra") else None}
        return {**settings, **given}

    def place(self, piece, parent):
        """Where the piece goes in the box it's in (its slot, in Unreal's words)."""
        if parent is None:
            return ""
        padding = piece.plain("Padding ")
        style = f"margin:{gaps(padding)};" if padding else ""
        across, down, fill = piece.side("Horizontal"), piece.side("Vertical"), piece.get("Size") == "Fill"
        if parent.kind in ("Vertical Box", "Scroll Box"):
            return style + f"align-self:{CSS_SIDE[across]};max-width:100%;" + ("flex:1 1 0;min-height:0;" if fill else "flex:none;")
        if parent.kind == "Horizontal Box":
            return style + f"align-self:{CSS_SIDE[down]};" + ("flex:1 1 0;min-width:0;" if fill else "flex:none;")
        if parent.kind in ("Overlay", "Widget Switcher", "Border"):
            return style + (f"grid-area:1/1;justify-self:{CSS_SIDE[across]};align-self:{CSS_SIDE[down]};"
                            + ("min-width:0;" if across == "Fill" else "max-width:100%;"))
        if parent.kind != "Canvas Panel":
            return style
        anchor, offset, size = piece.plain("Anchors")[8:], piece.plain("Offset"), piece.plain("Size X")
        position, pivot = piece.plain("Position"), piece.plain("Alignment")
        x, y = number(position, "X"), number(position, "Y")
        style += "position:absolute;"
        if anchor.startswith("fill"):
            if "Left, Top, Right and Bottom 0" in offset:
                return style + "inset:0;"
            return style + "".join(f"{side.lower()}:{number(offset, side):g}px;" for side in ("Left", "Top", "Right", "Bottom"))
        if "along the bottom" in anchor:
            return style + f"left:{number(offset, 'Left'):g}px;right:{number(offset, 'Right'):g}px;bottom:{-y:g}px;"
        if "down the left" in anchor:
            return style + f"left:{x:g}px;top:0;bottom:0;"
        left = 0 if "left" in anchor else 100 if "right" in anchor else 50 if "center" in anchor else 0
        top = 100 if "bottom" in anchor else 0 if "top" in anchor else 50 if "center" in anchor else 0
        style += (f"left:calc({left}% + {x:g}px);top:calc({top}% + {y:g}px);"
                  f"transform:translate({-100 * number(pivot, 'X'):g}%,{-100 * number(pivot, 'Y'):g}%);")
        return style + (f"width:{number(size, 'X'):g}px;height:{number(size, 'Y'):g}px;" if size else "width:max-content;")

    def paint(self, piece):
        """The background of a rounded box or a flat color."""
        style = ""
        for setting in piece.settings:
            if setting.startswith(("rounded box", "flat color")):
                color, plain = re.search(r"#(\w{6})", setting)[1], setting.replace("**", "")
                red, green, blue = (int(color[i:i + 2], 16) for i in (0, 2, 4))
                style += f"background:rgba({red},{green},{blue},{number(plain, 'A', 1)});border-radius:{number(plain, 'corners'):g}px;"
                line = re.search(r"outline `(#\w+)` width (\d+)", plain)
                style += f"box-shadow:inset 0 0 0 {line[2]}px {line[1]};" if line else ""
        return style

    def image(self, name, piece, style):
        if piece.name == "FocusRing":
            return ""
        size = piece.plain("Image Size")
        if piece.name == "HoldRing":
            side = f"{40 * self.scale:g}px"
            return element(name, style + f"width:{side};height:{side};border-radius:50%;border:5px solid {COLOR['Amber']};")
        if size:
            style += f"height:{number(size, 'Y'):g}px;"
            if number(size, "X") and (piece.side("Horizontal") != "Fill" or piece.name == "ChosenBar"):
                style += f"width:{number(size, 'X'):g}px;"
        return element(name, style + self.paint(piece))


# ------------------------------------------------------------------ the languages

def read_table(path):
    with (ROOT / "Data" / path).open(encoding="utf-8-sig", newline="") as f:
        return list(csv.DictReader(f))


def fill(text, values):
    """What Unreal's Format Text does with {Tokens} and their plural forms."""
    def one(token):
        if token[1] not in values:
            raise KeyError(f"{{{token[1]}}} is in \"{text}\", but screens() in Tools/draw-screens.py gives that line no such value")
        value = str(values[token[1]])
        if not token[2]:
            return value
        forms = dict(form.split("=") for form in token[2].split(","))
        return forms.get("one" if value == "1" else "other", forms["other"])
    return re.sub(r"\{(\w+)\}(?:\|plural\(([^)]*)\))?", one, text)


class Language:
    """The words of version one's screens in English, stretched, or in German."""
    # Names, and keys that have the same name everywhere.
    SAME = {"", "Lenny", "LENNY", "FELONIOUS", "ACTIVITY", "0.1.0 prototype", "W A S D", "Q E", "E", "Tab", "Esc", "LMB", "RMB", "Enter"}

    def __init__(self, name):
        self.name, self.missing = name, set()
        self.rows = {table.split("/")[1][:-4]: {next(iter(row.values())): row for row in read_table(table) if row["Version"] == "1"}
                     for table in ("UI/DT_ScreenText.csv", "UI/DT_Settings.csv", "UI/DT_SettingOptions.csv",
                                   "Economy/DT_PackageSizes.csv", "Story/DT_Barks.csv", "Story/DT_StoryScenes.csv")}
        draft = stretch_text.read_german()
        self.german = {(row["Table"], row["Row"], row["Column"]): row[stretch_text.GERMAN_COLUMN] for row in draft}
        self.german_typed = {row["English"]: row[stretch_text.GERMAN_COLUMN] for row in draft if row["Table"] == stretch_text.TYPED}

    def typed(self, english):
        """Words that are typed in the widget, such as a button's label."""
        if self.name == "german" and english in self.german_typed:
            return self.german_typed[english]
        if self.name == "english" or english in self.SAME or not re.search(r"[^\W\d]", english):
            return english
        return stretch_text.stretch(english) if self.name == "stretched" else self.not_translated(english)

    def cell(self, table, row, column):
        english = self.rows[table][row][column]
        if self.name == "english" or not re.search(r"[^\W\d]", english):
            return english
        if self.name == "stretched":
            return stretch_text.stretch(english)
        return self.german.get((table, row, column)) or self.not_translated(english)

    def not_translated(self, english):
        self.missing.add(english)
        return english

    def screen(self, row, **values):
        """A row of DT_ScreenText, filled in."""
        return fill(self.cell("DT_ScreenText", row, "Text"), values)

    def line(self, row, **values):
        """A line somebody says, writes or thinks."""
        table = "DT_Barks" if row in self.rows["DT_Barks"] else "DT_StoryScenes"
        return fill(self.cell(table, row, "Line"), values)

    def longest(self, table, column, wanted):
        """The longest of these rows' words, among those that are translated."""
        rows = [name for name, row in self.rows[table].items() if wanted(name, row)]
        if self.name == "german":
            rows = [name for name in rows if (table, name, column) in self.german] or rows
        return max((self.cell(table, name, column) for name in rows), key=len)

    def size(self, row):
        return self.cell("DT_PackageSizes", row, "DisplayName")

    def money(self, dollars, cents=False):
        amount = f"{dollars:,.2f}" if cents else f"{dollars:,.0f}"
        return amount.translate(str.maketrans(",.", ".,")) + "\u00a0$" if self.name == "german" else "$" + amount

    def clock(self, hour, minute=0):
        if self.name == "german":
            return f"{hour:02d}:{minute:02d}"
        return f"{(hour - 1) % 12 + 1}:{minute:02d} {'AM' if hour < 12 else 'PM'}"

    def grams(self, grams):
        amount = f"{grams:g}"
        return self.screen("Weight_Grams", Number=amount.replace(".", ",") if self.name == "german" else amount)


def capital(text):
    return text[:1].upper() + text[1:]


# ------------------------------------------------------------------ the screens, with the longest words each can show

PRODUCT = "Kevin the Inevitable III"        # a player's own name for the product, as long as the game allows


def screens(drawer):
    """Every screen as (name, web page), filled in as the game would on a busy day."""
    say, widget = drawer.language, drawer.widget
    row, line, typed, money, clock, grams = say.screen, say.line, say.typed, say.money, say.clock, say.grams

    def button(label, sub=None, **more):
        return {"LabelText": label, "SubText": sub, **more}

    def caption(words, speaker=None):
        return widget("WBP_CaptionLine", {"Speaker": speaker, "Line": words})

    trouble = say.longest("DT_ScreenText", "Text", lambda name, _: name.startswith("Save_"))
    wednesday, sunday = row("Day_Wednesday"), row("Day_Sunday")
    haggle = line("Lenny_Haggle_01", OfferPrice=money(62))

    # The room: a key, its word, why it does nothing, and the line that explains it the first time.
    prompts = [("LMB", "Verb_HandOver", "Reason_LessThanAsked", "Hint_UseHeld", caption(line("Player_Inspect_StashJar_01"))),
               ("LMB", "Verb_FillPot", "Reason_PotFull", "Hint_UseHeld", caption(haggle, "LENNY")),
               ("LMB", "Verb_HarvestEarly", "Reason_TrayFull", "Hint_UseHeld_Pad", ""),
               ("LMB", "Verb_Pour", "Reason_NeedsSoil", "Hint_Pour_Press", ""),
               ("Wheel", "Verb_LampHeight", "Reason_LampHighest", "Hint_LampHeight", ""),
               ("E", "Verb_UseScale", "Reason_NothingToWeigh", "Hint_HoldKey", ""),
               ("E", "Verb_PickUpPhone", "Reason_InUse", "Hint_Phone", ""),
               ("Hold E", "Verb_SleepEarly", None, "Hint_HoldKey", ""),
               ("E", "Verb_PickUpCan", None, "Hint_PickUp", "")]
    for key, verb, reason, hint, words in prompts:
        prompt = {"HoldRing": "" if verb in ("Verb_Pour", "Verb_SleepEarly") else None,
                  "Hint": {"KeyText": typed(key), "WordsText": row(verb)}, "ReasonText": row(reason) if reason else None,
                  "FirstUsePanel": "", "FirstUse": row(hint)}
        yield f"room-{verb[5:]}", widget("WBP_HUD", {"Prompt": prompt, "Captions": {"Lines": [words]}})

    # Pieces that stay hidden until their build week are shown here, because that's when a screen is fullest.
    settings = button(typed("Settings"))
    paused = {"DayAndTime": row("Clock_DayTime", DayName=wednesday, Day=28, Time=clock(22, 42)), "Settings": settings,
              "QuitToTitle": button(typed("Quit to title")), "SavedLine": typed("Your run is saved as you play."),
              "StillRunning": typed("With two players, the game keeps running.")}
    yield "pause", widget("WBP_PauseMenu", paused)
    yield "pause-save-trouble", widget("WBP_PauseMenu", {**paused, "SavedLine": None, "SaveTrouble": trouble})

    title = {"Continue": button(typed("Continue"), row("Title_Continue", Day=28, Cash=money(1161))), "Settings": settings,
             "SaveTrouble": trouble}
    yield "title", widget("WBP_TitleMenu", title)
    yield "title-start-over", widget("WBP_TitleMenu", {**title, "Confirm": {"Question": row("Title_StartOver", Day=28)}})

    # The phone.
    status = {"Time": clock(12, 42), "ShortDay": row("Clock_Day", DayName=row("DayShort_Wednesday"), Day=28)}
    first_order = line("Lenny_FirstOrder_01", Time=clock(20))
    page = lambda name, values: widget("WBP_Phone", {**status, "Pages": [widget(name, values)]})
    yield "phone-home", page("WBP_PhoneHome", {
        "BigTime": clock(12, 42), "LongDay": row("Clock_Day", DayName=wednesday, Day=28),
        "Newest": button(row("Phone_JustNow", Contact="Lenny"), first_order[:30] + "..."),
        "PriceApp": button(typed("Price"))})
    quarter = say.size("Quarter")
    other = widget("WBP_Button", {"LabelText": "Kai", "SubText": None, "KeyCap": None, "ChosenBar": None})
    bubble = lambda **values: widget("WBP_PhoneBubble", values)
    yield "phone-order-over", page("WBP_PhoneThread", {"OrderCard": None, "OtherThreads": [other], "Bubbles": [
        bubble(When=row("Phone_Yesterday", Time=clock(12, 41)), Words=first_order, Ending=row("Order_WalkedAway"))]})
    order = line("Lenny_Order_01", Amount=capital(quarter), ProductName=PRODUCT, Time=clock(20))
    card = {"BagSize": row("Order_BagSize", Amount=capital(quarter), Weight=grams(7)), "VisitTime": row("Order_Time", Time=clock(20)),
            "BagPrice": row("Order_Price", Price=money(210)), "Accept": button(typed("Accept"), row("Reason_NothingToSell"))}
    yield "phone-order", page("WBP_PhoneThread", {"OrderCard": card, "OtherThreads": [other], "Bubbles": [
        bubble(When=row("Phone_Today", Time=clock(12, 41)), Words=order)]})
    bags = [widget("WBP_InfoRow", {"LabelText": row("Order_BagSize", Amount=capital(say.size(size)), Weight=grams(weight)),
                                   "ValueText": money(price), "ExtraBox": "", "ExtraText": money(street)})
            for size, weight, price, street in (("Gram", 1, 30, 12), ("Eighth", 3.5, 105, 35), ("Quarter", 7, 210, 65))]
    yield "phone-price", page("WBP_PhonePrice", {
        "BigPrice": money(30, True), "NowPrice": row("Price_Now", GramPrice=money(29.75, True)), "Lowest": money(4),
        "Highest": money(30), "StepSize": row("Price_Step", Step=money(0.25, True)), "BagRows": bags})

    wrap_at = number(drawer.piece_named("WBP_ScaleStation", "OrderList").settings[-1].replace("**", ""), "Wrap At")
    orders = [drawer.text(row("Scale_OrderLine", Customer=name, Amount=say.size(size), Time=clock(hour)), "OrderList/line",
                          wrap_at=wrap_at)
              for name, size, hour in (("Lenny", "Quarter", 20), ("Nadia", "Eighth", 21))]
    yield "scale", widget("WBP_ScaleStation", {
        "Size1": {"LabelText": grams(1)}, "Size2": {"LabelText": grams(3.5)}, "Size3": {"LabelText": grams(7)}, "OrderList": orders,
        "BagsMade": row("Scale_BagsMade", Count=12), "KeySeal": {"WordsText": row("Reason_PanNotEmpty")}})
    yield "name-your-product", widget("WBP_NameProduct", {
        "Prompt": line("Narrator_NamePrompt_01"), "NameBox": PRODUCT, "Count": row("Name_Count", Count=24, Most=24),
        "LabelPreview": {"BagName": PRODUCT, "BagSize": quarter}, "Refusal": line("Narrator_NameRefused_01")})
    door = widget("WBP_DoorChoices", {
        "OfferLine": row("Door_Offer", Customer="Lenny", OfferPrice=money(62), Amount=quarter),
        "Hold": button(typed("Hold your price"), row("Door_Hold", Price=money(70))),
        "Meet": button(typed("Meet in the middle"), row("Door_Meet", MiddlePrice=money(66)))})
    room = widget("WBP_HUD", {"Prompt": None, "Captions": {"Lines": [caption(haggle, "LENNY")]}})
    yield "door", f'<div class="layer">{room}</div><div class="layer">{door}</div>'
    yield "note", widget("WBP_NoteView", {"NoteText": line("Pruitt_Welcome_01", Rent=money(160), RentDay=sunday).upper()})
    yield "evicted", widget("WBP_EndCard", {"Rows": [drawer.text(line("Narrator_EvictedPlain_01"), "Rows/line", "Title", bold=True,
                                                                 wrap=True, align="Center")]})

    dots = [widget("WBP_DayDot", {"Today": "" if day == 0 else None, "RentDay": "" if day == 6 else None,
                                  "Dollar": "$" if day == 6 else None}) for day in range(7)]
    summary = lambda name, bark: bark["Channel"] == "Summary" and "{" not in bark["Line"]
    day = {
        "DayName": row("Clock_Day", DayName=wednesday, Day=28), "WeekDots": dots, "Saved": typed("✓ Saved"),
        "MoneyLine": line("Narrator_Summary_GoodDay_01"), "PlantLine": say.longest("DT_Barks", "Line", summary),
        "MoneyIn": {"ValueText": row("Summary_MoneyIn", Money=money(1161))},
        "MoneyOut": {"ValueText": row("Summary_MoneyOut", Money=money(160))}, "InTheJar": {"ValueText": money(1161)},
        "RentLine": row("Summary_RentDue", Rent=money(160), DaysLeft=6, RentDay=sunday),
        "BagsSold": {"ValueText": row("Summary_BagsSold", Count=12, Weight=grams(80.5))}, "BudsLeft": {"ValueText": grams(16.2)}}
    yield "end-of-the-day", widget("WBP_DaySummary", day)
    yield "end-of-the-day-save-trouble", widget("WBP_DaySummary", {**day, "Saved": trouble})

    values = {"Times": row("Settings_Times", Number=clock_number(say, "1.0")), "Degrees": row("Settings_Degrees", Number=110),
              "Percent": "100\u00a0%" if say.name == "german" else "100%"}
    for tab in ("Controls", "Sound", "Display", "Captions"):
        rows = []
        for name, setting in say.rows["DT_Settings"].items():
            if setting["Tab"] != tab:
                continue
            slides = setting["Kind"] == "Slider"
            if slides:
                value = values[setting["Unit"]]
            elif setting["Kind"] == "Switch":
                value = row("Settings_Off")
            elif setting["Kind"] == "Choice":
                value = say.longest("DT_SettingOptions", "DisplayName", lambda _, option: option["Setting"] == name)
            else:
                value = "3440 × 1440"
            rows.append(widget("WBP_SettingRow", {
                "RowName": say.cell("DT_Settings", name, "DisplayName"), "Value": value, "Bar": "" if slides else None,
                "Less": None if slides else {}, "More": None if slides else {}}))
        yield f"settings-{tab.lower()}", widget("WBP_Settings", {
            "SettingRows": rows, "Help": say.longest("DT_Settings", "Help", lambda _, setting: setting["Tab"] == tab)})
    yield "settings-keep", widget("WBP_Settings", {"SettingRows": [], "Help": "", "KeepSettings": {
        "Question": row("Settings_Keep", Seconds=10), "Yes": button(row("Settings_KeepYes")), "No": button(row("Settings_KeepNo"))}})
    yield "loading", widget("WBP_LoadingLine", {
        "Tip": say.longest("DT_ScreenText", "Text", lambda name, _: name.startswith("Tip_"))})


def clock_number(say, text):
    return text.replace(".", ",") if say.name == "german" else text


# ------------------------------------------------------------------ the page, and the browser that measures it

FACES = (("Inter", 400, "normal", "Inter-Regular"), ("Inter", 700, "normal", "Inter-Bold"), ("Inter", 400, "italic", "Inter-Italic"),
         ("JetBrains Mono", 400, "normal", "JetBrainsMono-Regular"), ("JetBrains Mono", 700, "normal", "JetBrainsMono-Bold"),
         ("Caveat Brush", 400, "normal", "CaveatBrush-Regular"))
# Where a web page needs telling what an Unreal box does by itself: a page fills the phone, a question fills the
# screen, and the note's paper is as tall as its words until the scroll box has to scroll.
PAGE_STYLE = """
*{box-sizing:border-box} body{margin:0;background:#33302b} .btn>div{width:100%} .layer{position:absolute;inset:0}
#screen{position:relative;overflow:hidden;height:1080px}
[data-n$="/Pages"]>*{flex:1 1 0;min-height:0}
[data-n$="/Confirm"]>*,[data-n$="/KeepSettings"]>*{height:100%;grid-template-rows:minmax(0,1fr)}
[data-n="WBP_LoadingLine/Black"]{height:100%}
[data-n$="/PaperSize"],[data-n$="/PaperSize"]>.box{display:flex!important;flex-direction:column;min-height:0}
[data-n$="/PaperSize"]>.box{flex:0 1 auto!important} [data-n$="/PaperScroll"]{min-height:0!important;flex:0 1 auto!important}
"""


def make_page(drawn):
    faces = "".join(f'@font-face{{font-family:"{family}";font-weight:{weight};font-style:{style};src:url({(FONTS / file).as_uri()}.ttf)}}'
                    for family, weight, style, file in FACES)
    data = json.dumps(drawn).replace("</", "<\\/")
    return (f'<!doctype html><meta charset="utf-8"><style>{faces}{PAGE_STYLE}</style><div id="screen"></div>'
            f"<script>const SCREENS={data}</script>")


def main():
    parser = argparse.ArgumentParser(description="Draw the demo's screens from the guides, and measure what doesn't fit.")
    parser.add_argument("language", nargs="?", choices=("stretched", "english", "german"), default="stretched")
    parser.add_argument("--pictures", type=Path, help="save a picture of every screen in this folder")
    options = parser.parse_args()
    if (FONTS / "Inter-Regular.ttf").stat().st_size < 1000:
        print("The fonts aren't downloaded. Run: git lfs pull --include SourceArt/UI/Fonts")
        return 1

    try:
        widgets, language = read_widgets(), Language(options.language)
    except stretch_text.DraftProblem as problem:
        print(problem)
        return 1
    drawn = {f"{name}-{scale * 100:.0f}": page for scale in SIZES for name, page in screens(Drawer(widgets, language, scale))}
    for english in sorted(language.missing):
        print(f"  - Not in the German draft yet: {english}")
    with tempfile.TemporaryDirectory() as folder:
        page = Path(folder) / "screens.html"
        page.write_text(make_page(drawn), encoding="utf-8")
        command = ["node", str(ROOT / "Tools/draw-screens.js"), str(page)]
        if options.pictures:
            options.pictures.mkdir(parents=True, exist_ok=True)
            command += [str(options.pictures.resolve()), options.language]
        return subprocess.run(command).returncode


if __name__ == "__main__":
    sys.exit(main())
