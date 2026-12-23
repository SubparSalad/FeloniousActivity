"""Where every piece of Tallow Street goes, as rows in the columns of docs/level/studio-layout.csv.

Positions are Unreal centimeters. A model point (x, y, z) lands at loc + R(yaw) * (x, -y), z added, so:
Yaw 0 front faces +Y, Yaw 180 faces -Y, Yaw 90 faces -X, Yaw -90 faces +X.
"""

from __future__ import annotations

import csv
from collections import Counter
from pathlib import Path

import streetkit as kit

SIGN_DATA = Path(__file__).resolve().parent.parent / "Data" / "World" / "DT_Signs.csv"

# Stage 2 signs on these two blocks that this layout leaves out, and why.
NOT_PLACED = {
    "Halcyon_Lobby": "Indoors, by the mailboxes",
    "Brick_Boards": "It hangs on the boarded-up house at the back of the block, which isn't on this street",
}

BAY, HALF, PILASTER = kit.BAY, kit.HALF, kit.PILASTER
WIDTH = kit.WALKUP_WIDTH
SOUTH, NORTH = kit.SOUTH_FACE_Y, kit.NORTH_FACE_Y
Z = kit.SIDEWALK_Z
ROAD_TOP = kit.ROAD_Z - 1          # the asphalt is 1 cm under its piece's pivot

HALCYON_X = -1020
BACK_Y = SOUTH - kit.WALKUP_DEPTH  # -990
NORTH_BACK_Y = NORTH + 1500
STUDIO_NOTE = "The demo room's own wall does this: hide this piece when the studio is in the level"


class Layout:
    def __init__(self):
        self.rows: list[dict] = []
        self.count: Counter = Counter()

    def put(self, folder, asset, x, y, z, yaw=0, sx=1, sy=1, sz=1, note="", name=None):
        if name is None:
            key = f"{folder.split('/')[-1]}_{asset.removeprefix('SM_')}"
            self.count[key] += 1
            name = f"{key}_{self.count[key]:02d}"
        number = lambda v: int(v) if float(v).is_integer() else round(float(v), 3)
        self.rows.append({
            "Folder": folder, "Name": name, "Kind": "Model", "Asset": asset,
            "X": number(x), "Y": number(y), "Z": number(z), "Pitch": 0, "Yaw": yaw,
            "ScaleX": number(sx), "ScaleY": number(sy), "ScaleZ": number(sz),
            "SizeX": "", "SizeY": "", "SizeZ": "", "Version": "Stage2", "Note": note,
        })


def ground(out: Layout):
    f = "Street/Ground"
    x_start, x_end = kit.STREET_X
    crossings = (-4500, 2100)
    x = x_start
    while x < x_end:
        w = min(BAY, x_end - x)
        s = w / BAY
        cross = x in crossings
        walk = "SM_Street_Sidewalk_Ramp" if cross else "SM_Street_Sidewalk"
        out.put(f, walk, x, 570, Z, 0, s)
        out.put(f, walk, x + w, 1720, Z, 180, s)
        if cross:
            out.put(f, "SM_Street_Crossing", x, 1720, kit.ROAD_Z, 0, s)
        else:
            out.put(f, "SM_Street_Parking", x, 820, kit.ROAD_Z, 0, s)
            out.put(f, "SM_Street_Lane_Line", x, 1145, kit.ROAD_Z, 0, s)
            out.put(f, "SM_Street_Lane", x, 1470, kit.ROAD_Z, 0, s)
            out.put(f, "SM_Street_Parking", x + w, 1470, kit.ROAD_Z, 180, s)
        x += w
    for x, y in ((-2700, 980), (-750, 1310), (1350, 980), (2700, 1310)):
        out.put(f, "SM_Street_Manhole", x, y, ROAD_TOP)
    for x in (-3750, -1050, 1050, 2550):    # between the painted bay marks
        for y in (595, 1695):
            out.put(f, "SM_Street_Drain", x, y, ROAD_TOP)


def walkup_run(out: Layout, folder, s, yaw, fixed, z, asset, bay_assets=None, note_bays=()):
    """One floor of a front (yaw 0, at y = fixed) or a back (yaw 180): pilasters, six bays, a pilaster.

    bay_assets, when given, lists (left x, width, asset) from the building's left end in place of the bays.
    """
    def place(left, width, what, sx=1, note=""):
        x = left if yaw == 0 else left + width
        out.put(folder, what, x, fixed, z, yaw, sx, note=note)

    narrow = PILASTER / BAY
    pieces = bay_assets or [(2 * PILASTER + BAY * i, BAY, asset) for i in range(6)]
    for left in (0, PILASTER, WIDTH - PILASTER):
        if asset in ("SM_Walk_Base", "SM_Walk_Cornice"):
            place(s + left, PILASTER, asset, narrow)
        else:
            place(s + left, PILASTER, "SM_Walk_Pilaster")
    for i, (left, width, what) in enumerate(pieces):
        place(s + left, width, what, note=STUDIO_NOTE if i in note_bays else "")


