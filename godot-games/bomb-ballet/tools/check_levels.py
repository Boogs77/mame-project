"""Check the stage layouts in levels.gd: 24 bombs each, all of them reachable.

The hero's body (10x20, grown by 5 px) is flooded over a 2 px grid around the
platforms; a jump plus glide can follow any such path only roughly, so this
finds walled-in bombs, not hard ones.
"""
import json
import re
import sys
from pathlib import Path

W, TOP, FLOOR = 240, 26, 312


def free(x, y, platforms):  # x, y = feet of the hero
    if not (5 <= x <= W - 5 and TOP + 20 <= y <= FLOOR):
        return False
    return not any(x - 5 < px + w and x + 5 > px and y - 20 < py + 6 and y > py
                   for px, py, w in platforms)


def main():
    src = (Path(__file__).resolve().parent.parent / "levels.gd").read_text(encoding="utf-8")
    body = src[src.index("= [", src.index("const STAGES")) + 2:]
    body = re.sub(r",(\s*[\]}])", r"\1", body)
    stages = json.loads(body)
    ok = True
    for n, stage in enumerate(stages, 1):
        seen, todo = {(120, FLOOR)}, [(120, FLOOR)]
        while todo:
            x, y = todo.pop()
            for p in ((x + 2, y), (x - 2, y), (x, y + 2), (x, y - 2)):
                if p not in seen and free(*p, stage["platforms"]):
                    seen.add(p)
                    todo.append(p)
        bombs = [(r[0] + r[2] * i, r[1] + r[3] * i) for r in stage["rows"] for i in range(r[4])]
        lost = [b for b in bombs
                if not any(abs(x - b[0]) < 10 and y - 25 <= b[1] < y + 5 for x, y in seen)]
        inside = [b for b in bombs for px, py, w in stage["platforms"]
                  if px - 5 < b[0] < px + w + 5 and py - 5 < b[1] < py + 11]
        close = [(a, b) for i, a in enumerate(bombs) for b in bombs[i + 1:]
                 if abs(a[0] - b[0]) < 12 and abs(a[1] - b[1]) < 12]
        edge = [b for b in bombs if not (8 <= b[0] <= W - 8 and TOP + 8 <= b[1] <= FLOOR - 8)]
        good = len(bombs) == 24 and not lost and not inside and not close and not edge
        ok &= good
        if not good:
            print(f"stage {n}: {len(bombs)} bombs, unreachable {lost}, on a platform {inside}, "
                  f"overlapping {close}, off screen {edge}")
    if "--sheet" in sys.argv:
        draw_sheet(stages)
    print(f"{len(stages)} stages, {'all good' if ok else 'PROBLEMS'}")
    raise SystemExit(0 if ok else 1)


def draw_sheet(stages):
    """preview/stages.png: every stage on its background."""
    from PIL import Image, ImageDraw
    root = Path(__file__).resolve().parent.parent
    things = Image.open(root / "art" / "things.png")
    bomb = things.crop((96, 0, 112, 16))
    sheet = Image.new("RGB", (W * 10 + 18, 320 * 3 + 4), "white")
    for i, stage in enumerate(stages):
        img = Image.open(root / "art" / "bg" / f"{i % 30 + 1:02d}.png").convert("RGB")
        d = ImageDraw.Draw(img)
        for x, y, w in stage["platforms"]:
            d.rectangle((x, y, x + w - 1, y + 5), fill=(140, 153, 191))
            d.rectangle((x, y, x + w - 1, y + 1), fill=(230, 242, 255))
        for r in stage["rows"]:
            for k in range(r[4]):
                img.paste(bomb, (r[0] + r[2] * k - 8, r[1] + r[3] * k - 8), bomb)
        d.rectangle((0, 0, 40, 14), fill=(0, 0, 0))
        d.text((4, 2), str(i + 1), fill=(255, 255, 255))
        sheet.paste(img, (i % 10 * (W + 2), i // 10 * 322))
    sheet.save(root / "preview" / "stages.png")


if __name__ == "__main__":
    main()
