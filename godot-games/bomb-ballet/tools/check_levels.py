"""Check the stage layouts in levels.gd: 24 bombs each, all of them reachable.

The hero's body (10x20, grown by 5 px) is flooded over a 2 px grid around the
platforms; a jump plus glide can follow any such path only roughly, so this
finds walled-in bombs, not hard ones.
"""
import json
import re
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
        good = len(bombs) == 24 and not lost and not inside
        ok &= good
        print(f"stage {n}: {len(bombs)} bombs, unreachable {lost}, on a platform {inside}")
    raise SystemExit(0 if ok else 1)


if __name__ == "__main__":
    main()
