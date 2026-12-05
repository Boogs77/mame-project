#!/usr/bin/env python3
"""Check that the level can be finished with the moves the hero has.

Moves between standing places (column, row): walk, leap up to three columns across a gap,
run, leap and catch the far ledge four columns away,
climb up to a ledge one floor higher, lower down over an edge, and step off an edge to
the floor one level below. The exit must be reachable without ever getting hurt, so falls
of two floors (which cost health) are not counted as a way through.
"""
import sys
from collections import deque

import make_assets as a

ROWS = ["".join(s[r] for s in a.SCREENS) for r in range(3)]
W = len(ROWS[0])


def floor(c, r):
    return 0 <= c < W and 0 <= r < 3 and ROWS[r][c] != " "


def moves(c, r):
    for d in (-1, 1):
        if floor(c + d, r):
            yield c + d, r
        for k in (2, 3):
            if floor(c + d * k, r) and not floor(c + d, r) or (k == 3 and floor(c + d * k, r) and not floor(c + d * 2, r)):
                yield c + d * k, r
        if floor(c + d * 4, r) and not any(floor(c + d * k, r) for k in (1, 2, 3)):
            yield c + d * 4, r  # catch the ledge and climb onto it
        if r > 0 and floor(c + d, r - 1) and not floor(c, r - 1):
            yield c + d, r - 1  # climb up onto the ledge
        if not floor(c + d, r):
            if floor(c + d, r + 1):
                yield c + d, r + 1  # step off the edge, one floor down
            if floor(c + d, r + 1) is False and r < 2 and floor(c, r + 1):
                pass
    # lowering yourself over an edge: hang from c, drop to the floor below the gap
    for d in (-1, 1):
        if not floor(c + d, r) and r < 2 and floor(c + d, r + 1):
            yield c + d, r + 1


def possible(a_cell, b_cell):
    """Under a low slab the only way is to crawl to the next column."""
    (c, r), (d, s) = a_cell, b_cell
    if "_" in (ROWS[r][c], ROWS[s][d]):
        return r == s and abs(c - d) == 1
    return True


def solve():
    start = (1, 2)
    exits = [(i, 2) for i, ch in enumerate(ROWS[2]) if ch == "E"] + \
            [(i, r) for r in (0, 1) for i, ch in enumerate(ROWS[r]) if ch == "E"]
    seen = {start}
    queue = deque([start])
    while queue:
        cell = queue.popleft()
        for nxt in moves(*cell):
            if nxt not in seen and floor(*nxt) and possible(cell, nxt):
                seen.add(nxt)
                queue.append(nxt)
    return exits, seen


if __name__ == "__main__":
    exits, seen = solve()
    if not exits or not all(e in seen for e in exits):
        sys.exit("the exit cannot be reached")
    print(f"level of {len(a.SCREENS)} screens: the exit can be reached")
