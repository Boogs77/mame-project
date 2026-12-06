# Dune Spikers

An original two-a-side beach volleyball game for the Sega Mega Drive. It follows the general idea of classic beach volleyball games; name, teams, graphics, sounds and code are original.

![Dune Spikers screenshot](../../frontend/artwork/snap/dunespikers.png)

## Play

The ready-made ROM is [release/dunespikers.bin](release/dunespikers.bin). On Windows double-click `play.cmd`.

- Start on pad 1: tournament against three CPU teams (your partner is CPU).
- Start on pad 2: two players, one team each.

| Action | Pad | MAME default key (pad 1) |
|---|---|---|
| Move, aim a shot | D-pad | Arrow keys |
| Pass, smash, serve | A | Left Ctrl |
| Jump, block | B | Left Alt |
| Send the ball over now | C | Space |
| Start / pause | Start | 1 |

You always control the player who should get the ball (marked by an arrow). Three touches per team, no double touch. To serve press A to toss and A again to hit. To smash, jump near the net and press A while the ball is high. Matches go to 11, win by two, capped at 15.

## Build

```
sh build.sh
```

See the [main README](../../README.md) for the tools.

## Status

Tested in MAME 0.289: CPU-against-CPU matches (scoring, match end, next round) and the human serve. Not tested: a match played by hand, two players, sound, the champion screen, the cabinet.
