#!/usr/bin/env python3
"""Generate all Sigil Spire art (everything is original), the rooms and their backgrounds.

Requires Pillow. Geometry (2:1 isometric, 32x16 cells) must match main.c and actors.c.
Characters and objects are drawn in sprites.py.
"""
from PIL import Image, ImageDraw

import make_rooms as m
import sprites as s

RES = s.RES
ORIGIN_X, ORIGIN_Y = 160, 80

# 1 night sky; 2..7 follow the world (set by main.c): top, left face, right face,
# shade, highlight, spikes; 8 star; 15 text
PAL = ["000000", "101030", "c0c0a0", "909070", "606048", "404030", "e8e8c8", "a8a890", "7878a8", "f8d030"]


def slab(img, cx, cy, thick, top=2):
    """A flagstone whose top surface is centred on (cx, cy)."""
    d = ImageDraw.Draw(img)
    left, up, right, low = (cx - 16, cy), (cx - 1, cy - 8), (cx + 15, cy), (cx - 1, cy + 7)
    d.polygon([left, low, (low[0], low[1] + thick), (left[0], left[1] + thick)], fill=3, outline=5)
    d.polygon([low, right, (right[0], right[1] + thick), (low[0], low[1] + thick)], fill=4, outline=5)
    d.polygon([left, up, (cx, cy - 8), right, (cx, cy + 7), low], fill=top, outline=5)
    d.line([(cx - 10, cy), (cx - 1, cy - 4)], fill=6)
    d.line([(cx + 2, cy + 3), (cx + 6, cy + 1)], fill=3)


def shaft(img, cx, bottom):
    """One 16 pixel segment of a pillar: a stone stem with a slanted twist."""
    d = ImageDraw.Draw(img)
    top = bottom - 16
    d.rectangle((cx - 5, top, cx + 4, bottom), fill=3, outline=5)
    d.rectangle((cx + 1, top + 1, cx + 3, bottom - 1), fill=4)
    for y in range(top + 3, bottom, 6):
        d.line((cx - 4, y + 3, cx + 3, y - 1), fill=6)
        d.line((cx - 4, y + 4, cx + 3, y), fill=5)


def pillar(img, cx, cy, height):
    for level in range(height):
        shaft(img, cx, cy - 16 * level)
    slab(img, cx, cy - 16 * height, 5)


def brick(img, cx, cy, level):
    d = ImageDraw.Draw(img)
    top = cy - 16 * (level + 1)
    slab(img, cx, top, 16, top=3)
    for dy in (6, 11):
        d.line((cx - 15, top + dy, cx - 2, top + 7 + dy), fill=5)
        d.line((cx - 1, top + 7 + dy, cx + 14, top + dy), fill=5)
    d.line((cx - 8, top + 5, cx - 8, top + 10), fill=5)
    d.line((cx + 7, top + 9, cx + 7, top + 14), fill=5)


def spikes(img, cx, cy):
    d = ImageDraw.Draw(img)
    for dx, dy in ((0, -4), (-8, 0), (0, 2), (8, 0), (-4, 4), (4, 4), (-4, -2), (4, -2)):
        x, y = cx + dx, cy + dy + 8
        d.line((x - 2, y, x, y - 7), fill=7)
        d.line((x + 2, y, x, y - 7), fill=5)
        d.point((x, y - 8), fill=6)


def pad(img, cx, cy):
    """A small round stone on a stem, standing over the spikes."""
    spikes(img, cx, cy)
    d = ImageDraw.Draw(img)
    d.line((cx, cy + 3, cx, cy + 12), fill=4, width=3)
    d.ellipse((cx - 12, cy - 5, cx + 12, cy + 7), fill=4, outline=5)
    d.ellipse((cx - 12, cy - 7, cx + 12, cy + 4), fill=2, outline=5)
    d.arc((cx - 8, cy - 5, cx + 8, cy + 2), 180, 300, fill=6)


