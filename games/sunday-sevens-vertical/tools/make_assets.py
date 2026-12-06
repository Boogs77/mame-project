#!/usr/bin/env python3
"""Draw all the art of Sunday Sevens into res/ (Python with Pillow)."""
from pathlib import Path

from PIL import Image, ImageDraw

RES = Path(__file__).resolve().parent.parent / "res"

# pitch palette: also used by ball, markers and text (index 15)
PITCH_PAL = [
    (255, 0, 255), (36, 146, 36), (36, 109, 36), (218, 218, 218), (146, 146, 146),
    (73, 73, 73), (0, 0, 0), (255, 218, 36), (255, 73, 36), (36, 182, 255),
    (109, 73, 36), (182, 36, 36), (36, 73, 146), (73, 182, 73), (36, 36, 36),
    (255, 255, 255),
]
# player palette: placeholders, the game loads one per team
PLAYER_PAL = [
    (255, 0, 255), (0, 0, 0), (255, 182, 146), (182, 109, 73), (218, 36, 36),
    (146, 0, 0), (255, 255, 255), (73, 36, 0), (218, 218, 218), (36, 36, 36),
    (255, 218, 218),  # 10: shirt stripes (same colour as the shirt for plain kits)
] + [(0, 0, 0)] * 5

DIRS = [(0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1)]

# the pitch, in pixels of the 512x512 plane (src/main.c uses the same numbers)
LEFT, RIGHT, TOP, BOTTOM = 72, 440, 48, 464
GOAL_HALF = 36


# VERTICAL VERSION: the game logic works on the upright pitch (goals top and bottom). MAME shows
# the game with -rol (rotated left), so every picture is rotated 90 degrees clockwise here.
def rot_cw(image):
    return image.transpose(Image.ROTATE_270)


def rot_cells(image, cell):
    """Rotate every cell x cell frame of a sprite sheet in place."""
    out = image.copy()
    for y in range(0, image.height, cell):
        for x in range(0, image.width, cell):
            box = (x, y, x + cell, y + cell)
            out.paste(rot_cw(image.crop(box)), box)
    return out


def indexed(size, palette, fill=0):
    image = Image.new("P", size, fill)
    image.putpalette([c for rgb in palette for c in rgb])
    return image


