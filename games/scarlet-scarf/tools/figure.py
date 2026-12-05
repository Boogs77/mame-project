"""Draw the hero over a pose: joints given in frame pixels become a small shaded figure.

Requires Pillow and NumPy.
"""
import math

import numpy as np
from PIL import Image, ImageDraw

W = H = 64
OX, OY = 32, 62      # the point of the frame that stands on the floor
GROUND = OY - 1.5    # height of ankle and toe joints standing on it
SUPER = 6            # shapes are drawn this many times larger, then reduced

# 1 outline, 2 tunic, 3 tunic shade, 4 trousers, 5 trousers shade, 6 skin, 7 skin shade,
# 8 hair, 9 scarf, 10 scarf shade, 11 leather, 12 trousers light, 13 leather shade,
# 14 tunic light, 15 text
PALETTE = ["ff00ff", "181018", "f0e8d8", "b8a898", "485880", "2c3658", "e8a878", "b07858",
           "382014", "e83840", "981828", "9a6430", "6878a0", "5c3818", "fff8f0", "ffffff"]

HEAD_SIDE = ["..HHHH...",
             ".HHHHHHH.",
             "HHHHHHHHH",
             "HHHHSHSS.",
             "HHHsSSES.",
             "HHHsSSSSS",
             ".HHsSSSS.",
             "..HsSSSs.",
             "....sSS.."]
HEAD_FRONT = ["..HHHHH..",
              ".HHHHHHH.",
              "HHHHHHHHH",
              "HHSSSSSHH",
              "HsSESESsH",
              "HsSSSSSsH",
              ".sSSsSSs.",
              "..sSSSs..",
              "...sSs..."]
HEAD_COLOURS = {"H": 8, "S": 6, "s": 7, "E": 1}


def _mask(shapes):
    big = Image.new("L", (W * SUPER, H * SUPER), 0)
    d = ImageDraw.Draw(big)
    for kind, data in shapes:
        if kind == "limb":
            (a, ra), (b, rb) = data
            a, b = np.array(a) * SUPER, np.array(b) * SUPER
            for t in np.linspace(0, 1, max(2, int(np.linalg.norm(b - a) / 2))):
                c, r = a + (b - a) * t, (ra + (rb - ra) * t) * SUPER
                d.ellipse((c[0] - r, c[1] - r, c[0] + r, c[1] + r), fill=255)
        else:
            d.polygon([(x * SUPER, y * SUPER) for x, y in data], fill=255)
    return np.array(big.resize((W, H), Image.BOX)) >= 112


def _shifted(m, dx, dy):
    out = np.zeros_like(m)
    out[max(dy, 0):H + min(dy, 0), max(dx, 0):W + min(dx, 0)] = \
        m[max(-dy, 0):H + min(-dy, 0), max(-dx, 0):W + min(-dx, 0)]
    return out


def _around(m):
    return (_shifted(m, 1, 0) | _shifted(m, -1, 0) | _shifted(m, 0, 1) | _shifted(m, 0, -1)) & ~m


def _paint(img, shapes, colour, shade=None, light=None, edge=None):
    m = _mask(shapes)
    if edge:  # separate this part from what lies behind it
        img[_around(m) & (img > 0)] = edge
    img[m] = colour
    if light:
        img[m & ~_shifted(m, -1, 1)] = light
    if shade:
        img[m & (~_shifted(m, 1, 0) | ~_shifted(m, 0, -1))] = shade


def _limb(a, ra, b, rb):
    return ("limb", ((tuple(a), ra), (tuple(b), rb)))


