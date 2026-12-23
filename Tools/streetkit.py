"""The first street's grid, measurements and piece list.

The gray boxes for Tallow Street, between the Halcyon and the Brickyard (stage 2), are made by
Tools/make-street-kit.py. This file is what its parts agree on: street_buildings.py and
street_pieces.py build the pieces listed here, at these sizes, and street_layout.py places them.

Positions are the demo room's own (docs/level/studio-layout.csv): the studio's floor is Z 0 and
the town map's meters (Data/World) are the same spot in centimeters. So 4B's window looks out on
this street, the street is 10 m below it, and the Halcyon's face is the window wall.

A model is built as meshkit builds it: centimeters, Z up, front toward -Y. In Unreal at Yaw 0 the
front faces +Y and +X stays +X, so a model point (x, y, z) lands at (x, -y, z).
"""

from __future__ import annotations

from dataclasses import dataclass

from meshkit import MATERIALS, Model, np

# Gray-box materials the street needs on top of meshkit's. Added here, so meshkit.py stays as it is.
MATERIALS.update({
    "Graybox_Brick": {"color": (0.36, 0.2, 0.15, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_Stucco": {"color": (0.62, 0.58, 0.5, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_Concrete": {"color": (0.45, 0.45, 0.43, 1), "metal": 0.0, "rough": 0.9},
    "Graybox_Asphalt": {"color": (0.07, 0.07, 0.075, 1), "metal": 0.0, "rough": 0.95},
    "Graybox_RoadPaint": {"color": (0.8, 0.78, 0.68, 1), "metal": 0.0, "rough": 0.8},
    # A second picture area, for the other plate of a street name pole.
    "Graybox_Label_Cross": dict(MATERIALS["Graybox_Label"]),
})

MADE = "2026-12-23"

# The building grid: every wall piece is one bay or half a bay wide, every floor is 3 m high.
BAY, HALF, PILASTER = 300, 150, 60
FLOOR, SHOP_FLOOR, STOOP, PARAPET, WALL = 300, 400, 100, 100, 20

# The street, 17.5 m from wall to wall: sidewalk, parking, lane, lane, parking, sidewalk.
SIDEWALK, PARKING, LANE, CURB = 300, 250, 325, 15
SOUTH_FACE_Y = 270          # the Halcyon's face: the outside of 4B's window wall
NORTH_FACE_Y = 2020         # the Brickyard row's face, 17.5 m away
SIDEWALK_Z = -1000          # top of the sidewalk, where buildings stand
ROAD_Z = SIDEWALK_Z - CURB  # top of the road
STREET_X = (-5100, 3150)    # from Kiln Street to Arch Street, on the half-bay grid

# A Halcyon-side walk-up is 19.8 m: two pilasters, six bays, one pilaster.
WALKUP_WIDTH = 2 * PILASTER + 6 * BAY + PILASTER
WALKUP_DEPTH = 4 * BAY + PILASTER          # 12.6 m

WALKUP, SHOP = "Environment/Street/Walkup", "Environment/Street/Shopfront"
GROUND, SIGNS, FURNITURE = "Environment/Street/Ground", "Environment/Street/Signs", "Environment/Street"


@dataclass(frozen=True)
class Piece:
    """One kit piece. `anchor` says where its pivot (0, 0, 0) is, in the model's own axes:

    wall    bottom left of the outer face: x 0..w, y 0..d (back), z 0..h. Trim may stick out the front.
    front   the same pivot, but the piece stands out from the face: x 0..w, y -d..0, z 0..h
    ground  left end of the front edge, on the top surface: x 0..w, y 0..d, z -h..0
    prop    center of the base: x -w/2..w/2, y -d/2..d/2, z 0..h
    sign    center of the back face: x -w/2..w/2, y -d..0, z -h/2..h/2
    """
    name: str
    folder: str
    anchor: str
    w: float
    d: float
    h: float
    what: str
    trim: float = 0.0   # how far a wall piece's sills and ledges may stick out past the face


def _p(folder, anchor, name, w, d, h, what, trim=0.0):
    return Piece(name, folder, anchor, w, d, h, what, trim)


CATALOG: dict[str, Piece] = {p.name: p for p in [
    # Walk-up kit (both sides of the street).
    _p(WALKUP, "wall", "SM_Walk_Wall", BAY, WALL, FLOOR, "A solid bay of brick wall"),
    _p(WALKUP, "wall", "SM_Walk_Wall_Half", HALF, WALL, FLOOR, "Half a bay of brick wall"),
    _p(WALKUP, "wall", "SM_Walk_Pilaster", PILASTER, WALL, FLOOR, "The narrow pier at a building's ends", trim=8),
    _p(WALKUP, "wall", "SM_Walk_Window", BAY, WALL, FLOOR,
       "A bay with one window: opening x 90..210, z 90..210, a sill, a frame and glass", trim=12),
    _p(WALKUP, "wall", "SM_Walk_Window_4B", BAY, WALL, FLOOR,
       "The bay with 4B's window: opening x 140..260, z 90..210, as in studio-layout.csv", trim=12),
    _p(WALKUP, "wall", "SM_Walk_Door_Front", BAY, WALL, FLOOR,
       "The front door bay: a double door, opening x 50..250, z 0..230", trim=12),
    _p(WALKUP, "wall", "SM_Walk_Base", BAY, WALL, STOOP, "The 1 m plinth under the ground floor, with a low vent"),
    _p(WALKUP, "wall", "SM_Walk_Base_Half", HALF, WALL, STOOP, "Half a bay of plinth"),
    _p(WALKUP, "front", "SM_Walk_Stoop", BAY, 150, STOOP,
       "Five steps of 20 cm up to the front door, with a low wall or rail at each side"),
    _p(WALKUP, "wall", "SM_Walk_Cornice", BAY, WALL, PARAPET, "The roof edge: a parapet with a coping", trim=30),
    _p(WALKUP, "ground", "SM_Walk_Roof", BAY, BAY, 20, "A square of flat roof"),
    # Shopfront kit (the 4 m ground floor across the street).
    _p(SHOP, "wall", "SM_Shop_Window", BAY, WALL, SHOP_FLOOR,
       "A shop window: opening x 30..270, z 40..280, with a flat band above for the sign", trim=12),
    _p(SHOP, "wall", "SM_Shop_Door", BAY, WALL, SHOP_FLOOR,
       "A shop door 100 wide with a window beside it, under the same sign band", trim=12),
    _p(SHOP, "wall", "SM_Shop_Wall", BAY, WALL, SHOP_FLOOR, "A blank ground-floor bay", trim=12),
    _p(SHOP, "wall", "SM_Shop_Shutter", BAY, WALL, SHOP_FLOOR, "A shut roller shutter", trim=12),
    _p(SHOP, "front", "SM_Shop_Awning", BAY, 100, 60, "A sloped awning over a shop window"),
    # The street itself. The front edge of a sidewalk is its curb.
    _p(GROUND, "ground", "SM_Street_Sidewalk", BAY, SIDEWALK, 25, "Sidewalk slabs with the curb along the front edge"),
    _p(GROUND, "ground", "SM_Street_Sidewalk_Ramp", BAY, SIDEWALK, 25, "Sidewalk with the curb dropped at a crossing"),
    _p(GROUND, "ground", "SM_Street_Parking", BAY, PARKING, 20, "Parking lane, with a painted bay mark"),
    _p(GROUND, "ground", "SM_Street_Lane", BAY, LANE, 20, "Driving lane, plain"),
    _p(GROUND, "ground", "SM_Street_Lane_Line", BAY, LANE, 20, "Driving lane with the dashed center line along its front edge"),
    _p(GROUND, "ground", "SM_Street_Crossing", BAY, 2 * (PARKING + LANE), 20, "A zebra crossing from curb to curb"),
    _p(GROUND, "prop", "SM_Street_Manhole", 70, 70, 1.5, "Manhole cover, lies on the road"),
    _p(GROUND, "prop", "SM_Street_Drain", 60, 40, 1.5, "Gutter drain grate, lies on the road"),
    _p(GROUND, "ground", "SM_Street_Paving", BAY, BAY, 20, "A square of paving for alleys and the yard behind"),
    _p(GROUND, "ground", "SM_Street_Dirt", BAY, BAY, 20, "A square of bare ground, for the kiln yard"),
    # Street furniture. The lamp, bus shelter, bus sign, cars and bin are already made.
    _p(FURNITURE, "prop", "SM_Street_Hydrant", 40, 40, 75, "Fire hydrant"),
    _p(FURNITURE, "prop", "SM_Street_Mailbox", 60, 50, 110, "Mailbox on the sidewalk"),
    _p(FURNITURE, "prop", "SM_Street_Bench", 180, 60, 90, "Bench with a back"),
    _p(FURNITURE, "prop", "SM_Street_Bollard", 20, 20, 90, "Bollard"),
    _p(FURNITURE, "wall", "SM_Street_Fence", BAY, 8, 200, "The kiln yard's wire fence: posts, rails and thin bars"),
    _p(FURNITURE, "wall", "SM_Street_KilnWall", BAY, 40, 260, "What's left of the old kiln wall, with a ragged top"),
    # Sign blanks. The words are typed in Unreal on the Graybox_Label face, which has 0 to 1 UVs.
    _p(SIGNS, "sign", "SM_Sign_ShopBoard", BAY, 8, 60, "Board over a shop window"),
    _p(SIGNS, "sign", "SM_Sign_Painted", BAY, 2, 120, "A sign painted on a wall"),
    _p(SIGNS, "sign", "SM_Sign_Tile", 160, 4, 40, "Tiled name over a front door"),
    _p(SIGNS, "sign", "SM_Sign_Notice", 30, 1, 42, "Paper or card notice"),
    _p(SIGNS, "sign", "SM_Sign_Poster", 60, 1, 90, "Poster"),
    _p(SIGNS, "sign", "SM_Sign_WindowCard", 30, 1, 20, "Card in a window"),
    _p(SIGNS, "prop", "SM_Sign_StreetName", 90, 90, 280, "Street name plates on a pole, two plates at right angles"),
]}

# Already made by make-later-models.py; the layout places them as they are.
REUSED = ("SM_Streetlight", "SM_BusShelter", "SM_BusStopSign", "SM_Car", "SM_BuildingBin", "SM_BuildingBin_Lid")


def piece_model(name: str) -> Model:
    """An empty model for a catalog piece; add its parts to it."""
    p = CATALOG[name]
    pivot = {"wall": "Bottom left of the outer face", "front": "Bottom left, on the wall face it stands against",
             "ground": "Left end of the front edge, on the top surface", "prop": "Center of the base",
             "sign": "Center of the back face"}[p.anchor]
    return Model(p.name, p.folder, "the first street (stage 2)", p.what, pivot, made=MADE)


def bounds(piece: Piece):
    """The box the piece's mesh must fill, as (low, high) in model axes."""
    w, d, h = piece.w, piece.d, piece.h
    return {"wall": ((0, 0, 0), (w, d, h)), "front": ((0, -d, 0), (w, 0, h)), "ground": ((0, 0, -h), (w, d, 0)),
            "prop": ((-w / 2, -d / 2, 0), (w / 2, d / 2, h)), "sign": ((-w / 2, -d, -h / 2), (w / 2, 0, h / 2))}[piece.anchor]


def size_faults(models: list[Model]) -> list[str]:
    """Pieces that are missing, unknown or the wrong size. Widths must be exact, or walls don't meet."""
    faults = []
    for model in models:
        piece = CATALOG.get(model.name)
        if piece is None:
            faults.append(f"{model.name} isn't in the catalog")
            continue
        points = np.concatenate([part.pos for parts in model.slots.values() for part in parts])
        low, high = bounds(piece)
        got_low, got_high = points.min(axis=0), points.max(axis=0)
        for axis, label in enumerate("xyz"):
            front = piece.trim if label == "y" and piece.anchor == "wall" else 0.0
            exact = label == "x" and piece.anchor in ("wall", "front", "ground")
            slack = 0.05 if exact else 1.0
            if got_low[axis] < low[axis] - front - slack or got_high[axis] > high[axis] + slack:
                faults.append(f"{model.name} goes past its box along {label}: {got_low[axis]:.1f} to {got_high[axis]:.1f}, "
                              f"box {low[axis]:.1f} to {high[axis]:.1f}")
            elif got_low[axis] > low[axis] + slack or got_high[axis] < high[axis] - slack:
                faults.append(f"{model.name} doesn't fill its box along {label}: {got_low[axis]:.1f} to {got_high[axis]:.1f}, "
                              f"box {low[axis]:.1f} to {high[axis]:.1f}")
    return faults
