#!/usr/bin/env python3
"""Generate all Sigil Spire pixel art (everything is original) and the rooms.

Requires Pillow. Geometry (2:1 isometric, 32x16 cells) must match main.c.
"""
from pathlib import Path

from PIL import Image, ImageDraw

import make_rooms

RES = Path(__file__).resolve().parent.parent / "res"
ORIGIN_X, ORIGIN_Y = 160, 76


def canvas(w, h, colours, fill=0):
    img = Image.new("P", (w, h), fill)
    flat = []
    colours = colours + ["000000"] * (15 - len(colours)) + ["ffffff"]  # 15: text
    for c in colours[:16]:
        flat.extend(int(c[i:i + 2], 16) for i in (0, 2, 4))
    img.putpalette(flat)
    return img


# Stone palette, replaced per world by main.c:
# 1 outline, 2 top, 3 top dark, 4 left face, 5 right face, 6 wall left, 7 wall right,
# 8 and 9: spike metal, the same in every world
STONE = ["000000", "101018", "a8a8c0", "8888a8", "686888", "484868", "303050", "404060",
         "b8b8c8", "f8f8f8"]


def corner(gx, gy):
    return ORIGIN_X + (gx - gy) * 16, ORIGIN_Y + (gx + gy) * 8


def floor_image():
    img = canvas(320, 224, STONE)
    d = ImageDraw.Draw(img)
    # back walls
    for k in range(8):
        a, b = corner(0, k), corner(0, k + 1)
        d.polygon([a, b, (b[0], b[1] - 40), (a[0], a[1] - 40)], fill=6, outline=1)
        a, b = corner(k, 0), corner(k + 1, 0)
        d.polygon([a, b, (b[0], b[1] - 40), (a[0], a[1] - 40)], fill=7, outline=1)
    for gy in range(8):
        for gx in range(8):
            d.polygon([corner(gx, gy), corner(gx + 1, gy), corner(gx + 1, gy + 1), corner(gx, gy + 1)],
                      fill=3 if (gx + gy) % 2 else 5, outline=4)
    # thickness of the floor slab
    for k in range(8):
        a, b = corner(k, 8), corner(k + 1, 8)
        d.polygon([a, b, (b[0], b[1] + 10), (a[0], a[1] + 10)], fill=4, outline=1)
        a, b = corner(8, k), corner(8, k + 1)
        d.polygon([a, b, (b[0], b[1] + 10), (a[0], a[1] + 10)], fill=7, outline=1)
    return img


def block():
    """32x32: a stone cube, top diamond over two faces."""
    img = canvas(32, 32, STONE)
    d = ImageDraw.Draw(img)
    d.polygon([(0, 8), (15, 15), (15, 31), (0, 23)], fill=4, outline=1)
    d.polygon([(16, 15), (31, 8), (31, 23), (16, 31)], fill=5, outline=1)
    d.polygon([(15, 0), (16, 0), (31, 7), (31, 8), (16, 15), (15, 15), (0, 8), (0, 7)], fill=2, outline=1)
    d.polygon([(15, 3), (24, 7), (15, 12), (7, 7)], outline=3)
    d.line((4, 17, 11, 20), fill=5)
    d.line((20, 24, 27, 20), fill=4)
    return img


# Object palette: 1 outline, 2 wood, 3 wood dark, 4 metal, 5 white, 6 gold,
# 7 red, 8 green, 9 light green, 10 blue, 11 light blue, 12 skin, 13 robe, 14 robe dark
THINGS = ["ff00ff", "101010", "b07838", "704818", "9898a8", "f0f0f8", "f8d030",
          "e03838", "30a048", "80e080", "3870d0", "90c8f8", "f0b890", "209890", "106058"]


def sheet(frames, w, h):
    img = canvas(w * len(frames), h, THINGS)
    for i, f in enumerate(frames):
        img.paste(f, (i * w, 0))
    return img


def crate():
    img = canvas(32, 32, THINGS)
    d = ImageDraw.Draw(img)
    d.polygon([(0, 8), (15, 15), (15, 31), (0, 23)], fill=3, outline=1)
    d.polygon([(16, 15), (31, 8), (31, 23), (16, 31)], fill=2, outline=1)
    d.polygon([(15, 0), (31, 8), (16, 15), (0, 8)], fill=2, outline=1)
    d.line((15, 3, 25, 8), fill=3)
    d.line((6, 8, 15, 12), fill=3)
    d.line((1, 10, 14, 29), fill=2)
    d.line((30, 10, 17, 29), fill=3)
    return img