def arrow(img, cx, cy, side, big=True):
    """A solid arrow lying on the floor, pointing out of the room."""
    dx, dy = m.SIDES[side]
    px, py = -dy, dx

    def at(u, v):
        wx, wy = dx * u + px * v, dy * u + py * v  # offset in cells
        return (cx + (wx - wy) * 16, cy + (wx + wy) * 8)

    k = 1.75 if big else 1.25
    shape = [(-0.34 * k, -0.10 * k), (0.02 * k, -0.10 * k), (0.02 * k, -0.24 * k), (0.36 * k, 0.0),
             (0.02 * k, 0.24 * k), (0.02 * k, 0.10 * k), (-0.34 * k, 0.10 * k)]
    points = [at(u, v) for u, v in shape]
    d = ImageDraw.Draw(img)
    d.polygon(points, fill=9, outline=1)
    inner = [at(u * 0.5 + 0.02 * k, v * 0.45) for u, v in shape]
    d.polygon(inner, fill=9)


def stub(img, side):
    """A short piece of bridge running off the edge of the room."""
    dx, dy = m.SIDES[side]
    gx, gy = m.EXIT_CELL[side][0] + dx, m.EXIT_CELL[side][1] + dy
    slab(img, ORIGIN_X + (gx - gy) * 16, ORIGIN_Y + (gx + gy) * 8 + 8, 6)


def sky():
    img = s.canvas(320, 224, PAL, 1)
    d = ImageDraw.Draw(img)
    for i in range(46):
        d.point(((i * 97 + 13) % 320, 18 + (i * 53) % 200), fill=8)
    return img


def room_image(room):
    """Everything that never moves, painted back to front."""
    img = sky()
    sides = room["sides"]
    inner = {}
    posts = set()
    exits = {m.EXIT_CELL[side] for side in sides}
    for side in sides:
        ex, ey = m.EXIT_CELL[side]
        inner[(ex, ey)] = side
        posts |= {(ex + m.SIDES[side][1], ey + m.SIDES[side][0]), (ex - m.SIDES[side][1], ey - m.SIDES[side][0])}
        inner[(ex - m.SIDES[side][0], ey - m.SIDES[side][1])] = side
    for side in sides:
        if side >= 2:
            stub(img, side)
    for total in range(15):
        for gx in range(8):
            gy = total - gx
            if not 0 <= gy < 8:
                continue
            code = room["ground"][gy][gx]
            cx, cy = ORIGIN_X + (gx - gy) * 16, ORIGIN_Y + (gx + gy) * 8 + 8
            if code == m.SPIKE:
                spikes(img, cx, cy)
            elif code == m.PAD:
                pad(img, cx, cy)
            elif code != m.VOID:
                slab(img, cx, cy, 6)
                if (gx, gy) in inner:
                    arrow(img, cx, cy, inner[(gx, gy)], big=(gx, gy) in exits)
                if code in (m.PILLAR1, m.PILLAR2, m.PILLAR3):
                    pillar(img, cx, cy, m.HEIGHT[code])
                    if (gx, gy) in posts:
                        # a small lamp on top of each gate post
                        top = cy - 16 * m.HEIGHT[code] - 12
                        ImageDraw.Draw(img).polygon([(cx - 1, top - 6), (cx + 4, top), (cx - 1, top + 6), (cx - 6, top)],
                                                    fill=9, outline=1)
                elif code in (m.WALL1, m.WALL2):
                    for level in range(m.HEIGHT[code]):
                        brick(img, cx, cy, level)
    for side in sides:
        if side < 2:
            stub(img, side)
    return img


def portal(open_):
    """A free standing ring of light, 32x48."""
    img, d = s.canvas(32, 48, s.THINGS), None
    d = ImageDraw.Draw(img)
    d.ellipse((4, 4, 27, 41), fill=1, outline=4)
    d.ellipse((6, 6, 25, 39), outline=6 if open_ else 4, width=2)
    if open_:
        d.ellipse((9, 10, 22, 35), fill=10)
        d.ellipse((12, 15, 19, 30), fill=11)
        d.ellipse((14, 19, 17, 26), fill=5)
    else:
        d.line((10, 14, 21, 31), fill=7, width=2)
        d.line((21, 14, 10, 31), fill=7, width=2)
    d.polygon([(8, 42), (15, 38), (24, 42), (16, 46)], fill=4, outline=1)
    return img


