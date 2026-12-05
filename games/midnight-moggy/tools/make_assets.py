#!/usr/bin/env python3
"""Generate all Midnight Moggy pixel art (everything is original). Requires Pillow."""
from pathlib import Path

from PIL import Image, ImageDraw

RES = Path(__file__).resolve().parent.parent / "res"


def canvas(w, h, colours, fill=0):
    img = Image.new("P", (w, h), fill)
    flat = []
    colours = colours + ["000000"] * (15 - len(colours)) + ["ffffff"]  # 15: text
    for c in colours[:16]:
        flat.extend(int(c[i:i + 2], 16) for i in (0, 2, 4))
    img.putpalette(flat)
    return img


def sheet(rows, w, h, colours):
    img = canvas(w * max(len(r) for r in rows), h * len(rows), colours)
    for y, row in enumerate(rows):
        for x, frame in enumerate(row):
            img.paste(frame, (x * w, y * h))
    return img


# ---------------------------------------------------------------- the cat
# 1 outline, 2 white, 3 shade, 4 orange, 5 brown, 6 eye, 7 pink
CAT = ["ff00ff", "181018", "f8f0e8", "c0b0b0", "f09830", "704020", "40d060", "f07090"]


def cat(pose, step=0):
    """32x24 calico seen from the side, facing right."""
    img = canvas(32, 24, CAT)
    d = ImageDraw.Draw(img)

    def thick(points, colour, width=3):
        d.line(points, fill=1, width=width + 2)
        d.line(points, fill=colour, width=width)

    lift = {"jump": -2, "fall": -1, "swim": 0}.get(pose, 0)
    # tail
    tail = {"jump": [(7, 14), (2, 15), (1, 19)], "fall": [(7, 12), (3, 7), (4, 2)],
            "hit": [(7, 14), (1, 11), (2, 4)]}.get(
        pose, [(7, 13), (3, 11 - step % 2), (2, 5 + step % 2), (5, 3)])
    thick(tail, 4, 2)
    # legs
    if pose == "walk":
        legs = (((9, 17), (6, 22)), ((13, 17), (15, 22)), ((19, 17), (17, 22)), ((22, 17), (25, 22)))
        if step == 1:
            legs = (((9, 17), (9, 22)), ((13, 17), (12, 22)), ((19, 17), (20, 22)), ((22, 17), (22, 22)))
        elif step == 2:
            legs = (((9, 17), (12, 22)), ((13, 17), (9, 22)), ((19, 17), (23, 22)), ((22, 17), (19, 22)))
        elif step == 3:
            legs = (((9, 17), (10, 21)), ((13, 17), (13, 22)), ((19, 17), (19, 22)), ((22, 17), (23, 21)))
    elif pose == "jump":
        legs = (((9, 15), (3, 21)), ((13, 15), (8, 21)), ((20, 13), (27, 17)), ((23, 12), (30, 13)))
    elif pose == "fall":
        legs = (((9, 16), (7, 22)), ((13, 16), (12, 22)), ((20, 16), (23, 22)), ((23, 16), (28, 21)))
    elif pose == "swim":
        legs = (((9, 16), (4, 18 + step * 3)), ((13, 16), (10, 22 - step * 3)),
                ((20, 16), (24, 22 - step * 3)), ((23, 15), (29, 17 + step * 3)))
    else:
        legs = (((9, 17), (9, 22)), ((13, 17), (13, 22)), ((19, 17), (19, 22)), ((22, 17), (22, 22)))
    for i, leg in enumerate(legs):
        thick(leg, 3 if i % 2 == 0 else 2, 2)
    # body with patches
    d.ellipse((6, 9 + lift, 24, 19 + lift), fill=2, outline=1)
    d.ellipse((8, 10 + lift, 15, 15 + lift), fill=4)
    d.ellipse((16, 13 + lift, 21, 17 + lift), fill=5)
    d.line((9, 17 + lift, 20, 18 + lift), fill=3)
    # head
    hy = lift - (1 if pose == "idle" and step else 0)
    d.polygon([(19, 7 + hy), (20, 1 + hy), (24, 5 + hy)], fill=4, outline=1)
    d.polygon([(26, 5 + hy), (30, 1 + hy), (30, 8 + hy)], fill=5, outline=1)
    d.ellipse((18, 4 + hy, 31, 15 + hy), fill=2, outline=1)
    d.chord((19, 4 + hy, 27, 12 + hy), 170, 300, fill=4)
    if pose == "hit":
        for x in (22, 27):
            d.line((x, 8 + hy, x + 2, 11 + hy), fill=1)
            d.line((x + 2, 8 + hy, x, 11 + hy), fill=1)
    else:
        for x in (23, 28):
            d.rectangle((x, 8 + hy, x + 1, 10 + hy), fill=6)
            d.point((x + 1, 9 + hy), fill=1)
    d.point((26, 12 + hy), fill=7)
    d.line((28, 12 + hy, 31, 11 + hy), fill=3)
    return img


