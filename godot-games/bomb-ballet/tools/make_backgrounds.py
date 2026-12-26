"""Paint the 30 stage backgrounds (art/bg/01.png ... 30.png), 240x320, our own drawings."""
import random
from pathlib import Path
from PIL import Image, ImageDraw

W, H, G = 240, 320, 312  # G = ground line
OUT = Path(__file__).resolve().parent.parent / "art" / "bg"

SKIES = {
    "night": ((8, 8, 34), (56, 28, 78)), "dusk": ((40, 28, 90), (214, 96, 90)),
    "sunset": ((86, 44, 104), (240, 150, 72)), "day": ((52, 112, 190), (156, 206, 232)),
    "dawn": ((72, 84, 150), (240, 170, 160)), "polar": ((4, 14, 36), (20, 66, 92)),
    "sand": ((96, 140, 186), (232, 198, 140)), "jungle": ((30, 90, 110), (150, 196, 140)),
}


def mix(a, b, t):
    return tuple(int(x + (y - x) * t) for x, y in zip(a, b))


def box(d, x, y, w, h, c):  # y = base line
    d.rectangle((x, y - h, x + w - 1, y), fill=c)


def tri(d, x, y, w, h, c):
    d.polygon([(x, y), (x + w // 2, y - h), (x + w, y)], fill=c)


def dome(d, x, y, w, h, c):
    d.pieslice((x, y - h, x + w, y + h), 180, 360, fill=c)


def windows(d, x, y, w, h, c, r, p=0.4):
    for j in range(y - h + 4, y - 4, 7):
        for i in range(x + 3, x + w - 3, 5):
            if r.random() < p:
                d.rectangle((i, j, i + 1, j + 2), fill=c)


def hills(d, c, base, amp, r, step=30):
    pts = [(-10, H)] + [(x, base - r.randint(0, amp)) for x in range(-10, W + step, step)] + [(W + 10, H)]
    d.polygon(pts, fill=c)


def water(d, c, light, r, top=282):
    d.rectangle((0, top, W, G), fill=c)
    for _ in range(70):
        x, y = r.randint(0, W), r.randint(top + 2, G - 2)
        d.line((x, y, x + r.randint(3, 10), y), fill=light)


def palm(d, x, y, h, c):
    d.line((x, y, x + 5, y - h), fill=c, width=3)
    for dx, dy in ((-18, 4), (-12, -8), (2, -12), (16, -7), (20, 6)):
        d.line((x + 5, y - h, x + 5 + dx // 2, y - h + dy // 2 - 3, x + 5 + dx, y - h + dy), fill=c, width=2)


def skyline(d, c, lit, r, low=30, high=110):
    x = -6
    while x < W:
        w, h = r.randint(18, 34), r.randint(low, high)
        box(d, x, G, w, h, c)
        windows(d, x, G, w, h, lit, r)
        x += w + r.randint(0, 3)


# every scene: f(draw, main colour, far colour, light colour, random)
def paris(d, c, f, l, r):
    skyline(d, f, l, r, 20, 50)
    d.polygon([(70, G), (104, 240), (114, 130), (126, 130), (136, 240), (170, G), (146, G),
               (130, 278), (110, 278), (94, G)], fill=c)
    for y, w in ((240, 46), (194, 28), (130, 16)):
        box(d, 120 - w // 2, y, w, 5, c)
    d.line((120, 130, 120, 108), fill=c, width=2)


def pisa(d, c, f, l, r):
    hills(d, f, 290, 24, r)
    for i in range(8):
        x, y = 140 + i * 3, G - i * 20
        box(d, x, y, 40, 17, c)
        for k in range(5):
            box(d, x + 4 + k * 8, y - 3, 3, 9, f)
    box(d, 20, G, 70, 40, c)
    dome(d, 34, G - 40, 42, 26, c)


def giza(d, c, f, l, r):
    tri(d, 100, G, 150, 120, f)
    tri(d, -10, G, 160, 140, c)
    tri(d, 150, G, 110, 80, c)
    d.ellipse((180, 60, 212, 92), fill=l)
    palm(d, 210, G, 50, c)


def venice(d, c, f, l, r):
    for x in range(0, W, 30):
        h = r.randint(50, 90)
        box(d, x, 284, 27, h, f if x % 60 else c)
        windows(d, x, 284, 27, h, l, r, 0.6)
    box(d, 160, 284, 20, 140, c)
    tri(d, 158, 144, 24, 30, c)
    water(d, (30, 70, 110), l, r)
    d.polygon([(40, 296), (60, 304), (110, 304), (130, 290), (112, 298), (58, 298)], fill=c)
    d.line((84, 297, 90, 272), fill=c, width=2)


def london(d, c, f, l, r):
    skyline(d, f, l, r, 30, 60)
    box(d, 164, G, 28, 150, c)
    box(d, 160, 162, 36, 34, c)
    d.ellipse((167, 134, 189, 156), fill=l)
    d.line((178, 145, 178, 137), fill=c)
    d.line((178, 145, 184, 147), fill=c)
    tri(d, 160, 128, 36, 40, c)
    box(d, 20, G, 130, 34, c)
    windows(d, 20, G, 130, 34, l, r, 0.7)


def newyork(d, c, f, l, r):
    skyline(d, f, l, r, 70, 150)
    skyline(d, c, l, r, 30, 90)
    box(d, 104, G, 30, 170, c)
    box(d, 110, 142, 18, 24, c)
    d.line((119, 118, 119, 92), fill=c, width=2)
    windows(d, 104, G, 30, 170, l, r, 0.5)


def rio(d, c, f, l, r):
    d.polygon([(0, G), (30, 220), (52, 140), (68, 148), (92, 250), (120, G)], fill=f)
    d.ellipse((130, 190, 196, 340), fill=c)
    box(d, 57, 142, 3, 26, c)
    d.line((46, 124, 71, 124), fill=c, width=3)
    water(d, (30, 90, 130), l, r, 290)
    palm(d, 212, G, 60, c)


def tokyo(d, c, f, l, r):
    d.polygon([(10, G), (100, 170), (124, 170), (230, G)], fill=f)
    d.polygon([(82, 198), (100, 170), (124, 170), (144, 200), (128, 192), (116, 204), (102, 190)], fill=(235, 238, 250))
    for i in range(5):
        w = 60 - i * 8
        y = G - i * 24
        box(d, 36 - w // 4, y, w // 2, 18, c)
        d.polygon([(36 - w // 2, y - 16), (36 - w // 4, y - 26), (36 + w // 4, y - 26), (36 + w // 2, y - 16)], fill=c)
    for x in (180, 215):
        d.line((x, G, x, G - 40), fill=c, width=3)
        for _ in range(60):
            px, py = x + r.randint(-20, 20), G - 45 + r.randint(-16, 14)
            d.rectangle((px, py, px + 2, py + 2), fill=(232, 150, 180))


def rome(d, c, f, l, r):
    hills(d, f, 280, 30, r)
    d.polygon([(20, G), (20, 196), (150, 196), (170, 226), (220, 232), (220, G)], fill=c)
    for row, y in enumerate((222, 258, 296)):
        for x in range(30, 200 if row else 140, 18):
            dome(d, x, y - 14, 10, 8, f)
            box(d, x, y, 11, 14, f)


def sydney(d, c, f, l, r):
    skyline(d, f, l, r, 20, 60)
    water(d, (28, 74, 120), l, r, 270)
    box(d, 20, 290, 200, 10, c)
    for x, w, h in ((34, 60, 70), (66, 70, 96), (110, 60, 74), (146, 50, 52)):
        d.pieslice((x - w // 2, 280 - h, x + w // 2 + 20, 280 + h), 270, 360, fill=(226, 228, 240))


def moscow(d, c, f, l, r):
    box(d, 0, G, W, 30, f)
    for x, h, col in ((50, 90, (170, 60, 70)), (90, 130, (60, 120, 90)), (128, 160, (180, 140, 50)), (170, 104, (70, 90, 160))):
        box(d, x, G, 24, h, c)
        d.ellipse((x - 4, G - h - 30, x + 28, G - h + 4), fill=col)
        tri(d, x + 4, G - h - 24, 16, 20, col)
        d.line((x + 12, G - h - 44, x + 12, G - h - 56), fill=l)
        windows(d, x, G, 24, h, l, r, 0.5)


def agra(d, c, f, l, r):
    white = mix(c, (250, 245, 255), 0.55)
    box(d, 50, 290, 140, 14, white)
    box(d, 78, 276, 84, 56, white)
    dome(d, 90, 220, 60, 48, white)
    d.line((120, 172, 120, 156), fill=white, width=2)
    for x in (52, 184):
        box(d, x, 276, 6, 110, white)
        dome(d, x - 2, 166, 10, 8, white)
    for x in (80, 100, 130, 150):
        box(d, x, 260, 10, 20, c)
        dome(d, x, 240, 9, 8, c)
    water(d, (40, 80, 120), white, r, 292)


def great_wall(d, c, f, l, r):
    hills(d, f, 230, 90, r, 40)
    hills(d, c, 290, 50, r, 40)
    pts = [(0, 290), (50, 250), (100, 272), (160, 214), (210, 240), (240, 220)]
    d.line(pts, fill=(176, 146, 110), width=8)
    for x, y in pts[1:-1]:
        box(d, x - 9, y + 4, 18, 22, (176, 146, 110))
        for k in (-9, -2, 5):
            box(d, x + k, y - 18, 4, 5, (176, 146, 110))


def athens(d, c, f, l, r):
    hills(d, f, 270, 40, r)
    d.polygon([(10, G), (40, 262), (200, 262), (232, G)], fill=c)
    stone = (210, 200, 180)
    box(d, 50, 262, 140, 8, stone)
    for x in range(56, 186, 18):
        box(d, x, 254, 8, 60, stone)
    box(d, 50, 194, 140, 10, stone)
    d.polygon([(46, 184), (120, 152), (194, 184)], fill=stone)


def mexico(d, c, f, l, r):
    hills(d, f, 260, 40, r)
    for i in range(7):
        box(d, 40 + i * 12, G - i * 18, 160 - i * 24, 18, c if i % 2 else mix(c, f, 0.3))
    box(d, 104, 186, 32, 22, c)
    d.polygon([(108, G), (116, 186), (124, 186), (132, G)], fill=f)
    for x in (10, 224):
        palm(d, x, G, 70, c)


def windmills(d, c, f, l, r):
    box(d, 0, G, W, 24, f)
    for x, h in ((40, 80), (130, 130), (200, 60)):
        d.polygon([(x - 18, G), (x - 10, G - h), (x + 10, G - h), (x + 18, G)], fill=c)
        dome(d, x - 11, G - h, 22, 12, c)
        for dx, dy in ((34, 34), (-34, 34), (34, -34), (-34, -34)):
            d.line((x, G - h - 4, x + dx, G - h - 4 + dy), fill=l, width=3)
    for x in range(4, W, 9):
        d.rectangle((x, 298 + x % 3 * 3, x + 3, 301 + x % 3 * 3), fill=((220, 60, 90), (240, 190, 40))[x % 2])


def moai(d, c, f, l, r):
    water(d, (30, 90, 140), l, r, 252)
    hills(d, f, 296, 24, r)
    for x, h in ((30, 80), (90, 108), (160, 66), (204, 90)):
        d.polygon([(x - 14, G), (x - 12, G - h), (x + 12, G - h), (x + 14, G)], fill=c)
        d.rectangle((x - 12, G - h + 14, x + 12, G - h + 19), fill=f)
        d.polygon([(x - 3, G - h + 20), (x + 3, G - h + 20), (x + 6, G - h + 48), (x - 6, G - h + 48)], fill=f)
        d.line((x - 7, G - h + 58, x + 7, G - h + 58), fill=f, width=2)


def savanna(d, c, f, l, r):
    d.ellipse((140, 176, 214, 250), fill=(250, 190, 80))
    hills(d, f, 286, 16, r)
    for x, h in ((40, 90), (196, 56)):
        d.line((x, G, x, G - h), fill=c, width=5)
        d.ellipse((x - 42, G - h - 20, x + 42, G - h + 4), fill=c)
    d.ellipse((104, 270, 142, 290), fill=c)  # giraffe
    d.line((136, 276, 148, 232), fill=c, width=6)
    d.ellipse((144, 226, 160, 236), fill=c)
    for x in (110, 118, 130, 138):
        d.line((x, 284, x, G), fill=c, width=3)


def alps(d, c, f, l, r):
    for x, w, h, col in ((-40, 170, 170, f), (90, 190, 200, f), (20, 160, 120, c)):
        tri(d, x, G, w, h, col)
        cx, top = x + w // 2, G - h
        d.polygon([(cx, top), (cx - w // 8, top + h // 4), (cx - w // 20, top + h // 5),
                   (cx + w // 20, top + h // 4), (cx + w // 8, top + h // 4)], fill=(232, 238, 250))
    for x in range(0, W, 14):
        tri(d, x, G, 16, r.randint(22, 46), (20, 60, 52))


def canyon(d, c, f, l, r):
    for x, w, h in ((-10, 60, 150), (70, 40, 90), (180, 70, 170)):
        box(d, x, G, w, h, f)
        box(d, x - 6, G, w + 12, h // 2, c)
    for x, h in ((100, 60), (150, 40)):
        box(d, x, G, 8, h, (40, 96, 70))
        d.line((x - 10, G - h // 2, x + 4, G - h // 2), fill=(40, 96, 70), width=5)
        d.line((x - 9, G - h // 2, x - 9, G - h + 8), fill=(40, 96, 70), width=5)


def arctic(d, c, f, l, r):
    for base, col in ((60, (50, 200, 140)), (92, (90, 130, 220)), (120, (60, 190, 180))):
        pts = [(x, base + r.randint(-14, 14)) for x in range(0, W + 20, 20)]
        d.line(pts, fill=col, width=4)
    hills(d, (170, 196, 226), 290, 30, r)
    for x in (50, 170):
        dome(d, x, 304, 56, 34, (232, 240, 252))
        for y in (282, 293):
            d.line((x + 6, y, x + 50, y), fill=(150, 176, 210))
        dome(d, x + 20, 306, 16, 14, c)


def island(d, c, f, l, r):
    d.ellipse((96, 200, 144, 248), fill=(255, 214, 120))
    water(d, (24, 100, 140), l, r, 250)
    d.ellipse((-30, 280, 130, 350), fill=(196, 168, 110))
    d.ellipse((150, 292, 270, 346), fill=(196, 168, 110))
    for x, h in ((30, 90), (66, 62), (200, 76)):
        palm(d, x, 296, h, c)


def dubai(d, c, f, l, r):
    skyline(d, f, l, r, 40, 100)
    d.polygon([(108, G), (114, 190), (118, 190), (119, 80), (121, 80), (123, 170), (128, 170), (136, G)], fill=c)
    d.polygon([(184, G), (184, 190), (196, 172), (214, 200), (224, 270), (224, G)], fill=c)
    windows(d, 112, G, 20, 110, l, r, 0.6)
    hills(d, (150, 110, 80), 306, 12, r)


def barcelona(d, c, f, l, r):
    skyline(d, f, l, r, 20, 55)
    for x, h in ((66, 120), (90, 165), (132, 172), (158, 128)):
        d.polygon([(x, G), (x + 2, G - h + 30), (x + 8, G - h), (x + 14, G - h + 30), (x + 16, G)], fill=c)
        for y in range(G - h + 40, G - 40, 12):
            d.ellipse((x + 5, y, x + 10, y + 6), fill=l)
        d.line((x + 8, G - h, x + 8, G - h - 8), fill=(220, 80, 60), width=2)
    box(d, 66, G, 108, 70, c)
    dome(d, 100, 268, 40, 24, f)


def istanbul(d, c, f, l, r):
    water(d, (40, 70, 116), l, r, 286)
    box(d, 40, 286, 160, 40, c)
    dome(d, 76, 246, 88, 66, c)
    for x in (48, 140):
        dome(d, x, 248, 52, 32, c)
    for x in (24, 44, 196, 216):
        box(d, x, 286, 5, 128, c)
        tri(d, x - 2, 158, 9, 22, c)
    windows(d, 40, 286, 160, 40, l, r, 0.7)


def golden_gate(d, c, f, l, r):
    hills(d, f, 260, 40, r)
    water(d, (30, 76, 124), l, r, 268)
    red = (190, 70, 50)
    for x in (58, 176):
        box(d, x, G, 6, 170, red)
        box(d, x + 14, G, 6, 170, red)
        for y in (150, 182, 214):
            box(d, x, y, 20, 5, red)
    box(d, 0, 262, W, 6, red)
    for a, b, sag in ((-58, 68, 90), (68, 186, 100), (186, 306, 90)):
        pts = [(a + (b - a) * t / 20, 144 + sag * 4 * (t / 20) * (1 - t / 20)) for t in range(21)]
        d.line(pts, fill=red, width=2)
        for x, y in pts[2::3]:
            d.line((x, y, x, 260), fill=red)


def stonehenge(d, c, f, l, r):
    d.ellipse((34, 60, 70, 96), fill=(240, 240, 220))
    hills(d, f, 280, 26, r)
    for x, h in ((24, 70), (56, 76), (100, 90), (132, 90), (176, 72), (208, 56)):
        box(d, x, G - 4, 16, h, c)
    for x, y, w in ((20, 236, 56), (96, 216, 56)):
        box(d, x, y, w, 13, c)


def castle(d, c, f, l, r):
    hills(d, f, 270, 50, r)
    hills(d, c, 298, 20, r)
    stone = mix(c, f, 0.4)
    box(d, 74, 292, 96, 66, stone)
    for x, h in ((60, 110), (108, 150), (162, 98)):
        box(d, x, 292, 24, h, stone)
        tri(d, x - 4, 292 - h, 32, 34, (170, 60, 80))
        windows(d, x, 292, 24, h, l, r, 0.6)
    dome(d, 112, 280, 18, 20, c)


def volcano(d, c, f, l, r):
    d.polygon([(-10, G), (96, 160), (146, 160), (250, G)], fill=c)
    for _ in range(46):
        x, y, s = r.randint(84, 160), r.randint(70, 156), r.randint(3, 10)
        d.ellipse((x, y, x + s, y + s), fill=(90, 76, 96))
    d.polygon([(96, 160), (146, 160), (138, 172), (130, 164), (124, 220), (116, 166), (104, 176)], fill=(250, 120, 40))
    for x in range(0, W, 22):
        palm(d, x, G, r.randint(20, 40), (16, 46, 36))


SCENES = [
    ("Paris", paris, "night"), ("Pisa", pisa, "day"), ("Giza", giza, "sand"), ("Venice", venice, "dusk"),
    ("London", london, "dawn"), ("New York", newyork, "night"), ("Rio", rio, "sunset"),
    ("Tokyo", tokyo, "dawn"), ("Rome", rome, "sunset"), ("Sydney", sydney, "day"),
    ("Moscow", moscow, "polar"), ("Agra", agra, "dusk"), ("Great Wall", great_wall, "jungle"),
    ("Athens", athens, "day"), ("Chichen Itza", mexico, "jungle"), ("Holland", windmills, "day"),
    ("Easter Island", moai, "dusk"), ("Savanna", savanna, "sunset"), ("The Alps", alps, "day"),
    ("Monument Valley", canyon, "sand"), ("North Pole", arctic, "polar"), ("Lagoon", island, "sunset"),
    ("Dubai", dubai, "dusk"), ("Barcelona", barcelona, "sand"), ("Istanbul", istanbul, "night"),
    ("San Francisco", golden_gate, "dawn"), ("Stonehenge", stonehenge, "night"),
    ("Bavaria", castle, "dusk"), ("Volcano", volcano, "night"), ("Home at Last", paris, "sunset"),
]


def paint(n, name, scene, sky):
    r = random.Random(n)
    top, low = SKIES[sky]
    img = Image.new("RGB", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(0, H, 8):
        d.rectangle((0, y, W, y + 7), fill=mix(top, low, y / H))
    if sky in ("night", "polar", "dusk"):
        for _ in range(40):
            d.point((r.randrange(W), r.randrange(28, 180)), fill=(210, 214, 250))
    else:
        for _ in range(4):
            x, y = r.randrange(W), r.randrange(34, 110)
            cloud = mix(mix(top, low, y / H), (255, 255, 255), 0.35)
            for dx, dy, s in ((0, 0, 12), (9, -5, 15), (20, 0, 11)):
                d.ellipse((x + dx, y + dy, x + dx + s + 6, y + dy + s), fill=cloud)
    main = mix(low, (8, 6, 22), 0.72)
    far = mix(low, (20, 16, 50), 0.45)
    scene(d, main, far, (250, 208, 110), r)
    d.rectangle((0, G, W, H), fill=mix(main, (140, 120, 160), 0.35))
    # a little darker, so that bombs, enemies and the hero stand out
    Image.blend(img, Image.new("RGB", img.size, (6, 4, 20)), 0.18).save(OUT / f"{n:02d}.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for n, (name, scene, sky) in enumerate(SCENES, 1):
        paint(n, name, scene, sky)
    sheet = Image.new("RGB", (W * 10 + 18, H * 3 + 4), "white")
    for i in range(len(SCENES)):
        sheet.paste(Image.open(OUT / f"{i + 1:02d}.png"), (i % 10 * (W + 2), i // 10 * (H + 2)))
    sheet.save(OUT.parent.parent / "preview" / "backgrounds.png")
    (OUT.parent.parent / "places.gd").write_text(
        "extends Object\n## Written by tools/make_backgrounds.py: one place per background.\n\n"
        "const NAMES: Array = [\n" + "".join(f'\t"{s[0]}",\n' for s in SCENES) + "]\n",
        encoding="utf-8", newline="\n")


if __name__ == "__main__":
    main()
