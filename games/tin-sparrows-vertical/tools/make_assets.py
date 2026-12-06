#!/usr/bin/env python3
"""Generate all Tin Sparrows V pixel art and level data (everything is original).

VERTICAL VERSION. The game logic runs in hardware space (320x224) exactly like the horizontal
game; MAME shows it with -rol (rotated left), so the picture is upright on a vertical screen
(224x320). Everything is therefore drawn and laid out rotated 90 degrees clockwise here, in
hardware space: displayed point (ux, uy) in a W x H picture is hardware point (H - 1 - uy, ux).

Writes indexed PNGs into ../res and C sources into ../src. Requires Pillow.
"""
import random
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "res"
SRC = ROOT / "src"


def rgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def save_indexed(path, rows, palette):
    img = Image.new("P", (len(rows[0]), len(rows)))
    flat = []
    for colour in palette:
        flat.extend(rgb(colour))
    img.putpalette(flat)
    img.putdata([v for row in rows for v in row])
    img.save(path)


# ---------------------------------------------------------------- sprites
# Sprite palette slots: 1 outline, 2 helmet, 3 helmet shine, 4 skin,
# 5 uniform, 6 uniform dark, 7 gun, 8 boots
SQUAD_PAL = ["ff00ff", "202020", "a0a0b0", "e8e8f0", "e0a878", "2080a0",
             "105068", "606060", "503018"] + ["000000"] * 7
FOE_PAL = ["ff00ff", "202020", "804020", "c07038", "d09868", "a83028",
           "681818", "606060", "281808"] + ["000000"] * 7
# Effects: 1 outline, 2 dark red, 3 orange, 4 yellow, 5 white, 6 smoke,
# 7 wood, 8 wood dark, 9 olive
FX_PAL = ["ff00ff", "202020", "a02010", "f07810", "f8d830", "ffffff",
          "808080", "b07830", "704818", "607028"] + ["000000"] * 6

SOLDIER_DOWN = [
    "................",
    ".....111111.....",
    "....12332221....",
    "...1233222221...",
    "...1222222221...",
    "...1111111111...",
    "....14144141....",
    "....14444441....",
    "...1655555561...",
    "..145555555541..",
    "..141577775141..",
    "...1156776511...",
    "....16666661....",
]
LEGS_A = [
    "....1661.1661...",
    "....1881..11....",
    "....111.........",
]
LEGS_B = [
    "...1661.1661....",
    "....11..1881....",
    ".........111....",
]
SOLDIER_UP = [
    ".......77.......",
    ".....11771......",
    "....12332221....",
    "...1233222221...",
    "...1222222221...",
    "...1222222221...",
    "....11111111....",
    ".....144441.....",
    "...1655555561...",
    "..145566665541..",
    "..141566665141..",
    "...1156666511...",
    "....16666661....",
]
SOLDIER_SIDE = [
    "................",
    "......11111.....",
    ".....1233221....",
    "....123322221...",
    "....122222221...",
    "....1111111111..",
    ".....1444141....",
    ".....1444441....",
    "....16555551....",
    "....165554411111",
    "....165544777771",
    "....16655551111.",
    ".....166661.....",
]
SIDE_LEGS_A = [
    "....1661661.....",
    "...188111881....",
    "...111...111....",
]
SIDE_LEGS_B = [
    ".....16661......",
    ".....18881......",
    ".....11111......",
]
SOLDIER_DOWNED = [
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "..1111..........",
    ".123321..1111...",
    ".12222111555511.",
    ".11111445555661.",
    "..144455665566881",
    "...1116666111881",
    "......1111...11.",
]


def rot(img):
    """Rotate a picture (list of rows) 90 degrees clockwise: displayed top goes to the hardware right."""
    return [list(r) for r in zip(*img[::-1])]


def flip(img):
    return [row[::-1] for row in img]


def art(lines, width=16):
    return [[0 if c == "." else int(c, 16) for c in line[:width].ljust(width, ".")]
            for line in lines]


