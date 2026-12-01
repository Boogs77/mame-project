# MAME Project

Original arcade-style homebrew games that run in [MAME](https://www.mamedev.org/), to be played on an arcade cabinet next to the other MAME games.

## Games

| Game | Platform | Status |
|---|---|---|
| [Tin Sparrows](games/tin-sparrows/) - top-down squad shooter, 3 missions | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Dune Spikers](games/dune-spikers/) - two-a-side beach volleyball | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Noggin Volley](games/noggin-volley/) - one-against-one head volley in CGA colours | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |
| [Rooftop Rivals](games/rooftop-rivals/) - turn-based flower pot duel across the roofs | Sega Mega Drive / Genesis | Playable, tested in MAME 0.289 on Windows |

## Platform

MAME emulates existing hardware, so games are written for a machine it emulates: Mega Drive, built with [SGDK](https://github.com/Stephane-D/SGDK) and run as the `genesis` system (60 Hz, no BIOS needed). The earlier plan to use Godot was dropped because MAME cannot run Godot games.

## Target

- MAME 0.289 on the PC; GroovyMAME 0.289 on the cabinet (GroovyArcade, Attract-Mode Plus)
- Joystick, three buttons and start. A Mega Drive has no coin input.

**Not tested yet:** the cabinet. See [how to install on the cabinet](frontend/README.md).

## Layout

- `games/` - one folder per game
- `frontend/` - how to install the games on the cabinet
- `games/<game>/release/` - ready-made ROMs
- `tools/` - local SGDK and Java (not in the repository)

## Setup (Windows)

1. Extract [SGDK 2.11](https://github.com/Stephane-D/SGDK/releases/tag/v2.11) into `tools/sgdk/`.
2. Extract a Java 21 runtime (for example Eclipse Temurin JRE) into `tools/jre/`.
3. Install Python 3 with Pillow.