def figure(p, phase=0.0, behind=("l_arm", "l_leg"), dim=True, turn=0.0):
    """p: joint name -> (x, y). behind: limbs drawn before the body; with dim they are darker.
    turn: degrees towards the viewer, 0 is the profile."""
    img = np.zeros((H, W), np.uint8)

    def leg(side, near):
        cloth, dark = (4, 5) if near else (5, 1)
        hip, knee, ankle, toe = (p[side + k] for k in ("_hip", "_knee", "_ankle", "_toe"))
        cuff = knee + (ankle - knee) * 0.62
        _paint(img, [_limb(p["pelvis"] * 0.5 + hip * 0.5, 3.5, knee, 2.5), _limb(knee, 2.6, cuff, 2.1)],
               cloth, shade=dark, light=12 if near else None, edge=1 if near else None)
        tip = ankle + (toe - ankle) * 1.35
        _paint(img, [_limb(cuff, 1.9, ankle, 1.5), _limb(ankle, 1.7, tip, 1.1)], 11 if near else 13,
               shade=13 if near else 1)

    def arm(side, near):
        shoulder, elbow, wrist, hand = (p[side + k] for k in ("_shoulder", "_elbow", "_wrist", "_hand"))
        shoulder = shoulder * 0.7 + p["chest"] * 0.3
        _paint(img, [_limb(shoulder, 2.4, elbow, 1.7)], 2 if near else 3, shade=3 if near else 5,
               edge=3 if near else None)
        end = wrist + (hand - wrist) * 1.2
        _paint(img, [_limb(elbow, 1.6, wrist, 1.1), _limb(wrist, 1.2, end, 1.3)], 6 if near else 7,
               shade=7 if near else 8, edge=3 if near else None)

    def limbs(front):
        for name in ("l_arm", "l_leg", "r_leg", "r_arm"):
            if (name not in behind) == front:
                side, kind = name.split("_")
                (leg if kind == "leg" else arm)(side, front or not dim)

    limbs(False)
    # the scarf streams out behind
    neck, pelvis, chest = p["neck"], p["pelvis"], p["chest"]
    reach = max(0.2, math.cos(math.radians(turn)))
    tail = [neck + np.array([-1.0, 0.5])]
    for i in range(1, 6):
        wave = math.sin(phase * 4 * math.pi - i * 1.25) * 0.45 * i
        tail.append(neck + np.array([-3.1 * i * reach, 0.15 * i + wave + (1 - reach) * 2.2 * i]))
    tail = [np.array([max(2.0, t[0]), min(H - 3.0, max(2.0, t[1]))]) for t in tail]
    _paint(img, [_limb(tail[i], 2.0 - i * 0.28, tail[i + 1], 1.75 - i * 0.28) for i in range(5)], 9, shade=10)
    if "r_leg" not in behind:
        side, kind = "r", "leg"
        leg(side, True)
    spine = chest - pelvis
    spine = spine / max(0.1, np.linalg.norm(spine))
    across = np.array([-spine[1], spine[0]])
    if across[0] < 0 and abs(spine[1]) > 0.3:
        across = -across
    wide = 1.0 + 0.3 * math.sin(math.radians(turn))
    middle = pelvis + (chest - pelvis) * 0.55
    _paint(img, [_limb(pelvis, 3.3 * wide, middle, 3.2 * wide),
                 _limb(middle, 3.3 * wide, chest + spine * 0.5 + across * 0.6, 4.0 * wide),
                 _limb(chest, 3.4 * wide, neck, 1.8),
                 ("poly", [pelvis + across * 3.4 * wide, pelvis - across * 3.4 * wide,
                           pelvis - spine * 4.5 - across * 3.8 * wide, pelvis - spine * 3.5 + across * 2.8 * wide])],
           2, shade=3, light=14)
    waist = pelvis + spine * 1.2
    _paint(img, [_limb(waist - across * 3.1 * wide, 1.0, waist + across * 3.1 * wide, 1.0)], 11, shade=13)
    up = p["skull"] - neck
    up = up / max(0.1, np.linalg.norm(up))
    centre = neck + up * 5.2
    _paint(img, [_limb(neck, 1.5, centre, 1.5)], 7)
    stamp = np.array([[HEAD_COLOURS.get(ch, 0) for ch in row] for row in (HEAD_FRONT if turn > 55 else HEAD_SIDE)],
                     np.uint8)
    if abs(math.degrees(math.atan2(up[0], -up[1]))) > 55:
        stamp = np.rot90(stamp, -1 if up[0] > 0 else 1)
    x0, y0 = int(round(centre[0] - 4.2)), int(round(centre[1] - 5.0))
    for (dy, dx), colour in np.ndenumerate(stamp):
        if colour and 0 <= y0 + dy < H and 0 <= x0 + dx < W:
            img[y0 + dy, x0 + dx] = colour
    _paint(img, [_limb(neck + np.array([-1.8, 0.2]), 1.5, neck + np.array([1.9, 0.6]), 1.3)], 9, shade=10)
    # the near leg was already drawn under the tunic
    for name in ("l_leg", "l_arm", "r_arm"):
        if name not in behind:
            side, kind = name.split("_")
            (leg if kind == "leg" else arm)(side, True)
    solid = img > 0
    img[_around(solid)] = 1
    return img