def plate(pressed):
    img = canvas(32, 16, THINGS)
    d = ImageDraw.Draw(img)
    colour = 8 if pressed else 7
    d.polygon([(15, 2), (27, 8), (16, 13), (4, 8)], fill=colour, outline=1)
    d.polygon([(15, 5), (21, 8), (16, 10), (10, 8)], outline=6)
    return img


def rune(turn):
    img = canvas(16, 16, THINGS)
    d = ImageDraw.Draw(img)
    w = (6, 4, 2, 4)[turn]
    d.polygon([(8, 0), (8 + w, 7), (8, 15), (8 - w, 7)], fill=6, outline=1)
    d.line((8, 3, 8, 11), fill=5)
    return img


def scroll(kind):
    """0 freeze (blue), 1 feather (green)."""
    img = canvas(16, 16, THINGS)
    d = ImageDraw.Draw(img)
    d.rectangle((2, 3, 13, 13), fill=5, outline=1)
    d.rectangle((1, 2, 14, 4), fill=2, outline=1)
    d.rectangle((1, 12, 14, 14), fill=2, outline=1)
    if kind == 0:
        for a, b in (((7, 5), (7, 11)), ((4, 8), (11, 8)), ((5, 6), (10, 10)), ((10, 6), (5, 10))):
            d.line((a, b), fill=10)
    else:
        d.line((5, 11, 11, 5), fill=8, width=2)
        d.line((7, 11, 11, 8), fill=9)
        d.line((5, 8, 8, 5), fill=9)
    return img


def door(open_):
    """32x48 stone arch standing on a cell."""
    img = canvas(32, 48, THINGS)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 14, 27, 43), fill=4, outline=1)
    d.pieslice((4, 2, 27, 26), 180, 360, fill=4, outline=1)
    inner = 11 if open_ else 3
    d.rectangle((8, 16, 23, 43), fill=inner, outline=1)
    d.pieslice((8, 8, 23, 24), 180, 360, fill=inner)
    if open_:
        d.rectangle((12, 18, 19, 40), fill=5)
    else:
        for x in (11, 15, 19):
            d.line((x, 12, x, 43), fill=2)
        d.ellipse((18, 28, 21, 31), fill=6)
    return img


def slime(step):
    img = canvas(24, 16, THINGS)
    d = ImageDraw.Draw(img)
    top = 3 if step else 1
    d.chord((2 - step, top, 21 + step, 28 - top), 180, 360, fill=8, outline=1)
    d.line((2 - step, 14, 21 + step, 14), fill=1)
    d.ellipse((6, top + 3, 9, top + 7), fill=5)
    d.ellipse((13, top + 3, 16, top + 7), fill=5)
    d.point((8, top + 5), fill=1)
    d.point((15, top + 5), fill=1)
    d.line((5, 11, 8, 12), fill=9)
    return img


def ghost(step):
    img = canvas(24, 24, THINGS)
    d = ImageDraw.Draw(img)
    d.pieslice((3, 1, 20, 18), 180, 360, fill=11)
    d.rectangle((3, 9, 20, 18), fill=11)
    for i, x in enumerate(range(3, 20, 6)):
        drop = 3 if (i + step) % 2 else 0
        d.polygon([(x, 18), (x + 3, 20 + drop), (x + 6, 18)], fill=11)
    d.arc((3, 1, 20, 18), 180, 360, fill=5)
    d.ellipse((7, 7, 10, 11), fill=1)
    d.ellipse((13, 7, 16, 11), fill=1)
    return img


