#!/usr/bin/env python3
"""Generate five worlds of ten connected rooms and check every room can be crossed.

Deterministic: the same worlds every run. Writes ../src/rooms.c and rooms.h.
"""
import random
from collections import deque
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"

N = 8
WORLDS, PER_WORLD = 5, 10

# ground codes, shared with main.c
VOID, FLOOR, SPIKE, PAD, PILLAR1, PILLAR2, PILLAR3, WALL1, WALL2 = range(9)
# object codes
NONE, SIGIL, CRATE, PLATE, SLIME_X, SLIME_Y, GHOST, FREEZE, FEATHER, PORTAL = range(10)

HEIGHT = {FLOOR: 0, PAD: 0, PILLAR1: 1, PILLAR2: 2, PILLAR3: 3, WALL1: 1, WALL2: 2}

# sides: +x, +y, -x, -y (same order as main.c); the exit cell on each side
SIDES = ((1, 0), (0, 1), (-1, 0), (0, -1))
EXIT_CELL = ((7, 3), (3, 7), (0, 3), (3, 0))


def inside(x, y):
    return 0 <= x < N and 0 <= y < N


def standable(ground, x, y):
    return ground[y][x] in HEIGHT


def moves(ground, cell, blocked=()):
    """Neighbouring cells reachable with one walk or one jump: (cell, kind)."""
    x, y = cell
    here = HEIGHT[ground[y][x]]
    for dx, dy in SIDES:
        nx, ny = x + dx, y + dy
        if not inside(nx, ny):
            continue
        near_ok = standable(ground, nx, ny) and (nx, ny) not in blocked
        if near_ok:
            rise = HEIGHT[ground[ny][nx]] - here
            if rise <= 1:
                yield (nx, ny), (1 if rise == 1 else 0)
        # jump across one gap (void, spikes or lower ground)
        fx, fy = x + 2 * dx, y + 2 * dy
        gap = not standable(ground, nx, ny) or HEIGHT[ground[ny][nx]] < here
        if gap and (nx, ny) not in blocked and inside(fx, fy) and standable(ground, fx, fy) \
                and (fx, fy) not in blocked and HEIGHT[ground[fy][fx]] <= here:
            yield (fx, fy), 2


def search(ground, start, blocked=()):
    previous = {start: None}
    queue = deque([start])
    while queue:
        cell = queue.popleft()
        for nxt, kind in moves(ground, cell, blocked):
            if nxt not in previous:
                previous[nxt] = (cell, kind)
                queue.append(nxt)
    return previous


def layout(rng):
    """A tree of ten rooms on a 4x4 map. Returns neighbours and distances from room 0."""
    spots = [(rng.randrange(4), rng.randrange(4))]
    links = [[255] * 4]
    while len(spots) < PER_WORLD:
        # prefer growing from recent rooms, which makes longer journeys
        base = rng.randrange(max(0, len(spots) - 4), len(spots))
        side = rng.randrange(4)
        x, y = spots[base][0] + SIDES[side][0], spots[base][1] + SIDES[side][1]
        if not (0 <= x < 4 and 0 <= y < 4) or (x, y) in spots:
            continue
        links[base][side] = len(spots)
        back = [255] * 4
        back[(side + 2) % 4] = base
        spots.append((x, y))
        links.append(back)
    distance = {0: 0}
    queue = deque([0])
    while queue:
        room = queue.popleft()
        for other in links[room]:
            if other != 255 and other not in distance:
                distance[other] = distance[room] + 1
                queue.append(other)
    return links, distance


