# Noggin Volley

An original one-against-one head volley game for the Sega Mega Drive, in the spirit of late-1980s PC volley games, drawn with the four CGA colours (black, cyan, magenta, white). Characters, graphics, sounds and code are original.

![Noggin Volley screenshot](../../frontend/artwork/snap/nogginvolley.png)

## Play

The ready-made ROM is [release/nogginvolley.bin](release/nogginvolley.bin). On Windows double-click `play.cmd`.

- Start on pad 1: against the CPU. Start on pad 2: two players.
- Move with left and right, jump with up or B (MAME default for B: Left Alt). Start is key 1.

## Rules

- Hit the ball with your body to send it over the net; at most 3 touches per side.
- Only the serving side scores (the star next to the score). First to 15.
- To serve, jump into the hanging ball.

## Build

`sh build.sh` (tools: see the [main README](../../README.md)).

## Status

Tested in MAME 0.289 with CPU against CPU. Not tested: a game played by hand, two players, sound, the cabinet.