def soldier_sheet():
    # Rows by hardware facing: 0 west (shown facing down), 1 east (shown facing up),
    # 2 shown facing right, 3 shown facing left, 4 downed.
    side = [art(SOLDIER_SIDE + SIDE_LEGS_A), art(SOLDIER_SIDE + SIDE_LEGS_B)]
    frames = [
        [rot(art(SOLDIER_DOWN + LEGS_A)), rot(art(SOLDIER_DOWN + LEGS_B))],
        [rot(art(SOLDIER_UP + LEGS_A)), rot(art(SOLDIER_UP + LEGS_B))],
        [rot(f) for f in side],
        [rot(flip(f)) for f in side],
        [rot(art(SOLDIER_DOWNED))],
    ]
    return sheet(frames, 16, 16)


def sheet(anims, w, h):
    cols = max(len(a) for a in anims)
    out = [[0] * (w * cols) for _ in range(h * len(anims))]
    for ay, anim in enumerate(anims):
        for fx, frame in enumerate(anim):
            for y in range(h):
                for x in range(w):
                    out[ay * h + y][fx * w + x] = frame[y][x]
    return out


def disc(size, circles):
    out = [[0] * size for _ in range(size)]
    for cx, cy, r, colour in circles:
        for y in range(size):
            for x in range(size):
                if (x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r:
                    out[y][x] = colour
    return out


def bullet():
    return rot(disc(8, [(4, 4, 2.2, 1), (4, 4, 1.3, 4)]))


def grenade_sheet():
    small = disc(8, [(4, 4, 2.4, 1), (4, 4, 1.5, 9)])
    big = disc(8, [(4, 4, 4, 1), (4, 4, 3, 9), (3, 3, 1.2, 4)])
    return sheet([[rot(small), rot(big)]], 8, 8)


def explosion_sheet():
    rng = random.Random(7)

    def blob(colours, radius, count, spread):
        circles = []
        for colour in colours:
            for _ in range(count):
                circles.append((16 + rng.uniform(-spread, spread),
                                16 + rng.uniform(-spread, spread),
                                radius * rng.uniform(0.6, 1.0), colour))
            radius *= 0.7
            spread *= 0.7
        return disc(32, circles)

    frames = [rot(f) for f in (blob([3, 4, 5], 8, 5, 4), blob([2, 3, 4], 10, 7, 7),
                               blob([1, 2, 3], 9, 8, 9), blob([1, 6], 5, 7, 11))]
    return sheet([frames], 32, 32)


def crate():
    out = [[0] * 16 for _ in range(16)]
    for y in range(3, 15):
        for x in range(2, 14):
            edge = x in (2, 13) or y in (3, 14)
            brace = x - 2 == y - 3 or x in (3, 12) or y in (4, 13)
            out[y][x] = 1 if edge else (8 if brace else 7)
    for x, y in ((7, 7), (8, 7), (7, 8), (8, 8), (7, 9), (8, 9), (8, 6), (9, 6)):
        out[y][x] = 9
    return rot(out)


def arrow_sheet():
    """16x16 yellow arrows, eight frames clockwise from north."""
    big = Image.new("P", (64, 64), 0)
    pixels = big.load()
    shape = [(32, 4), (56, 34), (42, 34), (42, 60), (22, 60), (22, 34), (8, 34)]
    from PIL import ImageDraw
    ImageDraw.Draw(big).polygon(shape, fill=4, outline=1)
    ImageDraw.Draw(big).line(shape + [shape[0]], fill=1, width=7)
    frames = [[list(row) for row in zip(*[iter(big.rotate(-45 * i).resize((16, 16), Image.NEAREST).getdata())] * 16)]
              for i in range(8)]
    # Hardware frame i points along hardware direction i; hardware east is displayed north.
    frames = [rot(frames[(i - 2) % 8]) for i in range(8)]
    return sheet([frames], 16, 16)


# ---------------------------------------------------------------- terrain
# Terrain palette: 0 backdrop, 1 grass dark, 2 grass, 3 grass light,
# 4 dirt, 5 dirt dark, 6 water, 7 water light, 8 leaf dark, 9 leaf,
# 10 trunk, 11 rock, 12 rock light, 13 roof, 14 black, 15 white (also text)
TERRAIN_PAL = ["000000", "386818", "488020", "60a028", "b09050", "88683c",
               "2050a0", "5090d0", "184810", "307018", "603810", "707078",
               "a8a8b0", "b04828", "101010", "ffffff"]

T_GRASS, T_TUFT, T_DIRT, T_WATER, T_TREE, T_ROCK = range(6)
T_HUT, T_RUBBLE = 6, 10  # four metatiles each: TL, TR, BL, BR


def grass(rng, tufts):
    t = [[2] * 16 for _ in range(16)]
    for _ in range(14):
        t[rng.randrange(16)][rng.randrange(16)] = rng.choice((1, 3))
    for _ in range(tufts):
        x, y = rng.randrange(1, 14), rng.randrange(3, 15)
        for dx, dy, c in ((0, 0, 1), (1, -1, 3), (2, 0, 1), (1, 0, 3), (0, -2, 3)):
            t[y + dy][x + dx] = c
    return t


def speckled(rng, base, spots, count):
    t = [[base] * 16 for _ in range(16)]
    for _ in range(count):
        t[rng.randrange(16)][rng.randrange(16)] = spots
    return t


def water(rng):
    t = [[6] * 16 for _ in range(16)]
    for y, x in ((3, 2), (7, 9), (11, 4), (14, 11)):
        for dx in range(4):
            t[y - (1 if dx in (1, 2) else 0)][(x + dx) % 16] = 7
    return t


def tree(rng):
    t = grass(rng, 0)
    for y in range(11, 16):
        for x in range(6, 10):
            t[y][x] = 10
    for y, row in enumerate(disc(16, [(8, 7, 7.5, 14), (8, 7, 6.6, 8),
                                      (7, 5, 4.2, 9), (6, 4, 1.8, 3)])):
        for x, v in enumerate(row):
            if v:
                t[y][x] = v
    return t


def rock(rng):
    t = grass(rng, 1)
    for y, row in enumerate(disc(16, [(8, 9, 6.5, 14), (8, 9, 5.6, 11),
                                      (6, 7, 2.8, 12)])):
        for x, v in enumerate(row):
            if v:
                t[y][x] = v
    return t


def hut(rng):
    big = [[0] * 32 for _ in range(32)]
    ground = [grass(rng, 1) for _ in range(4)]
    for y in range(32):
        for x in range(32):
            big[y][x] = ground[(y // 16) * 2 + x // 16][y % 16][x % 16]
    for y in range(2, 18):  # roof
        inset = max(0, 10 - y)
        for x in range(1 + inset, 31 - inset):
            edge = x in (1 + inset, 30 - inset) or y in (2, 17)
            big[y][x] = 14 if edge else (5 if (y % 4 == 0) else 13)
    for y in range(18, 30):  # walls
        for x in range(4, 28):
            edge = x in (4, 27) or y == 29
            big[y][x] = 14 if edge else (10 if x % 4 == 0 else 5)
    for y in range(21, 29):  # door
        for x in range(13, 19):
            big[y][x] = 14
    return big


def rubble(rng):
    big = [[0] * 32 for _ in range(32)]
    for y in range(32):
        for x in range(32):
            big[y][x] = rng.choice((1, 2, 2, 5))
    for _ in range(46):
        x, y, c = rng.randrange(4, 26), rng.randrange(6, 27), rng.choice((14, 10, 11, 5))
        for dx in range(rng.randrange(2, 6)):
            big[y][x + dx] = c
            big[y + 1][x + dx] = 14
    return big


def quarters(big):
    return [[row[ox:ox + 16] for row in big[oy:oy + 16]]
            for oy in (0, 16) for ox in (0, 16)]


def terrain_tiles():
    rng = random.Random(1993)
    singles = [grass(rng, 0), grass(rng, 4), speckled(rng, 4, 5, 28), water(rng), tree(rng), rock(rng)]
    return ([rot(t) for t in singles] + quarters(rot(hut(rng))) + quarters(rot(rubble(rng))))


# ---------------------------------------------------------------- levels
U_W, U_H = 40, 48  # displayed map size in metatiles of 16x16 pixels
MAP_W, MAP_H = U_H, U_W  # hardware map: rotated clockwise


def make_level(seed, huts, ponds, trees, foes, crates, name):
    rng = random.Random(seed)
    grid = [[T_TUFT if rng.random() < 0.12 else T_GRASS for _ in range(U_W)]
            for _ in range(U_H)]
    start = (U_W // 2, U_H - 5)

    def near_start(x, y, r):
        return abs(x - start[0]) <= r and abs(y - start[1]) <= r

    for _ in range(ponds):
        cx, cy = rng.randrange(4, U_W - 4), rng.randrange(6, U_H - 12)
        rx, ry = rng.randrange(2, 6), rng.randrange(2, 4)
        for y in range(U_H):
            for x in range(U_W):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1:
                    grid[y][x] = T_WATER

    for _ in range(trees):
        cx, cy = rng.randrange(U_W), rng.randrange(U_H)
        for _ in range(rng.randrange(3, 9)):
            x, y = cx + rng.randrange(-2, 3), cy + rng.randrange(-2, 3)
            if 0 <= x < U_W and 0 <= y < U_H and not near_start(x, y, 4):
                grid[y][x] = T_ROCK if rng.random() < 0.18 else T_TREE

    placed = []
    while len(placed) < huts:
        x, y = rng.randrange(3, U_W - 5), rng.randrange(3, U_H // 2 + 6)
        if all(abs(x - a) > 7 or abs(y - b) > 7 for a, b in placed):
            placed.append((x, y))

    def path(a, b):
        x, y = a
        while (x, y) != b:
            if x != b[0] and (y == b[1] or rng.random() < 0.5):
                x += 1 if b[0] > x else -1
            else:
                y += 1 if b[1] > y else -1
            for px in (x, x + 1):
                if 0 <= px < U_W:
                    grid[y][px] = T_DIRT

    # Dirt paths guarantee every hut can be reached on foot.
    previous = start
    for x, y in sorted(placed, key=lambda p: -p[1]):
        path(previous, (x, y + 2))
        previous = (x, y + 2)

    for x, y in placed:
        for dy in range(-1, 3):
            for dx in range(-1, 3):
                if grid[y + dy][x + dx] in (T_TREE, T_ROCK, T_WATER):
                    grid[y + dy][x + dx] = T_GRASS
        grid[y][x], grid[y][x + 1] = T_HUT, T_HUT + 1
        grid[y + 1][x], grid[y + 1][x + 1] = T_HUT + 2, T_HUT + 3

    for i in range(U_W):
        grid[0][i] = grid[U_H - 1][i] = T_TREE
    for j in range(U_H):
        grid[j][0] = grid[j][U_W - 1] = T_TREE

    for y in range(start[1] - 2, start[1] + 3):
        for x in range(start[0] - 3, start[0] + 4):
            if grid[y][x] != T_DIRT:
                grid[y][x] = T_GRASS

    def free_spot(min_y, max_y):
        while True:
            x, y = rng.randrange(2, U_W - 2), rng.randrange(min_y, max_y)
            if grid[y][x] in (T_GRASS, T_TUFT, T_DIRT) and not near_start(x, y, 9):
                return x, y

    foe_spots = [free_spot(2, U_H - 10) for _ in range(foes)]
    crate_spots = [free_spot(6, U_H - 6) for _ in range(crates)]
    return to_hardware(grid, start, placed, foe_spots, crate_spots, name)


def to_hardware(grid, start, huts, foes, crates, name):
    """Rotate a displayed level 90 degrees clockwise: cell (x, y) becomes (U_H - 1 - y, x)."""
    def cell(p):
        return (U_H - 1 - p[1], p[0])

    hw = [[0] * MAP_W for _ in range(MAP_H)]
    for y in range(U_H):
        for x in range(U_W):
            hx, hy = cell((x, y))
            hw[hy][hx] = grid[y][x]
    hut_cells = []
    for x, y in huts:
        ox, oy = U_H - 2 - y, x  # top-left cell of the rotated 2x2 hut
        for i in range(4):
            hw[oy + (i >> 1)][ox + (i & 1)] = T_HUT + i
        hut_cells.append((ox, oy))
    return {"name": name, "grid": hw, "start": cell(start), "huts": hut_cells,
            "foes": [cell(p) for p in foes], "crates": [cell(p) for p in crates]}


LEVELS = [
    make_level(11, huts=2, ponds=2, trees=34, foes=5, crates=3, name="FIRST FLIGHT"),
    make_level(25, huts=3, ponds=6, trees=40, foes=7, crates=3, name="WET FEATHERS"),
    make_level(42, huts=4, ponds=4, trees=62, foes=9, crates=4, name="THE LONG HEDGE"),
]


# ---------------------------------------------------------------- output
def pairs(items):
    flat = [str(v) for p in items for v in p]
    return ", ".join(flat)


def write_levels():
    header = [
        "// Generated by tools/make_assets.py - do not edit by hand.",
        "#ifndef LEVELS_H",
        "#define LEVELS_H",
        "#include <genesis.h>",
        "",
        f"#define MAP_W {MAP_W}",
        f"#define MAP_H {MAP_H}",
        f"#define LEVEL_COUNT {len(LEVELS)}",
        f"#define T_GRASS {T_GRASS}",
        f"#define T_WATER {T_WATER}",
        f"#define T_TREE {T_TREE}",
        f"#define T_ROCK {T_ROCK}",
        f"#define T_HUT {T_HUT}",
        f"#define T_RUBBLE {T_RUBBLE}",
        "#define MAX_HUTS 4",
        "",
        "typedef struct",
        "{",
        "    const char *name;",
        "    const u8 *map;",
        "    u8 startX, startY;",
        "    u8 hutCount, foeCount, crateCount;",
        "    const u8 *huts, *foes, *crates; // x,y pairs in metatiles",
        "} Level;",
        "",
        "extern const Level levels[LEVEL_COUNT];",
        "#endif",
        "",
    ]
    body = ["// Generated by tools/make_assets.py - do not edit by hand.",
            '#include "levels.h"', ""]
    for i, lv in enumerate(LEVELS):
        body.append(f"static const u8 map{i}[MAP_W * MAP_H] = {{")
        for row in lv["grid"]:
            body.append("    " + ",".join(str(v) for v in row) + ",")
        body.append("};")
        for key in ("huts", "foes", "crates"):
            body.append(f"static const u8 {key}{i}[] = {{ {pairs(lv[key])} }};")
        body.append("")
    body.append("const Level levels[LEVEL_COUNT] = {")
    for i, lv in enumerate(LEVELS):
        body.append(
            f'    {{ "{lv["name"]}", map{i}, {lv["start"][0]}, {lv["start"][1]}, '
            f'{len(lv["huts"])}, {len(lv["foes"])}, {len(lv["crates"])}, '
            f"huts{i}, foes{i}, crates{i} }},")
    body.append("};")
    (SRC / "levels.h").write_text("\n".join(header), newline="\n")
    (SRC / "levels.c").write_text("\n".join(body) + "\n", newline="\n")


def main():
    RES.mkdir(exist_ok=True)
    SRC.mkdir(exist_ok=True)
    save_indexed(RES / "squad.png", soldier_sheet(), SQUAD_PAL)
    save_indexed(RES / "foe.png", soldier_sheet(), FOE_PAL)
    save_indexed(RES / "bullet.png", bullet(), FX_PAL)
    save_indexed(RES / "grenade.png", grenade_sheet(), FX_PAL)
    save_indexed(RES / "boom.png", explosion_sheet(), FX_PAL)
    save_indexed(RES / "crate.png", crate(), FX_PAL)
    save_indexed(RES / "arrow.png", arrow_sheet(), FX_PAL)
    # Terrain: each 16x16 metatile is one row of the tileset image, in order.
    rows = [row for tile in terrain_tiles() for row in tile]
    save_indexed(RES / "terrain.png", rows, TERRAIN_PAL)
    write_levels()
    print("assets written")


if __name__ == "__main__":
    main()
