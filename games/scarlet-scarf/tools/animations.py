"""Every animation of the hero.

Walking, running, starting, stopping, turning, leaping and landing follow motion capture takes
(see ../mocap). Hanging, climbing, falling, kneeling and lying are posed by hand on a body with
fixed limb lengths. A pose is a dict: joint name -> (x, y) in frame pixels, facing right.
"""
import math

import numpy as np

from figure import GROUND, OX, OY, figure
from mocap import JOINTS, Take

# parent -> child, parents first
SEGMENTS = [("pelvis", "chest"), ("chest", "neck"), ("neck", "skull")]
for _s in "rl":
    SEGMENTS += [("chest", _s + "_shoulder"), (_s + "_shoulder", _s + "_elbow"), (_s + "_elbow", _s + "_wrist"),
                 (_s + "_wrist", _s + "_hand"), ("pelvis", _s + "_hip"), (_s + "_hip", _s + "_knee"),
                 (_s + "_knee", _s + "_ankle"), (_s + "_ankle", _s + "_toe")]

PELVIS_UP = GROUND - 24.0  # height of the pelvis of a standing hero

run_take, jump_take, walk_take, stop_take, leap_take, stride_take = (
    Take(n) for n in ("09_01", "16_05", "16_33", "16_57", "75_01", "49_04"))
FORWARD = {run_take: run_take.forward(0, 140), jump_take: jump_take.forward(60, 290),
           walk_take: walk_take.forward(0, 200), stop_take: stop_take.forward(0, 200),
           leap_take: leap_take.forward(60, 180), stride_take: stride_take.forward(0, 250)}


def seen(take, t, air=0.0):
    """The take at time t seen from the side. air 0: feet measured from the floor;
    air 1: hips kept at standing height, because the game itself moves the hero."""
    f, ahead = take.at(t), FORWARD[take]
    origin = f["pelvis"]
    p = {j: np.array([OX + (f[j] - origin) @ ahead, GROUND - (f[j][1] - take.floor)]) for j in JOINTS}
    if air:
        shift = (PELVIS_UP - p["pelvis"][1]) * air
        lowest = max(p[s + k][1] for s in "rl" for k in ("_ankle", "_toe")) + shift
        shift -= max(0.0, lowest - GROUND)
        p = {j: v + (0, shift) for j, v in p.items()}
    return p


def blend(a, b, t):
    """Between two poses, turning the limbs instead of sliding the joints."""
    out = {"pelvis": a["pelvis"] * (1 - t) + b["pelvis"] * t}
    for parent, child in SEGMENTS:
        va, vb = a[child] - a[parent], b[child] - b[parent]
        la, lb = np.linalg.norm(va), np.linalg.norm(vb)
        aa, ab = math.atan2(va[1], va[0]), math.atan2(vb[1], vb[0])
        angle = aa + ((ab - aa + math.pi) % (2 * math.pi) - math.pi) * t
        length = la + (lb - la) * t
        out[child] = out[parent] + length * np.array([math.cos(angle), math.sin(angle)])
    return out


def leaning(p, degrees):
    """The pose with everything above the hips tipped; negative leans back."""
    a = math.radians(degrees)
    turn = np.array([[math.cos(a), -math.sin(a)], [math.sin(a), math.cos(a)]])
    lower = ("_hip", "_knee", "_ankle", "_toe")
    return {j: v if j == "pelvis" or j[1:] in lower else p["pelvis"] + turn @ (v - p["pelvis"]) for j, v in p.items()}


# ---------------------------------------------------------------- posing by hand
STAND = seen(jump_take, 0)


def _length(parent, child):
    return float(np.linalg.norm(STAND[child] - STAND[parent]))


def _direction(degrees):
    """0 is straight up, positive leans forward."""
    a = math.radians(degrees)
    return np.array([math.sin(a), -math.cos(a)])


def _reach(root, target, first, second, bend):
    """Two bones from root towards target; bend picks the side the middle joint goes."""
    to = np.array(target, float) - root
    distance = min(max(np.linalg.norm(to), abs(first - second) + 0.01), first + second - 0.01)
    base = math.atan2(to[1], to[0])
    opening = math.acos((first ** 2 + distance ** 2 - second ** 2) / (2 * first * distance))
    joints = [root + first * np.array([math.cos(base + s * opening), math.sin(base + s * opening)]) for s in (1, -1)]
    middle = max(joints, key=lambda j: (j - root) @ np.array(bend, float))
    end = np.array(target, float) - middle
    return middle, middle + end / max(0.01, np.linalg.norm(end)) * second