def cat_sheet():
    # rows used by main.c: idle, walk, jump, fall, swim, hit
    rows = [[cat("idle", 0), cat("idle", 1)], [cat("walk", i) for i in range(4)],
            [cat("jump")], [cat("fall")], [cat("swim", 0), cat("swim", 1)], [cat("hit")]]
    return sheet(rows, 32, 24, CAT)


# ---------------------------------------------------------------- animals
# 1 outline, 2 dog, 3 dog dark, 4 grey, 5 pink, 6 fish orange, 7 fish yellow,
# 8 eel, 9 eel light, 10 bird, 11 bird wing, 12 beak, 13 white
ANIMALS = ["ff00ff", "101010", "b08050", "704828", "a0a0b0", "f08090", "f87820", "f8d830",
           "208850", "70d080", "f0e030", "d0a010", "f05020", "ffffff"]


def dog(step):
    img = canvas(32, 24, ANIMALS)
    d = ImageDraw.Draw(img)
    for x, dx in ((6, -3 if step else 1), (11, 2 if step else -1), (19, -2 if step else 2), (23, 3 if step else -1)):
        d.line((x, 15, x + dx, 22), fill=1, width=4)
        d.line((x, 15, x + dx, 21), fill=2, width=2)
    d.line((5, 11, 1, 4 + step), fill=1, width=3)
    d.ellipse((3, 8, 25, 18), fill=2, outline=1)
    d.ellipse((18, 3, 30, 14), fill=2, outline=1)
    d.ellipse((24, 7, 31, 13), fill=2, outline=1)
    d.ellipse((18, 3, 22, 12), fill=3, outline=1)
    d.rectangle((25, 6, 26, 7), fill=1)
    d.rectangle((29, 8, 31, 9), fill=1)
    d.line((26, 12, 29, 12), fill=13)
    d.line((19, 14, 24, 14), fill=12, width=2)
    return img


def mouse(step):
    img = canvas(16, 16, ANIMALS)
    d = ImageDraw.Draw(img)
    d.line((3, 12, 0, 9 + step * 3), fill=5)
    d.ellipse((2, 7, 13, 14), fill=4, outline=1)
    d.ellipse((8, 3, 12, 8), fill=5, outline=1)
    d.point((12, 10), fill=1)
    d.point((14, 11), fill=5)
    d.point((5 + step, 15), fill=1)
    d.point((10 - step, 15), fill=1)
    return img


def fish(step):
    img = canvas(16, 16, ANIMALS)
    d = ImageDraw.Draw(img)
    d.polygon([(4, 8), (0, 4 + step), (0, 12 - step)], fill=7, outline=1)
    d.ellipse((3, 4, 14, 12), fill=6, outline=1)
    d.line((7, 5, 7, 11), fill=7)
    d.rectangle((11, 6, 12, 7), fill=13)
    d.point((12, 7), fill=1)
    return img