def pitch():
    image = indexed((512, 512), PITCH_PAL, 5)
    d = ImageDraw.Draw(image)
    # crowd around the ground
    for y in range(0, 512, 8):
        for x in range(0, 512, 8):
            colour = (7, 8, 9, 3, 4, 11)[(x // 8 * 7 + y // 8 * 5) % 6]
            d.rectangle((x + 2, y + 2, x + 4, y + 3), fill=colour)
            d.rectangle((x + 2, y + 4, x + 5, y + 6), fill=14)
    d.rectangle((40, 16, 471, 495), fill=1)
    for i, y in enumerate(range(16, 496, 32)):
        if i % 2:
            d.rectangle((40, y, 471, min(y + 31, 495)), fill=2)
    d.rectangle((40, 16, 471, 495), outline=3)
    mid_x, mid_y = (LEFT + RIGHT) // 2, (TOP + BOTTOM) // 2
    d.rectangle((LEFT, TOP, RIGHT, BOTTOM), outline=15)
    d.line((LEFT, mid_y, RIGHT, mid_y), fill=15)
    d.ellipse((mid_x - 44, mid_y - 44, mid_x + 44, mid_y + 44), outline=15)
    d.rectangle((mid_x - 1, mid_y - 1, mid_x + 1, mid_y + 1), fill=15)
    for line, sign in ((TOP, 1), (BOTTOM, -1)):
        for half, depth in ((100, 72), (56, 28)):
            ys = sorted((line, line + sign * depth))
            d.rectangle((mid_x - half, ys[0], mid_x + half, ys[1]), outline=15)
        spot = line + sign * 52
        d.rectangle((mid_x - 1, spot - 1, mid_x + 1, spot + 1), fill=15)
        # goal net behind the line
        ys = sorted((line, line - sign * 18))
        d.rectangle((mid_x - GOAL_HALF, ys[0], mid_x + GOAL_HALF, ys[1]), fill=5)
        for x in range(mid_x - GOAL_HALF, mid_x + GOAL_HALF + 1, 6):
            d.line((x, ys[0], x, ys[1]), fill=4)
        for y in range(ys[0], ys[1] + 1, 6):
            d.line((mid_x - GOAL_HALF, y, mid_x + GOAL_HALF, y), fill=4)
        d.rectangle((mid_x - GOAL_HALF, ys[0], mid_x + GOAL_HALF, ys[1]), outline=15)
    for x in (LEFT, RIGHT):
        for y in (TOP, BOTTOM):
            d.rectangle((x - 1, y - 1, x + 1, y + 1), fill=7)
    rot_cw(image).save(RES / "pitch.png")


def dot(d, x, y, w, h, colour):
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=colour)


def outline(image):
    """Black edge round every figure, so it reads on the grass."""
    src = image.copy().load()
    out = image.load()
    for y in range(image.height):
        for x in range(image.width):
            if src[x, y]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < image.width and 0 <= ny < image.height and src[nx, ny] > 1:
                    out[x, y] = 1
                    break
    return image


def standing(direction, swing, kick=False):
    """One 16x16 figure. swing is -2..2: how far the left leg is ahead."""
    image = indexed((16, 16), PLAYER_PAL)
    d = ImageDraw.Draw(image)
    dx, dy = DIRS[direction]
    bob = 1 if abs(swing) == 2 else 0
    for side, step in ((-1, swing), (1, -swing)):
        if kick and side == 1:
            step = 3
        hip_x = 7 + (side if dy else 0) + (0 if dy else side // 2)
        hip_x = 6 if side < 0 else 8
        if not dy:
            hip_x = 7
        fx = hip_x + (dx * step * 3) // 2
        fy = 12 + (dy * step) // 2 - (1 if step < 0 else 0)
        dot(d, (hip_x + fx) // 2, 11, 2, 2, 2 if side < 0 else 3)
        dot(d, fx, fy, 2, 2, 8)
        dot(d, fx + (dx if dx > 0 else 0), fy + 2, 2 if not dx else 2, 1, 9)
    width = 6 if dy else 4
    left = 8 - width // 2
    dot(d, left, 6 - bob, width, 4, 4)
    dot(d, left + (0 if dx > 0 else width - 1), 6 - bob, 1, 4, 5)
    for column in range(1, width - 1, 2):
        dot(d, left + column, 6 - bob, 1, 4, 10)
    dot(d, left, 10 - bob, width, 2, 6)
    # arms swing against the legs
    for side, step in ((-1, -swing), (1, swing)):
        ax = (left - 1 if side < 0 else left + width) if dy else 7 + (dx * step * 3) // 2
        ay = 7 - bob + (dy * step) // 2
        dot(d, ax, ay, 1, 2, 4)
        dot(d, ax, ay + 2, 1, 1, 2)
    head_x = 6 + dx
    dot(d, head_x, 1 - bob, 4, 5, 2)
    dot(d, head_x, 1 - bob, 4, 2, 7)
    if dy < 0:
        dot(d, head_x, 1 - bob, 4, 4, 7)
    elif dx > 0:
        dot(d, head_x, 3 - bob, 1, 2, 7)
        dot(d, head_x + 2, 3 - bob, 1, 1, 1)
    elif dx < 0:
        dot(d, head_x + 3, 3 - bob, 1, 2, 7)
        dot(d, head_x + 1, 3 - bob, 1, 1, 1)
    else:
        dot(d, head_x, 3 - bob, 1, 1, 1)
        dot(d, head_x + 3, 3 - bob, 1, 1, 1)
    return outline(image)


def lying(direction):
    """Sliding along `direction`: boots first, head trailing."""
    image = indexed((16, 16), PLAYER_PAL)
    d = ImageDraw.Draw(image)
    dx, dy = DIRS[direction]
    scale = 0.75 if dx and dy else 1.0

    def at(along, size, colour):
        x = round(8 + dx * along * scale - size / 2)
        y = round(9 + dy * along * scale - size / 2)
        dot(d, x, y, size, size, colour)

    at(-5, 4, 2)
    at(-6, 3, 7)
    at(-2, 5, 4)
    at(0, 4, 4)
    for along in (-2, 0):
        at(along, 1, 10)
    at(2, 4, 6)
    at(4, 2, 2)
    at(5, 2, 8)
    at(6, 2, 9)
    return outline(image)


def cheering(frame):
    image = standing(4, 0)
    d = ImageDraw.Draw(image)
    for x in (3, 12):
        dot(d, x, 3 - frame, 1, 4, 4)
        dot(d, x, 2 - frame, 1, 1, 2)
    return image


def players():
    sheet = indexed((128, 160), PLAYER_PAL)
    for direction in range(8):
        frames = [standing(direction, s) for s in (2, 0, -2, 0)]
        frames += [standing(direction, 0), standing(direction, -1, kick=True)]
        for i, frame in enumerate(frames):
            sheet.paste(frame, (i * 16, direction * 16))
        sheet.paste(lying(direction), (direction * 16, 128))
    for i, frame in enumerate((lying(2), cheering(0), cheering(1))):
        sheet.paste(frame, (i * 16, 144))
    rot_cells(sheet, 16).save(RES / "players.png")


def ball():
    sheet = indexed((24, 8), PITCH_PAL)
    d = ImageDraw.Draw(sheet)
    for frame, spot in enumerate(((2, 2), (3, 3))):
        x = frame * 8
        d.ellipse((x + 1, 1, x + 5, 5), fill=15, outline=6)
        d.point((x + spot[0], spot[1]), fill=5)
        d.point((x + 4, 4), fill=4)
    d.ellipse((17, 3, 21, 5), fill=14)
    rot_cells(sheet, 8).save(RES / "ball.png")


def marker():
    sheet = indexed((16, 8), PITCH_PAL)
    d = ImageDraw.Draw(sheet)
    for frame, colour in enumerate((7, 9)):
        x = frame * 8
        d.polygon(((x + 1, 1), (x + 7, 1), (x + 4, 5)), fill=colour, outline=6)
    rot_cells(sheet, 8).save(RES / "marker.png")


if __name__ == "__main__":
    RES.mkdir(exist_ok=True)
    pitch()
    players()
    ball()
    marker()
    (RES / "resources.res").write_text(
        'IMAGE pitch "pitch.png" NONE\n'
        'SPRITE players "players.png" 2 2 NONE 0\n'
        'SPRITE ballArt "ball.png" 1 1 NONE 0\n'
        'SPRITE marker "marker.png" 1 1 NONE 0\n')
