"""Zone 1, the outer courtyard of the monastery (screens 1-4). Requires Pillow.

Two planes of 8x8 tiles with 15 colours each: the far night (sky, mountains, the monastery on
its crag) and the near front (walls, walkways). Flames, banners and snow are small sprites.
"""
import math
import random

from PIL import Image, ImageDraw

W, H = 320, 224
LEVELS = (0, 36, 73, 109, 146, 182, 219, 255)  # the steps of a Mega Drive colour channel


def _snap(c):
    return "".join(f"{min(LEVELS, key=lambda v: abs(v - int(c[i:i + 2], 16))):02x}" for i in (0, 2, 4))


# far plane
FAR = ["000024", "00002c", "002449", "24246d", "49496d", "6d6d92", "9292b6", "dbdbff",
       "ffffdb", "244949", "000049", "ffb649", "496d92", "b6b6db", "240049"]
SKY0, DARK, SKY1, SKY2, M1, M2, M3, STAR, MOON, PINE, SKY3, LIT, M4, SNOWFAR, SKY4 = range(1, 16)
# near plane; 15 must stay white, the text uses it
NEAR = ["24246d", "49496d", "6d6d92", "9292b6", "b6b6db", "240000", "492400", "924900",
        "db6d00", "ffb600", "ffff6d", "246d6d", "004949", "db9224", "ffffff"]
INK, S1, S2, S3, SNOW2, W0, W1, W2, F1, F2, F3, TEAL, TEAL2, GOLD, SNOW = range(1, 16)

# Moving pieces: kind, x of the left side, y of the top, per screen.
FLAME, BANNER = 0, 1
FLAME_AT = lambda x, floor: (FLAME, x - 12, floor - 50)
BANNER_AT = lambda x: (BANNER, x - 12, 119)

# What stands on each screen.
PROPS = [
    {"walls": [(0, 64)], "posts": [98], "braziers": [(146, 208)]},
    {"walls": [], "posts": [132], "braziers": [(60, 208), (268, 208)], "arch": 232},
    {"walls": [(256, 320)], "posts": [200], "braziers": [(44, 208)]},
    {"walls": [(0, 64)], "posts": [98], "braziers": [(146, 208), (236, 144)], "pillars": [(176, 160, 208), (288, 160, 224)]},
]
MOONS = [(236, 18), (250, 26), (208, 14), (236, 18)]
CRAGS = [0, 70, -40, 36]  # where the monastery stands in the distance


def _plane(palette, fill=0):
    img = Image.new("P", (W, H), fill)
    flat = [255, 0, 255]
    for c in palette:
        flat += [int(_snap(c)[i:i + 2], 16) for i in (0, 2, 4)]
    img.putpalette(flat)
    return img


BAYER = ((0, 8, 2, 10), (12, 4, 14, 6), (3, 11, 1, 9), (15, 7, 13, 5))


