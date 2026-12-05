#!/usr/bin/env python3
"""Collect ROMs, artwork and install script into ../cabinet, ready for a USB stick."""
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ART = ROOT / "frontend" / "artwork"
OUT = ROOT / "cabinet"

# rom name, game folder, title, players, category
GAMES = [
    ("tinsparrows", "tin-sparrows", "Tin Sparrows", 2, "Shooter"),
    ("dunespikers", "dune-spikers", "Dune Spikers", 2, "Sports"),
    ("nogginvolley", "noggin-volley", "Noggin Volley", 2, "Sports"),
    ("rooftoprivals", "rooftop-rivals", "Rooftop Rivals", 2, "Artillery"),
    ("midnightmoggy", "midnight-moggy", "Midnight Moggy", 2, "Platform"),
    ("sigilspire", "sigil-spire", "Sigil Spire", 2, "Puzzle"),
    ("scarletscarf", "scarlet-scarf", "Scarlet Scarf", 1, "Platform"),
    ("sundaysevens", "sunday-sevens", "Sunday Sevens", 2, "Sports"),
]

HEADER = ("#Name;Title;Emulator;CloneOf;Year;Manufacturer;Category;Players;Rotation;Control;"
          "Status;DisplayCount;DisplayType;AltRomname;AltTitle;Extra;Buttons")


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(text.encode("utf-8"))


def main():
    for rom, folder, _, _, _ in GAMES:
        for source, target in ((ROOT / "games" / folder / "release" / f"{rom}.bin", OUT / "roms" / f"{rom}.bin"),
                               (ART / "snap" / f"{rom}.png", OUT / "snap" / f"{rom}.png"),
                               (ART / "marquee" / f"{rom}.png", OUT / "marquee" / f"{rom}.png")):
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, target)
    lines = [HEADER]
    for rom, _, title, players, category in GAMES:
        lines.append(f"{rom};{title};Homebrew;;2026;Classic Arcade;{category};{players};0;joystick (8-way);good;1;raster;;;;3")
    write(OUT / "Homebrew.txt", "\n".join(lines) + "\n")
    print("cabinet package ready:", OUT)


if __name__ == "__main__":
    main()