def posed(pelvis, lean, wrists, ankles, head=0.0, elbows=(-1, 0.4), knees=(1, -0.2), toes=((1, 0.25), (1, 0.25))):
    """A pose from where hips, hands and feet are. wrists and ankles: (near, far)."""
    p = {"pelvis": np.array(pelvis, float)}
    spine = _direction(lean)
    p["chest"] = p["pelvis"] + spine * 9.8
    p["neck"] = p["chest"] + spine * 2.8
    p["skull"] = p["neck"] + _direction(lean + head) * 5.6
    across = np.array([-spine[1], spine[0]])
    for i, s in enumerate("rl"):
        offset = 0.8 if s == "r" else -0.8
        p[s + "_shoulder"] = p["chest"] + spine * 1.6 + across * offset
        p[s + "_hip"] = p["pelvis"] - spine * 2.0 + across * offset
        elbow, wrist = _reach(p[s + "_shoulder"], wrists[i], 8.6, 6.0, elbows)
        p[s + "_elbow"], p[s + "_wrist"] = elbow, wrist
        p[s + "_hand"] = wrist + (wrist - elbow) / 6.0 * 2.6
        knee, ankle = _reach(p[s + "_hip"], ankles[i], 11.8, 12.2, knees)
        p[s + "_knee"], p[s + "_ankle"] = knee, ankle
        toe = np.array(toes[i], float)
        p[s + "_toe"] = ankle + toe / np.linalg.norm(toe) * 3.6
    return p


REACH = posed((32, 35), 4, ((38, 8), (35, 9)), ((33, 58.5), (29, 58)), elbows=(1, 0), toes=((0.6, 1), (0.6, 1)))
KNEEL = posed((27, 48), 52, ((45, 59), (40, 59.5)), ((37, 60), (17, 59)), head=-25, elbows=(-1, -0.2), knees=(1, -0.6))
FALLING = [posed((32, 36), 6, ((44, 14), (22, 16)), ((39, 54), (26, 58)), elbows=(0, 1), toes=((1, 0.6), (0.6, 1))),
           posed((32, 36), 10, ((42, 10), (19, 22)), ((36, 58), (24, 52)), elbows=(0, 1), toes=((0.6, 1), (1, 0.6)))]
LYING = posed((27, 56.5), 91, ((50, 59.5), (43, 60)), ((5, 59.5), (8, 57.5)), elbows=(0, -1), knees=(0, -1),
              toes=((-1, 0.6), (-1, 0.4)))


# the middle of the standing leap: knees drawn up, then legs reaching for the floor
TUCK = posed((32, 36), 22, ((47, 25), (44, 28)), ((35, 50), (27, 52)), elbows=(0, 1), toes=((1, 0.5), (0.8, 0.8)))
LANDING = posed((30, 36), 4, ((46, 29), (42, 31)), ((43, 55), (37, 57)), elbows=(0, 1), toes=((1, -0.1), (1, 0.2)))


CROUCHED = posed((28, 50), 55, ((44, 57), (40, 58)), ((36, 60), (23, 59)), head=-35, elbows=(-1, 0.3), knees=(1, -0.5))


def crawling(phase):
    """On hands and knees; hands and legs move in opposite pairs."""
    a = phase * 2 * math.pi
    c, up = math.cos(a), math.sin(a)
    hands = ((43 + 4 * c, 59.5 - 3 * max(0.0, -up)), (43 - 4 * c, 59.5 - 3 * max(0.0, up)))
    feet = ((13 - 4 * c, 59.5 - 2 * max(0.0, up)), (13 + 4 * c, 59.5 - 2 * max(0.0, -up)))
    return posed((24, 49), 76, hands, feet, head=-52, elbows=(-1, -0.2), knees=(0.6, 1), toes=((-1, 0.2), (-1, 0.2)))


def hanging(sway):
    # the hands hold the ledge, 60 pixels above the point the hero is placed by
    return posed((35 + sway, 31), 5, ((39, 5), (37, 5)), ((34 + 2 * sway, 54.5), (30 + 2 * sway, 53)),
                 head=8, elbows=(1, 0), toes=((0.5, 1), (0.5, 1)))


# Climbing onto a ledge: (time, hips, lean, hands, feet), measured from the corner of the ledge.
CLIMB = [
    (0.00, (-5, 29), 5, ((-1, 3), (-3, 3)), ((-6, 52.5), (-10, 51))),
    (0.28, (-6, 18), 16, ((0, 1), (-2, 1)), ((-3, 40), (-9, 41))),
    (0.52, (-6, 4), 42, ((4, -1), (1, -1)), ((-6, 12), (-8, 27))),
    (0.72, (0, -10), 55, ((11, -2), (8, -2)), ((6, -2), (-6, 8))),
    (0.88, (6, -15), 32, ((13, -9), (6, -8)), ((12, -1.5), (5, -1.5))),
]