def walkup_side(out: Layout, folder, x, yaw, z, assets, party=False):
    """A side wall: four bays and a pilaster at the street end. yaw 90 is the west side, -90 the east.

    The side starts and ends 20 cm short, where the front and back walls' own thickness is, so the
    corners never have two faces in the same place. party=True is a wall shared with the building
    next door: no windows and no pier, so neither building pokes into the other.
    """
    trim = assets[0] in ("SM_Walk_Base", "SM_Walk_Cornice")
    spans = [(BACK_Y + BAY * i, BACK_Y + BAY * (i + 1)) for i in range(len(assets))]
    spans[0] = (BACK_Y + kit.WALL, spans[0][1])
    last = (SOUTH - PILASTER, SOUTH - kit.WALL)
    end = assets[0] if trim else "SM_Walk_Pilaster"
    if party and not trim:
        assets, end = ["SM_Walk_Wall"] * len(assets), "SM_Walk_Wall"
    for (low, high), what in zip(spans + [last], [*assets, end]):
        width = PILASTER if what == "SM_Walk_Pilaster" else BAY
        out.put(folder, what, x, low if yaw == 90 else high, z, yaw, (high - low) / width)


def halcyon_side(out: Layout):
    buildings = (("KilnEnd", -5100), ("Middle", -3000), ("Halcyon", HALCYON_X), ("ArchEnd", 1080))
    wall, window = "SM_Walk_Wall", "SM_Walk_Window"
    for name, s in buildings:
        f = f"Street/Halcyon/{name}"
        walkup_run(out, f, s, 0, SOUTH, Z, "SM_Walk_Base")

        # The ground floor, with the front door.
        if name == "Halcyon":
            lefts = [(120, BAY, window), (420, BAY, window), (720, HALF, "SM_Walk_Wall_Half"),
                     (870, BAY, "SM_Walk_Door_Front"), (1170, HALF, "SM_Walk_Wall_Half"),
                     (1320, BAY, window), (1620, BAY, window)]
            door_x = -150
        else:
            lefts = [(120 + BAY * i, BAY, "SM_Walk_Door_Front" if i == 2 else window) for i in range(6)]
            door_x = s + 720
        walkup_run(out, f, s, 0, SOUTH, -900, window, lefts)
        out.put(f, "SM_Walk_Stoop", door_x, SOUTH, Z)

        for z in (-600, -300, 0):
            if name == "Halcyon" and z == 0:
                # Bay 2 starts at X -300 (4B's window), bay 3 at X 0.
                top = [(120 + BAY * i, BAY, "SM_Walk_Window_4B" if i == 2 else window) for i in range(6)]
                walkup_run(out, f, s, 0, SOUTH, z, window, top, note_bays=(2, 3))
            else:
                walkup_run(out, f, s, 0, SOUTH, z, window)
        walkup_run(out, f, s, 0, SOUTH, 300, "SM_Walk_Cornice")
        # The roof sits inside the parapets, so no two faces share a place. The Halcyon's has no
        # parapet of its own on the shared side and runs up to Middle's.
        left = s if name == "Halcyon" else s + kit.WALL
        out.put(f, "SM_Walk_Roof", left, SOUTH - kit.WALL, 320, 0, (s + WIDTH - kit.WALL - left) / BAY,
                (kit.WALKUP_DEPTH - 2 * kit.WALL) / BAY)

        back = [(120 + BAY * i, BAY, wall if i in (0, 5) else window) for i in range(6)]
        walkup_run(out, f, s, 180, BACK_Y, Z, "SM_Walk_Base")
        for z in (-900, -600, -300, 0):
            walkup_run(out, f, s, 180, BACK_Y, z, wall, back)
        walkup_run(out, f, s, 180, BACK_Y, 300, "SM_Walk_Cornice")

        for x, yaw in ((s, 90), (s + WIDTH, -90)):
            # Middle and the Halcyon stand wall to wall at X -1020; Middle's parapet covers both.
            party = (name, yaw) in (("Middle", -90), ("Halcyon", 90))
            walkup_side(out, f, x, yaw, Z, ["SM_Walk_Base"] * 4, party)
            for z in (-900, -600, -300, 0):
                walkup_side(out, f, x, yaw, z, [wall, window, window, wall], party)
            if not (party and name == "Halcyon"):
                walkup_side(out, f, x, yaw, 300, ["SM_Walk_Cornice"] * 4)


