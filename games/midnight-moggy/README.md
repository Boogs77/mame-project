# Midnight Moggy

An original alley platformer for the Sega Mega Drive, in the genre of early cat-in-the-alley games: a calico climbs the clothes lines, slips into a lit window and wins the room inside. Name, characters, rooms, graphics, sounds and code are original.

![Midnight Moggy screenshot](../../frontend/artwork/snap/midnightmoggy.png)

## Play

The ready-made ROM is [release/midnightmoggy.bin](release/midnightmoggy.bin). On Windows double-click `play.cmd`.

- Start on pad 1: one player. Start on pad 2: two players taking turns (the turn passes on a lost life), highest score wins.
- Left and right move, A or up jumps, down + A drops a level. Start is key 1.

## Rules

- Avoid the dog and the flying shoes.
- Rooms: the pantry (catch 4 mice), the fish tank (catch 5 fish, breathe at the surface, mind the eel), the parlour (catch the bird 3 times). 30 seconds each.
- Win all three rooms to finish the night: one extra life and everything gets faster.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)).

## Status

Tested in MAME 0.289 with scripted input that moved the cat directly: alley, window, pantry won, fish tank, losing lives, two players taking turns. Not tested: the parlour, play by hand, sound, the cabinet.
