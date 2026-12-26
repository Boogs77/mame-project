"""Build the hero sprite sheet (art/hero.png). Frames are 24x24, facing right."""
from pathlib import Path
from PIL import Image

PAL = {
    "k": (20, 16, 40), "s": (246, 190, 148), "h": (120, 52, 30), "H": (170, 82, 40),
    "g": (255, 214, 64), "c": (120, 230, 255), "t": (30, 170, 170), "T": (18, 112, 128),
    "y": (255, 190, 40), "r": (224, 44, 68), "R": (150, 24, 60), "w": (255, 255, 255),
}

HEAD = [  # 11 wide: auburn hair, goggles pushed up
    "...hhhhh...",
    "..hHHHHHh..",
    ".hHgggggggg",
    ".hHgccgccg.",
    "hhHssssss..",
    "hhhsskssk..",
    "hhhssssss..",
    ".hh.ssss...",
]
TORSO = [
    "..rrrr..",
    ".tttttt.",
    "tttttttT",
    "stTggtTs",
    "s.TTTT.s",
    "..yyyy..",
]
LEGS = {
    "stand": ["..tttt..", "..tT.tT.", "..tT.tT.", "..tT.tT.", "..yy.yy.", "..yyyyyy"],
    "run1": ["..tttt..", ".tT..tT.", "tT....tT", "tT.....tT", "yy.....yy", "y......yyy"],
    "run2": ["..tttt..", "..ttTt..", ".tT.tT..", "yy...tT.", "y....yy.", ".....yyy"],
    "run3": ["..tttt..", "...tTt..", "...tTt..", "..tTtT..", "..yyyy..", "...yyyy."],
    "rise": ["..tttt..", "..tTtT..", "..tTtT..", "..tT.tT.", "..yy..yy", "..y....y"],
    "fall": ["..tttt..", ".tT..tT.", ".tT...tT", "..tT..tT", "..yy..yy", "..yyy.yyy"],
    "glide": ["..tttt..", "..tTtT..", ".tTtT...", "tTtT....", "yyyy....", "yy......"],
}
CAPES = {  # list of (x, y, run) rows drawn behind the body
    "rest": [(7, 9, "rr"), (6, 10, "rrr"), (6, 11, "rrR"), (5, 12, "rrrR"),
             (5, 13, "rrR"), (4, 14, "rrRR"), (4, 15, "rRR"), (4, 16, "R")],
    "run_a": [(5, 9, "rrrr"), (3, 10, "rrrrrr"), (1, 11, "rrrrrRR"), (0, 12, "rrRRRR"),
              (1, 13, "RR")],
    "run_b": [(5, 9, "rrrr"), (2, 10, "rrrrrrr"), (0, 11, "rrrrRRRR"), (2, 12, "RRRRR"),
              (0, 10, "r")],
    "rise": [(7, 9, "rr"), (6, 10, "rrr"), (6, 11, "rrr"), (6, 12, "rrR"), (6, 13, "rrR"),
             (6, 14, "rrR"), (6, 15, "rrR"), (7, 16, "rR"), (7, 17, "rR"), (7, 18, "R")],
    "fall": [(1, 2, "r"), (1, 3, "rr"), (2, 4, "rr"), (2, 5, "rrr"), (3, 6, "rrr"),
             (3, 7, "rrrr"), (4, 8, "rrrR"), (5, 9, "rrrr"), (6, 10, "rrR")],
    "glide_a": [(0, 6, "rr"), (0, 7, "rrrr"), (0, 8, "Rrrrrr"), (1, 9, "Rrrrrrrr"),
                (2, 10, "RRrrrr"), (16, 6, "rr"), (15, 7, "rrrr"), (14, 8, "rrrrrR"),
                (12, 9, "rrrrrR"), (14, 10, "RR")],
    "glide_b": [(0, 8, "rr"), (0, 9, "rrrrrrrr"), (1, 10, "Rrrrrrr"), (3, 11, "RRRR"),
                (16, 8, "rr"), (12, 9, "rrrrrr"), (14, 10, "rrrR")],
}
FRAMES = [  # name, legs, cape, vertical bob
    ("idle1", "stand", "rest", 0), ("idle2", "stand", "rest", 1),
    ("run1", "run1", "run_a", 0), ("run2", "run2", "run_b", -1),
    ("run3", "run3", "run_a", 0), ("run4", "run2", "run_b", -1),
    ("rise", "rise", "rise", 0), ("fall", "fall", "fall", 0),
    ("glide1", "glide", "glide_a", 0), ("glide2", "glide", "glide_b", 0),
]
SIZE = 24


def put(img, x, y, rows):
    for dy, row in enumerate(rows):
        for dx, ch in enumerate(row):
            if ch != "." and 0 <= x + dx < SIZE and 0 <= y + dy < SIZE:
                img.putpixel((x + dx, y + dy), PAL[ch] + (255,))


def outline(img):
    out = img.copy()
    for y in range(SIZE):
        for x in range(SIZE):
            if img.getpixel((x, y))[3]:
                continue
            near = ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))
            if any(0 <= a < SIZE and 0 <= b < SIZE and img.getpixel((a, b))[3] for a, b in near):
                out.putpixel((x, y), PAL["k"] + (255,))
    return out


def frame(legs, cape, bob):
    img = Image.new("RGBA", (SIZE, SIZE))
    for x, y, run in CAPES[cape]:
        put(img, x, y + bob, [run])
    put(img, 8, 17, LEGS[legs])
    put(img, 8, 11 + bob, TORSO)
    put(img, 7, 3 + bob, HEAD)
    return outline(img)


def main():
    art = Path(__file__).resolve().parent.parent / "art"
    sheet = Image.new("RGBA", (SIZE * len(FRAMES), SIZE))
    for i, (_, legs, cape, bob) in enumerate(FRAMES):
        sheet.paste(frame(legs, cape, bob), (i * SIZE, 0))
    sheet.save(art / "hero.png")
    sheet.resize((sheet.width * 8, sheet.height * 8), Image.NEAREST).save(
        art.parent / "preview" / "hero_frames.png")


if __name__ == "__main__":
    main()