def apprentice(facing_away, step, jumping=False):
    """24x32 hooded apprentice with a satchel, facing right (down-right or up-right)."""
    img = canvas(24, 32, THINGS)
    d = ImageDraw.Draw(img)
    lift = -1 if step % 2 else 0
    legs = {0: (0, 0), 1: (-3, 3), 2: (0, 0), 3: (3, -3)}[step]
    if jumping:
        legs = (-3, 3)
    for x, dx in ((9, legs[0]), (14, legs[1])):
        d.line((x, 24, x + dx, 29 if jumping else 30), fill=14, width=3)
        d.line((x + dx - 1, 31 - (2 if jumping else 0), x + dx + 3, 31 - (2 if jumping else 0)), fill=3, width=2)
    d.polygon([(7, 13 + lift), (16, 13 + lift), (19, 26 + lift), (4, 26 + lift)], fill=13, outline=1)
    d.line((7, 20 + lift, 16, 20 + lift), fill=6)
    arm = (3, 16) if jumping else (17, 21 + (step % 2))
    if jumping:
        d.line((8, 15, 3, 9), fill=13, width=3)
        d.line((16, 15, 21, 9), fill=13, width=3)
        d.rectangle((2, 7, 4, 9), fill=12)
        d.rectangle((20, 7, 22, 9), fill=12)
    else:
        d.line((15, 15 + lift, arm[0], arm[1] + lift), fill=14, width=3)
        d.rectangle((arm[0] - 1, arm[1] + lift, arm[0] + 1, arm[1] + 2 + lift), fill=12)
    d.ellipse((6, 2 + lift, 18, 14 + lift), fill=13, outline=1)
    d.polygon([(8, 5 + lift), (3, 1 + lift), (7, 10 + lift)], fill=13, outline=1)
    if facing_away:
        d.line((12, 3 + lift, 12, 13 + lift), fill=14)
        d.rectangle((6, 16 + lift, 11, 21 + lift), fill=2, outline=1)
    else:
        d.ellipse((10, 5 + lift, 17, 13 + lift), fill=12)
        d.point((13, 8 + lift), fill=1)
        d.point((16, 8 + lift), fill=1)
        d.rectangle((3, 19 + lift, 7, 24 + lift), fill=2, outline=1)
        d.line((8, 14 + lift, 5, 19 + lift), fill=3)
    return img


def room_image(grid):
    """Floor plus everything that never moves, painted back to front."""
    img = floor_image()
    d = ImageDraw.Draw(img)
    cube = block()
    mask = cube.point(lambda v: 255 if v else 0, "L")
    heights = make_rooms.HEIGHTS
    for total in range(15):
        for gx in range(8):
            gy = total - gx
            if not 0 <= gy < 8:
                continue
            cx, cy = ORIGIN_X + (gx - gy) * 16, ORIGIN_Y + (gx + gy) * 8 + 8
            code = grid[gy][gx]
            if code == make_rooms.PIT:
                # a hole in the slab, with its two far walls showing
                top, right, low, left = (cx, cy - 8), (cx + 16, cy), (cx, cy + 8), (cx - 16, cy)
                d.polygon([top, right, low, left], fill=1)
                d.polygon([left, top, (cx, cy - 2), (cx - 12, cy + 4)], fill=7)
                d.polygon([top, right, (cx + 12, cy + 4), (cx, cy - 2)], fill=6)
                d.line([top, right, low, left, top], fill=3)
            if code == make_rooms.SPIKE:
                for dx, dy in ((0, -4), (-7, 0), (7, 0), (0, 4)):
                    x, y = cx + dx, cy + dy
                    d.polygon([(x - 3, y + 2), (x, y - 6), (x + 3, y + 2)], fill=8, outline=1)
                    d.line((x, y - 4, x, y), fill=9)
            for layer in range(heights.get(code, 0)):
                img.paste(cube, (cx - 16, cy - 24 - 16 * layer), mask)
    return img


def write_rooms(rooms):
    lines = ['IMAGE floor_img "floor.png" NONE ALL', ""]
    for i, grid in enumerate(rooms):
        room_image(grid).save(RES / f"room{i:02d}.png")
        lines.append(f'IMAGE room{i:02d} "room{i:02d}.png" NONE ALL')
    lines += ["", 'PALETTE pal_block "block.png"', 'PALETTE pal_things "hero.png"']
    (RES / "resources.res").write_text("\n".join(lines) + "\n", newline="\n")
    table = ["// Generated by tools/make_assets.py - do not edit by hand.", '#include "backdrops.h"', "",
             "const Image *const backdrops[ROOM_COUNT] = {"]
    table += ["    " + " ".join(f"&room{i:02d}," for i in range(k, k + 5)) for k in range(0, len(rooms), 5)]
    table.append("};")
    (make_rooms.SRC / "backdrops.c").write_text("\n".join(table) + "\n", newline="\n")
    (make_rooms.SRC / "backdrops.h").write_text(
        "// Generated by tools/make_assets.py - do not edit by hand.\n"
        '#ifndef BACKDROPS_H\n#define BACKDROPS_H\n#include "resources.h"\n#include "rooms.h"\n'
        "extern const Image *const backdrops[ROOM_COUNT];\n#endif\n", newline="\n")