def ledge_at(t):
    """Where the corner of the ledge is in the frame while the game carries the hero up."""
    return np.array([OX + 8 - 18 * t, OY - 60 + 60 * t])


def climbing(t):
    if t >= CLIMB[-1][0]:
        last = climbing(CLIMB[-1][0] - 1e-6)
        return blend(last, STAND, (t - CLIMB[-1][0]) / (1 - CLIMB[-1][0]))
    i = max(i for i, key in enumerate(CLIMB) if key[0] <= t)
    a, b = CLIMB[i], CLIMB[min(i + 1, len(CLIMB) - 1)]
    k = (t - a[0]) / max(1e-6, b[0] - a[0])

    def mix(x, y):
        return np.array(x, float) * (1 - k) + np.array(y, float) * k

    corner = ledge_at(t)
    return posed(corner + mix(a[1], b[1]), float(mix(a[2], b[2])), corner + mix(a[3], b[3]), corner + mix(a[4], b[4]),
                 elbows=(0, 1) if t < 0.18 else (-1, 0.5), knees=(1, -0.5))


# ---------------------------------------------------------------- turning, drawn from other angles
def turned(take, t, degrees, other_side=False):
    """The take turned towards the viewer. other_side gives the second half of a turn, which the
    game draws mirrored: the same view with left and right exchanged."""
    f = take.at(t)
    right = f["r_hip"] - f["l_hip"]
    right[1] = 0
    right /= np.linalg.norm(right)
    ahead = np.cross([0, 1, 0], right)
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    flip = -1.0 if other_side else 1.0
    p, depth = {}, {}
    for j in JOINTS:
        v = f[j] - f["pelvis"]
        x, z = v @ ahead, flip * (v @ right)
        p[j] = np.array([OX + x * c - z * s, GROUND - (f[j][1] - take.floor)])
        depth[j] = x * s + z * c
    limbs = {}
    for side in "rl":
        limbs[side + "_arm"] = (depth[side + "_elbow"] + depth[side + "_wrist"]) / 2
        limbs[side + "_leg"] = (depth[side + "_knee"] + depth[side + "_ankle"]) / 2
    behind = tuple(n for n, d in sorted(limbs.items(), key=lambda item: item[1]) if d < 0)
    return p, {"behind": behind, "dim": degrees < 45, "turn": degrees}


# ---------------------------------------------------------------- the rows of the sheet
def run_cycle(count=16):
    ahead = FORWARD[run_take]
    first, last = run_take.stride(ahead, 0, len(run_take.frames))
    a, b = seen(run_take, first), seen(run_take, last)
    frames = []
    for n in range(count):
        p = seen(run_take, first + (last - first) * n / count)
        # close the loop: spread the difference between the two ends over the cycle
        frames.append({j: p[j] - (b[j] - a[j]) * (n / count) for j in p})
    distance = float((run_take.at(last)["pelvis"] - run_take.at(first)["pelvis"]) @ ahead)
    return frames, distance


def walk_cycle(count=12):
    ahead = FORWARD[walk_take]
    first, last = walk_take.stride(ahead, 0, 200)
    a, b = seen(walk_take, first), seen(walk_take, last)
    frames = []
    for n in range(count):
        p = seen(walk_take, first + (last - first) * n / count)
        frames.append({j: p[j] - (b[j] - a[j]) * (n / count) for j in p})
    distance = float((walk_take.at(last)["pelvis"] - walk_take.at(first)["pelvis"]) @ ahead)
    return frames, distance


def leaping(take, first, last, count=16):
    frames = []
    for n in range(count):
        air = min(1.0, n / 3.0, (count - 1 - n) / 3.0)
        frames.append(seen(take, first + (last - first) * n / (count - 1), air))
    return frames


def standing_leap(count=16):
    keys = [seen(jump_take, 116, 0.0), seen(jump_take, 128, 1.0), leaning(seen(jump_take, 142, 1.0), 16), TUCK, TUCK,
            LANDING, seen(jump_take, 196)]
    frames = []
    for n in range(count):
        at = n / (count - 1) * (len(keys) - 1)
        i = min(int(at), len(keys) - 2)
        frames.append(blend(keys[i], keys[i + 1], at - i))
    return frames


