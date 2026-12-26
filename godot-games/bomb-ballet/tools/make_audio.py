"""Synthesize music and sound effects (audio/*.wav), chip-tune style.

The six tunes are our own arrangements of public domain classics (Offenbach,
Mozart, Rossini, Grieg, Beethoven). All effects are original. No recordings are used.
"""
import random
import struct
import wave
from pathlib import Path

RATE = 22050
OUT = Path(__file__).resolve().parent.parent / "audio"
STEPS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def hz(note):
    semi = STEPS[note[0]] + (1 if "#" in note else 0) + 12 * (int(note[-1]) + 1)
    return 440.0 * 2 ** ((semi - 69) / 12)


def tone(f0, secs, vol, shape="square", f1=None, duty=0.5):
    n = int(secs * RATE)
    out, phase = [], 0.0
    for i in range(n):
        f = f0 if f1 is None else f0 + (f1 - f0) * i / n
        phase = (phase + f / RATE) % 1.0
        if shape == "square":
            v = 1.0 if phase < duty else -1.0
        elif shape == "tri":
            v = 4.0 * abs(phase - 0.5) - 1.0
        else:
            v = random.uniform(-1, 1)
        env = min(1.0, i / 60.0) * min(1.0, (n - i) / (n * 0.3 + 1))
        out.append(v * vol * env)
    return out


def save(name, samples):
    with wave.open(str(OUT / (name + ".wav")), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s)) * 32767)) for s in samples))


def seq(notes, unit, vol, **kw):
    """notes: "C5:2 D5 -:1" - length in eighths after the colon."""
    out = []
    for item in notes.split():
        name, _, length = item.partition(":")
        secs = unit * float(length or 1)
        out += [0.0] * int(secs * RATE) if name == "-" else tone(hz(name), secs, vol, **kw)
    return out


def mix(*tracks):
    out = [0.0] * max(len(t) for t in tracks)
    for t in tracks:
        for i, v in enumerate(t):
            out[i] += v
    return out


def shift(notes, octaves):
    out = []
    for item in notes.split():
        name, sep, length = item.partition(":")
        if name != "-":
            name = name[:-1] + str(int(name[-1]) + octaves)
        out.append(name + sep + length)
    return " ".join(out)