def brickyard(out: Layout):
    f = "Street/Brickyard"
    wall, window = "SM_Walk_Wall", "SM_Walk_Window"
    # Twenty shop bays from X -3000: W window, D door, B blank, S shutter. The last two are Sunup Grocery.
    shops = "WDSWBDWSBWDWSDBWSBDW"
    assets = {"W": "SM_Shop_Window", "D": "SM_Shop_Door", "B": "SM_Shop_Wall", "S": "SM_Shop_Shutter"}
    awnings = (0, 3, 11, 15)    # none by the bus shelter, which is as high as an awning
    for i, letter in enumerate(shops):
        right = -3000 + BAY * (i + 1)
        out.put(f, assets[letter], right, NORTH, Z, 180)
        if i in awnings:
            out.put(f, "SM_Shop_Awning", right, NORTH, Z + 292, 180)   # over the lintel
        for z in (-600, -300):
            out.put(f, wall if i % 5 == 4 else window, right, NORTH, z, 180)
        out.put(f, "SM_Walk_Cornice", right, NORTH, 0, 180)

        left = right - BAY    # the back, facing +Y
        out.put(f, "SM_Shop_Wall", left, NORTH_BACK_Y, Z, 0)
        for z in (-600, -300):
            out.put(f, window if i % 3 == 1 else wall, left, NORTH_BACK_Y, z, 0)
        out.put(f, "SM_Walk_Cornice", left, NORTH_BACK_Y, 0, 0)

    # The row's sides start and end 20 cm short of the front and back walls.
    for i in range(5):
        low = NORTH + BAY * i + (kit.WALL if i == 0 else 0)
        high = NORTH + BAY * (i + 1) - (kit.WALL if i == 4 else 0)
        for x, yaw in ((-3000, 90), (3000, -90)):
            y, sx = (low if yaw == 90 else high), (high - low) / BAY
            out.put(f, "SM_Shop_Wall", x, y, Z, yaw, sx)
            for z in (-600, -300):
                out.put(f, window if i % 2 else wall, x, y, z, yaw, sx)
            out.put(f, "SM_Walk_Cornice", x, y, 0, yaw, sx)
    out.put(f, "SM_Walk_Roof", -3000 + kit.WALL, NORTH_BACK_Y - kit.WALL, 20, 0, (6000 - 2 * kit.WALL) / BAY,
            (NORTH_BACK_Y - NORTH - 2 * kit.WALL) / BAY)

    # The kiln yard: a fence along the sidewalk, what's left of the kiln wall behind it.
    for i in range(7):
        out.put(f, "SM_Street_Fence", -5100 + BAY * (i + 1), NORTH, Z, 180)
    for i in range(4):
        out.put(f, "SM_Street_KilnWall", -4800 + BAY * (i + 1), 2500, Z, 180)


def furniture(out: Layout):
    f = "Street/Furniture"
    for x in (-4200, -1800, 600, 3000):
        out.put(f, "SM_Streetlight", x, 540, Z, 0)
    for x in (-3000, -600, 1800):
        out.put(f, "SM_Streetlight", x, 1750, Z, 180)
    out.put(f, "SM_BusShelter", -200, 1930, Z, 180)
    out.put(f, "SM_BusStopSign", -420, 1760, Z, 180)
    out.put(f, "SM_Street_Bench", 120, 1790, Z, 180)
    # Parked cars, long axis along the street. Traffic keeps right: westbound on the Halcyon's side.
    for x in (-3700, -1500, 1450):
        out.put(f, "SM_Car", x, 695, kit.ROAD_Z, 90)
    for x in (-2300, 900, 2800):
        out.put(f, "SM_Car", x, 1595, kit.ROAD_Z, -90)
    out.put(f, "SM_Street_Hydrant", -2400, 530, Z)
    out.put(f, "SM_Street_Mailbox", -1300, 510, Z, 180)
    # Bollards guard the corners of the two crossings. Nothing stands in an alley's mouth.
    for x in (-4520, -4170, 2080, 2420):
        for y in (550, 1740):
            out.put(f, "SM_Street_Bollard", x, y, Z)
    # The bins stand in the yard behind, their backs to the walls, so both alleys stay clear.
    for x in (-2600, -700):
        out.put(f, "SM_BuildingBin", x, BACK_Y - 42, Z, 180)
        # The lid's pivot is its hinge: 39 cm behind the bin's pivot and 97 cm up.
        out.put(f, "SM_BuildingBin_Lid", x, BACK_Y - 42 + 39, Z + 97, 180)
    for x in (kit.STREET_X[0] + 60, kit.STREET_X[1] - 60):
        for y, yaw in ((520, 0), (1770, 180)):
            out.put(f, "SM_Sign_StreetName", x, y, Z, yaw, note="Street name pole")


