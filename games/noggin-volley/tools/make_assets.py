#!/usr/bin/env python3
"""Generate all Noggin Volley pixel art (everything is original). Requires Pillow.

Only the four classic CGA colours are used: black, cyan, magenta and white.
"""
from pathlib import Path

from PIL import Image, ImageDraw

RES = Path(__file__).resolve().parent.parent / "res"

# index 0 is transparent in sprites and the backdrop in the court
CLEAR, BLACK, CYAN, MAGENTA, WHITE = 0, 1, 2, 3, 4
COLOURS = ["000000", "000000", "55ffff", "ff55ff", "ffffff"]


def canvas(w, h):
    img = Image.new("P", (w, h), CLEAR)
    flat = []
    for c in COLOURS + ["000000"] * 10 + ["ffffff"]:  # 15 is the text colour
        flat.extend(int(c[i:i + 2], 16) for i in (0, 2, 4))
    img.putpalette(flat)
    return img


def court():
    img = canvas(320, 224)
    d = ImageDraw.Draw(img)
    d.rectangle((4, 16, 315, 219), outline=WHITE)  # must match main.c
    d.rectangle((158, 128, 161, 218), fill=CYAN)
    d.rectangle((158, 126, 161, 128), fill=MAGENTA)
    return img


def dither(img, box, colour, base):
    """Checkerboard shading, as on four colour machines."""
    px = img.load()
    for y in range(max(0, box[1]), min(img.height, box[3])):
        for x in range(max(0, box[0]), min(img.width, box[2])):
            if px[x, y] == base and (x + y) % 2 == 0:
                px[x, y] = colour


def critter(body, detail, bob=0, feet=0, eye=0, mouth=0, squash=0):
    """A 32x32 round creature facing right: a ball with antennae, one big eye and boots."""
    img = canvas(32, 32)
    d = ImageDraw.Draw(img)
    top, bottom = 6 + bob + squash, 27 + bob
    # antennae
    for x, tip in ((11, 6), (18, 22)):
        d.line((x + 1, top + 2, tip, top - 5), fill=body, width=1)
        d.ellipse((tip - 2, top - 7, tip + 1, top - 4), fill=detail)
    # body
    d.ellipse((4 - squash, top, 27 + squash, bottom), fill=body)
    dither(img, (4 - squash, bottom - 9, 28 + squash, bottom + 1), detail, body)
    d.arc((7, top + 3, 18, top + 14), 180, 260, fill=WHITE, width=2)
    # eye: 0 open, 1 half, 2 shut
    if eye == 2:
        d.line((17, top + 8, 26, top + 8), fill=BLACK, width=2)
    else:
        lid = 3 if eye == 1 else 0
        d.ellipse((17, top + 3 + lid, 26, top + 13), fill=WHITE, outline=BLACK)
        d.rectangle((22, top + 7, 24, top + 10), fill=BLACK)
    # mouth: 0 smile, 1 open
    if mouth:
        d.ellipse((19, top + 15, 25, top + 20), fill=BLACK)
        d.line((21, top + 18, 23, top + 18), fill=detail)
    else:
        d.arc((17, top + 11, 27, top + 18), 20, 150, fill=BLACK, width=1)
    # boots; feet: 0 standing, 1..4 walking, 5 tucked
    back, front = {0: ((8, 0), (18, 0)), 1: ((5, 0), (21, 0)), 2: ((9, -2), (17, 0)),
                   3: ((14, 0), (12, 0)), 4: ((9, 0), (17, -2)), 5: ((10, -3), (17, -3))}[feet]
    for x, lift in (back, front):
        base = 31 + lift
        d.ellipse((x, base - 4, x + 8, base), fill=detail, outline=BLACK)
        d.line((x + 2, base - 3, x + 4, base - 3), fill=WHITE)
    return img


# Sheet rows used by main.c: idle (2), walk (4), jump (2), hit (1), cheer (2)
ANIMATIONS = [
    [dict(), dict(bob=1, eye=1)],
    [dict(feet=1), dict(feet=2, bob=-1), dict(feet=3), dict(feet=4, bob=-1)],
    [dict(feet=5, bob=-1), dict(feet=0, mouth=1)],
    [dict(squash=2, eye=2, mouth=1)],
    [dict(bob=-3, feet=5, mouth=1, eye=2), dict(squash=1, mouth=1, eye=2)],
]


def sheet(body, detail):
    img = canvas(32 * 4, 32 * len(ANIMATIONS))
    for row, frames in enumerate(ANIMATIONS):
        for col, options in enumerate(frames):
            img.paste(critter(body, detail, **options), (col * 32, row * 32))
    return img


def ball():
    """24x24, four spinning frames."""
    img = canvas(96, 24)
    d = ImageDraw.Draw(img)
    for f in range(4):
        o = f * 24
        box = (o + 1, 1, o + 22, 22)
        d.ellipse(box, fill=WHITE)
        for k in range(3):
            start = k * 120 + f * 30
            d.arc((o - 6, -6, o + 29, 29), start, start + 70, fill=BLACK)
            d.pieslice(box, start, start + 28, fill=CYAN if k % 2 == 0 else MAGENTA)
        d.ellipse((o + 8, 8, o + 15, 15), fill=WHITE, outline=CYAN)
        d.ellipse(box, outline=CYAN)
    return img


def main():
    RES.mkdir(exist_ok=True)
    court().save(RES / "court.png")
    sheet(CYAN, MAGENTA).save(RES / "left.png")
    sheet(MAGENTA, CYAN).save(RES / "right.png")
    ball().save(RES / "ball.png")
    for old in ("frog1.png", "frog2.png"):
        (RES / old).unlink(missing_ok=True)
    print("assets written")


if __name__ == "__main__":
    main()