def far_plane(screen):
    rng = random.Random(7 + screen)
    img = _plane(FAR, SKY0)
    px = img.load()
    bands = [(0, SKY0), (40, SKY4), (72, SKY1), (112, SKY3), (150, SKY2)]
    for y in range(H):
        i = max(i for i, b in enumerate(bands) if b[0] <= y)
        colour, below = bands[i][1], bands[min(i + 1, len(bands) - 1)]
        span = below[0] - bands[i][0]
        mix = max(0.0, (y - bands[i][0]) / span * 1.6 - 0.6) if span else 0
        for x in range(W):
            px[x, y] = below[1] if mix * 16 > BAYER[y % 4][x % 4] else colour
    d = ImageDraw.Draw(img)
    for _ in range(46):
        x, y = rng.randrange(W), rng.randrange(8, 84)
        px[x, y] = STAR if rng.random() < 0.35 else M2
    mx, my = MOONS[screen]
    d.ellipse((mx, my, mx + 32, my + 32), fill=MOON)
    for cx, cy, r in ((8, 10, 4), (22, 20, 3), (14, 26, 2)):
        d.ellipse((mx + cx - r, my + cy - r, mx + cx + r, my + cy + r), fill=SNOWFAR)

    def ridge(points, body, shade, cap, depth, move):
        points = [((x + move) % 384 - 32, y) for x, y in points]
        points.sort()
        points = [(-40, points[0][1] + 20)] + points + [(360, points[-1][1] + 20)]
        d.polygon(points + [(360, H), (-40, H)], fill=body)
        for k in range(1, len(points) - 1):
            x, y = points[k]
            left, right = points[k - 1], points[k + 1]
            if y < left[1] and y < right[1]:  # a summit
                fl, fr = depth / max(1, left[1] - y), depth / max(1, right[1] - y)
                a = (x + (left[0] - x) * fl, y + depth)
                b = (x + (right[0] - x) * fr, y + depth)
                d.polygon([(x, y), a, (x - 6, y + depth - 6), (x - 1, y + depth + 3), (x + 6, y + depth - 5), b], fill=cap)
                d.polygon([(x, y), b, (x + 6, y + depth - 5), (x + 3, y + depth)], fill=shade)
                d.polygon([(x, y + depth + 3), (right[0], right[1] + 8), (x + 8, y + depth + 34)], fill=shade)

    ridge([(0, 112), (34, 78), (62, 104), (104, 58), (142, 100), (178, 84), (214, 112), (262, 70), (296, 98), (340, 88)],
          M1, SKY3, SNOWFAR, 20, screen * 40)
    ridge([(0, 146), (28, 128), (70, 152), (118, 116), (160, 150), (196, 132), (240, 158), (288, 124), (344, 142)],
          SKY2, SKY1, M3, 12, screen * 96)
    # the monastery on its crag
    m = CRAGS[screen]
    d.polygon([(m + 60, H), (m + 84, 150), (m + 104, 128), (m + 166, 126), (m + 192, 160), (m + 214, H)], fill=SKY4)
    d.line([(m + 84, 150), (m + 104, 128), (m + 166, 126), (m + 192, 160)], fill=SKY2)
    for x, y, w, h in ((106, 98, 16, 32), (124, 110, 34, 20), (160, 80, 14, 48), (176, 126, 14, 22)):
        x += m
        d.rectangle((x, y, x + w, y + h), fill=DARK)
        d.polygon([(x - 3, y), (x + w // 2, y - 11), (x + w + 3, y)], fill=DARK)
        d.line((x - 3, y - 1, x + w // 2, y - 12), fill=M3)
        d.line((x, y, x, y + h), fill=SKY2)
        for wx in range(x + 4, x + w - 2, 7):
            d.rectangle((wx, y + 6, wx + 1, y + 10), fill=LIT)
            if rng.random() < 0.5:
                d.rectangle((wx, y + 16, wx + 1, y + 19), fill=LIT)
    # pines along the bottom
    for x in range(-4, W, 11):
        top = 176 + rng.randrange(0, 18)
        for k in range(5):
            d.polygon([(x - 3 - k * 2, top + 8 + k * 7), (x, top + k * 7), (x + 3 + k * 2, top + 8 + k * 7)],
                      fill=PINE if k % 2 else DARK)
    d.rectangle((0, 214, W, H), fill=DARK)
    return img


def _block(d, x, y, w, h, face=S1):
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=face)
    d.line((x, y, x + w - 1, y), fill=S2)
    d.line((x, y, x, y + h - 1), fill=S2)
    d.line((x, y + h - 1, x + w - 1, y + h - 1), fill=INK)
    d.line((x + w - 1, y, x + w - 1, y + h - 1), fill=INK)


def _cell(d, x, y):
    """One column of walkway: snow on top, a thick lip of cut stone."""
    d.rectangle((x, y, x + 31, y + 2), fill=SNOW)
    d.line((x, y + 3, x + 31, y + 3), fill=SNOW2)
    for sx, n in ((4, 2), (13, 3), (24, 1)):
        d.line((x + sx, y + 4, x + sx, y + 3 + n), fill=SNOW2)
    for half in (0, 16):
        _block(d, x + half, y + 5, 16, 8, S2)
        d.line((x + half + 2, y + 6, x + half + 13, y + 6), fill=S3)
    d.rectangle((x, y + 13, x + 31, y + 15), fill=INK)
    d.line((x + 9, y + 7, x + 11, y + 10), fill=INK)


def _walls(d, x0, x1):
    """A broken courtyard wall with a barred arch."""
    for row in range(6):
        y = 96 + row * 16
        for x in range(x0 - (row % 2) * 16, x1 - (24 if row == 0 else 0), 32):
            _block(d, x, y, 32, 16)
    d.rectangle((x0, 94, x0 + 38, 95), fill=SNOW)
    d.pieslice((x0 + 10, 124, x0 + 45, 160), 180, 360, fill=INK)
    d.pieslice((x0 + 13, 127, x0 + 42, 157), 180, 360, fill=0)
    d.rectangle((x0 + 10, 142, x0 + 45, 191), fill=INK)
    d.rectangle((x0 + 13, 142, x0 + 42, 191), fill=0)
    for x in (19, 27, 35):
        d.line((x0 + x, 130, x0 + x, 191), fill=INK)
    d.line((x0 + 13, 160, x0 + 42, 160), fill=INK)


def _gate_arch(d, x):
    """A lone arch still standing."""
    for y in range(144, 208, 16):
        _block(d, x, y, 12, 16)
        _block(d, x + 52, y, 12, 16)
    d.arc((x, 112, x + 63, 176), 180, 360, fill=S1, width=11)
    d.arc((x, 112, x + 63, 176), 180, 360, fill=S2, width=2)
    d.line((x + 4, 118, x + 20, 112), fill=SNOW)
    d.line((x + 20, 112, x + 44, 112), fill=SNOW)


def _pillar(d, x, top, bottom):
    for y in range(top, bottom, 16):
        h = min(16, bottom - y)
        _block(d, x, y, 16, h)
        d.rectangle((x + 3, y + 3, x + 5, y + max(3, h - 4)), fill=S2)
    d.rectangle((x - 3, top, x + 18, top + 5), fill=S2)
    d.line((x - 3, top, x + 18, top), fill=S3)
    d.rectangle((x - 3, bottom - 6, x + 18, bottom - 1), fill=S2)
    d.line((x - 3, bottom - 6, x + 18, bottom - 6), fill=S3)


def _brazier(d, x, y):
    d.line((x - 5, y, x - 2, y - 12), fill=W1, width=2)
    d.line((x + 5, y, x + 2, y - 12), fill=W1, width=2)
    d.polygon([(x - 8, y - 18), (x + 8, y - 18), (x + 5, y - 11), (x - 5, y - 11)], fill=W1)
    d.line((x - 8, y - 18, x + 8, y - 18), fill=GOLD)


def near_plane(screen, screens, floor_y):
    """screens: the whole level, to know whether a walkway goes on over the edge of the screen."""
    img = _plane(NEAR)
    d = ImageDraw.Draw(img)
    props = PROPS[screen]
    for x0, x1 in props.get("walls", []):
        _walls(d, x0, x1)
    if "arch" in props:
        _gate_arch(d, props["arch"])
    for pillar in props.get("pillars", []):
        _pillar(d, *pillar)
    for x in props.get("posts", []):
        d.rectangle((x, 110, x + 3, 207), fill=W0)
        d.line((x + 1, 110, x + 1, 207), fill=W1)
        d.rectangle((x - 12, 116, x + 22, 118), fill=W1)
    for x, y in props.get("braziers", []):
        _brazier(d, x, y)
    for r in range(3):
        long = "".join(s[r] for s in screens)
        for c in range(10):
            at = screen * 10 + c
            cell = long[at]
            if cell == " ":
                continue
            x, y = c * 32, floor_y[r]
            if cell == "_":  # a fallen lintel hanging over the way
                d.rectangle((x, y - 62, x + 31, y - 36), fill=S1)
                _block(d, x, y - 62, 32, 12)
                _block(d, x, y - 50, 32, 14, S2)
                d.line((x, y - 36, x + 31, y - 36), fill=S3)
                d.rectangle((x, y - 64, x + 31, y - 63), fill=SNOW)
                d.line((x + 12, y - 35, x + 12, y - 31), fill=SNOW2)
            _cell(d, x, y)
            before = at > 0 and long[at - 1] != " "
            after = at + 1 < len(long) and long[at + 1] != " "
            if not before:  # cut ends, so that an edge is easy to judge
                d.rectangle((x, y, x + 2, y + 12), fill=SNOW)
                d.line((x, y + 4, x, y + 15), fill=GOLD)
            if not after:
                d.rectangle((x + 29, y, x + 31, y + 12), fill=S3)
                d.line((x + 31, y + 4, x + 31, y + 15), fill=GOLD)
            if (at * 7 + r) % 5 == 1:  # icicles here and there
                for k, n in enumerate((6, 10, 4)):
                    d.line((x + 14 + k * 3, y + 16, x + 14 + k * 3, y + 16 + n), fill=SNOW2 if k == 1 else S3)
    return img


def decor():
    """The moving pieces of each screen."""
    pieces = []
    for n, props in enumerate(PROPS):
        pieces += [(n,) + FLAME_AT(x, y) for x, y in props.get("braziers", [])]
        pieces += [(n,) + BANNER_AT(x + 13) for x in props.get("posts", [])]
    return pieces


def flame_sheet(frames=4):
    """24x32 frames; the bottom row sits on the rim of a brazier."""
    sheet = _plane(NEAR).crop((0, 0, 24 * frames, 32))
    d = ImageDraw.Draw(sheet)
    for n in range(frames):
        rng = random.Random(31 + n)
        x, y = n * 24 + 12, 31
        for colour, wide, tall in ((F1, 7, 15), (F2, 5, 11), (F3, 2, 6)):
            lean = rng.randrange(-3, 4)
            d.polygon([(x - wide, y), (x - wide + 1, y - tall // 2), (x + lean, y - tall - rng.randrange(0, 5)),
                       (x + wide - 1, y - tall // 2), (x + wide, y)], fill=colour)
        for _ in range(3):
            d.point((x + rng.randrange(-7, 8), y - 17 - rng.randrange(0, 12)), fill=F2)
    return sheet


def banner_sheet(frames=8):
    """24x48 frames of a cloth hanging from a beam, its middle at x 12."""
    sheet = _plane(NEAR).crop((0, 0, 24 * frames, 48))
    d = ImageDraw.Draw(sheet)
    for n in range(frames):
        def wave(y):
            return int(round(math.sin(n / frames * 2 * math.pi + y * 0.18) * 2 * y / 40))

        left = n * 24
        for y in range(0, 45):
            o, tail = wave(y), max(0, y - 35)
            d.line((left + 5 + o, y, left + 19 + o, y), fill=TEAL if (y + o) % 13 > 3 else TEAL2)
            d.point((left + 5 + o, y), fill=GOLD)
            d.point((left + 19 + o, y), fill=TEAL2)
            if tail:
                d.line((left + 12 + o - tail // 2 - 1, y, left + 12 + o + tail // 2 + 1, y), fill=0)
        o = wave(13)
        d.polygon([(left + 12 + o, 7), (left + 16 + o, 13), (left + 12 + o, 19), (left + 8 + o, 13)], fill=GOLD)
    return sheet


def flake_sheet():
    """Two snowflakes: a large near one and a small far one."""
    sheet = _plane(NEAR).crop((0, 0, 16, 8))
    d = ImageDraw.Draw(sheet)
    d.rectangle((3, 3, 4, 4), fill=SNOW)
    d.point((11, 3), fill=SNOW2)
    return sheet