def build():
    """Returns (rows, run distance, walk distance). A row is a list of drawn frames."""
    run, run_distance = run_cycle()
    walk, walk_distance = walk_cycle()
    s = lambda t: seen(stop_take, t)
    j = lambda t: seen(jump_take, t)

    breathe = {n: v + ((0, -0.7) if n not in ("pelvis",) and not n[2:] in ("hip", "knee", "ankle", "toe") else (0, 0))
               for n, v in STAND.items()}
    start = [STAND] + [seen(leap_take, t) for t in (56, 63, 70, 77, 84, 91, 98)]
    start += [blend(start[-1], run[0], k) for k in (0.25, 0.5, 0.75, 0.95)]
    one_step = [start[5], blend(start[5], seen(walk_take, 185), 0.6), seen(walk_take, 190), seen(walk_take, 205),
                blend(seen(walk_take, 205), STAND, 0.35), blend(seen(walk_take, 205), STAND, 0.7), STAND]
    brake = [blend(run[0], s(75), 0.45)] + [leaning(s(t), a) for t, a in
             ((75, -9), (90, -15), (120, -18), (135, -18), (150, -14), (170, -9), (190, -4))] + [s(215), STAND]
    jump_up = [j(70), j(90), j(104), j(112), blend(j(112), REACH, 0.45), blend(j(112), REACH, 0.8), REACH,
               blend(REACH, hanging(0), 0.6)]
    hard = [j(196), j(204), blend(j(204), KNEEL, 0.65), KNEEL,
            blend(KNEEL, j(112), 0.15), blend(KNEEL, j(112), 0.4), blend(KNEEL, j(112), 0.7), j(112),
            j(96), j(82), blend(j(70), STAND, 0.5), STAND]

    # the hands take the weight and the legs swing through
    caught = [blend(TUCK, hanging(2.5), 0.6)] + [hanging(k) for k in (3.0, 2.2, 1.0, -0.8, -0.4)]

    duck = [blend(STAND, j(112), 0.5), j(112), blend(j(112), CROUCHED, 0.4), blend(j(112), CROUCHED, 0.75), CROUCHED]

    def side(frames):
        return [figure(p, i / max(1, len(frames))) for i, p in enumerate(frames)]

    def angle(take, t, degrees, other=False):
        p, how = turned(take, t, degrees, other)
        return figure(p, 0.0, **how)

    turn = [angle(jump_take, t, d) for t, d in ((0, 22), (66, 45), (78, 68), (84, 90))]
    turn += [angle(jump_take, t, d, True) for t, d in ((84, 90), (78, 68), (66, 45), (0, 22))]
    run_turn = side(brake[:6] + [leaning(blend(s(150), s(170), k), a) for k, a in ((0.0, -12), (0.5, -9), (1.0, -5))]
                    + [s(190)])
    run_turn += [angle(stop_take, 170, d) for d in (35, 65, 90)]
    run_turn += [angle(stop_take, 150, 55, True)] + side([blend(s(150), start[5], 0.6), start[7]])

    rows = [
        side([STAND, breathe]),                                  # 0 idle (2)
        side(run),                                               # 1 run (16)
        side(walk),                                              # 2 careful step (12)
        side(standing_leap()),                                   # 3 standing leap (16)
        side(jump_up),                                           # 4 jump up (8)
        side([hanging(k) for k in (0.0, 1.0, 0.0, -1.0)]),       # 5 hang (4)
        side([climbing(i / 15) for i in range(16)]),             # 6 climb (16)
        side([j(t) for t in (196, 204, 214, 230, 248, 266)]),    # 7 landing (6)
        side([FALLING[0], blend(*FALLING, 0.5), FALLING[1], blend(*FALLING, 0.5)]),  # 8 falling (4)
        side([LYING]),                                           # 9 dead (1)
        side(start),                                             # 10 start (12), runs into the cycle
        side(one_step),                                          # 11 end of a single step (7)
        side(brake),                                             # 12 stop (10)
        turn,                                                    # 13 turn (8)
        run_turn,                                                # 14 running turn (16)
        side([j(t) for t in (72, 90, 102, 112)]),                # 15 before a standing leap (4)
        side(hard),                                              # 16 hard landing (12)
        side(leaping(stride_take, 138, 222)),                    # 17 running leap (16)
        side(caught),                                            # 18 catching a ledge (6)
        side(duck),                                              # 19 getting low (5), backwards to rise
        side([CROUCHED]),                                        # 20 crouched (1)
        side([crawling(i / 8) for i in range(8)]),               # 21 crawling (8)
    ]
    expected = (2, 16, 12, 16, 8, 4, 16, 6, 4, 1, 12, 7, 10, 8, 16, 4, 12, 16, 6, 5, 1, 8)  # as drawn by main.c
    assert tuple(len(r) for r in rows) == expected
    assert all(np.count_nonzero(f) for r in rows for f in r)
    return rows, run_distance, walk_distance