def shapes():
    """Silhouettes used to hide actors: masonry block, pillar stem, pillar top.

    Each is 32x32 with its top left at (cx - 16, cy - 24 - 16 * level)."""
    block = s.canvas(32, 32, PAL)
    brick(block, 16, 24, 0)
    stem = s.canvas(32, 32, PAL)
    shaft(stem, 16, 24)
    cap = s.canvas(32, 32, PAL)
    slab(cap, 16, 8, 5)
    return [[sum(0x80000000 >> x for x in range(32) if q.load()[x, y]) for y in range(32)] for q in (block, stem, cap)]


def bar_tile(full):
    img = s.canvas(8, 8, s.THINGS)
    ImageDraw.Draw(img).rectangle((0, 2, 6, 5), fill=6 if full else 3, outline=1)
    px = img.load()
    return [sum(px[x, y] << (28 - 4 * x) for x in range(8)) for y in range(8)]


def write_art():
    hero = [s.apprentice(False, i) for i in range(4)] + [s.apprentice(True, i) for i in range(4)]
    hero += [s.apprentice(False, 0, True), s.apprentice(True, 0, True)]
    gates = [portal(False), portal(True)]
    sets = {
        "hero": hero, "slime": [s.slime(0), s.slime(1)], "ghost": [s.ghost(0), s.ghost(1)],
        "crate": [s.crate()], "plate": [s.plate(False), s.plate(True)], "rune": [s.rune(i) for i in range(4)],
        "scroll": [s.scroll(0), s.scroll(1)],
        "doorTop": [f.crop((0, 0, 32, 32)) for f in gates], "doorLow": [f.crop((0, 32, 32, 48)) for f in gates],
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
                words += s.columns(f.transpose(Image.FLIP_LEFT_RIGHT) if mirrored else f)
        code.append(f"static const u32 {name}Data[{len(words)}] = {{")
        code += ["    " + ", ".join(f"0x{w:08X}" for w in words[i:i + 8]) + "," for i in range(0, len(words), 8)]
        code.append("};")
        code.append(f"const ArtDef art_{name} = {{ {frames[0].width // 8}, {frames[0].height}, {len(frames)}, {name}Data }};")
        header.append(f"extern const ArtDef art_{name};")
    code.append("const u32 shapeMask[3][32] = {")
    code += ["    { " + ", ".join(f"0x{w:08X}" for w in mask) + " }," for mask in shapes()]
    code.append("};")
    code.append("const u32 barTiles[16] = { " + ", ".join(f"0x{w:08X}" for w in bar_tile(True) + bar_tile(False)) + " };")
    header += ["extern const u32 shapeMask[3][32];", "extern const u32 barTiles[16];", "#endif"]
    (m.SRC / "art.c").write_text("\n".join(code) + "\n", newline="\n")
    (m.SRC / "art.h").write_text("\n".join(header) + "\n", newline="\n")


def write_rooms(rooms):
    RES.mkdir(exist_ok=True)
    for old in RES.glob("*.png"):
        old.unlink()
    sky().save(RES / "floor.png")
    s.apprentice(False, 0).save(RES / "hero.png")
    lines = ['IMAGE floor_img "floor.png" NONE ALL', 'PALETTE pal_things "hero.png"', ""]
    for i, room in enumerate(rooms):
        room_image(room).save(RES / f"room{i:02d}.png")
        lines.append(f'IMAGE room{i:02d} "room{i:02d}.png" NONE ALL')
    (RES / "resources.res").write_text("\n".join(lines) + "\n", newline="\n")
    table = ["// Generated by tools/make_assets.py - do not edit by hand.", '#include "backdrops.h"', "",
             "const Image *const backdrops[ROOM_COUNT] = {"]
    table += ["    " + " ".join(f"&room{i:02d}," for i in range(k, k + 5)) for k in range(0, len(rooms), 5)]
    table.append("};")
    (m.SRC / "backdrops.c").write_text("\n".join(table) + "\n", newline="\n")
    (m.SRC / "backdrops.h").write_text(
        "// Generated by tools/make_assets.py - do not edit by hand.\n"
        '#ifndef BACKDROPS_H\n#define BACKDROPS_H\n#include "resources.h"\n#include "rooms.h"\n'
        "extern const Image *const backdrops[ROOM_COUNT];\n#endif\n", newline="\n")


def main():
    write_rooms(m.main())
    write_art()


if __name__ == "__main__":
    main()