def yards(out: Layout):
    """Ground off the street, so nobody walks off into nothing: the two alleys, the yard behind the
    walk-ups (fenced at the back and both ends), the kiln yard's dirt and the street's east corners."""
    f = "Street/Yards"
    west, east = -5100, 1080 + WIDTH        # the walk-ups' outer walls
    far = BACK_Y - 600                      # the yard is 6 m deep
    for x in (-3120, 960):
        out.put(f, "SM_Street_Paving", x, SOUTH, Z, 0, 120 / BAY, (SOUTH - BACK_Y) / BAY)
    x = west
    while x < east:
        w = min(BAY, east - x)
        out.put(f, "SM_Street_Paving", x, BACK_Y, Z, 0, w / BAY, (BACK_Y - far) / BAY)
        out.put(f, "SM_Street_Fence", x, far + 8, Z, 0, w / BAY)
        x += w
    # The yard's two ends: a whole fence piece and what's left.
    rest = (BACK_Y - far - 8 - BAY) / BAY
    out.put(f, "SM_Street_Fence", west + 8, BACK_Y, Z, -90)
    out.put(f, "SM_Street_Fence", west + 8, BACK_Y - BAY, Z, -90, rest)
    out.put(f, "SM_Street_Fence", east - 8, far + 8, Z, 90, rest)
    out.put(f, "SM_Street_Fence", east - 8, BACK_Y - BAY, Z, 90)
    # The kiln yard, seen through its fence.
    out.put(f, "SM_Street_Dirt", west, NORTH_BACK_Y, Z, 0, (-3000 - west) / BAY, (NORTH_BACK_Y - NORTH) / BAY)
    # The corners past the last buildings at the east end, fenced off.
    out.put(f, "SM_Street_Fence", east, SOUTH + 8, Z, 0, (kit.STREET_X[1] - east) / BAY)
    out.put(f, "SM_Street_Fence", kit.STREET_X[1], NORTH, Z, 180, (kit.STREET_X[1] - 3000) / BAY)


def signs(out: Layout):
    with SIGN_DATA.open(newline="", encoding="utf-8") as file:
        text = {row["Name"]: row["Text"] for row in csv.DictReader(file)}

    def put(name, asset, x, y, z, yaw, sx=1, sz=1):
        out.put("Street/Signs", asset, x, y, z, yaw, sx, 1, sz, note=f"{name}: {text[name]}", name=name)

    # The Halcyon: over the door, beside it, and on its back wall.
    put("Halcyon_Name", "SM_Sign_Tile", 0, SOUTH, -630, 0)
    put("Halcyon_Buzzer", "SM_Sign_Notice", 125, SOUTH, -760, 0)
    put("Halcyon_Yard", "SM_Sign_Notice", -300, BACK_Y, -760, 180)
    # On the sidewalk side of the lamp post at X 600, half size to suit the pole.
    put("Halcyon_BandPoster", "SM_Sign_Poster", 600, 532, -850, 180, 0.5, 0.5)
    # Sunup Grocery: the door bay is X 2400..2700, the window bay 2700..3000. Cards are on the glass, 8 cm in.
    put("Brick_Grocery", "SM_Sign_ShopBoard", 2850, NORTH, Z + 338, 180)
    put("Brick_Change", "SM_Sign_WindowCard", 2605, NORTH + 8, Z + 130, 180)
    put("Brick_GroceryAds", "SM_Sign_WindowCard", 2850, NORTH + 8, Z + 120, 180)
    # The kiln yard.
    put("Brick_Works", "SM_Sign_Painted", -4200, 2500, Z + 110, 180, 3)
    put("Brick_Keep", "SM_Sign_Notice", -4050, NORTH, Z + 140, 180)
    # The bus stop: on the pole (3 cm radius) and across the bench's backrest, facing the road.
    put("Brick_BusStop", "SM_Sign_Notice", -420, 1757, Z + 150, 180)
    put("Brick_Bench", "SM_Sign_Poster", 120, 1814, Z + 70, 180, 2.6, 0.44)


def rows() -> list[dict]:
    out = Layout()
    ground(out)
    halcyon_side(out)
    brickyard(out)
    furniture(out)
    yards(out)
    signs(out)
    return out.rows