def eel(step):
    img = canvas(32, 16, ANIMALS)
    d = ImageDraw.Draw(img)
    points = [(x, 8 + (3 if ((x // 6) + step) % 2 else -3)) for x in range(1, 27, 6)] + [(29, 8)]
    d.line(points, fill=1, width=6, joint="curve")
    d.line(points, fill=8, width=4, joint="curve")
    d.line(points, fill=9, width=1)
    d.ellipse((23, 4, 31, 12), fill=8, outline=1)
    d.rectangle((27, 6, 28, 7), fill=7)
    return img


def bird(step):
    img = canvas(16, 16, ANIMALS)
    d = ImageDraw.Draw(img)
    d.polygon([(3, 9), (0, 6), (0, 11)], fill=11, outline=1)
    d.ellipse((2, 5, 12, 13), fill=10, outline=1)
    d.ellipse((8, 2, 14, 8), fill=10, outline=1)
    d.polygon([(13, 4), (15, 5), (13, 7)], fill=12)
    d.point((11, 4), fill=1)
    wing = [(4, 8), (8, 8), (4, 1)] if step == 0 else [(4, 9), (9, 9), (5, 15)]
    d.polygon(wing, fill=11, outline=1)
    return img


# ---------------------------------------------------------------- objects
# 1 outline, 2 leather, 3 leather dark, 4 red, 5 white, 6 blue, 7 blue dark,
# 8 green, 9 yellow, 10 glow, 11 wood
OBJECTS = ["ff00ff", "101010", "905830", "583018", "d83838", "f0f0f0", "4880e0", "284890",
           "40b060", "f8d848", "f8f0b0", "a06830"]


def shoe(turn):
    img = canvas(16, 16, OBJECTS)
    d = ImageDraw.Draw(img)
    d.polygon([(2, 3), (7, 3), (8, 7), (14, 9), (14, 12), (2, 12)], fill=2, outline=1)
    d.line((2, 13, 14, 13), fill=1)
    d.line((8, 8, 11, 9), fill=9)
    return img.rotate(-90 * turn)


def laundry(kind):
    img = canvas(16, 24, OBJECTS)
    d = ImageDraw.Draw(img)
    if kind == 0:  # shirt
        d.polygon([(4, 2), (11, 2), (15, 7), (12, 9), (12, 20), (3, 20), (3, 9), (0, 7)], fill=4, outline=1)
        d.line((6, 2, 8, 5), fill=5)
        d.line((9, 2, 8, 5), fill=5)
    elif kind == 1:  # trousers
        d.polygon([(3, 2), (12, 2), (14, 22), (9, 22), (8, 9), (6, 22), (1, 22)], fill=6, outline=1)
        d.line((3, 4, 12, 4), fill=7)
    else:  # striped sock
        d.polygon([(5, 2), (10, 2), (10, 13), (14, 17), (11, 20), (5, 15)], fill=5, outline=1)
        for y in (5, 9, 13):
            d.line((6, y, 9, y), fill=8, width=2)
    for x in (4, 11):
        d.rectangle((x - 1, 0, x, 3), fill=11)
    return img


def window():
    """32x32 open window with a lamp lit inside."""
    img = canvas(32, 32, OBJECTS)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, 31, 31), fill=11, outline=1)
    d.rectangle((3, 3, 28, 28), fill=10, outline=1)
    d.rectangle((3, 3, 9, 28), fill=4)
    d.rectangle((22, 3, 28, 28), fill=4)
    d.line((15, 3, 15, 9), fill=3)
    d.polygon([(11, 14), (20, 14), (18, 9), (13, 9)], fill=9, outline=3)
    d.line((0, 30, 31, 30), fill=2, width=2)
    return img


# ---------------------------------------------------------------- backdrops
WINDOWS_X = (24, 104, 184, 264)  # must match main.c


def alley():
    # 1 sky, 2 brick, 3 mortar, 4 glass, 5 frame, 6 fence, 7 fence dark,
    # 8 bin, 9 bin light, 10 ground, 11 line, 12 moon
    img = canvas(320, 224, ["000000", "101840", "703028", "501c18", "202848", "a09080",
                            "906838", "604020", "607078", "98a8b0", "404048", "d0d0d0", "f8f0b0"], 2)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, 319, 23), fill=1)
    d.ellipse((28, 10, 40, 22), fill=12)
    for y in range(24, 168, 8):
        d.line((0, y, 319, y), fill=3)
        for x in range((y // 8 % 2) * 8, 320, 16):
            d.line((x, y, x, y + 7), fill=3)
    for x in WINDOWS_X:
        d.rectangle((x, 30, x + 31, 61), fill=4, outline=5)
        d.line((x + 16, 30, x + 16, 61), fill=5)
        d.line((x, 46, x + 31, 46), fill=5)
        d.rectangle((x - 2, 62, x + 33, 64), fill=5)
    for y in (72, 104, 136):  # clothes lines
        d.line((0, y, 319, y), fill=11)
    d.rectangle((0, 168, 319, 207), fill=6)
    d.line((0, 168, 319, 168), fill=9)
    for x in range(0, 320, 16):
        d.line((x, 169, x, 207), fill=7)
    for x in (24, 264):  # dustbins
        d.rectangle((x, 186, x + 31, 207), fill=8, outline=7)
        d.rectangle((x - 2, 184, x + 33, 187), fill=9)
        for k in range(6, 30, 7):
            d.line((x + k, 190, x + k, 204), fill=9)
    d.rectangle((0, 208, 319, 223), fill=10)
    return img


def shelves(d, wood, edge, places):
    for x, y, w in places:
        d.rectangle((x, y, x + w, y + 4), fill=wood)
        d.line((x, y, x + w, y), fill=edge)


SHELVES = ((24, 160, 72), (224, 160, 72), (120, 120, 80), (16, 80, 72), (232, 80, 72))  # main.c


def pantry():
    img = canvas(320, 224, ["000000", "204838", "285848", "c08840", "f0c070", "f8d848", "c09820", "181008"], 1)
    d = ImageDraw.Draw(img)
    for x in range(0, 320, 24):
        d.rectangle((x, 24, x + 11, 207), fill=2)
    shelves(d, 3, 4, SHELVES)
    d.polygon([(112, 207), (208, 207), (208, 168), (112, 192)], fill=5, outline=6)
    for x, y, r in ((130, 198, 5), (160, 190, 7), (188, 182, 5), (196, 200, 4)):
        d.ellipse((x - r, y - r, x + r, y + r), fill=6)
    d.rectangle((0, 208, 319, 223), fill=3)
    return img


def tank():
    img = canvas(320, 224, ["000000", "1860a0", "2878b8", "80c8f0", "d0c080", "a09050", "209048", "50c060", "606870"], 1)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, 319, 39), fill=0)
    d.rectangle((0, 40, 319, 43), fill=3)
    for x in range(0, 320, 40):
        d.line((x, 52, x + 18, 52), fill=2)
        d.line((x + 20, 90, x + 34, 90), fill=2)
    for x in (30, 90, 220, 290):
        for k, y in enumerate(range(207, 130, -9)):
            d.ellipse((x + (4 if k % 2 else -4), y - 8, x + (12 if k % 2 else 4), y + 2), fill=6 + k % 2)
    d.ellipse((140, 192, 190, 224), fill=8)
    d.rectangle((0, 208, 319, 223), fill=4)
    for x in range(3, 320, 11):
        d.point((x, 211 + x % 9), fill=5)
    return img


def parlour():
    img = canvas(320, 224, ["000000", "583050", "684060", "805030", "c09060", "e0c060", "a08030", "302018"], 1)
    d = ImageDraw.Draw(img)
    for x in range(8, 320, 32):
        for y in range(32, 200, 32):
            d.polygon([(x, y - 4), (x + 4, y), (x, y + 4), (x - 4, y)], fill=2)
    shelves(d, 3, 4, SHELVES)
    d.line((160, 24, 160, 44), fill=6)
    d.arc((140, 44, 180, 76), 180, 360, fill=5, width=2)
    for x in range(140, 181, 8):
        d.line((x, 60, x, 90), fill=5)
    d.rectangle((140, 90, 180, 93), fill=6)
    d.rectangle((0, 208, 319, 223), fill=3)
    return img


def main():
    RES.mkdir(exist_ok=True)
    alley().save(RES / "alley.png")
    pantry().save(RES / "pantry.png")
    tank().save(RES / "tank.png")
    parlour().save(RES / "parlour.png")
    cat_sheet().save(RES / "cat.png")
    sheet([[dog(0), dog(1)]], 32, 24, ANIMALS).save(RES / "dog.png")
    sheet([[mouse(0), mouse(1)]], 16, 16, ANIMALS).save(RES / "mouse.png")
    sheet([[fish(0), fish(1)]], 16, 16, ANIMALS).save(RES / "fish.png")
    sheet([[eel(0), eel(1)]], 32, 16, ANIMALS).save(RES / "eel.png")
    sheet([[bird(0), bird(1)]], 16, 16, ANIMALS).save(RES / "bird.png")
    sheet([[shoe(i) for i in range(4)]], 16, 16, OBJECTS).save(RES / "shoe.png")
    sheet([[laundry(i) for i in range(3)]], 16, 24, OBJECTS).save(RES / "laundry.png")
    window().save(RES / "window.png")
    print("assets written")


if __name__ == "__main__":
    main()
