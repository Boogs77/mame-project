#!/usr/bin/env python3
"""Generate all Rooftop Rivals pixel art (everything is original). Requires Pillow.

Two cats lob flower pots at each other across a night time skyline.
"""
from pathlib import Path

from PIL import Image, ImageDraw

RES = Path(__file__).resolve().parent.parent / "res"


def canvas(w, h, colours):
    img = Image.new("P", (w, h), 0)
    flat = []
    for c in colours + ["000000"] * (16 - len(colours)):
        flat.extend(int(c[i:i + 2], 16) for i in (0, 2, 4))
    img.putpalette(flat)
    return img


# 0 clear, 1 outline, 2 fur, 3 fur shade, 4 muzzle, 5 eye, 6 nose, 7 collar
GINGER = ["ff00ff", "101010", "f09030", "b05818", "ffe8c0", "80f060", "f06080", "e02020"]
GREY = ["ff00ff", "101010", "a8b0c0", "606878", "f0f0f8", "f8d830", "f06080", "2060e0"]
# 0 clear, 1 outline, 2 clay, 3 clay shade, 4 leaf, 5 flower, 6 yellow, 7 white, 8 red, 9 orange
PROPS = ["ff00ff", "101010", "d06830", "904018", "30a040", "f060a0", "f8d830", "ffffff",
         "e02820", "f89020"]


def cat(pose):
    """A 24x24 sitting cat facing right. pose: sit, blink, wind, throw, cheer, hit."""
    img = canvas(24, 24, GINGER)
    d = ImageDraw.Draw(img)
    # tail
    tail = {"cheer": [(5, 19), (2, 12), (3, 6)], "hit": [(5, 19), (1, 15), (0, 9)]}.get(
        pose, [(6, 20), (2, 19), (1, 14), (3, 11)])
    d.line(tail, fill=1, width=4)
    d.line(tail, fill=2, width=2)
    # body
    d.ellipse((4, 11, 17, 23), fill=2, outline=1)
    d.ellipse((10, 14, 15, 21), fill=4)
    d.line((7, 14, 7, 17), fill=3)
    d.line((9, 13, 9, 16), fill=3)
    # head with ears
    d.polygon([(8, 5), (9, 0), (13, 4)], fill=2, outline=1)
    d.polygon([(15, 4), (19, 0), (20, 5)], fill=2, outline=1)
    d.ellipse((8, 3, 21, 14), fill=2, outline=1)
    d.line((14, 4, 14, 6), fill=3)
    d.ellipse((13, 9, 20, 13), fill=4)
    if pose in ("blink", "cheer"):
        d.line((11, 8, 13, 8), fill=1)
        d.line((17, 8, 19, 8), fill=1)
    elif pose == "hit":
        for x in (11, 17):
            d.line((x, 6, x + 2, 9), fill=1)
            d.line((x + 2, 6, x, 9), fill=1)
    else:
        for x in (11, 17):
            d.rectangle((x, 7, x + 2, 9), fill=5)
            d.line((x + 1, 7, x + 1, 9), fill=1)
    d.point((17, 10), fill=6)
    d.line((9, 14, 17, 14), fill=7, width=1)
    # paws
    arm = {"wind": [(10, 16), (4, 8)], "throw": [(14, 16), (22, 11)],
           "cheer": [(9, 15), (5, 6)]}.get(pose)
    if arm:
        d.line(arm, fill=1, width=4)
        d.line(arm, fill=2, width=2)
    if pose == "cheer":
        d.line([(15, 15), (22, 8)], fill=1, width=4)
        d.line([(15, 15), (22, 8)], fill=2, width=2)
    d.ellipse((7, 20, 12, 23), fill=4, outline=1)
    d.ellipse((13, 20, 18, 23), fill=4, outline=1)
    return img


def cat_sheet(pal):
    # Rows used by main.c: idle (sit, blink), wind, throw, cheer, hit
    rows = [["sit", "blink"], ["wind"], ["throw"], ["cheer"], ["hit"]]
    img = canvas(48, 24 * len(rows), pal)
    for r, poses in enumerate(rows):
        for c, p in enumerate(poses):
            img.paste(cat(p), (c * 24, r * 24))
    return img


def flowerpot():
    """16x16, four frames of a tumbling pot."""
    one = canvas(16, 16, PROPS)
    d = ImageDraw.Draw(one)
    d.polygon([(4, 7), (11, 7), (10, 13), (5, 13)], fill=2, outline=1)
    d.rectangle((3, 6, 12, 8), fill=2, outline=1)
    d.line((9, 9, 9, 12), fill=3)
    d.line((7, 6, 6, 3), fill=4)
    d.line((8, 6, 10, 3), fill=4)
    d.ellipse((4, 1, 7, 4), fill=5)
    d.point((5, 2), fill=6)
    img = canvas(64, 16, PROPS)
    for f in range(4):
        img.paste(one.rotate(-90 * f), (f * 16, 0))
    return img


def burst():
    """32x32, four frames: a crash of soil, petals and shards."""
    import random
    rng = random.Random(3)
    img = canvas(128, 32, PROPS)
    d = ImageDraw.Draw(img)
    for f, (radius, colours) in enumerate(((6, (7, 6, 9)), (11, (6, 9, 8)), (14, (9, 2, 5)), (15, (3, 4, 5)))):
        o = f * 32
        for _ in range(34 - f * 5):
            x = o + 16 + rng.randint(-radius, radius)
            y = 16 + rng.randint(-radius, radius)
            s = max(1, 4 - f)
            if (x - o - 16) ** 2 + (y - 16) ** 2 <= radius * radius:
                d.ellipse((x - s, y - s, x + s, y + s), fill=rng.choice(colours))
    return img


def moon():
    """24x24, two frames: calm and surprised."""
    # Uses the prop colours, since both share one hardware palette.
    img = canvas(48, 24, PROPS)
    d = ImageDraw.Draw(img)
    for f in range(2):
        o = f * 24
        d.ellipse((o + 2, 2, o + 21, 21), fill=6, outline=9)
        for cx, cy, r in ((7, 7, 2), (16, 17, 2), (17, 6, 1)):
            d.ellipse((o + cx - r, cy - r, o + cx + r, cy + r), fill=9)
        if f == 0:
            d.line((o + 7, 11, o + 10, 11), fill=1)
            d.line((o + 14, 11, o + 17, 11), fill=1)
            d.arc((o + 8, 11, o + 16, 17), 30, 150, fill=1)
        else:
            d.ellipse((o + 7, 8, o + 10, 12), fill=1)
            d.ellipse((o + 14, 8, o + 17, 12), fill=1)
            d.ellipse((o + 10, 14, o + 14, 19), fill=1)
    return img


def main():
    RES.mkdir(exist_ok=True)
    cat_sheet(GINGER).save(RES / "cat1.png")
    cat_sheet(GREY).save(RES / "cat2.png")
    flowerpot().save(RES / "pot.png")
    burst().save(RES / "burst.png")
    moon().save(RES / "moon.png")
    print("assets written")


if __name__ == "__main__":
    main()
