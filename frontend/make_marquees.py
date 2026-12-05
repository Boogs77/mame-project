#!/usr/bin/env python3
"""Draw one marquee per game from its own sprites. Requires Pillow.

Writes artwork/marquee/<romname>.png (1280x360), the name front-ends look for.
"""
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).resolve().parent
GAMES = HERE.parent / "games"
OUT = HERE / "artwork" / "marquee"
W, H, K = 320, 90, 4  # drawn small, then enlarged for a pixel art look


def font(size):
    for name in ("impact.ttf", "arialbd.ttf", "DejaVuSans-Bold.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except OSError:
            pass
    return ImageFont.load_default()


def sprite(game, sheet, w, h, col=0, row=0, scale=1, flip=False):
    img = Image.open(GAMES / game / "res" / sheet)
    frame = img.crop((col * w, row * h, (col + 1) * w, (row + 1) * h))
    rgba = frame.convert("RGB").convert("RGBA")
    mask = Image.new("L", frame.size)
    mask.putdata([0 if v == 0 else 255 for v in frame.getdata()])
    rgba.putalpha(mask)
    if flip:
        rgba = rgba.transpose(Image.FLIP_LEFT_RIGHT)
    return rgba.resize((w * scale, h * scale), Image.NEAREST)


def gradient(top, bottom):
    img = Image.new("RGBA", (W, H))
    d = ImageDraw.Draw(img)
    for y in range(H):
        t = y / (H - 1)
        d.line((0, y, W, y), fill=tuple(int(a + (b - a) * t) for a, b in zip(top, bottom)) + (255,))
    return img


def title(img, text, fill, edge, y=45, margin=100):
    d = ImageDraw.Draw(img)
    d.fontmode = "1"  # hard pixel edges
    size = 40
    while d.textlength(text, font=font(size)) > W - margin:
        size -= 1
    f = font(size)
    d.text((W // 2 + 2, y + 3), text, font=f, anchor="mm", fill=(0, 0, 0))
    d.text((W // 2, y), text, font=f, anchor="mm", fill=fill, stroke_width=2, stroke_fill=edge)


def tin_sparrows():
    img = gradient((20, 60, 20), (90, 150, 40))
    rng = random.Random(1)
    d = ImageDraw.Draw(img)
    for _ in range(140):
        x, y = rng.randrange(W), rng.randrange(60, H)
        d.line((x, y, x + 1, y - 2), fill=(150, 200, 70))
    boom = sprite("tin-sparrows", "boom.png", 32, 32, col=1)
    img.alpha_composite(boom, (268, 6))
    for i, x in enumerate((4, 22)):
        img.alpha_composite(sprite("tin-sparrows", "squad.png", 16, 16, col=i, row=2, scale=2), (x, 52))
    img.alpha_composite(sprite("tin-sparrows", "foe.png", 16, 16, row=2, scale=2, flip=True), (284, 52))
    title(img, "TIN SPARROWS", (240, 240, 255), (30, 60, 90), 34)
    return img


def dune_spikers():
    img = gradient((50, 120, 220), (160, 210, 255))
    d = ImageDraw.Draw(img)
    d.ellipse((262, 6, 290, 34), fill=(255, 225, 90))
    d.rectangle((0, 58, W, 68), fill=(40, 100, 170))
    d.rectangle((0, 68, W, H), fill=(240, 206, 144))
    img.alpha_composite(sprite("dune-spikers", "home.png", 32, 48, col=1, row=2), (8, 24))
    img.alpha_composite(sprite("dune-spikers", "away.png", 32, 48, col=0, row=5, flip=True), (280, 36))
    img.alpha_composite(sprite("dune-spikers", "ball.png", 16, 16), (44, 16))
    title(img, "DUNE SPIKERS", (255, 215, 40), (160, 50, 30), 40)
    return img


def noggin_volley():
    img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
    d = ImageDraw.Draw(img)
    d.rectangle((2, 2, W - 3, H - 3), outline=(255, 255, 255))
    d.rectangle((159, 66, 161, H - 4), fill=(85, 255, 255))
    img.alpha_composite(sprite("noggin-volley", "left.png", 32, 32, row=4, scale=2), (8, 22))
    img.alpha_composite(sprite("noggin-volley", "right.png", 32, 32, row=0, scale=2, flip=True), (248, 22))
    img.alpha_composite(sprite("noggin-volley", "ball.png", 24, 24), (148, 43))
    title(img, "NOGGIN VOLLEY", (85, 255, 255), (255, 85, 255), 26, margin=160)
    return img


def rooftop_rivals():
    img = gradient((0, 0, 30), (20, 20, 90))
    rng = random.Random(4)
    d = ImageDraw.Draw(img)
    for _ in range(60):
        d.point((rng.randrange(W), rng.randrange(50)), fill=(170, 170, 230))
    colours = ((128, 32, 32), (32, 96, 128), (96, 96, 96))
    x = 0
    while x < W:
        w, top = rng.choice((24, 32, 40)), rng.randrange(62, 80)
        if x < 44 or x + w > W - 44:
            top = 62
        d.rectangle((x + 1, top, x + w - 2, H), fill=rng.choice(colours))
        for wx in range(x + 4, x + w - 6, 8):
            for wy in range(top + 5, H, 10):
                d.rectangle((wx, wy, wx + 3, wy + 4), fill=(240, 224, 96) if rng.random() < 0.75 else (32, 32, 32))
        x += w
    img.alpha_composite(sprite("rooftop-rivals", "cat1.png", 24, 24, row=1, scale=2), (4, 15))
    img.alpha_composite(sprite("rooftop-rivals", "cat2.png", 24, 24, row=0, scale=2, flip=True), (268, 15))
    img.alpha_composite(sprite("rooftop-rivals", "pot.png", 16, 16, col=1), (58, 8))
    title(img, "ROOFTOP RIVALS", (250, 160, 50), (60, 20, 10), 38)
    return img


def midnight_moggy():
    img = gradient((16, 24, 64), (110, 48, 40))
    d = ImageDraw.Draw(img)
    d.ellipse((150, 4, 168, 22), fill=(248, 240, 176))
    for y in (64, 78):
        d.line((0, y, W, y), fill=(208, 208, 208))
    img.alpha_composite(sprite("midnight-moggy", "cat.png", 32, 24, col=0, row=2, scale=2), (4, 30))
    img.alpha_composite(sprite("midnight-moggy", "window.png", 32, 32), (278, 8))
    img.alpha_composite(sprite("midnight-moggy", "laundry.png", 16, 24, col=0), (270, 62))
    img.alpha_composite(sprite("midnight-moggy", "laundry.png", 16, 24, col=1), (296, 62))
    title(img, "MIDNIGHT MOGGY", (248, 152, 48), (40, 10, 30), 46, margin=130)
    return img


def sigil_spire():
    img = gradient((16, 12, 48), (40, 24, 96))
    room = Image.open(GAMES / "sigil-spire" / "res" / "room09.png").convert("RGB")
    mask = Image.new("L", room.size)
    mask.putdata([0 if v in (1, 8) else 255 for v in Image.open(GAMES / "sigil-spire" / "res" / "room09.png").getdata()])
    scene = room.convert("RGBA")
    scene.putalpha(mask)
    part = scene.crop((32, 40, 288, 224)).resize((125, 90), Image.NEAREST)
    img.alpha_composite(part, (0, 0))
    img.alpha_composite(part.transpose(Image.FLIP_LEFT_RIGHT), (W - 125, 0))
    img.alpha_composite(sprite("sigil-spire", "hero.png", 24, 32), (149, 56))
    title(img, "SIGIL SPIRE", (248, 208, 48), (80, 20, 90), 32, margin=130)
    return img


def scarlet_scarf():
    res = GAMES / "scarlet-scarf" / "res"
    img = Image.new("RGBA", (W, H))
    img.alpha_composite(Image.open(res / "screen0.png").convert("RGBA").crop((0, 30, W, 30 + H)))
    ImageDraw.Draw(img).rectangle((0, 80, W, H), fill=(182, 182, 219))
    sheet = Image.open(res / "hero.png")
    raw = sheet.crop((64, 64, 128, 128))  # a running frame
    alpha = Image.new("L", raw.size)
    alpha.putdata([0 if v == 0 else 255 for v in raw.getdata()])
    rgba = raw.convert("RGB").convert("RGBA")
    rgba.putalpha(alpha)
    img.alpha_composite(rgba, (8, 19))
    img.alpha_composite(rgba.transpose(Image.FLIP_LEFT_RIGHT), (248, 19))
    title(img, "SCARLET SCARF", (240, 60, 70), (60, 8, 20), 36, margin=130)
    return img


def sunday_sevens():
    img = gradient((20, 90, 20), (50, 160, 50))
    d = ImageDraw.Draw(img)
    for x in range(0, W, 40):
        d.rectangle((x, 62, x + 19, H), fill=(36, 109, 36))
    d.line((0, 62, W, 62), fill=(255, 255, 255))
    sheet = Image.open(GAMES / "sunday-sevens" / "res" / "players.png")
    for x, row, colour, flip in ((14, 2, (218, 36, 36), False), (266, 2, (36, 90, 218), True)):
        raw = sheet.crop((0, row * 16, 16, row * 16 + 16))
        alpha = Image.new("L", raw.size)
        alpha.putdata([0 if v == 0 else 255 for v in raw.getdata()])
        palette = raw.getpalette()
        palette[12:15] = colour
        raw.putpalette(palette)
        figure = raw.convert("RGB").convert("RGBA")
        figure.putalpha(alpha)
        if flip:
            figure = figure.transpose(Image.FLIP_LEFT_RIGHT)
        img.alpha_composite(figure.resize((40, 40), Image.NEAREST), (x, 40))
    d.ellipse((154, 68, 166, 80), fill=(255, 255, 255), outline=(0, 0, 0))
    title(img, "SUNDAY SEVENS", (255, 218, 36), (20, 40, 20), 32, margin=120)
    return img


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for rom, draw in (("tinsparrows", tin_sparrows), ("dunespikers", dune_spikers),
                      ("nogginvolley", noggin_volley), ("rooftoprivals", rooftop_rivals),
                      ("midnightmoggy", midnight_moggy),
                      ("sigilspire", sigil_spire),
                      ("scarletscarf", scarlet_scarf),
                      ("sundaysevens", sunday_sevens)):
        draw().convert("RGB").resize((W * K, H * K), Image.NEAREST).save(OUT / f"{rom}.png")
    print("marquees written")


if __name__ == "__main__":
    main()
