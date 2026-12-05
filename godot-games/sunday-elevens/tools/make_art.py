#!/usr/bin/env python3
"""Draw all the art of Sunday Elevens into art/ (Python with Pillow). Everything is our own."""
import random
from pathlib import Path

from PIL import Image, ImageDraw

ART = Path(__file__).resolve().parent.parent / "art"

# placeholder colours that the game replaces (art.gd uses the same values)
SKIN, SKIN_DARK = (240, 188, 150), (186, 128, 92)
SHIRT, SHADE, SHORTS = (218, 36, 36), (146, 0, 0), (255, 255, 255)
HAIR, SOCKS, BOOTS, STRIPE = (73, 36, 0), (218, 218, 218), (28, 26, 30), (255, 218, 218)

# the pitch, in pixels (main.gd uses the same numbers). On a 320x240 screen about 63% of its width
# and a third of its length are visible.
SIZE = (650, 860)
LEFT, RIGHT, TOP, BOTTOM = 70, 580, 80, 780
GOAL_HALF = 36
MID_X, MID_Y = (LEFT + RIGHT) // 2, (TOP + BOTTOM) // 2

DIRS = [(0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1)]


def dot(d, x, y, w, h, colour):
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=colour + (255,))


def cell():
    image = Image.new("RGBA", (16, 16), (0, 0, 0, 0))
    return image, ImageDraw.Draw(image)


def head(d, x, y, dx, dy):
    """A 4x4 head; the hair covers more of it the more the player looks away."""
    dot(d, x, y, 4, 4, SKIN)
    dot(d, x, y, 4, 1, HAIR)
    if dy < 0:
        dot(d, x, y, 4, 3, HAIR)
        dot(d, x + 1, y + 3, 2, 1, SKIN_DARK)
    elif dx:
        dot(d, x + (0 if dx > 0 else 3), y + 1, 1, 2, HAIR)


def torso(d, y, dx, dy):
    """Rows y..y+3. Returns the left edge and the width."""
    width = 6 if not dx else (5 if dy else 4)
    left = 8 - width // 2
    dot(d, left, y, width, 4, SHIRT)
    for column in range(1, width - 1, 2):
        dot(d, left + column, y, 1, 4, STRIPE)
    dot(d, left if dx < 0 else left + width - 1, y + 1, 1, 3, SHADE)
    return left, width