def bass_line(chords, per_chord, step, units):
    """Root and fifth in turn, "per_chord" units for each chord name, "units" in all."""
    roots = {"C": "C3", "D": "D3", "E": "E3", "F": "F3", "G": "G2", "A": "A2", "B": "B2", "F#": "F#2"}
    fifths = {"C": "G3", "D": "A3", "E": "B3", "F": "C4", "G": "D3", "A": "E3", "B": "F#3", "F#": "C#3"}
    names = chords.split()
    out, done = [], 0
    while done < units:
        root = names[(done // per_chord) % len(names)].rstrip("m")
        out.append(f"{(roots if done // step % 2 == 0 else fifths)[root]}:{min(step, units - done)}")
        done += step
    return " ".join(out)


def tune(name, melody, unit, chords, per_chord, step, pickup=0):
    units = int(sum(float(n.partition(":")[2] or 1) for n in melody.split()))
    lead = seq(melody, unit, 0.20, duty=0.25)
    bass = seq((f"-:{pickup} " if pickup else "") + bass_line(chords, per_chord, step, units - pickup),
               unit, 0.22, shape="tri")
    beat = []
    n = int(step * unit * RATE)
    for i in range(int(units / step)):
        hit = tone(1, 0.035, 0.09 if i % 2 else 0.04, shape="noise")
        beat += hit + [0.0] * (n - len(hit))
    save(name, mix(lead, bass, beat))
    print(name, f"{len(lead) / RATE:.1f} s")


def music():
    # 1: Offenbach, Galop infernal (1858)
    head = "C5:4 D5 F5 E5 D5 G5:2 G5:2 G5 A5 E5 F5 D5:2 D5:2 D5 F5 E5 D5 "
    cancan = head + "C5 C6 B5 A5 G5 F5 E5 D5 " + head + "C5 G5 D5 E5 C5:2 -:2 "
    middle = ("E5 E5 G5 E5 F5:2 D5:2 E5 E5 G5 E5 D5:4 "
              "E5 E5 G5 E5 F5 G5 A5 B5 C6:2 G5:2 C5:2 -:2 ") * 2
    tune("music1", cancan + middle, 0.19, "C C G G", 4, 2)

    # 2: Mozart, Rondo alla turca (1783)
    turca = ("C5:2 -:2 D5 C5 B4 C5 E5:2 -:2 F5 E5 D#5 E5 B5 A5 G#5 A5 B5 A5 G#5 A5 C6:4 A5:2 C6:2 "
             "B5:2 A5:2 G5:2 A5:2 B5:2 A5:2 G5:2 A5:2 B5:2 A5:2 G5:2 F#5:2 E5:4 ")
    melody = "B4 A4 G#4 A4 " + (turca + "B4 A4 G#4 A4 ") * 2 + turca + "-:4 "
    tune("music2", melody, 0.11, "A A A A E E B E A", 8, 2, pickup=4)

    # 3: Rossini, William Tell overture, finale (1829)
    call = "B4 B4 B4:2 B4 B4 B4:2 "
    tell = (call + "B4 B4 E5:2 F#5:2 G#5:2 " + call + "B4 B4 E5:2 G#5 G#5 F#5:2 D#5:2 B4:2 "
            + call + "B4 B4 E5:2 F#5:2 G#5:2 E5 G#5 B5:4 A5 G#5 F#5 E5 G#5:2 E5:2 -:2 ")
    tune("music3", tell * 3, 0.1, "E E E E E B E B E E E B E E", 8, 2)

    # 4: Grieg, In the Hall of the Mountain King (1875)
    hall = ("B4 C#5 D5 E5 F#5 D5 F#5:2 F5 C#5 F5:2 E5 C5 E5:2 "
            "B4 C#5 D5 E5 F#5 D5 F#5 B5 A5 F#5 D5 F#5 A5:4 ")
    tune("music4", hall * 2 + shift(hall, -1) + " " + hall, 0.14, "B B F# C B B D D", 4, 2)

    # 5: Mozart, Eine kleine Nachtmusik (1787)
    night = ("G5:2 -:1 D5 G5:2 -:1 D5 G5 D5 G5 B5 D6:2 -:2 C6:2 -:1 A5 C6:2 -:1 A5 C6 A5 F#5 A5 D5:2 -:2 "
             "G5:2 G5:3 B5 A5 G5 G5 F#5 F#5:3 A5 C6 F#5 A5 G5 G5:3 B5 A5 G5 G5 F#5 F#5:3 A5 C6 F#5 ")
    tune("music5", night * 2, 0.17, "G G D D G D G D", 8, 2)

    # 6: Beethoven, Ode to Joy (1824)
    joy = ("E5:2 E5:2 F5:2 G5:2 G5:2 F5:2 E5:2 D5:2 C5:2 C5:2 D5:2 E5:2 E5:3 D5 D5:4 "
           "E5:2 E5:2 F5:2 G5:2 G5:2 F5:2 E5:2 D5:2 C5:2 C5:2 D5:2 E5:2 D5:3 C5 C5:4 ")
    tune("music6", joy + shift(joy, 1) + " ", 0.13, "C C G C C G C G C C G C C G G C", 4, 2)


def effects():
    random.seed(1)
    save("jump", tone(220, 0.16, 0.25, f1=660, duty=0.25))
    save("flap", tone(500, 0.07, 0.18, f1=330, duty=0.125))
    save("bomb", seq("E5:1 A5:2", 0.035, 0.25))
    save("lit", seq("E5 A5 C#6 E6:3", 0.035, 0.25))
    save("orb", seq("C5 E5 G5 C6 E6 G6 C6 E6 G6 C7:3", 0.04, 0.22, duty=0.25))
    save("coin", seq("B5:1 E6:3", 0.05, 0.22))
    save("spawn", tone(180, 0.35, 0.15, shape="tri", f1=900))
    save("extra", seq("G5 C6 E6 G6:2 E6 G6:4", 0.08, 0.25))
    save("hit", mix(tone(700, 0.8, 0.22, f1=60), tone(1, 0.25, 0.2, shape="noise")))
    save("start", seq("C5 E5 G5 C6:2 G5 C6:4", 0.1, 0.25))
    save("clear", seq("G5 G5 G5 C6:3 B5 C6 D6 E6:5", 0.09, 0.25))
    save("over", seq("C5:3 G4:3 E4:3 A4:2 B4:2 A4:2 G#4:2 A#4:2 G#4:2 G4:6", 0.09, 0.25))


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    music()
    effects()
