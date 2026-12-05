#!/usr/bin/env python3
"""Generate all Dune Spikers pixel art (everything is original).

Writes indexed PNGs into ../res. Requires Pillow.
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw

RES = Path(__file__).resolve().parent.parent / "res"


def palette(*colours):
    flat = []
    for c in list(colours) + ["000000"] * (16 - len(colours)):
        flat.extend(int(c[i:i + 2], 16) for i in (0, 2, 4))
    return flat


def canvas(w, h, pal, fill=0):
    img = Image.new("P", (w, h), fill)
    img.putpalette(pal)
    return img


# ---------------------------------------------------------------- court
# 0 black, 1 sky high, 2 sky low, 3 cloud, 4 sea, 5 foam, 6 sand,
# 7 sand dark, 8 sand light, 9 line, 10 net, 11 post, 12 tape,
# 13 leaf, 14 trunk, 15 white (also text)
BG_PAL = palette("000000", "3880e0", "70b0f0", "e0e8f8", "2060a8", "a0d8f0", "e0c080",
                 "c0a060", "f0d8a0", "f8f8f8", "404048", "806040", "f05030", "209040",
                 "905820", "ffffff")

HORIZON, SHORE = 72, 104
GROUND_Y, HALF_W, DEPTH, NET_H = 128, 128, 80, 44  # must match main.c


def project(x, y, z=0):
    return 160 + (x * (192 + y)) // 256, GROUND_Y + y - z


def court():
    img = canvas(320, 224, BG_PAL, 1)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 40, 319, HORIZON - 1), fill=2)
    for cx, cy in ((46, 34), (214, 22), (282, 46)):
        for dx, dy, r in ((0, 0, 9), (11, 2, 7), (-11, 3, 6)):
            d.ellipse((cx + dx - r, cy + dy - r // 2, cx + dx + r, cy + dy + r // 2), fill=3)
    d.rectangle((0, HORIZON, 319, SHORE - 1), fill=4)
    for y in range(HORIZON + 4, SHORE - 3, 8):
        for x in range((y * 5) % 24, 320, 40):
            d.line((x, y, x + 9, y), fill=5)
    d.rectangle((0, SHORE, 319, SHORE + 2), fill=5)
    d.rectangle((0, SHORE + 3, 319, 223), fill=6)
    # A repeating speckle keeps the number of unique tiles small.
    rng = random.Random(5)
    dots = [(rng.randrange(32), rng.randrange(16), rng.choice((7, 8))) for _ in range(14)]
    px = img.load()
    for ty in range(SHORE + 8, 224, 16):
        for tx in range(0, 320, 32):
            for x, y, c in dots:
                if ty + y < 224:
                    px[tx + x, ty + y] = c
    for tx in (14, 296):  # palm trees
        d.line((tx, 122, tx + 4, 62), fill=14, width=5)
        for ex, ey in ((-22, 8), (-18, -8), (0, -16), (20, -8), (24, 10)):
            d.line((tx + 4, 62, tx + 4 + ex // 2, 62 + ey // 2 - 4), fill=13, width=5)
            d.line((tx + 4 + ex // 2, 62 + ey // 2 - 4, tx + 4 + ex, 62 + ey), fill=13, width=3)
    corners = [project(-HALF_W, 0), project(HALF_W, 0), project(HALF_W, DEPTH), project(-HALF_W, DEPTH)]
    d.line(corners + [corners[0]], fill=9, width=2)
    # Net, seen from the side.
    far, near = project(0, 0), project(0, DEPTH)
    top_far, top_near = far[1] - NET_H, near[1] - NET_H
    d.line((far[0], far[1], near[0], near[1]), fill=9)
    for y in range(top_far, far[1] + 1):
        px[158 + (y % 4 > 1) * 3, y] = 10
    for y in range(top_far, near[1] - 18, 4):
        d.line((158, y, 161, y), fill=10)
    d.line((159, top_far, 159, top_near), fill=12, width=4)
    d.rectangle((158, far[1] - NET_H - 3, 161, far[1]), outline=11)
    d.rectangle((157, top_near - 3, 162, near[1] + 2), fill=11, outline=0)
    return img


# ---------------------------------------------------------------- athletes
# 0 clear, 1 outline, 2 skin, 3 skin shade, 4 shirt, 5 shirt shade,
# 6 shorts, 7 hair, 8 cap
def team_palette(shirt, shade, shorts, hair, cap):
    return palette("ff00ff", "181818", "e8a870", "b87850", shirt, shade, shorts, hair, cap)


HOME_PAL = team_palette("20a0e0", "106090", "f0f0f0", "503010", "f8d020")
AWAY_PAL = team_palette("e84860", "a02038", "303848", "181010", "30c070")


# Each pose is a small skeleton on a 32x48 frame, facing right. Feet sit on row 46.
# hip, chest, head are points; every limb is (joint, end) measured on the frame.
def pose(hip, chest, head, back_leg, front_leg, back_arm, front_arm):
    return dict(hip=hip, chest=chest, head=head, back_leg=back_leg, front_leg=front_leg,
                back_arm=back_arm, front_arm=front_arm)


READY = [
    pose((14, 31), (16, 22), (18, 13), ((11, 38), (9, 45)), ((20, 37), (19, 45)),
         ((15, 28), (21, 30)), ((20, 28), (25, 28))),
    pose((14, 32), (16, 23), (18, 14), ((11, 39), (9, 45)), ((20, 38), (19, 45)),
         ((15, 29), (21, 31)), ((20, 29), (25, 29))),
]
RUN = [
    pose((15, 30), (17, 21), (19, 12), ((9, 35), (4, 40)), ((22, 36), (23, 45)),
         ((22, 24), (25, 19)), ((11, 25), (7, 28))),
    pose((15, 31), (17, 22), (19, 13), ((10, 38), (5, 36)), ((18, 38), (17, 45)),
         ((20, 27), (23, 26)), ((13, 28), (11, 31))),
    pose((15, 29), (17, 20), (19, 11), ((17, 36), (11, 38)), ((18, 36), (15, 43)),
         ((17, 27), (19, 31)), ((16, 27), (17, 31))),
    pose((15, 30), (17, 21), (19, 12), ((22, 36), (23, 45)), ((9, 35), (4, 40)),
         ((11, 25), (7, 28)), ((22, 24), (25, 19))),
    pose((15, 31), (17, 22), (19, 13), ((18, 38), (17, 45)), ((10, 38), (5, 36)),
         ((13, 28), (11, 31)), ((20, 27), (23, 26))),
    pose((15, 29), (17, 20), (19, 11), ((18, 36), (15, 43)), ((17, 36), (11, 38)),
         ((16, 27), (17, 31)), ((17, 27), (19, 31))),
]
JUMP = [
    # rising with both arms up, cocked to hit, then the swing
    pose((15, 29), (16, 20), (17, 11), ((13, 37), (9, 42)), ((18, 37), (16, 44)),
         ((18, 12), (20, 4)), ((22, 17), (25, 9))),
    pose((15, 28), (15, 19), (17, 11), ((11, 35), (5, 37)), ((17, 36), (12, 41)),
         ((21, 15), (26, 9)), ((9, 13), (8, 4))),
    pose((14, 29), (17, 21), (20, 13), ((14, 37), (9, 43)), ((19, 36), (19, 44)),
         ((13, 28), (9, 31)), ((24, 19), (29, 25))),
]
BUMP = [
    pose((12, 34), (15, 26), (18, 17), ((8, 40), (6, 45)), ((21, 39), (20, 45)),
         ((18, 33), (24, 36)), ((20, 32), (26, 35))),
    pose((13, 33), (16, 25), (19, 16), ((9, 40), (7, 45)), ((21, 38), (21, 45)),
         ((20, 31), (26, 31)), ((22, 30), (28, 30))),
    pose((14, 31), (17, 22), (19, 13), ((11, 38), (9, 45)), ((20, 37), (20, 45)),
         ((22, 25), (28, 22)), ((23, 24), (29, 20))),
]
SET = [
    pose((14, 31), (16, 22), (17, 13), ((11, 38), (10, 45)), ((20, 37), (19, 45)),
         ((12, 17), (18, 8)), ((24, 17), (22, 7))),
    pose((15, 29), (16, 20), (17, 11), ((13, 37), (12, 45)), ((19, 37), (19, 45)),
         ((15, 12), (19, 3)), ((24, 12), (23, 3))),
]
CHEER = [
    pose((15, 30), (15, 21), (16, 12), ((12, 37), (10, 45)), ((19, 37), (20, 45)),
         ((8, 17), (6, 8)), ((23, 17), (25, 8))),
    pose((15, 27), (15, 18), (16, 9), ((11, 33), (9, 40)), ((20, 33), (22, 40)),
         ((9, 11), (11, 2)), ((22, 11), (21, 2))),
]
ANIMATIONS = [READY, RUN, JUMP, BUMP, SET, CHEER]  # order used by main.c

FRAME_W, FRAME_H = 32, 48


def athlete(p):
    img = Image.new("P", (FRAME_W, FRAME_H), 0)
    d = ImageDraw.Draw(img)

    def segment(a, b, colour, width):
        d.line((a, b), fill=colour, width=width)

    def leg(origin, limb, colour):
        knee, foot = limb
        segment(origin, knee, colour, 4)
        segment(knee, foot, colour, 3)
        d.line((foot[0] - 1, foot[1], foot[0] + 3, foot[1]), fill=colour, width=2)

    def arm(origin, limb, colour):
        elbow, hand = limb
        segment(origin, elbow, colour, 3)
        segment(elbow, hand, colour, 2)
        d.rectangle((hand[0] - 1, hand[1] - 1, hand[0] + 1, hand[1] + 1), fill=colour)

    hip, chest, head = p["hip"], p["chest"], p["head"]
    shoulder = (chest[0], chest[1] + 1)
    # far limbs first, in the shaded skin tone
    arm((shoulder[0] - 2, shoulder[1]), p["back_arm"], 3)
    leg((hip[0] - 1, hip[1]), p["back_leg"], 3)
    # torso, shirt and shorts
    segment(chest, hip, 4, 8)
    segment((chest[0] - 2, chest[1] + 1), (hip[0] - 2, hip[1] - 1), 5, 3)
    d.ellipse((chest[0] - 4, chest[1] - 3, chest[0] + 4, chest[1] + 4), fill=4)
    d.ellipse((hip[0] - 4, hip[1] - 4, hip[0] + 4, hip[1] + 3), fill=6)
    # near leg with the shorts over its top
    leg((hip[0] + 1, hip[1]), p["front_leg"], 2)
    knee = p["front_leg"][0]
    segment((hip[0] + 1, hip[1]), ((hip[0] + knee[0]) // 2 + 1, (hip[1] + knee[1]) // 2), 6, 5)
    # head: neck, face, hair, cap with visor, eye
    segment(chest, head, 3, 3)
    hx, hy = head
    d.ellipse((hx - 5, hy - 5, hx + 4, hy + 5), fill=2)
    d.chord((hx - 6, hy - 6, hx + 3, hy + 4), 90, 270, fill=7)
    d.chord((hx - 5, hy - 7, hx + 4, hy + 1), 180, 360, fill=8)
    d.line((hx + 1, hy - 3, hx + 7, hy - 3), fill=8)
    d.rectangle((hx + 2, hy - 1, hx + 2, hy), fill=1)
    d.point((hx + 3, hy + 3), fill=3)
    arm((shoulder[0] + 1, shoulder[1]), p["front_arm"], 2)
    return outline(img)


def outline(img):
    """Add a one pixel dark outline around the figure."""
    src = img.load()
    out = img.copy()
    dst = out.load()
    for y in range(img.height):
        for x in range(img.width):
            if src[x, y]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < img.width and 0 <= ny < img.height and src[nx, ny]:
                    dst[x, y] = 1
                    break
    return out


def athlete_sheet(pal):
    columns = max(len(a) for a in ANIMATIONS)
    img = canvas(FRAME_W * columns, FRAME_H * len(ANIMATIONS), pal)
    for row, frames in enumerate(ANIMATIONS):
        for col, p in enumerate(frames):
            img.paste(athlete(p), (col * FRAME_W, row * FRAME_H))
    return img


# ---------------------------------------------------------------- ball etc.
# 0 clear, 1 outline, 2 yellow, 3 white, 4 blue, 5 shadow, 6 red
FX_PAL = palette("ff00ff", "181818", "f8d020", "ffffff", "2060c0", "806840", "f03020")


def ball():
    """Four 16x16 frames of a spinning ball."""
    img = canvas(64, 16, FX_PAL)
    d = ImageDraw.Draw(img)
    for f in range(4):
        o = f * 16
        d.ellipse((o + 2, 2, o + 13, 13), fill=2)
        for k in range(3):
            start = k * 120 + f * 30
            d.pieslice((o + 2, 2, o + 13, 13), start, start + 35, fill=4)
            d.pieslice((o + 2, 2, o + 13, 13), start + 35, start + 55, fill=3)
        d.ellipse((o + 4, 4, o + 6, 6), fill=3)
        d.ellipse((o + 2, 2, o + 13, 13), outline=1)
    return img


def shadow():
    img = canvas(16, 8, FX_PAL)
    ImageDraw.Draw(img).ellipse((2, 2, 13, 6), fill=5)
    return img


def marker():
    img = canvas(8, 8, FX_PAL)
    d = ImageDraw.Draw(img)
    d.polygon([(0, 1), (7, 1), (4, 6), (3, 6)], fill=3, outline=1)
    return img


def target():
    img = canvas(16, 8, FX_PAL)
    d = ImageDraw.Draw(img)
    d.ellipse((1, 1, 14, 6), outline=6)
    d.point((7, 3), fill=6)
    d.point((8, 3), fill=6)
    return img


def main():
    RES.mkdir(exist_ok=True)
    court().save(RES / "court.png")
    athlete_sheet(HOME_PAL).save(RES / "home.png")
    athlete_sheet(AWAY_PAL).save(RES / "away.png")
    ball().save(RES / "ball.png")
    shadow().save(RES / "shadow.png")
    marker().save(RES / "marker.png")
    target().save(RES / "target.png")
    print("assets written")


if __name__ == "__main__":
    main()