def standing(direction, swing, kick=False, jump=False, throw=False):
    """One figure about 12 pixels tall, feet around row 13. swing -2..2: how far the left leg leads."""
    image, d = cell()
    dx, dy = DIRS[direction]
    up = 3 if jump else (1 if abs(swing) == 2 else 0)
    for side, step in ((-1, swing), (1, -swing)):
        if kick and side == 1:
            step = 3
        hip = 6 if side < 0 else 8
        if not dy:
            hip = 7
        reach = (dx * step * 3) // 2
        foot_x = hip + reach
        foot_y = 13 + (dy * step) // 2 - (1 if step < 0 else 0) - (up if jump else 0)
        knee_x = hip + reach // 2
        dot(d, knee_x, 11 - up, 2, 1, SKIN if side < 0 else SKIN_DARK)
        dot(d, (knee_x + foot_x) // 2, 12 - up, 2, max(1, foot_y - (12 - up)), SOCKS)
        dot(d, foot_x + (1 if dx > 0 else 0), foot_y, 2 if dx else 2, 1, BOOTS)
    dot(d, 6 if dy else 7, 9 - up, 4 if dy else 3, 2, SHORTS)
    left, width = torso(d, 5 - up, dx, dy)
    for side, step in ((-1, -swing), (1, swing)):
        if throw:
            continue
        if dy:
            x = left - 1 if side < 0 else left + width
            y = 5 - up + (dy * step) // 2
        else:
            x = 7 + (dx * step * 3) // 2 + (side < 0)
            y = 6 - up
        if jump:
            y -= 1
            x += side
        dot(d, x, y, 1, 2, SHIRT)
        dot(d, x, y + 2, 1, 1, SKIN)
    head(d, 6 + dx, 1 - up, dx, dy)
    if throw:  # both arms up beside the head, hands meeting under the ball
        for x in (5 + dx, 10 + dx):
            dot(d, x, 2, 1, 4, SHIRT)
            dot(d, x, 0, 1, 2, SKIN)
    return image


def lying(direction, stretched=False):
    """Body along `direction`, boots first. `stretched` is a goalkeeper's dive, arms leading."""
    image, d = cell()
    dx, dy = DIRS[direction]
    scale = 0.72 if dx and dy else 1.0

    def at(along, size, colour, across=0):
        x = round(8 + (dx * along - dy * across) * scale - size / 2)
        y = round(9 + (dy * along + dx * across) * scale - size / 2)
        dot(d, x, y, size, size, colour)

    if stretched:
        at(-5, 2, BOOTS)
        at(-4, 2, SOCKS)
        at(-2, 3, SHORTS)
        at(0, 4, SHIRT)
        at(2, 3, SHIRT)
        at(3, 3, SKIN)
        at(4, 2, HAIR)
        at(5, 2, SHIRT, 1)
        at(6, 2, SKIN, 1)
    else:
        at(-5, 3, SKIN)
        at(-6, 2, HAIR)
        at(-2, 4, SHIRT)
        at(-1, 1, STRIPE)
        at(0, 3, SHIRT)
        at(2, 3, SHORTS)
        at(4, 2, SKIN)
        at(5, 2, SOCKS)
        at(6, 2, BOOTS)
    return image


def cheering(frame):
    image = standing(4, 0)
    d = ImageDraw.Draw(image)
    for x in (4, 11):
        dot(d, x, 2 - frame, 1, 3, SHIRT)
        dot(d, x, 1 - frame, 1, 1, SKIN)
    return image


def players():
    """Columns: run x4, stand, kick, header, throw-in. Rows 0-7: directions. Row 8: slide in each direction.
    Row 9: down, cheer x2. Row 10: dive in each direction."""
    sheet = Image.new("RGBA", (128, 176), (0, 0, 0, 0))
    for direction in range(8):
        frames = [standing(direction, s) for s in (2, 0, -2, 0)]
        frames += [standing(direction, 0), standing(direction, -1, kick=True), standing(direction, 1, jump=True),
                   standing(direction, 0, throw=True)]
        for i, frame in enumerate(frames):
            sheet.paste(frame, (i * 16, direction * 16))
        sheet.paste(lying(direction), (direction * 16, 128))
        sheet.paste(lying(direction, True), (direction * 16, 160))
    for i, frame in enumerate((lying(2), cheering(0), cheering(1))):
        sheet.paste(frame, (i * 16, 144))
    sheet.save(ART / "players.png")


def pitch():
    rng = random.Random(7)
    image = Image.new("RGB", SIZE, (38, 38, 48))
    d = ImageDraw.Draw(image)
    shirts = [(206, 40, 44), (230, 230, 230), (40, 80, 180), (240, 200, 30), (30, 140, 70), (40, 40, 44)]
    for y in range(0, SIZE[1], 6):
        for x in range((y // 6 % 2) * 3, SIZE[0], 6):
            d.rectangle((x + 1, y + 2, x + 3, y + 4), fill=rng.choice(shirts))
            d.rectangle((x + 1, y, x + 3, y + 1), fill=rng.choice((SKIN, SKIN_DARK, (60, 36, 20))))
    # boards without any brand, then the grass
    d.rectangle((24, 34, SIZE[0] - 25, SIZE[1] - 35), fill=(120, 126, 136))
    for i, x in enumerate(range(24, SIZE[0] - 24, 44)):
        for y in (34, SIZE[1] - 42):
            d.rectangle((x, y, min(x + 42, SIZE[0] - 25), y + 7), fill=((190, 52, 52), (52, 90, 170), (225, 225, 225))[i % 3])
    d.rectangle((32, 42, SIZE[0] - 33, SIZE[1] - 43), fill=GRASS_A)
    stripe = (BOTTOM - TOP) // 14
    for i in range(-1, 15):
        if i % 2:
            y = TOP + i * stripe
            d.rectangle((32, max(42, y), SIZE[0] - 33, min(SIZE[1] - 43, y + stripe - 1)), fill=GRASS_B)
    white = (222, 232, 218)
    d.rectangle((LEFT, TOP, RIGHT, BOTTOM), outline=white)
    d.line((LEFT, MID_Y, RIGHT, MID_Y), fill=white)
    d.ellipse((MID_X - 68, MID_Y - 68, MID_X + 68, MID_Y + 68), outline=white)
    d.rectangle((MID_X - 1, MID_Y - 1, MID_X + 1, MID_Y + 1), fill=white)
    for line, sign in ((TOP, 1), (BOTTOM, -1)):
        for half, depth in ((148, 112), (68, 40)):
            ys = sorted((line, line + sign * depth))
            d.rectangle((MID_X - half, ys[0], MID_X + half, ys[1]), outline=white)
        spot = line + sign * 76
        d.rectangle((MID_X - 1, spot - 1, MID_X + 1, spot + 1), fill=white)
        # the arc outside the penalty area
        box = (MID_X - 60, spot - 60, MID_X + 60, spot + 60)
        d.arc(box, 37, 143, fill=white) if sign > 0 else d.arc(box, 217, 323, fill=white)
        ys = sorted((line, line - sign * 20))
        d.rectangle((MID_X - GOAL_HALF, ys[0], MID_X + GOAL_HALF, ys[1]), fill=(44, 62, 44))
        for x in range(MID_X - GOAL_HALF, MID_X + GOAL_HALF + 1, 4):
            d.line((x, ys[0], x, ys[1]), fill=(130, 150, 130))
        for y in range(ys[0], ys[1] + 1, 4):
            d.line((MID_X - GOAL_HALF, y, MID_X + GOAL_HALF, y), fill=(130, 150, 130))
        back = line - sign * 20
        d.line((MID_X - GOAL_HALF, back, MID_X + GOAL_HALF, back), fill=(240, 240, 240))
        for x in (MID_X - GOAL_HALF, MID_X + GOAL_HALF):
            d.line((x, ys[0], x, ys[1]), fill=(240, 240, 240))
            d.rectangle((x - 1, line - 1, x + 1, line + 1), fill=(255, 255, 255))
    for x in (LEFT, RIGHT):
        for y in (TOP, BOTTOM):
            d.line((x, y - 6, x, y), fill=(255, 255, 255))
            d.polygon(((x + 1, y - 6), (x + 4, y - 5), (x + 1, y - 3)), fill=(240, 200, 30))
    image.save(ART / "pitch.png")


GRASS_A, GRASS_B = (58, 132, 44), (50, 120, 38)


def ball():
    sheet = Image.new("RGBA", (24, 8), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    for frame, spot in enumerate(((3, 2), (4, 3))):
        x = frame * 8
        dot(d, x + 2, 2, 4, 4, (250, 250, 250))
        for corner in ((2, 2), (5, 2), (2, 5), (5, 5)):
            d.point((x + corner[0], corner[1]), fill=(120, 120, 128, 255))
        d.point((x + spot[0], spot[1]), fill=(30, 30, 36, 255))
    d.rectangle((18, 4, 21, 5), fill=(0, 0, 0, 100))
    sheet.save(ART / "ball.png")


def marker():
    sheet = Image.new("RGBA", (16, 8), (0, 0, 0, 0))
    d = ImageDraw.Draw(sheet)
    for frame, colour in enumerate(((255, 218, 36), (70, 200, 255))):
        x = frame * 8
        d.polygon(((x + 2, 2), (x + 6, 2), (x + 4, 5)), fill=colour + (255,), outline=(0, 0, 0, 255))
    sheet.save(ART / "marker.png")


if __name__ == "__main__":
    ART.mkdir(exist_ok=True)
    players()
    pitch()
    ball()
    marker()
    print("art ready:", ART)