def make_room(rng, world, room, sides, want_sigil, portal, start_room):
    ground = [[VOID] * N for _ in range(N)]
    objects = [[NONE] * N for _ in range(N)]
    anchors = [EXIT_CELL[s] for s in sides]
    hub = (rng.randrange(2, 6), rng.randrange(2, 6))

    def floor(x, y):
        if inside(x, y):
            ground[y][x] = FLOOR

    # walkways from every exit to the hub, then a few islands of floor
    for ax, ay in anchors:
        x, y = ax, ay
        floor(x, y)
        while (x, y) != hub:
            if x != hub[0] and (y == hub[1] or rng.random() < 0.5):
                x += 1 if hub[0] > x else -1
            else:
                y += 1 if hub[1] > y else -1
            floor(x, y)
    for _ in range(max(3, 6 - world)):
        cx, cy = rng.randrange(N), rng.randrange(N)
        w, h = rng.randrange(2, 4), rng.randrange(2, 4)
        for y in range(cy, cy + h):
            for x in range(cx, cx + w):
                floor(x, y)

    keep = set(anchors)
    for s, (ax, ay) in zip(sides, anchors):
        keep.add((ax - SIDES[s][0], ay - SIDES[s][1]))
        # two tall posts on either side make the way out easy to spot
        for px, py in ((ax + SIDES[s][1], ay + SIDES[s][0]), (ax - SIDES[s][1], ay - SIDES[s][0])):
            if inside(px, py):
                ground[py][px] = PILLAR3
                keep.add((px, py))

    def free(cells=None):
        return [(x, y) for y in range(N) for x in range(N)
                if ground[y][x] == FLOOR and objects[y][x] == NONE and (x, y) not in keep]

    # spike beds with stepping pads
    for _ in range(0 if world == 0 and room < 4 else 1 + world // 2):
        cx, cy = rng.randrange(1, 6), rng.randrange(1, 6)
        for y in range(cy, cy + 3):
            for x in range(cx, cx + 3):
                if inside(x, y) and (x, y) not in keep:
                    ground[y][x] = PAD if (x - cx) % 2 == 0 and (y - cy) % 2 == 0 else SPIKE

    # a staircase of pillars, then a chain of pillar tops to hop along
    def climb(top, hops):
        for _ in range(200):
            options = free()
            if not options:
                return None
            cells = [rng.choice(options)]
            for _step in range(top - 1):
                near = [(cells[-1][0] + dx, cells[-1][1] + dy) for dx, dy in SIDES]
                near = [c for c in near if c in options and c not in cells]
                if not near:
                    break
                cells.append(rng.choice(near))
            if len(cells) != top:
                continue
            chain = []
            x, y = cells[-1]
            dx, dy = rng.choice(SIDES)
            for _hop in range(hops):
                gx, gy, tx, ty = x + dx, y + dy, x + 2 * dx, y + 2 * dy
                if not (inside(tx, ty) and (tx, ty) not in keep and (gx, gy) not in cells
                        and ground[ty][tx] in (FLOOR, VOID, SPIKE) and ground[gy][gx] in (FLOOR, VOID, SPIKE, PAD)
                        and objects[ty][tx] == NONE):
                    break
                chain.append((tx, ty))
                x, y = tx, ty
            if len(chain) != hops:
                continue
            for level, (cx, cy) in enumerate(cells):
                ground[cy][cx] = (PILLAR1, PILLAR2, PILLAR3)[level]
            for cx, cy in chain:
                ground[cy][cx] = (PILLAR1, PILLAR2, PILLAR3)[top - 1]
            return chain[-1] if chain else cells[-1]
        return None

    goals = []
    if want_sigil:
        top = 2 if world == 0 and room < 5 else 3
        cell = climb(top, 0 if world == 0 and room < 3 else rng.randrange(1, 2 + min(world, 1)))
        if cell is None:
            return None
        objects[cell[1]][cell[0]] = SIGIL
        goals.append(cell)
    elif world or room > 3:
        climb(2, 1)

    # a few decorative or step pillars and back walls
    for _ in range(rng.randrange(1, 3)):
        cells = free()
        if cells:
            x, y = rng.choice(cells)
            ground[y][x] = rng.choice((PILLAR1, PILLAR2))
    for k in range(N):
        if ground[0][k] == VOID and rng.random() < 0.35:
            ground[0][k] = rng.choice((WALL1, WALL2))
        if ground[k][0] == VOID and rng.random() < 0.35:
            ground[k][0] = rng.choice((WALL1, WALL2))

    if portal:
        cells = [c for c in free() if all(abs(c[0] - a[0]) + abs(c[1] - a[1]) > 2 for a in anchors)]
        if not cells:
            return None
        x, y = rng.choice(cells)
        objects[y][x] = PORTAL
        goals.append((x, y))

    # crate and plate: the room's sigil stays hidden until the crate is in place
    puzzle = None
    if want_sigil and world >= 1 and room % 3 == 0:
        for _ in range(80):
            dx, dy = rng.choice(SIDES)
            options = free()
            if not options:
                break
            px, py = rng.choice(options)
            cells = [(px - dx * i, py - dy * i) for i in range(3)]
            if all(c in options for c in cells):
                objects[py][px] = PLATE
                objects[cells[1][1]][cells[1][0]] = CRATE
                puzzle = (cells[1], (px, py), cells[2])
                break

    # every exit must reach every other exit and every goal
    blocked = (puzzle[0],) if puzzle else ()
    for a in anchors:
        if puzzle and puzzle[2] not in search(ground, a, blocked):
            return None
        reach = search(ground, a, (puzzle[1],) if puzzle else ())
        if not all(c in reach for c in anchors + goals):
            return None

    def far(c):
        return all(abs(c[0] - a[0]) + abs(c[1] - a[1]) > 2 for a in anchors) and \
            (not start_room or abs(c[0] - hub[0]) + abs(c[1] - hub[1]) > 2)

    if not start_room:
        for _ in range(min((world + 1) // 2 + (room % 2), 2)):
            cells = [c for c in free() if far(c)]
            if cells:
                x, y = rng.choice(cells)
                objects[y][x] = rng.choice((SLIME_X, SLIME_Y))
        if world >= 2 and room % 3 == 1:
            cells = [c for c in free() if far(c)]
            if cells:
                x, y = rng.choice(cells)
                objects[y][x] = GHOST
        if room % 4 == 2:
            cells = free()
            if cells:
                x, y = rng.choice(cells)
                objects[y][x] = FEATHER if world >= 2 and room % 8 == 2 else FREEZE

    # where a new world begins
    start = EXIT_CELL[sides[0]]
    return {"ground": ground, "objects": objects, "start": start, "anchors": anchors, "sides": sides}


def build():
    rng = random.Random(2026)
    rooms = []
    for world in range(WORLDS):
        links, distance = layout(rng)
        portal_room = max(distance, key=lambda r: (distance[r], r))
        others = [r for r in range(1, PER_WORLD) if r != portal_room]
        sigil_rooms = set(rng.sample(others, min(4 + world, len(others))))
        for room in range(PER_WORLD):
            sides = [s for s in range(4) if links[room][s] != 255]
            for _ in range(20000):
                made = make_room(rng, world, room, sides, room in sigil_rooms, room == portal_room, room == 0)
                if made:
                    break
            else:
                raise SystemExit(f"no valid room for world {world + 1} room {room + 1}")
            made["links"] = [links[room][s] for s in range(4)]
            made["sigil"] = room in sigil_rooms
            rooms.append(made)
    return rooms


def flat(grid):
    return ",".join(str(v) for row in grid for v in row)


def main():
    rooms = build()
    SRC.mkdir(exist_ok=True)
    (SRC / "rooms.h").write_text(
        "// Generated by tools/make_rooms.py - do not edit by hand.\n"
        "#ifndef ROOMS_H\n#define ROOMS_H\n#include <genesis.h>\n\n"
        f"#define GRID {N}\n#define WORLDS {WORLDS}\n#define PER_WORLD {PER_WORLD}\n"
        "#define ROOM_COUNT (WORLDS * PER_WORLD)\n#define NO_ROOM 255\n\n"
        "typedef struct\n{\n    u8 ground[GRID * GRID];\n    u8 objects[GRID * GRID];\n"
        "    u8 links[4]; // neighbouring room of the same world, by side\n    u8 startX, startY;\n} Room;\n\n"
        "extern const Room rooms[ROOM_COUNT];\nextern const u16 worldSigils[WORLDS];\n#endif\n", newline="\n")
    lines = ["// Generated by tools/make_rooms.py - do not edit by hand.", '#include "rooms.h"', "",
             "const Room rooms[ROOM_COUNT] = {"]
    for i, r in enumerate(rooms):
        lines += [f"    {{ // world {i // PER_WORLD + 1}, room {i % PER_WORLD + 1}",
                  f"        {{ {flat(r['ground'])} }},", f"        {{ {flat(r['objects'])} }},",
                  f"        {{ {', '.join(map(str, r['links']))} }}, {r['start'][0]}, {r['start'][1]} }},"]
    lines.append("};")
    masks = []
    for w in range(WORLDS):
        masks.append(sum(1 << k for k in range(PER_WORLD) if rooms[w * PER_WORLD + k]["sigil"]))
    lines += ["", "// bit per room of the world that holds a sigil",
              "const u16 worldSigils[WORLDS] = { " + ", ".join(map(str, masks)) + " };"]
    (SRC / "rooms.c").write_text("\n".join(lines) + "\n", newline="\n")
    print(f"{len(rooms)} connected rooms written, all checked")
    return rooms


if __name__ == "__main__":
    main()
