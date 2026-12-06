# Rooftop Rivals

An original turn-based artillery duel for the Sega Mega Drive, in the tradition of the old BASIC throwing games: two cats lob flower pots at each other across a random skyline. Names, characters, graphics, sounds and code are original.

![Rooftop Rivals screenshot](../../frontend/artwork/snap/rooftoprivals.png)

## Play

The ready-made ROM is [release/rooftoprivals.bin](release/rooftoprivals.bin). On Windows double-click `play.cmd`.

- Start on pad 1: against the CPU. Start on pad 2: two players.
- Up and down set the angle, left and right the power, A throws (MAME default: Left Ctrl). Start is key 1.

## Rules

- The wind changes every round and bends the flight.
- Pots blow holes in the buildings. A hit, or a blast next to a cat, wins the round.
- The first cat to win 3 rounds wins the match.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)).

## Status

Tested in MAME 0.289: a whole match with scripted input against the CPU. Not tested: a match played by hand, two players, sound, the cabinet.