def columns(img):
    """Pixels as the video chip wants them: 8 pixel wide columns, one word per row."""
    px = img.load()
    words = []
    for col in range(img.width // 8):
        for y in range(img.height):
            word = 0
            for x in range(8):
                word = (word << 4) | px[col * 8 + x, y]
            words.append(word)
    return words


def write_art():
    hero = [apprentice(False, i) for i in range(4)] + [apprentice(True, i) for i in range(4)]
    hero += [apprentice(False, 0, True), apprentice(True, 0, True)]
    door_frames = [door(False), door(True)]
    sets = {
        "hero": hero,
        "slime": [slime(0), slime(1)],
        "ghost": [ghost(0), ghost(1)],
        "crate": [crate()],
        "plate": [plate(False), plate(True)],
        "rune": [rune(i) for i in range(4)],
        "scroll": [scroll(0), scroll(1)],
        "doorTop": [f.crop((0, 0, 32, 32)) for f in door_frames],
        "doorLow": [f.crop((0, 32, 32, 48)) for f in door_frames],
        "cube": [block()],
    }
    code = ["// Generated by tools/make_assets.py - do not edit by hand.", '#include "art.h"', ""]
    header = ["// Generated by tools/make_assets.py - do not edit by hand.", "#ifndef ART_H", "#define ART_H",
              "#include <genesis.h>", "",
              "typedef struct\n{\n    u16 width;  // in 8 pixel columns\n    u16 height; // in pixels\n"
              "    u16 frames; // the mirrored frames follow the plain ones\n    const u32 *data;\n} ArtDef;", ""]
    for name, frames in sets.items():
        words = []
        for mirrored in (False, True):
            for f in frames:
                words += columns(f.transpose(Image.FLIP_LEFT_RIGHT) if mirrored else f)
        code.append(f"static const u32 {name}Data[{len(words)}] = {{")
        code += ["    " + ", ".join(f"0x{w:08X}" for w in words[i:i + 8]) + "," for i in range(0, len(words), 8)]
        code.append("};")
        code.append(f"const ArtDef art_{name} = {{ {frames[0].width // 8}, {frames[0].height}, {len(frames)}, {name}Data }};")
        header.append(f"extern const ArtDef art_{name};")
    cube = block().load()
    bits = [sum(0x80000000 >> x for x in range(32) if cube[x, y]) for y in range(32)]
    code.append("const u32 cubeMask[32] = {")
    code += ["    " + ", ".join(f"0x{w:08X}" for w in bits[i:i + 8]) + "," for i in range(0, 32, 8)]
    code.append("};")
    header += ["extern const u32 cubeMask[32];", "#endif"]
    (make_rooms.SRC / "art.c").write_text("\n".join(code) + "\n", newline="\n")
    (make_rooms.SRC / "art.h").write_text("\n".join(header) + "\n", newline="\n")


def hero_sheet():
    # rows: toward the viewer (walk 4), away (walk 4), jump toward, jump away
    img = canvas(24 * 4, 32 * 4, THINGS)
    for i in range(4):
        img.paste(apprentice(False, i), (i * 24, 0))
        img.paste(apprentice(True, i), (i * 24, 32))
    img.paste(apprentice(False, 0, True), (0, 64))
    img.paste(apprentice(True, 0, True), (0, 96))
    return img


def main():
    RES.mkdir(exist_ok=True)
    floor_image().save(RES / "floor.png")
    block().save(RES / "block.png")
    sheet([crate()], 32, 32).save(RES / "crate.png")
    sheet([plate(False), plate(True)], 32, 16).save(RES / "plate.png")
    sheet([rune(i) for i in range(4)], 16, 16).save(RES / "rune.png")
    sheet([scroll(0), scroll(1)], 16, 16).save(RES / "scroll.png")
    sheet([door(False), door(True)], 32, 48).save(RES / "door.png")
    sheet([slime(0), slime(1)], 24, 16).save(RES / "slime.png")
    sheet([ghost(0), ghost(1)], 24, 24).save(RES / "ghost.png")
    hero_sheet().save(RES / "hero.png")
    write_rooms(make_rooms.main())
    write_art()
    (RES / "spikes.png").unlink(missing_ok=True)


if __name__ == "__main__":
    main()
