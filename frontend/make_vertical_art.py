#!/usr/bin/env python3
"""Marquees of the vertical versions: the marquee of the horizontal game with a VERTICAL tag,
or a plain title for the Godot games. Writes artwork/marquee/<name>.png (1280x360). Requires Pillow.
The snaps (artwork/snap/*v.png) are screenshots of the upright games and are kept as they are.
"""
from pathlib import Path

from PIL import Image, ImageDraw

import make_marquees as mm

HERE = Path(__file__).resolve().parent
OUT = HERE / "artwork" / "marquee"


def tag(img):
    d = ImageDraw.Draw(img)
    d.rectangle((1150, 255, 1262, 340), fill=(16, 16, 24), outline=(255, 208, 40), width=4)
    f = mm.font(40)
    d.text((1206, 285), "V", font=f, anchor="mm", fill=(255, 208, 40))
    d.text((1206, 323), "VERT.", font=mm.font(22), anchor="mm", fill=(232, 232, 240))
    return img


def plain(text, top, bottom, fill):
    img = mm.gradient(top, bottom)
    mm.title(img, text, fill, (20, 20, 40), 45, margin=60)
    return img.convert("RGB").resize((mm.W * mm.K, mm.H * mm.K), Image.NEAREST)


def main():
    for name, source in (("tinsparrowsv", "tinsparrows"), ("sundaysevensv", "sundaysevens")):
        tag(Image.open(OUT / f"{source}.png").convert("RGB")).save(OUT / f"{name}.png")
    tag(plain("SCRAPSTORM V", (20, 10, 44), (12, 24, 56), (255, 208, 40))).save(OUT / "scrapstormv.png")
    tag(plain("SUNDAY ELEVENS V", (20, 70, 24), (40, 120, 40), (255, 218, 36))).save(OUT / "sundayelevensv.png")
    print("vertical marquees written")


if __name__ == "__main__":
    main()
