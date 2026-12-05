"""Read motion capture takes (Acclaim ASF/AMC) and compute where every joint is. Requires NumPy."""
import math
from pathlib import Path

import numpy as np

DATA = Path(__file__).resolve().parent.parent / "mocap"
RATE = 120  # frames per second of the takes

JOINTS = {"pelvis": "root", "chest": "thorax", "neck": "lowerneck", "skull": "head"}
for _side in "rl":
    JOINTS.update({_side + "_shoulder": _side + "clavicle", _side + "_elbow": _side + "humerus",
                   _side + "_wrist": _side + "radius", _side + "_hand": _side + "hand",
                   _side + "_hip": _side + "hipjoint", _side + "_knee": _side + "femur",
                   _side + "_ankle": _side + "tibia", _side + "_toe": _side + "foot"})


def _rot(axis, degrees):
    a = math.radians(degrees)
    c, s = math.cos(a), math.sin(a)
    return np.array({"x": [[1, 0, 0], [0, c, -s], [0, s, c]], "y": [[c, 0, s], [0, 1, 0], [-s, 0, c]],
                     "z": [[c, -s, 0], [s, c, 0], [0, 0, 1]]}[axis])


def _compose(pairs):
    m = np.eye(3)
    for axis, degrees in pairs:
        m = _rot(axis, degrees) @ m
    return m


def _read_skeleton(path):
    bones, parent, section, bone = {}, {}, None, None
    for raw in open(path):
        w = raw.split()
        if not w or w[0].startswith("#"):
            continue
        if w[0].startswith(":"):
            section = w[0]
        elif section == ":bonedata":
            if w[0] == "begin":
                bone = {"dof": []}
            elif w[0] == "end":
                bones[bone["name"]] = bone
            elif w[0] == "name":
                bone["name"] = w[1]
            elif w[0] == "direction":
                bone["dir"] = np.array([float(v) for v in w[1:4]])
            elif w[0] == "length":
                bone["len"] = float(w[1])
            elif w[0] == "axis":
                bone["C"] = _compose(zip(w[4].lower(), [float(v) for v in w[1:4]]))
            elif w[0] == "dof":
                bone["dof"] = w[1:]
        elif section == ":hierarchy" and w[0] not in ("begin", "end"):
            for child in w[1:]:
                parent[child] = w[0]
    return bones, parent


def _read_motion(path):
    frames = []
    for raw in open(path):
        w = raw.split()
        if not w or w[0].startswith((":", "#")):
            continue
        if len(w) == 1 and w[0].isdigit():
            frames.append({})
        elif frames:
            frames[-1][w[0]] = [float(v) for v in w[1:]]
    return frames


def _solve(bones, parent, frame):
    """World position of the far end of every bone."""
    r = frame["root"]
    done = {"root": (_compose(zip("xyz", r[3:6])), np.array(r[0:3]))}

    def solve(name):
        if name not in done:
            parent_rotation, parent_end = solve(parent[name])
            b = bones[name]
            values = dict(zip(b["dof"], frame.get(name, [])))
            motion = _compose((k[1], values[k]) for k in ("rx", "ry", "rz") if k in values)
            rotation = parent_rotation @ b["C"] @ motion @ b["C"].T
            done[name] = (rotation, parent_end + rotation @ b["dir"] * b["len"])
        return done[name]

    return {name: solve(name)[1] for name in ["root"] + list(bones)}


class Take:
    """One recording, for example Take("09_01"). Lengths are scaled so that a leg is LEG pixels."""

    LEG = 24.0

    def __init__(self, name):
        bones, parent = _read_skeleton(DATA / f"{name.split('_')[0]}.asf")
        scale = self.LEG / (bones["rfemur"]["len"] + bones["rtibia"]["len"])
        self.frames = []
        for f in _read_motion(DATA / f"{name}.amc"):
            p = _solve(bones, parent, f)
            self.frames.append({j: p[b] * scale for j, b in JOINTS.items()})
        feet = [f[s + k][1] for f in self.frames for s in "rl" for k in ("_ankle", "_toe")]
        self.floor = float(np.percentile(feet, 3))

    def at(self, t):
        """Joints (3D) at a time given in capture frames, fractions allowed."""
        i = min(int(t), len(self.frames) - 2)
        k = t - i
        return {j: self.frames[i][j] * (1 - k) + self.frames[i + 1][j] * k for j in JOINTS}

    def forward(self, first, last):
        """The direction of travel between two moments."""
        travel = self.at(last)["pelvis"] - self.at(first)["pelvis"]
        travel[1] = 0
        return travel / np.linalg.norm(travel)

    def facing(self, t):
        """The direction the hips face, for takes that stay on the spot."""
        f = self.at(t)
        right = f["r_hip"] - f["l_hip"]
        ahead = np.cross([0, 1, 0], right)
        return ahead / np.linalg.norm(ahead)

    def stride(self, forward, first, last):
        """Two successive moments with the right foot furthest ahead: one full cycle."""
        s = np.array([(f["r_ankle"] - f["l_ankle"]) @ forward for f in self.frames])
        s = np.convolve(s, np.ones(5) / 5, mode="same")
        peaks = [i for i in range(max(10, first), min(last, len(s) - 10))
                 if s[i] == s[i - 10:i + 11].max() and s[i] > 0.5 * s[first:last].max()]
        return peaks[0], peaks[1]
